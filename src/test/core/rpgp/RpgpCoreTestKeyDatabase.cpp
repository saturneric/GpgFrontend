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
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/rpgp/KeyStorage.h"
#include "core/model/GpgKey.h"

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

// The key pairs carrying one key are all named, under its fingerprint and
// its key ID; a key only one key pair carries, and an ADSK, are not.
TEST(RpgpKeyDatabaseTest, KeysSharedByKeyPairsAreIndexed) {
  const QString other_subkey = "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB";
  const QString adsk_holder = "3333333333333333333333333333333333333333";
  const QString primary_claimer = "4444444444444444444444444444444444444444";

  auto as_key = [](GFKey key) {
    // The primary is listed first, as the engines list it.
    GFSubKeyMetadata primary;
    primary.fpr = key.metadata.fpr;
    primary.key_id = key.metadata.key_id;
    key.metadata.subkeys.prepend(primary);
    return QSharedPointer<GpgKey>::create(key.metadata);
  };

  // Listed with the higher fingerprint first: the index sorts its owners.
  auto real = as_key(WithSubkey(FakeKey(kRealKey, "real"), kSharedSubkey));
  auto squatter = as_key(WithSubkey(
      WithSubkey(FakeKey(kSquatter, "squatter"), kSharedSubkey), kRealKey));
  auto lone = as_key(
      WithSubkey(FakeKey(kRealKey.left(39) + "3", "lone"), other_subkey));
  auto adsk = WithSubkey(FakeKey(adsk_holder, "adsk"), kSharedSubkey);
  adsk.metadata.subkeys.last().can_renc = true;
  auto claimer =
      as_key(WithSubkey(FakeKey(primary_claimer, "claimer"), kRealKey));

  const auto shared =
      IndexKeysSharedByKeyPairs({real, squatter, lone, as_key(adsk), claimer});

  auto fprs = [](const GpgKeyPtrList& keys) {
    QStringList ret;
    for (const auto& key : keys) ret << key->Fingerprint();
    return ret;
  };

  EXPECT_EQ(fprs(shared.value(kSharedSubkey)),
            QStringList({kSquatter, kRealKey}))
      << "an ADSK is another holder's key, not a shared one";
  EXPECT_EQ(fprs(shared.value(kSharedSubkey.right(16))),
            QStringList({kSquatter, kRealKey}));
  EXPECT_EQ(fprs(shared.value(kRealKey)),
            QStringList({kSquatter, kRealKey, primary_claimer}))
      << "a primary claimed as a subkey elsewhere is shared too";
  EXPECT_FALSE(shared.contains(other_subkey));
  EXPECT_FALSE(shared.contains(kSquatter));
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
  EXPECT_EQ(scratch.db->GetSchemaVersion(), 6);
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

// A version 4 database gains primary_has_secret, and every key it held keeps
// its primary secret.
TEST(RpgpKeyDatabaseTest, AVersion4DatabaseIsMigrated) {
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
  EXPECT_EQ(scratch.db->GetSchemaVersion(), 6);
  const auto meta = scratch.db->GetKeyMetadata(kRealKey);
  ASSERT_TRUE(meta.has_value());
  EXPECT_TRUE(meta->primary_has_secret);
  EXPECT_TRUE(meta->subkeys.front().has_secret);
}

// A part whose secret is on a smart card names the card, wherever the key is
// read, and counts as one that signs. The key cannot be changed with it.
TEST(RpgpKeyDatabaseTest, ThePartsOnASmartCardNameIt) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);

  const auto card = u"D2760001240103040006123456780000"_s;
  auto primary_on_card = WithSubkey(FakeKey(kRealKey, "card"), kSharedSubkey);
  primary_on_card.metadata.has_secret = true;
  primary_on_card.metadata.primary_has_secret = false;
  primary_on_card.metadata.card_serial = card;
  primary_on_card.blocks.secret_key = GFBuffer(QString("secret"));
  auto subkey_on_card = WithSubkey(FakeKey(kSquatter, "sub"), kSharedSubkey);
  subkey_on_card.metadata.has_secret = true;
  subkey_on_card.metadata.subkeys.last().has_secret = true;
  subkey_on_card.metadata.subkeys.last().card_serial = card;
  subkey_on_card.blocks.secret_key = GFBuffer(QString("secret"));
  for (const auto& key : {primary_on_card, subkey_on_card}) {
    ASSERT_TRUE(scratch.db->SaveKey(key.metadata, key.blocks));
  }

  const auto listed = [&](const QString& fpr) {
    for (const auto& meta : scratch.db->GetMetadataList()) {
      if (meta.fpr == fpr) return meta;
    }
    return GFKeyMetadata{};
  };
  const auto read = [&](const QString& fpr) {
    return scratch.db->GetKeyMetadata(fpr).value_or(GFKeyMetadata{});
  };

  for (const auto& meta : {read(kRealKey), listed(kRealKey)}) {
    ASSERT_EQ(meta.subkeys.size(), 2);
    EXPECT_EQ(meta.card_serial, card);
    EXPECT_FALSE(meta.primary_has_secret) << "it cannot certify";
    EXPECT_TRUE(meta.subkeys.front().has_secret) << "it can sign";
    EXPECT_TRUE(meta.subkeys.front().is_card_key);
    EXPECT_EQ(meta.subkeys.front().card_serial, card);
    EXPECT_FALSE(meta.subkeys.back().is_card_key);

    const GpgKey key(meta);
    EXPECT_TRUE(key.IsPrivateKey());
    EXPECT_FALSE(key.IsHasMasterKey());
  }
  for (const auto& meta : {read(kSquatter), listed(kSquatter)}) {
    ASSERT_EQ(meta.subkeys.size(), 2);
    EXPECT_TRUE(meta.card_serial.isEmpty());
    EXPECT_FALSE(meta.subkeys.front().is_card_key);
    EXPECT_TRUE(meta.subkeys.back().is_card_key);
    EXPECT_EQ(meta.subkeys.back().card_serial, card);
    EXPECT_TRUE(GpgKey(meta).IsHasMasterKey());
  }
}

