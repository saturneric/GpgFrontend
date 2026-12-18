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

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSharedPointer>
#include <QTemporaryDir>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <thread>

#ifndef Q_OS_WINDOWS
#include <grp.h>
#include <pwd.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "core/function/ArchiveFileOperator.h"
#include "core/utils/FilesystemUtils.h"

namespace {

void CreateTestFile(const QString& dir, const QString& name,
                    const QByteArray& content) {
  QFile f(dir + "/" + name);
  ASSERT_TRUE(f.open(QIODevice::WriteOnly));
  f.write(content);
  f.close();
}

constexpr int kTarBlock = 512;

void WriteOctalField(char* field, int width, quint64 value) {
  auto s = QByteArray::number(static_cast<qulonglong>(value), 8);
  while (s.size() < width - 1) s.prepend('0');
  memcpy(field, s.constData(), width - 1);
  field[width - 1] = '\0';
}

/**
 * @brief Build one ustar header block by hand.
 *
 * Hand-rolled rather than produced with libarchive because these tests exist to
 * feed the extractor entries libarchive would refuse to write: names that
 * escape the destination, absolute names, link types the format never emits.
 */
auto TarHeader(const QByteArray& name, char typeflag, qint64 size,
               const QByteArray& linkname = {}, quint64 mode = 0644)
    -> QByteArray {
  QByteArray h(kTarBlock, '\0');
  char* p = h.data();

  memcpy(p, name.constData(), std::min<qsizetype>(name.size(), 100));
  WriteOctalField(p + 100, 8, mode);
  WriteOctalField(p + 108, 8, 0);
  WriteOctalField(p + 116, 8, 0);
  WriteOctalField(p + 124, 12, static_cast<quint64>(size));
  WriteOctalField(p + 136, 12, 0);
  memset(p + 148, ' ', 8);  // checksum is computed over spaces
  p[156] = typeflag;
  if (!linkname.isEmpty()) {
    memcpy(p + 157, linkname.constData(),
           std::min<qsizetype>(linkname.size(), 100));
  }
  memcpy(p + 257, "ustar", 5);
  memcpy(p + 263, "00", 2);

  unsigned sum = 0;
  for (int i = 0; i < kTarBlock; ++i) {
    sum += static_cast<unsigned char>(h[i]);
  }
  WriteOctalField(p + 148, 7, sum);
  p[155] = ' ';

  return h;
}

auto TarPad(const QByteArray& data) -> QByteArray {
  QByteArray out = data;
  const auto rem = out.size() % kTarBlock;
  if (rem != 0) out.append(kTarBlock - rem, '\0');
  return out;
}

auto TarEnd() -> QByteArray { return QByteArray(kTarBlock * 2, '\0'); }

/// Push a whole archive into an exchanger and close it. Safe without a reader:
/// the standard exchanger buffers 4 MB and every archive here is a few KB.
auto ExchangerWith(const QByteArray& bytes)
    -> QSharedPointer<GpgFrontend::GFDataExchanger> {
  auto ex = GpgFrontend::CreateStandardGFDataExchanger();
  ex->Write(reinterpret_cast<const std::byte*>(bytes.constData()),
            bytes.size());
  ex->CloseWrite();
  return ex;
}

/// How long a test waits for an archive task on the IO runner. Generous: at
/// startup the runner is also serving the data object store, and with the
/// suite sharded across processes a task can wait seconds before it starts.
constexpr int kArchiveWaitMs = 10000;

/**
 * @brief Start an asynchronous archive call and wait for its callback.
 *
 * The callback reports into state it shares with this function, never into the
 * test's stack. A wait that gives up ends the test while the task may still be
 * queued; when it runs later, after the test's frame is gone, it writes only to
 * state it keeps alive itself.
 *
 * @param start starts the call with the callback it is given
 * @return the error the task reported, or nothing when it did not report in
 * time (also recorded as a test failure)
 */
auto WaitForArchiveTask(
    const std::function<void(const GpgFrontend::OperationCallback&)>& start)
    -> std::optional<GpgFrontend::GFOperaStatus> {
  struct State {
    std::atomic<bool> done{false};
    std::atomic<GpgFrontend::GFOperaStatus> err{0};
  };
  const auto state = std::make_shared<State>();

  start([state](GpgFrontend::GFOperaStatus err,
                const GpgFrontend::DataObjectPtr&) {
    state->err.store(err);
    state->done.store(true);
  });

  for (int waited = 0; !state->done.load() && waited < kArchiveWaitMs;
       ++waited) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  if (!state->done.load()) {
    ADD_FAILURE() << "archive task did not finish within " << kArchiveWaitMs
                  << " ms";
    return std::nullopt;
  }
  return state->err.load();
}

/// Pack @p src_dir into @p exchanger through the asynchronous entry point.
auto ArchiveAsync(const QString& src_dir,
                  const QSharedPointer<GpgFrontend::GFDataExchanger>& exchanger,
                  GpgFrontend::ArchiveCompression compression =
                      GpgFrontend::ArchiveCompression::kNONE,
                  const GpgFrontend::ArchiveEntryFilter& filter = {})
    -> std::optional<GpgFrontend::GFOperaStatus> {
  return WaitForArchiveTask([&](const GpgFrontend::OperationCallback& cb) {
    GpgFrontend::ArchiveFileOperator::NewArchive2DataExchanger(
        src_dir, exchanger, cb, compression, filter);
  });
}

/// Unpack through the asynchronous entry point. A task that never reported is
/// returned as -1, after being recorded as a failure, so no caller can mistake
/// it for a result.
auto ExtractSync(const QSharedPointer<GpgFrontend::GFDataExchanger>& ex,
                 const QString& dest,
                 const GpgFrontend::ArchiveExtractPolicy& policy) -> int {
  const auto err =
      WaitForArchiveTask([&](const GpgFrontend::OperationCallback& cb) {
        GpgFrontend::ArchiveFileOperator::ExtractArchiveFromDataExchanger(
            ex, dest, cb, policy);
      });
  return err ? static_cast<int>(*err) : -1;
}

}  // namespace

namespace GpgFrontend::Test {

// ---------------------------------------------------------------- pure rules

TEST(ArchiveEntryPathTest, AcceptsOrdinaryRelativePaths) {
  QString out;
  auto policy = ArchiveExtractPolicy::Permissive();

  EXPECT_EQ(ValidateArchiveEntryPath("a.txt", policy, out),
            ArchiveEntryVerdict::kACCEPT);
  EXPECT_EQ(out, QString("a.txt"));

  EXPECT_EQ(ValidateArchiveEntryPath("dir/sub/a.txt", policy, out),
            ArchiveEntryVerdict::kACCEPT);
  EXPECT_EQ(out, QString("dir/sub/a.txt"));

  // "." components are noise, not an escape
  EXPECT_EQ(ValidateArchiveEntryPath("./dir/./a.txt", policy, out),
            ArchiveEntryVerdict::kACCEPT);
  EXPECT_EQ(out, QString("dir/a.txt"));
}

TEST(ArchiveEntryPathTest, RejectsEscapes) {
  QString out;
  auto policy = ArchiveExtractPolicy::Permissive();

  EXPECT_EQ(ValidateArchiveEntryPath("../escape.txt", policy, out),
            ArchiveEntryVerdict::kREJECT_DOTDOT);
  EXPECT_TRUE(out.isEmpty());

  EXPECT_EQ(ValidateArchiveEntryPath("a/../../escape.txt", policy, out),
            ArchiveEntryVerdict::kREJECT_DOTDOT);

  // a backslash separates on Windows, so it must not smuggle an escape past a
  // forward-slash-only check when the archive is opened on Linux
  EXPECT_EQ(ValidateArchiveEntryPath("..\\escape.txt", policy, out),
            ArchiveEntryVerdict::kREJECT_DOTDOT);
}

TEST(ArchiveEntryPathTest, RejectsAbsolutePaths) {
  QString out;
  auto policy = ArchiveExtractPolicy::Permissive();

  EXPECT_EQ(ValidateArchiveEntryPath("/etc/passwd", policy, out),
            ArchiveEntryVerdict::kREJECT_ABSOLUTE);
  EXPECT_EQ(ValidateArchiveEntryPath("C:/Windows/x", policy, out),
            ArchiveEntryVerdict::kREJECT_ABSOLUTE);
  EXPECT_EQ(ValidateArchiveEntryPath("C:\\Windows\\x", policy, out),
            ArchiveEntryVerdict::kREJECT_ABSOLUTE);
  EXPECT_EQ(ValidateArchiveEntryPath("\\\\host\\share\\x", policy, out),
            ArchiveEntryVerdict::kREJECT_ABSOLUTE);
}

TEST(ArchiveEntryPathTest, RejectsEmptyAndOverLongAndTooDeep) {
  QString out;
  auto policy = ArchiveExtractPolicy::Permissive();

  EXPECT_EQ(ValidateArchiveEntryPath("", policy, out),
            ArchiveEntryVerdict::kREJECT_EMPTY);
  EXPECT_EQ(ValidateArchiveEntryPath(".", policy, out),
            ArchiveEntryVerdict::kREJECT_EMPTY);
  EXPECT_EQ(ValidateArchiveEntryPath("./././", policy, out),
            ArchiveEntryVerdict::kREJECT_EMPTY);
  // a run of separators is still rooted, so it is refused as absolute
  EXPECT_EQ(ValidateArchiveEntryPath("///", policy, out),
            ArchiveEntryVerdict::kREJECT_ABSOLUTE);

  policy.max_path_length = 8;
  EXPECT_EQ(ValidateArchiveEntryPath("0123456789", policy, out),
            ArchiveEntryVerdict::kREJECT_PATH_TOO_LONG);

  policy = ArchiveExtractPolicy::Permissive();
  policy.max_depth = 3;
  EXPECT_EQ(ValidateArchiveEntryPath("a/b/c", policy, out),
            ArchiveEntryVerdict::kACCEPT);
  EXPECT_EQ(ValidateArchiveEntryPath("a/b/c/d", policy, out),
            ArchiveEntryVerdict::kREJECT_TOO_DEEP);
}

TEST(ArchiveEntryPathTest, StrictPolicyRefusesLinksAndDemandsEmptyDest) {
  const auto strict = ArchiveExtractPolicy::Strict(1024, 8);
  EXPECT_FALSE(strict.allow_symlinks);
  EXPECT_FALSE(strict.allow_hardlinks);
  EXPECT_TRUE(strict.require_empty_destination);
  EXPECT_EQ(strict.max_total_bytes, 1024);
  EXPECT_EQ(strict.max_entries, 8);

  const auto permissive = ArchiveExtractPolicy::Permissive();
  EXPECT_TRUE(permissive.allow_symlinks);
  EXPECT_TRUE(permissive.allow_hardlinks);
  EXPECT_FALSE(permissive.require_empty_destination);
  EXPECT_EQ(permissive.max_total_bytes, -1);
}

// ------------------------------------------------------------- round trips

// The synchronous pair exists for callers that both produce and consume the
// stream themselves — the profile packer — and would otherwise be waiting on a
// completion callback addressed to a thread that is busy waiting.
TEST(ArchiveFileOperatorTest, TheSynchronousPairRoundTrips) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto src_dir = temp_dir.path() + "/src";
  QDir().mkpath(src_dir + "/nested");

