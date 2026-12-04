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

#include <QNetworkProxy>

#include "GpgFrontendTest.h"
#include "ui/GpgFrontendUIInit.h"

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

}  // namespace GpgFrontend::Test