// A version 5 database gains the names of smart cards, and no key it held has
// one.
TEST(RpgpKeyDatabaseTest, AVersion5DatabaseIsMigrated) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  auto whole = WithSubkey(FakeKey(kRealKey, "whole"), kSharedSubkey);
  whole.metadata.has_secret = true;
  whole.metadata.subkeys.last().has_secret = true;
  whole.blocks.secret_key = GFBuffer(QString("secret"));
  ASSERT_TRUE(scratch.db->SaveKey(whole.metadata, whole.blocks));
  scratch.db.reset();

  const auto file = scratch.home.canonicalPath() + "/gf_keydb.sqlite";
  {
    auto sql = QSqlDatabase::addDatabase("QSQLITE", "v5-downgrade");
    sql.setDatabaseName(file);
    ASSERT_TRUE(sql.open());
    QSqlQuery query(sql);
    for (const auto* step : {
             "ALTER TABLE key_metadata DROP COLUMN card_serial",
             "ALTER TABLE subkey_metadata DROP COLUMN card_serial",
             "PRAGMA user_version = 5",
         }) {
      ASSERT_TRUE(query.exec(step)) << query.lastError().text().toStdString();
    }
    query.finish();
    sql.close();
  }
  QSqlDatabase::removeDatabase("v5-downgrade");

  scratch.db.emplace();
  ASSERT_TRUE(scratch.db->Init(scratch.home.canonicalPath()));
  EXPECT_EQ(scratch.db->GetSchemaVersion(), 6);
  const auto meta = scratch.db->GetKeyMetadata(kRealKey);
  ASSERT_TRUE(meta.has_value());
  ASSERT_EQ(meta->subkeys.size(), 2);
  for (const auto& part : meta->subkeys) {
    EXPECT_TRUE(part.has_secret);
    EXPECT_FALSE(part.is_card_key);
  }
}