  CreateTestFile(src_dir, "test1.txt", "hello world 1");
  CreateTestFile(src_dir + "/nested", "test2.txt", "hello world 2");

  auto exchanger = GpgFrontend::CreateStandardGFDataExchanger();
  GpgFrontend::GFOperaStatus archive_error = 0;

  QByteArray payload;
  std::thread producer([&]() {
    archive_error =
        GpgFrontend::ArchiveFileOperator::NewArchive2DataExchangerSync(
            src_dir, exchanger, GpgFrontend::ArchiveCompression::kGZIP);
  });

  QByteArray chunk(64 * 1024, Qt::Uninitialized);
  while (true) {
    const auto read = exchanger->Read(
        reinterpret_cast<std::byte*>(chunk.data()), chunk.size());
    if (read <= 0) break;
    payload.append(chunk.constData(), static_cast<int>(read));
  }
  producer.join();

  ASSERT_EQ(archive_error, 0);
  ASSERT_FALSE(payload.isEmpty());
  EXPECT_EQ(payload.left(2), QByteArray("\x1f\x8b", 2));  // gzip

  QTemporaryDir out_dir;
  ASSERT_TRUE(out_dir.isValid());

  auto back = GpgFrontend::CreateStandardGFDataExchanger();
  std::thread feeder([&]() {
    back->Write(reinterpret_cast<const std::byte*>(payload.constData()),
                payload.size());
    back->CloseWrite();
  });
  const auto extract_error =
      GpgFrontend::ArchiveFileOperator::ExtractArchiveFromDataExchangerSync(
          back, out_dir.path() + "/out",
          GpgFrontend::ArchiveExtractPolicy::Strict());
  feeder.join();

  ASSERT_EQ(extract_error, 0);
  QFile f(out_dir.path() + "/out/nested/test2.txt");
  ASSERT_TRUE(f.open(QIODevice::ReadOnly));
  EXPECT_EQ(f.readAll(), QByteArray("hello world 2"));
}

#ifndef Q_OS_WINDOWS
// An encrypted folder carries its tree and contents, not who owns it on the
// sender's machine: no account or group name, no numeric ids.
TEST(ArchiveFileOperatorTest, AFolderArchiveCarriesNoOwner) {
  const auto* account = getpwuid(geteuid());
  ASSERT_NE(account, nullptr);
  const QByteArray login(account->pw_name);
  const auto* group = getgrgid(getegid());
  const QByteArray group_name(group != nullptr ? group->gr_name : "");

  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto src_dir = temp_dir.path() + "/src";
  QDir().mkpath(src_dir + "/nested");
  CreateTestFile(src_dir, "a.txt", "x");
  CreateTestFile(src_dir + "/nested", "b.txt", "y");

  auto exchanger = GpgFrontend::CreateStandardGFDataExchanger();
  GpgFrontend::GFOperaStatus archive_error = 0;
  std::thread producer([&]() {
    archive_error =
        GpgFrontend::ArchiveFileOperator::NewArchive2DataExchangerSync(
            src_dir, exchanger, GpgFrontend::ArchiveCompression::kNONE);
  });
  QByteArray payload;
  QByteArray chunk(64 * 1024, Qt::Uninitialized);
  while (true) {
    const auto read = exchanger->Read(
        reinterpret_cast<std::byte*>(chunk.data()), chunk.size());
    if (read <= 0) break;
    payload.append(chunk.constData(), static_cast<int>(read));
  }
  producer.join();
  ASSERT_EQ(archive_error, 0);
  ASSERT_FALSE(payload.isEmpty());

  // A ustar header keeps the owner's name at 265 and the group's at 297, and
  // a pax header would name them as uname= and gname=.
  EXPECT_FALSE(payload.contains("uname=")) << payload.toStdString();
  EXPECT_FALSE(payload.contains("gname=")) << payload.toStdString();
  constexpr qsizetype kBlock = 512;
  for (qsizetype at = 0; at + kBlock <= payload.size(); at += kBlock) {
    const auto header = payload.mid(at, kBlock);
    if (header.mid(257, 5) != "ustar") continue;
    EXPECT_EQ(QByteArray(header.constData() + 265), QByteArray())
        << "owner name at " << at;
    EXPECT_EQ(QByteArray(header.constData() + 297), QByteArray())
        << "group name at " << at;
    EXPECT_EQ(header.mid(108, 7).toInt(nullptr, 8), 0) << "uid at " << at;
    EXPECT_EQ(header.mid(116, 7).toInt(nullptr, 8), 0) << "gid at " << at;
  }
  if (login.size() >= 3) {
    EXPECT_FALSE(payload.contains(login));
  }
  if (group_name.size() >= 3) {
    EXPECT_FALSE(payload.contains(group_name));
  }
}
#endif

#ifndef Q_OS_WINDOWS
// SECURE_SYMLINKS makes libarchive judge every component of the pathname it is
// handed, and that pathname carries the destination prefix. macOS puts the
// temporary directory under /var, a symlink to /private/var, so an unresolved
// destination lost the first entry of every profile package opened from there
// to "Cannot extract through symlink .../manifest.json" — a property of the
// caller's own destination, nothing the archive brought with it.
TEST(ArchiveFileOperatorTest, ExtractsIntoADestinationReachedThroughASymlink) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto src_dir = temp_dir.path() + "/src";
  ASSERT_TRUE(QDir().mkpath(src_dir));
  CreateTestFile(src_dir, "manifest.json", "{}");

  auto exchanger = GpgFrontend::CreateStandardGFDataExchanger();
  GpgFrontend::GFOperaStatus archive_error = 0;
  std::thread producer([&]() {
    archive_error =
        GpgFrontend::ArchiveFileOperator::NewArchive2DataExchangerSync(
            src_dir, exchanger, GpgFrontend::ArchiveCompression::kGZIP);
  });

  QByteArray payload;
  QByteArray chunk(64 * 1024, Qt::Uninitialized);
  while (true) {
    const auto read = exchanger->Read(
        reinterpret_cast<std::byte*>(chunk.data()), chunk.size());
    if (read <= 0) break;
    payload.append(chunk.constData(), static_cast<int>(read));
  }
  producer.join();
  ASSERT_EQ(archive_error, 0);
  ASSERT_FALSE(payload.isEmpty());

  // The shape macOS hands every caller: a symlinked ancestor, and nothing
  // symlinked below the destination itself.
  const auto real_root = temp_dir.path() + "/real";
  ASSERT_TRUE(QDir().mkpath(real_root));
  const auto linked_root = temp_dir.path() + "/linked";
  ASSERT_EQ(symlink(qPrintable(real_root), qPrintable(linked_root)), 0);

  auto back = GpgFrontend::CreateStandardGFDataExchanger();
  std::thread feeder([&]() {
    back->Write(reinterpret_cast<const std::byte*>(payload.constData()),
                payload.size());
    back->CloseWrite();
  });
  QString reason;
  const auto extract_error =
      GpgFrontend::ArchiveFileOperator::ExtractArchiveFromDataExchangerSync(
          back, linked_root + "/out",
          GpgFrontend::ArchiveExtractPolicy::Strict(), {}, {}, &reason);
  feeder.join();

  ASSERT_EQ(extract_error, 0) << reason.toStdString();
  QFile f(real_root + "/out/manifest.json");
  ASSERT_TRUE(f.open(QIODevice::ReadOnly));
  EXPECT_EQ(f.readAll(), QByteArray("{}"));
}
#endif

TEST(ArchiveFileOperatorTest, ArchiveAndExtract) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  QString src_dir = temp_dir.path() + "/src";
  QDir().mkpath(src_dir);

  CreateTestFile(src_dir, "test1.txt", "hello world 1");
  CreateTestFile(src_dir, "test2.txt", "hello world 2");

  auto exchanger = CreateStandardGFDataExchanger();
  ASSERT_EQ(ArchiveAsync(src_dir, exchanger), 0);

  QTemporaryDir extract_dir;
  ASSERT_TRUE(extract_dir.isValid());
  ASSERT_EQ(ExtractSync(exchanger, extract_dir.path(),
                        ArchiveExtractPolicy::Permissive()),
            0);

  QFile f1(extract_dir.path() + "/test1.txt");
  QFile f2(extract_dir.path() + "/test2.txt");
  ASSERT_TRUE(f1.open(QIODevice::ReadOnly));
  ASSERT_TRUE(f2.open(QIODevice::ReadOnly));
  EXPECT_EQ(f1.readAll(), QByteArray("hello world 1"));
  EXPECT_EQ(f2.readAll(), QByteArray("hello world 2"));
}

