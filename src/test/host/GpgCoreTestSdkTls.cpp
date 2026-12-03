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

#include <array>

#include "GpgFrontendTest.h"
#include "host/SdkTestContext.h"
#include "sdk/GFSDKBuffer.h"
#include "sdk/GFSDKBuffer.hpp"
#include "sdk/GFSDKHostApi.h"
#include "sdk/GFSDKTls.h"

/**
 * @file GpgCoreTestSdkTls.cpp
 * @brief Asking the system's certificate verifier, as a module does: always
 * granted, refuses what it cannot use, and never trusts a stranger.
 */

namespace GpgFrontend::Test {

namespace {

// Every desktop Host has a verifier, so a stranger is refused, not
// unanswered.
constexpr int kRefused = GF_TLS_VERDICT_NOT_TRUSTED;

}  // namespace

TEST(SdkTlsTest, EveryModuleMayAsk) {
  // No capabilities at all: reading the system's trust settings touches no
  // key, file or screen, so there is nothing to withhold.
  SdkTestContext context("com.example.tlstest.granted", 0);
  ASSERT_TRUE(context.live());
  ASSERT_NE(context.get()->host->tls, nullptr);
  EXPECT_NE(context.get()->host->tls->verify_server_chain, nullptr);
}

TEST(SdkTlsTest, AStrangerIsNeverTrusted) {
  SdkTestContext context("com.example.tlstest.stranger", 0);
  auto cert = GFBuf::Copy(context.get(), QByteArray("not a certificate"));
  const std::array<GFBufferView, 1> chain = {cert.View()};

  int verdict = -1;
  ASSERT_EQ(GFTlsVerifyServerChain(context.get(), chain.data(), chain.size(),
                                   "mail.example.org", &verdict),
            0);
  EXPECT_EQ(verdict, kRefused);
}

TEST(SdkTlsTest, UnusableArgumentsAreRefused) {
  SdkTestContext context("com.example.tlstest.arguments", 0);
  auto cert = GFBuf::Copy(context.get(), QByteArray("x"));
  const std::array<GFBufferView, 1> chain = {cert.View()};
  int verdict = -1;

  EXPECT_EQ(GFTlsVerifyServerChain(context.get(), nullptr, 1, "h", &verdict),
            -1);
  EXPECT_EQ(
      GFTlsVerifyServerChain(context.get(), chain.data(), 0, "h", &verdict),
      -1);
  EXPECT_EQ(
      GFTlsVerifyServerChain(context.get(), chain.data(), 1, nullptr, &verdict),
      -1);
  EXPECT_EQ(
      GFTlsVerifyServerChain(context.get(), chain.data(), 1, "", &verdict), -1);
  EXPECT_EQ(
      GFTlsVerifyServerChain(context.get(), chain.data(), 1, "h", nullptr), -1);

  // Longer than any DNS name.
  const QByteArray long_host(300, 'a');
  EXPECT_EQ(GFTlsVerifyServerChain(context.get(), chain.data(), 1,
                                   long_host.constData(), &verdict),
            -1);

  // A null handle is a refusal, never a shorter chain.
  const std::array<GFBufferView, 2> holed = {cert.View(), nullptr};
  EXPECT_EQ(GFTlsVerifyServerChain(context.get(), holed.data(), holed.size(),
                                   "h", &verdict),
            -1);

  // Refused calls leave no verdict a caller could mistake for an answer.
  EXPECT_EQ(verdict, GF_TLS_VERDICT_UNAVAILABLE);
}

TEST(SdkTlsTest, NoContextMeansNoVerdict) {
  int verdict = -1;
  EXPECT_EQ(GFTlsVerifyServerChain(nullptr, nullptr, 0, "h", &verdict), -1);
  EXPECT_EQ(verdict, GF_TLS_VERDICT_UNAVAILABLE);
}

}  // namespace GpgFrontend::Test