namespace {

/// Pretends a newer release wrote the database in @p home: its schema is
/// @p version and it names @p min_reader (none when empty) as the oldest
/// schema that may still read it.
void PretendNewerRelease(const QString& home, int version,
                         const QString& min_reader) {
  const auto connection = u"newer-release"_s;
  {
    auto sql = QSqlDatabase::addDatabase("QSQLITE", connection);
    sql.setDatabaseName(home + "/gf_keydb.sqlite");
    ASSERT_TRUE(sql.open());
    QSqlQuery query(sql);
    ASSERT_TRUE(query.exec(u"PRAGMA user_version = %1"_s.arg(version)));
    ASSERT_TRUE(query.exec("DELETE FROM gf_meta"));
    if (!min_reader.isEmpty()) {
      query.prepare("INSERT INTO gf_meta (name, value) VALUES (:n, :v)");
      query.bindValue(":n", u"min_reader_schema"_s);
      query.bindValue(":v", min_reader);
      ASSERT_TRUE(query.exec()) << query.lastError().text().toStdString();
    }
    query.finish();
    sql.close();
  }
  QSqlDatabase::removeDatabase(connection);
}

}  // namespace

// Every database this release writes says which schema may still read it, so
// an older release meeting a newer database can tell whether to open it.
TEST(RpgpKeyDatabaseTest, ADatabaseRecordsTheOldestSchemaThatMayReadIt) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  EXPECT_EQ(scratch.db->GetMeta("min_reader_schema"), u"3"_s);
  EXPECT_FALSE(GFKeyDatabase::IsFromNewerRelease(scratch.home.canonicalPath()));
}

// v2.2.4 refused to start on a database a newer build had upgraded. A newer
// database that admits this schema opens, and is left as the newer release
// wrote it.
TEST(RpgpKeyDatabaseTest, ANewerDatabaseThatAdmitsUsOpensUnchanged) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  auto squatter = WithSubkey(FakeKey(kSquatter, "squatter"), kSharedSubkey);
  ASSERT_TRUE(scratch.db->SaveKey(squatter.metadata, squatter.blocks));
  scratch.db.reset();

  const auto home = scratch.home.canonicalPath();
  PretendNewerRelease(home, 99, u"4"_s);
  EXPECT_FALSE(GFKeyDatabase::IsFromNewerRelease(home));

  scratch.db.emplace();
  ASSERT_TRUE(scratch.db->Init(home));
  EXPECT_EQ(scratch.db->ResolvePrimaryFpr(kSharedSubkey), kSquatter);
  auto real = WithSubkey(FakeKey(kRealKey, "real"), kSharedSubkey);
  EXPECT_TRUE(scratch.db->SaveKey(real.metadata, real.blocks));

  EXPECT_EQ(scratch.db->GetSchemaVersion(), 99) << "never lowered";
  EXPECT_EQ(scratch.db->GetMeta("min_reader_schema"), u"4"_s)
      << "the newer release's marker is its own";
}

// A newer database that does not admit this schema, or says nothing, stays
// closed, and the startup can tell why.
TEST(RpgpKeyDatabaseTest, ANewerDatabaseThatDoesNotAdmitUsStaysClosed) {
  for (const auto& min_reader : {QString(), u"99"_s, u"junk"_s}) {
    ScratchKeyDatabase scratch;
    ASSERT_TRUE(scratch.initialized);
    scratch.db.reset();

    const auto home = scratch.home.canonicalPath();
    PretendNewerRelease(home, 99, min_reader);
    EXPECT_TRUE(GFKeyDatabase::IsFromNewerRelease(home))
        << min_reader.toStdString();

    scratch.db.emplace();
    EXPECT_FALSE(scratch.db->Init(home)) << min_reader.toStdString();
  }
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

// What the database keeps about itself survives closing it.
TEST(RpgpKeyDatabaseTest, ItKeepsValuesAboutItself) {
  QDir home{QDir::tempPath() + "/" + GenerateRandomString(12)};
  home.mkpath(".");
  {
    GFKeyDatabase db;
    ASSERT_TRUE(db.Init(home.canonicalPath()));
    EXPECT_TRUE(db.GetMeta("anything").isEmpty());
    EXPECT_TRUE(db.SetMeta("anything", "one"));
    EXPECT_TRUE(db.SetMeta("anything", "two"));
    EXPECT_EQ(db.GetMeta("anything"), "two");
  }
  {
    GFKeyDatabase db;
    ASSERT_TRUE(db.Init(home.canonicalPath()));
    EXPECT_EQ(db.GetMeta("anything"), "two");
  }
  home.removeRecursively();
}

// Every key's metadata is derived again once per build, not on every start:
// a thousand keys made the phone wait a quarter of a minute each time.
TEST(RpgpKeyDatabaseTest, KeyMetadataIsRefreshedOncePerBuild) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  const QString fpr(40, QChar('B'));
  const auto key = FakeKey(fpr, "not a key");
  ASSERT_TRUE(scratch.db->SaveKey(key.metadata, key.blocks));

  EXPECT_EQ(RefreshKeyMetadataIfStale(*scratch.db), 1);
  EXPECT_EQ(scratch.db->GetMeta(kKeyMetadataStampName), KeyMetadataStamp());

  // The same build again: nothing to do.
  EXPECT_EQ(RefreshKeyMetadataIfStale(*scratch.db), 0);

  // Another build was here since: done again.
  ASSERT_TRUE(scratch.db->SetMeta(kKeyMetadataStampName, "another build"));
  EXPECT_EQ(RefreshKeyMetadataIfStale(*scratch.db), 1);
  EXPECT_EQ(RefreshKeyMetadataIfStale(*scratch.db), 0);
}

