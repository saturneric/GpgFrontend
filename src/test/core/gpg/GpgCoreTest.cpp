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

#include "GpgCoreTest.h"

#include "GpgFrontendTestOperation.h"
#include "core/GFCoreInit.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/gpg/GpgContext.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/utils/IOUtils.h"

namespace GpgFrontend::Test {

bool GpgCoreTest::is_gnupg_available = false;
bool GpgCoreTest::context_failed = false;

namespace {

auto TestPassphraseCb(void* opaque, const char* uid_hint,
                      const char* passphrase_info, int last_was_bad, int fd)
    -> gpgme_error_t {
  QString passphrase = "abcdefg";
  auto pass_bytes = passphrase.toLatin1();
  auto pass_size = pass_bytes.size();
  const auto* p_pass_bytes = pass_bytes.constData();

  qsizetype res = 0;
  if (pass_size > 0) {
    qsizetype off = 0;
    qsizetype ret = 0;
    do {
      ret = gpgme_io_write(fd, &p_pass_bytes[off], pass_size - off);
      if (ret > 0) off += ret;
    } while (ret > 0 && off != pass_size);
    res = off;
  }

  res += gpgme_io_write(fd, "\n", 1);
  return res == pass_size + 1 ? 0 : GPG_ERR_CANCELED;
}

void ImportPrivateKeys() {
  auto key_files = QDir(":/test/gpg_keys").entryList();

  for (const auto& key_file : key_files) {
    auto [success, gf_buffer] =
        ReadFileGFBuffer(QString(":/test/gpg_keys") + "/" + key_file);

    if (success) {
      auto info = KeyImportExportOperation::GetInstance(
                      GpgFrontend::kGpgFrontendDefaultChannel)
                      .ImportKey(gf_buffer);

      if (info == nullptr) {
        LOG_E() << "import key for unit test failed: " << key_file;
        continue;
      }

      LOG_D() << "unit test key(s) imported: " << info->imported;

      for (const auto& key : info->imported_keys) {
        LOG_D() << "(+) unit test key: " << key.fpr;
      }

    } else {
      FLOG_W() << "read from key file failed: " << key_file;
    }
  }

  AbstractKeyRepository::GetInstance().FlushCache();
  AbstractKeyRepository::GetInstance().Fetch();
}

/// What the keyring holds once the fixture keys are imported: each key's
/// fingerprint, and what a test can change on it (its subkeys and user ids).
QMap<QString, QString> g_fixture_keys;

auto KeyringContents() -> QMap<QString, QString> {
  QMap<QString, QString> keys;
  for (const auto& key :
       GpgKeyRepository::GetInstance(kGpgChannelForUnitTest).Fetch()) {
    if (key == nullptr) continue;
    QStringList parts;
    for (const auto& subkey : key->SubKeys()) parts << subkey.Fingerprint();
    for (const auto& uid : key->UIDs()) parts << uid.GetUID();
    parts.sort();
    keys.insert(key->Fingerprint(), parts.join('\n'));
  }
  return keys;
}

/// Puts the keyring back to the fixture's keys: what a test imported or made
/// and did not delete (it failed or skipped before its own clean-up) is
/// deleted, and a fixture key a test deleted or changed (a subkey or user id
/// added) is imported again as it was. Otherwise the next test finds the
/// keyring as the last one left it, and the outcome depends on the order, and
/// the shard, the tests run in.
void ResetKeyringToFixture() {
  auto& repository = GpgKeyRepository::GetInstance(kGpgChannelForUnitTest);
  repository.FlushKeyCache();

  const auto present = KeyringContents();
  GpgAbstractKeyPtrList doomed;
  int changed = 0;
  bool reimport = false;
  for (const auto& key : repository.Fetch()) {
    if (key == nullptr) continue;
    const auto fixture = g_fixture_keys.constFind(key->Fingerprint());
    if (fixture == g_fixture_keys.cend()) {
      doomed.append(key);
    } else if (*fixture != present.value(key->Fingerprint())) {
      doomed.append(key);
      changed++;
      reimport = true;
    }
  }
  for (auto it = g_fixture_keys.cbegin(); it != g_fixture_keys.cend(); ++it) {
    if (!present.contains(it.key())) reimport = true;
  }

  if (!doomed.isEmpty()) {
    LOG_W() << "unit test left" << doomed.size() - changed
            << "key(s) behind and changed" << changed
            << "fixture key(s); deleting them";
    KeyManagementOperation::GetInstance(kGpgChannelForUnitTest)
        .DeleteKeys(doomed);
  }
  if (reimport) {
    LOG_W() << "unit test removed or changed a fixture key; importing the "
               "fixture again";
    ImportPrivateKeys();
  }
  if (!doomed.isEmpty() || reimport) {
    repository.FlushKeyCache();
    AbstractKeyRepository::GetInstance().FlushCache();
  }
}

auto ConfigureGpgContext() -> bool {
  auto db_path = QDir(QDir::tempPath() + "/" + GenerateRandomString(12));

  if (db_path.exists()) db_path.rmdir(".");
  db_path.mkpath(".");

  LOG_D() << "db path of unit test: " << db_path.canonicalPath();
  Q_ASSERT(db_path.exists());

  auto succ = GpgFrontend::BuildOpenPGPContext(
      kGpgChannelForUnitTest, GpgFrontend::OpenPGPContextInitArgs{
                                  .engine = GpgFrontend::OpenPGPEngine::kGNUPG,
                                  .db_name = "test-db",
                                  .db_path = db_path.canonicalPath(),
                                  .offline_mode = true,
                                  .auto_import_missing_key = false,
                              });

  LOG_D() << "configure gpg context for unit test, db path: "
          << db_path.canonicalPath();

  if (!succ) {
    LOG_E() << "configure gpg context for unit test failed";
    return false;
  }

  auto& ctx =
      GpgCtx(GpgFrontend::OpenPGPContext::GetInstance(kGpgChannelForUnitTest));
  ctx.SetPassphraseCb(ctx.DefaultContext(), TestPassphraseCb);
  ctx.SetPassphraseCb(ctx.BinaryContext(), TestPassphraseCb);
  return true;
};
}  // namespace

void GpgCoreTest::SetUpTestSuite() {
  GpgCoreTest::is_gnupg_available =
      GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG);

