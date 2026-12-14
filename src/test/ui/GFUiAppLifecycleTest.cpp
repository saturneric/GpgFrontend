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

#include <QEventLoop>
#include <QTimer>
#include <csignal>

#include "GpgFrontendTest.h"
#include "core/GFConstants.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/model/KeyDatabaseInfo.h"
#include "plat/common/PlatformProcess.h"
#include "ui/GpgFrontendUIInit.h"
#include "ui/dialog/settings/SettingsKeyDatabases.h"
#include "ui/function/ApplicationRestart.h"
#include "ui/function/OpenPGPEnvGuard.h"

namespace GpgFrontend::Test {

// "System Default" asks the system for its proxy. Mapped to an application
// proxy of type DefaultProxy it meant no proxy at all: every connection went
// direct while the settings said otherwise.
TEST(ApplicationProxyTest, SystemDefaultUsesTheSystemConfiguration) {
  EXPECT_FALSE(
      UI::ApplicationProxyFromSettings(true, "System Default", {}, 0, {}, {})
          .has_value());
}

TEST(ApplicationProxyTest, AnExplicitProxyIsUsedAsGiven) {
  const auto proxy = UI::ApplicationProxyFromSettings(
      true, "Socks5", "proxy.example", 1080, "user", "secret");
  ASSERT_TRUE(proxy.has_value());
  EXPECT_EQ(proxy->type(), QNetworkProxy::Socks5Proxy);
  EXPECT_EQ(proxy->hostName(), "proxy.example");
  EXPECT_EQ(proxy->port(), 1080);
  EXPECT_EQ(proxy->user(), "user");
  EXPECT_EQ(proxy->password(), "secret");

  const auto http =
      UI::ApplicationProxyFromSettings(true, "HTTP", "h", 8080, {}, {});
  ASSERT_TRUE(http.has_value());
  EXPECT_EQ(http->type(), QNetworkProxy::HttpProxy);
}

TEST(ApplicationProxyTest, NoProxyWhenItIsTurnedOff) {
  const auto proxy =
      UI::ApplicationProxyFromSettings(false, "System Default", {}, 0, {}, {});
  ASSERT_TRUE(proxy.has_value());
  EXPECT_EQ(proxy->type(), QNetworkProxy::NoProxy);
}

// The proxy password was plain text in config.ini. It is now in the encrypted
// settings objects, and one an older version left in the file moves there.
TEST(ApplicationProxyTest, ThePasswordLeavesTheSettingsFile) {
  auto settings = GetSettings();
  SettingItems::kProxyPassword.Write(settings, "old secret");
  settings.sync();

  EXPECT_EQ(UI::StoredProxyPassword(), "old secret");
  settings.sync();
  EXPECT_FALSE(settings.contains(SettingItems::kProxyPassword.key));
  EXPECT_EQ(UI::StoredProxyPassword(), "old secret");

  UI::StoreProxyPassword("new secret");
  EXPECT_EQ(UI::StoredProxyPassword(), "new secret");
  settings.sync();
  EXPECT_FALSE(settings.contains(SettingItems::kProxyPassword.key));

  UI::StoreProxyPassword({});
  EXPECT_TRUE(UI::StoredProxyPassword().isEmpty());
}

// The environment guard used to say "restart" as soon as Retry was clicked,
// even when the restart was then refused (a temporary profile), and the
// launcher went round anyway, ending the temporary profile. It now says so
// only for a leave that is actually under way.
TEST(ApplicationRestartTest, NoRestartIsPendingUnlessALeaveWasAskedFor) {
  EXPECT_FALSE(UI::PendingApplicationExit().has_value());
  EXPECT_FALSE(UI::IsApplicationNeedRestart());
}

// An external database pointed at another folder is another database: its
// groups and categories are filed under the id and must not follow the entry.
TEST(KeyDatabaseRepointTest, ANewFolderGetsANewId) {
  KeyDatabaseInfo info;
  info.id = "external-db";
  info.path = "/srv/keys/a";

  EXPECT_EQ(UI::RepointedKeyDatabaseId(info, "/srv/keys/a"), info.id);
  EXPECT_EQ(UI::RepointedKeyDatabaseId(info, "/srv/keys/a/"), info.id);

  const auto other = UI::RepointedKeyDatabaseId(info, "/srv/keys/b");
  EXPECT_FALSE(other.isEmpty());
  EXPECT_NE(other, info.id);
  EXPECT_NE(other, QString::fromLatin1(kDefaultKeyDatabaseId));
}

#ifdef Q_OS_UNIX
// SIGTERM, from a logout or `kill`, becomes a request on the event loop, so
// the profile is given back in order; a second one acts as before.
TEST(TerminationRequestTest, ASignalBecomesARequestOnTheLoop) {
  struct sigaction current{};
  ASSERT_EQ(sigaction(SIGTERM, nullptr, &current), 0);
  if (current.sa_handler == SIG_IGN) {
    GTEST_SKIP() << "SIGTERM is ignored in this process";
  }

  QObject context;
  QEventLoop loop;
  int requests = 0;
  ASSERT_TRUE(UI::InstallTerminationRequestHandler(&context, [&]() {
    ++requests;
    loop.quit();
  }));
  const auto remove =
      qScopeGuard([]() { UI::RemoveTerminationRequestHandler(); });

  // One at a time.
  EXPECT_FALSE(UI::InstallTerminationRequestHandler(&context, []() {}));

  QTimer::singleShot(5000, &loop, &QEventLoop::quit);
  ASSERT_EQ(raise(SIGTERM), 0);
  loop.exec();
  EXPECT_EQ(requests, 1);

  // Handed back after the first request.
  struct sigaction after{};
  ASSERT_EQ(sigaction(SIGTERM, nullptr, &after), 0);
  EXPECT_EQ(after.sa_handler, current.sa_handler);
}
#endif

}  // namespace GpgFrontend::Test
