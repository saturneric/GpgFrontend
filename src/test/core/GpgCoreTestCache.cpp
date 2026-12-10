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

#include <QScopeGuard>
#include <array>
#include <atomic>
#include <chrono>
#include <thread>

#include "GFCoreTest.h"
#include "core/function/CacheManager.h"
#include "core/function/DataObjectOperator.h"
#include "core/function/openpgp/helper/KeyDatabaseScopedCache.h"
#include "core/model/CacheObject.h"
#include "core/profile/ProfilePackage.h"

namespace GpgFrontend::Test {

namespace {

// Mirrors CacheManager::Impl's private naming scheme. Reproduced here so the
// tests can observe what actually landed on disk, which is the whole point:
// the durable-reset bug was invisible from the in-memory API alone.
constexpr auto kCacheDataPrefix = "__cache_data_";
constexpr auto kCacheRegistryKey = "__cache_manage_data_register_key_list";

auto DataObjectForCacheKey(const QString& key) -> GFBufferOrNone {
  return DataObjectOperator::GetInstance().GetSecDataObject(kCacheDataPrefix +
                                                            key);
}

auto RegistryContains(const QString& key) -> bool {
  auto doc = DataObjectOperator::GetInstance().GetDataObject(kCacheRegistryKey);
  if (!doc.has_value() || !doc->isArray()) return false;

  const auto arr = doc->array();
  return std::any_of(arr.begin(), arr.end(), [&](const auto& v) -> bool {
    return v.toString() == key;
  });
}

}  // namespace

TEST_F(GFCoreTest, CoreCacheTestA) {
  CacheManager::GetInstance().SaveCache("ABC", "DEF");
  ASSERT_EQ(CacheManager::GetInstance().LoadCache("ABC"), QString("DEF"));
  ASSERT_EQ(CacheManager::GetInstance().LoadCache("ABCGG"), QString());
}

TEST_F(GFCoreTest, CoreCacheTestB) {
  CacheManager::GetInstance().SaveCache("ABCDE", "DEFG", 3);
  ASSERT_EQ(CacheManager::GetInstance().LoadCache("ABCDE"), QString("DEFG"));
}

TEST_F(GFCoreTest, CoreCacheTestC) {
  // Expiry is lazy and second-granular: SaveCache stores
  // currentSecsSinceEpoch() + ttl and LoadSecCache compares with a strict '>',
  // so a 1 s ttl needs the wait to cross two second boundaries: a save just
  // after a boundary expires only up to 2000 ms later. 2100 ms is that worst
  // case plus a margin.
  CacheManager::GetInstance().SaveCache("ABCDEF", "DEFEEE", 1);
  ASSERT_EQ(CacheManager::GetInstance().LoadCache("ABCDEF"), QString("DEFEEE"));
  std::this_thread::sleep_for(std::chrono::milliseconds(2100));
  ASSERT_EQ(CacheManager::GetInstance().LoadCache("ABCDEF"), QString(""));
}

// The store was a QCache with a cost limit of 100: the 101st key evicted the
// least recently used one, even one saved with no expiry.
TEST_F(GFCoreTest, RuntimeCacheKeepsEveryEntryWithoutExpiry) {
  auto& cm = CacheManager::GetInstance();
  constexpr auto kCount = 150;
  for (auto i = 0; i < kCount; ++i) {
    cm.SaveCache(QString("keep-%1").arg(i), QString("v%1").arg(i));
  }
  auto kept = 0;
  for (auto i = 0; i < kCount; ++i) {
    if (cm.LoadCache(QString("keep-%1").arg(i)) == QString("v%1").arg(i)) {
      ++kept;
    }
    cm.ResetCache(QString("keep-%1").arg(i));
  }
  EXPECT_EQ(kept, kCount);
}

TEST_F(GFCoreTest, DurableCacheSaveReachesDisk) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "durable-reaches-disk";
  const auto forget = qScopeGuard([&cm, &key] { cm.ResetDurableCache(key); });

  cm.SaveSecDurableCache(key, GFBuffer("durable-value"), true);

