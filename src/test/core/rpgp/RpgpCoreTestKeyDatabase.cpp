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

#include <gtest/gtest.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <atomic>
#include <optional>
#include <thread>
#include <vector>

#include "GpgFrontendTest.h"
#include "core/function/GFKeyDatabase.h"

namespace GpgFrontend::Test {

// The key database stores key material (including secret keys) in plaintext, so
// Init() must lock down the storage directory and database file with OS
// permissions by default: directory owner-only (0700), file owner rw (0600).
TEST(RpgpKeyDatabaseTest, InitRestrictsStoragePermissions) {
  auto db_home = QDir(QDir::tempPath() + "/" + GenerateRandomString(12));
  if (db_home.exists()) db_home.removeRecursively();
  ASSERT_TRUE(db_home.mkpath("."));

  GFKeyDatabase db;
  ASSERT_TRUE(db.Init(db_home.canonicalPath()));

  const auto dir_perms = QFile(db_home.canonicalPath()).permissions();
  // Owner keeps full access.
  EXPECT_TRUE(dir_perms.testFlag(QFileDevice::ReadOwner));
  EXPECT_TRUE(dir_perms.testFlag(QFileDevice::WriteOwner));
  EXPECT_TRUE(dir_perms.testFlag(QFileDevice::ExeOwner));
  // Group and other are denied any access.
  EXPECT_FALSE(dir_perms.testFlag(QFileDevice::ReadGroup));
  EXPECT_FALSE(dir_perms.testFlag(QFileDevice::WriteGroup));
  EXPECT_FALSE(dir_perms.testFlag(QFileDevice::ExeGroup));
  EXPECT_FALSE(dir_perms.testFlag(QFileDevice::ReadOther));
  EXPECT_FALSE(dir_perms.testFlag(QFileDevice::WriteOther));
  EXPECT_FALSE(dir_perms.testFlag(QFileDevice::ExeOther));

  const auto db_file = db_home.canonicalPath() + "/gf_keydb.sqlite";
  ASSERT_TRUE(QFileInfo::exists(db_file));

  const auto file_perms = QFile(db_file).permissions();
  // Owner keeps read/write, everyone else is denied.
  EXPECT_TRUE(file_perms.testFlag(QFileDevice::ReadOwner));
  EXPECT_TRUE(file_perms.testFlag(QFileDevice::WriteOwner));
  EXPECT_FALSE(file_perms.testFlag(QFileDevice::ReadGroup));
  EXPECT_FALSE(file_perms.testFlag(QFileDevice::WriteGroup));
  EXPECT_FALSE(file_perms.testFlag(QFileDevice::ReadOther));
  EXPECT_FALSE(file_perms.testFlag(QFileDevice::WriteOther));

  db_home.removeRecursively();
}

namespace {

auto FakeKey(const QString& fpr, const QString& block) -> GFKey {
  GFKey key;
  key.metadata.fpr = fpr;
  key.metadata.key_id = fpr.right(16);
  key.metadata.algo = 22;
  key.metadata.key_ver = 4;
  key.blocks.public_key = GFBuffer(block);
  return key;
}

/// A fresh database in a throwaway directory.
struct ScratchKeyDatabase {
  QDir home{QDir::tempPath() + "/" + GenerateRandomString(12)};
  std::optional<GFKeyDatabase> db;
  bool initialized = false;

