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

#pragma once

#include <functional>

#include "core/model/DataObject.h"
#include "core/model/GFBuffer.h"
#include "core/model/GFDataExchanger.h"
#include "plat/common/PlatformFs.h"

namespace GpgFrontend {

/**
 * @brief Compression filter applied when building an archive.
 *
 * Compression belongs to libarchive rather than to a separate pass: an
 * encrypted stream does not compress, so anything that has to be both
 * compressed and encrypted must be compressed here, first.
 */
enum class ArchiveCompression {
  kNONE,  ///< store only, the historical behaviour
  kGZIP,  ///< gzip filter, used by profile packages
  /// Each zip entry deflated on its own, the way every zip tool reads it.
  /// Only a zip has entries to deflate: with any other format nothing is
  /// compressed.
  kDEFLATE,
};

/**
 * @brief Container format an archive is written in.
 *
 * Reading needs no equivalent: the reader already turns on every format
 * libarchive knows, so a container is recognised by its bytes. Only writing has
 * to be told, and it used to be told at two hardcoded call sites.
 *
 * ZIP exists for `*.gfmodule` packages, whose entries are named by a signed
 * manifest -- so the container has to be one whose paths are plain UTF-8 rather
 * than pax's BINARY header charset.
 */
enum class ArchiveFormat {
  kPAX_RESTRICTED,  ///< the historical behaviour, used by profile packages
  kZIP,  ///< zip, used by module packages and the phone's folder archives
};

/**
 * @brief Limits and permissions applied while extracting an archive.
 *
 * Two callers with genuinely different needs share one extractor. Decrypting a
 * directory the user encrypted themselves has to reproduce whatever they put
 * in it, links included. A profile package is a format this application
 * defines, so it can refuse everything it never emits. Encoding that as a
 * policy rather than a flag keeps both callers honest about which one they
 * are.
 */
struct GF_CORE_EXPORT ArchiveExtractPolicy {
  /// Symbolic links are extracted rather than refused.
  bool allow_symlinks = true;

  /**
   * @brief Symbolic links may point anywhere, not only inside the destination.
   *
   * Nothing is ever written through a link, so a link out of the tree cannot
   * be used by the extraction itself. It is still a door left in the
   * destination for whoever opens it later. Off, a link is kept only when its
   * target is relative and, decided on the names alone, stays inside. Off by
   * default, so a caller has to ask for such a door.
   */
  bool allow_escaping_symlinks = false;

  /// Hard links are extracted rather than refused. Even then a link may only
  /// name a regular file extracted earlier from the same archive.
  bool allow_hardlinks = true;

  /// Ceiling on the sum of all extracted file data; -1 disables the check.
  qint64 max_total_bytes = -1;

  /// Ceiling on any single extracted file; -1 disables the check.
  qint64 max_entry_bytes = -1;

  /// Ceiling on the number of entries; -1 disables the check.
  int max_entries = -1;

  /// Ceiling on the length of an entry path, in UTF-16 code units.
  int max_path_length = 4096;

  /// Ceiling on how many path components an entry may have.
  int max_depth = 64;

  /// Refuse device names (CON, NUL.txt, ...), names ending in a period or a
  /// space, and characters Windows refuses or reads as a stream name. Only
  /// Windows refuses them, so only there is it the default; the rule itself is
  /// a policy field and can be asserted anywhere.
  bool reject_windows_unsafe_names = Platform::RefusesWindowsUnsafeNames();

  /**
   * @brief Refuse to extract unless the destination is a new empty directory.
   *
   * Merging an untrusted tree into a populated one is how an archive silently
   * replaces a file the caller never meant to expose. When this is set the
   * extractor also removes the destination on failure, which it may only do
   * because it knows it created nothing else there.
   */
  bool require_empty_destination = false;

