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

namespace {

struct ToolRun {
  int exit_code = -1;
  QString err;
  QString out;
};

[[maybe_unused]] auto RunTool(const QString& program, const QStringList& args)
    -> ToolRun {
  QProcess process;
  process.start(program, args);
  if (!process.waitForFinished(30000)) {
    process.kill();
    process.waitForFinished();
    return {};
  }
  return {
      process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1,
      QString::fromUtf8(process.readAllStandardError()),
      QString::fromUtf8(process.readAllStandardOutput())};
}

}  // namespace

#ifdef GF_TEST_MODULE_PACKAGER

namespace {

auto RunPackager(const QStringList& args) -> ToolRun {
  return RunTool(QString(GF_TEST_MODULE_PACKAGER), args);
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

// --help is asked for: the usage is the output, and nothing is an error.
TEST(ModulePackagerCliTest, HelpGoesToStandardOutput) {
  auto help = RunPackager({"--help"});
  EXPECT_EQ(help.exit_code, 0);
  EXPECT_TRUE(help.out.startsWith("usage: gf_module_packager"))
      << help.out.toStdString();
  EXPECT_TRUE(help.err.isEmpty()) << help.err.toStdString();
}

#endif

#ifdef GF_TEST_MODULE_EXTERNALIZE

// The externalizer took the next flag, or nothing, as a flag's value.
TEST(ModulePackagerCliTest, TheExternalizerRefusesAFlagWithoutItsValue) {
  const auto tool = QString(GF_TEST_MODULE_EXTERNALIZE);

  auto before_flag = RunTool(
      tool, {"--input", "--publisher-key", "key", "--output-root", "out"});
  EXPECT_EQ(before_flag.exit_code, 2);
  EXPECT_TRUE(before_flag.err.contains("--input needs a value"))
      << before_flag.err.toStdString();

  auto new_key = RunTool(tool, {"new-key", "--out"});
  EXPECT_EQ(new_key.exit_code, 2);
  EXPECT_TRUE(new_key.err.contains("--out needs a value"))
      << new_key.err.toStdString();

  auto fingerprint = RunTool(tool, {"fingerprint", "--key", "--out"});
  EXPECT_EQ(fingerprint.exit_code, 2);
  EXPECT_TRUE(fingerprint.err.contains("--key needs a value"))
      << fingerprint.err.toStdString();
}

TEST(ModulePackagerCliTest, TheExternalizerHelpGoesToStandardOutput) {
  auto help = RunTool(QString(GF_TEST_MODULE_EXTERNALIZE), {"--help"});
  EXPECT_EQ(help.exit_code, 0);
  EXPECT_TRUE(help.out.startsWith("usage: gf_module_externalize"))
      << help.out.toStdString();
  EXPECT_TRUE(help.err.isEmpty()) << help.err.toStdString();
}

#endif

#ifdef GF_TEST_MODULE_KEYGEN

// The key generator took the next flag as the key directory.
TEST(ModulePackagerCliTest, TheKeyGeneratorRefusesAFlagWithoutItsValue) {
  auto run = RunTool(
      QString(GF_TEST_MODULE_KEYGEN),
      {"--key-dir", "--source-out", "source.cpp", "--build-id", "test"});
  EXPECT_EQ(run.exit_code, 2);
  EXPECT_TRUE(run.err.contains("--key-dir needs a value"))
      << run.err.toStdString();
}

#endif

}  // namespace GpgFrontend::Test