  ScratchKeyDatabase() {
    home.mkpath(".");
    db.emplace();
    initialized = db->Init(home.canonicalPath());
  }
  ~ScratchKeyDatabase() {
    db.reset();  // closed before its files are removed
    home.removeRecursively();
  }
};

}  // namespace

namespace {

auto WithSubkey(GFKey key, const QString& subkey_fpr) -> GFKey {
  GFSubKeyMetadata sub;
  sub.fpr = subkey_fpr;
  sub.key_id = subkey_fpr.right(16);
  key.metadata.subkeys.append(sub);
  return key;
}

const QString kSharedSubkey = "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";
const QString kSquatter = "1111111111111111111111111111111111111111";
const QString kRealKey = "2222222222222222222222222222222222222222";

}  // namespace

// A subkey's fingerprint was the whole key of its row, so whichever
// certificate claimed a subkey first owned it: the real certificate then
// failed to save, and a lookup by the subkey found the squatter.
TEST(RpgpKeyDatabaseTest, TwoCertificatesMayCarryOneSubkey) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);

  auto squatter = WithSubkey(FakeKey(kSquatter, "squatter"), kSharedSubkey);
  auto real = WithSubkey(FakeKey(kRealKey, "real"), kSharedSubkey);
  real.metadata.has_secret = true;

  ASSERT_TRUE(scratch.db->SaveKey(squatter.metadata, squatter.blocks));
  ASSERT_TRUE(scratch.db->SaveKey(real.metadata, real.blocks))
      << "the real key could not be saved after a squatter";
  EXPECT_EQ(scratch.db->ResolvePrimaryFpr(kSharedSubkey), kRealKey);
}

// A database written by the previous schema is rebuilt with the composite key
// and keeps its rows.
TEST(RpgpKeyDatabaseTest, AVersion3DatabaseIsMigrated) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  auto squatter = WithSubkey(FakeKey(kSquatter, "squatter"), kSharedSubkey);
  ASSERT_TRUE(scratch.db->SaveKey(squatter.metadata, squatter.blocks));
  scratch.db.reset();

  const auto file = scratch.home.canonicalPath() + "/gf_keydb.sqlite";
  {
    auto sql = QSqlDatabase::addDatabase("QSQLITE", "v3-downgrade");
    sql.setDatabaseName(file);
    ASSERT_TRUE(sql.open());
    QSqlQuery query(sql);
    for (const auto* step : {
             "CREATE TABLE subkey_v3 (fpr TEXT PRIMARY KEY COLLATE NOCASE, "
             "parent_fpr TEXT NOT NULL COLLATE NOCASE, key_id TEXT NOT NULL "
             "COLLATE NOCASE, algo INTEGER, key_ver INTEGER NOT NULL DEFAULT "
             "0, created_at INTEGER, expires_at INTEGER DEFAULT 0, key_length "
             "INTEGER DEFAULT 0, has_secret INTEGER DEFAULT 0, is_revoked "
             "INTEGER DEFAULT 0, can_sign INTEGER DEFAULT 0, can_encrypt "
             "INTEGER DEFAULT 0, can_auth INTEGER DEFAULT 0, can_certify "
             "INTEGER DEFAULT 0)",
             "INSERT INTO subkey_v3 SELECT fpr, parent_fpr, key_id, algo, "
             "key_ver, created_at, expires_at, key_length, has_secret, "
             "is_revoked, can_sign, can_encrypt, can_auth, can_certify FROM "
             "subkey_metadata",
             "DROP TABLE subkey_metadata",
             "ALTER TABLE subkey_v3 RENAME TO subkey_metadata",
             "PRAGMA user_version = 3",
         }) {
      ASSERT_TRUE(query.exec(step)) << query.lastError().text().toStdString();
    }
    query.finish();
    sql.close();
  }
  QSqlDatabase::removeDatabase("v3-downgrade");

  scratch.db.emplace();
  ASSERT_TRUE(scratch.db->Init(scratch.home.canonicalPath()));
  EXPECT_EQ(scratch.db->GetSchemaVersion(), 4);
  EXPECT_EQ(scratch.db->ResolvePrimaryFpr(kSharedSubkey), kSquatter);

  auto real = WithSubkey(FakeKey(kRealKey, "real"), kSharedSubkey);
  EXPECT_TRUE(scratch.db->SaveKey(real.metadata, real.blocks));
}

