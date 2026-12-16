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

#include <QByteArray>

#include "GpgFrontendTest.h"
#include "core/GpgCoreEngineTest.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGenerationOperation.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/model/DataObject.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "host/SdkTestContext.h"
#include "sdk/GFSDKGpg.h"
#include "sdk/GFSDKGpgList.h"

namespace GpgFrontend::Test {

namespace {

/// One granted context for this file, minted the way the module loader
/// mints one. Process-lifetime on purpose: a grant is retired, never
/// freed, so that a stale caller is refused rather than following a
/// dangling pointer.
auto Ctx() -> GFSDKContext* {
  static SdkTestContext context("com.example.sdk.keybrief");
  return context.get();
}

}  // namespace

// No SDK argument is ever consumed: every string a module passes in is
// borrowed and stays the caller's to free (see GFModuleMemory.h).
//
// GFGpgFindKeysByEmail borrows, and once did not: it ran its argument through
// GFUnStrDup, which released memory the caller still owned and had not
// allocated through the secure allocator. The result was heap corruption inside
// free() the moment the Security tab looked up a key. These tests pin the
// borrow down so the distinction cannot quietly flip again.

TEST(SdkKeyBriefTest, ARejectedAddressIsStillNotTakenOwnershipOf) {
  // Deliberately a buffer this test owns, from the ordinary heap rather than
  // the SDK's secure allocator -- exactly what a module hands in.
  //
  // The address is whitespace, so the call is rejected before it ever reaches
  // the key repository: this pins the borrow without needing a working engine,
  // which the sharded runs do not have. It still catches the original bug,
  // because that one released the argument on the very first line, ahead of
  // every validity check.
  QByteArray address("   ");
  const QByteArray original = address;

  GFGpgKeyBriefListRef briefs = nullptr;
  EXPECT_EQ(GFGpgFindKeys(Ctx(), 0, address.constData(), &briefs), -1);
  EXPECT_EQ(address, original);

  // Still the caller's to hand over again.
  EXPECT_EQ(GFGpgFindKeys(Ctx(), 0, address.constData(), &briefs), -1);
  EXPECT_EQ(address, original);
}

// On the engine fixture's own channels, which always have an engine: on
// channel 0, which unit-test mode never opens, this skipped in every run.
TEST_P(GpgCoreEngineTest, SdkLookupDoesNotTakeOwnershipOfTheAddress) {
  // Deliberately a buffer this test owns, allocated by the ordinary heap rather
  // than the SDK's allocator -- exactly what a module passes in.
  QByteArray address = QByteArray("nobody-") + QByteArray(32, 'a') +
                       QByteArray("@example.invalid");
  const QByteArray original = address;

  GFGpgKeyBriefListRef briefs = nullptr;
  ASSERT_EQ(GFGpgFindKeys(Ctx(), Channel(), address.constData(), &briefs), 0);
  const auto count = GFGpgKeyBriefCount(Ctx(), briefs);

  // The caller's buffer must come back untouched and still be its own to use.
  EXPECT_EQ(address, original);

  // And it must survive a second lookup: under the ownership bug the first call
  // had already released it.
  GFGpgKeyBriefListRef again = nullptr;
  ASSERT_EQ(GFGpgFindKeys(Ctx(), Channel(), address.constData(), &again), 0);
  EXPECT_EQ(GFGpgKeyBriefCount(Ctx(), again), count);
  EXPECT_EQ(address, original);

  // One release per list, no count to pass back.
  GFGpgKeyBriefRelease(Ctx(), briefs);
  GFGpgKeyBriefRelease(Ctx(), again);
}

// On the engine fixture's own channels, which always have an engine: on
// channel 0, which unit-test mode never opens, this skipped in every run.
TEST_P(GpgCoreEngineTest, SdkAnAddressThatMatchesNothingIsNotAnError) {
  GFGpgKeyBriefListRef briefs = nullptr;
  EXPECT_EQ(GFGpgFindKeys(Ctx(), Channel(), "nobody@example.invalid", &briefs),
            0);
  ASSERT_NE(briefs, nullptr) << "an empty result is still an owned list";
  EXPECT_EQ(GFGpgKeyBriefCount(Ctx(), briefs), 0U);

  // Releasing the empty list is legal, and so is releasing nothing at all.
  GFGpgKeyBriefRelease(Ctx(), briefs);
  GFGpgKeyBriefRelease(Ctx(), nullptr);
}

// One key by what names it. The row is always the key's own, even when a
// subkey is named, and sign_usable answers for what was named.
TEST_P(GpgCoreEngineTest, SdkKeyBriefOfNamesTheKeyAndAnswersForTheSubkey) {
  const auto key = GenerateFullKey("sdk_key_brief_of");
  ASSERT_NE(key, nullptr);
  const auto subkeys = key->SubKeys();
  ASSERT_GE(subkeys.size(), 2);
  // The primary signs; the second is the encryption subkey.
  const auto& encryption = subkeys.at(1);
  ASSERT_FALSE(encryption.IsHasSignCap());

  const auto of = [this](const QString& spec) {
    GFGpgKeyBriefListRef list = nullptr;
    const auto ret =
        GFGpgKeyBriefOf(Ctx(), Channel(), spec.toUtf8().constData(), &list);
    QList<GFGpgKeyBriefRow> rows;
    if (ret == 0) {
      for (size_t i = 0; i < GFGpgKeyBriefCount(Ctx(), list); ++i) {
        rows.append(*GFGpgKeyBriefAt(Ctx(), list, i));
      }
    }
    // Copied by value above: the strings die with the list, so only the
    // integers are read after this point.
    GFGpgKeyBriefRelease(Ctx(), list);
    return std::make_pair(ret, rows);
  };

  for (const auto& spec : {key->Fingerprint(), key->ID()}) {
    const auto [ret, rows] = of(spec);
    ASSERT_EQ(ret, 0) << spec.toStdString();
    ASSERT_EQ(rows.size(), 1) << spec.toStdString();
    EXPECT_EQ(rows.front().has_secret, 1);
    EXPECT_EQ(rows.front().sign_usable, 1);
    EXPECT_EQ(rows.front().can_sign, 1);
  }

  // The encryption subkey, by its own fingerprint and as a picker names it:
  // still one row for the key, and it cannot sign.
  for (const auto& spec :
       {encryption.Fingerprint(), encryption.Fingerprint() + u'!'}) {
    GFGpgKeyBriefListRef list = nullptr;
    ASSERT_EQ(
        GFGpgKeyBriefOf(Ctx(), Channel(), spec.toUtf8().constData(), &list), 0);
    ASSERT_EQ(GFGpgKeyBriefCount(Ctx(), list), 1U) << spec.toStdString();
    const auto* row = GFGpgKeyBriefAt(Ctx(), list, 0);
    ASSERT_NE(row, nullptr);
    EXPECT_EQ(QString::fromUtf8(row->fingerprint), key->Fingerprint());
    EXPECT_EQ(row->has_secret, 1);
    EXPECT_EQ(row->sign_usable, 0) << "an encryption subkey cannot sign";
    GFGpgKeyBriefRelease(Ctx(), list);
  }

  // The primary named as a subkey signs.
  {
    const auto [ret, rows] = of(key->Fingerprint() + u'!');
    ASSERT_EQ(ret, 0);
    ASSERT_EQ(rows.size(), 1);
    EXPECT_EQ(rows.front().sign_usable, 1);
  }

  // Not here is an answer, not an error.
  {
    const auto [ret, rows] = of(QString(40, u'0'));
    EXPECT_EQ(ret, 0);
    EXPECT_TRUE(rows.isEmpty());
  }

  DeleteKey(key);
}

// A v6 key: a 64-digit fingerprint, and a key ID that is its left 16 digits.
// Only the rPGP engine makes v6 keys.
TEST_P(GpgCoreEngineTest, SdkKeyBriefOfReadsAV6Key) {
  if (GetParam().engine != OpenPGPEngine::kRPGP) {
    GTEST_SKIP() << "only the rPGP engine makes v6 keys";
  }
  auto& repo = GpgKeyRepository::GetInstance(Channel());
  auto p_info = QSharedPointer<KeyGenerateInfo>::create();
  p_info->SetName("sdk_key_brief_v6");
  p_info->SetEmail("sdk_key_brief_v6@gpgfrontend.bktus.com");
  p_info->SetAlgo(PickPrimaryAlgo());
  p_info->SetKeyVersion(6);
  p_info->SetNonExpired(true);
  p_info->SetNonPassPhrase(true);
  auto e_info = QSharedPointer<KeyGenerateInfo>::create(true);
  e_info->SetAlgo(PickEncryptionSubAlgo());
  e_info->SetNonExpired(true);
  e_info->SetNonPassPhrase(true);
  auto [err, data] =
      KeyGenerationOperation::GetInstance(Channel()).GenerateKeyWithSubkeySync(
          p_info, e_info);
  ASSERT_TRUE(err.Ok());
  repo.FlushKeyCache();
  const auto key = repo.GetKeyPtr(
      ExtractParams<GpgGenerateKeyResult>(data, 0).GetFingerprint());
  ASSERT_NE(key, nullptr);
  ASSERT_EQ(key->KeyVersion(), 6);
  ASSERT_EQ(key->Fingerprint().size(), 64);
  const auto subkeys = key->SubKeys();
  ASSERT_GE(subkeys.size(), 2);
  const auto encryption = subkeys.at(1).Fingerprint();

  // {spec, sign_usable}
  const QList<std::pair<QString, int>> specs = {
      {key->Fingerprint(), 1},        {key->Fingerprint().left(16), 1},
      {key->Fingerprint() + u'!', 1}, {encryption, 0},
      {encryption + u'!', 0},
  };
  for (const auto& [spec, sign_usable] : specs) {
    GFGpgKeyBriefListRef list = nullptr;
    ASSERT_EQ(
        GFGpgKeyBriefOf(Ctx(), Channel(), spec.toUtf8().constData(), &list), 0)
        << spec.toStdString();
    ASSERT_EQ(GFGpgKeyBriefCount(Ctx(), list), 1U) << spec.toStdString();
    const auto* row = GFGpgKeyBriefAt(Ctx(), list, 0);
    ASSERT_NE(row, nullptr);
    EXPECT_EQ(QString::fromUtf8(row->fingerprint), key->Fingerprint());
    EXPECT_EQ(QString::fromUtf8(row->key_id), key->Fingerprint().left(16));
    EXPECT_EQ(row->has_secret, 1);
    EXPECT_EQ(row->sign_usable, sign_usable) << spec.toStdString();
    GFGpgKeyBriefRelease(Ctx(), list);
  }

  DeleteKey(key);
}

TEST(SdkKeyBriefTest, KeyBriefOfRejectsAnUnusableSpec) {
  GFGpgKeyBriefListRef briefs = nullptr;
  EXPECT_EQ(GFGpgKeyBriefOf(Ctx(), 0, "ABCD", nullptr), -1);
  EXPECT_EQ(GFGpgKeyBriefOf(Ctx(), 0, nullptr, &briefs), -1);
  EXPECT_EQ(GFGpgKeyBriefOf(Ctx(), 0, "  ! ", &briefs), -1);
  EXPECT_EQ(briefs, nullptr);
}

TEST(SdkKeyBriefTest, MissingArgumentsAreRejectedRatherThanDereferenced) {
  GFGpgKeyBriefListRef briefs = nullptr;

  EXPECT_EQ(GFGpgFindKeys(Ctx(), 0, "someone@example.invalid", nullptr), -1);
  EXPECT_EQ(GFGpgFindKeys(Ctx(), 0, nullptr, &briefs), -1);
  EXPECT_EQ(GFGpgFindKeys(Ctx(), 0, "   ", &briefs), -1);

  // A rejected call must leave the out-parameter in the safe state it
  // promises, so the caller's cleanup path is always valid.
  EXPECT_EQ(briefs, nullptr);
}

}  // namespace GpgFrontend::Test
