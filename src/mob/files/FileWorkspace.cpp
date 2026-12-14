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

#include "files/FileWorkspace.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QMimeDatabase>
#include <QPointer>
#include <QRegularExpression>
#include <QSet>
#include <algorithm>

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/profile/ProfileSession.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"
#include "crypto/ContentKind.h"
#include "crypto/FileCrypto.h"
#include "crypto/OperationQueue.h"
#include "crypto/ResultPresenter.h"
#include "files/FileOperations.h"
#include "files/FolderArchive.h"
#include "files/ShareRetentionStore.h"
#include "lifecycle/AppLifecycle.h"
#include "plat/common/PlatformFolder.h"
#include "plat/common/PlatformShare.h"
#include "shell/result_analyse/GpgOpResultInfo.h"
#include "shell/result_analyse/GpgOperaOutcome.h"
#include "shell/rules/FileNameRules.h"
#include "shell/rules/FileOperationRules.h"
#include "shell/rules/FileOutputRules.h"
#include "shell/rules/KeyPackageImportRules.h"

namespace GpgFrontend::Mobile {

namespace {

QPointer<FileWorkspace> g_instance;

/// The operations by name, in FileWorkspace::Op's order: what a record
/// stores and what a retry reads back.
auto OpNames() -> const QStringList& {
  static const QStringList kNames = {
      QStringLiteral("encrypt"), QStringLiteral("decrypt"),
      QStringLiteral("sign"), QStringLiteral("verify")};
  return kNames;
}

auto OpName(int op) -> QString { return OpNames().value(op); }

/// What a folder is packed into, as Settings chooses: ZIP unless TAR is.
auto ChosenFolderArchiveFormat() -> FolderArchiveFormat {
  if (!ProfileSession::Loaded()) return FolderArchiveFormat::kZip;
  return FolderArchiveFormatNamed(
      SettingItems::kFolderArchiveFormat.Read(GetSettings()));
}

/// How large the document at @p url is, and whether it can be read at all.
auto Probe(const QUrl& url) -> std::pair<bool, qint64> {
  QFile file(LocalOrContent(url));
  if (!file.open(QIODevice::ReadOnly)) return {false, 0};
  return {true, file.size()};
}

/// One document however it was reached: picked alone (".../document/ID")
/// or inside a picked folder (".../tree/T/document/ID") its URL differs,
/// its provider and document id do not.
auto DocumentKey(const QUrl& url) -> QString {
  if (url.scheme() != QStringLiteral("content")) return url.toString();
  const auto path = url.path(QUrl::FullyEncoded);
  const auto at = path.lastIndexOf(QStringLiteral("/document/"));
  if (at < 0) return url.toString();
  return url.host() + QLatin1Char('|') + path.mid(at + 10);
}

/// A file found in a folder, looked at off the interface thread.
/// What @p entry holds, and how that is known.
template <typename E>
void SetContent(E& entry, const FileKind& kind) {
  entry.content = kind.kind;
  entry.content_confirmed = kind.confirmed;
  entry.content_refuted = kind.refuted;
}

/// @p report for one part of a longer job: what is done of the part, as
/// the share of the whole from @p from to @p to.
auto ShareOfProgress(const std::function<void(qint64, qint64)>& report,
                     double from, double to)
    -> std::function<void(qint64, qint64)> {
  return [report, from, to](qint64 done, qint64 total) {
    if (!report || total <= 0) return;
    constexpr qint64 kScale = 1000;
    const auto part = std::clamp(
        static_cast<double>(done) / static_cast<double>(total), 0.0, 1.0);
    report(static_cast<qint64>((from + ((to - from) * part)) * kScale), kScale);
  };
}

}  // namespace

FileWorkspace::FileWorkspace(OperationQueue* queue, AppLifecycle* lifecycle,
                             QObject* parent)
    : QAbstractListModel(parent), queue_(queue) {
  // A document can go away while the application is in the background.
  if (lifecycle != nullptr) {
    // Off the interface thread: every picked document is opened again,
    // and a cloud provider may fetch it first.
    connect(lifecycle, &AppLifecycle::SignalResumed, this,
            &FileWorkspace::recheck_off_thread);
  }
  if (queue != nullptr) {
    connect(queue, &OperationQueue::SignalFinished, this,
            &FileWorkspace::dropped);
  }
}

// The outputs go with their entries (StagedFile); what still waits or runs
// goes with the workspace, which hears nothing more of it.
FileWorkspace::~FileWorkspace() {
  // A kept file outlives the workspace: its entry goes, its file stays.
  for (auto& entry : entries_) {
    if (entry->kept) entry->file.Release();
  }
  // Nobody is left to hear how they went: a folder being packed, an
  // archive being extracted into a picked folder, stop (and undo).
  pack_stop_->store(true);
  extract_stop_->store(true);
  // A hash under way stops at its next chunk; the pool waits for it.
  cancelHash();
  hash_pool_.waitForDone();
  if (queue_ != nullptr) {
    disconnect(queue_, nullptr, this, nullptr);
    queue_->ForgetOwner(this);
  }
}

auto FileWorkspace::KeepsFiles() -> bool {
  if (!ProfileSession::Loaded()) return SettingItems::kKeepFiles.Default();
  return SettingItems::kKeepFiles.Read(GetSettings());
}

void FileWorkspace::OpenKept(const QString& root) {
  if (root.isEmpty()) return;
  // Already open there: listed once.
  if (kept_ != nullptr && kept_->Root() == QDir::cleanPath(root)) return;
  KeptStore store(root);
  if (!KeepsFiles()) {
    // Kept by an earlier run, when Settings still kept files: they go now,
    // as staged ones always did.
    store.Clear();
    kept_.reset();
    return;
  }
  kept_ = std::make_unique<KeptStore>(root);
  for (const auto& record : kept_->Load()) {
    auto entry = std::make_unique<Entry>();
    entry->id = next_id_++;
    entry->name = unique_name(record.name);
    entry->origin = record.origin == QStringLiteral("shared")
                        ? QStringLiteral("shared")
                        : QStringLiteral("made");
    entry->file = StagedFile(kept_->Root() + QLatin1Char('/') + record.path);
    entry->kept = true;
    entry->size = QFileInfo(entry->file.Path()).size();
    SetContent(*entry, ClassifyFileOf(entry->name, entry->file.Path()));
    entry->plaintext = record.plaintext;
    entry->operation = record.operation;
    entry->made_by = record.made_by;
    entry->saved_name = record.saved_name;
    entry->result = record.result;
    entry->added =
        record.added.isValid() ? record.added : QDateTime::currentDateTimeUtc();
    if (entry->origin == QStringLiteral("made")) {
      entry->state = QStringLiteral("done");
    }
    insert(std::move(entry));
  }
  emit SignalUnsavedChanged();
}

auto FileWorkspace::keeping() const -> bool {
  return kept_ != nullptr && KeepsFiles();
}

void FileWorkspace::save_kept() {
  if (kept_ == nullptr) return;
  QList<KeptRecord> records;
  const QDir root(kept_->Root());
  for (const auto& entry : entries_) {
    // One still arriving is recorded once it has: until then it is nobody's.
    if (!entry->kept || entry->file.Empty() || entry->progress >= 0) continue;
    records << KeptRecord{
        .path = root.relativeFilePath(entry->file.Path()),
        .name = entry->name,
        .origin = entry->origin,
        .operation = entry->operation,
        .made_by = entry->made_by,
        .plaintext = entry->plaintext,
        .saved_name = entry->saved_name,
        .added = entry->added,
        .result = entry->result,
    };
  }
  if (!kept_->Save(records)) {
    qWarning() << "the kept files' index could not be written";
  }
}

void FileWorkspace::SetInstance(FileWorkspace* instance) {
  g_instance = instance;
}

auto FileWorkspace::create(QQmlEngine*, QJSEngine*) -> FileWorkspace* {
  QJSEngine::setObjectOwnership(g_instance, QJSEngine::CppOwnership);
  return g_instance;
}

auto FileWorkspace::Instance() -> FileWorkspace* { return g_instance; }

auto FileWorkspace::rowCount(const QModelIndex& parent) const -> int {
  return parent.isValid() ? 0 : static_cast<int>(entries_.size());
}

auto FileWorkspace::roleNames() const -> QHash<int, QByteArray> {
  return {
      {kIdRole, "fileId"},           {kNameRole, "name"},
      {kSizeRole, "size"},           {kKindRole, "kind"},
      {kPlaintextRole, "plaintext"}, {kSourceIdRole, "sourceId"},
      {kOperationRole, "operation"}, {kMadeByRole, "madeBy"},
      {kStateRole, "phase"},         {kResultRole, "result"},
      {kSelectedRole, "chosen"},     {kAvailableRole, "available"},
      {kSavedNameRole, "savedName"}, {kOriginRole, "origin"},
      {kContentRole, "content"},     {kProgressRole, "progress"},
      {kFolderRole, "isFolder"},     {kFileCountRole, "fileCount"},
      {kActivityRole, "activity"},   {kKeptRole, "kept"},
  };
}

auto FileWorkspace::data(const QModelIndex& index, int role) const -> QVariant {
  if (!index.isValid() || index.row() >= rowCount()) return {};
  const auto& entry = *entries_.at(index.row());
  switch (role) {
    case kIdRole:
      return entry.id;
    case kNameRole:
    case Qt::DisplayRole:
      return entry.name;
    case kSizeRole:
      return entry.size;
    case kKindRole:
      return entry.origin == QStringLiteral("made")
                 ? QStringLiteral("output")
                 : QStringLiteral("external");
    case kPlaintextRole:
      return entry.plaintext;
    case kSourceIdRole:
      return entry.source_id;
    case kOperationRole:
      return entry.operation;
    case kMadeByRole:
      return entry.made_by;
    case kStateRole:
      return entry.state;
    case kResultRole:
      return entry.result;
    case kSelectedRole:
      return entry.selected;
    case kAvailableRole:
      return entry.available;
    case kSavedNameRole:
      return entry.saved_name;
    case kOriginRole:
      return entry.origin;
    case kContentRole:
      return entry.content;
    case kProgressRole:
      return entry.progress;
    case kFolderRole:
      return entry.folder;
    case kFileCountRole:
      return entry.file_count;
    case kActivityRole:
      return entry.activity;
    case kKeptRole:
      return entry.kept;
    default:
      return {};
  }
}

auto FileWorkspace::Busy() const -> bool {
  return running_.has_value() || !waiting_.empty() || extracting_ >= 0;
}

auto FileWorkspace::Count() const -> int { return rowCount(); }

auto FileWorkspace::SelectedCount() const -> int {
  return static_cast<int>(
      std::count_if(entries_.begin(), entries_.end(),
                    [](const auto& entry) { return entry->selected; }));
}

auto FileWorkspace::SortKey() const -> QString { return sort_key_; }

void FileWorkspace::SetSortKey(const QString& key) {
  if (key == sort_key_ || !QStringList{"added", "name", "size"}.contains(key)) {
    return;
  }
  sort_key_ = key;
  beginResetModel();
  std::stable_sort(
      entries_.begin(), entries_.end(),
      [this](const auto& a, const auto& b) { return before(*a, *b); });
  endResetModel();
  emit SignalSortChanged();
}

auto FileWorkspace::CanShare() const -> bool { return GpgFrontend::CanShare(); }

auto FileWorkspace::addFiles(const QList<QUrl>& urls) -> QVariantList {
  QVariantList ids;
  for (const auto& url : urls) {
    if (url.isEmpty()) continue;
    const auto key = DocumentKey(url);
    const auto known = std::find_if(
        entries_.begin(), entries_.end(), [&key](const auto& entry) {
          return !entry->url.isEmpty() && DocumentKey(entry->url) == key;
        });
    if (known != entries_.end()) {
      // Picked again: looked at again, as it may have changed or come back
      // since (relink()); a file being worked on is left as it is.
      auto& entry = **known;
      ids << entry.id;
      if (!is_running(entry.id) && entry.state != QStringLiteral("queued")) {
        std::tie(entry.available, entry.size) = Probe(url);
        SetContent(entry, ClassifyFileOf(entry.name, LocalOrContent(url)));
        changed(entry.id, {kAvailableRole, kSizeRole, kContentRole});
      }
      continue;
    }

    auto entry = std::make_unique<Entry>();
    entry->id = next_id_++;
    ids << entry->id;
    entry->url = url;
    // Two files of one name from two folders are told apart, as shared
    // files and outputs are: a signature is never paired with the wrong one
    // by name, and a save never writes both into one document.
    entry->name = unique_name(DisplayName(url));
    std::tie(entry->available, entry->size) = Probe(url);
    // What it holds, by its name and its first bytes, as a file made here.
    SetContent(*entry, ClassifyFileOf(entry->name, LocalOrContent(url)));
    entry->added = QDateTime::currentDateTimeUtc();
    insert(std::move(entry));
  }
  return ids;
}

void FileWorkspace::addFolder(const QUrl& folder) {
  if (folder.isEmpty()) return;
  QPointer<FileWorkspace> self(this);
  auto found = QSharedPointer<std::optional<FolderTree>>::create();
  // Walked off the interface thread: a large tree takes a while to list.
  auto* task = new Thread::Task(
      [folder, found](const DataObjectPtr&) -> int {
        *found = FolderTreeOf(folder);
        return 0;
      },
      "mobile_add_folder", TransferParams(),
      [self, folder, found](int, const DataObjectPtr&) {
        if (self == nullptr) return;
        if (!found->has_value()) {
          emit self->folderAdded(-1, QStringLiteral("unreadable"));
          return;
        }
        const auto& tree = **found;
        if (tree.truncated) {
          emit self->folderAdded(-1, QStringLiteral("too_large"));
          return;
        }
        qint64 size = 0;
        int files = 0;
        for (const auto& node : tree.nodes) {
          if (node.folder) continue;
          size += node.size;
          ++files;
        }
        // Picked again: what it holds now.
        const auto key = DocumentKey(folder);
        for (const auto& entry : self->entries_) {
          if (!entry->folder || DocumentKey(entry->url) != key) continue;
          entry->size = size;
          entry->file_count = files;
          entry->available = true;
          self->changed(entry->id, {kSizeRole, kFileCountRole, kAvailableRole});
          emit self->folderAdded(entry->id, {});
          return;
        }
        auto entry = std::make_unique<Entry>();
        entry->id = self->next_id_++;
        entry->url = folder;
        entry->folder = true;
        entry->name = self->unique_name(
            tree.name.isEmpty() ? QStringLiteral("folder") : tree.name);
        entry->size = size;
        entry->file_count = files;
        entry->added = QDateTime::currentDateTimeUtc();
        const auto id = entry->id;
        self->insert(std::move(entry));
        emit self->folderAdded(id, {});
      });
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);
}

