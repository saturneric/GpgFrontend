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
#include <QTemporaryDir>

#include "GFCoreTest.h"
#include "core/function/AESCryptoHelper.h"
#include "core/function/DataObjectOperator.h"
#include "core/function/GFBufferFactory.h"
#include "core/function/SecureRandomGenerator.h"
#include "core/function/SystemSecretStore.h"
#include "core/profile/ProfileAccessor.h"
#include "core/profile/ProfileAreaTraits.h"
#include "core/profile/ProfileLoader.h"
#include "core/profile/ProfileSecureKeyManager.h"
#include "core/profile/ProfileSession.h"
#include "plat/common/PlatformEnv.h"
#if defined(Q_OS_LINUX) || defined(Q_OS_FREEBSD)
#include "plat/common/LibSecretSearchPath.h"
#endif

namespace GpgFrontend::Test {

namespace {

/// A stand-in for key material. Fixed rather than random so a failure is
/// reproducible.
auto SampleKey() -> GFBuffer { return GFBuffer(QByteArray(256, '\x5A')); }

/**
 * @brief In-memory credential store, with hooks for the failure modes that
 * matter: a store that refuses writes, one that accepts a write but hands back
 * something else, and one that is locked.
 */
class FakeSecretStore final : public SystemSecretStore {
 public:
  [[nodiscard]] auto Name() const -> QString override { return u"fake"_s; }

  [[nodiscard]] auto IsAvailable() -> bool override { return available; }

  auto Read(const QString& account) -> GFBufferOrNone override {
    ++read_calls;

    // A locked store hides what it holds without saying so, exactly as a
    // keyring that has not been opened this session does: the entry is still
    // there, the lookup just comes back with nothing and no reason.
    if (locked) {
      last_error.clear();
      return {};
    }

    if (!entries.contains(account)) {
      last_error.clear();
      return {};
    }
    return entries.value(account);
  }

  /// A scripted outcome stands in for what the platform said; without one,
  /// the default ReadDetailed() derives it from Read(), as every desktop
  /// backend does.
  auto ReadDetailed(const QString& account) -> SecretReadResult override {
    if (scripted_status && *scripted_status != SecretReadStatus::kOK) {
      ++read_calls;
      return {*scripted_status, std::nullopt, u"scripted"_s};
    }
    return SystemSecretStore::ReadDetailed(account);
  }

  [[nodiscard]] auto Unlock() -> bool override {
    ++unlock_calls;

    // A backend with no unlock capability at all, as libsecret is when it is
    // too old to export the secret service entry points. It must still record
    // why, since a silent false and a declined prompt reach the same dialog
    // and only the message tells them apart.
    if (!unlock_supported) {
      last_error = u"fake store cannot unlock at all"_s;
      return false;
    }

    if (!unlockable) {
      last_error = u"fake store refused to unlock"_s;
      return false;
    }

    locked = false;
    last_error.clear();
    return true;
  }

  [[nodiscard]] auto LastError() const -> QString override {
    return last_error;
  }

  auto Write(const QString& account, const GFBuffer& secret) -> bool override {
    if (!writable) return false;

    // Simulates a store that reports success but cannot return the value, as a
    // locked keyring or a missing entitlement does.
    entries.insert(
        account, corrupt_on_write ? GFBuffer(QByteArray(32, '\x00')) : secret);
    return true;
  }

  auto Remove(const QString& account) -> bool override {
    entries.remove(account);
    return true;
  }

  QMap<QString, GFBuffer> entries;
  bool available = true;
  bool writable = true;
  bool corrupt_on_write = false;

  /// Reads come back empty until something unlocks the store.
  bool locked = false;
  /// Whether Unlock() gives in, i.e. whether the user answers the prompt.
  bool unlockable = true;
  /// Whether the backend can raise an unlock prompt in the first place.
  bool unlock_supported = true;

  int unlock_calls = 0;
  int read_calls = 0;

  /// What ReadDetailed() reports instead of looking, when set and not kOK.
  std::optional<SecretReadStatus> scripted_status;

  QString last_error;
};

/// A temporary key file holding the given contents.
class ScopedKeyFile {
 public:
  explicit ScopedKeyFile(const GFBuffer& contents) {
    EXPECT_TRUE(dir_.isValid());
    path_ = dir_.path() + "/app.key";
    if (!contents.Empty()) {
      EXPECT_TRUE(GFBufferFactory::ToFile(path_, contents));
    }
  }

  [[nodiscard]] auto Path() const -> QString { return path_; }

  [[nodiscard]] auto Read() const -> GFBuffer {
    auto bytes = GFBufferFactory::FromFile(path_);
    return bytes ? *bytes : GFBuffer{};
  }

  [[nodiscard]] auto Exists() const -> bool {
    return QFileInfo(path_).exists();
  }

 private:
  QTemporaryDir dir_;
  QString path_;
};

}  // namespace

/**
 * The identity of a key must be HMAC-SHA256 over the key using the literal
 * "GpgFrontend" as the HMAC key whenever no PIN is set.
 *
 * This is a wire format, not an implementation detail: DataObjectOperator
 * stores the ID as a 32-byte prefix on every object it writes. If this formula
 * ever changes, every object written by an older build stops resolving and is
 * reported as kMISSING_KEY.
 */
TEST(ProfileSecureKeyManagerTest, LegacyKeyIdMatchesHistoricFormula) {
  const auto key = SampleKey();

  auto expected = GFBufferFactory::ToHMACSha256(GFBuffer("GpgFrontend"), key);
  ASSERT_TRUE(expected.has_value());

  EXPECT_EQ(ProfileSecureKeyManager::CalculateKeyId({}, key), *expected);
}

/**
 * The key ID must depend only on the PIN and the key material, never on how
 * the key file happens to be protected at rest. This is what allows at-rest
 * protection to be switched on and off without orphaning stored objects.
 */
TEST(ProfileSecureKeyManagerTest, KeyIdIndependentOfAtRestProtection) {
  const auto key = SampleKey();
  const auto id_before = ProfileSecureKeyManager::CalculateKeyId({}, key);

  // Encrypting the key file with a wrap secret must not disturb the identity:
  // the identity is derived from the plaintext key, which is unchanged.
  const GFBuffer wrap("a-wrapping-secret");
  auto wrapped = GFBufferFactory::EncryptLite(wrap, key);
  ASSERT_TRUE(wrapped.has_value());

  auto unwrapped = GFBufferFactory::DecryptLite(wrap, *wrapped);
  ASSERT_TRUE(unwrapped.has_value());
  ASSERT_EQ(*unwrapped, key);

  EXPECT_EQ(ProfileSecureKeyManager::CalculateKeyId({}, *unwrapped), id_before);
}

/**
 * The PIN-derived ID is a legacy read alias, not the identity of anything
 * written from now on. The formula is pinned here because a profile written
 * before the PIN became a pure wrap secret filed its objects under it, and
 * RegisterLegacyKeyIds() has to reproduce it exactly to keep them readable.
 */
TEST(ProfileSecureKeyManagerTest, LegacyPinDerivedIdFormulaIsStable) {
  const auto key = SampleKey();

  EXPECT_NE(ProfileSecureKeyManager::CalculateKeyId(GFBuffer("pin-a"), key),
            ProfileSecureKeyManager::CalculateKeyId(GFBuffer("pin-b"), key));
  EXPECT_NE(ProfileSecureKeyManager::CalculateKeyId(GFBuffer("pin-a"), key),
            ProfileSecureKeyManager::CalculateKeyId({}, key));
}

// Identity is derived from the key material alone, so that switching the
// at-rest protection never moves a key ID. A profile written while the PIN
// still fed the identity keeps that older ID registered as a read alias.

TEST(AppSecureKeyIdCompatTest, PinProfileRegistersBothIds) {
  const auto key = SampleKey();
  const GFBuffer pin("a-legacy-pin");

  QMap<GFBuffer, GFBuffer> keys;
  const auto stable_id =
      ProfileSecureKeyManager::RegisterKeyIds(keys, pin, key);

  EXPECT_EQ(stable_id, ProfileSecureKeyManager::CalculateKeyId({}, key));
  EXPECT_EQ(keys.size(), 2);
  EXPECT_EQ(keys.value(stable_id), key);
  EXPECT_EQ(keys.value(ProfileSecureKeyManager::CalculateKeyId(pin, key)), key);
}

TEST(AppSecureKeyIdCompatTest, NoPinRegistersOnlyTheStableId) {
  const auto key = SampleKey();

  QMap<GFBuffer, GFBuffer> keys;
  const auto stable_id = ProfileSecureKeyManager::RegisterKeyIds(keys, {}, key);

  EXPECT_EQ(keys.size(), 1);
  EXPECT_EQ(keys.value(stable_id), key);
}

/**
 * DataObjectOperator reads an object by slicing the first 32 bytes off it and
 * calling GetKey() with them. Both IDs therefore have to resolve to the same
 * material, or every object a pre-split profile wrote comes back unreadable.
 */
TEST(AppSecureKeyIdCompatTest, BothIdsResolveToTheSameMaterial) {
  const auto key = SampleKey();
  const GFBuffer pin("a-legacy-pin");

  QMap<GFBuffer, GFBuffer> keys;
  ProfileSecureKeyManager::RegisterKeyIds(keys, pin, key);

  const auto legacy_id = ProfileSecureKeyManager::CalculateKeyId(pin, key);
  const auto stable_id = ProfileSecureKeyManager::CalculateKeyId({}, key);

  ASSERT_NE(legacy_id, stable_id);
  EXPECT_EQ(keys.value(legacy_id), keys.value(stable_id));
}

/**
 * The whole point of the split: the ID a new object is written under does not
 * move when the PIN changes, so re-keying can never orphan anything.
 */
TEST(AppSecureKeyIdCompatTest, StableIdIsIndependentOfThePin) {
  const auto key = SampleKey();

  QMap<GFBuffer, GFBuffer> with_pin_a;
  QMap<GFBuffer, GFBuffer> with_pin_b;

  const auto id_a = ProfileSecureKeyManager::RegisterKeyIds(
      with_pin_a, GFBuffer("pin-a"), key);
  const auto id_b = ProfileSecureKeyManager::RegisterKeyIds(
      with_pin_b, GFBuffer("pin-b"), key);

  EXPECT_EQ(id_a, id_b);
}

/**
 * The key loaded at startup must be registered under its own derived ID, and
 * the legacy key must also be the active one below high security mode.
 */
TEST(ProfileSecureKeyManagerTest, LoadedLegacyKeyResolvesByItsOwnId) {
  auto& mgr = ProfileSession::Instance().Keys();

  const auto root_key = mgr.RootKey();
  ASSERT_FALSE(root_key.Empty());

  const auto expected_id =
      ProfileSecureKeyManager::CalculateKeyId({}, root_key);
  EXPECT_EQ(mgr.KeyById(expected_id), root_key);

  if (qApp->property("GFSecureLevel").toInt() < 3) {
    EXPECT_EQ(mgr.ActiveKeyId(), expected_id);
    EXPECT_EQ(mgr.ActiveKey(), root_key);
  }
}

/**
 * With no at-rest protection the key file on disk is the plaintext key. This
 * pins the on-disk format an existing installation already has, so a profile
 * written by an older build still loads. Whether the file is encrypted now
 * follows the protection mode, not the secure level.
 */
TEST(ProfileSecureKeyManagerTest, LegacyKeyFileMatchesLoadedKey) {
  if (ProfileLoader::AppKeyProtectionFromApp() != AppKeyProtection::kNONE) {
    GTEST_SKIP() << "key file is encrypted when a protection is in effect";
  }

  auto& mgr = ProfileSession::Instance().Keys();

  auto on_disk = GFBufferFactory::FromFile(mgr.KeyPath());
  ASSERT_TRUE(on_disk.has_value());

  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(*on_disk));
  EXPECT_EQ(*on_disk, mgr.RootKey());
}

