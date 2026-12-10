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

#include <array>
#include <atomic>
#include <chrono>
#include <optional>
#include <thread>

#include "GpgCoreTest.h"
#include "core/GFConstants.h"
#include "core/GpgCoreEngineTest.h"
#include "core/function/gpg/GpgAdvancedOperator.h"
#include "core/function/gpg/GpgAutomatonHandler.h"
#include "core/function/gpg/GpgCommandExecutor.h"
#include "core/function/gpg/GpgContext.h"
#include "core/function/gpg/GpgSmartCardManager.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/UserIdOperation.h"
#include "core/model/GpgImportInformation.h"
#include "core/model/GpgSubKey.h"
#include "core/module/ModuleManager.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunner.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"

static const char* test_private_key_data = R"(
-----BEGIN PGP PRIVATE KEY BLOCK-----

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
=OHnq
-----END PGP PRIVATE KEY BLOCK-----
)";

// Protected with the suite's passphrase ("abcdefg"): an Ed25519 certify-only
// primary, a Curve25519 encryption subkey, an Ed25519 signing subkey, and two
// user IDs. Every change to it needs the primary's passphrase.
static const char* test_protected_private_key_data = R"(
-----BEGIN PGP PRIVATE KEY BLOCK-----

lIYEaxmnwRYJKwYBBAHaRw8BAQdAWKWqz6I/5DwTr8nCyQFeiJSqHpgPRcQt4rFj
XX76TCj+BwMCTZooYUKqPBz/KQorGsBmxxMGPV3ISngv+qb/ohR3+tN2h5zgC4Jp
OORp/gWQ4TQzUBTzes4Sr2JYq4jlPZLwOrGEkDGD6b2E7vD3aWhperQrRWRpdCBQ
cm90ZWN0ZWQgPGVkaXQtcHJvdGVjdGVkQGV4YW1wbGUub3JnPoiQBBMWCgA4FiEE
xwTvupQIV6hmExa/ZUp53mHSqDwFAmsZp8ECGwEFCwkIBwIGFQoJCAsCBBYCAwEC
HgECF4AACgkQZUp53mHSqDyswgEA+zrwNQKzArwMhi/QrC+TOQJpcsCxzvGrk5OB
EGAKPPgA/jGGlV3ma8kderHGXXVHVTzgdXjZlmnEixYEA+Do37cCtC9FZGl0IFBy
b3RlY3RlZCBTZWNvbmQgPGVkaXQtc2Vjb25kQGV4YW1wbGUub3JnPoiQBBMWCgA4
FiEExwTvupQIV6hmExa/ZUp53mHSqDwFAmsZp8gCGwEFCwkIBwIGFQoJCAsCBBYC
AwECHgECF4AACgkQZUp53mHSqDwl4AEA5+KFhDmgrJYdutQLrbUQKHtUTCO71toQ
U11359ugOZcBAOfugAfzUIqV5KbixMJCF03iszoP+TgRdMuBOK5xp+gBnIsEaxmn
wxIKKwYBBAGXVQEFAQEHQJCKvTSMYUYC5KGmzsJRbVbwrkNmK4DKO1AuOl/ib8Ag
AwEIB/4HAwLUFDcil+/aLv80l5DYKVchwXt1NUFHsmHoj47P7gSiltygEUl611mt
yA7/I1CnmHN+wmvtiPmgfxivAFMWxnwG4MyaPYgk0lL7kWjVZ71HiHgEGBYKACAW
IQTHBO+6lAhXqGYTFr9lSnneYdKoPAUCaxmnwwIbDAAKCRBlSnneYdKoPDHfAQD5
S2VIuyCar6EKcpconaCZeWCM6F+mepCGx6lnIrU5MgD9FXIi7LvQ86WIZv9JewHy
Ilh+HcQZypGI471sHZCM1wichgRrGafFFgkrBgEEAdpHDwEBB0AkfA5KtsjkcCHi
I5dICpDc8L+IMjxE18ZOVUq952mlCv4HAwJv2See+NnIAf/NYcOmtqi7r8Y78FP5
zu/aPwtPOYrcFMkHTTAQT+o7TEZWJ0J09PMVyNgCwxD3hWEpBw0cnRjdV2HTu2FB
VTyCbCno4u5YiO8EGBYKACAWIQTHBO+6lAhXqGYTFr9lSnneYdKoPAUCaxmnxQIb
AgCBCRBlSnneYdKoPHYgBBkWCgAdFiEE0pT4bhbj/lgDMNflZPckQPedrLoFAmsZ
p8UACgkQZPckQPedrLqMfgEA2lW2Jd6YXY73oIMt+Gi7LWj4HvW09hHaOP/uZHHa
PnwBAKjxBQtjFJyTDlndsZXFZwWvHOTGKNZ9mrkkYmC+wsIMoEAA/3HtTNkzBVYZ
retpgyDvdTX9sleVuBRtYC+VSI0e9/8eAQDWEDM1FPpEwV2IzovD2JlHonksAtWS
VSpCP+M82CaLAg==
=3Kj0
-----END PGP PRIVATE KEY BLOCK-----
)";