TEST(ArchiveFileOperatorTest, DirectoriesIncludingEmptyOnesSurvive) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto src_dir = temp_dir.path() + "/src";

  // an empty directory used to vanish: an entry was written only when the path
  // opened for reading, which never succeeds on a directory
  ASSERT_TRUE(QDir().mkpath(src_dir + "/empty_dir"));
  ASSERT_TRUE(QDir().mkpath(src_dir + "/nested/deeper"));
  CreateTestFile(src_dir + "/nested/deeper", "leaf.txt", "leaf");

  auto exchanger = CreateStandardGFDataExchanger();
  ASSERT_EQ(ArchiveAsync(src_dir, exchanger), 0);

  QTemporaryDir extract_dir;
  ASSERT_TRUE(extract_dir.isValid());
  ASSERT_EQ(ExtractSync(exchanger, extract_dir.path(),
                        ArchiveExtractPolicy::Permissive()),
            0);

  EXPECT_TRUE(QFileInfo(extract_dir.path() + "/empty_dir").isDir());
  EXPECT_TRUE(QFileInfo(extract_dir.path() + "/nested/deeper").isDir());
  QFile leaf(extract_dir.path() + "/nested/deeper/leaf.txt");
  ASSERT_TRUE(leaf.open(QIODevice::ReadOnly));
  EXPECT_EQ(leaf.readAll(), QByteArray("leaf"));
}

TEST(ArchiveFileOperatorTest, GzipRoundTrip) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto src_dir = temp_dir.path() + "/src";
  ASSERT_TRUE(QDir().mkpath(src_dir));
  CreateTestFile(src_dir, "compressible.txt", QByteArray(4096, 'a'));

  auto exchanger = CreateStandardGFDataExchanger();
  ASSERT_EQ(ArchiveAsync(src_dir, exchanger, ArchiveCompression::kGZIP), 0);

  QTemporaryDir extract_dir;
  ASSERT_TRUE(extract_dir.isValid());
  ASSERT_EQ(ExtractSync(exchanger, extract_dir.path(),
                        ArchiveExtractPolicy::Permissive()),
            0);

  QFile f(extract_dir.path() + "/compressible.txt");
  ASSERT_TRUE(f.open(QIODevice::ReadOnly));
  EXPECT_EQ(f.readAll(), QByteArray(4096, 'a'));
}

TEST(ArchiveFileOperatorTest, FilterPrunesWholeSubtree) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto src_dir = temp_dir.path() + "/src";
  ASSERT_TRUE(QDir().mkpath(src_dir + "/keep"));
  ASSERT_TRUE(QDir().mkpath(src_dir + "/drop/inner"));
  CreateTestFile(src_dir + "/keep", "kept.txt", "kept");
  CreateTestFile(src_dir + "/drop/inner", "dropped.txt", "dropped");

  auto exchanger = CreateStandardGFDataExchanger();
  ASSERT_EQ(ArchiveAsync(src_dir, exchanger, ArchiveCompression::kNONE,
                         [](const QString& rel) { return rel != "drop"; }),
            0);

  QTemporaryDir extract_dir;
  ASSERT_TRUE(extract_dir.isValid());
  ASSERT_EQ(ExtractSync(exchanger, extract_dir.path(),
                        ArchiveExtractPolicy::Permissive()),
            0);

  EXPECT_TRUE(QFileInfo::exists(extract_dir.path() + "/keep/kept.txt"));
  EXPECT_FALSE(QFileInfo::exists(extract_dir.path() + "/drop"));
}

// ------------------------------------------------------------ hostile input

TEST(ArchiveFileOperatorTest, RefusesTraversalAndWritesNothingOutside) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto dest = temp_dir.path() + "/dest";
  ASSERT_TRUE(QDir().mkpath(dest));

  QByteArray tar;
  tar.append(TarHeader("../escape.txt", '0', 5));
  tar.append(TarPad("owned"));
  tar.append(TarEnd());

  EXPECT_NE(
      ExtractSync(ExchangerWith(tar), dest, ArchiveExtractPolicy::Permissive()),
      0);

  // the point of the whole guard: the sibling of the destination is untouched
  EXPECT_FALSE(QFileInfo::exists(temp_dir.path() + "/escape.txt"));
  EXPECT_FALSE(QFileInfo::exists(dest + "/escape.txt"));
}

TEST(ArchiveFileOperatorTest, RefusesAbsoluteEntryName) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto dest = temp_dir.path() + "/dest";
  ASSERT_TRUE(QDir().mkpath(dest));

  const auto victim = temp_dir.path() + "/victim.txt";

  QByteArray tar;
  tar.append(TarHeader(victim.toUtf8(), '0', 5));
  tar.append(TarPad("owned"));
  tar.append(TarEnd());

  EXPECT_NE(
      ExtractSync(ExchangerWith(tar), dest, ArchiveExtractPolicy::Permissive()),
      0);
  EXPECT_FALSE(QFileInfo::exists(victim));
}

TEST(ArchiveFileOperatorTest, StrictRefusesSymlinkPermissiveAllowsIt) {
  QByteArray tar;
  tar.append(TarHeader("link", '2', 0, "a.txt"));
  tar.append(TarEnd());

  {
    QTemporaryDir temp_dir;
    ASSERT_TRUE(temp_dir.isValid());
    EXPECT_NE(ExtractSync(ExchangerWith(tar), temp_dir.path() + "/dest",
                          ArchiveExtractPolicy::Strict()),
              0);
  }
  {
    QTemporaryDir temp_dir;
    ASSERT_TRUE(temp_dir.isValid());
    const auto dest = temp_dir.path() + "/dest";
    ASSERT_TRUE(QDir().mkpath(dest));
    EXPECT_EQ(ExtractSync(ExchangerWith(tar), dest,
                          ArchiveExtractPolicy::Permissive()),
              0);
  }
}

TEST(ArchiveFileOperatorTest, StrictRefusesHardlink) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  QByteArray tar;
  tar.append(TarHeader("a.txt", '0', 3));
  tar.append(TarPad("abc"));
  tar.append(TarHeader("b.txt", '1', 0, "a.txt"));
  tar.append(TarEnd());

  EXPECT_NE(ExtractSync(ExchangerWith(tar), temp_dir.path() + "/dest",
                        ArchiveExtractPolicy::Strict()),
            0);
}

/// S_IFREG | 0644, spelled out because mingw has no <sys/stat.h> S_IFREG.
constexpr quint64 kRegularFileMode = 0100644;

// Permissive() keeps hard links for the folders users encrypt themselves, but
// only between files of the same archive. A link naming anything else was a
// write into that file: a decrypted .tar.gpg could replace ~/.bashrc.
TEST(ArchiveFileOperatorTest, PermissiveKeepsHardlinksInsideTheArchive) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto dest = temp_dir.path() + "/dest";
  ASSERT_TRUE(QDir().mkpath(dest));

  QByteArray tar;
  tar.append(TarHeader("a.txt", '0', 3));
  tar.append(TarPad("abc"));
  tar.append(TarHeader("b.txt", '1', 0, "./a.txt", kRegularFileMode));
  tar.append(TarEnd());

  ASSERT_EQ(
      ExtractSync(ExchangerWith(tar), dest, ArchiveExtractPolicy::Permissive()),
      0);
  QFile b(dest + "/b.txt");
  ASSERT_TRUE(b.open(QIODevice::ReadOnly));
  EXPECT_EQ(b.readAll(), QByteArray("abc"));
}

TEST(ArchiveFileOperatorTest, PermissiveRefusesHardlinksOutOfTheArchive) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto victim = temp_dir.path() + "/victim.txt";
  CreateTestFile(temp_dir.path(), "victim.txt", "original");

  const QList<QByteArray> targets = {
      victim.toUtf8(),  // absolute
      "../victim.txt",  // escapes the destination
      "victim.txt",     // relative, but not a file this archive wrote
      "dir",            // an entry this archive wrote, but not a file
  };

  for (const auto& target : targets) {
    const auto dest = temp_dir.path() + "/dest";
    QDir(dest).removeRecursively();
    ASSERT_TRUE(QDir().mkpath(dest));

    QByteArray tar;
    // The mode carries the regular-file bits and the entry carries data,
    // which is what makes libarchive write through the link it created.
    tar.append(TarHeader("dir/", '5', 0));
    tar.append(TarHeader("inside.txt", '1', 8, target, kRegularFileMode));
    tar.append(TarPad("ATTACKER"));
    tar.append(TarEnd());

    EXPECT_NE(ExtractSync(ExchangerWith(tar), dest,
                          ArchiveExtractPolicy::Permissive()),
              0)
        << "hard link to " << target.constData() << " was extracted";
    EXPECT_FALSE(QFileInfo::exists(dest + "/inside.txt"))
        << "hard link to " << target.constData() << " was created";

    QFile v(victim);
    ASSERT_TRUE(v.open(QIODevice::ReadOnly));
    EXPECT_EQ(v.readAll(), QByteArray("original"));
  }
}

TEST(ArchiveFileOperatorTest, StrictRefusesDeviceAndFifoEntries) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  QByteArray tar;
  tar.append(TarHeader("pipe", '6', 0));  // FIFO
  tar.append(TarEnd());

  EXPECT_NE(ExtractSync(ExchangerWith(tar), temp_dir.path() + "/dest",
                        ArchiveExtractPolicy::Strict()),
            0);
}