/**
 * An unknown ID must resolve to nothing rather than to some default key.
 */
TEST(ProfileSecureKeyManagerTest, UnknownKeyIdResolvesEmpty) {
  auto& mgr = ProfileSession::Instance().Keys();
  EXPECT_TRUE(mgr.KeyById(GFBuffer(QByteArray(32, '\x00'))).Empty());
}

/**
 * Objects already on disk must still decrypt through the migrated key lookup.
 * This is the end-to-end guard that the legacy key still works.
 */
TEST(ProfileSecureKeyManagerTest, DataObjectRoundTripUsesLegacyKey) {
  auto& dao = DataObjectOperator::GetInstance();

  const GFBuffer payload("legacy-key-round-trip");
  // The open profile is the user's own on an unsharded run.
  const auto forget =
      qScopeGuard([&dao] { dao.RemoveDataObj("app_secure_key_test"); });
  const auto ref = dao.StoreSecDataObj("app_secure_key_test", payload);
  ASSERT_FALSE(ref.isEmpty());

  auto loaded = dao.GetSecDataObject("app_secure_key_test");
  ASSERT_TRUE(loaded.has_value());
  EXPECT_EQ(*loaded, payload);
}

/**
 * A store that did not reach the disk must say so: the reference it would
 * otherwise return names an object nothing can read back.
 */
TEST(ProfileSecureKeyManagerTest, DataObjectStoreReportsAFailedWrite) {
  auto& dao = DataObjectOperator::GetInstance();
  const QString key("data_object_write_failure_test");

  const auto ref = dao.StoreSecDataObj(key, GFBuffer("first"));
  ASSERT_FALSE(ref.isEmpty());

  // The object's own path taken by a directory: QSaveFile cannot replace it.
  const auto path = ProfileSession::Instance().Accessor().PathOf(
      ProfileArea::kDataObjects, ref);
  ASSERT_TRUE(QFile::remove(path));
  ASSERT_TRUE(QDir().mkpath(path));

  EXPECT_TRUE(dao.StoreSecDataObj(key, GFBuffer("second")).isEmpty());
  EXPECT_TRUE(QDir(path).removeRecursively());
}

/**
 * IsEncryptedBuffer is what makes a key file self-describing, so it must not
 * report a plaintext or truncated buffer as encrypted.
 */
TEST(ProfileSecureKeyManagerTest, IsEncryptedBufferDetectsContainer) {
  const auto key = SampleKey();

  auto encrypted = GFBufferFactory::EncryptLite(GFBuffer("k"), key);
  ASSERT_TRUE(encrypted.has_value());
  EXPECT_TRUE(AESCryptoHelper::IsEncryptedBuffer(*encrypted));

  auto encrypted_argon = GFBufferFactory::Encrypt(GFBuffer("k"), key);
  ASSERT_TRUE(encrypted_argon.has_value());
  EXPECT_TRUE(AESCryptoHelper::IsEncryptedBuffer(*encrypted_argon));

  // A raw 256-byte key, which is exactly what an unprotected app.key holds.
  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(key));
  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(GFBuffer()));

  // Correct magic but too short to be a container.
  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(GFBuffer("GFSEC2")));

  // A container whose magic has been corrupted must be rejected.
  auto corrupted = *encrypted;
  corrupted.Data()[0] = 'X';
  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(corrupted));
}

// --- wrap state machine -----------------------------------------------------

TEST(AppSecureKeyWrapTest, DisabledLeavesPlaintextUntouched) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, false);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kNOT_WRAPPED);
  EXPECT_TRUE(result.secret.Empty());
  EXPECT_EQ(file.Read(), key);
  EXPECT_TRUE(store.entries.isEmpty());
}

TEST(AppSecureKeyWrapTest, EnableEncryptsFileAndStoresSecret) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  ASSERT_EQ(result.status, AppKeyWrapStatus::kJUST_ENABLED);
  EXPECT_EQ(result.secret.Size(), 32U);

  const auto on_disk = file.Read();
  EXPECT_TRUE(AESCryptoHelper::IsEncryptedBuffer(on_disk));
  EXPECT_NE(on_disk, key);

  // The stored secret must be the one that actually opens the file.
  ASSERT_TRUE(store.entries.contains(kAppKeyWrapAccount));
  auto plain = GFBufferFactory::DecryptLite(
      store.entries.value(kAppKeyWrapAccount), on_disk);
  ASSERT_TRUE(plain.has_value());
  EXPECT_EQ(*plain, key);
}

TEST(AppSecureKeyWrapTest, EnabledResolvesStoredSecret) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  const auto enabled =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);
  ASSERT_EQ(enabled.status, AppKeyWrapStatus::kJUST_ENABLED);

  // A later start finds the file already wrapped and just resolves the secret.
  const auto steady =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(steady.status, AppKeyWrapStatus::kWRAPPED);
  EXPECT_EQ(steady.secret, enabled.secret);
  EXPECT_TRUE(AESCryptoHelper::IsEncryptedBuffer(file.Read()));
}

TEST(AppSecureKeyWrapTest, DisableRestoresPlaintextAndClearsStore) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, false);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kJUST_DISABLED);
  EXPECT_TRUE(result.secret.Empty());
  EXPECT_EQ(file.Read(), key);
  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(file.Read()));
  EXPECT_FALSE(store.entries.contains(kAppKeyWrapAccount));
}

/**
 * Enabling and disabling must be perfectly reversible, because the key ID
 * derived from the key material is what every stored data object is filed
 * under. This is the guard against orphaning them.
 */
TEST(AppSecureKeyWrapTest, RoundTripPreservesKeyAndItsId) {
  const auto key = SampleKey();
  const auto id_before = ProfileSecureKeyManager::CalculateKeyId({}, key);

  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);

  // Even while wrapped, the key that comes back out is byte-identical.
  const auto wrapped =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);
  auto unwrapped = GFBufferFactory::DecryptLite(wrapped.secret, file.Read());
  ASSERT_TRUE(unwrapped.has_value());
  EXPECT_EQ(ProfileSecureKeyManager::CalculateKeyId({}, *unwrapped), id_before);

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, false)
          .status,
      AppKeyWrapStatus::kJUST_DISABLED);

  EXPECT_EQ(file.Read(), key);
  EXPECT_EQ(ProfileSecureKeyManager::CalculateKeyId({}, file.Read()),
            id_before);
}

TEST(AppSecureKeyWrapTest, EnableWithNoKeyFileYetJustProvisionsSecret) {
  ScopedKeyFile file{GFBuffer{}};
  ASSERT_FALSE(file.Exists());
  FakeSecretStore store;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  // Nothing to convert; the caller creates the key already encrypted.
  EXPECT_EQ(result.status, AppKeyWrapStatus::kJUST_ENABLED);
  EXPECT_EQ(result.secret.Size(), 32U);
  EXPECT_FALSE(file.Exists());
}

/**
 * The bug this guards against shipped: ResolveWrapSecret sealed the key file
 * with one key derivation while the loader unsealed it with another, so
 * enabling the feature produced a file that the next start refused to open.
 *
 * Asserting through UnsealKey rather than calling DecryptLite directly is the
 * whole point — a test that picks the derivation itself agrees with whichever
 * one the sealer used and never crosses the seam.
 */
TEST(AppSecureKeyWrapTest, WrappedFileOpensThroughTheLoadersOwnPath) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  const auto enabled =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);
  ASSERT_EQ(enabled.status, AppKeyWrapStatus::kJUST_ENABLED);

  // Exactly what init_legacy_key() does on the following start.
  auto recovered =
      ProfileSecureKeyManager::UnsealKey({}, enabled.secret, file.Read());
  ASSERT_TRUE(recovered.has_value());
  EXPECT_EQ(*recovered, key);
}

/**
 * Sealing and unsealing must agree for both kinds of secret, and a file sealed
 * for one kind must not open as the other.
 */
TEST(AppSecureKeyWrapTest, SealAndUnsealAgreeForBothSecretKinds) {
  const auto key = SampleKey();
  const GFBuffer pin("a-user-pin");
  const GFBuffer wrap(QByteArray(32, '\x11'));

  auto sealed_pin = ProfileSecureKeyManager::SealKey(pin, {}, key);
  ASSERT_TRUE(sealed_pin.has_value());
  auto opened_pin = ProfileSecureKeyManager::UnsealKey(pin, {}, *sealed_pin);
  ASSERT_TRUE(opened_pin.has_value());
  EXPECT_EQ(*opened_pin, key);

  auto sealed_wrap = ProfileSecureKeyManager::SealKey({}, wrap, key);
  ASSERT_TRUE(sealed_wrap.has_value());
  auto opened_wrap = ProfileSecureKeyManager::UnsealKey({}, wrap, *sealed_wrap);
  ASSERT_TRUE(opened_wrap.has_value());
  EXPECT_EQ(*opened_wrap, key);

  // Feeding a secret through the wrong slot selects the wrong derivation, which
  // is exactly how the two halves came to disagree.
  EXPECT_FALSE(ProfileSecureKeyManager::UnsealKey(wrap, {}, *sealed_wrap));
  EXPECT_FALSE(ProfileSecureKeyManager::UnsealKey({}, pin, *sealed_pin));

  // With no secret at all the key is stored verbatim.
  auto unprotected = ProfileSecureKeyManager::SealKey({}, {}, key);
  ASSERT_TRUE(unprotected.has_value());
  EXPECT_EQ(*unprotected, key);
  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(*unprotected));
}

// ChangeProtection() moves the key file between the three at-rest backends.
// Every transition must preserve the key material and its identity, and every
// failure must leave the file exactly as it was — it is the only copy.

namespace {

/// Recover the plaintext key from a file sealed under @p protection.
auto OpenAs(const GFBuffer& stored, AppKeyProtection protection,
            const GFBuffer& pin, const GFBuffer& secret) -> GFBufferOrNone {
  switch (protection) {
    case AppKeyProtection::kPIN:
      return ProfileSecureKeyManager::UnsealKey(pin, {}, stored);
    case AppKeyProtection::kKEYCHAIN:
      return ProfileSecureKeyManager::UnsealKey({}, secret, stored);
    case AppKeyProtection::kNONE:
      break;
  }
  return stored;
}

/// Put a key file into @p protection, returning the store secret when one was
/// provisioned. Fails the calling test if the transition does not succeed.
auto SealAs(const ScopedKeyFile& file, FakeSecretStore& store,
            const GFBuffer& key, AppKeyProtection protection,
            const GFBuffer& pin) -> GFBuffer {
  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kNONE,
      protection, pin);
  EXPECT_TRUE(result.Ok()) << "setting up " << static_cast<int>(protection);
  return store.entries.value(kAppKeyWrapAccount, GFBuffer{});
}

}  // namespace

// With no usable random source a new profile key must fail to be made. The
// fallback here once sealed a zero-filled key of random length instead.
TEST(AppKeyGenerationTest, NoRandomSourceMeansNoKey) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  ProfileSecureKeyManager::SetRootKeySourceForTesting(
      [](int) -> GFBufferOrNone { return std::nullopt; });

  ProfileSecureKeyManager keys(
      QSharedPointer<FsProfileAccessor>::create(dir.path(), QString{}));
  const auto result = keys.Load({}, {}, false);

  ProfileSecureKeyManager::SetRootKeySourceForTesting({});
  EXPECT_EQ(result.status, ProfileKeyLoadStatus::kGENERATE_FAILED);
  EXPECT_FALSE(QFileInfo::exists(dir.path() + "/secure/app.key"));
}