auto FileWorkspace::receiveFiles(const QList<QUrl>& urls) -> QVariantList {
  QVariantList ids;
  auto* staging = FileStagingArea();
  if (staging == nullptr) return ids;
  QPointer<FileWorkspace> self(this);
  for (const auto& url : urls) {
    if (url.isEmpty()) continue;
    auto entry = std::make_unique<Entry>();
    entry->id = next_id_++;
    entry->origin = QStringLiteral("shared");
    entry->name = unique_name(DisplayName(url));
    SetContent(*entry, FileKind{ClassifyFileName(entry->name)});
    entry->available = false;
    entry->progress = 0;
    entry->kept = keeping();
    entry->file = StagedFile(entry->kept ? kept_->NewPath(entry->name)
                                         : staging->NewPath(entry->name));
    entry->added = QDateTime::currentDateTimeUtc();
    const auto id = entry->id;
    const auto name = entry->name;
    const auto path = entry->file.Path();
    ids << id;
    insert(std::move(entry));

    CopyOffThread(
        LocalOrContent(url), path, kMaxStagedInputSize, this,
        [self, id, name, path](CopyOutcome copied) {
          auto* entry = self->find(id);
          if (entry == nullptr) return;
          // The copy is over either way.
          entry->progress = -1;
          if (copied != CopyOutcome::kCopied) {
            self->remove({id});
            emit self->SignalReceiveFailed(name,
                                           copied == CopyOutcome::kTooLarge);
            return;
          }
          entry->available = true;
          entry->size = QFileInfo(path).size();
          SetContent(*entry, ClassifyFileOf(entry->name, path));
          self->changed(
              id, {kAvailableRole, kProgressRole, kSizeRole, kContentRole});
          if (entry->kept) self->save_kept();
        },
        [self, id](qint64 copied, qint64 total) {
          self->copying(id, copied, total);
        });
  }
  return ids;
}

auto FileWorkspace::allowsEntries(const QString& op,
                                  const QVariantList& entries) const -> bool {
  std::optional<Shell::FileOperation> kind;
  if (op == QStringLiteral("encrypt") || op == QStringLiteral("encrypt_sign") ||
      op == QStringLiteral("symmetric")) {
    kind = Shell::FileOperation::kEncrypt;
  } else if (op == QStringLiteral("sign")) {
    kind = Shell::FileOperation::kSign;
  } else if (op == QStringLiteral("decrypt") ||
             op == QStringLiteral("decrypt_verify")) {
    kind = Shell::FileOperation::kDecrypt;
  } else if (op == QStringLiteral("verify")) {
    kind = Shell::FileOperation::kVerify;
  }
  if (!kind) return false;
  QList<Shell::FileOperand> operands;
  for (const auto& value : entries) {
    const auto entry = value.toMap();
    const auto folder = entry.value(QStringLiteral("isFolder")).toBool();
    operands.append({.name = entry.value(QStringLiteral("name")).toString(),
                     .is_file = !folder,
                     .is_dir = folder});
  }
  return Shell::FileOperationAllowed(*kind, operands);
}