  auto stored = DataObjectForCacheKey(key);
  ASSERT_TRUE(stored.has_value());
  EXPECT_EQ(*stored, GFBuffer("durable-value"));
  EXPECT_TRUE(RegistryContains(key));
}

TEST_F(GFCoreTest, DurableCacheOverwriteUpdatesDiskAndKeepsRegistry) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "durable-overwrite";
  const auto forget = qScopeGuard([&cm, &key] { cm.ResetDurableCache(key); });

  cm.SaveSecDurableCache(key, GFBuffer("v1"), true);
  ASSERT_TRUE(RegistryContains(key));

  cm.SaveSecDurableCache(key, GFBuffer("v2"), true);

  auto stored = DataObjectForCacheKey(key);
  ASSERT_TRUE(stored.has_value());
  EXPECT_EQ(*stored,
            GFBuffer("v2"));  // per-key flush rewrote the changed value
  EXPECT_TRUE(
      RegistryContains(key));  // registry still intact after value-only update
}

TEST_F(GFCoreTest, DurableCacheSkipsWriteWhenValueUnchanged) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "durable-unchanged";
  const auto forget = qScopeGuard([&cm, &key] { cm.ResetDurableCache(key); });

  cm.SaveSecDurableCache(key, GFBuffer("same"), true);
  ASSERT_TRUE(DataObjectForCacheKey(key).has_value());

  // Drop the on-disk object behind the cache's back, then save the identical
  // value again. Because the value is unchanged, the save must be a no-op and
  // must NOT rewrite the object -- so the disk copy stays absent.
  DataObjectOperator::GetInstance().RemoveDataObj(kCacheDataPrefix + key);
  ASSERT_FALSE(DataObjectForCacheKey(key).has_value());

  cm.SaveSecDurableCache(key, GFBuffer("same"), true);
  EXPECT_FALSE(DataObjectForCacheKey(key).has_value());

  // A genuinely different value must still be written through.
  cm.SaveSecDurableCache(key, GFBuffer("different"), true);
  auto stored = DataObjectForCacheKey(key);
  ASSERT_TRUE(stored.has_value());
  EXPECT_EQ(*stored, GFBuffer("different"));
}

TEST_F(GFCoreTest, ResetDurableCacheRemovesBackingDataObject) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "durable-reset-disk";

  cm.SaveSecDurableCache(key, GFBuffer("secret-to-clear"), true);
  ASSERT_TRUE(DataObjectForCacheKey(key).has_value());

  EXPECT_TRUE(cm.ResetDurableCache(key));

  // the encrypted object must be gone from disk, not just from the in-memory
  // map. this is the assertion that pins the bug: previously the on-disk copy
  // survived and was reloaded on the next start.
  EXPECT_FALSE(DataObjectForCacheKey(key).has_value());
}

TEST_F(GFCoreTest, ResetDurableCacheRemovesKeyFromRegistry) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "durable-reset-registry";

  cm.SaveSecDurableCache(key, GFBuffer("registry-value"), true);
  ASSERT_TRUE(RegistryContains(key));

  EXPECT_TRUE(cm.ResetDurableCache(key));

  // load_all_cache_storage() rebuilds the in-memory map by walking this
  // registry, so a stale entry here resurrects the value on next start.
  EXPECT_FALSE(RegistryContains(key));
}

TEST_F(GFCoreTest, ResetDurableCacheClearsInMemoryValue) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "durable-reset-memory";

  cm.SaveSecDurableCache(key, GFBuffer("in-memory-value"), true);
  ASSERT_EQ(cm.LoadSecDurableCache(key), GFBuffer("in-memory-value"));

  EXPECT_TRUE(cm.ResetDurableCache(key));

  EXPECT_TRUE(cm.LoadSecDurableCache(key).Empty());
  EXPECT_EQ(cm.LoadSecDurableCache(key, GFBuffer("fallback")),
            GFBuffer("fallback"));
}

TEST_F(GFCoreTest, ResetDurableCacheOnMissingKeyIsHarmless) {
  auto& cm = CacheManager::GetInstance();

  EXPECT_NO_FATAL_FAILURE((void)cm.ResetDurableCache("never-saved-key"));
  EXPECT_FALSE(DataObjectForCacheKey("never-saved-key").has_value());
}