// A key whose primary secret is a stub keeps its secret subkeys, and its
// primary, listed first, says it holds no secret.
TEST(RpgpKeyDatabaseTest, APrimaryStubIsStoredAsNoPrimarySecret) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);

  auto stubbed = WithSubkey(FakeKey(kRealKey, "stubbed"), kSharedSubkey);
  stubbed.metadata.has_secret = true;
  stubbed.metadata.primary_has_secret = false;
  stubbed.metadata.subkeys.last().has_secret = true;
  stubbed.blocks.secret_key = GFBuffer(QString("secret"));
  auto whole = FakeKey(kSquatter, "whole");
  whole.metadata.has_secret = true;
  whole.blocks.secret_key = GFBuffer(QString("secret"));
  ASSERT_TRUE(scratch.db->SaveKey(stubbed.metadata, stubbed.blocks));
  ASSERT_TRUE(scratch.db->SaveKey(whole.metadata, whole.blocks));

  for (const auto& meta :
       {scratch.db->GetKeyMetadata(kRealKey).value_or(GFKeyMetadata{}), [&] {
          for (const auto& m : scratch.db->GetMetadataList()) {
            if (m.fpr == kRealKey) return m;
          }
          return GFKeyMetadata{};
        }()}) {
    ASSERT_EQ(meta.fpr, kRealKey);
    EXPECT_TRUE(meta.has_secret);
    EXPECT_FALSE(meta.primary_has_secret);
    ASSERT_EQ(meta.subkeys.size(), 2);
    EXPECT_FALSE(meta.subkeys.front().has_secret) << "the primary";
    EXPECT_TRUE(meta.subkeys.back().has_secret) << "the subkey";
  }

  const auto whole_meta = scratch.db->GetKeyMetadata(kSquatter);
  ASSERT_TRUE(whole_meta.has_value());
  EXPECT_TRUE(whole_meta->primary_has_secret);
  EXPECT_TRUE(whole_meta->subkeys.front().has_secret);
}

// A database without primary_has_secret gains it, stays at version 4 (2.2.5
// refuses any newer one), and every key it held keeps its primary secret.
TEST(RpgpKeyDatabaseTest, AVersion4DatabaseGainsThePrimarySecretColumn) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  auto whole = FakeKey(kRealKey, "whole");
  whole.metadata.has_secret = true;
  whole.blocks.secret_key = GFBuffer(QString("secret"));
  ASSERT_TRUE(scratch.db->SaveKey(whole.metadata, whole.blocks));
  scratch.db.reset();

  const auto file = scratch.home.canonicalPath() + "/gf_keydb.sqlite";
  {
    auto sql = QSqlDatabase::addDatabase("QSQLITE", "v4-downgrade");
    sql.setDatabaseName(file);
    ASSERT_TRUE(sql.open());
    QSqlQuery query(sql);
    for (const auto* step : {
             "ALTER TABLE key_metadata DROP COLUMN primary_has_secret",
             "PRAGMA user_version = 4",
         }) {
      ASSERT_TRUE(query.exec(step)) << query.lastError().text().toStdString();
    }
    query.finish();
    sql.close();
  }
  QSqlDatabase::removeDatabase("v4-downgrade");

  scratch.db.emplace();
  ASSERT_TRUE(scratch.db->Init(scratch.home.canonicalPath()));
  EXPECT_EQ(scratch.db->GetSchemaVersion(), 4);
  const auto meta = scratch.db->GetKeyMetadata(kRealKey);
  ASSERT_TRUE(meta.has_value());
  EXPECT_TRUE(meta->primary_has_secret);
  EXPECT_TRUE(meta->subkeys.front().has_secret);
}

// The database is shared by the GUI thread, the task runners and module
// threads. A QSqlDatabase connection may only be used by the thread that
// created it, and QSQLITE opens SQLite without its own mutex: every caller,
// from any thread, must still get correct answers.
TEST(RpgpKeyDatabaseTest, CallersOnManyThreadsAllGetCorrectAnswers) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);

  constexpr int kThreads = 8;
  constexpr int kKeysPerThread = 25;
  std::atomic<int> failures{0};

  std::vector<std::thread> threads;
  threads.reserve(kThreads);
  for (int t = 0; t < kThreads; ++t) {
    threads.emplace_back([&, t]() {
      for (int i = 0; i < kKeysPerThread; ++i) {
        const auto fpr =
            QString("%1").arg(t * 1000 + i, 40, 16, QChar('0')).toUpper();
        const auto block = QString("block-%1").arg(fpr);
        const auto key = FakeKey(fpr, block);
        if (!scratch.db->SaveKey(key.metadata, key.blocks)) ++failures;

        const auto read = scratch.db->GetKeyByIdentifier(fpr);
        if (!read || read->blocks.public_key != GFBuffer(block)) ++failures;

        scratch.db->GetMetadataList();
      }
    });
  }
  for (auto& thread : threads) thread.join();

  EXPECT_EQ(failures.load(), 0);
  EXPECT_EQ(scratch.db->GetMetadataList().size(), kThreads * kKeysPerThread);
}