auto FileWorkspace::readable_now(int id) const -> bool {
  const auto* entry = find(id);
  return entry != nullptr && entry->available && !is_running(id) &&
         entry->state != QStringLiteral("queued") &&
         entry->state != QStringLiteral("running") && entry->progress < 0;
}

auto FileWorkspace::pairFor(int id) const -> QVariantMap {
  int signature = -1;
  int original = -1;
  QString signature_how;
  QString original_how;
  const auto answer = [&](bool unique, bool inline_signed) -> QVariantMap {
    return {{QStringLiteral("signatureId"), signature},
            {QStringLiteral("originalId"), original},
            {QStringLiteral("signatureHow"), signature_how},
            {QStringLiteral("originalHow"), original_how},
            {QStringLiteral("unique"), unique},
            {QStringLiteral("inline"), inline_signed}};
  };
  const auto* file = find(id);
  if (file == nullptr) return answer(false, false);

  // The data and its signature in one file, verified alone.
  const auto as_inline = [&]() {
    signature = id;
    return answer(readable_now(id), true);
  };
  // Every file of one of @p names; two of one name ("name (2).ext") both,
  // so which is meant is never taken as known.
  const auto find_all = [this](const QStringList& names) {
    QList<int> ids;
    for (const auto& name : names) {
      for (const auto& value : idsNamed(name)) {
        if (!ids.contains(value.toInt())) ids << value.toInt();
      }
    }
    return ids;
  };

  const auto match = Shell::MatchVerifyFile(file->name);
  const auto made_sign = file->made_by == QStringLiteral("sign");
  // What the desktop takes for one by its name (.gpg, .pgp).
  if (!made_sign && match.role == Shell::VerifyFileRole::kCombined) {
    return as_inline();
  }
  QList<int> found;
  if (made_sign) {
    signature = id;
    if (find(file->source_id) != nullptr) {
      original = file->source_id;
      original_how = QStringLiteral("linked");
    }
  } else if (match.role == Shell::VerifyFileRole::kSignature) {
    // A message in its first bytes (signed in the clear, or encrypted) is
    // verified alone, whatever file is named like the data it would be a
    // signature of.
    if (file->content == QStringLiteral("message")) return as_inline();
    signature = id;
    found = find_all(match.partner_names);
    if (!found.isEmpty()) {
      original = found.first();
      original_how = QStringLiteral("suggested");
    }
  } else {
    original = id;
    if (const auto made = signatureOf(id); made >= 0) {
      signature = made;
      signature_how = QStringLiteral("linked");
    } else {
      found = find_all(match.partner_names);
      if (!found.isEmpty()) {
        signature = found.first();
        signature_how = QStringLiteral("suggested");
      }
    }
  }
  const auto linked = signature_how == QStringLiteral("linked") ||
                      original_how == QStringLiteral("linked");
  const auto unique = signature >= 0 && original >= 0 &&
                      signature != original && (linked || found.size() == 1) &&
                      readable_now(signature) && readable_now(original);
  return answer(unique, false);
}

auto FileWorkspace::readableUrl(int id) const -> QUrl {
  const auto* entry = find(id);
  if (entry == nullptr || entry->folder || !entry->available ||
      entry->progress >= 0) {
    return {};
  }
  return entry->url.isEmpty() ? QUrl::fromLocalFile(entry->file.Path())
                              : entry->url;
}

auto FileWorkspace::isArchive(int id) const -> bool {
  const auto* entry = find(id);
  if (entry == nullptr || entry->folder || entry->progress >= 0) return false;
  return LooksLikeFolderArchive(entry->ReadPath());
}

auto FileWorkspace::folderOutputName(const QString& name) const -> QString {
  const auto suffix = FolderArchiveSuffix(ChosenFolderArchiveFormat());
  if (name.isEmpty()) return QStringLiteral(".%1.gpg").arg(suffix);
  return QFileInfo(SetExtensionOfOutputFileForArchive(
                       name, GpgOperation::kENCRYPT, false, suffix))
      .fileName();
}

auto FileWorkspace::extract(int id, const QUrl& folder) -> bool {
  auto* entry = find(id);
  auto* staging = FileStagingArea();
  if (entry == nullptr || entry->folder || folder.isEmpty() ||
      staging == nullptr || extracting_ >= 0 || is_running(id) ||
      entry->state == QStringLiteral("queued") || entry->progress >= 0) {
    return false;
  }
  const auto was = Busy();
  extracting_ = id;
  extract_stop_ = std::make_shared<std::atomic_bool>(false);
  entry->activity = QStringLiteral("extracting");
  entry->progress = 0;
  changed(id, {kActivityRole, kProgressRole});
  busy_changed(was);

  const auto archive = entry->ReadPath();
  // The new folder is named as the archive, without ".zip" or ".tar".
  auto name = entry->name;
  if (name.endsWith(QStringLiteral(".tar"), Qt::CaseInsensitive) ||
      name.endsWith(QStringLiteral(".zip"), Qt::CaseInsensitive)) {
    name.chop(4);
  } else if (const auto dot = name.lastIndexOf(QLatin1Char('.')); dot > 0) {
    name.truncate(dot);
  }
  const auto staging_dir = staging->NewPath(QStringLiteral("extracted"));
  auto outcome = QSharedPointer<FolderExtractResult>::create();
  QPointer<FileWorkspace> self(this);
  const auto report = progress_reporter(self, id);
  auto* task = new Thread::Task(
      [archive, folder, name, staging_dir, outcome, stop = extract_stop_,
       report](const DataObjectPtr&) -> int {
        // A picked document is a content:// URL, which the archive reader
        // cannot open: copied in first, as an operation's input is.
        auto readable = archive;
        // Told apart by its bytes, so its name needs no suffix.
        const auto copy = staging_dir + QStringLiteral(".archive");
        auto extracting = report;
        if (archive.startsWith(QStringLiteral("content:"))) {
          // The copy moves the archive's bytes once more: a third of the
          // way, the extraction the rest.
          const auto copied =
              CopyLimited(archive, copy, kMaxStagedInputSize,
                          ShareOfProgress(report, 0.0, 1.0 / 3), stop.get());
          if (copied != CopyOutcome::kCopied) {
            // Stopped: no reason, as for one stopped while it unpacks.
            outcome->cancelled = stop->load();
            if (!outcome->cancelled) {
              outcome->reason =
                  copied == CopyOutcome::kTooLarge
                      ? tr("The file is too large to work on here.")
                      : tr("The file could not be read.");
            }
            QDir().rmdir(QFileInfo(staging_dir).absolutePath());
            return 0;
          }
          readable = copy;
          extracting = ShareOfProgress(report, 1.0 / 3, 1.0);
        }
        *outcome =
            ExtractArchiveToFolder(readable, folder, name, staging_dir,
                                   kMaxStagedInputSize, *stop, extracting);
        QFile::remove(copy);
        // The staging area's own directory for it.
        QDir().rmdir(QFileInfo(staging_dir).absolutePath());
        return 0;
      },
      "mobile_extract_archive", TransferParams(),
      [self, id, outcome](int, const DataObjectPtr&) {
        if (self == nullptr) return;
        const auto was = self->Busy();
        self->extracting_ = -1;
        if (auto* entry = self->find(id); entry != nullptr) {
          entry->activity.clear();
          entry->progress = -1;
          self->changed(id, {kActivityRole, kProgressRole});
        }
        self->busy_changed(was);
        emit self->extracted(id, outcome->ok, outcome->folder_name,
                             outcome->reason, outcome->files);
      });
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);
  return true;
}

auto FileWorkspace::verifyMatch(const QString& name) const -> QVariantMap {
  const auto match = Shell::MatchVerifyFile(name);
  QString role;
  switch (match.role) {
    case Shell::VerifyFileRole::kCombined:
      role = QStringLiteral("combined");
      break;
    case Shell::VerifyFileRole::kSignature:
      role = QStringLiteral("signature");
      break;
    case Shell::VerifyFileRole::kData:
      role = QStringLiteral("data");
      break;
  }
  return {{QStringLiteral("role"), role},
          {QStringLiteral("partners"), match.partner_names}};
}