namespace GpgFrontend::Test {

TEST_F(GpgCoreTest, CoreDeleteSubkeyTestA) {
  auto info =
      KeyImportExportOperation::GetInstance(kGpgFrontendDefaultChannel)
          .ImportKey(GFBuffer(QString::fromLatin1(test_private_key_data)));

  ASSERT_EQ(info->not_imported, 0);
  ASSERT_EQ(info->imported, 1);

  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  auto s_key = key->SubKeys();

  ASSERT_EQ(s_key.size(), 5);
  ASSERT_EQ(s_key[2].ID(), "2D1F9FC59B568A8C");

  ASSERT_OP_WITHIN(KeyManagementOperation::GetInstance(kGpgChannelForUnitTest)
                       .DeleteSubkey(key, 2),
                   3000);

  GpgKeyRepository::GetInstance(kGpgChannelForUnitTest).FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  s_key = key->SubKeys();

  ASSERT_EQ(s_key.size(), 4);
  ASSERT_EQ(s_key[2].ID(), "CE038203C4D03C3D");

  KeyManagementOperation::GetInstance(kGpgChannelForUnitTest).DeleteKey(key);
}

// A subkey's ID names that subkey whether the cache has listed its key yet or
// not. On a miss it used to name the key pair, so the same ID was another kind
// of recipient before the next refresh than after it.
TEST_F(GpgCoreTest, CoreSubkeyIdIsTheSubkeyOnACacheMissTest) {
  constexpr auto kSubkeyId = "2D1F9FC59B568A8C";
  auto& keys = GpgKeyRepository::GetInstance(kGpgChannelForUnitTest);
  auto& repo = AbstractKeyRepository::GetInstance(kGpgChannelForUnitTest);
  keys.FlushKeyCache();
  ASSERT_EQ(keys.GetKeyPtr("822D7E13F5B85D7D", false), nullptr);

  // Imported behind the cache's back, as another program would.
  const auto key_file = CreateTempFileAndWriteData(
      GFBuffer(QString::fromLatin1(test_private_key_data)));
  const auto [exit_code, out, err] =
      GpgCommandExecutor::GetInstance(kGpgChannelForUnitTest)
          .GpgExecuteSync({{}, {"--batch", "--import", key_file}});
  ASSERT_EQ(exit_code, 0) << err.toStdString();

  const auto cold = repo.GetKey(kSubkeyId);
  ASSERT_TRUE(cold != nullptr);
  EXPECT_EQ(cold->KeyType(), GpgAbstractKeyType::kGPG_SUBKEY);
  EXPECT_EQ(cold->ID(), kSubkeyId);

  repo.FlushCache();
  const auto warm = repo.GetKey(kSubkeyId);
  ASSERT_TRUE(warm != nullptr);
  EXPECT_EQ(warm->KeyType(), GpgAbstractKeyType::kGPG_SUBKEY);
  EXPECT_EQ(warm->ID(), kSubkeyId);

  // The key pair's own ID still names the key pair.
  const auto pair = repo.GetKey("822D7E13F5B85D7D");
  ASSERT_TRUE(pair != nullptr);
  EXPECT_EQ(pair->KeyType(), GpgAbstractKeyType::kGPG_KEY);

  KeyManagementOperation::GetInstance(kGpgChannelForUnitTest).DeleteKey(pair);
  keys.FlushKeyCache();
}

TEST_F(GpgCoreTest, CoreSetOwnerTrustA) {
  auto info = KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_private_key_data)));

  ASSERT_EQ(info->not_imported, 0);
  ASSERT_EQ(info->imported, 1);

  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  ASSERT_OP_WITHIN(
      KeyManagementOperation::GetInstance().SetOwnerTrustLevel(key, 1), 3000);

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  // why?
  ASSERT_EQ(key->OwnerTrustLevel(), 0);

  ASSERT_OP_WITHIN(
      KeyManagementOperation::GetInstance().SetOwnerTrustLevel(key, 2), 3000);

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  ASSERT_EQ(key->OwnerTrustLevel(), 2);

  ASSERT_OP_WITHIN(
      KeyManagementOperation::GetInstance().SetOwnerTrustLevel(key, 3), 3000);

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  ASSERT_EQ(key->OwnerTrustLevel(), 3);

  ASSERT_OP_WITHIN(
      KeyManagementOperation::GetInstance().SetOwnerTrustLevel(key, 4), 3000);

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  ASSERT_EQ(key->OwnerTrustLevel(), 4);

  ASSERT_OP_WITHIN(
      KeyManagementOperation::GetInstance().SetOwnerTrustLevel(key, 5), 3000);

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key->IsGood());

  ASSERT_EQ(key->OwnerTrustLevel(), 5);

  ASSERT_OP_FALSE_WITHIN(
      KeyManagementOperation::GetInstance().SetOwnerTrustLevel(key, 0), 3000);

  ASSERT_OP_FALSE_WITHIN(
      KeyManagementOperation::GetInstance().SetOwnerTrustLevel(key, -1), 3000);
  ASSERT_OP_FALSE_WITHIN(
      KeyManagementOperation::GetInstance().SetOwnerTrustLevel(key, 6), 3000);

  KeyManagementOperation::GetInstance().DeleteKey(key);
}