// Read, compute and write as one unit: two threads updating the same key
// through RunExclusive() never lose each other's update.
TEST(RpgpKeyDatabaseTest, ExclusiveUnitsDoNotLoseUpdates) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);

  const QString fpr(40, QChar('A'));
  const auto initial = FakeKey(fpr, "0");
  ASSERT_TRUE(scratch.db->SaveKey(initial.metadata, initial.blocks));

  constexpr int kThreads = 4;
  constexpr int kIncrements = 50;
  std::vector<std::thread> threads;
  threads.reserve(kThreads);
  for (int t = 0; t < kThreads; ++t) {
    threads.emplace_back([&]() {
      for (int i = 0; i < kIncrements; ++i) {
        scratch.db->RunExclusive([&]() {
          const auto current = scratch.db->GetKeyByIdentifier(fpr);
          if (!current) return false;
          const auto next =
              current->blocks.public_key.ConvertToQString().toInt() + 1;
          const auto key = FakeKey(fpr, QString::number(next));
          return scratch.db->SaveKey(key.metadata, key.blocks);
        });
      }
    });
  }
  for (auto& thread : threads) thread.join();

  const auto final_key = scratch.db->GetKeyByIdentifier(fpr);
  ASSERT_TRUE(final_key.has_value());
  EXPECT_EQ(final_key->blocks.public_key.ConvertToQString().toInt(),
            kThreads * kIncrements);
}

// GetKeyMetadata() did not read is_disabled, so a disabled key looked enabled
// when looked up on its own, and the primary listed as the first subkey was
// never revoked, whatever the key was.
TEST(RpgpKeyDatabaseTest, ALookupCarriesDisabledAndRevokedToThePrimary) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  auto key = FakeKey(kRealKey, "real");
  key.metadata.is_revoked = true;
  ASSERT_TRUE(scratch.db->SaveKey(key.metadata, key.blocks));
  ASSERT_TRUE(scratch.db->DisableKey(kRealKey));

  const auto meta = scratch.db->GetKeyMetadata(kRealKey);
  ASSERT_TRUE(meta.has_value());
  EXPECT_TRUE(meta->is_disabled);
  EXPECT_TRUE(meta->is_revoked);
  ASSERT_FALSE(meta->subkeys.isEmpty());
  EXPECT_TRUE(meta->subkeys.front().is_revoked) << "the primary";

  const auto list = scratch.db->GetMetadataList();
  ASSERT_EQ(list.size(), 1);
  EXPECT_TRUE(list.front().is_disabled);
  EXPECT_TRUE(list.front().subkeys.front().is_revoked);
}

// Two keys sharing a 64-bit key ID: whichever row came first answered a
// lookup by it. The one holding a secret answers now, whatever the order.
TEST(RpgpKeyDatabaseTest, AKeyIdSharedByTwoKeysNamesTheOneWithASecret) {
  for (const bool secret_first : {true, false}) {
    ScratchKeyDatabase scratch;
    ASSERT_TRUE(scratch.initialized);
    const QString shared_id = "CAFECAFECAFECAFE";
    auto own = FakeKey(kRealKey, "own");
    own.metadata.key_id = shared_id;
    own.metadata.has_secret = true;
    own.blocks.secret_key = GFBuffer(QString("secret"));
    auto other = FakeKey(kSquatter, "other");
    other.metadata.key_id = shared_id;
    if (secret_first) {
      ASSERT_TRUE(scratch.db->SaveKey(own.metadata, own.blocks));
      ASSERT_TRUE(scratch.db->SaveKey(other.metadata, other.blocks));
    } else {
      ASSERT_TRUE(scratch.db->SaveKey(other.metadata, other.blocks));
      ASSERT_TRUE(scratch.db->SaveKey(own.metadata, own.blocks));
    }
    EXPECT_EQ(scratch.db->ResolvePrimaryFpr(shared_id), kRealKey);
    // A whole fingerprint always names its own key.
    EXPECT_EQ(scratch.db->ResolvePrimaryFpr(kSquatter), kSquatter);
  }
}