TEST(ArchiveFileOperatorTest, EnforcesEntryCountLimit) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  QByteArray tar;
  for (int i = 0; i < 5; ++i) {
    tar.append(TarHeader(QByteArray("f") + QByteArray::number(i), '0', 1));
    tar.append(TarPad("x"));
  }
  tar.append(TarEnd());

  auto policy = ArchiveExtractPolicy::Strict();
  policy.max_entries = 3;

  EXPECT_NE(ExtractSync(ExchangerWith(tar), temp_dir.path() + "/dest", policy),
            0);
}

TEST(ArchiveFileOperatorTest, EnforcesPerEntryAndTotalSizeLimits) {
  {
    QTemporaryDir temp_dir;
    ASSERT_TRUE(temp_dir.isValid());
    QByteArray tar;
    tar.append(TarHeader("big.bin", '0', 4096));
    tar.append(TarPad(QByteArray(4096, 'z')));
    tar.append(TarEnd());

    auto policy = ArchiveExtractPolicy::Strict();
    policy.max_entry_bytes = 1024;
    policy.max_total_bytes = -1;
    EXPECT_NE(
        ExtractSync(ExchangerWith(tar), temp_dir.path() + "/dest", policy), 0);
  }
  {
    QTemporaryDir temp_dir;
    ASSERT_TRUE(temp_dir.isValid());
    QByteArray tar;
    for (int i = 0; i < 4; ++i) {
      tar.append(TarHeader(QByteArray("f") + QByteArray::number(i), '0', 1024));
      tar.append(TarPad(QByteArray(1024, 'z')));
    }
    tar.append(TarEnd());

    auto policy = ArchiveExtractPolicy::Strict();
    policy.max_entry_bytes = 2048;
    policy.max_total_bytes = 2048;
    EXPECT_NE(
        ExtractSync(ExchangerWith(tar), temp_dir.path() + "/dest", policy), 0);
  }
}

// A long extraction can be stopped while it writes: keep_going hears the
// bytes written so far, and a "no" ends the walk there, said as stopped.
TEST(ArchiveFileOperatorTest, AnExtractionStopsWhenAskedTo) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  QByteArray tar;
  for (int i = 0; i < 2; ++i) {
    tar.append(TarHeader(QByteArray("f") + QByteArray::number(i), '0', 1024));
    tar.append(TarPad(QByteArray(1024, 'z')));
  }
  tar.append(TarEnd());
  const auto archive = temp_dir.path() + "/two.tar";
  {
    QFile file(archive);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    ASSERT_EQ(file.write(tar), tar.size());
  }

  // Asked all the way: everything is written, the count running on across
  // entries.
  auto policy = ArchiveExtractPolicy::Permissive();
  QList<qint64> heard;
  policy.keep_going = [&heard](qint64 written) {
    heard << written;
    return true;
  };
  const auto whole = temp_dir.path() + "/whole";
  ASSERT_TRUE(QDir().mkpath(whole));
  EXPECT_EQ(GpgFrontend::ArchiveFileOperator::ExtractArchiveFromFileSync(
                archive, whole, policy),
            0U);
  ASSERT_FALSE(heard.isEmpty());
  EXPECT_EQ(heard.last(), 2048);
  EXPECT_TRUE(QFileInfo::exists(whole + "/f1"));

  // Stopped in the first entry: nothing after it is written.
  policy.keep_going = [](qint64) { return false; };
  const auto stopped = temp_dir.path() + "/stopped";
  ASSERT_TRUE(QDir().mkpath(stopped));
  QString reason;
  auto refusal = GpgFrontend::ArchiveRefusal::kNONE;
  EXPECT_NE(GpgFrontend::ArchiveFileOperator::ExtractArchiveFromFileSync(
                archive, stopped, policy, {}, {}, &reason, &refusal),
            0U);
  EXPECT_EQ(reason, "it was stopped");
  EXPECT_EQ(refusal, GpgFrontend::ArchiveRefusal::kSTOPPED);
  EXPECT_FALSE(QFileInfo::exists(stopped + "/f1"));

  // More than the policy allows: said as a kind a caller can word.
  auto small = ArchiveExtractPolicy::Strict(1024);
  const auto too_much = temp_dir.path() + "/too_much";
  reason.clear();
  EXPECT_NE(GpgFrontend::ArchiveFileOperator::ExtractArchiveFromFileSync(
                archive, too_much, small, {}, {}, &reason, &refusal),
            0U);
  EXPECT_EQ(refusal, GpgFrontend::ArchiveRefusal::kTOO_LARGE)
      << reason.toStdString();
}

TEST(ArchiveFileOperatorTest, StrictRemovesDestinationOnAbort) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto dest = temp_dir.path() + "/dest";

  QByteArray tar;
  tar.append(TarHeader("good.txt", '0', 4));
  tar.append(TarPad("good"));
  tar.append(TarHeader("../escape.txt", '0', 5));
  tar.append(TarPad("owned"));
  tar.append(TarEnd());

  EXPECT_NE(
      ExtractSync(ExchangerWith(tar), dest, ArchiveExtractPolicy::Strict()), 0);

  // a half-extracted tree left behind would later be adopted as a real profile
  EXPECT_FALSE(QFileInfo::exists(dest));
  EXPECT_FALSE(QFileInfo::exists(temp_dir.path() + "/escape.txt"));
}

// The archive can make a folder read-only before the entry that is refused, and
// what it put inside still has to go.
TEST(ArchiveFileOperatorTest, StrictRemovesAReadOnlyFolderOnAbort) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto dest = temp_dir.path() + "/dest";

  QByteArray tar;
  tar.append(TarHeader("d/", '5', 0, {}, 0500));
  tar.append(TarHeader("d/pubring.kbx", '0', 4));
  tar.append(TarPad("keys"));
  tar.append(TarHeader("../escape.txt", '0', 5));
  tar.append(TarPad("owned"));
  tar.append(TarEnd());

  EXPECT_NE(
      ExtractSync(ExchangerWith(tar), dest, ArchiveExtractPolicy::Strict()), 0);

  EXPECT_FALSE(QFileInfo::exists(dest + "/d/pubring.kbx"));
  EXPECT_FALSE(QFileInfo::exists(dest));
}

TEST(ArchiveFileOperatorTest, StrictRefusesNonEmptyDestination) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto dest = temp_dir.path() + "/dest";
  ASSERT_TRUE(QDir().mkpath(dest));
  CreateTestFile(dest, "already_here.txt", "precious");

  QByteArray tar;
  tar.append(TarHeader("a.txt", '0', 1));
  tar.append(TarPad("x"));
  tar.append(TarEnd());

  EXPECT_NE(
      ExtractSync(ExchangerWith(tar), dest, ArchiveExtractPolicy::Strict()), 0);

  // refusing must not destroy what was already there
  EXPECT_TRUE(QFileInfo::exists(dest + "/already_here.txt"));
}

TEST(ArchiveFileOperatorTest, StrictCreatesMissingDestination) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto dest = temp_dir.path() + "/fresh";

  QByteArray tar;
  tar.append(TarHeader("a.txt", '0', 3));
  tar.append(TarPad("abc"));
  tar.append(TarEnd());

  EXPECT_EQ(
      ExtractSync(ExchangerWith(tar), dest, ArchiveExtractPolicy::Strict()), 0);
  QFile f(dest + "/a.txt");
  ASSERT_TRUE(f.open(QIODevice::ReadOnly));
  EXPECT_EQ(f.readAll(), QByteArray("abc"));
}

// ------------------------------------------------------------------- legacy

// The note on a damaged archive says how far it was read. The entries were
// counted only under an entry ceiling, so without one it always said 0.
TEST(ArchiveFileOperatorTest, ADamagedArchiveSaysHowFarItWasRead) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto tar = TarHeader("a.txt", '0', 3) + TarPad("abc") +
                   TarHeader("b.txt", '0', 3) + TarPad("def") +
                   QByteArray(kTarBlock, 'x') + TarEnd();

  QString reason;
  const auto error =
      GpgFrontend::ArchiveFileOperator::ExtractArchiveFromDataExchangerSync(
          ExchangerWith(tar), dir.path() + "/out",
          GpgFrontend::ArchiveExtractPolicy::Permissive(), {}, {}, &reason);
  EXPECT_NE(error, 0U);
  EXPECT_TRUE(reason.contains("past entry 2")) << reason.toStdString();
}

TEST(ArchiveFileOperatorTest, HandleInvalidInput) {
  auto exchanger = CreateStandardGFDataExchanger();
  const auto archive_err = ArchiveAsync("/not/exist", exchanger);
  ASSERT_TRUE(archive_err.has_value());
  EXPECT_NE(*archive_err, 0);

  QTemporaryDir temp_dir;
  EXPECT_EQ(ExtractSync(exchanger, temp_dir.path(),
                        ArchiveExtractPolicy::Permissive()),
            0);
}
// ------------------------------------------------- failures must stay visible

#ifndef Q_OS_WINDOWS
TEST(ArchiveFileOperatorTest, AnEntryTheDestinationRefusesFailsTheExtraction) {
  if (geteuid() == 0) {
    GTEST_SKIP() << "root ignores the permission this test relies on";
  }

  QTemporaryDir out_dir;
  ASSERT_TRUE(out_dir.isValid());
  const auto dest = out_dir.path() + "/dest";
  ASSERT_TRUE(QDir().mkpath(dest));

  // Read-only, so creating the entry's file inside it cannot succeed. This is
  // the shape a full disk takes as far as the extractor is concerned: the entry
  // was refused, and it used to be skipped and the extraction called a success,
  // which mounts a profile with files missing.
  ASSERT_TRUE(QFile::setPermissions(
      dest, QFileDevice::ReadOwner | QFileDevice::ExeOwner));

  QByteArray tar;
  tar.append(TarHeader("wanted.txt", '0', 5));
  tar.append(TarPad("hello"));
  tar.append(TarEnd());

  const auto ret =
      GpgFrontend::ArchiveFileOperator::ExtractArchiveFromDataExchangerSync(
          ExchangerWith(tar), dest,
          GpgFrontend::ArchiveExtractPolicy::Permissive());

  // Restored before the assertion, so a failure still leaves a removable dir.
  QFile::setPermissions(dest, QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                  QFileDevice::ExeOwner);

  EXPECT_NE(ret, 0U) << "an entry the destination refused was dropped silently";
  EXPECT_FALSE(QFileInfo::exists(dest + "/wanted.txt"));
}
#endif

