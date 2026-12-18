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

#include "ArchiveFileOperator.h"

#include <archive.h>
#include <archive_entry.h>
#include <sodium.h>

#include <algorithm>
#include <cstring>
#include <limits>
#include <optional>
#include <thread>

#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/FilesystemUtils.h"
#include "core/utils/IOUtils.h"

namespace {

/// POSIX set-user-id bit, as stored in an archive entry's permissions.
constexpr unsigned kPermSetUid = 04000;
/// POSIX set-group-id bit, as stored in an archive entry's permissions.
constexpr unsigned kPermSetGid = 02000;

/**
 * @brief Copy one entry's data, counting what actually lands on disk.
 *
 * The count comes from the data blocks rather than from the header's declared
 * size: a hostile archive is free to declare one byte and deliver a gigabyte,
 * and the ceiling has to hold against the bytes that are really written.
 *
 * @p keep_going, when set, hears the entry's bytes written after each block;
 * false stops the copy, with @p stopped set.
 */
auto CopyData(struct archive *ar, struct archive *aw, qint64 max_entry_bytes,
              qint64 remaining_total, qint64 &written,
              const std::function<bool(qint64)> &keep_going, bool &stopped)
    -> int {
  int r;
  const void *buff;
  size_t size;
  int64_t offset;

  written = 0;
  for (;;) {
    r = archive_read_data_block(ar, &buff, &size, &offset);
    if (r == ARCHIVE_EOF) return ARCHIVE_OK;
    if (r != ARCHIVE_OK) {
      LOG_W() << "archive_read_data_block() failed: "
              << archive_error_string(ar);
      return r;
    }

    written += static_cast<qint64>(size);
    if (max_entry_bytes >= 0 && written > max_entry_bytes) {
      LOG_W() << "archive entry exceeds the per-entry limit, aborting; limit: "
              << max_entry_bytes;
      return ARCHIVE_FATAL;
    }
    if (remaining_total >= 0 && written > remaining_total) {
      LOG_W() << "archive exceeds the total extraction limit, aborting";
      return ARCHIVE_FATAL;
    }

    r = archive_write_data_block(aw, buff, size, offset);
    if (r != ARCHIVE_OK) {
      LOG_W() << "archive_write_data_block() failed: "
              << archive_error_string(aw);
      return r;
    }
    if (keep_going && !keep_going(written)) {
      stopped = true;
      return ARCHIVE_FATAL;
    }
  }
}

/// The storage-shaped operations CollectData() needs, for each kind of buffer
/// an entry may be collected into.
///
/// Which buffer a caller gets is a statement about what the bytes are: a
/// secret goes to secure storage, a native image does not. The reading loop and
/// every ceiling it enforces are identical either way, so they are written
/// once and only the storage varies.
void CollectBufCreate(qint64 capacity, GpgFrontend::GFBuffer &out) {
  out = capacity > 0 ? GpgFrontend::GFBuffer(static_cast<size_t>(capacity))
                     : GpgFrontend::GFBuffer();
}
void CollectBufCreate(qint64 capacity, QByteArray &out) {
  out = capacity > 0
            ? QByteArray(static_cast<qsizetype>(capacity), Qt::Uninitialized)
            : QByteArray();
}

auto CollectBufSize(const GpgFrontend::GFBuffer &b) -> qint64 {
  return static_cast<qint64>(b.Size());
}
auto CollectBufSize(const QByteArray &b) -> qint64 {
  return static_cast<qint64>(b.size());
}

auto CollectBufData(GpgFrontend::GFBuffer &b) -> char * { return b.Data(); }
auto CollectBufData(QByteArray &b) -> char * { return b.data(); }

void CollectBufResize(GpgFrontend::GFBuffer &b, qint64 n) {
  b.Resize(static_cast<ssize_t>(n));
}
void CollectBufResize(QByteArray &b, qint64 n) {
  b.resize(static_cast<qsizetype>(n));
}

/// Abandon what was read. The secure buffer is wiped first; an ordinary one
/// holds nothing worth wiping, and pretending otherwise would suggest the
/// distinction between the two sinks is smaller than it is.
void CollectBufDiscard(GpgFrontend::GFBuffer &b) {
  b.Zeroize();
  b = GpgFrontend::GFBuffer();
}
void CollectBufDiscard(QByteArray &b) { b.clear(); }

/// Give back the slack that geometric growth left past the real length.
void CollectBufTrim(GpgFrontend::GFBuffer &b, qint64 written) {
  sodium_memzero(b.Data() + written, b.Size() - static_cast<size_t>(written));
  b.Resize(static_cast<ssize_t>(written));
}
void CollectBufTrim(QByteArray &b, qint64 written) {
  b.resize(static_cast<qsizetype>(written));
}

/// Read an entry's body into memory instead of onto the filesystem.
///
/// A deliberate mirror of CopyData(), ceilings included. Bytes that skipped the
/// accounting would make the sink an unbounded allocation driven by an
/// untrusted archive -- a zip bomb that lands in RAM rather than on disk, and
/// the memory it lands in may be locked.
template <typename Buf>
auto CollectData(struct archive *ar, qint64 max_entry_bytes,
                 qint64 remaining_total, qint64 capacity_hint, Buf &out,
                 qint64 &written) -> int {
  int r;
  const void *buff;
  size_t size;
  int64_t offset;

  written = 0;

  // Allocated once up front, sized from the entry's declared length when it has
  // one so there is nothing to abandon. For the secure buffer this also matters
  // for a second reason: what lands there is what the caller asked to keep off
  // the filesystem -- the profile's own key, in the only case in the tree --
  // and staging it in an ordinary growing QByteArray left a copy of it in every
  // block the append outgrew, which is precisely what diversion exists to
  // prevent.
  // The hint is the header's word, and a header can declare any size at all.
  // Unbounded by a limit it was an allocation of whatever the archive asked
  // for, made before a single byte arrived; past this the buffer grows only as
  // bytes really do.
  constexpr qint64 kMaxCollectPreallocation = 64LL * 1024 * 1024;
  if (max_entry_bytes >= 0) {
    capacity_hint = std::min(capacity_hint, max_entry_bytes);
  }
  if (remaining_total >= 0) {
    capacity_hint = std::min(capacity_hint, remaining_total);
  }
  capacity_hint = std::min(capacity_hint, kMaxCollectPreallocation);
  CollectBufCreate(capacity_hint, out);

  const auto give_up = [&out](int code) {
    CollectBufDiscard(out);
    return code;
  };

  for (;;) {
    r = archive_read_data_block(ar, &buff, &size, &offset);
    if (r == ARCHIVE_EOF) break;
    if (r != ARCHIVE_OK) {
      LOG_W() << "archive_read_data_block() failed: "
              << archive_error_string(ar);
      return give_up(r);
    }

    const auto filled = written;
    written += static_cast<qint64>(size);
    if (max_entry_bytes >= 0 && written > max_entry_bytes) {
      LOG_W() << "archive entry exceeds the per-entry limit, aborting; limit: "
              << max_entry_bytes;
      return give_up(ARCHIVE_FATAL);
    }
    if (remaining_total >= 0 && written > remaining_total) {
      LOG_W() << "archive exceeds the total extraction limit, aborting";
      return give_up(ARCHIVE_FATAL);
    }

    // Only when the entry lied about its size, or did not declare one -- and
    // then geometrically, never to the exact watermark. Resize() here is a
    // realloc that MOVES the contents and wipes the block it leaves behind, so
    // growing once per data block makes reading one entry quadratic. That is
    // not hypothetical: a zip written to a pipe cannot back-patch its local
    // headers, so its entries declare no size at all, and a few-megabyte
    // module binary arrives in hundreds of blocks each of which recopied and
    // re-wiped everything read so far. Verifying a 3 MiB package took close to
    // five seconds before this.
    if (CollectBufSize(out) < written) {
      constexpr qint64 kFirstCollectCapacity = 64 * 1024;
      auto capacity = CollectBufSize(out);
      capacity = std::max(capacity, kFirstCollectCapacity);
      while (capacity < written) capacity *= 2;

      // No point reserving past a ceiling this entry is not allowed to cross.
      if (max_entry_bytes >= 0 && capacity > max_entry_bytes) {
        capacity = max_entry_bytes;
      }
      if (remaining_total >= 0 && capacity > remaining_total) {
        capacity = remaining_total;
      }
      capacity = std::max(capacity, written);

      CollectBufResize(out, capacity);
    }
    std::memcpy(CollectBufData(out) + filled, buff, size);
  }

  if (CollectBufSize(out) > written) CollectBufTrim(out, written);
  return ARCHIVE_OK;
}

/// How much of a file is moved into the archive at a time.
constexpr qint64 kArchiveCopyChunk = 256 * 1024;

/// True when the entry is one of the types no caller has any use for.
auto IsRefusedEntryType(mode_t filetype) -> bool {
  return filetype != AE_IFREG && filetype != AE_IFDIR && filetype != AE_IFLNK;
}

/// Whether libarchive's name for the zip entry it just read ("ZIP 2.0
/// (deflation)") says it is stored or deflated: the two methods a folder's zip
/// is written with, and the only ones read from one.
auto IsPlainZipMethod(const char *format_name) -> bool {
  const auto name = QByteArray(format_name == nullptr ? "" : format_name);
  return name.endsWith("(uncompressed)") || name.endsWith("(deflation)");
}

/// The form two entry names share when one file system would store them as
/// one file: case folded, Unicode-normalised (macOS does not tell NFC from
/// NFD), and without the trailing periods and spaces Windows drops.
auto CollisionKey(const QString &relative_path) -> QString {
  auto parts = relative_path.normalized(QString::NormalizationForm_C)
                   .toCaseFolded()
                   .split('/');
  for (auto &part : parts) {
    while (part.endsWith('.') || part.endsWith(' ')) part.chop(1);
  }
  return parts.join('/');
}

/// Whether a symbolic link at @p link_path (archive-relative, normalised) that
/// points at @p target resolves to somewhere inside the extraction root.
///
/// Decided on the names alone, conservatively. An absolute target is out. A
/// ".." may only lead the target, and only as far up as the link's own
/// directories go: those are real directories this extraction created, since
/// nothing is written through a link. A ".." after a name is refused outright,
/// because that name may itself be a link and its parent is then somewhere
/// else entirely.
auto SymlinkStaysInside(const QString &link_path, const QString &target)
    -> bool {
  auto path = target;
  path.replace('\\', '/');
  if (path.isEmpty() || path.startsWith('/')) return false;
  if (path.length() >= 2 && path[1] == ':' && path[0].isLetter()) return false;

  auto depth = link_path.count('/');
  auto descended = false;
  for (const auto &part : path.split('/', Qt::SkipEmptyParts)) {
    if (part == ".") continue;
    if (part == "..") {
      if (descended || depth == 0) return false;
      --depth;
      continue;
    }
    descended = true;
  }
  return true;
}

#ifdef Q_OS_WINDOWS
/// @p path for libarchive's wide entry points: the narrow ones take the ANSI
/// code page, not UTF-8.
auto ArchiveWide(const QString &path) -> std::wstring {
  return std::wstring(reinterpret_cast<const wchar_t *>(path.utf16()));
}
#endif

/// An entry's name as Unicode. On Windows the narrow accessor gives the name
/// in the ANSI code page, which read as UTF-8 garbled every name outside
/// ASCII; the wide one is converted from what the archive says its charset is.
/// Null when the name cannot be converted.
auto EntryPathName(struct archive_entry *entry) -> std::optional<QString> {
#ifdef Q_OS_WINDOWS
  const auto *wide = archive_entry_pathname_w(entry);
  if (wide == nullptr) return std::nullopt;
  return QString::fromWCharArray(wide);
#else
  const auto *raw = archive_entry_pathname(entry);
  if (raw == nullptr) return std::nullopt;
  return QString::fromUtf8(raw);
#endif
}

/// The same for a hard link's target; see EntryPathName().
auto EntryHardlink(struct archive_entry *entry) -> std::optional<QString> {
#ifdef Q_OS_WINDOWS
  const auto *wide = archive_entry_hardlink_w(entry);
  if (wide == nullptr) return std::nullopt;
  return QString::fromWCharArray(wide);
#else
  const auto *raw = archive_entry_hardlink(entry);
  if (raw == nullptr) return std::nullopt;
  return QString::fromUtf8(raw);
#endif
}

/// The same for a symbolic link's target; see EntryPathName().
auto EntrySymlink(struct archive_entry *entry) -> std::optional<QString> {
#ifdef Q_OS_WINDOWS
  const auto *wide = archive_entry_symlink_w(entry);
  if (wide == nullptr) return std::nullopt;
  return QString::fromWCharArray(wide);
#else
  const auto *raw = archive_entry_symlink(entry);
  if (raw == nullptr) return std::nullopt;
  return QString::fromUtf8(raw);
#endif
}

/// The destination with every symbolic link along the way resolved.
///
/// ARCHIVE_EXTRACT_SECURE_SYMLINKS makes libarchive walk *every* component of
/// the pathname it is handed, and the pathname is destination-prefixed. On
/// macOS the temporary directory sits under /var, which is a symlink to
/// /private/var, so an unresolved prefix loses the very first entry to
/// "Cannot extract through symlink /var/folders/.../manifest.json" -- the
/// destination the caller chose, not anything the archive brought with it.
///
/// Only the part that already exists can be resolved; whatever libarchive has
/// still to create is appended back unchanged, so the guarantee that matters
/// is untouched: every component below the destination is still one this
/// extraction created, and a symlink appearing among them is still refused.
auto ResolveExtractionRoot(const QString &target_path) -> QString {
  if (auto canonical = QFileInfo(target_path).canonicalFilePath();
      !canonical.isEmpty()) {
    return canonical;
  }

  QStringList tail;
  auto head = QDir::cleanPath(target_path);
  for (;;) {
    const auto slash = head.lastIndexOf('/');
    // No resolvable ancestor: a relative destination, or a root that does not
    // exist. Nothing to correct, and inventing a prefix here would be worse
    // than leaving the caller's own path alone.
    if (slash <= 0) return target_path;

    tail.prepend(head.mid(slash + 1));
    head.truncate(slash);

    if (auto canonical = QFileInfo(head).canonicalFilePath();
        !canonical.isEmpty()) {
      tail.prepend(canonical);
      return tail.join('/');
    }
  }
}

}  // namespace