void FileWorkspace::remove(const QVariantList& ids) {
  const auto was = Busy();
  bool selection = false;
  bool kept = false;
  for (const auto& value : ids) {
    const auto id = value.toInt();
    if (is_running(id)) continue;
    // Still being copied in: the copy would recreate its file after it was
    // removed, and nobody would remove that one. Being copied out (saved,
    // shared): the copy would find nothing to read.
    if (const auto* arriving = find(id);
        arriving != nullptr &&
        (arriving->progress >= 0 || arriving->reading > 0)) {
      continue;
    }

    // What waits for it waits no longer.
    for (auto it = waiting_.begin(); it != waiting_.end();) {
      if (it->second.id == id || it->second.other == id) {
        if (it->second.id != id) {
          if (auto* source = find(it->second.id); source != nullptr) {
            source->state = QStringLiteral("idle");
            changed(source->id, {kStateRole});
          }
        }
        const auto op_id = it->first;
        it = waiting_.erase(it);
        if (queue_ != nullptr) queue_->Cancel(op_id, QStringLiteral("removed"));
      } else {
        ++it;
      }
    }

    const auto row = row_of(id);
    if (row < 0) continue;
    selection = selection || entries_.at(row)->selected;
    kept = kept || entries_.at(row)->kept;
    beginRemoveRows({}, row, row);
    // An output's file is deleted with it, a kept one too; an added
    // document is only forgotten.
    entries_.erase(entries_.begin() + row);
    endRemoveRows();
  }
  if (kept) save_kept();
  emit SignalCountChanged();
  emit SignalUnsavedChanged();
  if (selection) emit SignalSelectionChanged();
  busy_changed(was);
}

void FileWorkspace::clear() {
  QVariantList ids;
  for (const auto& entry : entries_) ids << entry->id;
  remove(ids);
}

auto FileWorkspace::encrypt(const QVariantList& ids,
                            const QStringList& recipients,
                            const QString& signer, bool symmetric) -> bool {
  if (!symmetric && recipients.isEmpty()) return false;
  Job job;
  job.op = Op::kEncrypt;
  job.symmetric = symmetric;
  if (!symmetric) {
    job.recipients = recipients;
    job.signer = signer;
  }
  return enqueue(ids, job) != 0;
}

auto FileWorkspace::decrypt(const QVariantList& ids, bool verify) -> bool {
  Job job;
  job.op = Op::kDecrypt;
  job.verify = verify;
  return enqueue(ids, job) != 0;
}

auto FileWorkspace::sign(const QVariantList& ids, const QString& signer)
    -> bool {
  Job job;
  job.op = Op::kSign;
  job.signer = signer;
  return enqueue(ids, job) != 0;
}

auto FileWorkspace::verify(int signature_id, int data_id) -> bool {
  if (find(signature_id) == nullptr) return false;
  // Detached: two files, each in the list, the data there to be read now
  // (not a folder, not still arriving or worked on), as the signature is
  // checked when it is queued.
  if (data_id >= 0 && (signature_id == data_id || find(data_id) == nullptr ||
                       find(data_id)->folder || !readable_now(data_id))) {
    return false;
  }
  Job job;
  job.op = Op::kVerify;
  job.other = data_id;
  return enqueue({signature_id}, job) != 0;
}

void FileWorkspace::cancelQueued(int batch_id) {
  const auto was = Busy();
  const auto of_batch = batch_id > 0 && queue_ != nullptr
                            ? queue_->Log()->IdsOfBatch(batch_id)
                            : QList<int>{};
  const auto in_scope = [&](int op_id) {
    return batch_id <= 0 || of_batch.contains(op_id);
  };
  // A folder being packed for the running operation has not reached the
  // engine yet, so it can stop; an archive being extracted only when every
  // batch is stopped (it belongs to none).
  if (running_.has_value() && in_scope(running_->op_id)) {
    pack_stop_->store(true);
  }
  if (batch_id <= 0) extract_stop_->store(true);
  std::map<int, Job> waiting;
  for (auto it = waiting_.begin(); it != waiting_.end();) {
    if (in_scope(it->first)) {
      waiting.insert(*it);
      it = waiting_.erase(it);
    } else {
      ++it;
    }
  }
  for (const auto& [op_id, job] : waiting) {
    if (auto* entry = find(job.id); entry != nullptr) {
      entry->state = QStringLiteral("cancelled");
      entry->result = {{QStringLiteral("cancelled"), true}};
      changed(job.id, {kStateRole, kResultRole});
    }
    if (queue_ != nullptr) queue_->Cancel(op_id, QStringLiteral("stopped"));
  }
  busy_changed(was);
}

auto FileWorkspace::retry(int op_id) -> QString {
  int batch = 0;
  return retry_into(op_id, batch);
}

auto FileWorkspace::retry_into(int op_id, int& batch) -> QString {
  const auto* record = queue_ != nullptr ? queue_->Log()->Find(op_id) : nullptr;
  if (record == nullptr || record->surface != OperationSurface::kFILES ||
      record->targets.isEmpty()) {
    return QStringLiteral("unknown");
  }
  const auto op = OpNames().indexOf(record->params.op);
  if (op < 0) return QStringLiteral("unknown");

  const auto id = record->targets.first().file_id;
  auto* entry = find(id);
  if (entry == nullptr) return QStringLiteral("missing");
  Job job;
  job.op = static_cast<Op>(op);
  job.recipients = record->params.recipients;
  job.signer = record->params.signer;
  job.symmetric = record->params.symmetric;
  job.verify = record->params.verify;
  if (job.op == Op::kVerify && record->targets.size() >= 2) {
    job.other = record->targets.at(1).file_id;
    const auto* data = find(job.other);
    if (data == nullptr) return QStringLiteral("missing");
    if (!data->available) return QStringLiteral("unavailable");
  }
  if (!entry->available) return QStringLiteral("unavailable");
  if (entry->state == QStringLiteral("queued") || is_running(id)) {
    return QStringLiteral("busy");
  }
  const auto into = enqueue({id}, job, batch);
  if (into == 0) return QStringLiteral("busy");
  batch = into;
  return {};
}

auto FileWorkspace::retryFailed(int batch_id) -> int {
  if (queue_ == nullptr) return 0;
  int queued = 0;
  // One batch again, shown as one, as the first time.
  int batch = 0;
  for (const auto op_id : queue_->Log()->IdsOfBatch(batch_id)) {
    const auto* record = queue_->Log()->Find(op_id);
    if (record == nullptr || (record->phase != OperationPhase::kFAILED &&
                              record->phase != OperationPhase::kCANCELLED)) {
      continue;
    }
    if (retry_into(op_id, batch).isEmpty()) ++queued;
  }
  return queued;
}

auto FileWorkspace::relink(int id, const QUrl& url) -> bool {
  auto* entry = find(id);
  if (entry == nullptr || entry->url.isEmpty() || url.isEmpty() ||
      is_running(id)) {
    return false;
  }
  entry->url = url;
  // Its own name is not taken from it again by the file itself.
  entry->name.clear();
  entry->name = unique_name(DisplayName(url));
  std::tie(entry->available, entry->size) = Probe(url);
  SetContent(*entry, ClassifyFileOf(entry->name, LocalOrContent(url)));
  changed(id, {kNameRole, kAvailableRole, kSizeRole, kContentRole});
  return true;
}

void FileWorkspace::dropped(int op_id) {
  const auto it = waiting_.find(op_id);
  if (it == waiting_.end()) return;
  const auto was = Busy();
  const auto job = it->second;
  waiting_.erase(it);
  if (auto* entry = find(job.id); entry != nullptr) {
    entry->state = QStringLiteral("cancelled");
    entry->result = {{QStringLiteral("cancelled"), true}};
    changed(job.id, {kStateRole, kResultRole});
  }
  busy_changed(was);
}

void FileWorkspace::saveAs(int id, const QUrl& url) {
  const auto* entry = find(id);
  // Not while it is still arriving from a share: half of it would be saved.
  if (entry == nullptr || is_running(id) || !entry->available ||
      entry->progress >= 0) {
    emit SignalSaved(id, false);
    return;
  }
  const auto from = entry->ReadPath();
  QPointer<FileWorkspace> self(this);
  const auto saved_name = DisplayName(url);
  reading(id, +1);
  CopyOffThread(from, LocalOrContent(url), std::numeric_limits<qint64>::max(),
                this, [self, id, saved_name](CopyOutcome copied) {
                  const auto saved = copied == CopyOutcome::kCopied;
                  self->reading(id, -1);
                  // The name the picker gave it, which may not be the one
                  // offered: a folder that has one already numbers it.
                  if (auto* entry = saved ? self->find(id) : nullptr;
                      entry != nullptr) {
                    entry->saved_name = saved_name;
                    self->changed(id, {kSavedNameRole});
                    emit self->SignalUnsavedChanged();
                    if (entry->kept) self->save_kept();
                  }
                  emit self->SignalSaved(id, saved);
                });
}

void FileWorkspace::share(int id) { hand_off(id, false); }

void FileWorkspace::openWith(int id) { hand_off(id, true); }