TEST_F(GpgCoreTest, CoreRevokeSubkeyTestA) {
  auto info = KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_private_key_data)));

  ASSERT_EQ(info->not_imported, 0);
  ASSERT_EQ(info->imported, 1);

  // Core ops don't refresh the repository cache (the app does that via UI
  // signals), so an earlier test that deleted this key can leave a stale entry
  // behind. Flush after import to read the freshly imported keyring state
  // regardless of test ordering.
  GpgKeyRepository::GetInstance().FlushKeyCache();
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  auto s_key = key->SubKeys();

  ASSERT_EQ(s_key.size(), 5);
  ASSERT_EQ(s_key[2].ID(), "2D1F9FC59B568A8C");

  ASSERT_OP_WITHIN(KeyManagementOperation::GetInstance().RevokeSubkey(
                       key, 2, 2, QString("H\nE\nLL\nO\n\n")),
                   3000);

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  s_key = key->SubKeys();

  ASSERT_EQ(s_key.size(), 5);
  ASSERT_EQ(s_key[2].ID(), "2D1F9FC59B568A8C");

  ASSERT_TRUE(s_key[2].IsRevoked());

  KeyManagementOperation::GetInstance().DeleteKey(key);
}

// Verifies a timed-out key-edit interaction does not block later edits on the
// same channel -- the regression guard for the CI cascade where a stuck edit's
// keyring lock blocked every subsequent edit.
//
// The handler keeps gpg busy past the watchdog deadline; the watchdog cancels
// the interaction (tearing down its disposable context and the gpg child, which
// frees the lock), then a real edit op run afterwards must succeed.
//
// NB: a sleeping handler is always cancellable, so this exercises the clean
// cancel path, not the un-cancellable gpgme_release()-on-abandon path. That
// path only triggers for a genuinely wedged gpgme operation, which cannot be
// reproduced deterministically here.
TEST_F(GpgCoreTest, CoreAutomatonTimeoutDoesNotBlockNextEditA) {
  auto info = KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_private_key_data)));
  ASSERT_EQ(info->imported, 1);

  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key->IsGood());

  GpgAutomatonHandler::AutomatonNextStateHandler hang_next_state =
      [](AutomatonState, const QString&, const QString&) {
        return GpgAutomatonHandler::kAS_COMMAND;
      };
  // Sleep well past the 200 ms watchdog below so its deadline is certainly
  // blown and DoInteract has to take the cancel path. The sleep runs inside
  // gpgme's callback, i.e. inside the poll loop's gpgme_wait, so it is
  // serialised *before* the cancel and its drain -- it does not need to outlast
  // kInteractCancelDrainMs, and making it do so only added dead time.
  GpgAutomatonHandler::AutomatonActionHandler hang_action =
      [](AutomatonHandelStruct&, AutomatonState) {
        std::this_thread::sleep_for(std::chrono::milliseconds(600));
        return QString("list");
      };

  // Tiny watchdog timeout forces the abandon path; expect a timeout result.
  auto stuck = RunWithin(
      [&]() {
        auto [err, succ] =
            GpgAutomatonHandler::GetInstance(kGpgChannelForUnitTest)
                .DoInteract(key, hang_next_state, hang_action, 0, 200);
        return !succ && err == static_cast<GpgError>(GPG_ERR_TIMEOUT);
      },
      15000);
  ASSERT_EQ(stuck, std::make_optional(true));

  // The stuck gpg child was killed, so its keyring lock is gone: a real edit op
  // must now succeed promptly.
  auto ok = RunWithin(
      [&]() {
        return KeyManagementOperation::GetInstance(kGpgChannelForUnitTest)
            .SetOwnerTrustLevel(key, 1);
      },
      10000);
  ASSERT_EQ(ok, std::make_optional(true));

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  if (key != nullptr) KeyManagementOperation::GetInstance().DeleteKey(key);
}

// Verifies the in-callback no-progress guard (AutomatonHandelStruct::Stuck()):
// a handler that always replies with an invalid command makes GnuPG re-issue
// the same prompt forever. The handler must detect the livelock and abort with
// a failure instead of spinning inside gpgme_op_interact.
TEST_F(GpgCoreTest, CoreAutomatonLivelockGuardA) {
  auto info = KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_private_key_data)));
  ASSERT_EQ(info->imported, 1);

  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key->IsGood());

  // Never advance to a terminal state: route every prompt back to kAS_COMMAND.
  GpgAutomatonHandler::AutomatonNextStateHandler next_state_handler =
      [](AutomatonState, const QString&, const QString&) {
        return GpgAutomatonHandler::kAS_COMMAND;
      };
  // Always answer with a bogus command that gpg rejects and re-prompts.
  GpgAutomatonHandler::AutomatonActionHandler action_handler =
      [](AutomatonHandelStruct&, AutomatonState) {
        return QString("thisisnotavalidcommand");
      };

  // Drive it off-thread: if the guard regressed, gpgme_op_interact would hang
  // and RunWithin returns nullopt (assertion fails) rather than deadlocking the
  // whole test process.
  auto result = RunWithin(
      [&]() {
        auto [err, succ] =
            GpgAutomatonHandler::GetInstance(kGpgChannelForUnitTest)
                .DoInteract(key, next_state_handler, action_handler);
        // The guard aborts the session, so it must report failure.
        return !succ && err != static_cast<GpgError>(GPG_ERR_NO_ERROR);
      },
      10000);
  ASSERT_EQ(result, std::make_optional(true));

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  if (key != nullptr) KeyManagementOperation::GetInstance().DeleteKey(key);
}