namespace GpgFrontend {

auto ArchiveExtractPolicy::Permissive() -> ArchiveExtractPolicy { return {}; }

auto ArchiveExtractPolicy::DecryptedFolder(qint64 ciphertext_bytes)
    -> ArchiveExtractPolicy {
  // As rust/src/crypto/mod.rs: MAX_DECOMPRESSED_OUTPUT_BYTES and
  // DECOMPRESSION_RATIO.
  constexpr qint64 kFloorBytes = 4LL * 1024 * 1024 * 1024;
  constexpr qint64 kRatio = 4096;

  ArchiveExtractPolicy p;
  p.folder_formats_only = true;
  const auto bytes = std::max<qint64>(ciphertext_bytes, 0);
  p.max_total_bytes = bytes > std::numeric_limits<qint64>::max() / kRatio
                          ? std::numeric_limits<qint64>::max()
                          : std::max(kFloorBytes, bytes * kRatio);
  return p;
}

auto ArchiveExtractPolicy::Strict(qint64 max_total_bytes, int max_entries)
    -> ArchiveExtractPolicy {
  ArchiveExtractPolicy p;
  p.allow_symlinks = false;
  p.allow_hardlinks = false;
  p.max_total_bytes = max_total_bytes;
  p.max_entry_bytes = max_total_bytes;
  p.max_entries = max_entries;
  p.max_path_length = 1024;
  p.max_depth = 32;
  p.require_empty_destination = true;
  return p;
}

auto ArchiveEntryVerdictToString(ArchiveEntryVerdict v) -> const char * {
  switch (v) {
    case ArchiveEntryVerdict::kACCEPT:
      return "accepted";
    case ArchiveEntryVerdict::kREJECT_ABSOLUTE:
      return "absolute path";
    case ArchiveEntryVerdict::kREJECT_DOTDOT:
      return "path escapes the destination";
    case ArchiveEntryVerdict::kREJECT_EMPTY:
      return "empty path";
    case ArchiveEntryVerdict::kREJECT_PATH_TOO_LONG:
      return "path too long";
    case ArchiveEntryVerdict::kREJECT_TOO_DEEP:
      return "path too deep";
    case ArchiveEntryVerdict::kREJECT_UNSAFE_NAME:
      return "name this system cannot store as it is";
  }
  return "unknown";
}

auto ValidateArchiveEntryPath(const QString &path_name,
                              const ArchiveExtractPolicy &policy,
                              QString &normalised) -> ArchiveEntryVerdict {
  normalised.clear();

  if (path_name.isEmpty()) return ArchiveEntryVerdict::kREJECT_EMPTY;
  if (policy.max_path_length >= 0 &&
      path_name.length() > policy.max_path_length) {
    return ArchiveEntryVerdict::kREJECT_PATH_TOO_LONG;
  }

  // a backslash separates on Windows and is a legal filename character
  // elsewhere, but an archive written on either platform may be extracted on
  // the other, so it is a separator everywhere here rather than a character
  // that smuggles "..\\.." past a forward-slash-only check.
  auto path = path_name;
  path.replace('\\', '/');

  if (path.startsWith('/')) return ArchiveEntryVerdict::kREJECT_ABSOLUTE;

  // "C:/..." and "C:" both name a drive; "//host/share" is a UNC root.
  if (path.length() >= 2 && path[1] == ':' && path[0].isLetter()) {
    return ArchiveEntryVerdict::kREJECT_ABSOLUTE;
  }

  QStringList kept;
  const auto parts = path.split('/', Qt::SkipEmptyParts);
  for (const auto &part : parts) {
    if (part == ".") continue;
    if (part == "..") return ArchiveEntryVerdict::kREJECT_DOTDOT;
    if (policy.reject_windows_unsafe_names && IsWindowsUnsafeFileName(part)) {
      return ArchiveEntryVerdict::kREJECT_UNSAFE_NAME;
    }
    kept.append(part);
  }

  if (kept.isEmpty()) return ArchiveEntryVerdict::kREJECT_EMPTY;
  if (policy.max_depth >= 0 && kept.size() > policy.max_depth) {
    return ArchiveEntryVerdict::kREJECT_TOO_DEEP;
  }

  normalised = kept.join('/');
  return ArchiveEntryVerdict::kACCEPT;
}

struct ArchiveReadClientData {
  GFDataExchanger *ex;
  std::array<std::byte, 64 * 1024> buf;
};

auto ArchiveReadCallback(struct archive *, void *client_data,
                         const void **buffer) -> ssize_t {
  auto *rdata = static_cast<ArchiveReadClientData *>(client_data);
  *buffer = rdata->buf.data();
  return rdata->ex->Read(rdata->buf.data(), rdata->buf.size());
}

auto ArchiveWriteCallback(struct archive *, void *client_data,
                          const void *buffer, size_t length) -> ssize_t {
  auto *ex = static_cast<GFDataExchanger *>(client_data);
  return ex->Write(static_cast<const std::byte *>(buffer), length);
}

/// Clear what an entry read from disk says about the sender's machine rather
/// than about the file: owner and group (ids and names) and the access,
/// change and creation times. The modification time and mode stay.
void StripLocalIdentity(struct archive_entry *entry) {
  archive_entry_set_uid(entry, 0);
  archive_entry_set_gid(entry, 0);
  archive_entry_set_uname(entry, nullptr);
  archive_entry_set_gname(entry, nullptr);
  archive_entry_unset_atime(entry);
  archive_entry_unset_ctime(entry);
  archive_entry_unset_birthtime(entry);
}

/**
 * @brief Tell a write handle which container to emit, and how to compress it.
 *
 * The pax hdrcharset option is deliberately not applied to zip: it is a pax
 * extended-header setting. A zip says its names are UTF-8 with its own option
 * instead, so a module manifest can key its entries and any unzip tool shows
 * a folder's non-ASCII names as they were.
 */
void ApplyArchiveFormat(struct archive *archive,
                        GpgFrontend::ArchiveFormat format,
                        GpgFrontend::ArchiveCompression compression) {
  using GpgFrontend::ArchiveCompression;

  if (compression == ArchiveCompression::kGZIP) {
    archive_write_add_filter_gzip(archive);
  } else {
    archive_write_add_filter_none(archive);
  }

  if (format == GpgFrontend::ArchiveFormat::kZIP) {
    archive_write_set_format_zip(archive);
    // Store-only unless asked. The container is already the compression
    // boundary for a module package, and an entry the writer deflates is one
    // more thing standing between a signed digest and the bytes on disk.
    archive_write_set_format_option(
        archive, "zip", "compression",
        compression == ArchiveCompression::kDEFLATE ? "deflate" : "store");
    // Without a converter (no iconv on the phone) this is refused, and the
    // writer falls back to the locale's charset, which is UTF-8 there anyway.
    archive_write_set_format_option(archive, "zip", "hdrcharset", "UTF-8");
    return;
  }

  if (compression == ArchiveCompression::kDEFLATE) {
    FLOG_W("deflate applies to zip entries only; writing uncompressed");
  }
  archive_write_set_format_pax_restricted(archive);
  archive_write_set_format_option(archive, "pax", "hdrcharset", "BINARY");
}

auto ArchiveCloseWriteCallback(struct archive *, void *client_data) -> int {
  auto *ex = static_cast<GFDataExchanger *>(client_data);
  ex->CloseWrite();
  return 0;
}

auto ArchiveFileOperator::NewArchive2DataExchangerSync(
    const QString &target_directory,
    const QSharedPointer<GFDataExchanger> &exchanger,
    ArchiveCompression compression, const ArchiveEntryFilter &filter,
    ArchiveFormat format) -> GFOperaStatus {
  auto ret = 0;
  const auto base_path = QDir(QDir(target_directory).absolutePath());

  auto *archive = archive_write_new();
  ApplyArchiveFormat(archive, format, compression);

  // Unchecked, a failed open still took headers and dropped them, and the
  // pack reported an empty archive as a success. The close callback never
  // runs then, so the reader is released here.
  if (archive_write_open(archive, exchanger.get(), nullptr,
                         ArchiveWriteCallback,
                         ArchiveCloseWriteCallback) != ARCHIVE_OK) {
    FLOG_W("archive_write_open() failed: %s", archive_error_string(archive));
    archive_write_free(archive);
    exchanger->CloseWrite();
    return -1;
  }

  // What leaves with the archive is the tree and its contents, not who
  // owns it here: no account names (so no name lookup), no extended
  // attributes, ACLs or file flags. The extractor never restored any of
  // them anyway.
  auto *disk = archive_read_disk_new();
  archive_read_disk_set_behavior(disk, ARCHIVE_READDISK_NO_XATTR |
                                           ARCHIVE_READDISK_NO_ACL |
                                           ARCHIVE_READDISK_NO_FFLAGS);

#ifdef Q_OS_WINDOWS
  auto r =
      archive_read_disk_open_w(disk, ArchiveWide(target_directory).c_str());
#else
  auto r = archive_read_disk_open(disk, target_directory.toUtf8());
#endif

  if (r != ARCHIVE_OK) {
    FLOG_W("archive_read_disk_open() failed: %s, abort...",
           archive_error_string(disk));
    archive_read_free(disk);
    archive_write_free(archive);
    return -1;
  }

  for (;;) {
    auto *entry = archive_entry_new();
    r = archive_read_next_header2(disk, entry);
    if (r == ARCHIVE_EOF) {
      archive_entry_free(entry);
      break;
    }
    if (r != ARCHIVE_OK) {
      FLOG_W("archive_read_next_header2() failed, ret: %d, explain: %s", r,
             archive_error_string(disk));
      archive_entry_free(entry);
      ret = -1;
      break;
    }

    // A name that cannot be read would come out as an empty path, which
    // reads as the root: the walk would descend into it and pack its
    // subtree under names of its own choosing. Packing stops instead, as
    // extraction does for such a name.
    const auto decoded_source_path = EntryPathName(entry);
    if (!decoded_source_path) {
      FLOG_W("refusing to pack a file whose name cannot be decoded");
      archive_entry_free(entry);
      ret = -1;
      break;
    }
    const auto &source_path = *decoded_source_path;

    const auto relative_path_name = base_path.relativeFilePath(source_path);
    const auto filetype = archive_entry_filetype(entry);
    const auto is_dir = filetype == AE_IFDIR;

    // the traversal starts at the root itself, which is the archive's
    // frame of reference rather than a member of it
    if (relative_path_name.isEmpty() || relative_path_name == ".") {
      archive_read_disk_descend(disk);
      archive_entry_free(entry);
      continue;
    }

    // deciding before descending is what makes excluding a directory
    // cost nothing: the whole subtree is never walked
    if (filter && !filter(relative_path_name)) {
      archive_entry_free(entry);
      continue;
    }

    archive_read_disk_descend(disk);

    archive_entry_set_pathname(entry, relative_path_name.toUtf8());
    StripLocalIdentity(entry);

    if (is_dir) {
      // a directory carries no data, and saying so keeps libarchive from
      // reserving space for a body that never arrives
      archive_entry_set_size(entry, 0);
      r = archive_write_header(archive, entry);
      if (r < ARCHIVE_OK) {
        FLOG_W("archive_write_header() failed for dir %s, explain: %s",
               qPrintable(relative_path_name), archive_error_string(archive));
      }
      if (r < ARCHIVE_WARN ||
          archive_write_finish_entry(archive) < ARCHIVE_WARN) {
        ret = -1;
        archive_entry_free(entry);
        break;
      }
      archive_entry_free(entry);
      continue;
    }

    // Every way a member can go missing or come out short is a failed
    // archive. This used to skip them and return success, and the
    // encryption built on top of it then reported a complete backup that
    // lacked files or held zero-filled ones.
    if (filetype != AE_IFREG) {
      r = archive_write_header(archive, entry);
      if (r < ARCHIVE_WARN) {
        FLOG_W("archive_write_header() failed for %s, explain: %s",
               qPrintable(relative_path_name), archive_error_string(archive));
        ret = -1;
        archive_entry_free(entry);
        break;
      }
      if (archive_write_finish_entry(archive) < ARCHIVE_WARN) {
        ret = -1;
        archive_entry_free(entry);
        break;
      }
      archive_entry_free(entry);
      continue;
    }

    QFile file(source_path);
    if (!file.open(QIODevice::ReadOnly)) {
      FLOG_W("cannot open %s for the archive: %s", qPrintable(source_path),
             qPrintable(file.errorString()));
      ret = -1;
      archive_entry_free(entry);
      break;
    }

#ifdef Q_OS_WINDOWS
    archive_entry_copy_sourcepath_w(entry, ArchiveWide(source_path).c_str());
#else
    archive_entry_copy_sourcepath(entry, source_path.toUtf8());
#endif

    r = archive_write_header(archive, entry);
    if (r < ARCHIVE_WARN) {
      FLOG_W("archive_write_header() failed, ret: %d, explain: %s", r,
             archive_error_string(archive));
      ret = -1;
      archive_entry_free(entry);
      break;
    }

    // The header promised this many bytes. A file that shrank or could
    // not be read to the end would be padded with zeros by the format.
    const auto declared = static_cast<qint64>(archive_entry_size(entry));
    qint64 copied = 0;
    while (copied < declared) {
      const auto buffer =
          file.read(std::min(kArchiveCopyChunk, declared - copied));
      if (buffer.isEmpty()) break;
      const auto n = archive_write_data(archive, buffer.data(), buffer.size());
      if (n < 0) break;
      copied += buffer.size();
    }
    if (copied < declared) {
      FLOG_W("%s could not be archived in full: %lld of %lld bytes",
             qPrintable(source_path), static_cast<long long>(copied),
             static_cast<long long>(declared));
      ret = -1;
      archive_entry_free(entry);
      break;
    }

    // Where the last block of an entry is padded and handed on.
    if (archive_write_finish_entry(archive) < ARCHIVE_WARN) {
      FLOG_W("archive_write_finish_entry() failed for %s: %s",
             qPrintable(source_path), archive_error_string(archive));
      ret = -1;
      archive_entry_free(entry);
      break;
    }
    archive_entry_free(entry);
  }

  archive_read_free(disk);

  // The close is where buffered output and the format's trailer are
  // written, so it can still fail after every entry went through.
  if (archive_write_close(archive) != ARCHIVE_OK) {
    FLOG_W("archive_write_close() failed: %s", archive_error_string(archive));
    ret = -1;
  }
  if (archive_write_free(archive) != ARCHIVE_OK) ret = -1;

  return ret;
}

void ArchiveFileOperator::NewArchive2DataExchanger(
    const QString &target_directory,
    const QSharedPointer<GFDataExchanger> &exchanger,
    const OperationCallback &cb, ArchiveCompression compression,
    const ArchiveEntryFilter &filter, ArchiveFormat format) {
  auto *task = new Thread::Task{
      [=](const DataObjectPtr &) -> GFOperaStatus {
        return NewArchive2DataExchangerSync(target_directory, exchanger,
                                            compression, filter, format);
      },
      "new_archive_2_data_exchanger", TransferParams(), cb};

  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);
}