auto FileWorkspace::takenIn(const QVariantList& ids, const QUrl& folder) const
    -> QStringList {
  const auto names = FolderDocumentNames(folder);
  QStringList taken;
  if (!names) return taken;
  for (const auto& value : ids) {
    const auto* entry = find(value.toInt());
    if (entry != nullptr && names->contains(entry->name)) taken << entry->name;
  }
  return taken;
}

void FileWorkspace::saveAll(const QVariantList& ids, const QUrl& folder,
                            const QString& taken) {
  const auto names = FolderDocumentNames(folder).value_or(QStringList());
  std::vector<Save> saves;
  int skipped = 0;
  int failed = 0;
  for (const auto& value : ids) {
    const auto* entry = find(value.toInt());
    if (entry == nullptr || !entry->available || is_running(entry->id) ||
        entry->progress >= 0) {
      ++failed;
      continue;
    }
    const auto there = names.contains(entry->name);
    if (there && taken == QStringLiteral("skip")) {
      ++skipped;
      continue;
    }
    saves.push_back(
        {entry->id, folder, there && taken == QStringLiteral("replace")});
  }
  save_next(std::move(saves), 0, 0, skipped, failed);
}

void FileWorkspace::save_next(std::vector<Save> saves, size_t next, int saved,
                              int skipped, int failed) {
  if (next >= saves.size()) {
    emit SignalSavedAll(saved, skipped, failed);
    return;
  }
  const auto save = saves.at(next);
  const auto* entry = find(save.id);
  // One at a time, the document made only when its turn comes: a file let
  // go of in the meantime leaves no empty document behind.
  if (entry == nullptr || !entry->available || entry->progress >= 0) {
    save_next(std::move(saves), next + 1, saved, skipped, failed + 1);
    return;
  }
  QPointer<FileWorkspace> self(this);
  reading(save.id, +1);
  SaveIntoFolder(
      entry->ReadPath(), save.folder, entry->name, save.replace, this,
      [self, saves = std::move(saves), next, saved, skipped,
       failed](const QUrl& where) mutable {
        const auto& save = saves.at(next);
        self->reading(save.id, -1);
        const auto copied = !where.isEmpty();
        if (auto* entry = copied ? self->find(save.id) : nullptr;
            entry != nullptr) {
          entry->saved_name = DisplayName(where);
          self->changed(save.id, {kSavedNameRole});
          emit self->SignalUnsavedChanged();
          if (entry->kept) self->save_kept();
        }
        self->save_next(std::move(saves), next + 1, saved + (copied ? 1 : 0),
                        skipped, failed + (copied ? 0 : 1));
      });
}

void FileWorkspace::hand_off(int id, bool open) {
  QPointer<FileWorkspace> self(this);
  const auto report = [self, open](int id, const QString& outcome) {
    if (self == nullptr) return;
    if (open) {
      emit self->SignalOpened(id, outcome);
    } else {
      emit self->SignalShared(id, outcome);
    }
  };
  if (!GpgFrontend::CanShare()) {
    report(id, QStringLiteral("unsupported"));
    return;
  }
  const auto* entry = find(id);
  auto* staging = FileStagingArea();
  if (entry == nullptr || !shareable(*entry) || staging == nullptr ||
      SharedFileStore() == nullptr) {
    report(id, QStringLiteral("failed"));
    return;
  }

  // The store takes a copy, so the file stays here whatever becomes of the
  // share; a picked document's own URI is never handed on.
  const auto name = entry->name;
  const auto plaintext = entry->plaintext;
  const auto copy = staging->NewPath(name);
  reading(id, +1);
  CopyOffThread(
      entry->ReadPath(), copy, std::numeric_limits<qint64>::max(), this,
      [self, report, id, name, plaintext, copy, open](CopyOutcome copied) {
        if (self != nullptr) self->reading(id, -1);
        auto* store = SharedFileStore();
        if (copied != CopyOutcome::kCopied || store == nullptr) {
          QFile::remove(copy);
          report(id, QStringLiteral("failed"));
          return;
        }

        // The next share is one of the store's chances to clean up.
        const auto now = QDateTime::currentDateTimeUtc();
        store->Cleanup(now);
        const auto retained = store->Retain(copy, name, plaintext, now);
        if (!retained) {
          QFile::remove(copy);
          report(id, QStringLiteral("failed"));
          return;
        }

        const auto mime =
            QMimeDatabase().mimeTypeForFile(retained->path).name();
        const auto hand = open ? OpenFile : ShareFile;
        hand(
            retained->path, mime, {},
            [report, id,
             retained_id = retained->id](const ShareResult& result) {
              // Shown to no one: nothing needs keeping for a receiver.
              if (result.outcome == ShareOutcome::kFailed ||
                  result.outcome == ShareOutcome::kUnsupported) {
                if (auto* store = SharedFileStore(); store != nullptr) {
                  store->Drop(retained_id);
                }
              }
              report(id, ShareOutcomeName(result.outcome));
            });
      });
}

auto FileWorkspace::shareable(const Entry& entry) const -> bool {
  // A folder is not one file; one still arriving is not all here yet.
  return !entry.folder && entry.available && entry.progress < 0 &&
         (!entry.url.isEmpty() || !entry.file.Empty());
}

auto FileWorkspace::shareableCount(const QVariantList& ids) const -> int {
  int count = 0;
  for (const auto& value : ids) {
    const auto* entry = find(value.toInt());
    if (entry != nullptr && shareable(*entry)) ++count;
  }
  return count;
}

void FileWorkspace::shareAll(const QVariantList& ids) {
  if (!GpgFrontend::CanShare()) {
    emit SignalSharedAll(QStringLiteral("unsupported"), 0,
                         static_cast<int>(ids.size()));
    return;
  }
  struct Item {
    int id = 0;
    QString name;
    bool plaintext = false;
    QString from;
    QString copy;
    bool copied = false;
  };
  auto* staging = FileStagingArea();
  auto items = QSharedPointer<QList<Item>>::create();
  int skipped = 0;
  for (const auto& value : ids) {
    const auto* entry = find(value.toInt());
    if (entry == nullptr || !shareable(*entry) || staging == nullptr) {
      ++skipped;
      continue;
    }
    items->append({entry->id, entry->name, entry->plaintext, entry->ReadPath(),
                   staging->NewPath(entry->name)});
  }
  if (items->isEmpty() || SharedFileStore() == nullptr) {
    emit SignalSharedAll(QStringLiteral("failed"), 0, skipped);
    return;
  }

  // Copied off the interface thread, one after another (a picked document
  // may be fetched by its provider first), then handed over in one sheet.
  for (const auto& item : *items) reading(item.id, +1);
  QPointer<FileWorkspace> self(this);
  auto* task = new Thread::Task(
      [items](const DataObjectPtr&) -> int {
        for (auto& item : *items) {
          item.copied = CopyLimited(item.from, item.copy,
                                    std::numeric_limits<qint64>::max()) ==
                        CopyOutcome::kCopied;
        }
        return 0;
      },
      "mobile_share_files", TransferParams(),
      [self, items, skipped](int, const DataObjectPtr&) {
        if (self != nullptr) {
          for (const auto& item : *items) self->reading(item.id, -1);
        }
        auto* store = SharedFileStore();
        const auto now = QDateTime::currentDateTimeUtc();
        if (store != nullptr) store->Cleanup(now);
        QStringList paths;
        QStringList retained_ids;
        QSet<QString> mimes;
        int missed = skipped;
        for (const auto& item : *items) {
          const auto retained =
              item.copied && store != nullptr
                  ? store->Retain(item.copy, item.name, item.plaintext, now)
                  : std::nullopt;
          if (!retained) {
            QFile::remove(item.copy);
            ++missed;
            continue;
          }
          paths << retained->path;
          retained_ids << retained->id;
          mimes.insert(QMimeDatabase().mimeTypeForFile(retained->path).name());
        }
        if (paths.isEmpty()) {
          if (self != nullptr) {
            emit self->SignalSharedAll(QStringLiteral("failed"), 0, missed);
          }
          return;
        }
        // One type for all, or any: a receiver filters by it.
        const auto mime =
            mimes.size() == 1 ? *mimes.cbegin() : QStringLiteral("*/*");
        const auto count = static_cast<int>(paths.size());
        ShareFiles(
            paths, mime, {},
            [self, retained_ids, count, missed](const ShareResult& result) {
              const auto shown = result.outcome != ShareOutcome::kFailed &&
                                 result.outcome != ShareOutcome::kUnsupported;
              // Shown to no one: nothing needs keeping for a receiver.
              if (!shown) {
                auto* store = SharedFileStore();
                for (const auto& retained_id : retained_ids) {
                  if (store == nullptr) break;
                  store->Drop(retained_id);
                }
              }
              if (self != nullptr) {
                emit self->SignalSharedAll(ShareOutcomeName(result.outcome),
                                           shown ? count : 0, missed);
              }
            });
      });
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);
}