TEST(AppKeyProtectionTest, NoneToKeychainSealsFileAndStoresSecret) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kNONE,
      AppKeyProtection::kKEYCHAIN, {});

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kOK);
  EXPECT_TRUE(AESCryptoHelper::IsEncryptedBuffer(file.Read()));
  ASSERT_TRUE(store.entries.contains(kAppKeyWrapAccount));

  auto opened = ProfileSecureKeyManager::UnsealKey(
      {}, store.entries.value(kAppKeyWrapAccount), file.Read());
  ASSERT_TRUE(opened.has_value());
  EXPECT_EQ(*opened, key);
}

TEST(AppKeyProtectionTest, NoneToPinSealsWithoutTouchingTheStore) {
  const auto key = SampleKey();
  const GFBuffer pin("a-user-pin");
  ScopedKeyFile file(key);
  FakeSecretStore store;

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kNONE,
      AppKeyProtection::kPIN, pin);

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kOK);
  EXPECT_TRUE(AESCryptoHelper::IsEncryptedBuffer(file.Read()));
  EXPECT_TRUE(store.entries.isEmpty());

  auto opened = ProfileSecureKeyManager::UnsealKey(pin, {}, file.Read());
  ASSERT_TRUE(opened.has_value());
  EXPECT_EQ(*opened, key);

  // The PIN belongs in the PIN slot: fed through the wrap slot it selects the
  // cheap derivation instead of Argon2id and must not open the file.
  EXPECT_FALSE(ProfileSecureKeyManager::UnsealKey({}, pin, file.Read()));
}

TEST(AppKeyProtectionTest, KeychainToNoneRestoresPlaintextAndClearsStore) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;
  SealAs(file, store, key, AppKeyProtection::kKEYCHAIN, {});

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kKEYCHAIN,
      AppKeyProtection::kNONE, {});

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kOK);
  EXPECT_EQ(file.Read(), key);
  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(file.Read()));
  EXPECT_FALSE(store.entries.contains(kAppKeyWrapAccount));
}

TEST(AppKeyProtectionTest, PinToNoneRestoresPlaintext) {
  const auto key = SampleKey();
  const GFBuffer pin("a-user-pin");
  ScopedKeyFile file(key);
  FakeSecretStore store;
  SealAs(file, store, key, AppKeyProtection::kPIN, pin);

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kPIN,
      AppKeyProtection::kNONE, {});

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kOK);
  EXPECT_EQ(file.Read(), key);
  EXPECT_TRUE(store.entries.isEmpty());
}

TEST(AppKeyProtectionTest, KeychainToPinReleasesTheStoreEntry) {
  const auto key = SampleKey();
  const GFBuffer pin("a-user-pin");
  ScopedKeyFile file(key);
  FakeSecretStore store;
  SealAs(file, store, key, AppKeyProtection::kKEYCHAIN, {});

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kKEYCHAIN,
      AppKeyProtection::kPIN, pin);

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kOK);
  EXPECT_FALSE(store.entries.contains(kAppKeyWrapAccount));

  auto opened = ProfileSecureKeyManager::UnsealKey(pin, {}, file.Read());
  ASSERT_TRUE(opened.has_value());
  EXPECT_EQ(*opened, key);
}

TEST(AppKeyProtectionTest, PinToKeychainProvisionsANewSecret) {
  const auto key = SampleKey();
  const GFBuffer pin("a-user-pin");
  ScopedKeyFile file(key);
  FakeSecretStore store;
  SealAs(file, store, key, AppKeyProtection::kPIN, pin);

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kPIN,
      AppKeyProtection::kKEYCHAIN, {});

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kOK);
  ASSERT_TRUE(store.entries.contains(kAppKeyWrapAccount));

  // The old PIN is not consulted and is no longer able to open the file.
  auto opened = ProfileSecureKeyManager::UnsealKey(
      {}, store.entries.value(kAppKeyWrapAccount), file.Read());
  ASSERT_TRUE(opened.has_value());
  EXPECT_EQ(*opened, key);
  EXPECT_FALSE(ProfileSecureKeyManager::UnsealKey(pin, {}, file.Read()));
}

/**
 * The guard against orphaning every stored data object: whatever route the key
 * file takes between backends, the material — and therefore the ID that every
 * object carries as a prefix — has to come back unchanged.
 */
TEST(AppKeyProtectionTest, EveryTransitionPreservesTheKeyId) {
  const auto key = SampleKey();
  const GFBuffer from_pin("pin-before");
  const GFBuffer to_pin("pin-after");
  const auto expected_id = ProfileSecureKeyManager::CalculateKeyId({}, key);

  for (const auto from : {AppKeyProtection::kNONE, AppKeyProtection::kKEYCHAIN,
                          AppKeyProtection::kPIN}) {
    for (const auto to : {AppKeyProtection::kNONE, AppKeyProtection::kKEYCHAIN,
                          AppKeyProtection::kPIN}) {
      ScopedKeyFile file(key);
      FakeSecretStore store;
      SealAs(file, store, key, from, from_pin);

      const auto result = ProfileSecureKeyManager::ChangeProtection(
          AppKeySinkForFile(file.Path()), &store, key, from, to, to_pin);
      ASSERT_TRUE(result.Ok())
          << static_cast<int>(from) << " -> " << static_cast<int>(to);

      // kUNCHANGED leaves the file in its original form, so read it back the
      // way it is actually sealed rather than the way it was requested.
      const auto effective =
          result.status == AppKeyProtectionStatus::kUNCHANGED ? from : to;
      const auto pin = result.status == AppKeyProtectionStatus::kUNCHANGED
                           ? from_pin
                           : to_pin;

      auto opened = OpenAs(file.Read(), effective, pin,
                           store.entries.value(kAppKeyWrapAccount, GFBuffer{}));
      ASSERT_TRUE(opened.has_value())
          << static_cast<int>(from) << " -> " << static_cast<int>(to);
      EXPECT_EQ(*opened, key);
      EXPECT_EQ(ProfileSecureKeyManager::CalculateKeyId({}, *opened),
                expected_id);
    }
  }
}

TEST(AppKeyProtectionTest, SameProtectionIsANoOp) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;
  const auto before = file.Read();

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kNONE,
      AppKeyProtection::kNONE, {});

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kUNCHANGED);
  EXPECT_EQ(file.Read(), before);
  EXPECT_TRUE(store.entries.isEmpty());
}

/**
 * Re-sealing with a new PIN is the one same-mode transition that does work: it
 * is how a PIN is changed without the key ever touching the disk in plaintext.
 */
TEST(AppKeyProtectionTest, PinRekeyIsNotANoOp) {
  const auto key = SampleKey();
  const GFBuffer old_pin("pin-before");
  const GFBuffer new_pin("pin-after");
  ScopedKeyFile file(key);
  FakeSecretStore store;
  SealAs(file, store, key, AppKeyProtection::kPIN, old_pin);

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kPIN,
      AppKeyProtection::kPIN, new_pin);

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kOK);

  auto opened = ProfileSecureKeyManager::UnsealKey(new_pin, {}, file.Read());
  ASSERT_TRUE(opened.has_value());
  EXPECT_EQ(*opened, key);
  EXPECT_FALSE(ProfileSecureKeyManager::UnsealKey(old_pin, {}, file.Read()));
}

// The weekly rotating key set of secure level 3 hangs off the application
// secure key, not off a PIN. That is what lets the at-rest protection be
// changed at all: a rotated key derived from a PIN would be orphaned the moment
// that PIN did.

TEST(AppSecureKeyRotationTest, DerivationIsDeterministicPerPeriod) {
  const auto app_key = SampleKey();

  EXPECT_EQ(ProfileSecureKeyManager::DeriveRotatedKey(app_key, 42),
            ProfileSecureKeyManager::DeriveRotatedKey(app_key, 42));
  EXPECT_NE(ProfileSecureKeyManager::DeriveRotatedKey(app_key, 42),
            ProfileSecureKeyManager::DeriveRotatedKey(app_key, 43));
}

TEST(AppSecureKeyRotationTest, DerivationFollowsTheAppKey) {
  const auto other = GFBuffer(QByteArray(256, '\x3C'));

  EXPECT_NE(ProfileSecureKeyManager::DeriveRotatedKey(SampleKey(), 42),
            ProfileSecureKeyManager::DeriveRotatedKey(other, 42));
}

/**
 * The property the whole re-basing exists for. A rotated key is a function of
 * the app secure key alone, so moving the key file between backends — or
 * changing the PIN — leaves every rotated key, and every object written under
 * one, exactly where it was.
 */
TEST(AppSecureKeyRotationTest, RotatedKeySurvivesEveryProtectionChange) {
  const auto app_key = SampleKey();
  const GFBuffer first_pin("pin-before");
  const GFBuffer second_pin("pin-after");

  const auto before = ProfileSecureKeyManager::DeriveRotatedKey(app_key, 42);
  ASSERT_FALSE(before.Empty());
  const auto before_id = ProfileSecureKeyManager::CalculateKeyId({}, before);

  ScopedKeyFile file(app_key);
  FakeSecretStore store;

  const AppKeyProtection route[] = {
      AppKeyProtection::kKEYCHAIN, AppKeyProtection::kPIN,
      AppKeyProtection::kPIN, AppKeyProtection::kNONE};
  const GFBuffer pins[] = {{}, first_pin, second_pin, {}};

  auto current = AppKeyProtection::kNONE;
  for (int i = 0; i < 4; ++i) {
    const auto result = ProfileSecureKeyManager::ChangeProtection(
        AppKeySinkForFile(file.Path()), &store, app_key, current, route[i],
        pins[i]);
    ASSERT_TRUE(result.Ok()) << "step " << i;
    current = route[i];

    // The app key is untouched by a protection change, so the rotated key it
    // derives must be bit-identical at every step.
    const auto after = ProfileSecureKeyManager::DeriveRotatedKey(app_key, 42);
    EXPECT_EQ(after, before) << "step " << i;
    EXPECT_EQ(ProfileSecureKeyManager::CalculateKeyId({}, after), before_id)
        << "step " << i;
  }
}

/**
 * Initialize() trial-decrypts each rotated key file with the app secure key and
 * then, for a profile written before the re-basing, with the PIN. Both forms
 * have to open, and neither may open the other's — a cross-open would mean the
 * wrong derivation had been selected.
 */
TEST(AppSecureKeyRotationTest, BothOnDiskFormsOfARotatedKeyOpen) {
  const auto app_key = SampleKey();
  const GFBuffer pin("a-legacy-pin");
  const auto rotated = ProfileSecureKeyManager::DeriveRotatedKey(app_key, 42);
  ASSERT_FALSE(rotated.Empty());

  auto current_form = GFBufferFactory::EncryptLite(app_key, rotated);
  ASSERT_TRUE(current_form.has_value());
  auto legacy_form = GFBufferFactory::Encrypt(pin, rotated);
  ASSERT_TRUE(legacy_form.has_value());

  auto opened_current = GFBufferFactory::DecryptLite(app_key, *current_form);
  ASSERT_TRUE(opened_current.has_value());
  EXPECT_EQ(*opened_current, rotated);

  auto opened_legacy = GFBufferFactory::Decrypt(pin, *legacy_form);
  ASSERT_TRUE(opened_legacy.has_value());
  EXPECT_EQ(*opened_legacy, rotated);

  // The fallback order in Initialize() relies on the wrong form failing rather
  // than returning garbage.
  EXPECT_FALSE(GFBufferFactory::DecryptLite(app_key, *legacy_form));
  EXPECT_FALSE(GFBufferFactory::Decrypt(pin, *current_form));
}