// Verifies the async watchdog (gpgme_op_interact_start + bounded gpgme_wait):
// an interaction that stalls past its deadline must be cancelled and reported
// as a timeout, not left to hang. The action handler sleeps longer than the
// (tiny, injected) deadline while keeping the session pending.
TEST_F(GpgCoreTest, CoreAutomatonWatchdogTimeoutA) {
  auto info = KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_private_key_data)));
  ASSERT_EQ(info->imported, 1);

  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key->IsGood());

  constexpr int kTinyTimeoutMs = 200;
  constexpr int kStallMs = 600;

  GpgAutomatonHandler::AutomatonNextStateHandler next_state_handler =
      [](AutomatonState, const QString&, const QString&) {
        return GpgAutomatonHandler::kAS_COMMAND;
      };
  // Stall past the deadline, then keep the session alive ("list" re-prompts) so
  // the operation is still pending when the watchdog checks the clock.
  GpgAutomatonHandler::AutomatonActionHandler action_handler =
      [kStallMs](AutomatonHandelStruct&, AutomatonState) {
        std::this_thread::sleep_for(std::chrono::milliseconds(kStallMs));
        return QString("list");
      };

  auto result = RunWithin(
      [&]() {
        auto [err, succ] =
            GpgAutomatonHandler::GetInstance(kGpgChannelForUnitTest)
                .DoInteract(key, next_state_handler, action_handler, 0,
                            kTinyTimeoutMs);
        return !succ && err == static_cast<GpgError>(GPG_ERR_TIMEOUT);
      },
      10000);
  ASSERT_EQ(result, std::make_optional(true));

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  if (key != nullptr) KeyManagementOperation::GetInstance().DeleteKey(key);
}

// gpgme takes an expiry as seconds from now. A date already past came out
// negative and wrapped to one decades away, and the key was "renewed".
TEST_F(GpgCoreTest, CoreSetExpireRefusesPastDateTest) {
  auto info = KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_private_key_data)));
  ASSERT_EQ(info->imported, 1);
  GpgKeyRepository::GetInstance().FlushKeyCache();
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);
  const auto before = key->ExpirationTime();

  const auto err = KeyManagementOperation::GetInstance().SetExpire(
      key, {}, QDateTime::currentDateTime().addDays(-1));
  EXPECT_FALSE(err.Ok());

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);
  EXPECT_EQ(key->ExpirationTime(), before);

  KeyManagementOperation::GetInstance().DeleteKey(key);
  GpgKeyRepository::GetInstance().FlushKeyCache();
}

// gpg wrote the certificate itself, with the umask's permissions and through
// whatever link sat at the path. It is a secret-grade file: owner-only.
TEST_F(GpgCoreTest, CoreGenerateRevokeCertIsOwnerOnlyTest) {
  auto info = KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_private_key_data)));
  ASSERT_EQ(info->imported, 1);
  GpgKeyRepository::GetInstance().FlushKeyCache();
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto path = dir.filePath("revoke.asc");
  ASSERT_TRUE(KeyManagementOperation::GetInstance().GenerateRevokeCert(
      key, path, 0, "test"));

  QFile cert(path);
  ASSERT_TRUE(cert.open(QIODevice::ReadOnly));
  EXPECT_TRUE(cert.readAll().contains("BEGIN PGP PUBLIC KEY BLOCK"));
#ifndef Q_OS_WINDOWS
  EXPECT_EQ(
      cert.permissions() & (QFileDevice::ReadGroup | QFileDevice::WriteGroup |
                            QFileDevice::ReadOther | QFileDevice::WriteOther),
      QFileDevice::Permissions{});
#endif

  // A link at the path is refused rather than written through.
  const auto target = dir.filePath("target");
  const auto link = dir.filePath("link.asc");
  ASSERT_TRUE(QFile::link(target, link));
  EXPECT_FALSE(KeyManagementOperation::GetInstance().GenerateRevokeCert(
      key, link, 0, "test"));
  EXPECT_FALSE(QFileInfo::exists(target));

  KeyManagementOperation::GetInstance().DeleteKey(key);
  GpgKeyRepository::GetInstance().FlushKeyCache();
}

// The value is percent-plus escaped byte by byte. Built from signed chars, a
// UTF-8 name was escaped as negative numbers, and "%%%1" wrote "%%" for every
// escape, so the card got neither the name nor anything else readable.
TEST(GpgSmartCardEscapeTest, ValueIsEscapedByteWise) {
  EXPECT_EQ(PercentPlusEscapeAssuanData("Jane Doe"), QByteArray("Jane+Doe"));
  EXPECT_EQ(PercentPlusEscapeAssuanData("a+b%c"), QByteArray("a%2Bb%25c"));
  EXPECT_EQ(PercentPlusEscapeAssuanData(QByteArray("x\ny\rz\0", 6)),
            QByteArray("x%0Ay%0Dz%00"));
  // UTF-8 passes through unchanged, one byte at a time.
  EXPECT_EQ(PercentPlusEscapeAssuanData(QString::fromUtf8("J\xc3\xbcrgen "
                                                          "M\xc3\xbcller")
                                            .toUtf8()),
            QByteArray("J\xc3\xbcrgen+M\xc3\xbcller"));
}