TEST(ArchiveFileOperatorTest, ASinkThatRefusesEveryWriteIsNotASuccessfulPack) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  CreateTestFile(temp_dir.path(), "a.txt", "hello");

  // Closed before a byte is asked of it, so every write the archive attempts
  // fails -- including the last one, which a gzip filter only makes at close.
  // That final flush is the one this used to return success in spite of.
  auto exchanger = GpgFrontend::CreateStandardGFDataExchanger();
  exchanger->CloseWrite();

  bool done = false;
  const auto next = [&](GpgFrontend::ArchiveMemberEntry& out) {
    if (done) return false;
    done = true;
    out.relative_path = "a.txt";
    out.source_file = temp_dir.path() + "/a.txt";
    return true;
  };

  EXPECT_NE(GpgFrontend::ArchiveFileOperator::NewArchiveFromMembersSync(
                next, exchanger, GpgFrontend::ArchiveCompression::kGZIP),
            0U)
      << "an archive nothing could be written to was reported as written";
}

TEST(ArchiveFileOperatorTest, AMemberShorterThanItsDeclaredSizeFailsThePack) {
  // A file whose stat size is larger than what reading it yields. sysfs
  // attributes are the reliable example: 4096 declared, a handful of bytes
  // actually there. The header is written from the declared size, so packing
  // one used to emit a null-padded member and report success -- which is what a
  // keyring file hitting a read error would have done.
  const QString probe = "/sys/devices/system/cpu/online";
  const QFileInfo info(probe);
  if (!info.isReadable() || info.size() <= 0) {
    GTEST_SKIP() << "no file with an over-declared size available here";
  }
  {
    QFile f(probe);
    ASSERT_TRUE(f.open(QIODevice::ReadOnly));
    if (f.readAll().size() >= info.size()) {
      GTEST_SKIP() << probe.toStdString() << " does not over-declare its size";
    }
  }

  auto exchanger = GpgFrontend::CreateStandardGFDataExchanger();
  GpgFrontend::GFOperaStatus ret = 0;
  bool done = false;
  const auto next = [&](GpgFrontend::ArchiveMemberEntry& out) {
    if (done) return false;
    done = true;
    out.relative_path = "short.txt";
    out.source_file = probe;
    return true;
  };

  std::thread producer([&]() {
    ret = GpgFrontend::ArchiveFileOperator::NewArchiveFromMembersSync(
        next, exchanger, GpgFrontend::ArchiveCompression::kNONE);
  });

  QByteArray chunk(64 * 1024, Qt::Uninitialized);
  while (exchanger->Read(reinterpret_cast<std::byte*>(chunk.data()),
                         chunk.size()) > 0) {
  }
  producer.join();

  EXPECT_NE(ret, 0U) << "a member that came up short was padded and passed off "
                        "as complete";
}

// --------------------------------------------- the zip container and its rules

namespace {

/// Build an archive in memory from bytes in hand, in the given format.
auto PackMembers(const QList<QPair<QString, QByteArray>>& members,
                 GpgFrontend::ArchiveFormat format, const QString& out_path,
                 GpgFrontend::ArchiveCompression compression =
                     GpgFrontend::ArchiveCompression::kNONE) -> bool {
  QFile out(out_path);
  if (!out.open(QIODevice::WriteOnly)) return false;

  auto exchanger = GpgFrontend::CreateStandardGFDataExchanger();
  GpgFrontend::GFOperaStatus ret = 0;
  std::thread producer([&]() {
    qsizetype index = 0;
    ret = GpgFrontend::ArchiveFileOperator::NewArchiveFromMembersSync(
        [&](GpgFrontend::ArchiveMemberEntry& entry) {
          if (index >= members.size()) return false;
          const auto& m = members.at(index++);
          entry.relative_path = m.first;
          entry.bytes = GpgFrontend::GFBuffer(m.second);
          return true;
        },
        exchanger, compression, format);
  });

  QByteArray chunk(64 * 1024, Qt::Uninitialized);
  while (true) {
    const auto n = exchanger->Read(reinterpret_cast<std::byte*>(chunk.data()),
                                   chunk.size());
    if (n <= 0) break;
    out.write(chunk.constData(), n);
  }
  producer.join();
  out.close();
  return ret == 0;
}

}  // namespace

TEST(ArchiveZipTest, RoundTripsThroughTheZipContainer) {
  // Reading needed no change at all: the reader already turns on every format
  // libarchive knows, so a zip is recognised by its bytes. This pins that the
  // selector on the writing side actually produces one, and that the existing
  // extraction path reads it back unchanged.
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto zip = dir.path() + "/a.zip";

  ASSERT_TRUE(PackMembers({{"a/one.txt", QByteArray("first")},
                           {"b/two.bin", QByteArray(1024, '\x7f')}},
                          GpgFrontend::ArchiveFormat::kZIP, zip));

  QFile probe(zip);
  ASSERT_TRUE(probe.open(QIODevice::ReadOnly));
  EXPECT_TRUE(probe.read(2).startsWith("PK"));
  probe.close();

  QMap<QString, QByteArray> back;
  QTemporaryDir nowhere;
  ASSERT_TRUE(nowhere.isValid());
  const auto error =
      GpgFrontend::ArchiveFileOperator::ExtractArchiveFromFileSync(
          zip, nowhere.path(), GpgFrontend::ArchiveExtractPolicy::Permissive(),
          [](const QString&) { return true; },
          [&](const QString& path, const GpgFrontend::GFBuffer& bytes) {
            back.insert(path, bytes.ConvertToQByteArray());
            return true;
          });
  EXPECT_EQ(error, 0U);
  EXPECT_EQ(back.value("a/one.txt"), QByteArray("first"));
  EXPECT_EQ(back.value("b/two.bin"), QByteArray(1024, '\x7f'));
}

namespace {

/// Every entry of @p archive, claimed so nothing is written to disk.
auto ReadAllMembers(const QString& archive) -> QMap<QString, QByteArray> {
  QMap<QString, QByteArray> back;
  QTemporaryDir nowhere;
  if (!nowhere.isValid()) return back;
  const auto error =
      GpgFrontend::ArchiveFileOperator::ExtractArchiveFromFileSync(
          archive, nowhere.path(),
          GpgFrontend::ArchiveExtractPolicy::Permissive(),
          [](const QString&) { return true; },
          [&](const QString& path, const GpgFrontend::GFBuffer& bytes) {
            back.insert(path, bytes.ConvertToQByteArray());
            return true;
          });
  if (error != 0) back.clear();
  return back;
}

}  // namespace

TEST(ArchiveZipTest, DeflatedEntriesRoundTripAndAreSmaller) {
  // The phone hands its folders out as zips anyone can open, so they are
  // deflated the way every zip tool expects rather than stored.
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto stored = dir.path() + "/stored.zip";
  const auto deflated = dir.path() + "/deflated.zip";
  const QByteArray text = QByteArray("the same line again\n").repeated(4096);
  const QList<QPair<QString, QByteArray>> members{
      {"notes/a.txt", text}, {"notes/b.bin", QByteArray(8192, '\0')}};

  ASSERT_TRUE(PackMembers(members, GpgFrontend::ArchiveFormat::kZIP, stored));
  ASSERT_TRUE(PackMembers(members, GpgFrontend::ArchiveFormat::kZIP, deflated,
                          GpgFrontend::ArchiveCompression::kDEFLATE));

  // libarchive pads its output to 10 KiB blocks, so the ratio is modest.
  EXPECT_LT(QFileInfo(deflated).size() * 4, QFileInfo(stored).size());

  const auto back = ReadAllMembers(deflated);
  EXPECT_EQ(back.value("notes/a.txt"), text);
  EXPECT_EQ(back.value("notes/b.bin"), QByteArray(8192, '\0'));
}

TEST(ArchiveZipTest, NonAsciiNamesAreWrittenAsUtf8) {
  // A zip that does not set the UTF-8 flag (general purpose bit 11) has its
  // names read as CP437 by most unzip tools: a folder of "Lebenslauf_Müller"
  // would come back garbled.
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto zip = dir.path() + "/names.zip";
  const auto name = QStringLiteral("Bilder/Grüße_写真.txt");

  ASSERT_TRUE(PackMembers({{name, QByteArray("hello")}},
                          GpgFrontend::ArchiveFormat::kZIP, zip,
                          GpgFrontend::ArchiveCompression::kDEFLATE));

  QFile probe(zip);
  ASSERT_TRUE(probe.open(QIODevice::ReadOnly));
  const auto head = probe.read(30 + name.toUtf8().size());
  probe.close();
  ASSERT_TRUE(head.startsWith("PK\x03\x04"));
  const auto flags =
      static_cast<quint8>(head.at(6)) | (static_cast<quint8>(head.at(7)) << 8);
  EXPECT_NE(flags & 0x0800, 0) << "the UTF-8 name flag is not set";
  EXPECT_EQ(head.mid(30), name.toUtf8());

  EXPECT_EQ(ReadAllMembers(zip).value(name), QByteArray("hello"));
}