/**
 * A rotated key is filed under an ID that carries no trace of the PIN, so the
 * objects written under it stay addressable after a re-key.
 */
TEST(AppSecureKeyRotationTest, RotatedKeyIdIsPinIndependent) {
  const auto app_key = SampleKey();
  const auto rotated = ProfileSecureKeyManager::DeriveRotatedKey(app_key, 42);

  QMap<GFBuffer, GFBuffer> keys;
  const auto id = ProfileSecureKeyManager::RegisterKeyIds(keys, {}, rotated);

  EXPECT_EQ(id, ProfileSecureKeyManager::CalculateKeyId({}, rotated));
  EXPECT_EQ(keys.value(id), rotated);
}

// --- failure paths ----------------------------------------------------------

TEST(AppKeyProtectionTest, PinTargetRejectsAnEmptyPin) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;
  const auto before = file.Read();

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kNONE,
      AppKeyProtection::kPIN, {});

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kBAD_PIN);
  EXPECT_EQ(file.Read(), before);
}

TEST(AppKeyProtectionTest, KeychainTargetWithUnavailableStoreLeavesFileAlone) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;
  store.available = false;
  const auto before = file.Read();

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kNONE,
      AppKeyProtection::kKEYCHAIN, {});

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kSTORE_UNAVAILABLE);
  EXPECT_EQ(file.Read(), before);
  EXPECT_TRUE(store.entries.isEmpty());
}

TEST(AppKeyProtectionTest, KeychainTargetWithMissingStoreLeavesFileAlone) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  const auto before = file.Read();

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), nullptr, key, AppKeyProtection::kNONE,
      AppKeyProtection::kKEYCHAIN, {});

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kSTORE_UNAVAILABLE);
  EXPECT_EQ(file.Read(), before);
}

TEST(AppKeyProtectionTest, SecretThatDoesNotReadBackAbortsTheTransition) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;
  store.corrupt_on_write = true;
  const auto before = file.Read();

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, key, AppKeyProtection::kNONE,
      AppKeyProtection::kKEYCHAIN, {});

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kSTORE_UNAVAILABLE);
  EXPECT_EQ(file.Read(), before);
  // The half-provisioned entry must be rolled back, or the next start would
  // find a secret that opens nothing.
  EXPECT_FALSE(store.entries.contains(kAppKeyWrapAccount));
}

/**
 * The "never leave the only copy unreadable" invariant. If the file cannot be
 * rewritten, the secret the current form depends on must survive.
 */
TEST(AppKeyProtectionTest, FailedFileWriteKeepsTheOldSecretRecoverable) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;
  const auto secret = SealAs(file, store, key, AppKeyProtection::kKEYCHAIN, {});
  const auto sealed = file.Read();

  // A directory cannot be replaced by a file, so the atomic write fails while
  // everything before it has already succeeded.
  QTemporaryDir blocked;
  ASSERT_TRUE(blocked.isValid());

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(blocked.path()), &store, key,
      AppKeyProtection::kKEYCHAIN, AppKeyProtection::kNONE, {});

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kIO_FAILED);
  EXPECT_EQ(file.Read(), sealed);
  ASSERT_TRUE(store.entries.contains(kAppKeyWrapAccount));
  EXPECT_EQ(store.entries.value(kAppKeyWrapAccount), secret);

  auto still_openable =
      ProfileSecureKeyManager::UnsealKey({}, secret, file.Read());
  ASSERT_TRUE(still_openable.has_value());
  EXPECT_EQ(*still_openable, key);
}

TEST(AppSecureKeyWrapTest, UnavailableStoreLeavesFilePlaintext) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;
  store.available = false;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kSTORE_UNAVAILABLE);
  EXPECT_EQ(file.Read(), key);
  EXPECT_TRUE(store.entries.isEmpty());
}

TEST(AppSecureKeyWrapTest, MissingStoreLeavesFilePlaintext) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), nullptr, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kSTORE_UNAVAILABLE);
  EXPECT_EQ(file.Read(), key);
}

TEST(AppSecureKeyWrapTest, FailedStoreWriteLeavesFilePlaintext) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;
  store.writable = false;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kSTORE_UNAVAILABLE);
  EXPECT_EQ(file.Read(), key);
  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(file.Read()));
}

/**
 * The read-back check is what stands between a store that quietly loses the
 * secret and a key file nobody can open again.
 */
TEST(AppSecureKeyWrapTest, SecretThatDoesNotReadBackAbortsTheTransition) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;
  store.corrupt_on_write = true;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kSTORE_UNAVAILABLE);
  EXPECT_EQ(file.Read(), key);
  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(file.Read()));
  // The unusable entry must not be left behind.
  EXPECT_FALSE(store.entries.contains(kAppKeyWrapAccount));
}

TEST(AppSecureKeyWrapTest, LostSecretReportsLockedOutWithoutTouchingFile) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);
  const auto wrapped_bytes = file.Read();

  // The keyring was reset, or the profile moved to another machine.
  store.entries.clear();

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kLOCKED_OUT);
  // Destroying the only copy of the key here would be unrecoverable.
  EXPECT_EQ(file.Read(), wrapped_bytes);
}

namespace {

/**
 * Seals a key with @p store and returns what is on disk, for the tests below
 * that start from a protected key file.
 */
auto SealWith(const ScopedKeyFile& file, FakeSecretStore& store) -> GFBuffer {
  EXPECT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);
  return file.Read();
}

}  // namespace

/**
 * A locked device holds the secret back for as long as it stays locked, and no
 * longer. Reporting that as a lost secret leads to the offer of a reset, which
 * destroys a profile that unlocking would have opened.
 */
TEST(AppSecureKeyWrapTest, LockedDeviceAsksToRetryNotToReset) {
  ScopedKeyFile file(SampleKey());
  FakeSecretStore store;
  const auto sealed = SealWith(file, store);

  store.scripted_status = SecretReadStatus::kLOCKED;
  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kSTORE_LOCKED);
  EXPECT_TRUE(result.device_locked);
  EXPECT_FALSE(result.Usable());
  EXPECT_EQ(file.Read(), sealed);
  // The store already said what an unlock prompt would find out.
  EXPECT_EQ(store.unlock_calls, 0);
}

TEST(AppSecureKeyWrapTest, UnresponsiveStoreAsksToRetryNotToReset) {
  ScopedKeyFile file(SampleKey());
  FakeSecretStore store;
  const auto sealed = SealWith(file, store);

  store.scripted_status = SecretReadStatus::kUNAVAILABLE;
  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kSTORE_LOCKED);
  EXPECT_FALSE(result.device_locked);
  EXPECT_EQ(file.Read(), sealed);
  EXPECT_EQ(store.unlock_calls, 0);
}

/**
 * No backend at all -- a library that failed to load this time, a build without
 * one -- says nothing about whether the secret is still in the store.
 */
TEST(AppSecureKeyWrapTest, SealedKeyWithNoBackendAsksToRetry) {
  ScopedKeyFile file(SampleKey());
  FakeSecretStore store;
  const auto sealed = SealWith(file, store);

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), nullptr, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kSTORE_LOCKED);
  EXPECT_EQ(file.Read(), sealed);
}

TEST(AppSecureKeyWrapTest, LockedStoreOpensOnceUnlocked) {
  ScopedKeyFile file(SampleKey());
  FakeSecretStore store;
  SealWith(file, store);
  const auto secret = store.entries.value(kAppKeyWrapAccount);

  store.scripted_status = SecretReadStatus::kLOCKED;
  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kSTORE_LOCKED);

  // The user unlocked the device and tapped Retry.
  store.scripted_status.reset();
  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kWRAPPED);
  EXPECT_EQ(result.secret, secret);
}

/**
 * Turning protection off needs the secret just as much, so a locked store
 * leaves the sealed file alone rather than reporting it lost.
 */
TEST(AppSecureKeyWrapTest, DisablingWithALockedStoreKeepsTheFileSealed) {
  ScopedKeyFile file(SampleKey());
  FakeSecretStore store;
  const auto sealed = SealWith(file, store);

  store.scripted_status = SecretReadStatus::kLOCKED;
  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, false);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kSTORE_LOCKED);
  EXPECT_EQ(file.Read(), sealed);
  EXPECT_TRUE(store.entries.contains(kAppKeyWrapAccount));
}

/// An entry that is there but does not authenticate is as lost as no entry.
TEST(AppSecureKeyWrapTest, CorruptEntryReportsLockedOut) {
  ScopedKeyFile file(SampleKey());
  FakeSecretStore store;
  const auto sealed = SealWith(file, store);

  store.scripted_status = SecretReadStatus::kCORRUPT;
  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kLOCKED_OUT);
  EXPECT_EQ(file.Read(), sealed);
}

TEST(AppSecureKeyWrapTest, AbsentEntryReportsLockedOutAfterOneUnlock) {
  ScopedKeyFile file(SampleKey());
  FakeSecretStore store;
  const auto sealed = SealWith(file, store);

  store.scripted_status = SecretReadStatus::kABSENT;
  store.unlockable = false;
  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kLOCKED_OUT);
  EXPECT_EQ(store.unlock_calls, 1);
  EXPECT_EQ(file.Read(), sealed);
}

/**
 * The rule the loader lives by: only a secret that is really gone leads to the
 * offer of a reset. A store that cannot answer leads to a retry.
 */
TEST(AppSecureKeyWrapTest, LoaderActionForEveryWrapStatus) {
  EXPECT_EQ(ProfileLoader::ActionForWrapStatus(AppKeyWrapStatus::kNOT_WRAPPED),
            AppKeyWrapAction::kPROCEED);
  EXPECT_EQ(ProfileLoader::ActionForWrapStatus(AppKeyWrapStatus::kWRAPPED),
            AppKeyWrapAction::kPROCEED);
  EXPECT_EQ(ProfileLoader::ActionForWrapStatus(AppKeyWrapStatus::kJUST_ENABLED),
            AppKeyWrapAction::kPROCEED);
  EXPECT_EQ(
      ProfileLoader::ActionForWrapStatus(AppKeyWrapStatus::kJUST_DISABLED),
      AppKeyWrapAction::kPROCEED);
  EXPECT_EQ(
      ProfileLoader::ActionForWrapStatus(AppKeyWrapStatus::kSTORE_UNAVAILABLE),
      AppKeyWrapAction::kPROCEED_UNPROTECTED);
  EXPECT_EQ(ProfileLoader::ActionForWrapStatus(AppKeyWrapStatus::kSTORE_LOCKED),
            AppKeyWrapAction::kASK_RETRY);
  EXPECT_EQ(ProfileLoader::ActionForWrapStatus(AppKeyWrapStatus::kLOCKED_OUT),
            AppKeyWrapAction::kOFFER_RESET);
  EXPECT_EQ(ProfileLoader::ActionForWrapStatus(AppKeyWrapStatus::kIO_FAILED),
            AppKeyWrapAction::kFAIL);
}

/// Desktop backends know only what Read() says, and keep meaning what it did.
TEST(AppSecureKeyWrapTest, DefaultReadDetailedFollowsRead) {
  FakeSecretStore store;
  store.entries.insert(u"present"_s, GFBuffer(QByteArray(32, '\x11')));
  store.last_error = u"no such entry"_s;

  const auto found = store.ReadDetailed(u"present"_s);
  EXPECT_EQ(found.status, SecretReadStatus::kOK);
  ASSERT_TRUE(found.secret.has_value());
  EXPECT_EQ(*found.secret, GFBuffer(QByteArray(32, '\x11')));

  store.locked = true;
  const auto missing = store.ReadDetailed(u"present"_s);
  EXPECT_EQ(missing.status, SecretReadStatus::kABSENT);
  EXPECT_FALSE(missing.secret.has_value());
  EXPECT_FALSE(missing.Temporary());
}