  /**
   * @brief Refuse an archive that names the same path twice.
   *
   * ZIP permits repeated entry names, and tar simply overwrites. That is
   * harmless until something else decides what an archive contains by reading
   * it separately -- a verifier hashing the first copy while the extractor
   * keeps the last is the whole of a split-view attack, and neither half is
   * wrong on its own.
   */
  bool reject_duplicate_paths = false;

  /**
   * @brief Refuse paths that differ only by case.
   *
   * `BIN/module.so` and `bin/module.so` are two files on Linux and one file on
   * macOS and Windows. An archive that relies on the difference extracts to a
   * different tree depending on who unpacks it, which is the same split view
   * arrived at by another route. The same holds for a name spelled in two
   * Unicode normal forms (one file on macOS) and for one with trailing periods
   * or spaces (dropped by Windows), so those count as collisions too.
   */
  bool reject_case_colliding_paths = false;

  /**
   * @brief Refuse entry names that are not valid UTF-8.
   *
   * Decoding replaces a bad sequence rather than failing, so two distinct
   * entries can decode to one string -- and a manifest keyed by path then
   * describes a file that is not the one extracted. Formats that key contents
   * by name need the encoding pinned; ones that carry whatever the user's
   * filesystem held do not, which is why this is off by default.
   */
  bool require_utf8_paths = false;

  /**
   * @brief Ceiling on extracted bytes per byte of archive; -1 disables.
   *
   * The size limits cap what an archive unpacks to. They do not cap how little
   * it costs to ask for it: a few hundred kilobytes of zeros inflate to
   * gigabytes, and a caller whose ceiling is generous enough to be useful is
   * exactly the one that pays. Checked as the data streams, once enough has
   * been read for the figure to mean anything.
   */
  qint64 max_compression_ratio = -1;

  /**
   * @brief Read the two containers a folder is packed into only: an
   * uncompressed tar or a zip, and no decompression filter. Each filter and
   * format is a decompressor or parser that untrusted bytes would reach, and
   * a filter turns a few bytes into gigabytes.
   *
   * A zip carries what a tar cannot, so it is held to more: read by its local
   * headers alone (a second account of the contents, the central directory,
   * is never consulted); each entry stored or deflated, never encrypted;
   * names valid UTF-8, none given twice, none two that one file system
   * stores as one file. Its deflate is bounded by the size limits, counted
   * on what is written.
   */
  bool folder_formats_only = false;

  /**
   * @brief Asked as file data is written to the destination, with the bytes
   * written so far; returning false stops the walk, which then fails as a
   * refusal does (the reason says it was stopped).
   *
   * For a caller that lets a person stop a long extraction: without it, a
   * stop is seen only once the whole archive is out. Empty: never asked.
   */
  std::function<bool(qint64 written)> keep_going;

  /**
   * @brief The historical behaviour, for archives the user built themselves.
   *
   * @return a policy with no limits and links allowed, as long as a symbolic
   * link stays inside the destination
   */
  [[nodiscard]] static auto Permissive() -> ArchiveExtractPolicy;

  /**
   * @brief The policy for a folder decrypted from a message, which whoever
   * encrypted it chose.
   *
   * Folders are encrypted as an uncompressed tar, or as a zip on the phone,
   * so nothing else is read. OpenPGP's own compression is undone by the engine
   * before the archive is seen, so the files may hold at most 4096 times
   * @p ciphertext_bytes, and never less than 4 GiB: the bound the rPGP engine
   * puts on what it decompresses.
   *
   * @param ciphertext_bytes size of the encrypted file
   */
  [[nodiscard]] static auto DecryptedFolder(qint64 ciphertext_bytes)
      -> ArchiveExtractPolicy;

