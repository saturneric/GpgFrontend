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

#include "model/KeyPackageImportController.h"

#include <QFile>
#include <QPointer>

#include "core/function/openpgp/ChannelHandle.h"
#include "core/model/GpgImportInformation.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"
#include "files/FileOperations.h"
#include "files/ScratchFiles.h"
#include "files/StagingArea.h"
#include "model/KeyActionsController.h"
#include "model/KeyImportController.h"

namespace GpgFrontend::Mobile {

namespace {

/// The cache folder the copies of picked files go to (ScratchFiles.h).
constexpr auto kScratchKind = "key-packages";

/// Runs @p work on the runner @p type, then @p done here, unless @p context
/// has gone by then.
void OffThread(QObject* context, Thread::TaskRunnerGetter::TaskRunnerType type,
               std::function<void()> work, std::function<void()> done) {
  QPointer<QObject> guard(context);
  auto* task = new Thread::Task(
      [work = std::move(work)](const DataObjectPtr&) -> int {
        work();
        return 0;
      },
      "mobile_key_package_import", TransferParams(),
      [guard, done = std::move(done)](int, const DataObjectPtr&) {
        if (guard != nullptr) done();
      });
  Thread::TaskRunnerGetter::GetInstance().GetTaskRunner(type)->PostTask(task);
}

}  // namespace

/// One picked file: its copy in the cache, its name, and what it holds.
struct KeyPackageImportController::Picked {
  Scratch scratch;  ///< the copy, removed with the last holder
  QString name;     ///< as the picker showed it
  Shell::KeyPackageImportFile file;
  KeyPackageInfo info;
};

KeyPackageImportController::KeyPackageImportController(QObject* parent)
    : QObject(parent) {}

KeyPackageImportController::~KeyPackageImportController() = default;

void KeyPackageImportController::RemoveLeftFiles() {
  RemoveScratchDirectory(QString::fromLatin1(kScratchKind));
}

auto KeyPackageImportController::Busy() const -> bool { return busy_; }

auto KeyPackageImportController::PackageName() const -> QString {
  return package_ != nullptr ? package_->name : QString{};
}

auto KeyPackageImportController::KeyFileName() const -> QString {
  if (!NeedsKeyFile())
    return plain_key_ != nullptr ? plain_key_->name : QString{};
  return key_file_ != nullptr ? key_file_->name : QString{};
}

auto KeyPackageImportController::NeedsKeyFile() const -> bool {
  return package_ == nullptr || Shell::KeyPackageNeedsKeyFile(package_->info);
}

auto KeyPackageImportController::NeedsUnlock() const -> bool {
  return package_ == nullptr || package_->info.NeedsKey();
}

auto KeyPackageImportController::PlainKeyPicked() const -> bool {
  return !NeedsKeyFile() && plain_key_ != nullptr;
}

auto KeyPackageImportController::Problem() const -> QString {
  if (!pick_problem_.isEmpty()) return pick_problem_;
  // Only what the person caused: a file not chosen yet already says so.
  for (const auto p : Shell::KeyPackageImportProblems(
           Shell::KeyPackageImportStep::kFiles, choice())) {
    if (p != Shell::KeyPackageImportProblem::kNoPackage &&
        p != Shell::KeyPackageImportProblem::kNoKeyFile) {
      return Shell::DescribeKeyPackageImportProblem(p);
    }
  }
  return {};
}

auto KeyPackageImportController::FilesReady() const -> bool {
  return package_ != nullptr &&
         Shell::CanAdvanceKeyPackageImport(Shell::KeyPackageImportStep::kFiles,
                                           choice());
}

auto KeyPackageImportController::Opened() const -> bool { return opened_; }

auto KeyPackageImportController::Keys() const -> QVariantList {
  QVariantList keys;
  const auto rows = Shell::BuildKeyPackageImportKeyRows(found_);
  for (int i = 0; i < rows.size(); ++i) {
    const auto& row = rows.at(i);
    const auto& fpr = found_.at(i).key.fpr;
    keys.append(QVariantMap{
        {QStringLiteral("fpr"), fpr},
        {QStringLiteral("name"), row.name},
        {QStringLiteral("email"), row.email},
        {QStringLiteral("id"), row.id},
        {QStringLiteral("status"), row.status},
        {QStringLiteral("alreadyPresent"), row.already_present},
        {QStringLiteral("selected"), selected_.contains(fpr)},
    });
  }
  return keys;
}

auto KeyPackageImportController::SelectedCount() const -> int {
  return static_cast<int>(selected_.size());
}

auto KeyPackageImportController::SelectionText() const -> QString {
  return Shell::DescribeKeyPackageImportSelection(
      SelectedCount(), static_cast<int>(found_.size()));
}

auto KeyPackageImportController::Unprotected() const -> bool {
  return opened_ && package_ != nullptr && package_->info.IsVersion3OrLater() &&
         package_->info.secrets_unprotected;
}

auto KeyPackageImportController::Result() const -> QVariantMap {
  return result_;
}

auto KeyPackageImportController::choice() const
    -> Shell::KeyPackageImportChoice {
  Shell::KeyPackageImportChoice choice;
  if (package_ != nullptr) {
    choice.package = package_->file;
    choice.needs_key_file = Shell::KeyPackageNeedsKeyFile(package_->info);
    choice.needs_unlock = package_->info.NeedsKey();
    choice.package_too_new = package_->info.too_new;
    choice.package_damaged = package_->info.damaged;
  }
  if (key_file_ != nullptr) choice.key_file = key_file_->file;
  // Asked for on the next step, which this choice is not used for.
  choice.pin_entered = true;
  choice.keys_selected = SelectedCount();
  return choice;
}

void KeyPackageImportController::choose(const QList<QUrl>& urls) {
  if (busy_ || urls.isEmpty()) return;

  // The names as the picker shows them, read here, where the picker is.
  QList<std::shared_ptr<Picked>> picks;
  QStringList sources;
  for (const auto& url : urls) {
    auto pick = std::make_shared<Picked>();
    pick->name = DisplayName(url);
    pick->scratch = Scratch::create(
        ScratchFile(QString::fromLatin1(kScratchKind), QStringLiteral(".bin")));
    pick->file.path = pick->scratch->path;
    picks.append(pick);
    sources.append(LocalOrContent(url));
  }

  set_busy(true);
  const int generation = ++generation_;
  // Copied in first: a document may be read only for a while, and the
  // package code reads a path.
  OffThread(
      this, Thread::TaskRunnerGetter::kTaskRunnerType_Default,
      [picks, sources]() {
        for (int i = 0; i < picks.size(); ++i) {
          auto& pick = *picks.at(i);
          const auto& from = sources.at(i);
          if (CopyLimited(from, pick.file.path, Shell::kMaxKeyPackageBytes)) {
            pick.file.is_file = true;
            pick.file.readable = true;
            pick.file.bytes = QFile(pick.file.path).size();
            pick.info = KeyPackageOperator::InspectKeyPackage(pick.file.path);
            continue;
          }
          // Refused as too large, or not read at all: the rules say which.
          QFile source(from);
          if (source.open(QIODevice::ReadOnly) &&
              source.size() > Shell::kMaxKeyPackageBytes) {
            pick.file.is_file = true;
            pick.file.readable = true;
            pick.file.bytes = source.size();
          }
        }
      },
      [this, picks, generation]() {
        set_busy(false);
        if (generation != generation_) return;
        take(picks);
      });
}

void KeyPackageImportController::take(
    const QList<std::shared_ptr<Picked>>& picks) {
  QList<Shell::KeyPackagePick> sorting;
  for (const auto& pick : picks) sorting.append({pick->name, pick->info});
  const auto chosen = package_ != nullptr
                          ? std::optional<KeyPackageInfo>(package_->info)
                          : std::nullopt;
  const auto sorted = Shell::SortKeyPackagePicks(sorting, chosen);

  drop_opened();
  pick_problem_.clear();
  switch (sorted.problem) {
    case Shell::KeyPackagePickProblem::kNone:
      break;
    case Shell::KeyPackagePickProblem::kNoPackage:
      pick_problem_ =
          tr("None of these files is a key package. Pick the .gfpack file, "
             "and its key file with it.");
      break;
    case Shell::KeyPackagePickProblem::kSeveralPackages:
      pick_problem_ = tr("Pick one key package at a time.");
      break;
    case Shell::KeyPackagePickProblem::kSeveralKeyFiles:
      pick_problem_ =
          tr("It is not clear which of these files opens the package. Pick "
             "the package and its own key file only.");
      break;
  }

  if (sorted.problem == Shell::KeyPackagePickProblem::kNone) {
    // A new package: the key files picked for the one before are not its.
    if (sorted.package >= 0) {
      package_ = picks.at(sorted.package);
      key_file_.reset();
      plain_key_.reset();
    }
    if (sorted.key_file >= 0) key_file_ = picks.at(sorted.key_file);
    if (sorted.plain_key >= 0) plain_key_ = picks.at(sorted.plain_key);
  }
  emit SignalChanged();
}

void KeyPackageImportController::open(const QString& secret) {
  if (busy_ || !FilesReady()) return;

  const auto package_path = package_->file.path;
  const auto with_nothing = !NeedsUnlock();
  const auto with_key_file = NeedsKeyFile();
  const auto key_path = key_file_ != nullptr ? key_file_->file.path : QString{};
  // What was typed: the PIN, or a plain package's key; else that key's file.
  GFBuffer typed(with_key_file ? secret : secret.trimmed());
  if (!with_key_file && typed.Empty() && plain_key_ != nullptr) {
    typed = Shell::ReadKeyPackagePlainKey(plain_key_->file.path);
  }
  if (!with_nothing && !with_key_file && !secret.trimmed().isEmpty() &&
      !Shell::IsKeyPackagePlainKeyText(secret)) {
    // The engine would read it as no key at all, and say only that the
    // package did not open.
    emit SignalOpenFailed(tr("This is not a key package key. It starts with "
                             "gfkp3: and has 64 more letters and digits."),
                          true);
    return;
  }
  if (!with_nothing && typed.Empty()) {
    emit SignalOpenFailed(Shell::DescribeKeyPackageImportProblem(
                              Shell::KeyPackageImportProblem::kNoPin),
                          true);
    return;
  }

  drop_opened();
  set_busy(true);
  const int generation = generation_;
  const auto channel = UsableDefaultChannelHandle();
  // Held by the scratch copies the work reads: a reset() meanwhile leaves
  // them in place until it is done.
  const auto holders = QList{package_, key_file_, plain_key_};

  struct Outcome {
    QString error;
    GFBuffer key_data;
  };
  auto outcome = std::make_shared<Outcome>();
  // Deliberately slow (Argon2id): on the engine's runner, as the desktop's.
  OffThread(
      this, Thread::TaskRunnerGetter::kTaskRunnerType_GPG,
      [outcome, with_nothing, with_key_file, package_path, key_path, typed,
       channel, holders]() {
        auto [error, key_data] =
            with_nothing
                ? KeyPackageOperator::OpenPublicKeyPackage(package_path)
            : with_key_file
                ? KeyPackageOperator::GetInstance(channel).OpenKeyPackage(
                      package_path, key_path, typed)
                : KeyPackageOperator::OpenKeyPackageWithSecret(package_path,
                                                               typed);
        outcome->error = error;
        outcome->key_data = key_data;
      },
      [this, outcome, generation, channel, with_key_file]() {
        set_busy(false);
        if (generation != generation_) return;

        if (!outcome->error.isEmpty()) {
          const auto failure =
              Shell::DescribeKeyPackageImportError(outcome->error);
          emit SignalOpenFailed(failure.retry_pin && !with_key_file
                                    ? tr("This key does not open the package.")
                                    : failure.message,
                                failure.retry_pin);
          return;
        }

        const auto keys =
            KeyPackageOperator::ListKeyPackageKeys(outcome->key_data);
        if (keys.isEmpty()) {
          emit SignalOpenFailed(
              Shell::DescribeKeyPackageImportError(
                  QString::fromLatin1(Shell::kKeyPackageHoldsNoKeysError))
                  .message,
              false);
          return;
        }

        key_data_ = outcome->key_data;
        found_ = Shell::ResolveKeyPackageImportKeys(channel, keys);
        selected_.clear();
        for (const auto& found : found_) selected_.append(found.key.fpr);
        opened_ = true;
        emit SignalChanged();
        emit SignalOpened();
      });
}

void KeyPackageImportController::setSelected(const QString& fpr,
                                             bool selected) {
  if (busy_ || !opened_ || selected == selected_.contains(fpr)) return;
  // Kept in the package's order, whichever way it was ticked.
  QStringList ordered;
  for (const auto& found : found_) {
    const auto& key_fpr = found.key.fpr;
    if (key_fpr == fpr ? selected : selected_.contains(key_fpr)) {
      ordered.append(key_fpr);
    }
  }
  selected_ = ordered;
  emit SignalChanged();
}

void KeyPackageImportController::selectAll(bool selected) {
  if (busy_ || !opened_) return;
  selected_.clear();
  if (selected) {
    for (const auto& found : found_) selected_.append(found.key.fpr);
  }
  emit SignalChanged();
}

void KeyPackageImportController::importSelected() {
  if (busy_ || !opened_ || selected_.isEmpty()) return;

  set_busy(true);
  // Counted as key work: a key database is not switched under an import,
  // which writes to the one it started on.
  KeyActionsController::CountRunning(+1);
  const int generation = generation_;
  const auto channel = UsableDefaultChannelHandle();
  const auto key_data = key_data_;
  const auto fprs = selected_;

  struct Outcome {
    QString error;
    QSharedPointer<GpgImportInformation> info;
  };
  auto outcome = std::make_shared<Outcome>();
  OffThread(
      this, Thread::TaskRunnerGetter::kTaskRunnerType_GPG,
      [outcome, channel, key_data, fprs]() {
        auto [error, info] =
            KeyPackageOperator::GetInstance(channel).ImportKeyPackageKeys(
                key_data, fprs);
        outcome->error = error;
        outcome->info = info;
      },
      [this, outcome, generation]() {
        KeyActionsController::CountRunning(-1);
        set_busy(false);
        if (generation != generation_) return;

        if (outcome->info == nullptr) {
          emit SignalFinished(
              false,
              Shell::DescribeKeyPackageImportError(outcome->error).message);
          return;
        }

        bool imported = false;
        std::tie(result_, imported) =
            KeyImportController::DescribeImport(*outcome->info);
        // Done with: the opened package is not kept past its import.
        drop_opened();
        emit SignalChanged();
        emit SignalResultChanged();
        emit SignalFinished(imported, {});
      });
}

void KeyPackageImportController::closePackage() {
  if (busy_ || !opened_) return;
  drop_opened();
  emit SignalChanged();
}

void KeyPackageImportController::reset() {
  // Whatever is still under way finds it was dropped, and says nothing.
  ++generation_;
  package_.reset();
  key_file_.reset();
  plain_key_.reset();
  pick_problem_.clear();
  drop_opened();
  result_.clear();
  emit SignalChanged();
  emit SignalResultChanged();
}

void KeyPackageImportController::drop_opened() {
  opened_ = false;
  key_data_ = GFBuffer{};
  found_.clear();
  selected_.clear();
}

void KeyPackageImportController::set_busy(bool busy) {
  if (busy_ == busy) return;
  busy_ = busy;
  emit SignalBusyChanged();
}

}  // namespace GpgFrontend::Mobile
