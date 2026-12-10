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
#include <algorithm>
#include <array>

#include "GpgFrontendTest.h"
#include "core/GpgCoreEngineTest.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/module/ModuleSdkBridge.h"
#include "core/utils/GpgUtils.h"
#include "host/SdkTestContext.h"
#include "sdk/GFSDK.hpp"
#include "sdk/GFSDKBuffer.h"
#include "sdk/GFSDKBuffer.hpp"
#include "sdk/GFSDKGpg.h"
#include "sdk/GFSDKGpgList.h"
#include "sdk/GFSDKGpgResult.h"
#include "sdk/GFSDKGpgResult.hpp"

/**
 * @file GpgCoreTestSdkGpgResult.cpp
 * @brief The opaque gpg result handle's contract.
 *
 * The properties worth pinning are the ones the old struct-based API got
 * wrong: that a FAILED operation still hands back something owned (that is
 * where the explanation lives, and forgetting it is what leaked), that there
 * is nothing to free field by field, and that accessors are borrowed.
 */

namespace GpgFrontend::Test {

namespace {

/// One granted context for this file, minted the way the module loader
/// mints one. Process-lifetime on purpose: a grant is retired, never
/// freed, so that a stale caller is refused rather than following a
/// dangling pointer.
auto Ctx() -> GFSDKContext* {
  static SdkTestContext context("com.example.sdk.gpgresult");
  return context.get();
}

}  // namespace

TEST(SdkGpgResultTest, ANullOutParameterIsRejectedRatherThanDereferenced) {
  auto in = GFBuf::Copy(Ctx(), QByteArray("data"));

  EXPECT_LT(GFGpgDecrypt(Ctx(), 0, in.View(), nullptr), 0);
  EXPECT_LT(GFGpgVerify(Ctx(), 0, in.View(), nullptr, nullptr), 0);
  EXPECT_LT(GFGpgSign(Ctx(), 0, nullptr, 0, in.View(), 0, 1, nullptr), 0);
  EXPECT_LT(GFGpgEncrypt(Ctx(), 0, nullptr, 0, in.View(), 1, nullptr), 0);
  EXPECT_LT(GFGpgEncryptSymmetric(Ctx(), 0, in.View(), 1, nullptr), 0);
}

// A refused analysis used to return without touching the struct, so a caller
// freeing its parts freed whatever was on its stack; and the host wrote its
// own struct_size and every field whatever room the caller had.
// An import shares the module's bytes rather than copying them through an
// int, so it has no 2 GiB ceiling of its own; what it still refuses is a
// handle the module may not read, before anything is imported.
TEST(SdkGpgResultTest, AnImportFromAHandleTheModuleMayNotReadIsRefused) {
  SdkTestContext other("com.example.sdk.gpgresult.other");
  auto foreign = GFBuf::Copy(other.get(), QByteArray("data"));
  EXPECT_EQ(GFGpgImportKeys(Ctx(), 0, nullptr), -1);
  EXPECT_EQ(GFGpgImportKeys(Ctx(), 0, foreign.View()), -1);
}

TEST(SdkGpgResultTest, ARefusedAnalysisLeavesEveryPartNull) {
  static SdkTestContext no_gpg("com.example.sdk.gpgresult.nogpg",
                               GF_HOST_CAP_UI);
  auto* garbage = reinterpret_cast<char*>(0x1);
  GFGpgAnalysis a{sizeof(GFGpgAnalysis), garbage, garbage, garbage};
  EXPECT_LT(
      GFGpgAnalyseResult(no_gpg.get(), 0, GF_GPG_ANALYSE_ENCRYPT, 0,
                         "no-such-capsule", GF_GPG_ANALYSE_WANT_REPORT, &a),
      0);
  EXPECT_EQ(a.report, nullptr);
  EXPECT_EQ(a.cards, nullptr);
  EXPECT_EQ(a.info_json, nullptr);

  GFGpgAnalysis b{sizeof(GFGpgAnalysis), garbage, garbage, garbage};
  EXPECT_LT(GFGpgAnalyseResult(Ctx(), 0, 99, 0, "no-such-capsule",
                               GF_GPG_ANALYSE_WANT_REPORT, &b),
            0);
  EXPECT_EQ(b.report, nullptr);
  EXPECT_EQ(b.cards, nullptr);
  EXPECT_EQ(b.info_json, nullptr);

  // An older, shorter struct is written no further than its own size.
  struct Shorter {
    GFGpgAnalysis head;
    char* guard;
  };
  Shorter c{{offsetof(GFGpgAnalysis, cards), garbage, garbage, garbage},
            garbage};
  EXPECT_LT(GFGpgAnalyseResult(Ctx(), 0, 99, 0, "no-such-capsule",
                               GF_GPG_ANALYSE_WANT_REPORT, &c.head),
            0);
  EXPECT_EQ(c.head.report, nullptr);
  EXPECT_EQ(c.head.cards, garbage) << "beyond the caller's struct_size";
  EXPECT_EQ(c.head.struct_size, offsetof(GFGpgAnalysis, cards));
}

TEST(SdkGpgResultTest, ARefusedPrimaryUidLeavesEveryPartNull) {
  static SdkTestContext no_gpg("com.example.sdk.gpgresult.nogpg_uid",
                               GF_HOST_CAP_UI);
  auto* garbage = reinterpret_cast<GFBufferRef>(0x1);
  GFBufferRef name = garbage;
  GFBufferRef email = garbage;
  GFBufferRef comment = garbage;
  EXPECT_LT(
      GFGpgKeyPrimaryUid(no_gpg.get(), 0, "0000", &name, &email, &comment), 0);
  EXPECT_EQ(name, nullptr);
  EXPECT_EQ(email, nullptr);
  EXPECT_EQ(comment, nullptr);
}

// The contract that the old API broke by accident: a non-negative return
// ALWAYS means there is an owned result to release, failures included.
TEST(SdkGpgResultTest, ARejectedRequestStillHandsBackAnOwnedResult) {
  auto in = GFBuf::Copy(Ctx(), QByteArray("data"));

  GFGpgResultRef raw = nullptr;
  const auto ret = GFGpgEncrypt(Ctx(), 0, nullptr, 0, in.View(), 1, &raw);

  ASSERT_GE(ret, 0) << "no usable recipient is a request error, not a crash";
  ASSERT_NE(raw, nullptr) << "a non-negative return must yield a result";
  EXPECT_EQ(GFGpgResultStatusOf(Ctx(), raw), GF_GPG_BAD_REQUEST);

  // And it says why, rather than failing mutely.
  EXPECT_STRNE(GFGpgResultText(Ctx(), raw, GF_GPG_RESULT_TEXT_ERROR_STRING),
               "");

  GFGpgResultRelease(Ctx(), raw);
}

TEST(SdkGpgResultTest, AChannelNoContextWasOpenedOnIsARequestError) {
  // Refused before any key is looked up, so asking does not build a context
  // for it -- and refused as a request error, so the caller still gets a
  // result saying why.
  constexpr int kNeverIssued = 0x3fff0002;
  auto in = GFBuf::Copy(Ctx(), QByteArray("data"));
  const std::array<const char*, 1> ids = {"0123456789ABCDEF"};

  GFGpgResultRef raw = nullptr;
  ASSERT_GE(GFGpgEncrypt(Ctx(), kNeverIssued, ids.data(), ids.size(), in.View(),
                         1, &raw),
            0);
  ASSERT_NE(raw, nullptr);
  EXPECT_EQ(GFGpgResultStatusOf(Ctx(), raw), GF_GPG_BAD_REQUEST);
  EXPECT_STRNE(GFGpgResultText(Ctx(), raw, GF_GPG_RESULT_TEXT_ERROR_STRING),
               "");
  GFGpgResultRelease(Ctx(), raw);

  EXPECT_EQ(LookupChannelHandle(kNeverIssued).state,
            ChannelHandleState::kUNKNOWN);
}

TEST(SdkGpgResultTest, TheLedgerBalancesAcrossAFailedRequest) {
  const auto before = GFGpgResultOutstandingCount(Ctx());
  {
    auto in = GFBuf::Copy(Ctx(), QByteArray("data"));
    GFGpgResult r(Ctx());
    GFGpgEncrypt(Ctx(), 0, nullptr, 0, in.View(), 1, r.Out());
    EXPECT_EQ(GFGpgResultOutstandingCount(Ctx()), before + 1);
  }
  // The RAII wrapper reclaimed it on scope exit, error path and all.
  EXPECT_EQ(GFGpgResultOutstandingCount(Ctx()), before);
}

// What a key server returns is imported only where it names the requested key;
// an answer naming none of them imports nothing and says so.
TEST(SdkGpgResultTest, AMatchingImportOfNothingRequestedImportsNothing) {
  auto data = GFBuf::Copy(Ctx(), QByteArray("not a key at all"));
  int dropped = -1;
  // No list of wanted keys is a request error, on any channel.
  EXPECT_LT(GFGpgImportKeysMatching(Ctx(), 0, data.View(), nullptr, &dropped),
            0);
  EXPECT_EQ(dropped, 0);

  // Which keys are kept is pinned by the engine's own tests; here, only that
  // an answer naming none of them reaches the caller as -2, where a key
  // database is open to import into.
  const auto channel = GFGpgCurrentChannel(Ctx());
  if (channel < 0) return;
  EXPECT_EQ(GFGpgImportKeysMatching(Ctx(), channel, data.View(),
                                    "0123456789ABCDEF0123456789ABCDEF01234567",
                                    &dropped),
            -2);
}

TEST(SdkGpgResultTest, EveryAccessorToleratesANullHandle) {
  EXPECT_EQ(GFGpgResultStatusOf(Ctx(), nullptr), GF_GPG_BAD_REQUEST);
  EXPECT_EQ(GFGpgResultError(Ctx(), nullptr), 0U);
  EXPECT_EQ(GFGpgResultData(Ctx(), nullptr), nullptr);
  EXPECT_STREQ(GFGpgResultText(Ctx(), nullptr, GF_GPG_RESULT_TEXT_CAPSULE_ID),
               "");
  EXPECT_STREQ(GFGpgResultText(Ctx(), nullptr, GF_GPG_RESULT_TEXT_ERROR_STRING),
               "");
  EXPECT_STREQ(GFGpgResultText(Ctx(), nullptr, GF_GPG_RESULT_TEXT_HASH_ALGO),
               "");
  EXPECT_EQ(GFGpgResultTakeData(Ctx(), nullptr), nullptr);
  GFGpgResultRelease(Ctx(), nullptr);  // must not crash
}

TEST(SdkGpgResultTest, ADoubleReleaseIsDetectedRatherThanCorruptingTheHeap) {
  auto in = GFBuf::Copy(Ctx(), QByteArray("data"));
  GFGpgResultRef raw = nullptr;
  ASSERT_GE(GFGpgEncrypt(Ctx(), 0, nullptr, 0, in.View(), 1, &raw), 0);
  ASSERT_NE(raw, nullptr);

  const auto before = GFGpgResultOutstandingCount(Ctx());
  GFGpgResultRelease(Ctx(), raw);
  ASSERT_EQ(GFGpgResultOutstandingCount(Ctx()), before - 1);

  // Same policy as the buffer handle and as SecureMemoryAllocator: warn in
  // release, fail fast in debug. Decided from the registry, so the freed
  // block is never read to reach the verdict.
#ifdef DEBUG
  EXPECT_DEATH({ GFGpgResultRelease(Ctx(), raw); }, "");
#else
  GFGpgResultRelease(Ctx(), raw);
  EXPECT_EQ(GFGpgResultOutstandingCount(Ctx()), before - 1);
#endif
}

TEST(SdkGpgResultTest, MovingTheWrapperTransfersOwnershipExactlyOnce) {
  const auto before = GFGpgResultOutstandingCount(Ctx());
  {
    auto in = GFBuf::Copy(Ctx(), QByteArray("data"));
    GFGpgResult a(Ctx());
    GFGpgEncrypt(Ctx(), 0, nullptr, 0, in.View(), 1, a.Out());
    ASSERT_EQ(GFGpgResultOutstandingCount(Ctx()), before + 1);

    GFGpgResult b = std::move(a);
    EXPECT_FALSE(static_cast<bool>(a));
    EXPECT_TRUE(static_cast<bool>(b));
    EXPECT_EQ(GFGpgResultOutstandingCount(Ctx()), before + 1);
  }
  EXPECT_EQ(GFGpgResultOutstandingCount(Ctx()), before);
}

/* --- round trips that need a real engine -------------------------------- */

// On the engine fixture's own channels, which always have an engine: on
// channel 0, which unit-test mode never opens, this skipped in every run.
TEST_P(GpgCoreEngineTest, SdkASignRoundTripCarriesItsPayloadAndCapsule) {
  // Without a secret key this is a request or operation failure, not a crash;
  // either way the result must be owned, self-describing, and releasable.
  auto in = GFBuf::Copy(Ctx(), QByteArray("sign me"));
  GFGpgResult r(Ctx());
  const auto ret =
      GFGpgSign(Ctx(), Channel(), nullptr, 0, in.View(), 0, 1, r.Out());

  ASSERT_GE(ret, 0);
  ASSERT_TRUE(static_cast<bool>(r));
  EXPECT_NE(r.Status(), GF_GPG_OK) << "no signer was supplied";
  EXPECT_FALSE(r.ErrorString().isEmpty());
}

// Verification produces no payload -- the input IS the message -- so Data()
// must be empty rather than undefined.
// On the engine fixture's own channels, which always have an engine: on
// channel 0, which unit-test mode never opens, this skipped in every run.
TEST_P(GpgCoreEngineTest, SdkAVerifyResultCarriesNoPayload) {
  auto in = GFBuf::Copy(Ctx(), QByteArray("not a signed message"));
  GFGpgResult r(Ctx());
  const auto ret = GFGpgVerify(Ctx(), Channel(), in.View(), nullptr, r.Out());

  ASSERT_GE(ret, 0);
  ASSERT_TRUE(static_cast<bool>(r));
  EXPECT_TRUE(r.DataCopy().isEmpty());
}

// A binary export is not UTF-8. It used to be copied through a QString,
// which replaced every invalid sequence and then reported the original size.
// Run on the engine fixture's own channels, which always have an engine and
// can generate a key, so this never skips.
TEST_P(GpgCoreEngineTest, SdkBinaryKeyExportIsByteForByte) {
  auto key = GenerateFullKey("sdk_binary_export");
  ASSERT_TRUE(key != nullptr);

  auto [err, expected] =
      KeyImportExportOperation::GetInstance(Channel()).ExportKey(key, false,
                                                                 false, false);
  ASSERT_TRUE(err.Ok());
  ASSERT_FALSE(expected.Empty());

  GFBuf out(Ctx());
  ASSERT_EQ(GFGpgExportKey(Ctx(), Channel(), key->ID().toUtf8().constData(), 0,
                           out.Out()),
            0);
  EXPECT_EQ(QByteArray(out.Data(), static_cast<qsizetype>(out.Size())),
            expected.ConvertToQByteArray());

  DeleteKey(key);
}

// The engine result model behind a capsule id. It used to sit in a UI-level
// map, unlocked, written from module threads, and handed to any module that
// presented its id. It is the calling module's now, consumed once -- and, as
// the SDK contract has always said, still analysable after the result that
// carried the id is released: the e-mail module copies the id, lets its
// result go, and analyses afterwards.
TEST_P(GpgCoreEngineTest, AResultModelIsItsHoldersAndIsConsumedOnce) {
  static SdkTestContext other("com.example.sdk.gpgresult.other");
  auto key = GenerateFullKey("sdk_capsule");
  ASSERT_TRUE(key != nullptr);

  const auto id = key->ID().toUtf8();
  const std::array<const char*, 1> ids = {id.constData()};
  auto in = GFBuf::Copy(Ctx(), QByteArray("capsule me"));
  GFGpgResult r(Ctx());
  ASSERT_EQ(GFGpgEncrypt(Ctx(), Channel(), ids.data(), ids.size(), in.View(), 1,
                         r.Out()),
            GF_GPG_OK);
  const auto capsule = r.CapsuleId().toUtf8();
  ASSERT_FALSE(capsule.isEmpty());

  const auto analyse = [&](GFSDKContext* ctx) {
    GFGpgAnalysis a{};
    a.struct_size = sizeof(a);
    const auto rc =
        GFGpgAnalyseResult(ctx, Channel(), GF_GPG_ANALYSE_ENCRYPT, 0,
                           capsule.constData(), GF_GPG_ANALYSE_WANT_REPORT, &a);
    GFMemFree(ctx, GF_ARENA_NORMAL, a.report);
    GFMemFree(ctx, GF_ARENA_NORMAL, a.cards);
    GFMemFree(ctx, GF_ARENA_NORMAL, a.info_json);
    return rc;
  };

  EXPECT_LT(analyse(other()), 0) << "another module's result is not its own";
  EXPECT_GE(analyse(Ctx()), 0) << "analysable after its result is released";
  EXPECT_LT(analyse(Ctx()), 0) << "the model is consumed by its analysis";

  DeleteKey(key);
}

// A module that never analyses what it asks for keeps at most 64 results for
// it: the oldest goes first. Unloading it takes the rest, and nobody else's.
// The store is the same for every engine, so it is run on the fast one.
TEST_P(GpgCoreEngineTest, AModuleKeepsItsNewestResultsAndLosesThemAtUnload) {
  if (GetParam().engine != OpenPGPEngine::kRPGP) {
    GTEST_SKIP() << "engine independent; run on rPGP only";
  }
  static SdkTestContext capped("com.example.sdk.gpgresult.capped");
  static SdkTestContext bystander("com.example.sdk.gpgresult.bystander");
  // A repeated run starts with none held.
  Module::ModuleSdkSweepHandles("com.example.sdk.gpgresult.capped");

  auto key = GenerateFullKey("sdk_capsule_cap");
  ASSERT_TRUE(key != nullptr);
  const auto id = key->ID().toUtf8();
  const std::array<const char*, 1> ids = {id.constData()};

  // Only the capsule id is kept: the result and its input are released at
  // once, so the sweep below finds no handle to reclaim but the capsules.
  const auto encrypt = [&](GFSDKContext* ctx) -> QByteArray {
    auto in = GFBuf::Copy(ctx, QByteArray("one of many"));
    GFGpgResult r(ctx);
    if (GFGpgEncrypt(ctx, Channel(), ids.data(), ids.size(), in.View(), 1,
                     r.Out()) != GF_GPG_OK) {
      return {};
    }
    return r.CapsuleId().toUtf8();
  };
  const auto analyse = [&](GFSDKContext* ctx, const QByteArray& capsule) {
    GFGpgAnalysis a{};
    a.struct_size = sizeof(a);
    const auto rc =
        GFGpgAnalyseResult(ctx, Channel(), GF_GPG_ANALYSE_ENCRYPT, 0,
                           capsule.constData(), GF_GPG_ANALYSE_WANT_REPORT, &a);
    GFMemFree(ctx, GF_ARENA_NORMAL, a.report);
    GFMemFree(ctx, GF_ARENA_NORMAL, a.cards);
    GFMemFree(ctx, GF_ARENA_NORMAL, a.info_json);
    return rc;
  };

  const auto theirs = encrypt(bystander());
  ASSERT_FALSE(theirs.isEmpty());

  constexpr int kCap = 64;
  QList<QByteArray> mine;
  for (int i = 0; i <= kCap; ++i) {
    mine.append(encrypt(capped()));
    ASSERT_FALSE(mine.back().isEmpty()) << "encryption " << i << " failed";
  }

  EXPECT_LT(analyse(capped(), mine.front()), 0)
      << "the oldest goes once the module holds more than it may";
  EXPECT_GE(analyse(capped(), mine[1]), 0) << "the next oldest stays";
  EXPECT_GE(analyse(capped(), mine.back()), 0) << "the newest stays";

  const auto held = encrypt(capped());
  ASSERT_FALSE(held.isEmpty());
  Module::ModuleSdkSweepHandles("com.example.sdk.gpgresult.capped");
  EXPECT_LT(analyse(capped(), held), 0) << "unloading takes what it held";
  EXPECT_GE(analyse(bystander(), theirs), 0)
      << "and only what that module held";

  DeleteKey(key);
}

// A recipient id that named no key used to be dropped: the message went to
// the others and the call reported success. A stale input handle read as no
// bytes, and the empty message was encrypted.
TEST_P(GpgCoreEngineTest, SdkEncryptRefusesAnUnknownRecipientAndAStaleInput) {
  auto key = GenerateFullKey("sdk_unknown_recipient");
  ASSERT_TRUE(key != nullptr);
  const auto id = key->ID().toUtf8();

  auto in = GFBuf::Copy(Ctx(), QByteArray("to everyone named"));
  const std::array<const char*, 2> ids = {id.constData(), "0123456789ABCDEF"};
  GFGpgResult partial(Ctx());
  ASSERT_GE(GFGpgEncrypt(Ctx(), Channel(), ids.data(), ids.size(), in.View(), 1,
                         partial.Out()),
            0);
  EXPECT_EQ(partial.Status(), GF_GPG_BAD_REQUEST);

  static SdkTestContext other("com.example.sdk.gpgresult.stranger");
  auto foreign = GFBuf::Copy(other.get(), QByteArray("not the caller's"));
  const std::array<const char*, 1> one = {id.constData()};
  GFGpgResult stale(Ctx());
  ASSERT_GE(GFGpgEncrypt(Ctx(), Channel(), one.data(), one.size(),
                         foreign.View(), 1, stale.Out()),
            0);
  EXPECT_EQ(stale.Status(), GF_GPG_BAD_REQUEST);

  DeleteKey(key);
}

// A PKESK names the encryption subkey; the row now also says whose
// certificate that is.
TEST_P(GpgCoreEngineTest, SdkARecipientRowNamesTheOwningCertificate) {
  auto key = GenerateFullKey("sdk_recipient_primary");
  ASSERT_TRUE(key != nullptr);
  const auto id = key->ID().toUtf8();
  const std::array<const char*, 1> ids = {id.constData()};
  auto in = GFBuf::Copy(Ctx(), QByteArray("whose?"));
  GFGpgResult enc(Ctx());
  ASSERT_EQ(GFGpgEncrypt(Ctx(), Channel(), ids.data(), ids.size(), in.View(), 1,
                         enc.Out()),
            GF_GPG_OK);
  auto ciphertext = GFBuf::Copy(Ctx(), enc.DataCopy());

  GFGpgRecipientListRef list = nullptr;
  ASSERT_EQ(GFGpgSniffRecipients(Ctx(), Channel(), ciphertext.View(), &list),
            0);
  ASSERT_GE(GFGpgRecipientCount(Ctx(), list), 1U);
  const auto* row = GFGpgRecipientAt(Ctx(), list, 0);
  ASSERT_NE(row, nullptr);
  ASSERT_GE(row->struct_size, offsetof(GFGpgRecipientRow, primary_fingerprint) +
                                  sizeof(const char*));
  EXPECT_EQ(QString::fromUtf8(row->primary_fingerprint), key->Fingerprint());
  GFGpgRecipientRelease(Ctx(), list);

  DeleteKey(key);
}

// Who signed, read from the signature alone: the signing key and its
// certificate, without a verification.
TEST_P(GpgCoreEngineTest, SdkASignerRowNamesTheSigningKeyWithoutVerifying) {
  auto key = GenerateFullKey("sdk_signer_row");
  ASSERT_TRUE(key != nullptr);
  const auto id = key->ID().toUtf8();
  const std::array<const char*, 1> ids = {id.constData()};
  auto in = GFBuf::Copy(Ctx(), QByteArray("who signed this?"));
  GFGpgResult sig(Ctx());
  ASSERT_EQ(GFGpgSign(Ctx(), Channel(), ids.data(), ids.size(), in.View(), 1, 1,
                      sig.Out()),
            GF_GPG_OK);
  auto signature = GFBuf::Copy(Ctx(), sig.DataCopy());

  GFGpgRecipientListRef list = nullptr;
  ASSERT_EQ(GFGpgSniffSigners(Ctx(), Channel(), signature.View(), &list), 0);
  ASSERT_EQ(GFGpgRecipientCount(Ctx(), list), 1U);
  const auto* row = GFGpgRecipientAt(Ctx(), list, 0);
  ASSERT_NE(row, nullptr);
  EXPECT_FALSE(QByteArray(row->key_id).isEmpty());
  EXPECT_EQ(row->key_found, 1);
  EXPECT_EQ(row->has_secret, 1) << "the user's own key";
  EXPECT_EQ(row->hidden, 0);
  EXPECT_EQ(QString::fromUtf8(row->primary_fingerprint), key->Fingerprint());
  GFGpgRecipientRelease(Ctx(), list);

  DeleteKey(key);
}

// The C++ forms of the key lists: every row copied out, the appended field
// read where the host's row has it, and every list released.
TEST_P(GpgCoreEngineTest, SdkTheListWrappersCopyTheRowsAndReleaseTheLists) {
  auto key = GenerateFullKey("sdk_list_wrappers");
  ASSERT_TRUE(key != nullptr);
  const auto before = GFListOutstandingCount(Ctx());

  const auto briefs = gf::sdk::FindKeys(Ctx(), Channel(), key->Email());
  const auto brief =
      std::find_if(briefs.cbegin(), briefs.cend(), [&](const auto& b) {
        return b.fingerprint.toUpper() == key->Fingerprint().toUpper();
      });
  ASSERT_NE(brief, briefs.cend());
  EXPECT_EQ(brief->usability, GF_KEY_USABLE);
  EXPECT_TRUE(brief->can_encrypt);
  EXPECT_TRUE(brief->matched_uid_is_primary);
  EXPECT_FALSE(brief->matched_uid_revoked);

  const auto mine = gf::sdk::ListAddresses(Ctx(), Channel(), true);
  EXPECT_TRUE(std::any_of(mine.cbegin(), mine.cend(), [&](const auto& a) {
    return a.contains(key->Email(), Qt::CaseInsensitive);
  }));

  const auto id = key->ID().toUtf8();
  const std::array<const char*, 1> ids = {id.constData()};
  auto in = GFBuf::Copy(Ctx(), QByteArray("listed"));
  GFGpgResult enc(Ctx());
  ASSERT_EQ(GFGpgEncrypt(Ctx(), Channel(), ids.data(), ids.size(), in.View(), 1,
                         enc.Out()),
            GF_GPG_OK);
  const auto recipients =
      gf::sdk::SniffRecipients(Ctx(), Channel(), enc.DataCopy());
  ASSERT_EQ(recipients.size(), 1);
  EXPECT_TRUE(recipients.front().key_found);
  EXPECT_TRUE(recipients.front().has_secret);
  EXPECT_FALSE(recipients.front().hidden);
  EXPECT_EQ(recipients.front().primary_fingerprint, key->Fingerprint());

  GFGpgResult sig(Ctx());
  ASSERT_EQ(GFGpgSign(Ctx(), Channel(), ids.data(), ids.size(), in.View(), 1, 1,
                      sig.Out()),
            GF_GPG_OK);
  const auto signers = gf::sdk::SniffSigners(Ctx(), Channel(), sig.DataCopy());
  ASSERT_EQ(signers.size(), 1);
  EXPECT_TRUE(signers.front().has_secret);
  EXPECT_EQ(signers.front().primary_fingerprint, key->Fingerprint());

  EXPECT_EQ(GFListOutstandingCount(Ctx()), before) << "a list was kept";
  DeleteKey(key);
}

// A passphrase alone, asked for the Host's way: the module never sees it,
// and the message names no key, so only that passphrase opens it.
TEST_P(GpgCoreEngineTest, SdkSymmetricEncryptionNamesNoKeyAndRoundTrips) {
  auto in = GFBuf::Copy(Ctx(), QByteArray("passphrase only"));
  GFGpgResult enc(Ctx());
  ASSERT_EQ(GFGpgEncryptSymmetric(Ctx(), Channel(), in.View(), 0, enc.Out()),
            GF_GPG_OK);
  const auto cipher = enc.DataCopy();
  ASSERT_FALSE(cipher.isEmpty());

  auto c = GFBuf::Copy(Ctx(), cipher);
  GFGpgRecipientListRef list = nullptr;
  ASSERT_EQ(GFGpgSniffRecipients(Ctx(), Channel(), c.View(), &list), 0);
  EXPECT_EQ(GFGpgRecipientCount(Ctx(), list), 0U);
  GFGpgRecipientRelease(Ctx(), list);

  GFGpgResult dec(Ctx());
  ASSERT_EQ(GFGpgDecrypt(Ctx(), Channel(), c.View(), dec.Out()), GF_GPG_OK);
  EXPECT_EQ(dec.DataCopy(), QByteArray("passphrase only"));
}

namespace {

/// The analysis of @p capsule as @p operation: its status, and its info JSON.
auto AnalyseCapsule(int channel, int operation, uint32_t err,
                    const QByteArray& capsule) -> std::pair<int, QByteArray> {
  GFGpgAnalysis a{};
  a.struct_size = sizeof(a);
  const auto rc = GFGpgAnalyseResult(
      Ctx(), channel, operation, err, capsule.constData(),
      GF_GPG_ANALYSE_WANT_REPORT | GF_GPG_ANALYSE_WANT_INFO_JSON, &a);
  QByteArray info = a.info_json != nullptr ? QByteArray(a.info_json) : "";
  GFMemFree(Ctx(), GF_ARENA_NORMAL, a.report);
  GFMemFree(Ctx(), GF_ARENA_NORMAL, a.cards);
  GFMemFree(Ctx(), GF_ARENA_NORMAL, a.info_json);
  return {rc, info};
}

}  // namespace

// Signed, then encrypted, as one OpenPGP message: only a decrypt that also
// verifies sees the signature. The decrypt's capsule and the verify's are
// both handed back, and the plaintext with them.
TEST_P(GpgCoreEngineTest, SdkDecryptVerifyChecksTheSignatureInsideIt) {
  auto key = GenerateFullKey("sdk_decrypt_verify");
  ASSERT_TRUE(key != nullptr);

  const auto text = QByteArray("signed inside the encryption");
  auto [err, data] =
      MessageCryptoOperation::GetInstance(Channel()).EncryptSignSync(
          {key}, {key}, GFBuffer(text), true);
  ASSERT_TRUE(err.Ok());
  auto cipher = GFBuf::Copy(
      Ctx(), ExtractParams<GFBuffer>(data, 2).ConvertToQByteArray());

  GFGpgResult r(Ctx());
  ASSERT_EQ(GFGpgDecryptVerify(Ctx(), Channel(), cipher.View(), r.Out()),
            GF_GPG_OK);
  EXPECT_EQ(r.DataCopy(), text);
  const auto decrypt_capsule = r.CapsuleId().toUtf8();
  const auto verify_capsule = r.VerifyCapsuleId().toUtf8();
  ASSERT_FALSE(decrypt_capsule.isEmpty());
  ASSERT_FALSE(verify_capsule.isEmpty());
  EXPECT_NE(decrypt_capsule, verify_capsule);

  const auto [verify_rc, verify_info] = AnalyseCapsule(
      Channel(), GF_GPG_ANALYSE_VERIFY, r.Error(), verify_capsule);
  EXPECT_GE(verify_rc, 0);
  EXPECT_TRUE(verify_info.contains(key->Fingerprint().toUtf8()))
      << verify_info.toStdString();
  EXPECT_GE(AnalyseCapsule(Channel(), GF_GPG_ANALYSE_DECRYPT, r.Error(),
                           decrypt_capsule)
                .first,
            0);

  // Every other operation's result has no verify half.
  GFGpgResult plain(Ctx());
  GFGpgDecrypt(Ctx(), Channel(), cipher.View(), plain.Out());
  EXPECT_TRUE(plain.VerifyCapsuleId().isEmpty());

  DeleteKey(key);
}

// A decrypt the engine refused still explains itself: the result it
// produced -- who the message was for -- is kept for analysis, as the
// application's own report keeps it, and no plaintext comes with it.
TEST_P(GpgCoreEngineTest, SdkARefusedDecryptKeepsItsAnalysis) {
  auto key = GenerateFullKey("sdk_refused_decrypt");
  ASSERT_TRUE(key != nullptr);
  const auto id = key->ID().toUtf8();
  const std::array<const char*, 1> ids = {id.constData()};
  auto in = GFBuf::Copy(Ctx(), QByteArray("for a key that is gone"));
  GFGpgResult enc(Ctx());
  ASSERT_EQ(GFGpgEncrypt(Ctx(), Channel(), ids.data(), ids.size(), in.View(), 1,
                         enc.Out()),
            GF_GPG_OK);
  auto cipher = GFBuf::Copy(Ctx(), enc.DataCopy());
  DeleteKey(key);

  GFGpgResult r(Ctx());
  ASSERT_EQ(GFGpgDecrypt(Ctx(), Channel(), cipher.View(), r.Out()),
            GF_GPG_OP_FAILED);
  EXPECT_TRUE(r.DataCopy().isEmpty());
  const auto capsule = r.CapsuleId().toUtf8();
  ASSERT_FALSE(capsule.isEmpty()) << "the refusal's result was dropped";
  // The status is the failure's own (negative); a refused analysis is told
  // apart by producing nothing.
  const auto info =
      AnalyseCapsule(Channel(), GF_GPG_ANALYSE_DECRYPT, r.Error(), capsule)
          .second;
  EXPECT_FALSE(info.isEmpty()) << "the capsule could not be analysed";
}

}  // namespace GpgFrontend::Test
