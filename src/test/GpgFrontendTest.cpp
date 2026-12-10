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

#include <qglobal.h>

#include <QDir>
#include <QTemporaryDir>
#include <QUuid>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <memory>
#include <optional>
#include <thread>

#include "GpgFrontendTestOperation.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/IOUtils.h"
#include "core/utils/RustUtils.h"
Q_LOGGING_CATEGORY(test, "test")

namespace GpgFrontend::Test {

void SetupGlobalTestEnv() {
  auto app_path = GlobalSettingStation::GetInstance().GetAppDir();
  auto test_path = app_path + "/test";
  auto test_config_path = test_path + "/conf/test.ini";
  auto test_data_path = test_path + "/data";

  LOG_I() << "test config file path: " << test_config_path;
  LOG_I() << "test data file path: " << test_data_path;

  // Passphrase encryption derives its key with Argon2id, and the shipped
  // default is RFC 9106's first recommendation -- 2 GiB, about a second per
  // derivation on ordinary hardware. That cost is the point in production and
  // pure dead time here: every symmetric test pays it twice, once to encrypt
  // and once to decrypt, and EncryptSymmetricDecryptStress pays it for every
  // iteration. Switching the whole test process to the RFC's second
  // recommendation (64 MiB) keeps a real Argon2id derivation in the path --
  // the S2K packet is still exercised, still parsed, still RFC 9580 shaped --
  // for roughly a tenth of the work.
  //
  // This changes only what the tests do. The production default lives in
  // InitGpgFrontendCore() and is covered by RpgpArgon2ProfileTest, which tests
  // the token-to-octet mapping rather than this process-global setting.
  SetRpgpArgon2S2kParams(
      RpgpArgon2ParamsOfProfile(kRpgpArgon2ProfileLowMemory));
}

namespace {

/// A generation no Runtime is ever current in: what is registered under it
/// never shows up in a listing of the databases a run has.
constexpr int kUnitTestChannelGeneration = 0x7ffe0000;

void ReserveUnitTestChannels() {
  // The core fixtures build their contexts on fixed channels without the
  // registry knowing, and a fresh handle is simply the next one it has not
  // issued. So a key database Runtime built by a test (on "fresh" handles)
  // got these very channels, and retiring it reclaimed the fixtures' engine
  // objects for good: every later rebuild on them was torn down again as it
  // was made (a segfault in a later suite, depending on the order the
  // tests ran in). Taken up front, they are never issued to anyone else.
  //
  // Taken as unavailable and for no database: nothing counts them as live
  // until a fixture builds its context there (an early SDK call on a live
  // channel 0 would build a placeholder that poisons the GnuPG fixture), and
  // that build registers the channel as its own, as it always did.
  for (const auto channel : {kGpgChannelForUnitTest, kRpgpChannelForUnitTest}) {
    if (LookupChannelHandle(channel).state != ChannelHandleState::kUNKNOWN) {
      continue;
    }
    RegisterChannelHandle(channel, QString(), false,
                          kUnitTestChannelGeneration);
  }

  // The engine suite's channels the same way, but already for the database
  // its fixture opens there: a slot is only ever handed to the database it
  // was registered for.
  for (const auto channel : {kEngineTestGnupgChannel, kEngineTestRpgpChannel}) {
    if (LookupChannelHandle(channel).state != ChannelHandleState::kUNKNOWN) {
      continue;
    }
    RegisterChannelHandle(channel, EngineTestDatabaseId(channel), false,
                          kUnitTestChannelGeneration);
  }
}

}  // namespace

auto ExecuteAllTestCase(GpgFrontendContext args) -> int {
  SetupGlobalTestEnv();
  ReserveUnitTestChannels();

  testing::InitGoogleTest(&args.argc, args.argv);
  return RUN_ALL_TESTS();
}

auto ExecuteAllTestCaseOffMainThread(GpgFrontendContext args) -> int {
  auto result = 1;
  QEventLoop looper;

  auto* task = new Thread::Task(
      [&result, args](const DataObjectPtr&) -> int {
        result = ExecuteAllTestCase(args);
        return 0;
      },
      "unit-test", TransferParams());

  QObject::connect(task, &Thread::Task::SignalTaskEnd, &looper,
                   &QEventLoop::quit);

  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_Default)
      ->PostTask(task);

  looper.exec();
  return result;
}

auto WaitFor(std::function<bool()> cond, int timeout_ms) -> bool {
  QEventLoop loop;
  QTimer timer;
  timer.setSingleShot(true);

  bool matched = false;

  QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);

  QTimer check_timer;
  check_timer.setInterval(20);

  QObject::connect(&check_timer, &QTimer::timeout, [&]() {
    if (cond()) {
      matched = true;
      loop.quit();
    }
  });

  timer.start(timeout_ms);
  check_timer.start();

  if (cond()) {
    matched = true;
  } else {
    loop.exec();
  }

  return matched;
}