/// The desktop opts into the credential store; nothing turns it on unasked.
TEST(AppSecureKeyWrapTest, DesktopDefaultIsNoProtection) {
  EXPECT_EQ(Platform::DefaultAppKeyProtection(), AppKeyProtection::kNONE);
}

/**
 * The regression test for the whole point of this: a keyring that has not been
 * opened since boot answers a lookup with nothing rather than with a locked
 * item, so nothing prompts the user and the secret looks lost. Asking the store
 * to unlock and reading again must recover it, without ever touching the file.
 */
TEST(AppSecureKeyWrapTest, LockedStoreIsUnlockedBeforeReportingLockedOut) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);
  const auto wrapped_bytes = file.Read();

  store.locked = true;
  store.unlock_calls = 0;
  store.read_calls = 0;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kWRAPPED);
  EXPECT_EQ(store.unlock_calls, 1);
  // Once before the unlock and once after: the retry is the whole fix.
  EXPECT_EQ(store.read_calls, 2);
  EXPECT_EQ(file.Read(), wrapped_bytes);
}

/**
 * A declined prompt must keep the store's own explanation, since that is the
 * only thing the reset dialog can show. A second read would report a missing
 * entry, which records nothing and would erase it.
 */
TEST(AppSecureKeyWrapTest, DeclinedUnlockReportsLockedOutAndKeepsTheReason) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);
  const auto wrapped_bytes = file.Read();

  store.locked = true;
  store.unlockable = false;
  store.unlock_calls = 0;
  store.read_calls = 0;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kLOCKED_OUT);
  EXPECT_EQ(store.unlock_calls, 1);
  // Not retried, so the reason the failed unlock recorded is still there.
  EXPECT_EQ(store.read_calls, 1);
  EXPECT_FALSE(store.LastError().isEmpty());
  EXPECT_EQ(file.Read(), wrapped_bytes);
}

/**
 * A backend that cannot unlock at all must still say so. This is the one
 * failure that used to pass through silently: the capability is missing, so
 * nothing is attempted, so nothing is recorded, and the reset dialog -- which
 * shows LastError() and nothing else -- offers to destroy the user's key with
 * an empty detail box. Distinct from a declined prompt above only in the
 * message; identical in that a message must exist.
 */
TEST(AppSecureKeyWrapTest, AStoreThatCannotUnlockStillReportsAReason) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);
  const auto wrapped_bytes = file.Read();

  store.locked = true;
  store.unlock_supported = false;
  store.unlock_calls = 0;
  store.read_calls = 0;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kLOCKED_OUT);
  // Asked anyway: the capability check belongs inside the backend, so that a
  // store which cannot unlock still gets to explain itself.
  EXPECT_EQ(store.unlock_calls, 1);
  EXPECT_EQ(store.read_calls, 1);
  EXPECT_FALSE(store.LastError().isEmpty());
  EXPECT_EQ(file.Read(), wrapped_bytes);
}

/**
 * A store that unlocks but genuinely holds no entry must not be asked twice.
 */
TEST(AppSecureKeyWrapTest, UnlockIsAttemptedAtMostOnce) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);

  store.locked = true;
  store.entries.clear();
  store.unlock_calls = 0;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kLOCKED_OUT);
  EXPECT_EQ(store.unlock_calls, 1);
}

/**
 * Turning protection off must not be blocked by a locked keyring: the unlock
 * happens before the branch on intent, so the key still comes back out.
 */
TEST(AppSecureKeyWrapTest, DisablingProtectionUnlocksRatherThanLockingOut) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);

  store.locked = true;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, false);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kJUST_DISABLED);
  EXPECT_EQ(file.Read(), key);
}

/**
 * A secret that came back proves the store is open, so a key that then fails to
 * decrypt is a mismatch, not a lock. Prompting there would ask for nothing.
 */
TEST(AppSecureKeyWrapTest, WrongSecretNeverAsksTheStoreToUnlock) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);

  store.entries.insert(kAppKeyWrapAccount, GFBuffer(QByteArray(32, '\x01')));
  store.unlock_calls = 0;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kLOCKED_OUT);
  EXPECT_EQ(store.unlock_calls, 0);
}

/**
 * The invariant that keeps this from prompting where it never did before:
 * nothing outside the wrapped branch may reach for an unlock.
 */
TEST(AppSecureKeyWrapTest, UnwrappedKeyFileNeverAsksTheStoreToUnlock) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  const auto off =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, false);
  EXPECT_EQ(off.status, AppKeyWrapStatus::kNOT_WRAPPED);
  EXPECT_EQ(store.unlock_calls, 0);
  EXPECT_EQ(store.read_calls, 0);

  const auto on =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);
  EXPECT_EQ(on.status, AppKeyWrapStatus::kJUST_ENABLED);
  EXPECT_EQ(store.unlock_calls, 0);
}

TEST(AppSecureKeyWrapTest, DisableWithLostSecretIsLockedOutNotDataLoss) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);
  const auto wrapped_bytes = file.Read();
  store.entries.clear();

  // Turning the setting off cannot rescue a file we can no longer decrypt.
  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, false);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kLOCKED_OUT);
  EXPECT_EQ(file.Read(), wrapped_bytes);
}

TEST(AppSecureKeyWrapTest, WrongSecretReportsLockedOut) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;

  ASSERT_EQ(
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true)
          .status,
      AppKeyWrapStatus::kJUST_ENABLED);

  store.entries.insert(kAppKeyWrapAccount, GFBuffer(QByteArray(32, '\x01')));

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, true);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kLOCKED_OUT);
}

TEST(AppSecureKeyWrapTest, DisabledAndUnwrappedNeverConsultsTheStore) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  FakeSecretStore store;
  // A broken store must not matter when the feature is off.
  store.available = false;
  store.writable = false;

  const auto result =
      ProfileSecureKeyManager::ResolveWrapSecret(file.Path(), &store, false);

  EXPECT_EQ(result.status, AppKeyWrapStatus::kNOT_WRAPPED);
  EXPECT_EQ(file.Read(), key);
}

/**
 * The feature is opt-in: the protection this run reports must be the one its
 * own layers asked for, and nothing else. Asserting kNONE outright would only
 * hold on a machine whose settings happen to be untouched -- a developer who
 * has turned the keychain on is not a bug -- so the expectation is compared
 * against what the deployment marker and the settings actually say. An
 * accidental auto-enable, or a changed default, still fails here: it would be
 * protection in effect with every layer silent.
 */
TEST(AppSecureKeyWrapTest, ProtectionInEffectIsTheOneTheSettingsAskedFor) {
  const auto& session = ProfileSession::Instance();
  const auto& deployment = session.Marker().deployment;
  auto user = session.Settings();

  const auto requested = ProfileLoader::ApplyProfilePortabilityRule(
      ProfileLoader::ResolveAppKeyProtection(
          deployment.value(u"AppKeyProtection"_s),
          deployment.value(u"SecureLevel"_s),
          deployment.value(u"OSSecretStore"_s),
          user.value(u"advanced/app_key_protection"_s),
          user.value(u"advanced/secure_level"_s),
          user.value(u"advanced/os_secret_store"_s)),
      session.Profile().AllowsSystemKeychain());

  const auto in_effect = ProfileLoader::AppKeyProtectionFromApp();
  EXPECT_EQ(in_effect, requested);

  // Only the unprotected case says anything definite about the file: a
  // protection that was asked for can still have been dropped for this run --
  // an unavailable credential store leaves the key exactly as it was -- and
  // that path turns the setting back off, so it is already covered above.
  if (in_effect != AppKeyProtection::kNONE) return;

  // A profile that keeps its secure area in memory has no key file to look at.
  const auto key_path = session.Keys().KeyPath();
  if (key_path.isEmpty()) return;

  auto on_disk = GFBufferFactory::FromFile(key_path);
  ASSERT_TRUE(on_disk.has_value());
  EXPECT_FALSE(AESCryptoHelper::IsEncryptedBuffer(*on_disk));
}

/**
 * The property is what everything else asks for the protection in effect, so a
 * startup that drops the protection has to be able to say so through it.
 */
TEST(AppSecureKeyWrapTest, ProtectionInEffectRoundTripsThroughTheProperty) {
  const auto original = ProfileLoader::AppKeyProtectionFromApp();

  for (const auto p : {AppKeyProtection::kKEYCHAIN, AppKeyProtection::kPIN,
                       AppKeyProtection::kNONE}) {
    ProfileLoader::SetAppKeyProtectionInApp(p);
    EXPECT_EQ(ProfileLoader::AppKeyProtectionFromApp(), p);
  }

  // Global state: everything else in the process reads this one.
  ProfileLoader::SetAppKeyProtectionInApp(original);
  ASSERT_EQ(ProfileLoader::AppKeyProtectionFromApp(), original);
}

// --- reset to default -------------------------------------------------------

// The forgotten-PIN / locked-out escape hatch. It owns only the files under the
// secure directory; the store entry and the protection preference are the
// caller's to clear. Everything the discarded key encrypted becomes unreadable,
// which is exactly why a fresh key with a new identity is the point.

TEST(AppKeyResetTest, RemovesAppKeyAndRotatedFiles) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  const auto dir = QFileInfo(file.Path()).path();

  // A rotated key file of the kind secure level 3 leaves beside app.key.
  const auto rotated_path = dir + "/deadbeefdeadbeef.key";
  ASSERT_TRUE(GFBufferFactory::ToFile(rotated_path, key));
  ASSERT_TRUE(file.Exists());
  ASSERT_TRUE(QFileInfo::exists(rotated_path));

  EXPECT_TRUE(ProfileSecureKeyManager::ResetKeyStorage(dir));

  EXPECT_FALSE(file.Exists());
  EXPECT_FALSE(QFileInfo::exists(rotated_path));
}

TEST(AppKeyResetTest, IsIdempotentWhenNothingToRemove) {
  ScopedKeyFile file{GFBuffer{}};  // no app.key written
  const auto dir = QFileInfo(file.Path()).path();
  ASSERT_FALSE(file.Exists());

  // Nothing to remove counts as success, so a half-finished prior reset
  // retries.
  EXPECT_TRUE(ProfileSecureKeyManager::ResetKeyStorage(dir));
}

TEST(AppKeyResetTest, LeavesNonKeyFilesAlone) {
  const auto key = SampleKey();
  ScopedKeyFile file(key);
  const auto dir = QFileInfo(file.Path()).path();

  // Only *.key files belong to the manager; anything else in the directory
  // stays untouched.
  const auto other = dir + "/notes.txt";
  ASSERT_TRUE(GFBufferFactory::ToFile(other, GFBuffer("keep me")));

  EXPECT_TRUE(ProfileSecureKeyManager::ResetKeyStorage(dir));

  EXPECT_FALSE(file.Exists());
  EXPECT_TRUE(QFileInfo::exists(other));
}

TEST(AppKeyResetTest, ReportsFailureWhenAppKeyCannotBeRemoved) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  // A directory named app.key cannot be removed by QFile::remove, standing in
  // for any app.key whose deletion is refused. The reset must report that
  // rather than let the caller believe the key is gone.
  ASSERT_TRUE(QDir(dir.path()).mkdir("app.key"));

  EXPECT_FALSE(ProfileSecureKeyManager::ResetKeyStorage(dir.path()));
}

// --- live backend -----------------------------------------------------------