TEST(ArchiveZipTest, DeflateAsksNothingOfATar) {
  // Deflate belongs to zip entries; a pax archive asked for it is written
  // plain rather than refused, and still reads back.
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto tar = dir.path() + "/plain.tar";
  ASSERT_TRUE(PackMembers({{"a.txt", QByteArray("plain")}},
                          GpgFrontend::ArchiveFormat::kPAX_RESTRICTED, tar,
                          GpgFrontend::ArchiveCompression::kDEFLATE));

  QFile probe(tar);
  ASSERT_TRUE(probe.open(QIODevice::ReadOnly));
  EXPECT_EQ(probe.read(512).mid(257, 5), QByteArray("ustar"));
  probe.close();
  EXPECT_EQ(ReadAllMembers(tar).value("a.txt"), QByteArray("plain"));
}

TEST(ArchiveZipTest, ExtractFromFileReportsAnUnreadablePath) {
  QString reason;
  auto refusal = GpgFrontend::ArchiveRefusal::kNONE;
  const auto error =
      GpgFrontend::ArchiveFileOperator::ExtractArchiveFromFileSync(
          "/nonexistent/nowhere.zip", QDir::tempPath(),
          GpgFrontend::ArchiveExtractPolicy::Permissive(), {}, {}, &reason,
          &refusal);
  EXPECT_NE(error, 0U);
  EXPECT_FALSE(reason.isEmpty());
  EXPECT_EQ(refusal, GpgFrontend::ArchiveRefusal::kUNREADABLE);
}

namespace {

/// Walk an archive with a policy, claiming every entry so nothing is written.
auto WalkWithPolicy(const QString& archive,
                    const GpgFrontend::ArchiveExtractPolicy& policy)
    -> GpgFrontend::GFOperaStatus {
  QTemporaryDir nowhere;
  if (!nowhere.isValid()) return -1;
  return GpgFrontend::ArchiveFileOperator::ExtractArchiveFromFileSync(
      archive, nowhere.path(), policy, [](const QString&) { return true; },
      [](const QString&, const GpgFrontend::GFBuffer&) { return true; });
}

}  // namespace

TEST(ArchiveZipTest, DuplicatePathsAreRefusedOnlyWhenAsked) {
  // Zip permits repeated entry names. That is harmless until something decides
  // what an archive holds by reading it separately from whoever extracts it --
  // hashing the first copy and extracting the last is the whole of a split
  // view, and neither half is wrong on its own.
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto zip = dir.path() + "/dup.zip";
  ASSERT_TRUE(
      PackMembers({{"x.txt", QByteArray("one")}, {"x.txt", QByteArray("two")}},
                  GpgFrontend::ArchiveFormat::kZIP, zip));

  EXPECT_EQ(
      WalkWithPolicy(zip, GpgFrontend::ArchiveExtractPolicy::Permissive()), 0U);

  auto policy = GpgFrontend::ArchiveExtractPolicy::Permissive();
  policy.reject_duplicate_paths = true;
  EXPECT_NE(WalkWithPolicy(zip, policy), 0U);
}

TEST(ArchiveZipTest, CaseCollidingPathsAreRefusedOnlyWhenAsked) {
  // Two files here, one file on macOS or Windows. An archive relying on the
  // difference extracts to a different tree depending on who unpacks it.
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto zip = dir.path() + "/case.zip";
  ASSERT_TRUE(PackMembers({{"bin/Module.so", QByteArray("one")},
                           {"bin/module.so", QByteArray("two")}},
                          GpgFrontend::ArchiveFormat::kZIP, zip));

  EXPECT_EQ(
      WalkWithPolicy(zip, GpgFrontend::ArchiveExtractPolicy::Permissive()), 0U);

  auto policy = GpgFrontend::ArchiveExtractPolicy::Permissive();
  policy.reject_case_colliding_paths = true;
  EXPECT_NE(WalkWithPolicy(zip, policy), 0U);

  // And a duplicate check alone does not catch it: the paths are distinct.
  auto only_duplicates = GpgFrontend::ArchiveExtractPolicy::Permissive();
  only_duplicates.reject_duplicate_paths = true;
  EXPECT_EQ(WalkWithPolicy(zip, only_duplicates), 0U);
}

TEST(ArchiveZipTest, ACompressionBombIsRefusedByRatio) {
  // The size limits cap what an archive unpacks to. They do not cap how little
  // it costs to ask: a few kilobytes of zeros inflate to hundreds of megabytes,
  // and a ceiling generous enough to be useful is exactly the one that pays.
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto gz = dir.path() + "/bomb.tar.gz";

  QFile out(gz);
  ASSERT_TRUE(out.open(QIODevice::WriteOnly));
  auto exchanger = GpgFrontend::CreateStandardGFDataExchanger();
  bool done = false;
  std::thread producer([&]() {
    GpgFrontend::ArchiveFileOperator::NewArchiveFromMembersSync(
        [&](GpgFrontend::ArchiveMemberEntry& entry) {
          if (done) return false;
          done = true;
          entry.relative_path = "zeros.bin";
          // Compresses to almost nothing, which is the point.
          entry.bytes =
              GpgFrontend::GFBuffer(QByteArray(32 * 1024 * 1024, '\0'));
          return true;
        },
        exchanger, GpgFrontend::ArchiveCompression::kGZIP,
        GpgFrontend::ArchiveFormat::kPAX_RESTRICTED);
  });
  QByteArray chunk(64 * 1024, Qt::Uninitialized);
  while (true) {
    const auto n = exchanger->Read(reinterpret_cast<std::byte*>(chunk.data()),
                                   chunk.size());
    if (n <= 0) break;
    out.write(chunk.constData(), n);
  }
  producer.join();
  out.close();

  // Well inside every size limit: 32 MiB out of a 64 MiB allowance.
  auto generous = GpgFrontend::ArchiveExtractPolicy::Strict(64 * 1024 * 1024);
  EXPECT_EQ(WalkWithPolicy(gz, generous), 0U);

  // And refused the moment the ratio is bounded, without moving any of them.
  generous.max_compression_ratio = 100;
  EXPECT_NE(WalkWithPolicy(gz, generous), 0U);
}

// A folder decrypted from a message is an uncompressed tar, as the desktop
// writes one, or a zip, as the phone does. Its sender chose the bytes: a
// decompression filter would turn a small message into a full disk, so no
// filter is read, and the files may hold no more than the rPGP engine would
// decompress from it.
TEST(ArchiveZipTest, ADecryptedFolderIsAPlainTarOrZip) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const QList<QPair<QString, QByteArray>> members = {
      {"a.txt", QByteArray("alpha")}, {"sub/b.txt", QByteArray(4096, 'b')}};

  constexpr qint64 kGiB = 1024LL * 1024 * 1024;
  const auto policy = GpgFrontend::ArchiveExtractPolicy::DecryptedFolder(1024);
  EXPECT_TRUE(policy.folder_formats_only);
  EXPECT_EQ(policy.max_total_bytes, 4 * kGiB);
  const auto large =
      GpgFrontend::ArchiveExtractPolicy::DecryptedFolder(8 * kGiB);
  EXPECT_EQ(large.max_total_bytes, 8 * kGiB * 4096);
  EXPECT_FALSE(policy.allow_escaping_symlinks);

  const auto tar = dir.path() + "/plain.tar";
  ASSERT_TRUE(
      PackMembers(members, GpgFrontend::ArchiveFormat::kPAX_RESTRICTED, tar));
  EXPECT_EQ(WalkWithPolicy(tar, policy), 0U);

  const auto gz = dir.path() + "/packed.tar.gz";
  ASSERT_TRUE(PackMembers(members, GpgFrontend::ArchiveFormat::kPAX_RESTRICTED,
                          gz, GpgFrontend::ArchiveCompression::kGZIP));
  EXPECT_EQ(WalkWithPolicy(gz, GpgFrontend::ArchiveExtractPolicy::Permissive()),
            0U);
  EXPECT_NE(WalkWithPolicy(gz, policy), 0U);

  // The phone's zip, its entries deflated.
  const auto zip = dir.path() + "/packed.zip";
  ASSERT_TRUE(PackMembers(members, GpgFrontend::ArchiveFormat::kZIP, zip,
                          GpgFrontend::ArchiveCompression::kDEFLATE));
  EXPECT_EQ(WalkWithPolicy(zip, policy), 0U);

  // Either one with more file data than allowed is refused as it streams:
  // for the zip, what it inflates to is counted, not what it says.
  auto small = policy;
  small.max_total_bytes = 1024;
  EXPECT_NE(WalkWithPolicy(tar, small), 0U);
  EXPECT_NE(WalkWithPolicy(zip, small), 0U);
}

namespace {

/// The CRC-32 a zip records for @p data.
auto ZipCrc32(const QByteArray& data) -> quint32 {
  quint32 crc = 0xFFFFFFFFU;
  for (const auto byte : data) {
    crc ^= static_cast<quint8>(byte);
    for (int bit = 0; bit < 8; ++bit) {
      crc = (crc >> 1) ^ (0xEDB88320U & (0U - (crc & 1U)));
    }
  }
  return ~crc;
}

/// A zip of one entry stored as given, written by hand: what no zip writer
/// here produces (another method, an encrypted entry) can be tried. Local
/// header and end record only, as a streamed zip is read.
auto HandMadeZip(const QString& path, const QByteArray& name,
                 const QByteArray& data, quint16 method, quint16 flags)
    -> bool {
  QByteArray zip;
  const auto u16 = [&zip](quint16 v) {
    zip.append(static_cast<char>(v & 0xFF));
    zip.append(static_cast<char>(v >> 8));
  };
  const auto u32 = [&](quint32 v) {
    u16(static_cast<quint16>(v & 0xFFFF));
    u16(static_cast<quint16>(v >> 16));
  };
  u32(0x04034B50U);  // local file header
  u16(20);           // version needed
  u16(flags);
  u16(method);
  u16(0);  // time
  u16(0);  // date
  u32(ZipCrc32(data));
  u32(static_cast<quint32>(data.size()));
  u32(static_cast<quint32>(data.size()));
  u16(static_cast<quint16>(name.size()));
  u16(0);  // extra length
  zip.append(name);
  zip.append(data);
  u32(0x06054B50U);  // end of central directory, empty
  zip.append(QByteArray(18, '\0'));

  QFile out(path);
  return out.open(QIODevice::WriteOnly) && out.write(zip) == zip.size();
}

auto ExtractRefusal(const QString& archive) -> GpgFrontend::ArchiveRefusal {
  QTemporaryDir out;
  auto refusal = GpgFrontend::ArchiveRefusal::kNONE;
  QString reason;
  if (GpgFrontend::ArchiveFileOperator::ExtractArchiveFromFileSync(
          archive, out.path() + "/x",
          GpgFrontend::ArchiveExtractPolicy::DecryptedFolder(1024), {}, {},
          &reason, &refusal) == 0) {
    return GpgFrontend::ArchiveRefusal::kNONE;
  }
  return refusal == GpgFrontend::ArchiveRefusal::kNONE
             ? GpgFrontend::ArchiveRefusal::kUNREADABLE
             : refusal;
}

}  // namespace