auto RunWithin(std::function<bool()> op, int timeout_ms)
    -> std::optional<bool> {
  auto task = std::make_shared<std::packaged_task<bool()>>(std::move(op));
  auto future = task->get_future();

  // Detached, so a hung operation (e.g. a stuck gpg subprocess) is bounded by
  // the timeout instead of hanging the whole run.
  std::thread([task]() { (*task)(); }).detach();

  if (future.wait_for(std::chrono::milliseconds(timeout_ms)) !=
      std::future_status::ready) {
    // The operation is still running, and it holds references into the
    // caller's frame (ASSERT_OP_WITHIN captures by reference). Returning would
    // let the test unwind that frame under it and corrupt whatever the next
    // test puts there, so the run ends here, loudly: the test runner reports
    // the abort as a crash.
    std::fprintf(stderr,
                 "RunWithin: the operation did not finish within %d ms and is "
                 "still running; aborting the test program\n",
                 timeout_ms);
    std::fflush(stderr);
    std::abort();
  }
  return future.get();
}

auto RunOperationWithin(const std::function<void(GFOperationCallback)>& start,
                        int timeout_ms) -> OperationOutcome {
  auto promise = std::make_shared<std::promise<OperationOutcome>>();
  auto future = promise->get_future();
  auto reported = std::make_shared<std::atomic_bool>(false);

  start([promise, reported](GFError err, DataObjectPtr object) {
    // A second report would throw from set_value; the first one is the answer.
    if (reported->exchange(true)) return;
    promise->set_value({err, std::move(object)});
  });

  if (future.wait_for(std::chrono::milliseconds(timeout_ms)) !=
      std::future_status::ready) {
    std::fprintf(stderr,
                 "RunOperationWithin: the operation did not report within %d "
                 "ms and is still running; aborting the test program\n",
                 timeout_ms);
    std::fflush(stderr);
    std::abort();
  }
  return future.get();
}

auto AllEnginesRequired() -> bool {
  return qEnvironmentVariableIsSet("GF_REQUIRE_ALL_ENGINES") ||
         qEnvironmentVariableIsSet("CI");
}

void RemoveAllKeyGroups(int channel) {
  auto& groups = KeyGroupRepository::GetInstance(channel);
  for (const auto& group : groups.Fetch()) {
    if (group != nullptr) groups.Remove(group->ID());
  }
}

auto RunWithTimeout(std::function<bool()> op, int timeout_ms) -> bool {
  return RunWithin(std::move(op), timeout_ms).value_or(false);
}

auto PollUntil(const std::function<bool()>& cond, int timeout_ms) -> bool {
  QElapsedTimer clock;
  clock.start();
  while (!cond()) {
    if (clock.elapsed() >= timeout_ms) return false;
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  return true;
}

void RunOnMainThread(const std::function<void()>& op) {
  auto* app = QCoreApplication::instance();

  // A blocking queued call onto our own thread would deadlock, and a test may
  // well already be there (e.g. when driven from a signal handler).
  if (app == nullptr || QThread::currentThread() == app->thread()) {
    op();
    return;
  }

  QMetaObject::invokeMethod(app, op, Qt::BlockingQueuedConnection);
}

auto GenerateRandomString(size_t length) -> QString {
  const QString characters =
      "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
  std::random_device random_device;
  std::mt19937 generator(random_device());
  std::uniform_int_distribution<> distribution(0, characters.size() - 1);

  QString random_string;
  for (size_t i = 0; i < length; ++i) {
    random_string += characters[distribution(generator)];
  }

  return random_string;
}

auto MakeFixtureKeyringDir() -> QString {
  // Held until static destruction, which comes after the shutdown that closes
  // the contexts using them; a QTemporaryDir removes what it holds.
  static std::vector<std::unique_ptr<QTemporaryDir>> dirs;

  auto dir = std::make_unique<QTemporaryDir>(QDir::tempPath() +
                                             u"/gf-test-keyring-XXXXXX"_s);
  if (!dir->isValid()) {
    LOG_E() << "cannot make a fixture keyring directory:" << dir->errorString();
    return {};
  }

  const auto path = QDir(dir->path()).canonicalPath();
  dirs.push_back(std::move(dir));
  LOG_D() << "db path of unit test: " << path;
  return path;
}

auto ImportFixtureKeys(const QString& resource_dir, int channel)
    -> std::optional<QStringList> {
  const auto key_files = QDir(resource_dir).entryList(QDir::Files);
  if (key_files.isEmpty()) {
    LOG_E() << "no fixture key file in" << resource_dir;
    return std::nullopt;
  }

  QStringList fingerprints;
  bool failed = false;
  for (const auto& key_file : key_files) {
    auto [success, gf_buffer] =
        ReadFileGFBuffer(resource_dir + u"/"_s + key_file);
    if (!success) {
      LOG_E() << "cannot read fixture key file:" << key_file;
      failed = true;
      continue;
    }

    const auto info =
        KeyImportExportOperation::GetInstance(channel).ImportKey(gf_buffer);
    if (info == nullptr) {
      LOG_E() << "cannot import fixture key file:" << key_file;
      failed = true;
      continue;
    }

    for (const auto& key : info->imported_keys) {
      // Told, not fatal: what a key the engine refuses means is up to the
      // tests that use it.
      if (!key.error.Ok()) {
        LOG_E() << "fixture key not imported:" << key.fpr;
        continue;
      }
      fingerprints << key.fpr;
    }
  }

  AbstractKeyRepository::GetInstance(channel).FlushCache();
  AbstractKeyRepository::GetInstance(channel).Fetch();
  if (failed) return std::nullopt;
  return fingerprints;
}

auto GetTempFilePath() -> QString {
  return QDir::tempPath() + "/" + QUuid::createUuid().toString() + ".data";
}

}  // namespace GpgFrontend::Test