// The durable cache never writes an empty value, so saving one must remove
// the key: otherwise the old copy comes back at the next start.
TEST_F(GFCoreTest, SavingAnEmptyDurableValueRemovesTheKey) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "durable-save-empty";

  cm.SaveSecDurableCache(key, GFBuffer("to-be-emptied"), true);
  ASSERT_TRUE(DataObjectForCacheKey(key).has_value());
  ASSERT_TRUE(RegistryContains(key));

  cm.SaveDurableCache(key, QJsonDocument{}, true);

  EXPECT_FALSE(DataObjectForCacheKey(key).has_value());
  EXPECT_FALSE(RegistryContains(key));
  EXPECT_TRUE(cm.LoadSecDurableCache(key).Empty());
}

// Reading a key that is not there must not register it.
TEST_F(GFCoreTest, ReadingAMissingCacheObjectRegistersNothing) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "cache-object-never-saved";
  cm.ResetDurableCache(key);

  {
    const CacheObject cache(key);
    EXPECT_TRUE(cache.isNull());
  }
  cm.FlushCacheStorage();

  EXPECT_FALSE(RegistryContains(key));
  EXPECT_FALSE(DataObjectForCacheKey(key).has_value());
}

TEST_F(GFCoreTest, AChangedCacheObjectIsSaved) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "cache-object-changed";
  cm.ResetDurableCache(key);

  {
    CacheObject cache(key);
    cache.setArray(QJsonArray{1, 2});
  }
  cm.FlushCacheStorage();

  EXPECT_TRUE(RegistryContains(key));
  EXPECT_EQ(cm.LoadDurableCache(key).array(), (QJsonArray{1, 2}));
  cm.ResetDurableCache(key);
}

// Modules read and write the runtime cache from their own threads; the store
// under it is not thread safe and was used without a lock.
TEST_F(GFCoreTest, RuntimeCacheTakesWritersAndReadersOnSeveralThreads) {
  auto& cm = CacheManager::GetInstance();
  std::array<std::thread, 4> workers;
  std::atomic<int> mismatches = 0;
  for (size_t t = 0; t < workers.size(); ++t) {
    workers[t] = std::thread([&cm, &mismatches, t]() {
      for (int i = 0; i < 2000; ++i) {
        const auto key = QString("rt-%1-%2").arg(t).arg(i % 20);
        const auto value = QString("v%1").arg(i);
        cm.SaveCache(key, value);
        const auto read = cm.LoadCache(key);
        // Only this thread writes this key, and nothing evicts a live entry,
        // so the value read is this thread's last one.
        if (read != value) ++mismatches;
        if (i % 7 == 0) cm.ResetCache(key);
      }
    });
  }
  for (auto& w : workers) w.join();
  EXPECT_EQ(mismatches, 0);
}

// A first read of a durable key loads it from disk outside any lock. A save
// landing meanwhile is newer, and used to be overwritten by what the read
// found on disk: nothing.
TEST_F(GFCoreTest, ADurableSaveIsNotLostToAConcurrentFirstRead) {
  auto& cm = CacheManager::GetInstance();
  const auto prefix =
      "durable-race-" + QUuid::createUuid().toString(QUuid::Id128) + "-";
  constexpr int kKeys = 200;

  std::thread reader([&cm, &prefix]() {
    for (int i = 0; i < kKeys; ++i) {
      (void)cm.LoadSecDurableCache(prefix + QString::number(i));
    }
  });
  for (int i = 0; i < kKeys; ++i) {
    cm.SaveSecDurableCache(prefix + QString::number(i), GFBuffer("saved"),
                           false);
  }
  reader.join();

  int lost = 0;
  for (int i = 0; i < kKeys; ++i) {
    if (cm.LoadSecDurableCache(prefix + QString::number(i)) !=
        GFBuffer("saved")) {
      ++lost;
    }
  }
  EXPECT_EQ(lost, 0);

  for (int i = 0; i < kKeys; ++i) {
    cm.ResetDurableCache(prefix + QString::number(i));
  }
}