auto ArchiveFileOperator::NewArchiveFromMembersSync(
    const ArchiveMemberProvider &next,
    const QSharedPointer<GFDataExchanger> &exchanger,
    ArchiveCompression compression, ArchiveFormat format) -> GFOperaStatus {
  auto *archive = archive_write_new();
  ApplyArchiveFormat(archive, format, compression);

  // A handle whose open failed still accepts headers and silently discards
  // them, so leaving this unchecked produces an empty archive and calls it a
  // success.
  if (archive_write_open(archive, exchanger.get(), nullptr,
                         ArchiveWriteCallback,
                         ArchiveCloseWriteCallback) != ARCHIVE_OK) {
    FLOG_W("archive_write_open() failed: %s", archive_error_string(archive));
    archive_write_free(archive);
    // The close callback is what normally releases whoever is reading the other
    // end of this pipe, and it never ran. Saying so here is what stops the
    // reader waiting for an archive that is not coming.
    exchanger->CloseWrite();
    return -1;
  }

  auto ret = 0;

  // Hoisted: one buffer for the whole archive rather than a fresh 256 KiB
  // allocation per member.
  QByteArray chunk(kArchiveCopyChunk, Qt::Uninitialized);

  ArchiveMemberEntry member;
  while (true) {
    member = {};
    if (!next(member)) break;
    if (member.relative_path.isEmpty()) continue;

    // Exactly one of the three shapes, as the header says. Nothing enforced it,
    // and FromFile() silently won -- so an entry carrying both was written from
    // the file and its bytes were dropped without a word.
    if (!member.source_file.isEmpty() && !member.bytes.Empty()) {
      FLOG_W("refusing '%s': it is both a file and bytes in hand",
             qPrintable(member.relative_path));
      ret = -1;
      break;
    }
    if (member.directory &&
        (!member.source_file.isEmpty() || !member.bytes.Empty())) {
      FLOG_W("refusing '%s': it is a directory with contents",
             qPrintable(member.relative_path));
      ret = -1;
      break;
    }

    QFile file(member.source_file);
    qint64 size = 0;
    if (member.directory) {
      auto *entry = archive_entry_new();
      archive_entry_set_pathname(entry, member.relative_path.toUtf8());
      archive_entry_set_size(entry, 0);
      archive_entry_set_filetype(entry, AE_IFDIR);
      archive_entry_set_perm(entry, 0700);

      const auto r = archive_write_header(archive, entry);
      archive_entry_free(entry);
      if (r < ARCHIVE_OK) {
        FLOG_W("archive_write_header() failed for %s: %s",
               qPrintable(member.relative_path), archive_error_string(archive));
        // A warning still wrote the entry; anything worse lost it.
        if (r < ARCHIVE_WARN) {
          ret = -1;
          break;
        }
      }
      continue;
    }

    if (member.FromFile()) {
      if (!file.open(QIODevice::ReadOnly)) {
        // A file the collector removed while this walked past it is not a
        // reason to lose the whole archive.
        if (QFileInfo::exists(member.source_file)) {
          FLOG_W("cannot open '%s' for packing",
                 qPrintable(member.relative_path));
          ret = -1;
          break;
        }
        continue;
      }
      size = file.size();
    } else {
      size = static_cast<qint64>(member.bytes.Size());
    }

    auto *entry = archive_entry_new();
    archive_entry_set_pathname(entry, member.relative_path.toUtf8());
    archive_entry_set_size(entry, size);
    archive_entry_set_filetype(entry, AE_IFREG);
    // Owner-only. Nothing here is meant to be readable by anyone else on the
    // machine it lands on, and the archive is the only place to say so.
    archive_entry_set_perm(entry, 0600);

    auto r = archive_write_header(archive, entry);
    archive_entry_free(entry);
    if (r < ARCHIVE_OK) {
      FLOG_W("archive_write_header() failed for %s: %s",
             qPrintable(member.relative_path), archive_error_string(archive));
      // A warning wrote the header, and the body has to follow it: skipping
      // it left the format to pad the declared size with zeros. Anything
      // worse lost the member, and an archive without it is not the one asked
      // for.
      if (r < ARCHIVE_WARN) {
        ret = -1;
        break;
      }
    }

    if (member.FromFile()) {
      qint64 remaining = size;
      while (remaining > 0) {
        const auto read =
            file.read(chunk.data(), std::min<qint64>(remaining, chunk.size()));

        // A read error and a file that ended early are not the same event, and
        // neither may be waved through: the header already declared `size`, so
        // stopping short leaves pax to pad the difference with nulls. Treating
        // that as success is how a bad sector becomes a zero-filled keyring in
        // a package the user is told was written correctly.
        if (read < 0) {
          FLOG_W("cannot read '%s' for packing: %s",
                 qPrintable(member.relative_path),
                 qPrintable(file.errorString()));
          ret = -1;
          break;
        }
        if (read == 0) break;

        if (archive_write_data(archive, chunk.constData(),
                               static_cast<size_t>(read)) < 0) {
          FLOG_W("archive_write_data() failed: %s",
                 archive_error_string(archive));
          ret = -1;
          break;
        }
        remaining -= read;
      }
      if (ret < 0) break;

      if (remaining > 0) {
        FLOG_W("'%s' ended %lld bytes short of the size its header declares",
               qPrintable(member.relative_path),
               static_cast<long long>(remaining));
        ret = -1;
        break;
      }
    } else if (size > 0) {
      if (archive_write_data(archive, member.bytes.Data(),
                             static_cast<size_t>(size)) < 0) {
        FLOG_W("archive_write_data() failed: %s",
               archive_error_string(archive));
        ret = -1;
        break;
      }
    }

    const auto finished = archive_write_finish_entry(archive);
    if (finished < ARCHIVE_OK) {
      FLOG_W("archive_write_finish_entry() failed for %s: %s",
             qPrintable(member.relative_path), archive_error_string(archive));
      if (finished < ARCHIVE_WARN) {
        ret = -1;
        break;
      }
    }
  }

  // Where a gzip filter emits its tail and its last buffered block, which makes
  // this the one call that can still fail after every entry was written.
  // Logged before the free, because the error string does not outlive it.
  if (archive_write_close(archive) != ARCHIVE_OK) {
    FLOG_W("archive_write_close() failed: %s", archive_error_string(archive));
    ret = -1;
  }
  if (archive_write_free(archive) != ARCHIVE_OK) ret = -1;
  return ret;
}