// A zip carries what a tar cannot: other compression methods, encryption, a
// name twice. A decrypted folder's zip is held to what the phone writes.
TEST(ArchiveZipTest, ADecryptedFolderZipIsHeldToWhatThePhoneWrites) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  using GpgFrontend::ArchiveRefusal;

  // Stored, as written by hand: read.
  const auto stored = dir.path() + "/stored.zip";
  ASSERT_TRUE(HandMadeZip(stored, "a.txt", "alpha", 0, 0));
  EXPECT_EQ(ExtractRefusal(stored), ArchiveRefusal::kNONE);

  // Another method (bzip2) is never handed to its decompressor.
  const auto bzip2 = dir.path() + "/bzip2.zip";
  ASSERT_TRUE(HandMadeZip(bzip2, "a.txt", "alpha", 12, 0));
  EXPECT_EQ(ExtractRefusal(bzip2), ArchiveRefusal::kUNSUPPORTED);

  // Nor is an encrypted entry.
  const auto encrypted = dir.path() + "/encrypted.zip";
  ASSERT_TRUE(HandMadeZip(encrypted, "a.txt", "alpha", 0, 0x0001));
  EXPECT_EQ(ExtractRefusal(encrypted), ArchiveRefusal::kUNSUPPORTED);

  // A name twice, and two names one file system stores as one file.
  const auto twice = dir.path() + "/twice.zip";
  ASSERT_TRUE(PackMembers({{"a.txt", "one"}, {"a.txt", "two"}},
                          GpgFrontend::ArchiveFormat::kZIP, twice,
                          GpgFrontend::ArchiveCompression::kDEFLATE));
  EXPECT_EQ(ExtractRefusal(twice), ArchiveRefusal::kNAME_TWICE);
  const auto cased = dir.path() + "/cased.zip";
  ASSERT_TRUE(PackMembers({{"A.txt", "one"}, {"a.txt", "two"}},
                          GpgFrontend::ArchiveFormat::kZIP, cased,
                          GpgFrontend::ArchiveCompression::kDEFLATE));
  EXPECT_EQ(ExtractRefusal(cased), ArchiveRefusal::kNAME_TWICE);

  // A tar keeps its own rules: the same names twice are a tar's to overwrite.
  const auto tar_twice = dir.path() + "/twice.tar";
  ASSERT_TRUE(PackMembers({{"a.txt", "one"}, {"a.txt", "two"}},
                          GpgFrontend::ArchiveFormat::kPAX_RESTRICTED,
                          tar_twice));
  EXPECT_EQ(ExtractRefusal(tar_twice), ArchiveRefusal::kNONE);
}

// The tar crate, which the rPGP engine packed folders with, and `tar -C dir .`
// both start with "./", the folder itself. It is the destination, so there is
// nothing to make; only a folder may be named so.
TEST(ArchiveZipTest, TheRootFolderEntryIsTheDestination) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  const auto pack = [](const QString& path, bool root_is_folder) {
    QFile out(path);
    if (!out.open(QIODevice::WriteOnly)) return false;
    int next = 0;
    return GpgFrontend::ArchiveFileOperator::NewArchiveFromMembersToSink(
               [&](GpgFrontend::ArchiveMemberEntry& entry) {
                 switch (next++) {
                   case 0:
                     entry.relative_path = "./";
                     if (root_is_folder) {
                       entry.directory = true;
                     } else {
                       entry.bytes = GpgFrontend::GFBuffer(QByteArray("x"));
                     }
                     return true;
                   case 1:
                     entry.relative_path = "./a.txt";
                     entry.bytes = GpgFrontend::GFBuffer(QByteArray("alpha"));
                     return true;
                   default:
                     return false;
                 }
               },
               [&](const char* data, qint64 size) {
                 return out.write(data, size) == size;
               },
               GpgFrontend::ArchiveCompression::kNONE,
               GpgFrontend::ArchiveFormat::kPAX_RESTRICTED) == 0 &&
           out.flush();
  };

  const auto tar = dir.path() + "/rooted.tar";
  ASSERT_TRUE(pack(tar, true));
  for (const auto& policy :
       {GpgFrontend::ArchiveExtractPolicy::DecryptedFolder(1024),
        GpgFrontend::ArchiveExtractPolicy::Strict()}) {
    QTemporaryDir out;
    ASSERT_TRUE(out.isValid());
    EXPECT_EQ(GpgFrontend::ArchiveFileOperator::ExtractArchiveFromFileSync(
                  tar, out.path() + "/x", policy),
              0U);
    EXPECT_TRUE(QFile::exists(out.path() + "/x/a.txt"));
  }

  const auto file_root = dir.path() + "/file-root.tar";
  ASSERT_TRUE(pack(file_root, false));
  QTemporaryDir out;
  ASSERT_TRUE(out.isValid());
  EXPECT_NE(GpgFrontend::ArchiveFileOperator::ExtractArchiveFromFileSync(
                file_root, out.path() + "/x",
                GpgFrontend::ArchiveExtractPolicy::DecryptedFolder(1024)),
            0U);
}

TEST(ArchiveZipTest, NamesOneFileSystemStoresAsOneFileCollide) {
  // The same name in two Unicode normal forms is one file on macOS, and
  // trailing periods are dropped by Windows; both are the case-collision split
  // view arrived at by another route.
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  auto policy = GpgFrontend::ArchiveExtractPolicy::Permissive();
  policy.reject_case_colliding_paths = true;

  const auto nfc = QString::fromUtf8("caf\xc3\xa9.txt");
  const auto nfd = QString::fromUtf8("cafe\xcc\x81.txt");
  const auto forms = dir.path() + "/forms.zip";
  ASSERT_TRUE(PackMembers({{nfc, QByteArray("one")}, {nfd, QByteArray("two")}},
                          GpgFrontend::ArchiveFormat::kZIP, forms));
  EXPECT_NE(WalkWithPolicy(forms, policy), 0U);

  const auto dots = dir.path() + "/dots.zip";
  ASSERT_TRUE(
      PackMembers({{"name", QByteArray("one")}, {"name.", QByteArray("two")}},
                  GpgFrontend::ArchiveFormat::kZIP, dots));
  EXPECT_NE(WalkWithPolicy(dots, policy), 0U);
  EXPECT_EQ(
      WalkWithPolicy(dots, GpgFrontend::ArchiveExtractPolicy::Permissive()),
      0U);
}

TEST(ArchiveZipTest, AnUndeliveredDeclaredSizeIsNotAllocatedUpFront) {
  // The header's size is the sender's word. Without a limit it was allocated
  // whole before a byte arrived: an entry declaring gigabytes and carrying a
  // few was an allocation of gigabytes, or an abort when the secure tier
  // refused it.
  QByteArray tar;
  tar.append(TarHeader("big.bin", '0', 07777777777LL));
  tar.append(TarPad("short"));

  QString reason;
  const auto err = GpgFrontend::ArchiveFileOperator::ReadArchiveMembersSync(
      tar, GpgFrontend::ArchiveExtractPolicy::Permissive(),
      [](const QString&, const QByteArray&) { return true; }, &reason);
  EXPECT_NE(err, 0U);
}

}  // namespace GpgFrontend::Test