  /**
   * @brief The policy for profile packages.
   *
   * Links are refused outright rather than validated. "The link target stays
   * inside the tree" is a check that is repeatedly got wrong, including via a
   * race between the check and the extraction; a format that never emits links
   * can refuse the entry type instead and be done with the whole class of bug.
   *
   * @param max_total_bytes ceiling on extracted data, from the manifest plus
   * headroom; -1 for no ceiling
   * @param max_entries ceiling on entry count; -1 for no ceiling
   * @return a policy that refuses links and requires an empty destination
   */
  [[nodiscard]] static auto Strict(qint64 max_total_bytes = -1,
                                   int max_entries = -1)
      -> ArchiveExtractPolicy;
};

/**
 * @brief Why an archive entry was refused.
 */
enum class ArchiveEntryVerdict {
  kACCEPT,                ///< the entry may be extracted
  kREJECT_ABSOLUTE,       ///< the entry name is an absolute path
  kREJECT_DOTDOT,         ///< the entry name escapes the destination
  kREJECT_EMPTY,          ///< the entry name is empty or resolves to nothing
  kREJECT_PATH_TOO_LONG,  ///< the entry name exceeds max_path_length
  kREJECT_TOO_DEEP,       ///< the entry has more components than max_depth
  kREJECT_UNSAFE_NAME,    ///< a component Windows cannot store as it is
};

/**
 * @brief What stopped an extraction, as a kind a caller can put in its own
 * words for people. The reason text says the same, entry and all, for the
 * log: it is written for diagnosis and never translated.
 */
enum class ArchiveRefusal : std::uint8_t {
  kNONE,         ///< nothing that was told apart
  kUNREADABLE,   ///< the archive, or an entry in it, could not be read
  kTOO_LARGE,    ///< it unpacks to more than the policy allows
  kTOO_MANY,     ///< it holds more entries than the policy allows
  kBAD_NAME,     ///< an entry's name cannot be used where it would go
  kNAME_TWICE,   ///< two entries share a name, or differ only by case
  kLINK,         ///< it holds a link the policy refuses
  kUNSUPPORTED,  ///< it holds an entry of a kind never extracted (a device)
  kNOT_WRITTEN,  ///< an entry could not be written where it was to go
  kSTOPPED,      ///< the policy's keep_going stopped it
  kNOT_CLAIMED,  ///< an entry had nowhere to go
};

/**
 * @brief Decide whether an entry name may be extracted, and normalise it.
 *
 * Pure, so every refusal can be asserted without building an archive. The
 * returned path is relative, forward-slash separated, and free of `.`
 * components; it is empty whenever the verdict is not kACCEPT.
 *
 * Windows drive letters and UNC prefixes count as absolute, and a backslash is
 * treated as a separator on every platform: an archive written on Windows must
 * not become a traversal vector when extracted on Linux.
 *
 * @param path_name entry name exactly as the archive carries it
 * @param policy limits to apply
 * @param[out] normalised cleaned relative path, empty unless kACCEPT
 * @return why the entry was refused, or kACCEPT
 */
auto GF_CORE_EXPORT ValidateArchiveEntryPath(const QString &path_name,
                                             const ArchiveExtractPolicy &policy,
                                             QString &normalised)
    -> ArchiveEntryVerdict;

/**
 * @brief Human-readable spelling of a verdict, for logs and messages.
 *
 * @param v verdict to spell
 * @return a short static string
 */
auto GF_CORE_EXPORT ArchiveEntryVerdictToString(ArchiveEntryVerdict v) -> const
    char *;

/**
 * @brief Decide whether a path is included in an archive being built.
 *
 * Receives the path relative to the archive root, using forward slashes and
 * with no trailing slash on directories. Returning false for a directory
 * prunes its entire subtree, which is what makes an exclusion cheap.
 */
using ArchiveEntryFilter = std::function<bool(const QString &relative_path)>;

/**
 * @brief Take an entry's bytes instead of the filesystem.
 *
 * Paired with an ArchiveEntryFilter on the extract side: an entry the filter
 * claims is read into memory and handed here, and `archive_write_header()` is
 * never called for it, so those bytes never reach any filesystem at all.
 *
 * Returning false aborts the extraction, exactly as a failed write does.
 *
 * The path is the same normalised, archive-relative form the filter saw.
 */
using ArchiveEntrySink =
    std::function<bool(const QString &relative_path, const GFBuffer &bytes)>;

/**
 * @brief Take an entry's bytes into ordinary memory.
 *
 * The same diversion as ArchiveEntrySink, for entries that are not secrets.
 * GFBuffer allocates from the secure tier, which at secure level 2 is
 * sodium_malloc(): guarded, mlock()ed pages drawn from RLIMIT_MEMLOCK, which
 * is commonly 8 MiB. A native module image is tens of megabytes and is not a
 * secret, so diverting one through the secure sink would charge the lock
 * budget for nothing and, past that budget, simply fail to allocate.
 *
 * Which sink a caller passes is therefore a statement about what the bytes
 * are, and the two stay separate types so that statement cannot be made by
 * accident. At most one may be set.
 */
using ArchiveEntryRawSink =
    std::function<bool(const QString &relative_path, const QByteArray &bytes)>;

/**
 * @brief One entry a caller wants written into an archive.
 *
 * Either a file to copy or bytes in hand, never both. A caller that has to
 * archive somebody's workspace cannot hold it in memory, and one synthesising a
 * manifest has no file to point at.
 */
struct GF_CORE_EXPORT ArchiveMemberEntry {
  QString relative_path;  ///< where it sits in the archive
  QString source_file;    ///< read from here, when set
  GFBuffer bytes;         ///< otherwise, these