// A synchronous run still hands the result to the caller's callback, which
// used to be replaced by the one collecting the return value.
TEST_F(GpgCoreTest, CoreCommandExecutorSyncCallsCallbackTest) {
  int called_with = -100;
  const auto [exit_code, out, err] =
      GpgCommandExecutor::GetInstance(kGpgChannelForUnitTest)
          .GpgExecuteSync({{},
                           {"--version"},
                           [&](int code, const QByteArray&, const QByteArray&) {
                             called_with = code;
                           }});
  EXPECT_EQ(exit_code, 0);
  EXPECT_EQ(called_with, exit_code);
  EXPECT_TRUE(out.contains("gpg"));
}

// A command waited for on a task runner must not start that runner's next
// task inside the wait. It used to wait in an event loop there, which ran the
// queued task nested in the waiting one, so it ended first.
namespace {

// A task's end runs on the application's thread, which then posts the task's
// deletion back to the runner's thread. A test that drops its own runner
// first stops that thread while the post is under way, which corrupts the
// dying thread's posted-event list (under ASan, a negative-size memmove in
// QCoreApplication::postEvent). Such a test waits for its tasks to be gone
// before it lets the runner go.
void ReleaseWhenDestroyed(Thread::Task* task, QSemaphore& destroyed) {
  QObject::connect(task, &QObject::destroyed, task,
                   [&destroyed]() { destroyed.release(); },
                   Qt::DirectConnection);
}

}  // namespace

TEST_F(GpgCoreTest, CoreCommandExecutorSyncDoesNotNestQueuedTasksTest) {
  auto runner = QSharedPointer<Thread::TaskRunner>::create();
  runner->Start();

  std::atomic<bool> waiting{false};
  std::atomic<bool> ran_inside_the_wait{false};
  std::atomic<int> exit_code{-100};
  QSemaphore ended;
  QSemaphore destroyed;

  auto* waiting_task = new Thread::Task(
      [&](const DataObjectPtr&) -> int {
        auto* queued_task = new Thread::Task(
            [&](const DataObjectPtr&) -> int {
              ran_inside_the_wait = waiting.load();
              ended.release();
              return 0;
            },
            "queued_behind_the_command");
        ReleaseWhenDestroyed(queued_task, destroyed);
        runner->PostTask(queued_task);

        waiting = true;
        exit_code =
            std::get<0>(GpgCommandExecutor::GetInstance(kGpgChannelForUnitTest)
                            .GpgExecuteSync({{}, {"--version"}}));
        waiting = false;
        ended.release();
        return 0;
      },
      "waits_for_a_command");
  ReleaseWhenDestroyed(waiting_task, destroyed);
  runner->PostTask(waiting_task);

  ASSERT_TRUE(ended.tryAcquire(2, 60000));
  EXPECT_EQ(exit_code.load(), 0);
  EXPECT_FALSE(ran_inside_the_wait.load());
  ASSERT_TRUE(destroyed.tryAcquire(2, 60000));
}

// Waited for on the thread that runs the commands, a command still runs: it
// cannot be posted there and waited for.
TEST_F(GpgCoreTest, CoreCommandExecutorSyncOnItsOwnRunnerTest) {
  auto runner = QSharedPointer<Thread::TaskRunner>::create();
  runner->Start();

  std::atomic<int> exit_code{-100};
  std::atomic<int> callbacks{0};
  QSemaphore ended;
  QSemaphore destroyed;

  auto* task = new Thread::Task(
      [&](const DataObjectPtr&) -> int {
        {
          // Scoped: the context holds the runner, and must let it go before
          // the test can, or the runner's last reference goes on its own
          // thread.
          auto context = GpgCommandExecutor::ExecuteContext{
              {},
              {"--version"},
              [&](int, const QByteArray&, const QByteArray&) { ++callbacks; },
              runner};
          exit_code = std::get<0>(
              GpgCommandExecutor::GetInstance(kGpgChannelForUnitTest)
                  .GpgExecuteSync(context));
        }
        ended.release();
        return 0;
      },
      "waits_on_its_own_runner");
  ReleaseWhenDestroyed(task, destroyed);
  runner->PostTask(task);

  ASSERT_TRUE(ended.tryAcquire(1, 60000));
  EXPECT_EQ(exit_code.load(), 0);
  EXPECT_EQ(callbacks.load(), 1);
  ASSERT_TRUE(destroyed.tryAcquire(1, 60000));
}

// Several commands waited for together off the application's thread: every
// callback is called, on the waiting thread, before the wait returns.
TEST_F(GpgCoreTest, CoreCommandExecutorConcurrentSyncCallsEveryCallbackTest) {
  const auto gpg = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gpgme.ctx.app_path", QString{});
  ASSERT_FALSE(gpg.isEmpty());

  QList<QThread*> called_on;
  QList<int> codes;
  GpgCommandExecutor::ExecuteContexts contexts;
  for (int i = 0; i < 3; ++i) {
    contexts.append({gpg,
                     {"--version"},
                     [&](int code, const QByteArray&, const QByteArray&) {
                       called_on.append(QThread::currentThread());
                       codes.append(code);
                     }});
  }
  GpgCommandExecutor::ExecuteConcurrentlySync(contexts);

  ASSERT_EQ(codes.size(), 3);
  for (int i = 0; i < 3; ++i) {
    EXPECT_EQ(codes[i], 0);
    EXPECT_EQ(called_on[i], QThread::currentThread());
  }
}