void FileWorkspace::refreshAvailability() {
  for (const auto& entry : entries_) {
    // Still being copied in: not there yet, and not gone either.
    if (entry->progress >= 0 && entry->origin == QStringLiteral("shared")) {
      continue;
    }
    // A folder is walked again when it is encrypted, which says whether it
    // can still be read.
    if (entry->folder) continue;
    bool available = false;
    qint64 size = entry->size;
    if (entry->url.isEmpty()) {
      available = QFile::exists(entry->file.Path());
    } else {
      std::tie(available, size) = Probe(entry->url);
      if (!available) size = entry->size;
    }
    if (available != entry->available || size != entry->size) {
      entry->available = available;
      entry->size = size;
      changed(entry->id, {kAvailableRole, kSizeRole});
    }
  }
}

void FileWorkspace::recheck_off_thread() {
  struct Look {
    int id;
    QUrl url;
    QString path;
    bool available = false;
    qint64 size = 0;
  };
  auto looks = QSharedPointer<std::vector<Look>>::create();
  for (const auto& entry : entries_) {
    if (entry->progress >= 0 && entry->origin == QStringLiteral("shared")) {
      continue;
    }
    if (entry->folder) continue;
    looks->push_back({entry->id, entry->url,
                      entry->url.isEmpty() ? entry->file.Path() : QString(),
                      false, entry->size});
  }
  if (looks->empty()) return;
  QPointer<FileWorkspace> self(this);
  auto* task = new Thread::Task(
      [looks](const DataObjectPtr&) -> int {
        for (auto& look : *looks) {
          if (look.url.isEmpty()) {
            look.available = QFile::exists(look.path);
          } else {
            const auto [available, size] = Probe(look.url);
            look.available = available;
            if (available) look.size = size;
          }
        }
        return 0;
      },
      "mobile_recheck_files", TransferParams(),
      [self, looks](int, const DataObjectPtr&) {
        if (self == nullptr) return;
        for (const auto& look : *looks) {
          // Found again: what it is now, not what it was when looked at.
          auto* entry = self->find(look.id);
          if (entry == nullptr || entry->url != look.url) continue;
          if (look.available != entry->available || look.size != entry->size) {
            entry->available = look.available;
            entry->size = look.size;
            self->changed(entry->id, {kAvailableRole, kSizeRole});
          }
        }
      });
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);
}

void FileWorkspace::setSelected(int id, bool selected) {
  auto* entry = find(id);
  if (entry == nullptr || entry->selected == selected) return;
  entry->selected = selected;
  changed(id, {kSelectedRole});
  emit SignalSelectionChanged();
}

void FileWorkspace::selectAll() { select_every(true); }

void FileWorkspace::clearSelection() { select_every(false); }

void FileWorkspace::select(const QVariantList& ids) {
  QSet<int> chosen;
  for (const auto& id : ids) chosen.insert(id.toInt());
  select_every(true, &chosen);
}

void FileWorkspace::select_every(bool selected, const QSet<int>* only) {
  // One change for the lot: a page that reads the selection again on every
  // change would otherwise read it once per file, a thousand times over.
  int first = -1;
  int last = -1;
  for (int row = 0; row < rowCount(); ++row) {
    auto& entry = *entries_.at(row);
    if (entry.selected == selected) continue;
    if (only != nullptr && !only->contains(entry.id)) continue;
    entry.selected = selected;
    if (first < 0) first = row;
    last = row;
  }
  if (first < 0) return;
  emit dataChanged(index(first), index(last), {kSelectedRole});
  emit SignalSelectionChanged();
}

auto FileWorkspace::selectedIds() const -> QVariantList {
  QVariantList ids;
  for (const auto& entry : entries_) {
    if (entry->selected) ids << entry->id;
  }
  return ids;
}

auto FileWorkspace::entry(int id) const -> QVariantMap {
  const auto row = row_of(id);
  if (row < 0) return {};
  QVariantMap map;
  const auto at = index(row);
  const auto names = roleNames();
  for (auto it = names.begin(); it != names.end(); ++it) {
    map.insert(QString::fromLatin1(it.value()), data(at, it.key()));
  }
  return map;
}

auto FileWorkspace::typeOf(int id) const -> QVariantMap {
  const auto* entry = find(id);
  if (entry == nullptr) return {};
  const QFileInfo info(entry->name);
  QString kind;
  bool verified = false;
  QString mime;
  if (entry->folder) {
    kind = QStringLiteral("folder");
    verified = true;
  } else if (IsOpenPGPArchiveFile(info)) {
    // What it decrypts to is told only once it is decrypted; its bytes can
    // at most say it is OpenPGP data.
    kind = QStringLiteral("archive");
    verified =
        entry->content_confirmed && entry->content == QStringLiteral("message");
  } else if (!entry->content.isEmpty()) {
    kind = entry->content;
    verified = entry->content_confirmed;
    if (!verified && info.suffix().toLower() == QStringLiteral("asc")) {
      kind = QStringLiteral("armored");
    }
  } else if (entry->content_refuted) {
    kind = QStringLiteral("not_openpgp");
  } else if (const auto suffix = info.suffix().toLower();
             suffix == QStringLiteral("tar") ||
             suffix == QStringLiteral("zip")) {
    kind = suffix;
    // Its first bytes read as an archive's: they say so, though extracting
    // still checks every entry.
    verified = isArchive(id);
  } else {
    const auto type = QMimeDatabase().mimeTypeForFile(
        entry->name, QMimeDatabase::MatchExtension);
    if (!type.isDefault()) mime = type.comment();
  }
  return {{QStringLiteral("kind"), kind},
          {QStringLiteral("verified"), verified},
          {QStringLiteral("mime"), mime}};
}

auto FileWorkspace::idAt(int row) const -> int {
  return row >= 0 && row < rowCount() ? entries_.at(row)->id : -1;
}

auto FileWorkspace::rowOf(int id) const -> int { return row_of(id); }

auto FileWorkspace::idNamed(const QString& name) const -> int {
  for (const auto& entry : entries_) {
    if (entry->name == name) return entry->id;
  }
  return -1;
}

auto FileWorkspace::keyPackageCompanions(const QString& name) const
    -> QStringList {
  return {Shell::KeyPackageImportKeyFileFor(name),
          Shell::KeyPackageImportPlainKeyFileFor(name)};
}

auto FileWorkspace::idsNamed(const QString& name) const -> QVariantList {
  QVariantList ids;
  if (name.isEmpty()) return ids;
  if (const auto exact = idNamed(name); exact >= 0) ids << exact;
  // As unique_name() names a second file of the same name.
  const auto dot = name.lastIndexOf(QLatin1Char('.'));
  const auto base = dot > 0 ? name.left(dot) : name;
  const auto extension = dot > 0 ? name.mid(dot) : QString();
  const QRegularExpression apart(
      QStringLiteral("^%1 \\(\\d+\\)%2$")
          .arg(QRegularExpression::escape(base),
               QRegularExpression::escape(extension)));
  for (const auto& entry : entries_) {
    if (entry->name != name && apart.match(entry->name).hasMatch()) {
      ids << entry->id;
    }
  }
  return ids;
}

auto FileWorkspace::signatureOf(int id) const -> int {
  for (const auto& entry : entries_) {
    if (entry->made_by == QStringLiteral("sign") && entry->source_id == id) {
      return entry->id;
    }
  }
  return -1;
}

namespace {

/// Made here and never saved; with @p temporary_only, not kept either.
template <typename Entry>
auto IsUnsaved(const Entry& entry, bool temporary_only) -> bool {
  return entry.origin == QStringLiteral("made") && entry.saved_name.isEmpty() &&
         !(temporary_only && entry.kept);
}

}  // namespace

auto FileWorkspace::unsavedIds(bool temporary_only) const -> QVariantList {
  QVariantList ids;
  for (const auto& entry : entries_) {
    if (IsUnsaved(*entry, temporary_only)) ids << entry->id;
  }
  return ids;
}

auto FileWorkspace::UnsavedCount() const -> int {
  return static_cast<int>(std::count_if(
      entries_.begin(), entries_.end(),
      [](const auto& entry) { return IsUnsaved(*entry, false); }));
}

auto FileWorkspace::TemporaryCount() const -> int {
  return static_cast<int>(
      std::count_if(entries_.begin(), entries_.end(),
                    [](const auto& entry) { return IsUnsaved(*entry, true); }));
}