  /// A directory entry, carrying neither. The paths of file entries create
  /// every directory that has something in it, so this is for the empty ones,
  /// which would otherwise not survive the round trip.
  bool directory = false;

  [[nodiscard]] auto FromFile() const -> bool {
    return !directory && !source_file.isEmpty();
  }
};

/**
 * @brief Yields the entries of an archive, in order.
 *
 * Returning false ends the archive. Lets a caller build one from whatever it
 * has -- a live directory, bytes it just produced, or both -- instead of having
 * to assemble a directory on disk first purely so that something can walk it.
 */
using ArchiveMemberProvider = std::function<bool(ArchiveMemberEntry &)>;

/**
 * @brief Receives a built archive a chunk at a time; returning false says the
 * chunk could not be kept.
 */
using ArchiveChunkSink = std::function<bool(const char *data, qint64 size)>;

class GF_CORE_EXPORT ArchiveFileOperator {
 public:
  /**
   * @brief Pack a directory tree into a stream.
   *
   * Directories are emitted as entries in their own right. They used to be
   * dropped, because an entry was written only when the path could be opened
   * for reading and that fails on a directory — so an empty directory
   * disappeared from the archive and never came back on extraction.
   *
   * @param target_directory directory to pack; becomes the archive root
   * @param exchanger stream to write the archive into
   * @param cb completion callback
   * @param compression compression filter to apply
   * @param filter optional predicate deciding what is included
   * @param format container format to write
   */
  static void NewArchive2DataExchanger(
      const QString &target_directory, const QSharedPointer<GFDataExchanger> &,
      const OperationCallback &cb,
      ArchiveCompression compression = ArchiveCompression::kNONE,
      const ArchiveEntryFilter &filter = {},
      ArchiveFormat format = ArchiveFormat::kPAX_RESTRICTED);

  /**
   * @brief Pack a directory tree into a stream, on the calling thread.
   *
   * What NewArchive2DataExchanger() runs on the I/O runner. Exposed because a
   * caller that both packs and consumes the result cannot use the asynchronous
   * form: its completion callback is delivered to the thread that created the
   * task, so a caller that is itself busy draining the stream would be waiting
   * for a message it is not in a position to receive.
   *
   * Someone else must be reading the stream concurrently — the exchanger holds
   * a few megabytes and then blocks the writer.
   *
   * @param target_directory directory to pack; becomes the archive root
   * @param exchanger stream to write the archive into
   * @param compression compression filter to apply
   * @param filter optional predicate deciding what is included
   * @param format container format to write
   * @return 0 on success, negative on failure
   */
  static auto NewArchive2DataExchangerSync(
      const QString &target_directory, const QSharedPointer<GFDataExchanger> &,
      ArchiveCompression compression = ArchiveCompression::kNONE,
      const ArchiveEntryFilter &filter = {},
      ArchiveFormat format = ArchiveFormat::kPAX_RESTRICTED) -> GFOperaStatus;