/**
 * Exercises whichever backend this platform installed, and only when asked:
 * GF_SECRET_STORE_LIVE_TEST=1 scripts/run_tests.sh -f 'AppSecureKeyWrapTest.*'
 *
 * Opt-in because the boot installs the real backend, and its availability
 * probe writes an entry. A keyring daemon that answers that write with an
 * unlock or create prompt nobody can see blocks the call with no timeout, and
 * with it the whole test run.
 */
TEST(AppSecureKeyWrapTest, InstalledBackendRoundTrip) {
  if (!qEnvironmentVariableIsSet("GF_SECRET_STORE_LIVE_TEST")) {
    GTEST_SKIP() << "set GF_SECRET_STORE_LIVE_TEST=1 to use the real store";
  }

  auto* store = GetSystemSecretStore();
  if (store == nullptr || !store->IsAvailable()) {
    GTEST_SKIP() << "no system credential store on this host";
  }

  const QString account = "gftest-roundtrip";
  auto secret = SecureRandomGenerator::Generate(32);
  ASSERT_TRUE(secret.has_value());

  ASSERT_TRUE(store->Write(account, *secret));

  auto read_back = store->Read(account);
  ASSERT_TRUE(read_back.has_value());
  EXPECT_EQ(*read_back, *secret);

  EXPECT_TRUE(store->Remove(account));
  EXPECT_FALSE(store->Read(account).has_value());
}

#if defined(Q_OS_LINUX) || defined(Q_OS_FREEBSD)

// --- libsecret search order -------------------------------------------------

// Ordering is the entire reason an AppImage can reach the system keychain, and
// nothing else in the suite can observe it: loading needs a real libsecret and
// a real keyring daemon, and CI has neither. Only the pure function is linked
// in, so none of this touches a keyring, a session bus, or the GUI thread.

TEST(LibSecretSearchPathTest, BundledCopyComesFirstInsideAnAppImage) {
  const auto paths = LibSecretSearchPaths("/tmp/.mount_GpgFroAbCdEf", {});

  ASSERT_FALSE(paths.isEmpty());
  EXPECT_EQ(paths.first(), "/tmp/.mount_GpgFroAbCdEf/usr/lib/libsecret-1.so.0");
}

TEST(LibSecretSearchPathTest, AlwaysFallsBackToTheLoaderSearchPath) {
  // A bundle whose own copy is broken must still reach a working host one.
  EXPECT_EQ(LibSecretSearchPaths("/tmp/.mount_GpgFroAbCdEf", {}).last(),
            QLatin1StringView(kLibSecretSoname));
}

TEST(LibSecretSearchPathTest, OutsideAnAppImageOnlyTheLoaderPathIsTried) {
  EXPECT_EQ(LibSecretSearchPaths({}, {}),
            QStringList{QLatin1StringView(kLibSecretSoname)});
}

TEST(LibSecretSearchPathTest, ARelativeAppDirIsIgnored) {
  // Resolved against the working directory it would name any directory at all.
  EXPECT_EQ(LibSecretSearchPaths("usr/../.", {}),
            QStringList{QLatin1StringView(kLibSecretSoname)});
}

TEST(LibSecretSearchPathTest, OverrideIsTriedBeforeAnythingElse) {
  const auto paths =
      LibSecretSearchPaths("/tmp/.mount_GpgFroAbCdEf", "/opt/libsecret.so.0");

  ASSERT_EQ(paths.size(), 3);
  EXPECT_EQ(paths.first(), "/opt/libsecret.so.0");
}

TEST(LibSecretSearchPathTest, NoCandidateIsTriedTwice) {
  // Loading one file twice would report the same loader error twice.
  EXPECT_EQ(
      LibSecretSearchPaths({}, QLatin1StringView(kLibSecretSoname)).size(), 1);
}

#endif

/**
 * @brief Covers why no store is installed, not what an installed one does.
 *
 * These replace the process-global backend, so they are declared after
 * InstalledBackendRoundTrip above, which needs the real one. TearDown leaves a
 * defined empty state rather than the original: the platform backends are
 * compiled into the application target, so a test linked against gf_core has no
 * way to reinstall one.
 */
class SystemSecretStoreReasonTest : public ::testing::Test {
 protected:
  void TearDown() override { RegisterSystemSecretStoreUnavailable({}); }
};

TEST_F(SystemSecretStoreReasonTest, ReasonIsRetrievableWhenNoStoreInstalled) {
  const QString reason =
      "libsecret-1.so.0 could not be loaded: cannot open shared object file";
  RegisterSystemSecretStoreUnavailable(reason);

  EXPECT_EQ(GetSystemSecretStore(), nullptr);
  EXPECT_EQ(SystemSecretStoreUnavailableReason(), reason);
}

TEST_F(SystemSecretStoreReasonTest, InstallingAStoreClearsTheReason) {
  RegisterSystemSecretStoreUnavailable("libsecret-1.so.0 could not be loaded");
  RegisterSystemSecretStore(std::make_unique<FakeSecretStore>());

  // A stale explanation shown next to a working store is worse than none.
  ASSERT_NE(GetSystemSecretStore(), nullptr);
  EXPECT_TRUE(SystemSecretStoreUnavailableReason().isEmpty());
}

TEST_F(SystemSecretStoreReasonTest, PlainNullRegistrationReportsNoReason) {
  RegisterSystemSecretStoreUnavailable("libsecret-1.so.0 could not be loaded");
  RegisterSystemSecretStore(nullptr);

  EXPECT_EQ(GetSystemSecretStore(), nullptr);
  EXPECT_TRUE(SystemSecretStoreUnavailableReason().isEmpty());
}

namespace {

/// A backend that overrides nothing optional, to pin the interface's defaults.
class BareSecretStore final : public SystemSecretStore {
 public:
  [[nodiscard]] auto Name() const -> QString override { return u"bare"_s; }
  [[nodiscard]] auto IsAvailable() -> bool override { return true; }
  auto Read(const QString&) -> GFBufferOrNone override { return {}; }
  auto Write(const QString&, const GFBuffer&) -> bool override { return true; }
  auto Remove(const QString&) -> bool override { return true; }
};

}  // namespace

TEST_F(SystemSecretStoreReasonTest, BackendWithNothingToAddReportsNoLastError) {
  BareSecretStore store;

  // The default keeps backends that get no message from the platform, and the
  // test doubles, from having to implement LastError at all.
  EXPECT_TRUE(store.LastError().isEmpty());
}

TEST_F(SystemSecretStoreReasonTest, BackendWithNothingToUnlockReportsFalse) {
  BareSecretStore store;

  // False, not true: only the Secret Service has a lock to open, and a backend
  // that answers otherwise would send the caller into a pointless second read.
  EXPECT_FALSE(store.Unlock());
}

TEST_F(SystemSecretStoreReasonTest, ReasonFallsBackToTheStoresOwnMessage) {
  auto store = std::make_unique<FakeSecretStore>();
  store->locked = true;
  store->unlockable = false;
  auto* raw = store.get();
  RegisterSystemSecretStore(std::move(store));

  // Nothing yet: the registry's reason is suppressed while a store is
  // installed, and the store has not been asked to do anything.
  EXPECT_TRUE(SystemSecretStoreReason().isEmpty());

  EXPECT_FALSE(raw->Unlock());

  // This is what reaches the reset dialog's detail box.
  EXPECT_EQ(SystemSecretStoreReason(), raw->LastError());
  EXPECT_FALSE(SystemSecretStoreReason().isEmpty());
}

// --- probing the store -----------------------------------------------------

namespace {

/**
 * A store whose read can be scripted to fail, and whose Remove() records its
 * own outcome over the last one, as every real backend does.
 */
class ProbedSecretStore final : public SystemSecretStore {
 public:
  [[nodiscard]] auto Name() const -> QString override { return u"probed"_s; }
  [[nodiscard]] auto IsAvailable() -> bool override {
    return availability.Check(*this).ok;
  }
  [[nodiscard]] auto LastError() const -> QString override {
    return last_error;
  }
  [[nodiscard]] auto Unlock() -> bool override {
    ++unlock_calls;
    if (!unlockable) return false;
    read_status = SecretReadStatus::kOK;
    return true;
  }
  auto Read(const QString& account) -> GFBufferOrNone override {
    return ReadDetailed(account).secret;
  }
  auto ReadDetailed(const QString& account) -> SecretReadResult override {
    if (read_status != SecretReadStatus::kOK) {
      last_error = u"read refused"_s;
      return {read_status, std::nullopt, last_error};
    }
    last_error.clear();
    return {SecretReadStatus::kOK, entries.value(account), {}};
  }
  auto Write(const QString& account, const GFBuffer& secret) -> bool override {
    ++write_calls;
    entries.insert(account, secret);
    last_error.clear();
    if (after_write) std::exchange(after_write, nullptr)();
    return true;
  }
  auto Remove(const QString& account) -> bool override {
    entries.remove(account);
    last_error.clear();
    return true;
  }

  /// Runs once, inside the next Write(): another process at that moment.
  std::function<void()> after_write;
  SecretStoreAvailability availability;
  QMap<QString, GFBuffer> entries;
  SecretReadStatus read_status = SecretReadStatus::kOK;
  bool unlockable = false;
  int unlock_calls = 0;
  int write_calls = 0;
  QString last_error;
};

}  // namespace

/**
 * The reason a probe failed is the failing step's own. Asked of the store
 * afterwards it was always empty: the probe removes its entry on the way out,
 * and that call records over whatever the read said.
 */
TEST(SecretStoreProbeTest, TheReasonSurvivesTheCleanup) {
  ProbedSecretStore store;
  store.read_status = SecretReadStatus::kLOCKED;

  const auto probe = ProbeSystemSecretStoreDetailed(store);

  EXPECT_FALSE(probe.ok);
  EXPECT_EQ(probe.status, SecretReadStatus::kLOCKED);
  EXPECT_EQ(probe.detail, u"read refused"_s);
  EXPECT_TRUE(store.LastError().isEmpty());
  EXPECT_TRUE(store.entries.isEmpty());
}

/**
 * Every window and profile of one build probes the same service. A probe that
 * runs between another's write and its read-back must not make that one
 * fail: a failed read-back is definite, and keeps the store off for the
 * whole session.
 */
TEST(SecretStoreProbeTest, TwoProbesAtOnceDoNotFailEachOther) {
  ProbedSecretStore store;
  SecretProbeResult inner{};
  store.after_write = [&]() { inner = ProbeSystemSecretStoreDetailed(store); };

  const auto outer = ProbeSystemSecretStoreDetailed(store);

  EXPECT_TRUE(inner.ok) << inner.detail.toStdString();
  EXPECT_TRUE(outer.ok) << outer.detail.toStdString();
  EXPECT_EQ(store.write_calls, 2);
  EXPECT_TRUE(store.entries.isEmpty()) << "each probe removes its own entry";
}

/**
 * A store that was only locked is not unavailable for the rest of the
 * process: the answer is not kept, and the next question probes again.
 */
TEST(SecretStoreProbeTest, ALockedStoreIsAskedAgainLater) {
  ProbedSecretStore store;
  store.read_status = SecretReadStatus::kLOCKED;

  EXPECT_FALSE(store.IsAvailable());
  EXPECT_EQ(store.unlock_calls, 1);

  store.read_status = SecretReadStatus::kOK;
  EXPECT_TRUE(store.IsAvailable());

  // A success is definite and kept: nothing is written again.
  const auto writes = store.write_calls;
  EXPECT_TRUE(store.IsAvailable());
  EXPECT_EQ(store.write_calls, writes);
}

/**
 * A store that may be locked is given one unlock before it is called
 * unavailable.
 */