  if (!GpgCoreTest::is_gnupg_available) {
    LOG_W() << "GnuPG is not available, some tests will be skipped.";
    return;
  }

  if (!ConfigureGpgContext()) {
    LOG_E() << "configure gpg context for unit test failed";
    GpgCoreTest::is_gnupg_available = false;
    GpgCoreTest::context_failed = true;
    return;
  }
  ImportPrivateKeys();
  GpgKeyRepository::GetInstance(kGpgChannelForUnitTest).FlushKeyCache();
  g_fixture_keys = KeyringContents();

  // Groups an earlier run left in the profile's cache.
  RemoveAllKeyGroups(kGpgChannelForUnitTest);
}

void GpgCoreTest::TearDownTestSuite() {}

void GpgCoreTest::SetUp() {
  // An engine that is there but cannot be set up is broken, not absent, and
  // on CI a missing engine is a broken runner: either would otherwise turn the
  // whole suite into skips that count as passing.
  if (GpgCoreTest::context_failed) {
    FAIL() << "the GnuPG context for the unit tests could not be set up.";
  }
  if (!GpgCoreTest::is_gnupg_available) {
    if (AllEnginesRequired()) {
      FAIL() << "GnuPG is not available, and CI requires every engine.";
    }
    GTEST_SKIP() << "GnuPG Engine is not available.";
  }
}

void GpgCoreTest::TearDown() {
  if (!GpgCoreTest::is_gnupg_available) return;
  ResetKeyringToFixture();
  RemoveAllKeyGroups(kGpgChannelForUnitTest);
}
}  // namespace GpgFrontend::Test
