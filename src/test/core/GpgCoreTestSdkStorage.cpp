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

#include <QByteArray>
#include <array>
#include <optional>

#include "GpgFrontendTest.h"
#include "core/SdkTestContext.h"
#include "core/function/CacheManager.h"
#include "core/function/GlobalSettingStation.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/ModuleManager.h"
#include "sdk/GFSDK.hpp"
#include "sdk/GFSDKBuffer.hpp"
#include "sdk/GFSDKStorage.h"

/**
 * @file GpgCoreTestSdkStorage.cpp
 * @brief The module cache stores, through the public SDK.
 *
 * Each of these pins a promise the C header makes: values are octets, an
 * absent key reads as absent, and a key belongs to one module and one store.
 */

namespace GpgFrontend::Test {

namespace {

auto CtxA() -> GFSDKContext* {
  static SdkTestContext context("com.example.sdk.storage.a");
  return context.get();
}

auto CtxB() -> GFSDKContext* {
  static SdkTestContext context("com.example.sdk.storage.b");
  return context.get();
}

constexpr std::array<int, 3> kStores = {GF_STORE_SESSION, GF_STORE_DURABLE,
                                        GF_STORE_SECURE_DURABLE};

auto Set(GFSDKContext* ctx, int store, const char* key, const QByteArray& value)
    -> int {
  auto buf = GFBuf::Copy(ctx, value);
  return GFStorageCacheSet(ctx, store, key, buf.View(), 0);
}

/// The value, or std::nullopt when the store reports it absent.
auto Get(GFSDKContext* ctx, int store, const char* key)
    -> std::optional<QByteArray> {
  GFBuf out(ctx);
  if (GFStorageCacheGet(ctx, store, key, out.Out()) != 0) return std::nullopt;
  return QByteArray(out.Data(), static_cast<qsizetype>(out.Size()));
}

}  // namespace

TEST(SdkStorageTest, ValuesAreOctetsInEveryStore) {
  const QByteArray value(
      "a\0b\xff\xfe"
      "c",
      6);
  for (const auto store : kStores) {
    ASSERT_EQ(Set(CtxA(), store, "octets", value), 0) << "store " << store;
    const auto got = Get(CtxA(), store, "octets");
    ASSERT_TRUE(got.has_value()) << "store " << store;
    EXPECT_EQ(*got, value) << "store " << store;
    EXPECT_EQ(GFStorageCacheRemove(CtxA(), store, "octets"), 0);
  }
}

// The durable store used to parse its value as JSON and store nothing when
// that failed, so plain text vanished.
TEST(SdkStorageTest, TheDurableStoreKeepsPlainText) {
  gf::sdk::SetCacheText(CtxA(), GF_STORE_DURABLE, "plain", "not json");
  EXPECT_EQ(gf::sdk::CacheText(CtxA(), GF_STORE_DURABLE, "plain"),
            QString("not json"));
  gf::sdk::RemoveCache(CtxA(), GF_STORE_DURABLE, "plain");
}

TEST(SdkStorageTest, AnAbsentKeyReadsAsAbsentInEveryStore) {
  for (const auto store : kStores) {
    EXPECT_FALSE(Get(CtxA(), store, "never-written").has_value())
        << "store " << store;
  }
}

TEST(SdkStorageTest, RemovingAKeyMakesItAbsent) {
  for (const auto store : kStores) {
    ASSERT_EQ(Set(CtxA(), store, "removed", "value"), 0);
    ASSERT_EQ(GFStorageCacheRemove(CtxA(), store, "removed"), 0);
    EXPECT_FALSE(Get(CtxA(), store, "removed").has_value())
        << "store " << store;
  }
}

TEST(SdkStorageTest, AnEmptyValueIsTheSameAsNoValue) {
  for (const auto store : kStores) {
    ASSERT_EQ(Set(CtxA(), store, "emptied", "value"), 0);
    ASSERT_EQ(Set(CtxA(), store, "emptied", QByteArray()), 0);
    EXPECT_FALSE(Get(CtxA(), store, "emptied").has_value())
        << "store " << store;
  }
}

// A handle the caller may not read used to resolve to no bytes, and no bytes
// means "remove": the stored value was deleted and the call reported success.
TEST(SdkStorageTest, AnInvalidHandleNeitherStoresNorRemoves) {
  for (const auto store : kStores) {
    ASSERT_EQ(Set(CtxA(), store, "kept", "value"), 0);

    auto foreign = GFBuf::Copy(CtxB(), "another module's buffer");
    EXPECT_NE(GFStorageCacheSet(CtxA(), store, "kept", foreign.View(), 0), 0)
        << "store " << store;
    EXPECT_NE(GFStorageCacheSet(CtxA(), store, "kept", nullptr, 0), 0)
        << "store " << store;

    EXPECT_EQ(Get(CtxA(), store, "kept"), std::optional<QByteArray>("value"))
        << "store " << store;
    EXPECT_EQ(GFStorageCacheRemove(CtxA(), store, "kept"), 0);
  }
}

// Any module granted "storage" could read another module's secure entries
// by guessing the key.
TEST(SdkStorageTest, AKeyBelongsToOneModule) {
  for (const auto store : kStores) {
    ASSERT_EQ(Set(CtxA(), store, "shared-name", "from a"), 0);
    EXPECT_FALSE(Get(CtxB(), store, "shared-name").has_value())
        << "store " << store;

    ASSERT_EQ(Set(CtxB(), store, "shared-name", "from b"), 0);
    EXPECT_EQ(Get(CtxA(), store, "shared-name"), QByteArray("from a"));

    GFStorageCacheRemove(CtxA(), store, "shared-name");
    GFStorageCacheRemove(CtxB(), store, "shared-name");
  }
}

// The durable and secure stores used to share one key space.
TEST(SdkStorageTest, AKeyBelongsToOneStore) {
  ASSERT_EQ(Set(CtxA(), GF_STORE_SECURE_DURABLE, "secret", "credential"), 0);
  EXPECT_FALSE(Get(CtxA(), GF_STORE_DURABLE, "secret").has_value());
  GFStorageCacheRemove(CtxA(), GF_STORE_SECURE_DURABLE, "secret");
}

// The unscoped name of 2.1 recorded no owner, and a key could spell another
// module's 2.2 name through it: whatever module asked first took the value
// and deleted it. Nothing outside the fixed list is ever read from it.
TEST(SdkStorageTest, AnUnscopedLegacyValueIsNeverClaimed) {
  auto& cache = CacheManager::GetInstance();
  const QString legacy = "__module_legacy-credential";
  cache.SaveSecDurableCache(legacy, GFBuffer(QByteArray("old value")), true);

  EXPECT_FALSE(
      Get(CtxA(), GF_STORE_SECURE_DURABLE, "legacy-credential").has_value());
  EXPECT_FALSE(Get(CtxA(), GF_STORE_DURABLE, "legacy-credential").has_value());
  EXPECT_EQ(cache.LoadSecDurableCache(legacy).ConvertToQByteArray(),
            QByteArray("old value"));
  cache.ResetDurableCache(legacy);
}

// A value written under the 2.2 name moves to the module's own key the first
// time it is read, and is gone from the old one.
TEST(SdkStorageTest, A22ValueIsMigratedOnFirstRead) {
  auto& cache = CacheManager::GetInstance();
  const auto v1 = u"__module_com.example.sdk.storage.a_%1_credential"_s.arg(
      GF_STORE_SECURE_DURABLE);
  cache.SaveSecDurableCache(v1, GFBuffer(QByteArray("old value")), true);

  EXPECT_FALSE(Get(CtxB(), GF_STORE_SECURE_DURABLE, "credential").has_value());
  EXPECT_EQ(Get(CtxA(), GF_STORE_SECURE_DURABLE, "credential"),
            QByteArray("old value"));
  EXPECT_TRUE(cache.LoadSecDurableCache(v1).Empty());

  // Still there on the next read, now from the scoped key.
  EXPECT_EQ(Get(CtxA(), GF_STORE_SECURE_DURABLE, "credential"),
            QByteArray("old value"));
  GFStorageCacheRemove(CtxA(), GF_STORE_SECURE_DURABLE, "credential");
}

// Module A used to read module B's secret by asking for the key that, behind
// the unscoped legacy prefix, spelled B's scoped name; the read moved the
// value to A and deleted B's copy.
TEST(SdkStorageTest, AKeyCannotSpellAnotherModulesName) {
  auto& cache = CacheManager::GetInstance();
  const auto b_name = u"__module_com.example.sdk.storage.b_%1_secret"_s.arg(
      GF_STORE_SECURE_DURABLE);
  cache.SaveSecDurableCache(b_name, GFBuffer(QByteArray("b's secret")), true);

  const auto spelled =
      u"com.example.sdk.storage.b_%1_secret"_s.arg(GF_STORE_SECURE_DURABLE)
          .toUtf8();
  for (const auto store : kStores) {
    EXPECT_FALSE(Get(CtxA(), store, spelled.constData()).has_value())
        << "store " << store;
    EXPECT_EQ(GFStorageCacheRemove(CtxA(), store, spelled.constData()), 0);
  }
  EXPECT_FALSE(cache.LoadSecDurableCache(b_name).Empty());

  EXPECT_EQ(Get(CtxB(), GF_STORE_SECURE_DURABLE, "secret"),
            QByteArray("b's secret"));
  GFStorageCacheRemove(CtxB(), GF_STORE_SECURE_DURABLE, "secret");
}

namespace {

/// Two ids the 2.2 name could not tell apart: `c` with key `<store>_k` and
/// `c_<store>` with key `k` both wrote `__module_..._c_<store>_<store>_k`.
auto CtxC() -> GFSDKContext* {
  static SdkTestContext context("com.example.sdk.storage.c");
  return context.get();
}

auto CtxC2() -> GFSDKContext* {
  static SdkTestContext context("com.example.sdk.storage.c_2");
  return context.get();
}

}  // namespace

TEST(SdkStorageTest, TwoModulesWhoseNamesUsedToCollideKeepTheirOwnValues) {
  const auto c_key =
      u"%1_k"_s.arg(GF_STORE_DURABLE).toUtf8();  // c, secure store
  ASSERT_EQ(Set(CtxC(), GF_STORE_SECURE_DURABLE, c_key.constData(), "from c"),
            0);
  ASSERT_EQ(Set(CtxC2(), GF_STORE_DURABLE, "k", "from c_2"), 0);

  EXPECT_EQ(Get(CtxC(), GF_STORE_SECURE_DURABLE, c_key.constData()),
            QByteArray("from c"));
  EXPECT_EQ(Get(CtxC2(), GF_STORE_DURABLE, "k"), QByteArray("from c_2"));

  ASSERT_EQ(GFStorageCacheRemove(CtxC2(), GF_STORE_DURABLE, "k"), 0);
  EXPECT_EQ(Get(CtxC(), GF_STORE_SECURE_DURABLE, c_key.constData()),
            QByteArray("from c"));
  GFStorageCacheRemove(CtxC(), GF_STORE_SECURE_DURABLE, c_key.constData());
}

// A 2.2 name that two modules could have written belongs to neither: it is
// not moved, and not removed, on either one's behalf.
TEST(SdkStorageTest, AnAmbiguous22ValueIsLeftAlone) {
  auto& cache = CacheManager::GetInstance();
  const auto shared =
      u"__module_com.example.sdk.storage.c_2_%1_k"_s.arg(GF_STORE_DURABLE);
  cache.SaveSecDurableCache(shared, GFBuffer(QByteArray("whose?")), true);

  const auto c_key = u"%1_k"_s.arg(GF_STORE_DURABLE).toUtf8();
  EXPECT_FALSE(
      Get(CtxC(), GF_STORE_SECURE_DURABLE, c_key.constData()).has_value());
  EXPECT_FALSE(Get(CtxC2(), GF_STORE_DURABLE, "k").has_value());
  EXPECT_EQ(GFStorageCacheRemove(CtxC2(), GF_STORE_DURABLE, "k"), 0);
  EXPECT_FALSE(cache.LoadSecDurableCache(shared).Empty());
  cache.ResetDurableCache(shared);
}

/// The instant-messaging module's own identity, with exactly the grant its
/// manifest asks for: minting a different grant for a live module would
/// revoke the one it holds, and the real module may be loaded in this process.
auto CtxIm() -> GFSDKContext* {
  static SdkTestContext context(
      "com.bktus.gpgfrontend.module.im",
      Module::ModuleCapabilityMask(
          {"editor", "gpg", "storage", "ui", "ui.custom"}));
  return context.get();
}

// The book phrase the Host kept, before instant messaging became a module,
// moves to the module's own secure key on its first read, unchanged, once.
TEST(SdkStorageTest, TheHostsImBookPhraseMovesToTheModuleOnce) {
  auto& cache = CacheManager::GetInstance();
  const QString host_key = "im/password_book_phrase";
  const QByteArray blob("\x01shared phrase");
  cache.SaveSecDurableCache(host_key, GFBuffer(blob), true);

  // Only the module it belonged to can take it, and only from the one store.
  EXPECT_FALSE(Get(CtxA(), GF_STORE_SECURE_DURABLE, "book_phrase").has_value());
  EXPECT_FALSE(Get(CtxIm(), GF_STORE_DURABLE, "book_phrase").has_value());
  ASSERT_FALSE(cache.LoadSecDurableCache(host_key).Empty());

  EXPECT_EQ(Get(CtxIm(), GF_STORE_SECURE_DURABLE, "book_phrase"), blob);
  EXPECT_TRUE(cache.LoadSecDurableCache(host_key).Empty());

  // The second read is the module's own value; the move is not repeated.
  EXPECT_EQ(Get(CtxIm(), GF_STORE_SECURE_DURABLE, "book_phrase"), blob);
  GFStorageCacheRemove(CtxIm(), GF_STORE_SECURE_DURABLE, "book_phrase");
}

// An even older Host left the phrase in the plaintext settings file. It
// moves too -- in the secure value format -- and leaves the settings file.
TEST(SdkStorageTest, AnImBookPhraseInTheSettingsFileMovesToo) {
  const QString host_key = "im/password_book_phrase";
  GetSettings().setValue(host_key, u"  legacy phrase "_s);
  ASSERT_TRUE(GetSettings().contains(host_key));

  EXPECT_EQ(Get(CtxIm(), GF_STORE_SECURE_DURABLE, "book_phrase"),
            QByteArray("\x01legacy phrase"));
  EXPECT_FALSE(GetSettings().contains(host_key));
  GFStorageCacheRemove(CtxIm(), GF_STORE_SECURE_DURABLE, "book_phrase");
}

TEST(SdkStorageTest, RemovingAKeyAlsoDropsAnUnmigrated22Value) {
  auto& cache = CacheManager::GetInstance();
  const auto v1 =
      u"__module_com.example.sdk.storage.a_%1_removed"_s.arg(GF_STORE_DURABLE);
  cache.SaveSecDurableCache(v1, GFBuffer(QByteArray("old value")), true);

  ASSERT_EQ(GFStorageCacheRemove(CtxA(), GF_STORE_DURABLE, "removed"), 0);
  EXPECT_TRUE(cache.LoadSecDurableCache(v1).Empty());
  EXPECT_FALSE(Get(CtxA(), GF_STORE_DURABLE, "removed").has_value());
}

TEST(SdkStorageTest, AnUnknownStoreIsRefused) {
  EXPECT_NE(Set(CtxA(), 99, "key", "value"), 0);
  EXPECT_FALSE(Get(CtxA(), 99, "key").has_value());
  EXPECT_NE(GFStorageCacheRemove(CtxA(), 99, "key"), 0);
}

// The register table carries the host's own `core` values -- startup reads
// some of them back -- next to every module's. A module writes only its own
// namespace; reading is not restricted.
TEST(SdkStorageTest, AModuleWritesOnlyItsOwnStateNamespace) {
  EXPECT_NE(GFStorageStateSetBool(CtxA(), "core", "env.state.probe", 1), 0);
  EXPECT_NE(
      GFStorageStateSetBool(CtxA(), "com.example.sdk.storage.b", "probe", 1),
      0);
  EXPECT_EQ(
      GFStorageStateSetBool(CtxA(), "com.example.sdk.storage.a", "probe", 1),
      0);

  int value = 0;
  // Readable by the other module, and by the one that wrote it.
  EXPECT_EQ(GFStorageStateGetBool(CtxB(), "com.example.sdk.storage.a", "probe",
                                  &value),
            0);
  EXPECT_EQ(value, 1);
}

// The table splits a path on dots. Unfolded, module `a.b` writing key `c.x`
// landed in module `a.b.c`'s namespace, and a module named `core.env` wrote
// the host's own `core.env.*` startup values.
TEST(SdkStorageTest, AModuleNamespaceIsOneSegmentNoKeyCanLeave) {
  static SdkTestContext core_env("core.env");
  static SdkTestContext parent("com.example.sdk.storage");

  ASSERT_EQ(GFStorageStateSetText(core_env.get(), "core.env", "state.probe",
                                  GFBuf::Copy(core_env.get(), "1").View()),
            0);
  EXPECT_FALSE(
      Module::ModuleManager::GetInstance()
          .RetrieveRTValue(Module::kGRTCoreNamespace, "env.state.probe")
          .has_value());
  EXPECT_EQ(gf::sdk::StateText(CtxA(), "core.env", "state.probe"), u"1"_s);

  ASSERT_EQ(GFStorageStateSetBool(parent.get(), "com.example.sdk.storage",
                                  "a.parent_probe", 1),
            0);
  int value = 0;
  EXPECT_NE(GFStorageStateGetBool(CtxA(), "com.example.sdk.storage.a",
                                  "parent_probe", &value),
            0)
      << "the parent's key must not appear in its child's namespace";
  EXPECT_EQ(GFStorageStateGetBool(CtxB(), "com.example.sdk.storage",
                                  "a.parent_probe", &value),
            0);
  EXPECT_EQ(value, 1);
}

TEST(SdkStorageTest, StateKeysAreOneCaseForReadingAndWriting) {
  // A mixed-case read used to miss a value the write had lower-cased.
  ASSERT_EQ(GFStorageStateSetBool(CtxA(), "com.example.sdk.storage.a",
                                  "Mixed.Case", 1),
            0);
  int value = 0;
  EXPECT_EQ(GFStorageStateGetBool(CtxA(), "com.example.sdk.storage.a",
                                  "Mixed.Case", &value),
            0);
  EXPECT_EQ(value, 1);
}

// The host publishes its flags and counters as integers, which the text and
// bool reads cannot see; this is the read that can.
TEST(SdkStorageTest, AModuleReadsTheHostsIntegers) {
  Module::UpsertRTValue("sdk_storage_ints", "plain", 7);
  Module::UpsertRTValue("sdk_storage_ints", "wide",
                        static_cast<qint64>(1) << 40);
  Module::IncrementRTValue("sdk_storage_ints", "counter", 3);
  Module::UpsertRTValue("sdk_storage_ints", "text", QString("9"));

  int64_t value = 0;
  EXPECT_EQ(GFStorageStateGetInt(CtxA(), "sdk_storage_ints", "plain", &value),
            0);
  EXPECT_EQ(value, 7);
  EXPECT_EQ(GFStorageStateGetInt(CtxA(), "sdk_storage_ints", "wide", &value),
            0);
  EXPECT_EQ(value, static_cast<int64_t>(1) << 40);
  EXPECT_EQ(gf::sdk::StateInt(CtxA(), "sdk_storage_ints", "Counter"), 3)
      << "keys are one case, as for the other reads";

  // the wrong type is a miss, not a conversion; so is nothing at all
  EXPECT_NE(GFStorageStateGetInt(CtxA(), "sdk_storage_ints", "text", &value),
            0);
  EXPECT_NE(GFStorageStateGetInt(CtxA(), "sdk_storage_ints", "absent", &value),
            0);
  EXPECT_EQ(gf::sdk::StateInt(CtxA(), "sdk_storage_ints", "absent", -5), -5);
  EXPECT_NE(GFStorageStateGetInt(CtxA(), "sdk_storage_ints", "plain", nullptr),
            0);
}

TEST(SdkStorageTest, IntegerReadsNeedTheStorageCapability) {
  static SdkTestContext no_storage("com.example.sdk.storage.nocap",
                                   GF_HOST_CAP_UI);
  Module::UpsertRTValue("sdk_storage_ints", "gated", 1);
  int64_t value = 0;
  EXPECT_NE(GFStorageStateGetInt(no_storage.get(), "sdk_storage_ints", "gated",
                                 &value),
            0);
}

}  // namespace GpgFrontend::Test