TEST(SecretStoreProbeTest, ALockedStoreIsUnlockedOnce) {
  ProbedSecretStore store;
  store.read_status = SecretReadStatus::kLOCKED;
  store.unlockable = true;

  EXPECT_TRUE(store.IsAvailable());
  EXPECT_EQ(store.unlock_calls, 1);
}

/**
 * A store that answered, and answered wrong, is definitely broken: that is
 * kept, and not re-probed on every question.
 */
TEST(SecretStoreProbeTest, ABrokenStoreIsNotProbedAgain) {
  ProbedSecretStore store;
  store.read_status = SecretReadStatus::kCORRUPT;

  EXPECT_FALSE(store.IsAvailable());
  const auto writes = store.write_calls;
  EXPECT_FALSE(store.IsAvailable());
  EXPECT_EQ(store.write_calls, writes);
  EXPECT_EQ(store.unlock_calls, 0);
}

/**
 * A fresh profile has no key and no data, so minting a key costs nothing.
 */
TEST(ProfileKeyOrphanGuardTest, EmptyProfileIsNotAtRisk) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  FsProfileAccessor accessor(dir.path(), {});

  EXPECT_FALSE(ProfileSecureKeyManager::WouldOrphanSealedData(accessor));
}

/**
 * The restored-without-the-key case: sealed objects remain but app.key is gone,
 * so loading would silently mint a key none of them can be opened with.
 */
TEST(ProfileKeyOrphanGuardTest, SealedObjectsWithoutKeyAreAtRisk) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  FsProfileAccessor accessor(dir.path(), {});

  ASSERT_TRUE(accessor.Ensure(ProfileArea::kDataObjects));
  ASSERT_TRUE(accessor.Write(ProfileArea::kDataObjects, QString(64, 'a'),
                             GFBuffer(QByteArray(64, '\x01'))));

  EXPECT_TRUE(ProfileSecureKeyManager::WouldOrphanSealedData(accessor));
}

/**
 * With the key file present there is nothing to guard against, whatever the
 * data objects hold.
 */
TEST(ProfileKeyOrphanGuardTest, PresentKeyIsNeverAtRisk) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  FsProfileAccessor accessor(dir.path(), {});

  ASSERT_TRUE(accessor.Ensure(ProfileArea::kDataObjects));
  ASSERT_TRUE(accessor.Ensure(ProfileArea::kSecure));
  ASSERT_TRUE(accessor.Write(ProfileArea::kDataObjects, QString(64, 'a'),
                             GFBuffer(QByteArray(64, '\x01'))));
  ASSERT_TRUE(accessor.Write(ProfileArea::kSecure, u"app.key"_s, SampleKey()));

  EXPECT_FALSE(ProfileSecureKeyManager::WouldOrphanSealedData(accessor));
}

/**
 * Only names DataObjectOperator writes count: its GC state file or a stray
 * file must not hold a fresh profile hostage behind a reset prompt.
 */
TEST(ProfileKeyOrphanGuardTest, ForeignFilesAreNotSealedObjects) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  FsProfileAccessor accessor(dir.path(), {});

  ASSERT_TRUE(accessor.Ensure(ProfileArea::kDataObjects));
  ASSERT_TRUE(accessor.Write(ProfileArea::kDataObjects, u"gc_state.json"_s,
                             GFBuffer(QByteArray("{}"))));
  ASSERT_TRUE(accessor.Write(ProfileArea::kDataObjects, QString(63, 'a'),
                             GFBuffer(QByteArray(64, '\x01'))));

  EXPECT_FALSE(ProfileSecureKeyManager::WouldOrphanSealedData(accessor));
}

// --- a sealed key is never taken as it stands
// ---------------------------------

namespace {

/// Answers the PIN prompt from a script; everything else is a refusal.
class ScriptedPinDelegate final : public ProfileLoaderDelegate {
 public:
  explicit ScriptedPinDelegate(QList<AppKeyPinAnswer> answers)
      : answers_(std::move(answers)) {}

  auto AskPackagePassphrase(const QString&, bool)
      -> std::optional<GFBuffer> override {
    return std::nullopt;
  }

  auto AskAppKeyPin(const AppKeyPinRequest& request)
      -> AppKeyPinAnswer override {
    failures_seen.append(request.failures);
    // Running off the end of the script quits, so a loop that never ends fails
    // the test rather than hanging it.
    if (answers_.isEmpty()) return {};
    return answers_.takeFirst();
  }

  auto ConfirmForceUnlock(const ProfileLockResult&) -> bool override {
    return false;
  }

  auto ConfirmKeyReset(ProfileKeyResetReason) -> bool override { return false; }

  void Report(const ProfileLoadError&) override {}

  void Note(ProfileLoadNotice, const QString&) override {}

  QList<int> failures_seen;

 private:
  QList<AppKeyPinAnswer> answers_;
};

auto UsePin(const QByteArray& pin) -> AppKeyPinAnswer {
  return {AppKeyPinAnswer::Action::kUsePin, GFBuffer(pin)};
}

}  // namespace

/**
 * With no secret at all, a sealed key file is not a key. It used to be handed
 * back as it stood, so a declined reset (which answered with an empty PIN)
 * opened the profile with the ciphertext as its root key.
 */
TEST(AppKeySealedPassThroughTest, NoSecretNeverOpensASealedKey) {
  const auto key = SampleKey();
  const GFBuffer wrap(QByteArray(32, '\x11'));

  auto sealed = ProfileSecureKeyManager::SealKey({}, wrap, key);
  ASSERT_TRUE(sealed.has_value());
  ASSERT_TRUE(AESCryptoHelper::IsEncryptedBuffer(*sealed));

  EXPECT_FALSE(ProfileSecureKeyManager::UnsealKey({}, {}, *sealed));

  // A key stored in the clear still opens with nothing.
  auto plain = ProfileSecureKeyManager::UnsealKey({}, {}, key);
  ASSERT_TRUE(plain.has_value());
  EXPECT_EQ(*plain, key);
}

/**
 * The same refusal one level up: loading a sealed key file with no secret
 * fails to decrypt rather than registering the ciphertext as the root key.
 */
TEST(AppKeySealedPassThroughTest, LoadingASealedKeyWithoutItsSecretFails) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  auto accessor =
      QSharedPointer<FsProfileAccessor>::create(dir.path(), QString{});
  ASSERT_TRUE(accessor->Ensure(ProfileArea::kSecure));

  auto sealed = ProfileSecureKeyManager::SealKey(
      {}, GFBuffer(QByteArray(32, '\x22')), SampleKey());
  ASSERT_TRUE(sealed.has_value());
  ASSERT_TRUE(accessor->Write(ProfileArea::kSecure, u"app.key"_s, *sealed));

  ProfileSecureKeyManager keys(accessor);
  EXPECT_EQ(keys.Load({}, {}, false).status,
            ProfileKeyLoadStatus::kDECRYPT_FAILED);
}

/**
 * A change of protection handed a key that is still sealed must refuse, and
 * leave the file alone: sealing the ciphertext over app.key is how a declined
 * reset followed by "Change PIN" lost the real key for good.
 */
TEST(AppKeySealedPassThroughTest, ASealedKeyIsNeverResealed) {
  const auto key = SampleKey();
  const GFBuffer pin("first-pin");
  auto sealed = ProfileSecureKeyManager::SealKey(pin, {}, key);
  ASSERT_TRUE(sealed.has_value());

  ScopedKeyFile file(*sealed);
  FakeSecretStore store;

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(file.Path()), &store, *sealed, AppKeyProtection::kPIN,
      AppKeyProtection::kPIN, GFBuffer("second-pin"));

  EXPECT_EQ(result.status, AppKeyProtectionStatus::kSEAL_FAILED);
  EXPECT_EQ(file.Read(), *sealed);

  auto still = ProfileSecureKeyManager::UnsealKey(pin, {}, file.Read());
  ASSERT_TRUE(still.has_value());
  EXPECT_EQ(*still, key);
}

/**
 * Backing out of a reset asks again, and neither that nor an empty PIN ever
 * opens the key: only the right PIN does. A declined reset is not counted as a
 * wrong PIN, so the reset option the count revealed stays where it was.
 */
TEST(AppKeySealedPassThroughTest, OnlyTheRightPinUnlocks) {
  const GFBuffer pin("the-right-pin");
  auto sealed = ProfileSecureKeyManager::SealKey(pin, {}, SampleKey());
  ASSERT_TRUE(sealed.has_value());

  ScriptedPinDelegate delegate({
      {AppKeyPinAnswer::Action::kRetry, {}},
      UsePin({}),
      UsePin("the-wrong-pin"),
      {AppKeyPinAnswer::Action::kRetry, {}},
      UsePin("the-right-pin"),
  });

  AppKeyPinRequest request;
  GFBuffer opened_with;
  EXPECT_EQ(ProfileLoader::AskPinUntilUnsealed(delegate, request, *sealed,
                                               opened_with),
            ProfileLoader::PinUnlockOutcome::kOPENED);
  EXPECT_EQ(opened_with, pin);
  EXPECT_EQ(request.failures, 2);
  EXPECT_EQ(delegate.failures_seen, (QList<int>{0, 0, 1, 2, 2}));
}

/**
 * A run of declined resets and empty answers never gets in: the prompt keeps
 * coming back until the user quits.
 */
TEST(AppKeySealedPassThroughTest, DeclinedResetsAndEmptyPinsNeverUnlock) {
  auto sealed =
      ProfileSecureKeyManager::SealKey(GFBuffer("a-pin"), {}, SampleKey());
  ASSERT_TRUE(sealed.has_value());

  ScriptedPinDelegate delegate({
      {AppKeyPinAnswer::Action::kRetry, {}},
      UsePin({}),
      {AppKeyPinAnswer::Action::kRetry, {}},
      UsePin({}),
  });

  AppKeyPinRequest request;
  GFBuffer opened_with;
  EXPECT_EQ(ProfileLoader::AskPinUntilUnsealed(delegate, request, *sealed,
                                               opened_with),
            ProfileLoader::PinUnlockOutcome::kQUIT);
  EXPECT_TRUE(opened_with.Empty());
}

TEST(AppKeySealedPassThroughTest, AConfirmedResetEndsThePrompt) {
  auto sealed =
      ProfileSecureKeyManager::SealKey(GFBuffer("a-pin"), {}, SampleKey());
  ASSERT_TRUE(sealed.has_value());

  ScriptedPinDelegate delegate({{AppKeyPinAnswer::Action::kResetKey, {}}});
  AppKeyPinRequest request;
  GFBuffer opened_with;
  EXPECT_EQ(ProfileLoader::AskPinUntilUnsealed(delegate, request, *sealed,
                                               opened_with),
            ProfileLoader::PinUnlockOutcome::kRESET);
}

// --- every rotated key stays readable
// -----------------------------------------

/**
 * A session that does not rotate still reads what a rotating one wrote. It
 * used to list no rotated key at all, so lowering the security level, or
 * opening a profile from a package (which never rotates), left every object a
 * rotated key had sealed without its key, and the collector deleted them.
 */
TEST(AppSecureKeyRotationTest, RotatedKeysAreReadableWithoutRotating) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  auto accessor =
      QSharedPointer<FsProfileAccessor>::create(dir.path(), QString{});
  ASSERT_TRUE(accessor->Ensure(ProfileArea::kSecure));

  GFBuffer rotated_id;
  {
    ProfileSecureKeyManager rotating(accessor);
    ASSERT_TRUE(rotating.Load({}, {}, true).Ok());
    rotated_id = rotating.ActiveKeyId();
    ASSERT_NE(rotated_id,
              ProfileSecureKeyManager::CalculateKeyId({}, rotating.RootKey()));
  }

  ProfileSecureKeyManager single(accessor);
  ASSERT_TRUE(single.Load({}, {}, false).Ok());
  EXPECT_EQ(single.Mode(), ProfileKeyMode::kSINGLE);
  EXPECT_FALSE(single.KeyById(rotated_id).Empty());

  // Reading only: new objects still go under the root key.
  EXPECT_EQ(single.ActiveKeyId(),
            ProfileSecureKeyManager::CalculateKeyId({}, single.RootKey()));
}