auto ArchiveFileOperator::NewArchiveFromMembersToSink(
    const ArchiveMemberProvider &next, const ArchiveChunkSink &sink,
    ArchiveCompression compression, ArchiveFormat format) -> GFOperaStatus {
  constexpr qint64 kChunk = 64 * 1024;
  auto exchanger = CreateStandardGFDataExchanger();

  // Set by the producer, read after it is joined.
  GFOperaStatus archive_error = 0;
  std::thread producer([&]() {
    archive_error =
        NewArchiveFromMembersSync(next, exchanger, compression, format);
  });

  QByteArray chunk(static_cast<int>(kChunk), Qt::Uninitialized);
  bool kept = true;
  while (true) {
    const auto n =
        exchanger->Read(reinterpret_cast<std::byte *>(chunk.data()), kChunk);
    if (n <= 0) break;
    if (kept) kept = sink(chunk.constData(), n);
  }
  producer.join();

  if (archive_error != 0) return archive_error;
  return kept ? 0 : -1;
}

auto ArchiveFileOperator::NewArchiveFromDirectoryToSink(
    const QString &target_directory, const ArchiveChunkSink &sink,
    ArchiveCompression compression, ArchiveFormat format) -> GFOperaStatus {
  constexpr qint64 kChunk = 64 * 1024;
  auto exchanger = CreateStandardGFDataExchanger();

  // Set by the producer, read after it is joined.
  GFOperaStatus archive_error = 0;
  std::thread producer([&]() {
    archive_error = NewArchive2DataExchangerSync(target_directory, exchanger,
                                                 compression, {}, format);
  });

  // Drained to the end even once the sink has failed: the producer blocks on
  // a full pipe, and joining it then would never return.
  QByteArray chunk(static_cast<int>(kChunk), Qt::Uninitialized);
  bool kept = true;
  while (true) {
    const auto n =
        exchanger->Read(reinterpret_cast<std::byte *>(chunk.data()), kChunk);
    if (n <= 0) break;
    if (kept) kept = sink(chunk.constData(), n);
  }
  producer.join();

  if (archive_error != 0) return archive_error;
  return kept ? 0 : -1;
}