void FileWorkspace::hash(int id) {
  const auto ticket = ++*hash_ticket_;
  const auto* entry = find(id);
  if (entry == nullptr || entry->folder) {
    emit hashReady(id, {}, QStringLiteral("missing"));
    return;
  }
  const auto path = entry->ReadPath();
  hash_pool_.setMaxThreadCount(1);
  QPointer<FileWorkspace> self(this);
  hash_pool_.start([self, id, path, ticket, current = hash_ticket_]() {
    // Asked again, or no longer wanted: nothing to report.
    const auto wanted = [&current, ticket]() {
      return current->load() == ticket;
    };
    const auto digest = Sha256OfFile(path, wanted);
    if (!wanted()) return;
    QMetaObject::invokeMethod(
        QCoreApplication::instance(),
        [self, id, digest, ticket, current]() {
          if (self == nullptr || current->load() != ticket) return;
          emit self->hashReady(id, digest.sha256, digest.error);
        },
        Qt::QueuedConnection);
  });
}

void FileWorkspace::cancelHash() { ++*hash_ticket_; }

auto FileWorkspace::find(int id) const -> Entry* {
  const auto row = row_of(id);
  return row < 0 ? nullptr : entries_.at(row).get();
}

auto FileWorkspace::row_of(int id) const -> int {
  for (size_t row = 0; row < entries_.size(); ++row) {
    if (entries_[row]->id == id) return static_cast<int>(row);
  }
  return -1;
}

void FileWorkspace::changed(int id, const QList<int>& roles) {
  const auto row = row_of(id);
  if (row < 0) return;
  emit dataChanged(index(row), index(row), roles);
}

auto FileWorkspace::before(const Entry& a, const Entry& b) const -> bool {
  if (sort_key_ == QStringLiteral("name")) {
    const auto order = a.name.localeAwareCompare(b.name);
    if (order != 0) return order < 0;
  } else if (sort_key_ == QStringLiteral("size")) {
    if (a.size != b.size) return a.size > b.size;
  }
  // Newest first, also among equals.
  if (a.added != b.added) return a.added > b.added;
  return a.id > b.id;
}

void FileWorkspace::reading(int id, int change) {
  if (auto* entry = find(id); entry != nullptr) {
    entry->reading = std::max(0, entry->reading + change);
  }
}

void FileWorkspace::insert(std::unique_ptr<Entry> entry) {
  int row = 0;
  while (row < rowCount() && !before(*entry, *entries_.at(row))) ++row;
  beginInsertRows({}, row, row);
  entries_.insert(entries_.begin() + row, std::move(entry));
  endInsertRows();
  emit SignalCountChanged();
  emit SignalUnsavedChanged();
}

auto FileWorkspace::is_running(int id) const -> bool {
  return running_.has_value() && (running_->id == id || running_->other == id);
}

auto FileWorkspace::unique_name(const QString& name) const -> QString {
  const auto taken = [this](const QString& candidate) {
    return std::any_of(
        entries_.begin(), entries_.end(),
        [&candidate](const auto& entry) { return entry->name == candidate; });
  };
  if (!taken(name)) return name;
  for (int n = 2;; ++n) {
    const auto candidate = NumberedFileName(name, n);
    if (!taken(candidate)) return candidate;
  }
}

void FileWorkspace::busy_changed(bool was) {
  if (Busy() != was) emit SignalBusyChanged();
}

auto FileWorkspace::enqueue(const QVariantList& ids, Job job, int batch)
    -> int {
  auto* queue = queue_.data();
  if (queue == nullptr) return 0;
  const auto was = Busy();
  int into = 0;
  for (const auto& value : ids) {
    auto* entry = find(value.toInt());
    // Not one still arriving or being extracted: its copy would be taken
    // half made, or its progress taken from under the extraction.
    if (entry == nullptr || !entry->available || entry->progress >= 0 ||
        entry->state == QStringLiteral("queued") || is_running(entry->id)) {
      continue;
    }
    job.id = entry->id;
    entry->state = QStringLiteral("queued");
    entry->operation = OpName(static_cast<int>(job.op));
    entry->result.clear();
    changed(entry->id, {kStateRole, kOperationRole, kResultRole});

    OperationQueue::Request request;
    request.owner = this;
    request.surface = OperationSurface::kFILES;
    request.params.op = entry->operation;
    request.params.recipients = job.recipients;
    request.params.signer = job.signer;
    request.params.symmetric = job.symmetric;
    request.params.verify = job.verify;
    request.targets = {
        OperationTarget{entry->id, entry->name, QString::number(entry->size)}};
    if (const auto* data = find(job.other); data != nullptr) {
      request.targets << OperationTarget{data->id, data->name,
                                         QString::number(data->size)};
    }
    request.batch_id = batch;
    request.run = [this, job](int op_id) mutable {
      job.op_id = op_id;
      start(job);
    };
    // It may start, and even end, before Submit() returns: only a job still
    // waiting is kept here.
    const auto op_id = queue->Submit(std::move(request));
    if (op_id == 0) {
      entry->state = QStringLiteral("cancelled");
      entry->result = {{QStringLiteral("cancelled"), true}};
      changed(entry->id, {kStateRole, kResultRole});
      continue;
    }
    if (batch == 0) batch = op_id;
    into = batch;
    if (const auto* record = queue->Log()->Find(op_id);
        record != nullptr && record->phase == OperationPhase::kQUEUED) {
      job.op_id = op_id;
      waiting_[op_id] = job;
    }
  }
  busy_changed(was);
  return into;
}

void FileWorkspace::start(Job next) {
  waiting_.erase(next.op_id);
  running_ = next;

  auto* entry = find(running_->id);
  if (entry == nullptr || FileStagingArea() == nullptr) {
    fail(tr("The file could not be read."));
    return;
  }
  entry->state = QStringLiteral("running");
  changed(entry->id, {kStateRole});

  const auto job = *running_;
  QPointer<FileWorkspace> self(this);
  // A folder is only ever encrypted, as one archive.
  if (entry->folder && running_->op != Op::kEncrypt) {
    fail(tr("A folder can only be encrypted."));
    return;
  }
  stage(*entry, job_input_, [self, job](bool staged, const QString& in) {
    if (self == nullptr) return;
    if (!staged && self->stage_stopped_) {
      self->end({{QStringLiteral("cancelled"), true}}, false, false);
      return;
    }
    if (!staged) {
      self->fail(self->stage_problem_.isEmpty()
                     ? tr("The file could not be read.")
                     : self->stage_problem_);
      return;
    }
    // An inline signed file is verified alone, as any other operation runs.
    if (job.op != Op::kVerify || job.other < 0) {
      self->run(job, in, {});
      return;
    }
    const auto* data = self->find(job.other);
    if (data == nullptr) {
      self->fail(tr("The signed file is no longer in the list."));
      return;
    }
    self->stage(*data, self->job_other_,
                [self, job, in](bool staged, const QString& other) {
                  if (self == nullptr) return;
                  if (!staged) {
                    self->fail(tr("The signed file could not be read."));
                    return;
                  }
                  self->run(job, in, other);
                });
  });
}

void FileWorkspace::stage(const Entry& entry, StagedFile& into,
                          std::function<void(bool, const QString&)> done) {
  stage_problem_.clear();
  stage_stopped_ = false;
  if (entry.folder) {
    pack(entry, into, std::move(done));
    return;
  }
  // An output is already in the staging area, and stays put while it is
  // worked on.
  if (entry.url.isEmpty()) {
    done(!entry.file.Empty(), entry.file.Path());
    return;
  }
  into = StagedFile(FileStagingArea()->NewPath(entry.name));
  const auto path = into.Path();
  QPointer<FileWorkspace> self(this);
  CopyOffThread(
      LocalOrContent(entry.url), path, kMaxStagedInputSize, this,
      [self, id = entry.id, path, done = std::move(done)](CopyOutcome copied) {
        self->copying(id, -1, 0);
        if (copied == CopyOutcome::kTooLarge) {
          self->stage_problem_ = tr("The file is too large to work on here.");
        }
        done(copied == CopyOutcome::kCopied, path);
      },
      [self, id = entry.id](qint64 copied, qint64 total) {
        self->copying(id, copied, total);
      });
}

auto FileWorkspace::progress_reporter(QPointer<FileWorkspace> self, int id)
    -> std::function<void(qint64, qint64)> {
  // Reported through the application object, which outlives the work.
  return [self, id](qint64 done, qint64 total) {
    QMetaObject::invokeMethod(
        QCoreApplication::instance(),
        [self, id, done, total]() {
          if (self != nullptr) self->copying(id, done, total);
        },
        Qt::QueuedConnection);
  };
}