  /**
   * @brief Unpack a stream into a directory.
   *
   * Every entry is validated against @p policy before anything is written, and
   * the limits it sets (Permissive() sets none) are enforced as the data
   * streams rather than after it lands, so an archive that claims to be small
   * and is not dies before it fills the disk.
   *
   * The writer of the stream is never left waiting: when extraction fails the
   * stream is closed, so the writer's next write fails instead of blocking on
   * a full pipe, and when it succeeds whatever follows the archive (a tar's
   * padding, or anything a hostile sender appended) is read and dropped until
   * the writer closes the stream.
   *
   * @param fd stream to read the archive from
   * @param target_path directory to extract into
   * @param cb completion callback
   * @param policy limits and permissions to enforce
   */
  static void ExtractArchiveFromDataExchanger(
      const QSharedPointer<GFDataExchanger> &fd, const QString &target_path,
      const OperationCallback &cb,
      const ArchiveExtractPolicy &policy = ArchiveExtractPolicy::Permissive());

  /**
   * @brief Unpack a stream into a directory, on the calling thread.
   *
   * The synchronous half of ExtractArchiveFromDataExchanger(); see
   * NewArchive2DataExchangerSync() for why a self-contained caller needs it.
   * Someone else must be filling the stream concurrently.
   *
   * @param fd stream to read the archive from
   * @param target_path directory to extract into
   * @param policy limits and permissions to enforce
   * @param divert entries this claims are handed to @p sink instead of being
   * written; a directory entry it claims is dropped, since there is nothing to
   * store. Diversion happens only when both @p divert and @p sink are set.
   * @param sink where diverted bytes go, in secure storage; it receives the
   * buffer rather than a copy of it, so a sink that keeps the bytes keeps that
   * very buffer. Bytes that are not secrets and are wanted in ordinary storage
   * come from ReadArchiveMembersSync() instead.
   * @param reason set, when given, to why the walk stopped -- the entry and the
   * verdict. Without it the only thing a caller can tell a user is that
   * something did not unpack, which is not something anyone can act on; the
   * refusals themselves went to the log and nowhere else.
   * @return 0 on success, non-zero on failure
   */
  static auto ExtractArchiveFromDataExchangerSync(
      const QSharedPointer<GFDataExchanger> &fd, const QString &target_path,
      const ArchiveExtractPolicy &policy = ArchiveExtractPolicy::Permissive(),
      const ArchiveEntryFilter &divert = {}, const ArchiveEntrySink &sink = {},
      QString *reason = nullptr) -> GFOperaStatus;

  /**
   * @brief Unpack an archive that is already a file on disk.
   *
   * libarchive reads the file itself: there is no stream, feeder thread or
   * pipe in between, which an archive already on disk has no use for.
   *
   * @param archive_path archive to read
   * @param target_path directory to extract into
   * @param policy limits and permissions to enforce
   * @param divert entries this claims go to a sink instead of the filesystem
   * @param sink where diverted bytes go, in secure storage
   * @param reason set, when given, to why the walk stopped
   * @param refusal set, when given, to the kind of what stopped it, for a
   * caller that tells people (the reason is for the log)
   * @return 0 on success, non-zero on failure
   */
  static auto ExtractArchiveFromFileSync(
      const QString &archive_path, const QString &target_path,
      const ArchiveExtractPolicy &policy = ArchiveExtractPolicy::Permissive(),
      const ArchiveEntryFilter &divert = {}, const ArchiveEntrySink &sink = {},
      QString *reason = nullptr, ArchiveRefusal *refusal = nullptr)
      -> GFOperaStatus;

