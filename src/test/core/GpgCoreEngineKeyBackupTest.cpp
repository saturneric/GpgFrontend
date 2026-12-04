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

#include "GpgCoreEngineTest.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/model/GpgImportInformation.h"
#include "core/utils/IOUtils.h"
#include "shell/rules/KeyBackupRules.h"

namespace GpgFrontend::Test {

namespace {

constexpr auto kOkcFpr = "B14CD7B024F3DD7F42CC40ABE0C6ED347454D8AB";

auto OkcBackup() -> GFBuffer {
  auto [ok, backup] =
      ReadFileGFBuffer(":/test/openkeychain/okc_ecc_backup.sec.pgp");
  EXPECT_TRUE(ok);
  return backup;
}

void DeleteOkcKey(int channel) {
  auto& repo = GpgKeyRepository::GetInstance(channel);
  repo.FlushKeyCache();
  if (auto key = repo.GetKeyPtr(kOkcFpr); key != nullptr) {
    KeyManagementOperation::GetInstance(channel).DeleteKey(key);
    repo.FlushKeyCache();
  }
}

}  // namespace

// OpenKeychain's "Backup key" file: the keys in a message only the backup
// code opens. It is imported directly, with the code typed as OpenKeychain
// shows it or as bare digits.
TEST_P(GpgCoreEngineTest, AnOpenKeychainBackupImportsWithItsCode) {
  DeleteOkcKey(Channel());
  const auto data = OkcBackup();
  const auto backup = Shell::ReadKeyBackup(data);
  ASSERT_TRUE(backup.has_value());

  const auto wrong = Shell::ImportKeyBackup(
      Channel(), *backup, data,
      GFBuffer(QString("1111-2222-3333-4444-5555-6666-7777-8888-9999")));
  EXPECT_EQ(wrong.problem, Shell::KeyBackupProblem::kWrongCode);
  EXPECT_TRUE(wrong.info == nullptr);

  const auto opened = Shell::ImportKeyBackup(
      Channel(), *backup, data,
      GFBuffer(QString("554172363044339330759707612534347582")));
  ASSERT_EQ(opened.problem, Shell::KeyBackupProblem::kNone);
  ASSERT_TRUE(opened.info != nullptr);
  EXPECT_EQ(opened.info->secret_imported, 1);

  auto& repo = GpgKeyRepository::GetInstance(Channel());
  repo.FlushKeyCache();
  auto key = repo.GetKeyPtr(kOkcFpr);
  ASSERT_TRUE(key != nullptr);
  EXPECT_TRUE(key->IsPrivateKey());

  DeleteOkcKey(Channel());
}

}  // namespace GpgFrontend::Test
