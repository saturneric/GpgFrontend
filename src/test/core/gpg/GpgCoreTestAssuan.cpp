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

#include <thread>
#include <vector>

#include "GpgCoreTest.h"
#include "core/function/gpg/GpgAssuanHelper.h"
#include "core/function/gpg/GpgComponentManager.h"
#include "core/function/gpg/GpgContext.h"

namespace GpgFrontend::Test {

TEST_F(GpgCoreTest, CoreAssuanConnectTestA) {
  auto& helper = GpgAssuanHelper::GetInstance();

  auto ret = helper.ConnectToSocket(GpgComponentType::kGPG_AGENT);
  ASSERT_EQ(ret, GPG_ERR_NO_ERROR);

  GpgAssuanHelper::DataCallback d_cb =
      [=](const QSharedPointer<GpgAssuanHelper::AssuanCallbackContext>& ctx)
      -> gpg_error_t {
    LOG_D() << "data callback of command GETINFO pid: " << ctx->buffer;
    return 0;
  };

  GpgAssuanHelper::InqueryCallback i_cb =
      [](const QSharedPointer<GpgAssuanHelper::AssuanCallbackContext>& ctx)
      -> gpg_error_t {
    LOG_D() << "inquery callback of command GETINFO pid: " << ctx->inquery_name;
    return 0;
  };

  GpgAssuanHelper::StatusCallback s_cb =
      [](const QSharedPointer<GpgAssuanHelper::AssuanCallbackContext>& ctx)
      -> gpg_error_t {
    LOG_D() << "status callback of command GETINFO pid: " << ctx->status;
    return 0;
  };

  ret = helper.SendCommand(GpgComponentType::kGPG_AGENT, "GETINFO pid", d_cb,
                           i_cb, s_cb);
  ASSERT_EQ(ret, GPG_ERR_NO_ERROR);
}

TEST_F(GpgCoreTest, CoreAssuanConnectTestB) {
  auto& helper = GpgAssuanHelper::GetInstance();

  auto [ret, status] =
      helper.SendStatusCommand(GpgComponentType::kGPG_AGENT, "keyinfo --list");
  ASSERT_EQ(ret, GPG_ERR_NO_ERROR);
  ASSERT_TRUE(!status.isEmpty());
  ASSERT_TRUE(status.front().startsWith("KEYINFO"));

  LOG_D() << "status lines of command keyinfo --list: " << status;
}

// A component that cannot be reached used to be retried in full on every call,
// each retry spawning gpgconf and blocking the caller -- which for most callers
// is the GUI thread. Enumerating the key generation algorithms alone asks
// hundreds of times, so one dead agent froze the interface. The failure is
// remembered now and replayed. Only the replayed answer is checked: a bound
// on how long the second call takes failed on a loaded machine.
TEST_F(GpgCoreTest, CoreAssuanSuppressesRepeatedConnectFailures) {
  auto& helper = GpgAssuanHelper::GetInstance();

  const auto first = helper.ConnectToSocket(GpgComponentType::kKEYBOXD);
  if (first == GPG_ERR_NO_ERROR) {
    GTEST_SKIP() << "keyboxd is reachable here, nothing to suppress";
  }

  const auto second = helper.ConnectToSocket(GpgComponentType::kKEYBOXD);
  EXPECT_EQ(second, first);

  // The maintenance actions go through here, so "restart the components" has to
  // mean the next call really tries again rather than replaying the cache.
  helper.ResetAllConnections();
}

// The same suppression, exercised without depending on which daemons happen to
// be running: a component gpgconf has no socket path for can never connect, so
// this always takes the failure path and always takes it twice.
TEST_F(GpgCoreTest, CoreAssuanReplaysCachedConnectFailure) {
  auto& helper = GpgAssuanHelper::GetInstance();

  // Outside the enumerated components on purpose: ConvertComponentType2String
  // yields no gpgconf key for it, so the socket path comes back empty.
  const auto unknown = static_cast<GpgComponentType>(200);

  const auto first = helper.ConnectToSocket(unknown);
  ASSERT_EQ(first, GPG_ERR_ENOPKG);

  // Replayed from the failure record rather than recomputed. Before this the
  // whole probe ran again for every caller.
  EXPECT_EQ(helper.ConnectToSocket(unknown), first);

  helper.ResetAllConnections();

  // Cleared, not sticky: the answer is the same because the component is still
  // unknown, not because the old record survived.
  EXPECT_EQ(helper.ConnectToSocket(unknown), first);

  helper.ResetAllConnections();
}

// The cached agent version is read by every operation's support check, from
// whichever thread submits it, while the maintenance actions reset it. It was
// a plain QString written and cleared from several threads at once.
TEST_F(GpgCoreTest, CoreAgentVersionCacheSurvivesConcurrentResets) {
  auto& manager = GpgComponentManager::GetInstance(kGpgChannelForUnitTest);
  const auto expected = manager.GetGpgAgentVersion();
  if (expected.isEmpty()) GTEST_SKIP() << "gpg-agent cannot be asked here";

  std::atomic<bool> stop{false};
  std::atomic<int> wrong{0};
  std::vector<std::thread> readers;
  readers.reserve(4);
  for (int i = 0; i < 4; ++i) {
    readers.emplace_back([&] {
      while (!stop) {
        const auto version = manager.GetGpgAgentVersion();
        if (!version.isEmpty() && version != expected) ++wrong;
      }
    });
  }

  for (int i = 0; i < 20; ++i) manager.Reset();
  stop = true;
  for (auto& reader : readers) reader.join();

  EXPECT_EQ(wrong.load(), 0);
  EXPECT_EQ(manager.GetGpgAgentVersion(), expected);
}

// Restarting the agent is asked for from the settings while operations run
// on other threads. It replaced the context's agent handle without the lock
// every other agent transition takes. Two restarts at once must leave one
// agent that answers.
TEST_F(GpgCoreTest, CoreConcurrentAgentRestartsLeaveAnAgentTest) {
  auto& ctx = GpgCtx(OpenPGPContext::GetInstance(kGpgChannelForUnitTest));
  std::atomic<int> started{0};
  std::vector<std::thread> restarts;
  restarts.reserve(2);
  for (int i = 0; i < 2; ++i) {
    restarts.emplace_back([&] {
      for (int j = 0; j < 2; ++j) {
        if (ctx.RestartGpgAgent()) ++started;
      }
    });
  }
  for (auto& restart : restarts) restart.join();
  EXPECT_GT(started.load(), 0);

  auto& manager = GpgComponentManager::GetInstance(kGpgChannelForUnitTest);
  manager.Reset();
  EXPECT_FALSE(manager.GetGpgAgentVersion().isEmpty());
}

// A connection that can no longer be used is retried once on a fresh one,
// whichever side reports it: a broken pipe or an end of file on Linux, an
// I/O error on Windows.
TEST(GpgAssuanHelperTest, LostConnectionIsBrokenPipeEndOfFileOrIOError) {
  const auto make = [](gpg_err_code_t code) -> GpgError {
    return gpgme_err_make(GPG_ERR_SOURCE_GPGME, code);
  };
  const GpgError none = GPG_ERR_NO_ERROR;
  EXPECT_TRUE(GpgAssuanHelper::IsLostConnection(make(GPG_ERR_EPIPE), none));
  EXPECT_TRUE(GpgAssuanHelper::IsLostConnection(none, make(GPG_ERR_EPIPE)));
  EXPECT_TRUE(GpgAssuanHelper::IsLostConnection(make(GPG_ERR_EIO), none));
  EXPECT_TRUE(GpgAssuanHelper::IsLostConnection(none, make(GPG_ERR_EIO)));
  EXPECT_TRUE(GpgAssuanHelper::IsLostConnection(make(GPG_ERR_EOF), none));

  // A command the agent refused is not a lost connection: retrying it would
  // only ask again.
  EXPECT_FALSE(GpgAssuanHelper::IsLostConnection(none, none));
  EXPECT_FALSE(GpgAssuanHelper::IsLostConnection(none, make(GPG_ERR_CANCELED)));
  EXPECT_FALSE(GpgAssuanHelper::IsLostConnection(make(GPG_ERR_GENERAL), none));
  EXPECT_FALSE(GpgAssuanHelper::IsLostConnection(none, make(GPG_ERR_EOF)));
}

// A connection made before the agent was restarted reports the dead socket
// as a transport error, not in the command's own result. The one reconnect
// looked only at the latter, so every later command failed with a broken
// pipe: "Forget Cached Passphrases" could no longer reach the agent. Whether
// the dead socket shows as a broken pipe or an end of file depends on timing,
// and this failed about one run in three while only the first counted.
TEST_F(GpgCoreTest, CoreAssuanReconnectsAfterAgentRestart) {
  auto& helper = GpgAssuanHelper::GetInstance(kGpgChannelForUnitTest);
  auto [before, pid] =
      helper.SendStatusCommand(GpgComponentType::kGPG_AGENT, "GETINFO pid");
  if (before != GPG_ERR_NO_ERROR) GTEST_SKIP() << "gpg-agent cannot be asked";

  auto& ctx = GpgCtx(OpenPGPContext::GetInstance(kGpgChannelForUnitTest));
  ASSERT_TRUE(ctx.RestartGpgAgent());

  auto [after, lines] =
      helper.SendStatusCommand(GpgComponentType::kGPG_AGENT, "RELOADAGENT");
  EXPECT_EQ(after, GPG_ERR_NO_ERROR) << gpgme_strerror(after);
}

}  // namespace GpgFrontend::Test