// A migration step and the version it reaches commit together: one that
// fails leaves the database at the version before, with nothing of the step
// kept, and it migrates once the cause is gone.
TEST(RpgpKeyDatabaseTest, AFailedMigrationKeepsTheVersionBefore) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  auto key = WithSubkey(FakeKey(kRealKey, "real"), kSharedSubkey);
  ASSERT_TRUE(scratch.db->SaveKey(key.metadata, key.blocks));
  scratch.db.reset();

  const auto file = scratch.home.canonicalPath() + "/gf_keydb.sqlite";
  const auto run = [&](const QString& name, const QStringList& steps) {
    QStringList rows;
    {
      auto sql = QSqlDatabase::addDatabase("QSQLITE", name);
      sql.setDatabaseName(file);
      EXPECT_TRUE(sql.open());
      QSqlQuery query(sql);
      for (const auto& step : steps) {
        EXPECT_TRUE(query.exec(step)) << query.lastError().text().toStdString();
        while (query.next()) rows.append(query.value(0).toString());
      }
      query.finish();
      sql.close();
    }
    QSqlDatabase::removeDatabase(name);
    return rows;
  };

  // Back to version 3's single-column subkey table, and a table in the way
  // of the rebuild to version 4.
  run("v3-blocked",
      {"CREATE TABLE subkey_v3 (fpr TEXT PRIMARY KEY COLLATE NOCASE, "
       "parent_fpr TEXT NOT NULL COLLATE NOCASE, key_id TEXT NOT NULL "
       "COLLATE NOCASE, algo INTEGER, key_ver INTEGER NOT NULL DEFAULT 0, "
       "created_at INTEGER, expires_at INTEGER DEFAULT 0, key_length INTEGER "
       "DEFAULT 0, has_secret INTEGER DEFAULT 0, is_revoked INTEGER DEFAULT "
       "0, can_sign INTEGER DEFAULT 0, can_encrypt INTEGER DEFAULT 0, "
       "can_auth INTEGER DEFAULT 0, can_certify INTEGER DEFAULT 0)",
       "INSERT INTO subkey_v3 SELECT fpr, parent_fpr, key_id, algo, key_ver, "
       "created_at, expires_at, key_length, has_secret, is_revoked, "
       "can_sign, can_encrypt, can_auth, can_certify FROM subkey_metadata",
       "DROP TABLE subkey_metadata",
       "ALTER TABLE subkey_v3 RENAME TO subkey_metadata",
       "PRAGMA user_version = 3",
       "CREATE TABLE subkey_metadata_v4 (blocker INTEGER)"});

  scratch.db.emplace();
  EXPECT_FALSE(scratch.db->Init(scratch.home.canonicalPath()));
  scratch.db.reset();

  EXPECT_EQ(run("v3-after", {"PRAGMA user_version"}), QStringList({"3"}));
  EXPECT_EQ(run("v3-rows", {"SELECT parent_fpr FROM subkey_metadata"}),
            QStringList({kRealKey}))
      << "the subkey rows are kept";

  run("v3-unblock", {"DROP TABLE subkey_metadata_v4"});
  scratch.db.emplace();
  ASSERT_TRUE(scratch.db->Init(scratch.home.canonicalPath()));
  EXPECT_EQ(scratch.db->GetSchemaVersion(), 4);
  EXPECT_EQ(scratch.db->ResolvePrimaryFpr(kSharedSubkey), kRealKey);
}

}  // namespace GpgFrontend::Test