TEST(GpgSmartCardVersionTest, ScdaemonTwoThreeZeroItselfIsSupported) {
  EXPECT_TRUE(GpgSmartCardManager::IsSCDVersionSupported(u"2.3.0"_s));
  EXPECT_TRUE(GpgSmartCardManager::IsSCDVersionSupported(u"2.4.7"_s));
  EXPECT_FALSE(GpgSmartCardManager::IsSCDVersionSupported(u"2.2.41"_s));
  EXPECT_FALSE(GpgSmartCardManager::IsSCDVersionSupported({}));
}

// Pure command-builder: the KEYTOCARD line is assembled correctly without any
// card. Locks the wire format (--force, OPENPGP.<n>, timestamp, optional ecdh).
TEST_F(GpgCoreTest, CoreBuildKeyToCardCommand) {
  EXPECT_EQ(GpgSmartCardManager::BuildKeyToCardCommand(
                "ABCDEF", "000612340001", 1, "20230115T091530", ""),
            "KEYTOCARD --force ABCDEF 000612340001 OPENPGP.1 20230115T091530");

  // the ecdh parameter is appended only when present
  EXPECT_EQ(GpgSmartCardManager::BuildKeyToCardCommand(
                "ABCDEF", "000612340001", 2, "20230115T091530", "03010807"),
            "KEYTOCARD --force ABCDEF 000612340001 OPENPGP.2 20230115T091530 "
            "03010807");

  // an empty serial becomes the "-" no-check placeholder
  EXPECT_EQ(GpgSmartCardManager::BuildKeyToCardCommand("ABCDEF", "", 3,
                                                       "20230115T091530", ""),
            "KEYTOCARD --force ABCDEF - OPENPGP.3 20230115T091530");
}

// MoveKeyToCard validates its arguments before ever touching the agent, so the
// destructive path cannot run on bad input. This is exercisable in CI (no card
// needed): every case here returns before the KEYTOCARD command is sent. The
// live move itself needs real hardware + admin PIN via pinentry.
TEST_F(GpgCoreTest, CoreMoveKeyToCardValidationA) {
  auto info =
      KeyImportExportOperation::GetInstance(kGpgFrontendDefaultChannel)
          .ImportKey(GFBuffer(QString::fromLatin1(test_private_key_data)));
  ASSERT_TRUE(info != nullptr);

  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("822D7E13F5B85D7D");
  ASSERT_TRUE(key != nullptr);

  auto& mgr = GpgSmartCardManager::GetInstance(kGpgFrontendDefaultChannel);

  // an out-of-range subkey index is rejected (and tells us whether the engine
  // even supports the op in this environment)
  {
    auto [err, status] = mgr.MoveKeyToCard(key, 99999, "", 1);
    if (err == GPG_ERR_NOT_SUPPORTED) {
      GTEST_SKIP() << "gpg engine lacks minimal support in this environment";
    }
    EXPECT_EQ(err, GPG_ERR_INV_ARG);
  }
  {
    auto [err, status] = mgr.MoveKeyToCard(key, -1, "", 1);
    EXPECT_EQ(err, GPG_ERR_INV_ARG);
  }

  // slot must be 1..3 (index 0 is the primary, which is a secret key)
  {
    auto [err, status] = mgr.MoveKeyToCard(key, 0, "", 0);
    EXPECT_EQ(err, GPG_ERR_INV_ARG);
  }
  {
    auto [err, status] = mgr.MoveKeyToCard(key, 0, "", 4);
    EXPECT_EQ(err, GPG_ERR_INV_ARG);
  }

  // a slot that does not match the key's capabilities is rejected
  const auto subkeys = key->SubKeys();
  bool checked_mismatch = false;
  for (int i = 0; i < static_cast<int>(subkeys.size()) && !checked_mismatch;
       i++) {
    const auto& sk = subkeys[i];
    if (!sk.IsPrivateKey()) continue;
    const auto candidates = GpgSmartCardManager::CandidateSlots(sk);
    for (int slot : {1, 2, 3}) {
      if (candidates.contains(slot)) continue;
      auto [err, status] = mgr.MoveKeyToCard(key, i, "", slot);
      EXPECT_EQ(err, GPG_ERR_INV_ARG)
          << "subkey " << i << " should reject slot " << slot;
      checked_mismatch = true;
      break;
    }
  }
  EXPECT_TRUE(checked_mismatch)
      << "expected at least one (sub)key with a non-universal capability set";

  // CandidateSlots: the primary carries certify capability -> signature slot
  EXPECT_TRUE(GpgSmartCardManager::CandidateSlots(subkeys[0]).contains(1));

  KeyManagementOperation::GetInstance(kGpgFrontendDefaultChannel)
      .DeleteKey(key);
}

