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

// How an operation's recorded facts combine: the operation identity, the
// worst status, and every error, without inventing or losing any.

#include <gtest/gtest.h>

#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgVerifyResult.h"
#include "shell/result_analyse/GpgDecryptResultAnalyse.h"
#include "shell/result_analyse/GpgOpResultInfo.h"
#include "shell/result_analyse/GpgOperaOutcome.h"
#include "shell/result_analyse/GpgVerifyResultAnalyse.h"

namespace GpgFrontend::Test {

namespace {

// Errors an engine reported; which engine does not matter here.
const GFError kBadPassphrase{GFErrorCode::kBAD_PASSPHRASE, GFErrorOrigin::kRPGP,
                             0};
const GFError kUnusableSecretKey{GFErrorCode::kUNUSABLE_SECRET_KEY,
                                 GFErrorOrigin::kRPGP, 0};

auto EngineError(GpgOperation scope, const GFError& error, const QString& text,
                 const QString& detail = {}) -> GpgOpStageError {
  GpgOpStageError e;
  e.scope = scope;
  e.error = error;
  e.codeText = text;
  if (!detail.isEmpty()) e.engineDetails.append({scope, detail});
  return e;
}

auto Info(GpgOperation op, int status, QList<GpgOpStageError> errors = {})
    -> GpgOpResultInfo {
  GpgOpResultInfo info;
  info.op = op;
  info.operation = GpgOperationName(op);
  info.status = status;
  info.stageErrors = std::move(errors);
  return info;
}

}  // namespace

TEST(GpgOpResultInfoTest, OperationsCombineOnlyAsOneCall) {
  using Op = GpgOperation;
  EXPECT_EQ(CombineGpgOperations(Op::kENCRYPT, Op::kSIGN), Op::kENCRYPT_SIGN);
  EXPECT_EQ(CombineGpgOperations(Op::kSIGN, Op::kENCRYPT), Op::kENCRYPT_SIGN);
  EXPECT_EQ(CombineGpgOperations(Op::kDECRYPT, Op::kVERIFY),
            Op::kDECRYPT_VERIFY);
  EXPECT_EQ(CombineGpgOperations(Op::kVERIFY, Op::kDECRYPT),
            Op::kDECRYPT_VERIFY);
  EXPECT_EQ(CombineGpgOperations(Op::kSIGN, Op::kSIGN), Op::kSIGN);
  EXPECT_EQ(CombineGpgOperations(Op::kNONE, Op::kVERIFY), Op::kVERIFY);
  EXPECT_EQ(CombineGpgOperations(Op::kDECRYPT, Op::kNONE), Op::kDECRYPT);
  EXPECT_EQ(CombineGpgOperations(Op::kENCRYPT, Op::kDECRYPT), Op::kNONE);
  EXPECT_EQ(CombineGpgOperations(Op::kSIGN, Op::kVERIFY), Op::kNONE);
}

TEST(GpgOpResultInfoTest, CombinedNamesAreBuiltFromTheStageNames) {
  EXPECT_EQ(GpgOperationName(GpgOperation::kENCRYPT_SIGN),
            GpgOperationName(GpgOperation::kENCRYPT) + u" + "_s +
                GpgOperationName(GpgOperation::kSIGN));
  EXPECT_TRUE(GpgOperationName(GpgOperation::kNONE).isEmpty());
}

TEST(GpgOpResultInfoTest, MergeKeepsTheWorstStatusAndEveryError) {
  auto info =
      Info(GpgOperation::kENCRYPT, 1,
           {EngineError(GpgOperation::kENCRYPT, kBadPassphrase, u"a"_s)});
  info.Merge(
      Info(GpgOperation::kSIGN, -1,
           {EngineError(GpgOperation::kSIGN, kUnusableSecretKey, u"b"_s)}));

  EXPECT_EQ(info.status, -1);
  EXPECT_EQ(info.op, GpgOperation::kENCRYPT_SIGN);
  EXPECT_EQ(info.operation, GpgOperationName(GpgOperation::kENCRYPT_SIGN));
  ASSERT_EQ(info.stageErrors.size(), 2);
  EXPECT_EQ(info.stageErrors[0].scope, GpgOperation::kENCRYPT);
  EXPECT_EQ(info.stageErrors[1].scope, GpgOperation::kSIGN);
}

TEST(GpgOpResultInfoTest, MergingUnrelatedOperationsHasNoIdentity) {
  auto info = Info(GpgOperation::kENCRYPT, 1);
  info.Merge(Info(GpgOperation::kVERIFY, 1));
  EXPECT_EQ(info.op, GpgOperation::kNONE);
}

TEST(GpgOpResultInfoTest, ASharedCallErrorBecomesOneErrorOfTheCall) {
  // Both analysers of one Decrypt + Verify call were handed the call's
  // error: that is one failure, and each stage's own detail stays.
  auto info = Info(GpgOperation::kDECRYPT, -1,
                   {EngineError(GpgOperation::kDECRYPT, kBadPassphrase,
                                u"Bad passphrase"_s, u"decrypt detail"_s)});
  info.Merge(Info(GpgOperation::kVERIFY, -1,
                  {EngineError(GpgOperation::kVERIFY, kBadPassphrase,
                               u"Bad passphrase"_s, u"verify detail"_s)}));

  info.CollapseSharedCallError(kBadPassphrase, GpgOperation::kDECRYPT_VERIFY);

  ASSERT_EQ(info.stageErrors.size(), 1);
  const auto& e = info.stageErrors.first();
  EXPECT_EQ(e.scope, GpgOperation::kDECRYPT_VERIFY);
  EXPECT_EQ(e.error, kBadPassphrase);
  EXPECT_EQ(e.codeText, u"Bad passphrase"_s);
  ASSERT_EQ(e.engineDetails.size(), 2);
  EXPECT_EQ(e.engineDetails[0],
            qMakePair(GpgOperation::kDECRYPT, u"decrypt detail"_s));
  EXPECT_EQ(e.engineDetails[1],
            qMakePair(GpgOperation::kVERIFY, u"verify detail"_s));
}

TEST(GpgOpResultInfoTest, CollapsingLeavesOtherErrorsWithTheirStage) {
  auto info =
      Info(GpgOperation::kENCRYPT_SIGN, -1,
           {EngineError(GpgOperation::kENCRYPT, kBadPassphrase, u"call"_s),
            EngineError(GpgOperation::kSIGN, kBadPassphrase, u"call"_s),
            EngineError(GpgOperation::kSIGN, kUnusableSecretKey, u"own"_s)});
  GpgOpStageError app;
  app.error = GFError::Application(kBadPassphrase.code);
  info.stageErrors.append(app);

  info.CollapseSharedCallError(kBadPassphrase, GpgOperation::kENCRYPT_SIGN);

  ASSERT_EQ(info.stageErrors.size(), 3);
  EXPECT_EQ(info.stageErrors[0].scope, GpgOperation::kENCRYPT_SIGN);
  EXPECT_EQ(info.stageErrors[1].scope, GpgOperation::kSIGN);
  EXPECT_EQ(info.stageErrors[1].error, kUnusableSecretKey);
  // GpgFrontend's own finding is not an engine error and is not merged in.
  EXPECT_FALSE(info.stageErrors[2].FromEngine());
}

TEST(GpgOpResultInfoTest, NoCallErrorCollapsesNothing) {
  auto info =
      Info(GpgOperation::kSIGN, -1,
           {EngineError(GpgOperation::kSIGN, kUnusableSecretKey, u"own"_s)});
  info.CollapseSharedCallError(GFError{}, GpgOperation::kENCRYPT_SIGN);
  ASSERT_EQ(info.stageErrors.size(), 1);
  EXPECT_EQ(info.stageErrors[0].scope, GpgOperation::kSIGN);
}

// One grading, whichever interface shows the signature.
TEST(GpgOpResultInfoTest, EverySignatureValidityHasItsVerdict) {
  EXPECT_EQ(GradeSignature(GpgSigValidity::kFULLY_VALID), GpgSigVerdict::kGOOD);
  for (const auto validity :
       {GpgSigValidity::kVALID_NOT_FULLY_TRUSTED,
        GpgSigValidity::kVALID_WITH_ISSUES, GpgSigValidity::kSIG_EXPIRED,
        GpgSigValidity::kKEY_EXPIRED}) {
    EXPECT_EQ(GradeSignature(validity), GpgSigVerdict::kWARNING);
  }
  for (const auto validity :
       {GpgSigValidity::kINVALID, GpgSigValidity::kKEY_MISSING,
        GpgSigValidity::kKEY_REVOKED, GpgSigValidity::kERROR,
        GpgSigValidity::kUNKNOWN, GpgSigValidity::kKEY_NOT_AUTHORIZED}) {
    EXPECT_EQ(GradeSignature(validity), GpgSigVerdict::kBAD);
  }
}

// An operation stopped early keeps its error and is never analysed; one that
// came back with a result is left to its analyser.
TEST(GpgOpResultInfoTest, AnOperationStoppedEarlyIsNotAnalysed) {
  // A channel never configured with a real context: an rPGP placeholder.
  constexpr int kUnusedChannel = 4099;
  const auto canceled = GFError::Application(GFErrorCode::kCANCELED);
  const auto result =
      TransferParams(GpgDecryptResult{GFDecryptResult{}}, GFBuffer{});

  EXPECT_TRUE(IsStoppedBeforeAnalysis(canceled));
  EXPECT_FALSE(IsStoppedBeforeAnalysis(GFError{}));

  const auto stopped =
      StoppedOperaInfo<GpgDecryptResult, GpgDecryptResultAnalyse>(
          kUnusedChannel, canceled, result);
  ASSERT_TRUE(stopped.has_value());
  EXPECT_EQ(stopped->status, -1);
  ASSERT_EQ(stopped->stageErrors.size(), 1);
  EXPECT_EQ(stopped->stageErrors.first().error, canceled);

  // No usable result is stopped too, with GpgFrontend's own error.
  const auto empty =
      StoppedOperaInfo<GpgDecryptResult, GpgDecryptResultAnalyse>(
          kUnusedChannel, GFError{}, TransferParams());
  ASSERT_TRUE(empty.has_value());
  EXPECT_FALSE(empty->stageErrors.first().FromEngine());

  EXPECT_FALSE((StoppedOperaInfo<GpgDecryptResult, GpgDecryptResultAnalyse>(
                    kUnusedChannel, GFError{}, result))
                   .has_value());
}

// A decryption is used whatever its signature says; a failed one is not.
TEST(GpgOpResultInfoTest, OnlyTheStagesThatProduceOutputDecideItsRelease) {
  auto decrypted = Info(GpgOperation::kDECRYPT, 1);
  decrypted.outputStatus = 1;
  auto bad_signature = Info(GpgOperation::kVERIFY, -1);

  auto info = decrypted;
  info.Merge(bad_signature);
  EXPECT_EQ(info.status, -1) << "the signature failure is still reported";
  EXPECT_TRUE(info.OutputReleasable());

  auto failed = Info(GpgOperation::kDECRYPT, -1);
  failed.outputStatus = -1;
  failed.Merge(Info(GpgOperation::kVERIFY, 1));
  EXPECT_FALSE(failed.OutputReleasable());

  // Encrypt and sign both produce the output: either failing withholds it.
  auto encrypted = Info(GpgOperation::kENCRYPT, 1);
  encrypted.outputStatus = 1;
  auto unsigned_ = Info(GpgOperation::kSIGN, -1);
  unsigned_.outputStatus = -1;
  encrypted.Merge(unsigned_);
  EXPECT_FALSE(encrypted.OutputReleasable());

  // Nothing said about the output: the status decides, as for a stopped one.
  EXPECT_FALSE(Info(GpgOperation::kDECRYPT, -1).OutputReleasable());
  EXPECT_TRUE(Info(GpgOperation::kDECRYPT, 0).OutputReleasable());
}

// The analysers say which stage produced the output: a message that decrypted
// with its integrity checked is released whatever its signature said, one
// without integrity protection is not.
TEST(GpgOpResultInfoTest, AnalysedDecryptionsAreReleasedByTheirOwnOutcome) {
  constexpr int kUnusedChannel = 4099;

  GFSignature bad;
  bad.issuer_fpr = u"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"_s;
  bad.status = GFSignatureStatus::kBAD_SIGNATURE;
  GFVerifyResult verify_result;
  verify_result.signatures.append(bad);
  GpgVerifyResultAnalyse verify(kUnusedChannel, GFError{},
                                GpgVerifyResult(verify_result));
  verify.Analyse();

  GpgDecryptResultAnalyse decrypt(kUnusedChannel, GFError{},
                                  GpgDecryptResult(GFDecryptResult{}));
  decrypt.Analyse();

  auto info = decrypt.GetOpInfo();
  info.Merge(verify.GetOpInfo());
  EXPECT_LT(info.status, 0) << "a bad signature is a failure to report";
  EXPECT_TRUE(info.OutputReleasable());

  GFDecryptResult unprotected_result;
  unprotected_result.integrity_protected = false;
  GpgDecryptResultAnalyse unprotected(kUnusedChannel, GFError{},
                                      GpgDecryptResult(unprotected_result));
  unprotected.Analyse();
  EXPECT_FALSE(unprotected.GetOpInfo().OutputReleasable());
}

// An analysed operation hands out its output only when producing it succeeded.
TEST(GpgOpResultInfoTest, AnAnalysedOutcomeReleasesOnlyAProducedOutput) {
  constexpr int kUnusedChannel = 4099;
  const GFBuffer plaintext(u"plaintext"_s);

  GFSignature bad;
  bad.issuer_fpr = u"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"_s;
  bad.status = GFSignatureStatus::kBAD_SIGNATURE;
  GFVerifyResult badly_signed;
  badly_signed.signatures.append(bad);

  const auto decrypted =
      AnalyseOperaOutcome<GpgDecryptResult, GpgDecryptResultAnalyse,
                          GpgVerifyResult, GpgVerifyResultAnalyse>(
          kUnusedChannel, GFError{},
          TransferParams(GpgDecryptResult(GFDecryptResult{}),
                         GpgVerifyResult(badly_signed), plaintext));
  EXPECT_LT(decrypted.info.status, 0);
  ASSERT_TRUE(decrypted.output.has_value());
  EXPECT_EQ(*decrypted.output, plaintext);

  GFDecryptResult unprotected;
  unprotected.integrity_protected = false;
  const auto withheld =
      AnalyseOperaOutcome<GpgDecryptResult, GpgDecryptResultAnalyse>(
          kUnusedChannel, GFError{},
          TransferParams(GpgDecryptResult(unprotected), plaintext));
  EXPECT_FALSE(withheld.output.has_value());
}

// A caller's stage hook sees each analysed stage once, the first before the
// second is merged in, and never an operation that stopped before analysis.
TEST(GpgOpResultInfoTest, AStageHookSeesEachAnalysedStageOnce) {
  constexpr int kUnusedChannel = 4099;
  GFSignature bad;
  bad.issuer_fpr = u"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"_s;
  bad.status = GFSignatureStatus::kBAD_SIGNATURE;
  GFVerifyResult badly_signed;
  badly_signed.signatures.append(bad);
  const auto data =
      TransferParams(GpgDecryptResult(GFDecryptResult{}),
                     GpgVerifyResult(badly_signed), GFBuffer(u"plaintext"_s));

  QStringList seen;
  const auto hook = [&seen](const auto& analyse, GpgOpResultInfo& info) {
    using Analyse = std::decay_t<decltype(analyse)>;
    seen << GpgOperationName(Analyse::kOperation);
    // The first stage's info alone; the merged one for the second.
    if constexpr (std::is_same_v<Analyse, GpgDecryptResultAnalyse>) {
      EXPECT_GE(info.status, 0);
    } else {
      EXPECT_LT(info.status, 0);
      // The stage's own analyser: a bad signature leaves no unknown signer.
      EXPECT_TRUE(analyse.GetUnknownSignatures().isEmpty());
    }
  };
  const auto analysed =
      AnalyseOperaInfo<GpgDecryptResult, GpgDecryptResultAnalyse,
                       GpgVerifyResult, GpgVerifyResultAnalyse>(
          kUnusedChannel, GFError{}, data, hook);
  EXPECT_FALSE(analysed.stopped);
  EXPECT_EQ(seen, (QStringList{GpgOperationName(GpgOperation::kDECRYPT),
                               GpgOperationName(GpgOperation::kVERIFY)}));
  // The same as the outcome without a hook says.
  const auto outcome =
      AnalyseOperaOutcome<GpgDecryptResult, GpgDecryptResultAnalyse,
                          GpgVerifyResult, GpgVerifyResultAnalyse>(
          kUnusedChannel, GFError{}, data);
  EXPECT_EQ(analysed.info.status, outcome.info.status);

  seen.clear();
  const auto stopped =
      AnalyseOperaInfo<GpgDecryptResult, GpgDecryptResultAnalyse,
                       GpgVerifyResult, GpgVerifyResultAnalyse>(
          kUnusedChannel, GFError::Application(GFErrorCode::kCANCELED), data,
          hook);
  EXPECT_TRUE(stopped.stopped);
  EXPECT_TRUE(seen.isEmpty());
}

// gpgme reports a good signature by a key whose validity is NEVER -- a TOFU
// binding marked bad, say -- with the RED summary; gpg calls it a likely
// forgery. It was shown as "valid but with issues", with advice to raise the
// key's trust, and the operation as a success.
TEST(GpgOpResultInfoTest, ASignatureByANeverValidKeyIsNotAccepted) {
  constexpr int kUnusedChannel = 4099;

  GFSignature sig;
  sig.issuer_fpr = u"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"_s;
  sig.status = GFSignatureStatus::kVALID;
  sig.engine_status = GFError{};
  sig.validity = GpgValidity::kNEVER;
  sig.summary = kSIGSUM_RED;
  sig.has_trust_model = true;
  GFVerifyResult result;
  result.signatures.append(sig);

  GpgVerifyResultAnalyse analyse{kUnusedChannel, GFError{},
                                 GpgVerifyResult(result)};
  analyse.Analyse();

  const auto report = analyse.GetResultReport();
  EXPECT_LT(analyse.GetStatus(), 0) << report.toStdString();
  EXPECT_FALSE(report.contains("Adjust trust level")) << report.toStdString();
  ASSERT_EQ(analyse.GetOpInfo().signatures.size(), 1);
  EXPECT_TRUE(analyse.GetOpInfo().signatures.front().rejected);
  EXPECT_TRUE(analyse.GetOpInfo().description.contains("forgery"))
      << analyse.GetOpInfo().description.toStdString();
}

// A signature made after its key was revoked was worded, and graded, like one
// made while the key was good.
TEST(GpgOpResultInfoTest, ASignatureByAnAlreadyRevokedKeyIsRejected) {
  static constexpr int kUnusedChannel = 4099;

  const auto analysed = [](GFSignatureStatus status) {
    GFSignature sig;
    sig.issuer_fpr = u"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"_s;
    sig.status = status;
    GFVerifyResult result;
    result.signatures.append(sig);
    auto analyse = std::make_unique<GpgVerifyResultAnalyse>(
        kUnusedChannel, GFError{}, GpgVerifyResult(result));
    analyse->Analyse();
    return analyse;
  };

  const auto before = analysed(GFSignatureStatus::kKEY_REVOKED);
  EXPECT_LT(before->GetStatus(), 0);
  ASSERT_EQ(before->GetOpInfo().signatures.size(), 1);
  EXPECT_TRUE(before->GetOpInfo().signatures.front().rejected);
  EXPECT_TRUE(before->GetResultReport().contains("already been revoked"))
      << before->GetResultReport().toStdString();

  const auto since = analysed(GFSignatureStatus::kKEY_REVOKED_SINCE);
  EXPECT_LT(since->GetStatus(), 0);
  ASSERT_EQ(since->GetOpInfo().signatures.size(), 1);
  EXPECT_FALSE(since->GetOpInfo().signatures.front().rejected);
  EXPECT_FALSE(since->GetResultReport().contains("already been revoked"))
      << since->GetResultReport().toStdString();
}

}  // namespace GpgFrontend::Test