  /**
   * @brief Walk an archive held in memory, handing every member to a sink.
   *
   * The counterpart of NewArchiveFromMembersSync(): that one builds an archive
   * from bytes a caller has, this one takes one apart into bytes a caller
   * wants. There is **no destination parameter and no disk writer**, so this
   * function cannot create a file, a directory or a temporary anything.
   *
   * That is the point, and it is why this exists rather than
   * ExtractArchiveFromFileSync() with a divert that claims everything. The
   * older shape needed a destination it never wrote to, so callers passed a
   * throwaway QTemporaryDir and the "nothing is extracted" property lived in a
   * comment. Here it is a property of the signature.
   *
   * @p archive_bytes is borrowed and must outlive the call; libarchive reads
   * it in place rather than copying it.
   *
   * @param archive_bytes the whole archive, already in memory
   * @param policy limits and path rules to enforce
   * @param sink receives every member's bytes; returning false ends the walk
   * @param reason set, when given, to why the walk stopped
   * @return 0 on success, non-zero on failure
   */
  static auto ReadArchiveMembersSync(const QByteArray &archive_bytes,
                                     const ArchiveExtractPolicy &policy,
                                     const ArchiveEntryRawSink &sink,
                                     QString *reason = nullptr)
      -> GFOperaStatus;

  /**
   * @brief Pack entries from a provider into a stream.
   *
   * The counterpart of NewArchive2DataExchangerSync() for callers whose
   * contents are not a directory. Directories are created implicitly by the
   * paths of the entries, so a provider need only yield those it wants to exist
   * on their own -- an empty one has no file to imply it.
   *
   * The provider is trusted: entry paths are written as given, and nothing here
   * checks them for `..` or for being absolute the way extraction checks what
   * it reads. A caller assembling paths from anything it did not choose itself
   * has to validate them first.
   *
   * @param next yields entries until it returns false
   * @param exchanger stream to write the archive into
   * @param compression whether to gzip
   * @param format container format to write
   * @return 0 on success, non-zero on failure
   */
  static auto NewArchiveFromMembersSync(
      const ArchiveMemberProvider &next,
      const QSharedPointer<GFDataExchanger> &exchanger,
      ArchiveCompression compression,
      ArchiveFormat format = ArchiveFormat::kPAX_RESTRICTED) -> GFOperaStatus;

  /**
   * @brief NewArchiveFromMembersSync(), with the archive handed to @p sink
   * as it is produced.
   *
   * Owns the pipe and the producer thread, so a caller cannot get the two
   * things wrong that every hand-written copy had to get right: the pipe
   * blocks its writer once full, so the producer has to run on its own thread;
   * and joining that thread while it is blocked deadlocks, so the pipe is
   * drained to the end even after @p sink has failed. A failed sink is not
   * called again.
   *
   * @param next yields entries until it returns false
   * @param sink receives the archive bytes in order
   * @param compression whether to gzip
   * @param format container format to write
   * @return 0 when the archive was built and every chunk was kept
   */
  static auto NewArchiveFromMembersToSink(
      const ArchiveMemberProvider &next, const ArchiveChunkSink &sink,
      ArchiveCompression compression,
      ArchiveFormat format = ArchiveFormat::kPAX_RESTRICTED) -> GFOperaStatus;

  /**
   * @brief NewArchive2DataExchangerSync(), with the archive handed to @p sink
   * as it is produced: a directory packed into a file, say. Owns the pipe and
   * the producer thread as NewArchiveFromMembersToSink() does.
   *
   * @param target_directory directory to pack; becomes the archive root
   * @param sink receives the archive bytes in order
   * @param compression compression filter to apply
   * @param format container format to write
   * @return 0 when the archive was built and every chunk was kept
   */
  static auto NewArchiveFromDirectoryToSink(const QString &target_directory,
                                            const ArchiveChunkSink &sink,
                                            ArchiveCompression compression,
                                            ArchiveFormat format)
      -> GFOperaStatus;
};
}  // namespace GpgFrontend