namespace {

constexpr auto kProtectedKeyId = "654A79DE61D2A83C";

std::atomic<int> g_protected_prompts{0};

auto WriteKeyPassphrase(int fd, const QByteArray& passphrase) -> gpgme_error_t {
  const auto line = passphrase + "\n";
  return gpgme_io_writen(fd, line.constData(), line.size()) == 0
             ? GPG_ERR_NO_ERROR
             : GPG_ERR_CANCELED;
}

auto CountingPassphraseCb(void*, const char*, const char*, int, int fd)
    -> gpgme_error_t {
  g_protected_prompts++;
  return WriteKeyPassphrase(fd, "abcdefg");
}

auto WrongPassphraseCb(void*, const char*, const char*, int, int fd)
    -> gpgme_error_t {
  g_protected_prompts++;
  return WriteKeyPassphrase(fd, "not-the-passphrase");
}

void SetKeyEditPassphraseCb(gpgme_passphrase_cb_t cb) {
  auto& ctx = GpgCtx(OpenPGPContext::GetInstance(kGpgChannelForUnitTest));
  ctx.SetPassphraseCb(ctx.DefaultContext(), cb);
  ctx.SetPassphraseCb(ctx.BinaryContext(), cb);
}

/// Puts the suite's own callback back however the test ends.
struct RestoreKeyEditPassphraseCb {
  RestoreKeyEditPassphraseCb() = default;
  RestoreKeyEditPassphraseCb(const RestoreKeyEditPassphraseCb&) = delete;
  auto operator=(const RestoreKeyEditPassphraseCb&)
      -> RestoreKeyEditPassphraseCb& = delete;
  ~RestoreKeyEditPassphraseCb() { SetKeyEditPassphraseCb(TestPassphraseCb); }
};

auto ImportProtectedKey() -> GpgKeyPtr {
  auto info = KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_protected_private_key_data)));
  if (info == nullptr || info->imported != 1) return nullptr;
  GpgKeyRepository::GetInstance().FlushKeyCache();
  return GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
      .GetKeyPtr(kProtectedKeyId);
}

auto ReloadProtectedKey() -> GpgKeyPtr {
  GpgKeyRepository::GetInstance().FlushKeyCache();
  return GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
      .GetKeyPtr(kProtectedKeyId);
}

/// The user ID listed after the first, which the core lets be revoked.
auto NotTheFirstUid(const GpgKeyPtr& key) -> std::optional<GpgUID> {
  const auto uids = key->UIDs();
  if (uids.size() < 2) return std::nullopt;
  return uids.at(1);
}

auto UidWithEmail(const GpgKeyPtr& key, const QString& email)
    -> std::optional<GpgUID> {
  for (const auto& uid : key->UIDs()) {
    if (uid.GetEmail() == email) return uid;
  }
  return std::nullopt;
}

/// Makes gpg-agent forget the passphrase, so the next change asks for it.
void ForgetCachedPassphrases() {
  ASSERT_TRUE(GpgAdvancedOperator::GetInstance(kGpgChannelForUnitTest)
                  .ClearGpgPasswordCache());
}

}  // namespace

// While gpg asks for the key's passphrase it reports so in status lines
// (USERID_HINT, NEED_PASSPHRASE, INQUIRE_MAXLEN, or PINENTRY_LAUNCHED), in
// whatever state the dialogue is in. The revocation tables took them for an
// unexpected answer and aborted, so on a protected key nothing was revoked.
TEST_F(GpgCoreTest, CoreRevokeOnAProtectedKeyAnswersThePassphraseTest) {
  RestoreKeyEditPassphraseCb restore;
  SetKeyEditPassphraseCb(CountingPassphraseCb);

  auto key = ImportProtectedKey();
  ASSERT_TRUE(key != nullptr);
  ASSERT_EQ(key->SubKeys().size(), 3);
  const auto second = NotTheFirstUid(key);
  ASSERT_TRUE(second.has_value());

  ForgetCachedPassphrases();
  g_protected_prompts = 0;
  auto err = KeyManagementOperation::GetInstance().RevokeSubkeySync(
      key, 1, 1, "superseded");
  EXPECT_TRUE(err.Ok()) << "native " << err.native;
  EXPECT_GE(g_protected_prompts.load(), 1) << "the passphrase was not asked";

  ForgetCachedPassphrases();
  g_protected_prompts = 0;
  err = UserIdOperation::GetInstance().RevokeUIDSync(key, second->GetUID(), 4,
                                                     "no longer used");
  EXPECT_TRUE(err.Ok()) << "native " << err.native;
  EXPECT_GE(g_protected_prompts.load(), 1) << "the passphrase was not asked";

  key = ReloadProtectedKey();
  ASSERT_TRUE(key != nullptr);
  EXPECT_FALSE(key->IsRevoked());
  EXPECT_TRUE(key->SubKeys().at(1).IsRevoked());
  EXPECT_FALSE(key->SubKeys().at(2).IsRevoked());
  const auto revoked = UidWithEmail(key, second->GetEmail());
  ASSERT_TRUE(revoked.has_value());
  EXPECT_TRUE(revoked->GetRevoked());

  KeyManagementOperation::GetInstance().DeleteKey(key);
}

// A wrong passphrase ends the dialogue with gpg's own reason, not an abort
// with none, and nothing is revoked.
TEST_F(GpgCoreTest, CoreRevokeWithAWrongPassphraseSaysSoTest) {
  RestoreKeyEditPassphraseCb restore;
  SetKeyEditPassphraseCb(WrongPassphraseCb);

  auto key = ImportProtectedKey();
  ASSERT_TRUE(key != nullptr);

  ForgetCachedPassphrases();
  g_protected_prompts = 0;
  const auto err = KeyManagementOperation::GetInstance().RevokeSubkeySync(
      key, 1, 1, "superseded");
  EXPECT_FALSE(err.Ok());
  EXPECT_EQ(err.code, GFErrorCode::kBAD_PASSPHRASE) << "native " << err.native;
  EXPECT_GE(g_protected_prompts.load(), 1);

  key = ReloadProtectedKey();
  ASSERT_TRUE(key != nullptr);
  EXPECT_FALSE(key->SubKeys().at(1).IsRevoked());

  KeyManagementOperation::GetInstance().DeleteKey(key);
}

