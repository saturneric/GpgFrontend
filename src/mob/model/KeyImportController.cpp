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

#include "model/KeyImportController.h"

#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QPointer>

#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/support/KeyImportExportOpSupport.h"
#include "core/model/DataObject.h"
#include "core/model/GpgImportInformation.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/IOUtils.h"
#include "core/utils/MemoryUtils.h"
#include "crypto/BiometricUnlock.h"
#include "model/KeyActionsController.h"
#include "shell/present/KeyImportStatus.h"

namespace GpgFrontend::Mobile {

namespace {

/// The result for a backup that brought no keys in: what it was, and the
/// words to show.
auto BackupProblemResult(Shell::KeyBackupProblem problem) -> QVariantMap {
  const auto name = problem == Shell::KeyBackupProblem::kWrongCode
                        ? QStringLiteral("wrong_code")
                        : QStringLiteral("no_keys");
  return {{QStringLiteral("problem"), name},
          {QStringLiteral("message"),
           Shell::DescribeKeyBackupProblem(problem).text}};
}

}  // namespace

KeyImportController::KeyImportController(QObject* parent) : QObject(parent) {}

auto KeyImportController::Busy() const -> bool { return busy_; }

auto KeyImportController::Result() const -> QVariantMap { return result_; }

void KeyImportController::importText(const QString& text) {
  const auto block = GFBuffer(text);
  run([block]() { return Read{.block = block}; });
}

auto KeyImportController::importClipboard() -> bool {
  auto* clipboard = QGuiApplication::clipboard();
  if (clipboard == nullptr || busy_) return false;
  auto text = clipboard->text();
  if (text.trimmed().isEmpty()) return false;
  importText(text);
  text.fill(QChar(u'\0'));
  return true;
}

void KeyImportController::importFile(const QUrl& url) {
  // A picked file is a content:// URI on Android, which QFile opens as is.
  const auto path = url.isLocalFile() ? url.toLocalFile() : url.toString();
  run([path]() -> Read {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {.problem = kUnreadable};
    // Keys, not archives: anything this large is not a key file.
    if (file.size() > kMaxKeyFileBytes) return {.problem = kTooLarge};
    auto bytes = file.read(kMaxKeyFileBytes + 1);
    if (bytes.size() > kMaxKeyFileBytes) return {.problem = kTooLarge};
    // A provider that opens but then fails to hand the bytes over.
    if (bytes.isEmpty() && file.error() != QFileDevice::NoError) {
      return {.problem = kUnreadable};
    }
    GFBuffer block(bytes);
    WipeByteArray(bytes);
    return {.block = block};
  });
}

namespace {

/// The shell's grade of a whole import, by the name the pages read.
auto ImportOutcomeName(Shell::KeyImportOutcome outcome) -> QString {
  switch (outcome) {
    case Shell::KeyImportOutcome::kSomeNotImported:
      return QStringLiteral("some_not_imported");
    case Shell::KeyImportOutcome::kCheckLimitReached:
      return QStringLiteral("check_limit_reached");
    case Shell::KeyImportOutcome::kChanged:
      return QStringLiteral("changed");
    case Shell::KeyImportOutcome::kNothingNew:
      return QStringLiteral("nothing_new");
  }
  return {};
}

}  // namespace

auto KeyImportController::DescribeImport(const GpgImportInformation& info)
    -> std::pair<QVariantMap, bool> {
  QStringList fingerprints;
  // A key already here that the import added to: a user ID, a
  // subkey, a signature (a revocation is one), as the desktop's
  // import report counts it.
  int updated = 0;
  for (const auto& key : info.imported_keys) {
    fingerprints << key.fpr;
    const auto change = Shell::KeyImportChangeOf(key.import_status);
    if (change == Shell::KeyImportChange::kUpdated) ++updated;
  }
  const int secret_added = Shell::SecretPartsAddedOf(info);
  const QVariantMap result = {
      {QStringLiteral("considered"), info.considered},
      {QStringLiteral("imported"), info.imported},
      {QStringLiteral("updated"), updated},
      {QStringLiteral("unchanged"), info.unchanged},
      {QStringLiteral("notImported"), info.not_imported},
      {QStringLiteral("checkLimitReached"), info.check_limit_reached},
      // Graded as the desktop's import report grades it: keys that did not
      // get in are said first, whatever else did.
      {QStringLiteral("outcome"),
       ImportOutcomeName(Shell::KeyImportOutcomeOf(info))},
      {QStringLiteral("secretImported"), info.secret_imported},
      {QStringLiteral("secretAdded"), secret_added},
      {QStringLiteral("fingerprints"), fingerprints},
  };
  // Anything new is shown: an update too (a revocation above all),
  // and a secret part for a key already here.
  const bool imported = info.imported > 0 || updated > 0 || secret_added > 0;
  return {result, imported};
}

void KeyImportController::run(std::function<Read()> read) {
  if (busy_) return;
  busy_ = true;
  emit SignalBusyChanged();
  // Counted as key work: a key database is not switched under an import,
  // which writes to the one it started on. Held while a backup's code is
  // asked, too: the import goes on once it is typed.
  KeyActionsController::CountRunning(+1);

  const auto channel = UsableDefaultChannelHandle();
  QPointer<KeyImportController> self(this);

  // Under the database's engine lease from the first byte read: a reload
  // cannot reclaim it under the import, and one already replaced is refused
  // before anything runs (and nothing is said to be imported).
  auto read_as = std::make_shared<int>(0);
  RunGpgOperaAsync(
      channel,
      [channel, read = std::move(read),
       read_as](const DataObjectPtr& data) -> GFError {
        const auto [block, problem] = read();
        // Not read: why, for the person (a file that could not be opened is
        // not one that holds no key).
        if (!block) {
          *read_as = problem;
          return {};
        }
        // An encrypted backup is opened with its code, asked for first.
        if (const auto backup = Shell::ReadKeyBackup(*block)) {
          data->Swap({*backup, *block});
          *read_as = kKeyBackup;
          return {};
        }
        auto info =
            KeyImportExportOperation::GetInstance(channel).ImportKey(*block);
        data->Swap({info});
        return {};
      },
      [self, channel, read_as](const GFError&, const DataObjectPtr& data) {
        const int rtn = *read_as;
        if (self == nullptr) {
          KeyActionsController::CountRunning(-1);
          return;
        }

        if (rtn == kKeyBackup && data != nullptr &&
            data->Check<Shell::KeyBackup, GFBuffer>()) {
          self->ask_backup_code(channel,
                                ExtractParams<Shell::KeyBackup>(data, 0),
                                ExtractParams<GFBuffer>(data, 1), 0);
          return;
        }

        QVariantMap result;
        bool imported = false;
        if (rtn == kUnreadable || rtn == kTooLarge) {
          result = {{QStringLiteral("problem"),
                     rtn == kTooLarge ? QStringLiteral("too_large")
                                      : QStringLiteral("unreadable")}};
        }
        if (rtn == 0 && data != nullptr &&
            data->Check<QSharedPointer<GpgImportInformation>>()) {
          const auto info =
              ExtractParams<QSharedPointer<GpgImportInformation>>(data, 0);
          if (info != nullptr) {
            std::tie(result, imported) = DescribeImport(*info);
          }
        }
        self->finish(result, imported);
      },
      "mobile_key_import", GetOpSupportRequirements<ImportKeyOpTag>());
}

void KeyImportController::ask_backup_code(int channel,
                                          const Shell::KeyBackup& backup,
                                          const GFBuffer& data, int tries) {
  const auto& platform = Unlock();
  // Nowhere to type the code: as if the person gave up.
  if (!platform.has_native_prompt || !platform.has_native_prompt()) {
    finish({{QStringLiteral("problem"), QStringLiteral("cancelled")}}, false);
    return;
  }

  const auto prompt = Shell::KeyBackupCodePrompt(backup);
  SecretPromptSpec spec;
  spec.title = prompt.title;
  spec.purpose = prompt.text;
  spec.error =
      tries > 0
          ? Shell::DescribeKeyBackupProblem(Shell::KeyBackupProblem::kWrongCode)
                .text
          : QString();
  spec.label = tr("Backup code");
  spec.show = tr("Show code");
  spec.ok = tr("Import");
  spec.cancel = tr("Cancel");
  // No "remember": a backup's code opens it once, and is not kept.

  QPointer<KeyImportController> self(this);
  platform.show_prompt(spec, [self, channel, backup, data,
                              tries](SecretPromptAnswer answer) {
    if (self == nullptr) {
      KeyActionsController::CountRunning(-1);
      return;
    }
    if (!answer.secret.has_value() || answer.secret->Empty()) {
      self->finish({{QStringLiteral("problem"), QStringLiteral("cancelled")}},
                   false);
      return;
    }
    self->open_backup(channel, backup, data, *answer.secret, tries);
  });
}

void KeyImportController::open_backup(int channel,
                                      const Shell::KeyBackup& backup,
                                      const GFBuffer& data,
                                      const GFBuffer& code, int tries) {
  QPointer<KeyImportController> self(this);
  // Under the database's engine lease, as the import that found the backup.
  RunGpgOperaAsync(
      channel,
      [channel, backup, data, code](const DataObjectPtr& out) -> GFError {
        auto opened = Shell::ImportKeyBackup(channel, backup, data, code);
        out->Swap({opened});
        return {};
      },
      [self, channel, backup, data, tries](const GFError& err,
                                           const DataObjectPtr& out) {
        if (self == nullptr) {
          KeyActionsController::CountRunning(-1);
          return;
        }
        // Refused: not a wrong code, so not asked for again.
        if (!err.Ok()) {
          self->finish({}, false);
          return;
        }
        Shell::KeyBackupImport opened{.problem =
                                          Shell::KeyBackupProblem::kWrongCode};
        if (out != nullptr && out->Check<Shell::KeyBackupImport>()) {
          opened = ExtractParams<Shell::KeyBackupImport>(out, 0);
        }

        switch (opened.problem) {
          case Shell::KeyBackupProblem::kNone: {
            if (opened.info == nullptr) {
              opened.problem = Shell::KeyBackupProblem::kNoKeys;
              break;
            }
            const auto [result, imported] = DescribeImport(*opened.info);
            self->finish(result, imported);
            return;
          }
          case Shell::KeyBackupProblem::kWrongCode:
            if (tries + 1 < kKeyBackupCodeTries) {
              self->ask_backup_code(channel, backup, data, tries + 1);
              return;
            }
            break;
          case Shell::KeyBackupProblem::kNoKeys:
            break;
        }
        self->finish(BackupProblemResult(opened.problem), false);
      },
      "mobile_key_backup_import", GetOpSupportRequirements<ImportKeyOpTag>());
}

void KeyImportController::finish(const QVariantMap& result, bool imported) {
  KeyActionsController::CountRunning(-1);
  result_ = result;
  busy_ = false;
  emit SignalResultChanged();
  emit SignalBusyChanged();
  emit SignalFinished(imported);
}

}  // namespace GpgFrontend::Mobile