// A durable save and a reset of the same key, with flushes running on another
// thread: whatever order they land in, a reset key is not written back.
TEST_F(GFCoreTest, AResetDurableKeyIsNotWrittenBackByAFlush) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "durable-reset-vs-flush";

  std::atomic<bool> stop = false;
  std::thread flusher([&cm, &stop]() {
    while (!stop) cm.FlushCacheStorage();
  });
  for (int i = 0; i < 50; ++i) {
    cm.SaveSecDurableCache(key, GFBuffer(QString("value %1").arg(i)), false);
    cm.ResetDurableCache(key);
  }
  stop = true;
  flusher.join();
  cm.FlushCacheStorage();

  EXPECT_FALSE(DataObjectForCacheKey(key).has_value());
  EXPECT_FALSE(RegistryContains(key));
}

// A package is made from the files, and the durable cache reaches them on a
// timer: what was saved since its last run has to be written first, or the
// write-back of a package session loses it with the tree it ran from.
TEST_F(GFCoreTest, GatheringAProfileExportWritesTheDurableCacheFirst) {
  auto& cm = CacheManager::GetInstance();
  const QString key = "durable-before-export";

  cm.SaveSecDurableCache(key, GFBuffer("saved, not yet flushed"), false);
  if (DataObjectForCacheKey(key).has_value()) {
    cm.ResetDurableCache(key);
    GTEST_SKIP() << "the periodic flush ran first";
  }

  const auto request = GatherOpenProfileExport("export");

  auto stored = DataObjectForCacheKey(key);
  ASSERT_TRUE(stored.has_value());
  EXPECT_EQ(*stored, GFBuffer("saved, not yet flushed"));
  EXPECT_TRUE(RegistryContains(key));

  cm.ResetDurableCache(key);
}

// -----------------------------------------------------------------------------
// State belonging to one key database (its key groups, its categories) is kept
// under the database's id, so it follows the database through a rename and a
// reorder. Each test uses a prefix of its own so they cannot see each other.
// -----------------------------------------------------------------------------

namespace {

auto UniquePrefix() -> QString {
  return "test_kdb_scope_" + QUuid::createUuid().toString(QUuid::Id128);
}

auto Payload(const QString& marker) -> QJsonObject {
  QJsonObject j;
  j["marker"] = marker;
  return j;
}

}  // namespace

TEST_F(GFCoreTest, KeyDatabaseScopedStateIsKeptUnderTheId) {
  auto& cm = CacheManager::GetInstance();
  const auto prefix = UniquePrefix();

  SaveKeyDatabaseScopedCache(cm, prefix, "id-1", "work", Payload("a"));

  const auto key = KeyDatabaseScopedCacheKey(prefix, "id-1", "work");
  EXPECT_EQ(key, prefix + ":id-1");
  EXPECT_EQ(cm.LoadDurableCache(key).object()["key_db_id"].toString(), "id-1");

  const auto back = LoadKeyDatabaseScopedCache(cm, prefix, "id-1", "work");
  ASSERT_TRUE(back.has_value());
  EXPECT_EQ((*back)["marker"].toString(), "a");

  cm.ResetDurableCache(key);
}

TEST_F(GFCoreTest, KeyDatabaseScopedStateSurvivesARename) {
  auto& cm = CacheManager::GetInstance();
  const auto prefix = UniquePrefix();

  SaveKeyDatabaseScopedCache(cm, prefix, "id-1", "work", Payload("a"));

  const auto back = LoadKeyDatabaseScopedCache(cm, prefix, "id-1", "renamed");
  ASSERT_TRUE(back.has_value()) << "a rename lost the database's state";
  EXPECT_EQ((*back)["marker"].toString(), "a");

  cm.ResetDurableCache(KeyDatabaseScopedCacheKey(prefix, "id-1", {}));
}

TEST_F(GFCoreTest, KeyDatabaseScopedStateIsNotHandedToAnotherId) {
  auto& cm = CacheManager::GetInstance();
  const auto prefix = UniquePrefix();

  SaveKeyDatabaseScopedCache(cm, prefix, "id-1", "work", Payload("a"));

  EXPECT_FALSE(
      LoadKeyDatabaseScopedCache(cm, prefix, "id-2", "work").has_value())
      << "a database inherited another's state by sharing its name";

  cm.ResetDurableCache(KeyDatabaseScopedCacheKey(prefix, "id-1", {}));
}