// gpg ends a dialogue it changed nothing in without an error of its own: a
// command it refused, or a part already revoked. That used to read as done.
// Index 0 is the primary: "key 0" selects nothing, and gpg answers revkey
// with nothing selected by revoking the whole key.
TEST_F(GpgCoreTest, CoreKeyEditsGpgDidNotSaveFailTest) {
  RestoreKeyEditPassphraseCb restore;
  SetKeyEditPassphraseCb(CountingPassphraseCb);

  auto key = ImportProtectedKey();
  ASSERT_TRUE(key != nullptr);
  const auto second = NotTheFirstUid(key);
  ASSERT_TRUE(second.has_value());
  auto& op = KeyManagementOperation::GetInstance();

  auto err = op.DeleteSubkeySync(key, 0);
  EXPECT_EQ(err.code, GFErrorCode::kINVALID_VALUE);
  err = op.RevokeSubkeySync(key, 0, 1, "test");
  EXPECT_EQ(err.code, GFErrorCode::kINVALID_VALUE);
  key = ReloadProtectedKey();
  ASSERT_TRUE(key != nullptr);
  EXPECT_FALSE(key->IsRevoked());
  EXPECT_EQ(key->SubKeys().size(), 3);

  ASSERT_TRUE(op.RevokeSubkeySync(key, 2, 1, "test").Ok());
  EXPECT_FALSE(op.RevokeSubkeySync(key, 2, 1, "test").Ok())
      << "revoking a revoked subkey changed nothing";

  auto& uid_op = UserIdOperation::GetInstance();
  ASSERT_TRUE(uid_op.RevokeUIDSync(key, second->GetUID(), 4, "test").Ok());
  EXPECT_FALSE(uid_op.RevokeUIDSync(key, second->GetUID(), 4, "test").Ok())
      << "revoking a revoked user ID changed nothing";

  key = ReloadProtectedKey();
  ASSERT_TRUE(key != nullptr);
  EXPECT_FALSE(key->IsRevoked());
  EXPECT_TRUE(key->SubKeys().at(2).IsRevoked());

  KeyManagementOperation::GetInstance().DeleteKey(key);
}

// Status lines that only report progress (a passphrase or PIN asked for, a
// card at work, the keys a card's "fetch" imported) never reach a state
// table, whatever state it is in; gpg's ERROR ends the dialogue with gpg's
// reason. A line nothing knows still goes to the table.
TEST(GpgAutomatonStatusTest, ProgressLinesDoNotReachTheTables) {
  int table_calls = 0;
  AutomatonHandelStruct handle(true, QString());
  handle.SetHandler(
      [&table_calls](AutomatonState, const QString&, const QString&) {
        table_calls++;
        return GpgAutomatonHandler::kAS_ERROR;
      },
      [](AutomatonHandelStruct&, AutomatonState) { return QString(); });
  handle.SetStatus(GpgAutomatonHandler::kAS_COMMAND);
  handle.SetSuccess(true);

  const std::array<std::pair<const char*, const char*>, 12> progress = {{
      {"USERID_HINT", "654A79DE61D2A83C Edit Protected"},
      {"NEED_PASSPHRASE", "654A79DE61D2A83C 654A79DE61D2A83C 22 0"},
      {"INQUIRE_MAXLEN", "100"},
      {"PINENTRY_LAUNCHED", "4242 gnome3 1.3.1 - - - 0"},
      {"NEED_PASSPHRASE_PIN", "OPENPGP 3 D2760001240100000006"},
      {"NEED_PASSPHRASE_SYM", "9 3 2"},
      {"GOOD_PASSPHRASE", ""},
      {"PROGRESS", "card_busy w 0 0"},
      {"IMPORTED", "654A79DE61D2A83C Edit Protected"},
      {"IMPORT_OK", "1 C704EFBA940857A8661316BF654A79DE61D2A83C"},
      {"IMPORT_RES", "1 0 1 0 0 0 0 0 0 0 0 0 0 0 0"},
      {"SC_OP_SUCCESS", ""},
  }};
  for (const auto& [status, args] : progress) {
    EXPECT_EQ(InteratorCbFunc(&handle, status, args, -1), GPG_ERR_NO_ERROR)
        << status;
  }
  EXPECT_EQ(table_calls, 0);
  EXPECT_EQ(handle.CurrentStatus(), GpgAutomatonHandler::kAS_COMMAND);
  EXPECT_TRUE(handle.Success());

  const auto bad = InteratorCbFunc(&handle, "ERROR", "keysig 67108875", -1);
  EXPECT_EQ(gpg_err_code(bad), GPG_ERR_BAD_PASSPHRASE);
  EXPECT_FALSE(handle.Success());
  EXPECT_EQ(table_calls, 0);

  handle.SetSuccess(true);
  EXPECT_NE(InteratorCbFunc(&handle, "SOMETHING_NEW", "", -1),
            GPG_ERR_NO_ERROR);
  EXPECT_EQ(table_calls, 1);
  EXPECT_FALSE(handle.Success());
}

}  // namespace GpgFrontend::Test