namespace {

/// The one extraction walk, however the archive is opened.
///
/// Exactly one of @p ex, @p archive_file and @p archive_bytes is used. A
/// stream is what an encrypted package needs, because it decrypts into one; a
/// plain file on disk needs nothing of the sort, and routing it through the
/// stream anyway costs a thread, a copy, and every byte's trip through a
/// byte-at-a-time queue. Bytes already in memory need even less.
///
/// An empty @p target_path means there is no destination at all: no disk
/// writer is created, so this call cannot write a file even by mistake. Every
/// entry must then be claimed by @p divert, and one that is not is a refusal
/// rather than something quietly skipped.
auto ExtractArchiveSync(
    const QSharedPointer<GFDataExchanger> &ex, const QString &archive_file,
    const QByteArray *archive_bytes, const QString &target_path,
    const ArchiveExtractPolicy &policy, const ArchiveEntryFilter &divert,
    const ArchiveEntrySink &sink, const ArchiveEntryRawSink &raw_sink,
    QString *reason, ArchiveRefusal *refusal = nullptr) -> GFOperaStatus {
  // Not a mode a caller selects, but the absence of a destination. Keeping it
  // derived means there is no way to ask for "no destination" and still hand
  // over a path, which is the combination that would be a lie.
  const auto to_disk = !target_path.isEmpty();
  // Two sinks would mean two answers to "are these bytes a secret". The entry
  // points cannot ask for both: only ReadArchiveMembersSync() passes a raw
  // sink, and it passes no other.
  Q_ASSERT(!(sink && raw_sink));

  // The first refusal is the one that stopped the walk; everything after it is
  // unwinding. Kept because the caller's own message is necessarily vague --
  // "the package's contents could not be unpacked" is all it can say on its
  // own -- and the entry and the verdict are the whole diagnosis.
  // The kind goes with it, for a caller that words it for people.
  bool noted = false;
  const auto note = [&reason, &refusal, &noted](ArchiveRefusal kind,
                                                const QString &text) {
    if (noted) return;
    noted = true;
    if (reason != nullptr) *reason = text;
    if (refusal != nullptr) *refusal = kind;
  };
  if (reason != nullptr) reason->clear();
  if (refusal != nullptr) *refusal = ArchiveRefusal::kNONE;

  // only ever true for a destination this call is responsible for, which
  // is what makes removing it on failure safe rather than destructive
  auto may_remove_destination = false;

  if (to_disk && policy.require_empty_destination) {
    QDir dir(target_path);
    if (!dir.exists()) {
      if (!QDir().mkpath(target_path)) {
        FLOG_W("cannot create extraction destination: %s",
               qPrintable(target_path));
        return -1;
      }
    } else if (!dir.isEmpty(QDir::AllEntries | QDir::NoDotAndDotDot |
                            QDir::Hidden | QDir::System)) {
      FLOG_W("refusing to extract into a non-empty destination: %s",
             qPrintable(target_path));
      return -1;
    }
    may_remove_destination = true;
  }

  // Resolved once, before a single header is written, because libarchive
  // judges the whole pathname and not just the part the archive named.
  const auto write_root =
      to_disk ? ResolveExtractionRoot(target_path) : QString();

  int ret = 0;
  auto *archive = archive_read_new();
  // Deliberately not created when there is no destination. The property
  // "this walk cannot write to a filesystem" is then a fact about the
  // absence of a writer rather than a promise about how it is used.
  auto *ext = to_disk ? archive_write_disk_new() : nullptr;

  auto fail = [&](int code) -> GFOperaStatus {
    archive_read_free(archive);
    if (ext != nullptr) archive_write_free(ext);
    // Not QDir::removeRecursively(): it cannot empty a read-only folder,
    // and an archive can make one.
    if (may_remove_destination) {
      const auto left = RemoveTreeWithoutFollowingLinks(target_path);
      if (!left.isEmpty()) {
        FLOG_W("could not remove what a failed extraction left: %s",
               qPrintable(left.join(", ")));
      }
    }
    return code;
  };

  // With no filter registered, only uncompressed input is read.
  auto r = policy.folder_formats_only
               ? ARCHIVE_OK
               : archive_read_support_filter_all(archive);
  if (r != ARCHIVE_OK) {
    FLOG_W("archive_read_support_filter_all(), ret: %d, reason: %s", r,
           archive_error_string(archive));
    return fail(r);
  }

  if (policy.folder_formats_only) {
    // A zip by its local headers only, as a pipe can be read: a file and a
    // pipe then see the same entries. The central directory is a second
    // account of the contents, which can disagree with the first and can
    // point many entries at one stretch of compressed data.
    r = archive_read_support_format_tar(archive);
    if (r == ARCHIVE_OK) {
      r = archive_read_support_format_zip_streamable(archive);
    }
  } else {
    r = archive_read_support_format_all(archive);
  }
  if (r != ARCHIVE_OK) {
    FLOG_W("archive_read_support_format_all(), ret: %d, reason: %s", r,
           archive_error_string(archive));
    return fail(r);
  }

  auto rdata = ArchiveReadClientData{};

  if (archive_bytes != nullptr) {
    // Already in memory, and the caller owns it for the duration of this
    // call. libarchive reads it in place: no copy, no thread, no file.
    r = archive_read_open_memory(archive, archive_bytes->constData(),
                                 static_cast<size_t>(archive_bytes->size()));
  } else if (!archive_file.isEmpty()) {
    // Straight to libarchive. Going through the exchanger instead moved
    // 46 MiB one std::byte at a time through a deque -- roughly fifty
    // million push/pop pairs -- which took 2.4 seconds to do 0.3 seconds
    // of work. The queue's element type is what gives its contents the
    // wiping allocator, so it is the right shape for the thing it exists
    // for and the wrong one for a file that is already on the disk.
#ifdef Q_OS_WINDOWS
    // The narrow form takes the ANSI code page, not UTF-8.
    r = archive_read_open_filename_w(archive, ArchiveWide(archive_file).c_str(),
                                     kArchiveCopyChunk);
#else
    r = archive_read_open_filename(archive, archive_file.toUtf8().constData(),
                                   kArchiveCopyChunk);
#endif
  } else {
    rdata.ex = ex.get();
    r = archive_read_open(archive, &rdata, nullptr, ArchiveReadCallback,
                          nullptr);
  }

  if (r != ARCHIVE_OK) {
    FLOG_W("archive_read_open(), ret: %d, reason: %s", r,
           archive_error_string(archive));
    return fail(r);
  }

  // SECURE_SYMLINKS covers what this loop cannot see: a symlink
  // appearing in the destination path between the check and the write.
  //
  // SECURE_NODOTDOT and SECURE_NOABSOLUTEPATHS are deliberately absent.
  // They are applied to the pathname handed to archive_write_header(),
  // which is the destination-prefixed one and therefore always absolute
  // — turning them on rejects every entry. The entry names the archive
  // actually carries are checked by ValidateArchiveEntryPath() above,
  // which is strictly stronger: it also rejects Windows drive letters
  // and treats a backslash as a separator on every platform.
  if (ext != nullptr) {
    r = archive_write_disk_set_options(ext, ARCHIVE_EXTRACT_SECURE_SYMLINKS);
    if (r != ARCHIVE_OK) {
      FLOG_W("archive_write_disk_set_options(), ret: %d, reason: %s", r,
             archive_error_string(archive));
      return fail(r);
    }
  }

  qint64 total_written = 0;
  int entry_count = 0;

  // Only populated when the policy asks for them, so an extraction that
  // does not care about duplicates does not pay to remember every path.
  QSet<QString> seen_paths;
  QSet<QString> seen_paths_folded;
  // Regular files this walk has itself put on disk. The only things a hard
  // link entry may name: anything else is a file that was already there.
  QSet<QString> extracted_files;

  // Refuse an archive that unpacks to far more than it costs to send.
  // Deferred until a threshold of input has actually been consumed: the
  // first few entries come out of a filter that has read a block and
  // produced almost nothing, or the reverse, and a ratio computed there is
  // noise rather than evidence.
  constexpr qint64 kRatioFloorBytes = 64 * 1024;
  const auto ratio_exceeded = [&]() {
    if (policy.max_compression_ratio < 0) return false;
    const auto consumed =
        static_cast<qint64>(archive_filter_bytes(archive, -1));
    if (consumed <= 0 || total_written < kRatioFloorBytes) return false;
    return total_written / consumed > policy.max_compression_ratio;
  };

  for (;;) {
    struct archive_entry *entry;
    r = archive_read_next_header(archive, &entry);
    if (r == ARCHIVE_EOF) break;
    if (r != ARCHIVE_OK) {
      FLOG_W("archive_read_next_header(), ret: %d, reason: %s", r,
             archive_error_string(archive));
      note(ArchiveRefusal::kUNREADABLE,
           QString("the archive could not be read past entry %1: %2")
               .arg(entry_count)
               .arg(QString::fromUtf8(archive_error_string(archive))));
      ret = r;
      break;
    }

    ++entry_count;
    if (policy.max_entries >= 0 && entry_count > policy.max_entries) {
      FLOG_W("archive exceeds the entry limit (%d), aborting",
             policy.max_entries);
      note(ArchiveRefusal::kTOO_MANY,
           QString("it holds more than %1 entries").arg(policy.max_entries));
      ret = -1;
      break;
    }

    if (ratio_exceeded()) {
      FLOG_W("refusing archive: it inflates by more than %lld to 1",
             static_cast<long long>(policy.max_compression_ratio));
      note(ArchiveRefusal::kTOO_LARGE,
           "it unpacks to far more than it takes up");
      ret = -1;
      break;
    }

    // A zip is held to what the phone writes, which is all a zip of a folder
    // needs: entries stored or deflated (each other method is a decompressor
    // untrusted bytes would reach), none encrypted, every name UTF-8 and
    // given once, no two that one filesystem would store as one file.
    const bool strict_zip = policy.folder_formats_only &&
                            (archive_format(archive) &
                             ARCHIVE_FORMAT_BASE_MASK) == ARCHIVE_FORMAT_ZIP;
    if (strict_zip && archive_entry_is_encrypted(entry) != 0) {
      FLOG_W("refusing archive entry: it is encrypted");
      note(ArchiveRefusal::kUNSUPPORTED, "an entry in it is encrypted");
      ret = -1;
      break;
    }
    if (strict_zip && !IsPlainZipMethod(archive_format_name(archive))) {
      FLOG_W("refusing archive entry: compressed as %s",
             archive_format_name(archive));
      note(ArchiveRefusal::kUNSUPPORTED,
           QString("an entry in it is compressed in a way never read (%1)")
               .arg(QString::fromUtf8(archive_format_name(archive))));
      ret = -1;
      break;
    }

#ifndef Q_OS_WINDOWS
    const auto *raw_path_name = archive_entry_pathname(entry);
    if (policy.require_utf8_paths || strict_zip) {
      // Decoding never fails on its own -- a bad sequence becomes U+FFFD,
      // so two different entries can arrive as one string. A stateless
      // decoder is the only thing here that can tell the difference.
      auto decoder = QStringDecoder(
          QStringDecoder::Utf8, QStringDecoder::Flag::Stateless |
                                    QStringDecoder::Flag::ConvertInvalidToNull);
      const QString probe =
          decoder(QByteArray(raw_path_name == nullptr ? "" : raw_path_name));
      if (decoder.hasError()) {
        FLOG_W("refusing archive entry: its name is not valid UTF-8");
        note(ArchiveRefusal::kBAD_NAME,
             "an entry in it is named in something other than UTF-8");
        ret = -1;
        break;
      }
    }
#endif

    // On Windows a name that does not convert comes back null rather than
    // substituted, which is the refusal require_utf8_paths asks for and
    // the only safe answer without it.
    const auto decoded_path_name = EntryPathName(entry);
    if (!decoded_path_name) {
      FLOG_W("refusing archive entry: its name cannot be decoded");
      note(ArchiveRefusal::kBAD_NAME,
           "an entry in it has a name that cannot be read here");
      ret = -1;
      break;
    }
    const auto &path_name = *decoded_path_name;

    QString relative_path;
    const auto verdict =
        ValidateArchiveEntryPath(path_name, policy, relative_path);
    // The folder the archive is the root of ("./", as the tar crate and
    // `tar -C dir .` write it): it is the destination itself, so there is
    // nothing to make. Only a folder; anything else named so is refused.
    if (verdict == ArchiveEntryVerdict::kREJECT_EMPTY && !path_name.isEmpty() &&
        archive_entry_filetype(entry) == AE_IFDIR) {
      continue;
    }
    if (verdict != ArchiveEntryVerdict::kACCEPT) {
      FLOG_W("refusing archive entry '%s': %s", qPrintable(path_name),
             ArchiveEntryVerdictToString(verdict));
      note(ArchiveRefusal::kBAD_NAME,
           QString("entry \"%1\" was refused: %2")
               .arg(path_name,
                    QString::fromUtf8(ArchiveEntryVerdictToString(verdict))));
      ret = -1;
      break;
    }

    if (policy.reject_duplicate_paths || strict_zip) {
      if (seen_paths.contains(relative_path)) {
        FLOG_W("refusing archive entry '%s': named twice",
               qPrintable(relative_path));
        note(ArchiveRefusal::kNAME_TWICE,
             QString("entry \"%1\" appears more than once").arg(relative_path));
        ret = -1;
        break;
      }
      seen_paths.insert(relative_path);
    }
    if (policy.reject_case_colliding_paths || strict_zip) {
      const auto folded = CollisionKey(relative_path);
      if (seen_paths_folded.contains(folded)) {
        FLOG_W(
            "refusing archive entry '%s': collides with an earlier "
            "entry on a case-insensitive filesystem",
            qPrintable(relative_path));
        note(ArchiveRefusal::kNAME_TWICE,
             QString("entry \"%1\" differs from an earlier one only by "
                     "case")
                 .arg(relative_path));
        ret = -1;
        break;
      }
      seen_paths_folded.insert(folded);
    }

    const auto filetype = archive_entry_filetype(entry);
    const auto is_hardlink = archive_entry_hardlink(entry) != nullptr;

    if (IsRefusedEntryType(filetype)) {
      FLOG_W("refusing archive entry '%s': unsupported entry type",
             qPrintable(path_name));
      note(ArchiveRefusal::kUNSUPPORTED,
           QString("entry \"%1\" is of a kind a profile never carries")
               .arg(path_name));
      ret = -1;
      break;
    }
    if (filetype == AE_IFLNK && !policy.allow_symlinks) {
      FLOG_W("refusing archive entry '%s': symbolic links not allowed",
             qPrintable(path_name));
      note(ArchiveRefusal::kLINK,
           QString("entry \"%1\" is a symbolic link").arg(path_name));
      ret = -1;
      break;
    }
    if (filetype == AE_IFLNK && !policy.allow_escaping_symlinks) {
      const auto link_target = EntrySymlink(entry);
      if (!link_target || !SymlinkStaysInside(relative_path, *link_target)) {
        FLOG_W(
            "refusing archive entry '%s': symbolic link leads out of "
            "the destination",
            qPrintable(path_name));
        note(ArchiveRefusal::kLINK,
             QString("entry \"%1\" is a symbolic link to \"%2\", which is "
                     "outside the folder")
                 .arg(path_name, link_target.value_or(QString())));
        ret = -1;
        break;
      }
    }
    if (is_hardlink && !policy.allow_hardlinks) {
      FLOG_W("refusing archive entry '%s': hard links not allowed",
             qPrintable(path_name));
      note(ArchiveRefusal::kLINK,
           QString("entry \"%1\" is a hard link").arg(path_name));
      ret = -1;
      break;
    }

    // a set-user-id bit inside an archive is never something the
    // recipient asked for. the bits live in the archive's stored
    // permissions, not in the host's file mode, so they are masked by
    // their fixed POSIX values rather than via <sys/stat.h> — mingw
    // declares neither S_ISUID nor S_ISGID.
    const auto perm = archive_entry_perm(entry);
    archive_entry_set_perm(entry, static_cast<decltype(perm)>(
                                      perm & ~(kPermSetUid | kPermSetGid)));

    // reject before writing, on the declared size, so an obviously
    // oversized entry never starts landing on disk at all
    const auto declared = archive_entry_size_is_set(entry)
                              ? static_cast<qint64>(archive_entry_size(entry))
                              : qint64{-1};
    if (declared >= 0) {
      if (policy.max_entry_bytes >= 0 && declared > policy.max_entry_bytes) {
        FLOG_W(
            "refusing archive entry '%s': declared size %lld exceeds "
            "the per-entry limit",
            qPrintable(path_name), static_cast<long long>(declared));
        note(ArchiveRefusal::kTOO_LARGE,
             QString("entry \"%1\" is larger than a single entry may be")
                 .arg(path_name));
        ret = -1;
        break;
      }
      // Subtraction, not addition: `declared` comes off the pax header
      // and can be any int64 at all, so `total_written + declared` is
      // signed overflow -- which wraps negative and passes the very check
      // it is here to make.
      if (policy.max_total_bytes >= 0 &&
          declared > policy.max_total_bytes - total_written) {
        FLOG_W(
            "refusing archive entry '%s': would exceed the total "
            "extraction limit",
            qPrintable(path_name));
        note(ArchiveRefusal::kTOO_LARGE,
             QString("it unpacks to more than this package declared, "
                     "starting at entry \"%1\"")
                 .arg(path_name));
        ret = -1;
        break;
      }
    }

    // Claimed by the caller: read the body into memory and never call
    // archive_write_header(), so nothing about this entry touches a
    // filesystem. A directory it claims has no bytes and simply vanishes.
    if ((sink || raw_sink) && divert && divert(relative_path)) {
      if (filetype == AE_IFDIR) continue;

      // A link's target lives in its header, not its body, so collecting
      // one would hand the sink zero bytes and store an empty object where
      // a link was. Strict() refuses links outright and is what the profile
      // paths use; this is for anyone diverting under Permissive().
      if (filetype == AE_IFLNK || is_hardlink) {
        FLOG_W("refusing archive entry '%s': a link cannot be diverted",
               qPrintable(path_name));
        note(ArchiveRefusal::kLINK,
             QString("entry \"%1\" is a link where bytes were expected")
                 .arg(path_name));
        ret = -1;
        break;
      }

      const auto remaining_for_entry =
          policy.max_total_bytes < 0 ? qint64{-1}
                                     : policy.max_total_bytes - total_written;

      qint64 collected = 0;
      bool taken = false;

      if (raw_sink) {
        // Ordinary storage: these bytes are not a secret, and the secure
        // tier is a locked, guarded allocation whose budget a module image
        // would exhaust on its own.
        QByteArray body;
        r = CollectData(archive, policy.max_entry_bytes, remaining_for_entry,
                        declared, body, collected);
        total_written += collected;
        if (r == ARCHIVE_OK) taken = raw_sink(relative_path, body);
      } else {
        GFBuffer body;
        r = CollectData(archive, policy.max_entry_bytes, remaining_for_entry,
                        declared, body, collected);
        total_written += collected;
        // Not wiped afterwards: a GFBuffer copy shares its storage, so a
        // sink that kept the bytes -- which is the entire point of
        // diverting them -- keeps this very buffer, and erasing it here
        // would erase what was just stored. The buffer is secure storage
        // from the start, which is what this needed to be.
        if (r == ARCHIVE_OK) taken = sink(relative_path, body);
      }

      if (r != ARCHIVE_OK) {
        note(ArchiveRefusal::kUNREADABLE,
             QString("entry \"%1\" could not be read out of the archive")
                 .arg(path_name));
        ret = -1;
        break;
      }

      if (!taken) {
        // "did not take it", not "could not store it": a sink declining
        // an entry is also how a caller stops the walk once it has what it
        // came for, and reporting that as a storage failure reads as a
        // problem on a path where nothing is wrong.
        FLOG_D("ending extraction at '%s': the sink did not take it",
               qPrintable(path_name));
        ret = -1;
        break;
      }
      continue;
    }

    if (ext == nullptr) {
      // Nowhere to put it. Reached only when a caller passed a divert that
      // declined an entry while asking for no destination; saying so is
      // better than dropping the entry and returning success.
      FLOG_W("refusing archive entry '%s': no destination for it",
             qPrintable(relative_path));
      note(ArchiveRefusal::kNOT_CLAIMED,
           QString("entry \"%1\" was not claimed, and there is nowhere "
                   "to put it")
               .arg(relative_path));
      ret = -1;
      break;
    }

    // A hard link names an existing file, and libarchive links whatever
    // that name resolves to before writing the entry's bytes into it. The
    // only checks it applies to that name are SECURE_NODOTDOT and
    // SECURE_NOABSOLUTEPATHS, both off here (see above), so an unchecked
    // target of "/home/u/.bashrc" or "../../x" is a write to that file. It
    // gets the same validation as an entry path, is re-rooted the same
    // way, and must be a regular file this extraction already created.
    QString hardlink_target;
    if (is_hardlink) {
      const auto raw_link = EntryHardlink(entry).value_or(QString());
      const auto link_verdict =
          ValidateArchiveEntryPath(raw_link, policy, hardlink_target);
      if (link_verdict != ArchiveEntryVerdict::kACCEPT ||
          !extracted_files.contains(hardlink_target)) {
        FLOG_W(
            "refusing archive entry '%s': hard link to '%s' is not a "
            "file extracted from this archive",
            qPrintable(path_name), qPrintable(raw_link));
        note(ArchiveRefusal::kLINK,
             QString("entry \"%1\" links to \"%2\", which is not a file "
                     "from this archive")
                 .arg(path_name, raw_link));
        ret = -1;
        break;
      }
    }

    const auto target_path_name = write_root + "/" + relative_path;

#ifdef Q_OS_WINDOWS
    archive_entry_copy_pathname_w(entry, ArchiveWide(target_path_name).c_str());
    if (is_hardlink) {
      archive_entry_copy_hardlink_w(
          entry, ArchiveWide(write_root + "/" + hardlink_target).c_str());
    }
#else
    archive_entry_set_pathname(entry, target_path_name.toUtf8());
    if (is_hardlink) {
      archive_entry_set_hardlink(entry,
                                 (write_root + "/" + hardlink_target).toUtf8());
    }
#endif

    // Whatever is at this path now is what a later link would reach, so
    // the set follows every entry, not just the regular ones.
    if (is_hardlink || filetype == AE_IFREG) {
      extracted_files.insert(relative_path);
    } else {
      extracted_files.remove(relative_path);
    }

    r = archive_write_header(ext, entry);
    if (r < ARCHIVE_OK) {
      FLOG_W("archive_write_header(), ret: %d, reason: %s", r,
             archive_error_string(ext));
      if (r < ARCHIVE_WARN) {
        note(ArchiveRefusal::kNOT_WRITTEN,
             QString("entry \"%1\" could not be created here: %2")
                 .arg(relative_path,
                      QString::fromUtf8(archive_error_string(ext))));
      }

      // Only a warning may be walked past. Below that the entry was not
      // created at all -- a full disk, a permission the destination does
      // not grant -- and skipping those quietly mounts a profile with files
      // missing while still returning success. It also strands the
      // out-of-space reporting downstream, which can only recognise the
      // failure this abort produces.
      if (r < ARCHIVE_WARN) {
        ret = -1;
        break;
      }
      continue;
    }

    const auto remaining = policy.max_total_bytes < 0
                               ? qint64{-1}
                               : policy.max_total_bytes - total_written;

    qint64 written = 0;
    bool stopped = false;
    const auto before = total_written;
    const auto keep_going =
        policy.keep_going
            ? std::function<bool(qint64)>([&policy, before](qint64 n) {
                return policy.keep_going(before + n);
              })
            : std::function<bool(qint64)>();
    r = CopyData(archive, ext, policy.max_entry_bytes, remaining, written,
                 keep_going, stopped);
    total_written += written;
    if (r != ARCHIVE_OK) {
      note(stopped ? ArchiveRefusal::kSTOPPED : ArchiveRefusal::kNOT_WRITTEN,
           stopped ? QString("it was stopped")
                   : QString("entry \"%1\" could not be written here: %2")
                         .arg(relative_path,
                              QString::fromUtf8(archive_error_string(ext))));
      ret = -1;
      break;
    }
  }

  // Once more after the walk, because the check inside it runs before an
  // entry rather than after: a bomb that is a single entry would otherwise
  // be measured only against the entries preceding it, of which there are
  // none.
  if (ret == 0 && ratio_exceeded()) {
    FLOG_W("refusing archive: it inflates by more than %lld to 1",
           static_cast<long long>(policy.max_compression_ratio));
    note(ArchiveRefusal::kTOO_LARGE, "it unpacks to far more than it takes up");
    ret = -1;
  }

  if (ret != 0) return fail(ret);

  r = archive_read_free(archive);
  if (r != ARCHIVE_OK) {
    FLOG_W("archive_read_free(), ret: %d", r);
    ret = -1;
  }

  // Closed explicitly rather than left to the free, and the result folded
  // into `ret` rather than merely logged. Closing a disk writer is where
  // the last entry's deferred writes actually happen, so it is the usual
  // place a full disk finally reports itself -- and doing it here is what
  // makes the reason legible, since the error string does not outlive the
  // free.
  if (ext != nullptr) {
    r = archive_write_close(ext);
    if (r != ARCHIVE_OK) {
      FLOG_W("archive_write_close(), ret: %d, reason: %s", r,
             archive_error_string(ext));
      note(ArchiveRefusal::kNOT_WRITTEN,
           QString("the last entries could not be finished: %1")
               .arg(QString::fromUtf8(archive_error_string(ext))));
      ret = -1;
    }
    if (archive_write_free(ext) != ARCHIVE_OK) ret = -1;
  }

  return ret;
}

}  // namespace