TEST_F(GFCoreTest, KeyDatabaseScopedStateUnderTheNameIsTakenOverOnce) {
  // What an earlier build left: keyed by the name, recording only the name.
  auto& cm = CacheManager::GetInstance();
  const auto prefix = UniquePrefix();
  const auto legacy_key = prefix + ":work";

  auto legacy = Payload("old");
  legacy["key_db_name"] = "work";
  cm.SaveDurableCache(legacy_key, QJsonDocument{legacy}, true);

  const auto taken = LoadKeyDatabaseScopedCache(cm, prefix, "id-1", "work");
  ASSERT_TRUE(taken.has_value()) << "the earlier build's state was lost";
  EXPECT_EQ((*taken)["marker"].toString(), "old");

  // Moved, not copied: under the id now, and gone under the name, so the next
  // database to be given this name starts clean.
  EXPECT_TRUE(cm.LoadDurableCache(legacy_key).object().isEmpty());
  EXPECT_FALSE(RegistryContains(legacy_key));
  EXPECT_FALSE(
      LoadKeyDatabaseScopedCache(cm, prefix, "id-2", "work").has_value());

  const auto again = LoadKeyDatabaseScopedCache(cm, prefix, "id-1", "work");
  ASSERT_TRUE(again.has_value());
  EXPECT_EQ((*again)["marker"].toString(), "old");

  cm.ResetDurableCache(prefix + ":id-1");
}

TEST_F(GFCoreTest, KeyDatabaseScopedStateWhoseIdIsItsNameSurvivesTakeOver) {
  // The DEFAULT database's id is "default", and an earlier build kept its
  // state under the name "default": both keys are one key. Taking it over
  // must not remove what it has just written.
  auto& cm = CacheManager::GetInstance();
  const auto prefix = UniquePrefix();
  const auto key = prefix + ":default";

  auto legacy = Payload("old");
  legacy["key_db_name"] = "default";
  cm.SaveDurableCache(key, QJsonDocument{legacy}, true);

  const auto taken =
      LoadKeyDatabaseScopedCache(cm, prefix, "default", "default");
  ASSERT_TRUE(taken.has_value());
  EXPECT_EQ((*taken)["marker"].toString(), "old");

  EXPECT_TRUE(RegistryContains(key)) << "the take-over removed its own result";
  EXPECT_EQ(cm.LoadDurableCache(key).object()["key_db_id"].toString(),
            "default");

  cm.ResetDurableCache(key);
}

TEST_F(GFCoreTest, KeyDatabaseScopedStateUnderAnotherNameIsNotTaken) {
  auto& cm = CacheManager::GetInstance();
  const auto prefix = UniquePrefix();
  const auto legacy_key = prefix + ":work";

  auto legacy = Payload("old");
  legacy["key_db_name"] = "something else";
  cm.SaveDurableCache(legacy_key, QJsonDocument{legacy}, true);

  EXPECT_FALSE(
      LoadKeyDatabaseScopedCache(cm, prefix, "id-1", "work").has_value());

  cm.ResetDurableCache(legacy_key);
}

TEST_F(GFCoreTest, KeyDatabaseScopedStateWithoutAnIdGoesByTheName) {
  // A context built without a configured database, as tests build them.
  auto& cm = CacheManager::GetInstance();
  const auto prefix = UniquePrefix();

  SaveKeyDatabaseScopedCache(cm, prefix, {}, "work", Payload("a"));

  EXPECT_EQ(KeyDatabaseScopedCacheKey(prefix, {}, "work"), prefix + ":work");
  EXPECT_FALSE(
      cm.LoadDurableCache(prefix + ":work").object().contains("key_db_id"));

  const auto back = LoadKeyDatabaseScopedCache(cm, prefix, {}, "work");
  ASSERT_TRUE(back.has_value());
  EXPECT_FALSE(LoadKeyDatabaseScopedCache(cm, prefix, {}, "other").has_value());

  cm.ResetDurableCache(prefix + ":work");
}

}  // namespace GpgFrontend::Test