// GetKeyMetadata() did not read is_disabled, so a disabled key looked enabled
// when looked up on its own, and the primary listed as the first subkey was
// never revoked or disabled, whatever the key was.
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
  EXPECT_TRUE(meta->subkeys.front().is_disabled) << "the primary";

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

// GetKeyByPrimaryFpr() matches a primary fingerprint only: a certificate
// that bound the key as its subkey is not it.
TEST(RpgpKeyDatabaseTest, APrimaryLookupNeverFallsBackToSubkeys) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  auto squatter = WithSubkey(FakeKey(kSquatter, "squatter"), kRealKey);
  ASSERT_TRUE(scratch.db->SaveKey(squatter.metadata, squatter.blocks));

  EXPECT_FALSE(scratch.db->GetKeyByPrimaryFpr(kRealKey).has_value());
  EXPECT_EQ(scratch.db->ResolvePrimaryFpr(kRealKey), kSquatter)
      << "a lookup by identifier still finds subkeys";

  const auto found = scratch.db->GetKeyByPrimaryFpr(kSquatter.toLower());
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->metadata.fpr, kSquatter);
}

// A secret block went through QString on its way in and out. It is kept as
// the bytes it was.
TEST(RpgpKeyDatabaseTest, ASecretBlockRoundTripsByteForByte) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  auto key = FakeKey(kRealKey, "public");
  key.metadata.has_secret = true;
  const QByteArray secret("secret\xff\xfe\x80 block\n", 17);
  key.blocks.secret_key = GFBuffer(secret);
  ASSERT_TRUE(scratch.db->SaveKey(key.metadata, key.blocks));

  const auto blocks = scratch.db->GetKeyBlocks(kRealKey);
  ASSERT_TRUE(blocks.has_value());
  EXPECT_EQ(blocks->secret_key.ConvertToQByteArray(), secret);
  EXPECT_EQ(blocks->public_key.ConvertToQString(), "public");

  // A key without a secret has none.
  const auto other = FakeKey(kSquatter, "other");
  ASSERT_TRUE(scratch.db->SaveKey(other.metadata, other.blocks));
  EXPECT_TRUE(scratch.db->GetKeyBlocks(kSquatter)->secret_key.Empty());
}