auto ArchiveFileOperator::ExtractArchiveFromDataExchangerSync(
    const QSharedPointer<GFDataExchanger> &ex, const QString &target_path,
    const ArchiveExtractPolicy &policy, const ArchiveEntryFilter &divert,
    const ArchiveEntrySink &sink, QString *reason) -> GFOperaStatus {
  return ExtractArchiveSync(ex, {}, nullptr, target_path, policy, divert, sink,
                            {}, reason);
}

void ArchiveFileOperator::ExtractArchiveFromDataExchanger(
    const QSharedPointer<GFDataExchanger> &ex, const QString &target_path,
    const OperationCallback &cb, const ArchiveExtractPolicy &policy) {
  auto *task = new Thread::Task{
      [=](const DataObjectPtr &) -> GFOperaStatus {
        const auto err =
            ExtractArchiveFromDataExchangerSync(ex, target_path, policy);
        if (err != 0) {
          // Nobody reads the rest. Left open, the writer filled the pipe and
          // then waited on it for good, holding its own runner.
          ex->CloseWrite();
          return err;
        }

        // The archive may end before the stream does. Draining keeps the
        // writer from blocking on bytes nobody wanted, and lets it finish
        // whatever it checks at the end of its own output.
        std::vector<std::byte> rest(64 * 1024);
        while (ex->Read(rest.data(), rest.size()) > 0) {
        }
        return err;
      },
      "extract_archive_from_data_exchanger", TransferParams(), cb};

  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);
}