namespace GpgFrontend::Test {

TEST(ArchiveEntryPathTest, RefusesNamesWindowsCannotStoreWhenAsked) {
  QString out;
  auto policy = ArchiveExtractPolicy::Permissive();
  policy.reject_windows_unsafe_names = true;

  for (const auto* name :
       {"CON", "dir/nul.txt", "Lpt1.tar.gz", "COM9", "dot.", "space ", "dir./x",
        "file:stream", "a<b", "q?", "star*", "pipe|", "quo\"te"}) {
    EXPECT_EQ(ValidateArchiveEntryPath(QString::fromUtf8(name), policy, out),
              ArchiveEntryVerdict::kREJECT_UNSAFE_NAME)
        << name;
  }

  for (const auto* name :
       {"CONSOLE.txt", "dir/nullable", "COM10", "a.b.c", "x y", "LPT"}) {
    EXPECT_EQ(ValidateArchiveEntryPath(QString::fromUtf8(name), policy, out),
              ArchiveEntryVerdict::kACCEPT)
        << name;
  }

  // Not refused unless asked: each of these is an ordinary name elsewhere.
  policy.reject_windows_unsafe_names = false;
  EXPECT_EQ(ValidateArchiveEntryPath("file:stream", policy, out),
            ArchiveEntryVerdict::kACCEPT);
}

// Archive entries, new files and folders, and key database names each kept
// their own copy of the Windows name rules, and the copies disagreed: COM0,
// LPT0 and the superscript ports, and a device name after a leading space,
// passed one copy and not another.
TEST(ArchiveEntryPathTest, OneWindowsNameRuleForEveryCopy) {
  for (const auto& name : {u"COM0"_s, u"lpt0.txt"_s, u"COM\u00B9"_s,
                           u"LPT\u00B3.tar"_s, u" nul"_s, u"Con "_s}) {
    EXPECT_TRUE(IsOSReservedFileName(name)) << name.toStdString();
    EXPECT_TRUE(IsWindowsUnsafeFileName(name)) << name.toStdString();
  }
  for (const auto& name : {u"COM10"_s, u"LPT"_s, u"CONSOLE"_s}) {
    EXPECT_FALSE(IsOSReservedFileName(name)) << name.toStdString();
    EXPECT_FALSE(IsWindowsUnsafeFileName(name)) << name.toStdString();
  }

  EXPECT_TRUE(HasWindowsForbiddenFileNameCharacter(u"a:b"_s));
  EXPECT_TRUE(HasWindowsForbiddenFileNameCharacter(u"trailing."_s));
  EXPECT_TRUE(HasWindowsForbiddenFileNameCharacter(u"tab\there"_s));
  EXPECT_FALSE(HasWindowsForbiddenFileNameCharacter(u"a.b c"_s));

  // The archive check is that rule, a path component at a time.
  QString out;
  auto policy = ArchiveExtractPolicy::Permissive();
  policy.reject_windows_unsafe_names = true;
  EXPECT_EQ(ValidateArchiveEntryPath(u"dir/COM0"_s, policy, out),
            ArchiveEntryVerdict::kREJECT_UNSAFE_NAME);
  EXPECT_EQ(ValidateArchiveEntryPath(u"LPT\u00B9/x"_s, policy, out),
            ArchiveEntryVerdict::kREJECT_UNSAFE_NAME);
}

// A folder someone sent may keep its links, but not one leading out of it:
// committed into the user's directory, a link to ~/.ssh is a door the sender
// chose. Every policy refuses them unless the caller asks otherwise.
TEST(ArchiveFileOperatorTest, EscapingSymlinksAreRefusedByDefault) {
  const auto policy = ArchiveExtractPolicy::Permissive();
  ASSERT_FALSE(policy.allow_escaping_symlinks);
  ASSERT_FALSE(ArchiveExtractPolicy{}.allow_escaping_symlinks);

  const QList<QPair<QByteArray, QByteArray>> refused = {
      {"link", "/etc/passwd"},
      {"link", "../outside"},
      {"dir/link", "../../outside"},
      {"dir/link", "sub/../.."},
      {"dir/link", "..\\..\\outside"},
      {"link", "C:/Windows"},
      {"link", ""},
  };
  for (const auto& [name, target] : refused) {
    QTemporaryDir temp_dir;
    ASSERT_TRUE(temp_dir.isValid());
    const auto dest = temp_dir.path() + "/dest";
    ASSERT_TRUE(QDir().mkpath(dest));

    QByteArray tar;
    tar.append(TarHeader("dir/", '5', 0, {}, 0755));
    tar.append(TarHeader(name, '2', 0, target));
    tar.append(TarEnd());

    EXPECT_NE(ExtractSync(ExchangerWith(tar), dest, policy), 0)
        << name.constData() << " -> " << target.constData();
    EXPECT_FALSE(QFileInfo(dest + "/" + name).isSymLink())
        << name.constData() << " -> " << target.constData();
  }

  const QList<QPair<QByteArray, QByteArray>> kept = {
      {"link", "a.txt"},
      {"dir/link", "../a.txt"},
      {"dir/link", "./sibling"},
  };
  for (const auto& [name, target] : kept) {
    QTemporaryDir temp_dir;
    ASSERT_TRUE(temp_dir.isValid());
    const auto dest = temp_dir.path() + "/dest";
    ASSERT_TRUE(QDir().mkpath(dest));

    QByteArray tar;
    tar.append(TarHeader("a.txt", '0', 3));
    tar.append(TarPad("abc"));
    tar.append(TarHeader("dir/", '5', 0, {}, 0755));
    tar.append(TarHeader(name, '2', 0, target));
    tar.append(TarEnd());

    EXPECT_EQ(ExtractSync(ExchangerWith(tar), dest, policy), 0)
        << name.constData() << " -> " << target.constData();
    EXPECT_TRUE(QFileInfo(dest + "/" + name).isSymLink())
        << name.constData() << " -> " << target.constData();
  }
}

namespace {

/// Write @p bytes into @p ex from another thread, as gpg does when it decrypts
/// into the extractor, and say whether every write returned. A writer left
/// blocked on a full pipe is the hang these guard against.
auto FeedFromAnotherThread(
    const QSharedPointer<GpgFrontend::GFDataExchanger>& ex,
    const QByteArray& bytes) -> std::shared_ptr<std::atomic<bool>> {
  auto finished = std::make_shared<std::atomic<bool>>(false);
  std::thread([ex, bytes, finished]() {
    constexpr qsizetype kChunk = 64 * 1024;
    for (qsizetype off = 0; off < bytes.size(); off += kChunk) {
      const auto n = std::min(kChunk, bytes.size() - off);
      if (ex->Write(reinterpret_cast<const std::byte*>(bytes.constData() + off),
                    n) < 0) {
        break;
      }
    }
    ex->CloseWrite();
    finished->store(true);
  }).detach();
  return finished;
}

}  // namespace

TEST(ArchiveFileOperatorTest, AFailedExtractionReleasesTheWriter) {
  // Not an archive, and more than the pipe holds: the extractor gives up at
  // once, and the writer must be told rather than left waiting for a reader.
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto dest = temp_dir.path() + "/dest";
  ASSERT_TRUE(QDir().mkpath(dest));

  auto ex = GpgFrontend::CreateStandardGFDataExchanger();
  const auto fed = FeedFromAnotherThread(ex, QByteArray(12 * 1024 * 1024, 'x'));

  EXPECT_NE(ExtractSync(ex, dest, ArchiveExtractPolicy::Permissive()), 0);
  EXPECT_TRUE(PollUntil([&] { return fed->load(); }, kArchiveWaitMs));
}

TEST(ArchiveFileOperatorTest, WhatFollowsTheArchiveIsDrained) {
  // A complete archive and then more than the pipe holds: the extractor is
  // done at the end marker, and the writer must still get to finish.
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto dest = temp_dir.path() + "/dest";
  ASSERT_TRUE(QDir().mkpath(dest));

  QByteArray stream;
  stream.append(TarHeader("a.txt", '0', 3));
  stream.append(TarPad("abc"));
  stream.append(TarEnd());
  stream.append(QByteArray(12 * 1024 * 1024, '\0'));

  auto ex = GpgFrontend::CreateStandardGFDataExchanger();
  const auto fed = FeedFromAnotherThread(ex, stream);

  EXPECT_EQ(ExtractSync(ex, dest, ArchiveExtractPolicy::Permissive()), 0);
  EXPECT_TRUE(PollUntil([&] { return fed->load(); }, kArchiveWaitMs));
  QFile a(dest + "/a.txt");
  ASSERT_TRUE(a.open(QIODevice::ReadOnly));
  EXPECT_EQ(a.readAll(), QByteArray("abc"));
}

#ifndef Q_OS_WINDOWS
// A set-user-id or set-group-id bit in an archive is never something the
// recipient asked for: whatever the archive says, the file lands without it.
TEST(ArchiveFileOperatorTest, SetIdBitsAreNeverExtracted) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto dest = temp_dir.path() + "/dest";
  ASSERT_TRUE(QDir().mkpath(dest));

  QByteArray tar;
  tar.append(TarHeader("tool", '0', 3, {}, 06755));
  tar.append(TarPad("abc"));
  tar.append(TarEnd());

  ASSERT_EQ(
      ExtractSync(ExchangerWith(tar), dest, ArchiveExtractPolicy::Permissive()),
      0);

  struct stat st{};
  ASSERT_EQ(::stat(QFile::encodeName(dest + "/tool").constData(), &st), 0);
  EXPECT_EQ(st.st_mode & S_ISUID, 0U);
  EXPECT_EQ(st.st_mode & S_ISGID, 0U);
}

// An entry named in something other than UTF-8 decodes to a replacement
// character, so two different names can arrive as one. Refused when the
// policy asks for UTF-8 names, let through when it does not; a valid UTF-8
// name passes either way. Windows reads names through another path.
TEST(ArchiveFileOperatorTest, NonUtf8NamesAreRefusedOnlyWhenAsked) {
  const auto tar_named = [](const QByteArray& name) {
    QByteArray tar;
    tar.append(TarHeader(name, '0', 3));
    tar.append(TarPad("abc"));
    tar.append(TarEnd());
    return tar;
  };
  const auto extract = [](const QByteArray& tar, bool require_utf8) {
    QTemporaryDir temp_dir;
    if (!temp_dir.isValid()) return -1;
    const auto dest = temp_dir.path() + "/dest";
    if (!QDir().mkpath(dest)) return -1;
    auto policy = ArchiveExtractPolicy::Permissive();
    policy.require_utf8_paths = require_utf8;
    return ExtractSync(ExchangerWith(tar), dest, policy);
  };

  const auto latin1 = tar_named(QByteArray("caf\xe9.txt"));
  EXPECT_NE(extract(latin1, true), 0);
  EXPECT_EQ(extract(latin1, false), 0);

  const auto stray = tar_named(QByteArray("\xff.txt"));
  EXPECT_NE(extract(stray, true), 0);
  EXPECT_EQ(extract(stray, false), 0);

  const auto utf8 = tar_named(QByteArray("caf\xc3\xa9.txt"));
  EXPECT_EQ(extract(utf8, true), 0);
  EXPECT_EQ(extract(utf8, false), 0);
}
#endif

}  // namespace GpgFrontend::Test