namespace {

/// A profile folder whose secure area takes app.key and refuses every other
/// key file, as a full or read-only disk would at the start of a week.
class RotatedKeyRefusingAccessor final : public FsProfileAccessor {
 public:
  using FsProfileAccessor::FsProfileAccessor;

  auto Write(ProfileArea area, const QString& name, const GFBuffer& value)
      -> bool override {
    if (area == ProfileArea::kSecure && name.endsWith(u".key"_s) &&
        name != QLatin1StringView(kProfileRootKeyName)) {
      return false;
    }
    return FsProfileAccessor::Write(area, name, value);
  }
};

}  // namespace

/**
 * A rotated key whose file could not be written is not made active: the next
 * period finds rotated keys by their files alone, so whatever this session
 * wrote under it would lose its key then.
 */
TEST(AppSecureKeyRotationTest, ARotatedKeyWithNoFileIsNotMadeActive) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  auto accessor =
      QSharedPointer<RotatedKeyRefusingAccessor>::create(dir.path(), QString{});
  ASSERT_TRUE(accessor->Ensure(ProfileArea::kSecure));

  ProfileSecureKeyManager keys(accessor);
  ASSERT_TRUE(keys.Load({}, {}, true).Ok());
  EXPECT_EQ(keys.ActiveKeyId(),
            ProfileSecureKeyManager::CalculateKeyId({}, keys.RootKey()));
  EXPECT_EQ(accessor->List(ProfileArea::kSecure, u"*.key"_s),
            QStringList{QString::fromLatin1(kProfileRootKeyName)});
}

/**
 * Nor is one whose file is there but does not open to it. The file is left as
 * it is, and the key still opens what this period wrote before.
 */
TEST(AppSecureKeyRotationTest, ARotatedKeyWhoseFileDoesNotOpenIsNotMadeActive) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  auto accessor =
      QSharedPointer<FsProfileAccessor>::create(dir.path(), QString{});
  ASSERT_TRUE(accessor->Ensure(ProfileArea::kSecure));

  GFBuffer rotated_id;
  {
    ProfileSecureKeyManager rotating(accessor);
    ASSERT_TRUE(rotating.Load({}, {}, true).Ok());
    rotated_id = rotating.ActiveKeyId();
  }
  const auto name =
      rotated_id.ConvertToQByteArray().toHex().left(16) + u".key"_s;
  const GFBuffer damaged(QByteArray("not the key"));
  ASSERT_TRUE(accessor->Write(ProfileArea::kSecure, name, damaged));

  ProfileSecureKeyManager keys(accessor);
  ASSERT_TRUE(keys.Load({}, {}, true).Ok());
  EXPECT_EQ(keys.ActiveKeyId(),
            ProfileSecureKeyManager::CalculateKeyId({}, keys.RootKey()));
  EXPECT_FALSE(keys.KeyById(rotated_id).Empty());

  auto stored = accessor->Read(ProfileArea::kSecure, name);
  ASSERT_TRUE(stored.has_value());
  EXPECT_EQ(*stored, damaged);
}

/**
 * A rotated key file that does not open costs nothing but itself.
 */
TEST(AppSecureKeyRotationTest, AForeignKeyFileDoesNotStopTheLoad) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  auto accessor =
      QSharedPointer<FsProfileAccessor>::create(dir.path(), QString{});
  ASSERT_TRUE(accessor->Ensure(ProfileArea::kSecure));
  ASSERT_TRUE(accessor->Write(ProfileArea::kSecure, u"0011223344556677.key"_s,
                              GFBuffer(QByteArray("not a key"))));

  ProfileSecureKeyManager keys(accessor);
  EXPECT_TRUE(keys.Load({}, {}, false).Ok());
}

// --- legacy PIN-derived ids are re-filed
// ---------------------------------------

/**
 * Objects a pre-split profile filed under the PIN-derived ID are moved to the
 * stable ID while the PIN is known, so a later change of PIN, or of the
 * protection, no longer strands them. The rest of the object is untouched.
 */
TEST(AppSecureKeyIdCompatTest, LegacyObjectsAreRefiledUnderTheStableId) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  auto accessor =
      QSharedPointer<FsProfileAccessor>::create(dir.path(), QString{});
  ASSERT_TRUE(accessor->Ensure(ProfileArea::kSecure));
  ASSERT_TRUE(accessor->Ensure(ProfileArea::kDataObjects));

  const GFBuffer pin("legacy-pin");
  const auto key = SampleKey();
  auto sealed = ProfileSecureKeyManager::SealKey(pin, {}, key);
  ASSERT_TRUE(sealed.has_value());
  ASSERT_TRUE(accessor->Write(ProfileArea::kSecure, u"app.key"_s, *sealed));

  const auto alias = ProfileSecureKeyManager::CalculateKeyId(pin, key);
  const auto stable = ProfileSecureKeyManager::CalculateKeyId({}, key);
  const GFBuffer body(QByteArray("sealed object body"));

  GFBuffer legacy;
  legacy.Combine({alias, body});
  GFBuffer current;
  current.Combine({stable, body});
  GFBuffer foreign;
  foreign.Combine({GFBuffer(QByteArray(32, '\x07')), body});

  const auto legacy_name = QString(64, 'a');
  const auto current_name = QString(64, 'b');
  const auto foreign_name = QString(64, 'c');
  ASSERT_TRUE(accessor->Write(ProfileArea::kDataObjects, legacy_name, legacy));
  ASSERT_TRUE(
      accessor->Write(ProfileArea::kDataObjects, current_name, current));
  ASSERT_TRUE(
      accessor->Write(ProfileArea::kDataObjects, foreign_name, foreign));

  ProfileSecureKeyManager keys(accessor);
  ASSERT_TRUE(keys.Load(pin, {}, false).Ok());
  EXPECT_EQ(keys.RefileLegacyObjects(), 1);

  EXPECT_EQ(*accessor->Read(ProfileArea::kDataObjects, legacy_name), current);
  EXPECT_EQ(*accessor->Read(ProfileArea::kDataObjects, current_name), current);
  EXPECT_EQ(*accessor->Read(ProfileArea::kDataObjects, foreign_name), foreign);

  // Idempotent: nothing is left under the alias.
  EXPECT_EQ(keys.RefileLegacyObjects(), 0);
}

/**
 * Without a PIN there is no alias, and nothing is rewritten.
 */
TEST(AppSecureKeyIdCompatTest, NoPinMeansNothingToRefile) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  auto accessor =
      QSharedPointer<FsProfileAccessor>::create(dir.path(), QString{});
  ASSERT_TRUE(accessor->Ensure(ProfileArea::kSecure));
  ASSERT_TRUE(accessor->Write(ProfileArea::kSecure, u"app.key"_s, SampleKey()));

  ProfileSecureKeyManager keys(accessor);
  ASSERT_TRUE(keys.Load({}, {}, false).Ok());
  EXPECT_EQ(keys.RefileLegacyObjects(), 0);
}

// --- a key in the clear is ours only if it opens something
// --------------------

/**
 * A key file found in the clear where a PIN or the keychain was asked for is
 * adopted only when the stored objects were sealed with it, directly or
 * through a rotated key it opens. Anything else was put there by somebody
 * else, and sealing it would make it ours.
 */
TEST(AppKeyPlaintextAdoptionTest, OnlyTheProfilesOwnKeyIsAdopted) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  FsProfileAccessor accessor(dir.path(), {});
  ASSERT_TRUE(accessor.Ensure(ProfileArea::kSecure));
  ASSERT_TRUE(accessor.Ensure(ProfileArea::kDataObjects));

  const auto ours = SampleKey();
  const GFBuffer theirs(QByteArray(256, '\x33'));

  // Nothing stored yet: nothing to go by, and a fresh profile must open.
  EXPECT_TRUE(ProfileSecureKeyManager::KeyOpensStoredObjects(accessor, theirs));

  GFBuffer object;
  object.Combine({ProfileSecureKeyManager::CalculateKeyId({}, ours),
                  GFBuffer(QByteArray("sealed"))});
  ASSERT_TRUE(
      accessor.Write(ProfileArea::kDataObjects, QString(64, 'a'), object));

  EXPECT_TRUE(ProfileSecureKeyManager::KeyOpensStoredObjects(accessor, ours));
  EXPECT_FALSE(
      ProfileSecureKeyManager::KeyOpensStoredObjects(accessor, theirs));
}

TEST(AppKeyPlaintextAdoptionTest, ARotatedKeyCountsAsTheProfilesOwn) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  FsProfileAccessor accessor(dir.path(), {});
  ASSERT_TRUE(accessor.Ensure(ProfileArea::kSecure));
  ASSERT_TRUE(accessor.Ensure(ProfileArea::kDataObjects));

  const auto ours = SampleKey();
  const auto rotated = ProfileSecureKeyManager::DeriveRotatedKey(ours, 7);
  auto sealed_rotated = GFBufferFactory::EncryptLite(ours, rotated);
  ASSERT_TRUE(sealed_rotated.has_value());
  ASSERT_TRUE(accessor.Write(ProfileArea::kSecure, u"0011223344556677.key"_s,
                             *sealed_rotated));

  GFBuffer object;
  object.Combine({ProfileSecureKeyManager::CalculateKeyId({}, rotated),
                  GFBuffer(QByteArray("sealed"))});
  ASSERT_TRUE(
      accessor.Write(ProfileArea::kDataObjects, QString(64, 'b'), object));

  EXPECT_TRUE(ProfileSecureKeyManager::KeyOpensStoredObjects(accessor, ours));
  EXPECT_FALSE(ProfileSecureKeyManager::KeyOpensStoredObjects(
      accessor, GFBuffer(QByteArray(256, '\x44'))));
}

// --- an account that could not be derived is no account ----------------------

/**
 * Every store would file an entry under the empty name, shared by every
 * profile whose account failed to derive. A sealed key waits for a retry; a
 * request to seal one is refused and the file left alone.
 */
TEST(AppKeyEmptyAccountTest, AnEmptyAccountNeverReachesTheStore) {
  const auto key = SampleKey();
  FakeSecretStore store;

  ScopedKeyFile plain(key);
  const auto change = ProfileSecureKeyManager::ChangeProtection(
      AppKeySinkForFile(plain.Path()), &store, key, AppKeyProtection::kNONE,
      AppKeyProtection::kKEYCHAIN, {}, QString{});
  EXPECT_EQ(change.status, AppKeyProtectionStatus::kSTORE_UNAVAILABLE);
  EXPECT_EQ(plain.Read(), key);
  EXPECT_TRUE(store.entries.isEmpty());

  auto sealed = ProfileSecureKeyManager::SealKey(
      {}, GFBuffer(QByteArray(32, '\x55')), key);
  ASSERT_TRUE(sealed.has_value());
  ScopedKeyFile wrapped(*sealed);
  const auto resolved = ProfileSecureKeyManager::ResolveWrapSecret(
      wrapped.Path(), &store, true, QString{});
  EXPECT_EQ(resolved.status, AppKeyWrapStatus::kSTORE_LOCKED);
  EXPECT_EQ(store.read_calls, 0);
}

}  // namespace GpgFrontend::Test