auto ArchiveFileOperator::ExtractArchiveFromFileSync(
    const QString &archive_path, const QString &target_path,
    const ArchiveExtractPolicy &policy, const ArchiveEntryFilter &divert,
    const ArchiveEntrySink &sink, QString *reason, ArchiveRefusal *refusal)
    -> GFOperaStatus {
  // Readability is checked here rather than left to libarchive, which reports
  // a missing file the same way it reports a malformed one -- and a caller
  // told "this is not an archive" about a file it cannot open has been told
  // the wrong thing.
  if (!QFileInfo(archive_path).isReadable()) {
    if (reason != nullptr) *reason = "this file could not be read";
    if (refusal != nullptr) *refusal = ArchiveRefusal::kUNREADABLE;
    return -1;
  }

  // No feeder thread and no pipe. This used to spawn one and push every byte
  // through the exchanger, which exists so that an encrypted package can
  // decrypt into a stream -- a property a file already sitting on the disk has
  // no use for. libarchive reads files perfectly well by itself.
  return ExtractArchiveSync({}, archive_path, nullptr, target_path, policy,
                            divert, sink, {}, reason, refusal);
}

auto ArchiveFileOperator::ReadArchiveMembersSync(
    const QByteArray &archive_bytes, const ArchiveExtractPolicy &policy,
    const ArchiveEntryRawSink &sink, QString *reason) -> GFOperaStatus {
  if (!sink) {
    if (reason != nullptr) *reason = "no sink was given for this archive";
    return -1;
  }

  // Everything is claimed, which is the whole of it: with no destination and
  // no unclaimed entry, there is no path through the walk that writes a file.
  return ExtractArchiveSync(
      {}, {}, &archive_bytes, {}, policy, [](const QString &) { return true; },
      {}, sink, reason);
}

}  // namespace GpgFrontend