// Older releases stored the secret block as TEXT, which reads back as a
// QString nobody could wipe. Opening the database turns such rows into BLOBs
// of the same bytes.
TEST(RpgpKeyDatabaseTest, ASecretBlockStoredAsTextIsStoredAsBytes) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  auto key = FakeKey(kRealKey, "public");
  key.metadata.has_secret = true;
  key.blocks.secret_key = GFBuffer(QString("secret block"));
  ASSERT_TRUE(scratch.db->SaveKey(key.metadata, key.blocks));
  scratch.db.reset();

  const auto file = scratch.home.canonicalPath() + "/gf_keydb.sqlite";
  const auto storage_class = [&file]() -> QString {
    QString type;
    {
      auto sql = QSqlDatabase::addDatabase("QSQLITE", "text-secret");
      sql.setDatabaseName(file);
      if (!sql.open()) return {};
      QSqlQuery query(sql);
      if (query.exec("SELECT typeof(secret_key) FROM key_blocks") &&
          query.next()) {
        type = query.value(0).toString();
      }
      query.finish();
      sql.close();
    }
    QSqlDatabase::removeDatabase("text-secret");
    return type;
  };
  {
    auto sql = QSqlDatabase::addDatabase("QSQLITE", "text-secret");
    sql.setDatabaseName(file);
    ASSERT_TRUE(sql.open());
    QSqlQuery query(sql);
    query.prepare("UPDATE key_blocks SET secret_key = :text");
    query.bindValue(":text", u"secret block"_s);
    ASSERT_TRUE(query.exec()) << query.lastError().text().toStdString();
    query.finish();
    sql.close();
  }
  QSqlDatabase::removeDatabase("text-secret");
  ASSERT_EQ(storage_class(), u"text"_s);

  scratch.db.emplace();
  ASSERT_TRUE(scratch.db->Init(scratch.home.canonicalPath()));
  const auto blocks = scratch.db->GetKeyBlocks(kRealKey);
  ASSERT_TRUE(blocks.has_value());
  EXPECT_EQ(blocks->secret_key.ConvertToQByteArray(), "secret block");
  scratch.db.reset();
  EXPECT_EQ(storage_class(), u"blob"_s);
}

// User IDs were stored as reassembled from their trimmed parts: two differing
// only in spacing became one, the UNIQUE constraint refused the key, and an
// edit by User ID could not find the text the key carries.
TEST(RpgpKeyDatabaseTest, UserIdsAreKeptAsTheKeySpellsThem) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  auto key = FakeKey(kRealKey, "real");
  for (const auto& text : {QString("Alice <alice@example.org>"),
                           QString("Alice  <alice@example.org>"),
                           QString(" Alice <alice@example.org>")}) {
    GFUserId uid;  // its parts are not what is stored
    uid.name = text;
    uid.raw = text;
    key.metadata.user_ids.append(uid);
  }
  // The same text twice is kept once rather than refusing the key.
  key.metadata.user_ids.append(key.metadata.user_ids.front());
  ASSERT_TRUE(scratch.db->SaveKey(key.metadata, key.blocks));

  const auto meta = scratch.db->GetKeyMetadata(kRealKey);
  ASSERT_TRUE(meta.has_value());
  QStringList stored;
  for (const auto& uid : meta->user_ids) stored.append(uid.raw);
  EXPECT_EQ(stored, QStringList({"Alice <alice@example.org>",
                                 "Alice  <alice@example.org>",
                                 " Alice <alice@example.org>"}));
}

// A lookup by key ID is indexed: listing every key resolved each one by a
// scan of the whole table.
TEST(RpgpKeyDatabaseTest, KeyIdsAreIndexed) {
  ScratchKeyDatabase scratch;
  ASSERT_TRUE(scratch.initialized);
  scratch.db.reset();

  const auto file = scratch.home.canonicalPath() + "/gf_keydb.sqlite";
  QStringList indexes;
  {
    auto sql = QSqlDatabase::addDatabase("QSQLITE", "index-probe");
    sql.setDatabaseName(file);
    ASSERT_TRUE(sql.open());
    QSqlQuery query(sql);
    ASSERT_TRUE(
        query.exec("SELECT name FROM sqlite_master WHERE type = 'index'"));
    while (query.next()) indexes.append(query.value(0).toString());
    query.finish();
    sql.close();
  }
  QSqlDatabase::removeDatabase("index-probe");
  EXPECT_TRUE(indexes.contains("key_metadata_by_key_id"));
  EXPECT_TRUE(indexes.contains("subkey_metadata_by_fpr"));
  EXPECT_TRUE(indexes.contains("subkey_metadata_by_key_id"));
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
  EXPECT_EQ(scratch.db->GetSchemaVersion(), 6);
  EXPECT_EQ(scratch.db->ResolvePrimaryFpr(kSharedSubkey), kRealKey);
}

}  // namespace GpgFrontend::Test