void FileWorkspace::pack(const Entry& entry, StagedFile& into,
                         std::function<void(bool, const QString&)> done) {
  // Packed into the staging area as it is now, then encrypted as any file:
  // memory holds a piece at a time, the disk the archive and its encryption.
  const auto format = ChosenFolderArchiveFormat();
  into = StagedFile(FileStagingArea()->NewPath(entry.name + QLatin1Char('.') +
                                               FolderArchiveSuffix(format)));
  const auto path = into.Path();
  const auto id = entry.id;
  const auto folder = entry.url;
  pack_stop_ = std::make_shared<std::atomic_bool>(false);
  if (auto* packing = find(id); packing != nullptr) {
    packing->activity = QStringLiteral("packing");
    changed(id, {kActivityRole});
  }
  auto outcome = QSharedPointer<FolderPackResult>::create();
  auto listed = QSharedPointer<bool>::create(false);
  QPointer<FileWorkspace> self(this);
  const auto report = progress_reporter(self, id);
  auto* task = new Thread::Task(
      [folder, path, format, outcome, listed, stop = pack_stop_,
       report](const DataObjectPtr&) -> int {
        const auto tree = FolderTreeOf(folder);
        *listed = tree.has_value();
        if (tree) {
          *outcome = PackFolderTree(*tree, path, format, kMaxStagedInputSize,
                                    *stop, report);
        }
        return 0;
      },
      "mobile_pack_folder", TransferParams(),
      [self, id, path, outcome, listed, done = std::move(done)](
          int, const DataObjectPtr&) {
        if (self == nullptr) return;
        self->copying(id, -1, 0);
        if (auto* packed = self->find(id); packed != nullptr) {
          packed->activity.clear();
          self->changed(id, {kActivityRole});
        }
        if (!*listed) {
          self->stage_problem_ =
              tr("The folder can no longer be read. Add it again.");
        } else if (outcome->cancelled) {
          self->stage_stopped_ = true;
        } else if (outcome->too_large) {
          self->stage_problem_ = tr("The folder is too large to encrypt here.");
        } else if (!outcome->unreadable.isEmpty()) {
          self->stage_problem_ = tr("“%1” in the folder could not be read.")
                                     .arg(outcome->unreadable);
        } else if (!outcome->ok) {
          self->stage_problem_ = tr("The folder could not be packed.");
        }
        done(outcome->ok, path);
      });
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);
}

void FileWorkspace::copying(int id, qint64 copied, qint64 total) {
  auto* entry = find(id);
  if (entry == nullptr) return;
  // Below zero: the size is not known yet.
  auto progress = -1.0;
  if (copied >= 0) {
    progress = total > 0 ? std::clamp(static_cast<double>(copied) /
                                          static_cast<double>(total),
                                      0.0, 1.0)
                         : 0.0;
  }
  if (progress == entry->progress) return;
  entry->progress = progress;
  changed(id, {kProgressRole});
}

void FileWorkspace::run(const Job& job, const QString& in,
                        const QString& other) {
  const auto* entry = find(job.id);
  const auto name = entry != nullptr ? entry->name : QStringLiteral("file");
  const auto finished = [this](const GpgOperaOutcome& outcome) {
    finish(outcome);
  };

  switch (job.op) {
    case Op::kEncrypt:
      // A folder: its archive's name, as pack() made it (a folder already
      // called "x.zip" is not "x.zip.zip").
      job_output_name_ =
          entry != nullptr && entry->folder
              ? QFileInfo(SetExtensionOfOutputFileForArchive(
                              name, GpgOperation::kENCRYPT, false,
                              QFileInfo(in).suffix().toLower()))
                    .fileName()
              : EncryptedName(name);
      break;
    case Op::kDecrypt:
      job_output_name_ = DecryptedName(name);
      break;
    case Op::kSign:
      job_output_name_ = SignatureName(name);
      break;
    case Op::kVerify:
      job_output_name_.clear();
      // Detached: the data, then its signature; inline: the file alone.
      if (job.other < 0) {
        VerifyStagedFile(in, {}, this, finished);
      } else {
        VerifyStagedFile(other, in, this, finished);
      }
      return;
  }

  job_output_ = StagedFile(FileStagingArea()->NewPath(job_output_name_));
  const auto out = job_output_.Path();
  switch (job.op) {
    case Op::kEncrypt:
      EncryptStagedFile(in, out, job.recipients, job.signer, this, finished);
      break;
    case Op::kDecrypt:
      DecryptStagedFile(in, out, job.verify, this, finished);
      break;
    case Op::kSign:
      SignStagedFile(in, out, job.signer, this, finished);
      break;
    case Op::kVerify:
      break;
  }
}

void FileWorkspace::finish(const GpgOperaOutcome& outcome) {
  end(PresentResult(outcome.info),
      running_.has_value() && running_->op != Op::kVerify,
      outcome.info.OutputReleasable());
}

void FileWorkspace::fail(const QString& reason) {
  // Shaped as every other result, as the core makes one for an operation that
  // never reached the engine; what went wrong is its summary.
  auto scope = GpgOperation::kNONE;
  if (running_.has_value()) {
    switch (running_->op) {
      case Op::kEncrypt:
        if (running_->symmetric) {
          scope = GpgOperation::kSYMMETRIC_ENCRYPT;
        } else if (running_->signer.isEmpty()) {
          scope = GpgOperation::kENCRYPT;
        } else {
          scope = GpgOperation::kENCRYPT_SIGN;
        }
        break;
      case Op::kDecrypt:
        scope = running_->verify ? GpgOperation::kDECRYPT_VERIFY
                                 : GpgOperation::kDECRYPT;
        break;
      case Op::kSign:
        scope = GpgOperation::kSIGN;
        break;
      case Op::kVerify:
        scope = GpgOperation::kVERIFY;
        break;
    }
  }
  auto info = MakeAbortedOpInfo(
      scope, GFError::Application(GFErrorCode::kGENERAL), QString());
  info.description = reason;
  end(PresentResult(info), false, false);
}

void FileWorkspace::end(const QVariantMap& result, bool produces,
                        bool releasable) {
  // The copies of the inputs are not needed once the operation has ended.
  job_input_.Reset();
  job_other_.Reset();
  if (!running_.has_value()) return;
  const auto job = *running_;
  running_.reset();

  const auto cancelled = result.value(QStringLiteral("cancelled")).toBool();
  const auto status = result.value(QStringLiteral("status"), -1).toInt();
  auto succeeded = !cancelled && status >= 0;
  // Kept by how making it went, as on the desktop: a file whose signature
  // fails still decrypted, and is offered with the failure said.
  const QFileInfo output(job_output_.Empty() ? QString() : job_output_.Path());
  const auto produced =
      produces && Shell::KeepsFileOutput({
                      .cancelled = cancelled,
                      .releasable = releasable,
                      .exists = output.exists(),
                      .size = output.exists() ? output.size() : 0,
                      .may_be_empty = job.op == Op::kDecrypt,
                  });
  // What it was for: an output kept is done, though a signature checked on
  // the way failed (said in its report); none, and it was not.
  if (produces) succeeded = produced;

  const auto phase = EndedPhase(cancelled, succeeded);
  auto* source = find(job.id);
  // A kept file's index records its last operation and result: one that
  // made no kept output (a verify, a failure) is saved for its own sake.
  bool save = false;
  if (source != nullptr) {
    save = source->kept;
    source->result = result;
    source->state = PhaseName(phase);
    changed(job.id, {kStateRole, kResultRole});
  }

  QList<int> output_ids;
  if (produced) {
    auto output = std::make_unique<Entry>();
    output->id = next_id_++;
    output_ids << output->id;
    output->name = unique_name(job_output_name_);
    output->origin = QStringLiteral("made");
    output->size = QFileInfo(job_output_.Path()).size();
    // Kept: moved out of the staging area into the profile's store. Where
    // that fails it stays staged, as it would have without keeping.
    if (keeping()) {
      const auto kept_path = kept_->Adopt(job_output_.Path(), output->name);
      if (!kept_path.isEmpty()) {
        job_output_.Release();
        output->file = StagedFile(kept_path);
        output->kept = true;
      }
    }
    if (!output->kept) output->file = std::move(job_output_);
    SetContent(*output, ClassifyFileOf(output->name, output->file.Path()));
    output->plaintext = job.op == Op::kDecrypt;
    output->source_id = job.id;
    output->operation = OpName(static_cast<int>(job.op));
    output->made_by = output->operation;
    output->state = QStringLiteral("done");
    output->result = result;
    output->added = QDateTime::currentDateTimeUtc();
    save = save || output->kept;
    insert(std::move(output));
  } else {
    job_output_.Reset();
  }
  job_output_name_.clear();
  if (save) save_kept();

  // Recorded before it is announced, so a page that reads the record on the
  // signal finds it ended.
  if (queue_ != nullptr) {
    queue_->Log()->SetFinished(job.op_id, phase, {}, result, output_ids);
  }
  emit SignalFinished(job.id, succeeded);

  // Last: the next operation in the queue starts here.
  if (queue_ != nullptr) {
    queue_->Complete(job.op_id, phase, result, output_ids);
  }
  if (!Busy()) emit SignalBusyChanged();
}

}  // namespace GpgFrontend::Mobile
