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

#include "GpgFrontendTest.h"

namespace GpgFrontend::Test {

#ifdef GF_TEST_MODULE_PACKAGER

namespace {

struct PackagerRun {
  int exit_code = -1;
  QString err;
};

auto RunPackager(const QStringList& args) -> PackagerRun {
  QProcess process;
  process.start(QString(GF_TEST_MODULE_PACKAGER), args);
  if (!process.waitForFinished(30000)) {
    process.kill();
    process.waitForFinished();
    return {};
  }
  return {
      process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1,
      QString::fromUtf8(process.readAllStandardError())};
}

}  // namespace

// A release step that forgot the tree after --assert-no-native-outside used to
// verify without the check, or took the next flag as the tree.
TEST(ModulePackagerCliTest, AFlagWithoutItsValueIsRefused) {
  QTemporaryDir root;
  ASSERT_TRUE(root.isValid());

  auto at_end = RunPackager({"verify-module-set", "--namespace-root",
                             root.path(), "--assert-no-native-outside"});
  EXPECT_EQ(at_end.exit_code, 2);
  EXPECT_TRUE(at_end.err.contains("--assert-no-native-outside needs a value"))
      << at_end.err.toStdString();

  auto before_flag =
      RunPackager({"verify-module-set", "--namespace-root", root.path(),
                   "--assert-no-native-outside", "--print-entries"});
  EXPECT_EQ(before_flag.exit_code, 2);
  EXPECT_TRUE(
      before_flag.err.contains("--assert-no-native-outside needs a value"))
      << before_flag.err.toStdString();

  auto reseal = RunPackager({"reseal", "--namespace-root"});
  EXPECT_EQ(reseal.exit_code, 2);
  EXPECT_TRUE(reseal.err.contains("--namespace-root needs a value"))
      << reseal.err.toStdString();
}

// A malformed number used to become 0 and be signed into the descriptor.
TEST(ModulePackagerCliTest, AMalformedNumberIsRefused) {
  auto abi = RunPackager({"--sdk-abi", "four"});
  EXPECT_EQ(abi.exit_code, 2);
  EXPECT_TRUE(abi.err.contains("--sdk-abi needs an integer"))
      << abi.err.toStdString();

  auto zero_abi = RunPackager({"--sdk-abi", "0"});
  EXPECT_EQ(zero_abi.exit_code, 2);

  auto epoch = RunPackager({"--security-epoch", "-1"});
  EXPECT_EQ(epoch.exit_code, 2);
  EXPECT_TRUE(epoch.err.contains("--security-epoch needs an integer"))
      << epoch.err.toStdString();
}

#endif

}  // namespace GpgFrontend::Test
