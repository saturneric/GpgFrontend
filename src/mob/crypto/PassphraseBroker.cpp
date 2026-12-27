/**
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
 *
 * This file is part of GpgFrontend.
 *
 * GpgFrontend is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GpgFrontend is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
 *
 * The initial version of the source code is inherited from
 * the gpg4usb project, which is under GPL-3.0-or-later.
 *
 * All the source code of GpgFrontend was modified and released by
 * Saturneric <eric@bktus.com> starting on May 12, 2021.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#include "crypto/PassphraseBroker.h"

#include <QGuiApplication>
#include <QJSEngine>
#include <QWindow>
#include <algorithm>
#include <atomic>

#include "core/function/CoreSignalStation.h"
#include "core/function/openpgp/PassphraseService.h"
#include "core/model/GpgPassphraseContext.h"
#include "crypto/BiometricUnlock.h"
#include "crypto/OperationQueue.h"
#include "model/KeyActionsController.h"
#include "plat/common/PlatformPrivacy.h"
#include "shell/present/KeyPresentation.h"
#include "shell/rules/PassphraseEntryRules.h"

namespace GpgFrontend::Mobile {

namespace {

QPointer<PassphraseBroker> g_instance;

/// What the operation @p operation asks the passphrase for, in a line;
/// empty when nothing runs (a key being made, say).
auto PurposeOf(int operation) -> QString {
  auto* queue = OperationQueue::Instance();
  const auto* record = queue != nullptr && operation != 0
                           ? queue->Log()->Find(operation)
                           : nullptr;
  if (record == nullptr) return {};
  const auto& params = record->params;
  const auto file =
      record->surface == OperationSurface::kFILES && !record->targets.isEmpty()
          ? record->targets.front().name
          : QString();
  if (params.op == QLatin1String("decrypt")) {
    return file.isEmpty() ? PassphraseBroker::tr("To decrypt the text")
                          : PassphraseBroker::tr("To decrypt %1").arg(file);
  }
  if (params.op == QLatin1String("sign")) {
    return file.isEmpty() ? PassphraseBroker::tr("To sign the text")
                          : PassphraseBroker::tr("To sign %1").arg(file);
  }
  if (params.op == QLatin1String("encrypt") && !params.signer.isEmpty()) {
    return file.isEmpty()
               ? PassphraseBroker::tr("To encrypt and sign the text")
               : PassphraseBroker::tr("To encrypt and sign %1").arg(file);
  }
  return {};
}

/// What a new passphrase is chosen for, in a line: a passphrase to encrypt
/// with names what is encrypted; else as the shell says it.
auto PurposeOfNew(const GpgPassphraseContext& context, int operation)
    -> QString {
  const auto shared = [&context]() {
    return Shell::DescribePassphrasePurpose(true, context.GetKey() != nullptr,
                                            context.GetPassphraseInfo());
  };
  if (context.GetKey() != nullptr) return shared();
  auto* queue = OperationQueue::Instance();
  const auto* record = queue != nullptr && operation != 0
                           ? queue->Log()->Find(operation)
                           : nullptr;
  if (record != nullptr && record->params.op == QLatin1String("encrypt")) {
    const auto file = record->surface == OperationSurface::kFILES &&
                              !record->targets.isEmpty()
                          ? record->targets.front().name
                          : QString();
    return file.isEmpty()
               ? PassphraseBroker::tr("To encrypt the text with a passphrase")
               : PassphraseBroker::tr("To encrypt %1 with a passphrase")
                     .arg(file);
  }
  return shared();
}

}  // namespace

PassphraseBroker::PassphraseBroker(QObject* parent)
    : QObject(parent), countdown_(new QTimer(this)) {
  countdown_->setSingleShot(true);
  connect(countdown_, &QTimer::timeout, this, &PassphraseBroker::cancel);
  // Restarted for whichever request is on screen now.
  connect(this, &PassphraseBroker::SignalCurrentChanged, this, [this]() {
    const auto front = pending_.empty() ? QSharedPointer<GpgPassphraseContext>()
                                        : pending_.front();
    if (front == counting_for_) return;  // one queued behind it: same clock
    counting_for_ = front;
    countdown_->stop();
    if (front == nullptr) return;
    const auto seconds = front->GetTimeoutSeconds();
    if (seconds > 0) countdown_->start(std::chrono::seconds(seconds));
  });

  auto* station = CoreSignalStation::GetInstance();
  connect(station, &CoreSignalStation::SignalNeedUserInputPassphrase, this,
          &PassphraseBroker::on_need, Qt::QueuedConnection);
  connect(station, &CoreSignalStation::SignalCloseUserInputPassphrase, this,
          &PassphraseBroker::on_close, Qt::QueuedConnection);
}

PassphraseBroker::~PassphraseBroker() { Close(); }

void PassphraseBroker::SetInstance(PassphraseBroker* instance) {
  g_instance = instance;
}

auto PassphraseBroker::create(QQmlEngine*, QJSEngine*) -> PassphraseBroker* {
  QJSEngine::setObjectOwnership(g_instance, QJSEngine::CppOwnership);
  return g_instance;
}

namespace {

/// The key a prompt is for, in one line: its user ID, after the user's
/// nickname for it. Empty when it is for no key.
auto KeyLine(const GpgPassphraseContext& context) -> QString {
  const auto key = context.GetKey();
  if (key == nullptr) return {};
  const auto nickname = Shell::KeyNickname(context.GetChannel(), key.get());
  return nickname.isEmpty() ? key->UID()
                            : Shell::NicknameInText(nickname) +
                                  QStringLiteral(" \u00b7 ") + key->UID();
}

}  // namespace

auto PassphraseBroker::Current() const -> QVariantMap {
  if (pending_.empty()) return {};
  const auto& context = pending_.front();
  const auto key = context->GetKey();
  // The operation it is for: the one running, as only one runs at a time
  // (OperationQueue). A prompt from outside the queue -- making a key --
  // cannot be told apart, and names whatever runs meanwhile, if anything.
  auto* queue = OperationQueue::Instance();
  const auto operation = queue != nullptr ? queue->CurrentId() : 0;
  const auto* record = operation != 0 ? queue->Log()->Find(operation) : nullptr;
  const auto name = record != nullptr ? record->params.op : QString();
  return {
      {QStringLiteral("key"), KeyLine(*context)},
      {QStringLiteral("keyId"), key != nullptr ? key->ID() : QString()},
      {QStringLiteral("info"), context->GetPassphraseInfo()},
      {QStringLiteral("retry"), context->IsPreWasBad()},
      {QStringLiteral("askForNew"), context->IsAskForNew()},
      {QStringLiteral("confirm"), context->ShouldConfirm()},
      {QStringLiteral("timeout"), context->GetTimeoutSeconds()},
      {QStringLiteral("operationId"), operation},
      {QStringLiteral("operation"), name},
      {QStringLiteral("native"),
       showing_ == Showing::kNATIVE || showing_ == Showing::kBIOMETRIC},
  };
}

void PassphraseBroker::submit(const QString& passphrase) {
  answer_front(GFBuffer(passphrase));
}

namespace {
std::atomic<int> g_declined{0};
}  // namespace

void PassphraseBroker::cancel() {
  if (!pending_.empty()) ++g_declined;
  answer_front(std::nullopt);
}

auto PassphraseBroker::Declined() -> int { return g_declined.load(); }

void PassphraseBroker::SetSuspended(bool suspended) {
  suspended_ = suspended;
  // A prompt waits through a trip away -- to a password manager, for the
  // passphrase -- until its own timeout: only what was typed goes.
  if (suspended && !pending_.empty()) {
    emit SignalWipeInput();
    // Emptied, not taken away: a password manager's autofill sends the
    // application away to unlock, and fills this same dialog on the return.
    if (showing_ == Showing::kNATIVE) Unlock().clear_prompt();
  }
}

auto PassphraseBroker::entryProblem(const QString& passphrase,
                                    const QString& confirmation,
                                    bool confirm) const -> QString {
  return Shell::DescribePassphraseEntryProblem(
             Shell::CheckPassphraseEntry(passphrase, confirmation, confirm))
      .text;
}

void PassphraseBroker::CancelAll() {
  while (!pending_.empty()) answer_front(std::nullopt);
}

void PassphraseBroker::Close() {
  closed_ = true;
  withdraw();
  CancelAll();
  pending_saves_.clear();
  vault_answers_.clear();
  // What is still queued to this thread will never be delivered once its
  // loop has stopped; the core settles those itself.
  PassphraseService::ClosePrompts();
}

void PassphraseBroker::on_need(
    const QSharedPointer<GpgPassphraseContext>& context) {
  if (context == nullptr) return;
  pending_.push_back(context);
  // Asked while the application is away: waiting for the return, as one on
  // screen when it left does, until its timeout. After Close() nobody will
  // answer.
  if (closed_) {
    answer_front(std::nullopt);
    return;
  }
  update_secure_window();
  present_front();
  emit SignalCurrentChanged();
}

void PassphraseBroker::on_close(
    const QSharedPointer<GpgPassphraseContext>& context) {
  // Withdrawn by the core: whoever asked has stopped waiting, so it is not
  // answered.
  for (auto it = pending_.begin(); it != pending_.end(); ++it) {
    if (*it != context) continue;
    const bool shown = it == pending_.begin();
    pending_.erase(it);
    if (shown) emit SignalWipeInput();
    update_secure_window();
    present_front();
    emit SignalCurrentChanged();
    return;
  }
}

void PassphraseBroker::answer_front(const std::optional<GFBuffer>& passphrase) {
  if (pending_.empty()) return;
  auto context = pending_.front();
  pending_.pop_front();

  emit SignalWipeInput();
  update_secure_window();
  present_front();
  emit SignalCurrentChanged();
  AnswerPassphraseRequest(context, passphrase);
}

auto PassphraseBroker::entry_for(
    const QSharedPointer<GpgPassphraseContext>& context) -> QString {
  // Only a key's own passphrase, asked to use it: not one being chosen, and
  // not a message's (rPGP asks for those as new ones). Nor a smart card's
  // PIN: one saved and changed since would cost a try each time.
  if (context == nullptr || context->IsAskForNew() ||
      context->ShouldConfirm() || context->IsCardPin()) {
    return {};
  }
  const auto key = context->GetKey();
  if (key == nullptr || key->Fingerprint().isEmpty()) return {};
  return PassphraseEntryName(key->Fingerprint());
}

void PassphraseBroker::withdraw() {
  if (showing_ == Showing::kNATIVE) Unlock().dismiss_prompt();
  if (showing_ == Showing::kBIOMETRIC) Unlock().cancel_check();
  showing_ = Showing::kNONE;
}

void PassphraseBroker::present_front() {
  const auto front = pending_.empty() ? QSharedPointer<GpgPassphraseContext>()
                                      : pending_.front();
  if (front == shown_for_ && showing_ != Showing::kNONE) return;
  withdraw();
  shown_for_ = front;
  if (front == nullptr || closed_) return;

  const auto& platform = Unlock();
  const auto entry = entry_for(front);
  if (!entry.isEmpty() && !front->IsPreWasBad() &&
      platform.biometric_available() && platform.has_secret(entry)) {
    showing_ = Showing::kBIOMETRIC;
    const auto key = front->GetKey();
    const BiometricTexts texts{
        tr("Unlock the key"),
        key != nullptr
            ? KeyLine(*front) + QStringLiteral(" (") + key->ID() + ')'
            : QString(),
        tr("Use passphrase")};
    platform.open(
        entry, texts,
        [this, guard = QPointer(this), front, entry](BiometricResult opened) {
          if (guard == nullptr || shown_for_ != front ||
              showing_ != Showing::kBIOMETRIC) {
            return;
          }
          showing_ = Showing::kNONE;
          switch (opened.status) {
            case BiometricStatus::kOK: {
              auto* queue = OperationQueue::Instance();
              const auto operation = queue != nullptr ? queue->CurrentId() : 0;
              if (operation != 0) vault_answers_.push_back({operation, entry});
              answer_front(std::move(opened.secret));
              return;
            }
            case BiometricStatus::kCANCELLED:
              cancel();
              return;
            case BiometricStatus::kINVALIDATED:
              ask_typed(front,
                        tr("Your biometrics changed, so biometric unlock "
                           "was turned off for this key. Enter the "
                           "passphrase."));
              break;
            default:
              ask_typed(front, {});
              break;
          }
          emit SignalCurrentChanged();
        });
    return;
  }
  ask_typed(front, {});
}

void PassphraseBroker::ask_typed(
    const QSharedPointer<GpgPassphraseContext>& context, const QString& error) {
  const auto& platform = Unlock();
  if (!platform.has_native_prompt()) {
    showing_ = Showing::kSHEET;
    return;
  }
  // A passphrase being chosen is typed twice, and checked by the dialog.
  const bool choosing = context->ShouldConfirm();

  auto* queue = OperationQueue::Instance();
  const auto operation = queue != nullptr ? queue->CurrentId() : 0;
  const auto entry = entry_for(context);
  const auto key = context->GetKey();

  SecretPromptSpec spec;
  spec.title =
      choosing ? tr("Choose a passphrase") : tr("Enter the passphrase");
  spec.purpose =
      choosing ? PurposeOfNew(*context, operation) : PurposeOf(operation);
  // A key is shown by itself, as the key lists show it.
  if (key != nullptr) {
    spec.key_name =
        Shell::KeyNameWithNickname(context->GetChannel(), key.get());
    spec.key_email = key->Email();
    spec.key_id = key->ID();
  } else if (!choosing) {
    spec.message = Shell::DescribePassphrasePurpose(false, false, {});
  }
  if (choosing) {
    spec.repeat = tr("Repeat the passphrase");
    spec.mismatch = Shell::DescribePassphraseEntryProblem(
                        Shell::PassphraseEntryProblem::kMismatch)
                        .text;
  }
  if (!error.isEmpty()) {
    spec.error = error;
  } else if (context->IsPreWasBad()) {
    spec.error = Shell::PassphraseRetryLine();
  }
  spec.label = tr("Passphrase");
  spec.show = tr("Show passphrase");
  spec.ok = tr("OK");
  spec.cancel = tr("Cancel");
  // Saved only for a key, after an operation it unlocked has succeeded;
  // never one being chosen, which nothing has opened yet. Nor while key work
  // runs beside the operation (a key change, which asks too): its prompts
  // cannot be told from the operation's, and how it ended is not the
  // operation's.
  if (!choosing && !entry.isEmpty() && operation != 0 &&
      !KeyActionsController::AnyRunning() && platform.biometric_available()) {
    spec.remember = tr("Unlock with biometrics next time");
  }

  showing_ = Showing::kNATIVE;
  platform.show_prompt(spec, [this, guard = QPointer(this), context, entry,
                              operation](SecretPromptAnswer answer) {
    if (guard == nullptr || shown_for_ != context ||
        showing_ != Showing::kNATIVE) {
      return;
    }
    showing_ = Showing::kNONE;
    if (!answer.secret.has_value()) {
      cancel();
      return;
    }
    if (operation != 0) drop_superseded_saves(operation, entry);
    if (answer.remember && !entry.isEmpty() && operation != 0) {
      pending_saves_.push_back(
          {operation, entry, KeyLine(*context), *answer.secret});
    }
    answer_front(answer.secret);
  });
}

void PassphraseBroker::drop_superseded_saves(int operation,
                                             const QString& entry) {
  // Asked again within one operation, what was typed before did not open
  // what it was asked for: the same key asked again after it was turned
  // down, or, in a decryption, the next key tried after one that failed.
  // Saved, it would be handed to the engine next time, and fail.
  auto* queue = OperationQueue::Instance();
  const auto* record =
      queue != nullptr ? queue->Log()->Find(operation) : nullptr;
  const bool decrypting =
      record != nullptr && record->params.op == QLatin1String("decrypt");
  pending_saves_.erase(
      std::remove_if(pending_saves_.begin(), pending_saves_.end(),
                     [&](const PendingSave& save) {
                       return save.operation == operation &&
                              (decrypting || save.entry == entry);
                     }),
      pending_saves_.end());
}

void PassphraseBroker::OperationEnded(int id, OperationPhase phase,
                                      const QString& reason) {
  // A saved passphrase the engine turned down: changed elsewhere since.
  for (auto it = vault_answers_.begin(); it != vault_answers_.end();) {
    if (it->operation != id) {
      ++it;
      continue;
    }
    if (reason == QStringLiteral("bad_passphrase")) {
      Unlock().forget_secret(it->entry);
      emit SignalNotice(
          tr("The saved passphrase no longer works, so "
             "biometric unlock was turned off for this key."));
    }
    it = vault_answers_.erase(it);
  }

  for (auto it = pending_saves_.begin(); it != pending_saves_.end();) {
    if (it->operation != id) {
      ++it;
      continue;
    }
    if (phase == OperationPhase::kDONE && !closed_) {
      Unlock().seal(it->entry, it->secret,
                    {tr("Turn on biometric unlock"), it->key, tr("Not now")},
                    [guard = QPointer(this)](BiometricResult sealed) {
                      if (guard == nullptr) return;
                      if (sealed.status == BiometricStatus::kOK) {
                        emit guard->SignalNotice(
                            tr("Biometric unlock is on for this key."));
                      }
                    });
    }
    it = pending_saves_.erase(it);
  }
}

void PassphraseBroker::update_secure_window() {
  if (pending_.empty()) {
    secure_.reset();
    return;
  }
  if (secure_ == nullptr) {
    secure_ = std::make_unique<SecureWindowScope>(PrimaryWindow());
  }
}

}  // namespace GpgFrontend::Mobile
