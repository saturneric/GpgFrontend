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

#include "GpgVerifyResultAnalyse.h"

#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "shell/present/KeyPresentation.h"
#include "shell/result_analyse/LocalizedUtils.h"

namespace {

/// Hash algorithms too weak to trust, by the names the engines give them.
auto IsWeakHashAlgo(const QString& name) -> bool {
  auto bare = name.toUpper();
  bare.remove(QLatin1Char('-'));
  return bare == u"MD5"_s || bare == u"SHA1"_s || bare == u"RIPEMD160"_s ||
         bare == u"MD2"_s || bare == u"MD4"_s;
}

}  // namespace

GpgFrontend::GpgVerifyResultAnalyse::GpgVerifyResultAnalyse(
    int channel, const GFError& error, GpgVerifyResult result)
    : GpgResultAnalyse(channel), error_(error), result_(result) {}

void GpgFrontend::GpgVerifyResultAnalyse::doAnalyse() {
  auto signatures = this->result_.Signatures();

  setOperation(kOperation);
  recordEngineError(error_, result_.ErrorDetail());

  writeHeader(tr("Verify Operation"), error_, result_.ErrorDetail());

  if (signatures.empty()) {
    stream_
        << "-> "
        << tr("Could not find information that can be used for verification.")
        << Qt::endl;
    setStatus(0);
    op_info_.description =
        tr("No verifiable signatures were found in the data.");
    return;
  }

  stream_ << Qt::endl;
  const auto& first = signatures.front();

  stream_ << "-> " << tr("Signed On") << "(" << tr("UTC") << ")"
          << ": "
          << GetUTCDateByTimestamp(first.GetCreateTime().toSecsSinceEpoch())
          << Qt::endl;

  stream_ << "-> " << tr("Signed On") << "(" << tr("Localized") << ")"
          << ": "
          << GetLocalizedDateByTimestamp(
                 first.GetCreateTime().toSecsSinceEpoch())
          << Qt::endl;

  stream_ << Qt::endl << "## " << tr("Signatures List") << ":" << Qt::endl;
  stream_ << Qt::endl;

  // Every signature is listed: a bad one says nothing of the others, and
  // the summary below counts them all.
  Findings findings;
  int count = 1;
  for (const auto& sign : signatures) {
    stream_ << "### " << tr("Signature [%1]:").arg(count++) << Qt::endl;
    op_info_.signatures << analyse_signature(sign, findings);
    stream_ << Qt::endl;
  }
  stream_ << Qt::endl;

  const auto& sigs = op_info_.signatures;

  auto any_validity = [&](GpgSigValidity v) -> bool {
    return std::any_of(
        sigs.begin(), sigs.end(),
        [v](const GpgVerifySigInfo& s) -> bool { return s.validity == v; });
  };
  auto all_validity = [&](GpgSigValidity v) -> bool {
    return !sigs.isEmpty() &&
           std::all_of(sigs.begin(), sigs.end(),
                       [v](const GpgVerifySigInfo& s) -> bool {
                         return s.validity == v;
                       });
  };

  if (status_ > 0) {
    if (all_validity(GpgSigValidity::kFULLY_VALID) && !findings.trust_model) {
      // rPGP has no trust model: a valid signature proves the data intact and
      // signed by that key, not that the key is trusted.
      const QString uid =
          sigs.size() == 1 ? sigs.first().signer.uid : QString();
      op_info_.description =
          uid.isEmpty()
              ? tr("The signature is valid. The data has not been tampered "
                   "with.")
              : tr("The signature by %1 is valid. The data has not been "
                   "tampered with.")
                    .arg(uid);
    } else if (all_validity(GpgSigValidity::kFULLY_VALID)) {
      const QString uid =
          sigs.size() == 1 ? sigs.first().signer.uid : QString();
      op_info_.description =
          uid.isEmpty()
              ? tr("The signature is fully valid and trusted. The data has "
                   "not been tampered with.")
              : tr("The signature by %1 is fully valid and trusted. The data "
                   "has not been tampered with.")
                    .arg(uid);
    } else if (any_validity(GpgSigValidity::kKEY_EXPIRED)) {
      // Valid when it was made; trust has nothing to do with it.
      op_info_.description =
          tr("The signature was valid when it was made, but the signing key "
             "has expired since.");
    } else {
      op_info_.description =
          tr("The signature is valid, but the signing key is not fully "
             "trusted. You may need to set a higher trust level.");
    }
  } else if (status_ == 0) {
    if (findings.shared_signer) {
      op_info_.description =
          tr("The signing key belongs to more than one key pair in your "
             "keyring, so it cannot be told which of them signed. Please "
             "review the details.");
    } else if (any_validity(GpgSigValidity::kKEY_MISSING)) {
      op_info_.description =
          tr("Verification incomplete. The signing key is not in your "
             "keyring. Please import the signer's public key.");
    } else if (any_validity(GpgSigValidity::kVALID_NOT_FULLY_TRUSTED)) {
      op_info_.description =
          tr("The signature is valid but the signing key is not fully "
             "trusted. Consider setting a higher trust level for that key.");
    } else {
      op_info_.description =
          tr("Verification completed with warnings. Please review the "
             "details.");
    }
  } else {
    if (findings.distrusted) {
      op_info_.description =
          tr("Verification failed. GnuPG marks the signing key as never "
             "valid, so the signature may be a forgery.");
    } else if (findings.unsupported_algo && !findings.weak_hash &&
               !findings.bad_signature) {
      op_info_.description =
          tr("Verification failed. The signature uses an algorithm that "
             "cannot be checked here.");
    } else if (findings.weak_hash && !findings.bad_signature) {
      op_info_.description =
          tr("Verification failed. The signature relies on a hash algorithm "
             "too weak to trust.");
    } else if (findings.bad_signature) {
      op_info_.description =
          tr("Invalid signature detected. The data may have been tampered "
             "with or the signature is corrupt.");
    } else if (findings.not_authorized) {
      op_info_.description =
          tr("Signature verification failed. The signing key is not "
             "authorized to make signatures.");
    } else if (any_validity(GpgSigValidity::kKEY_REVOKED)) {
      op_info_.description =
          tr("Signature verification failed. The signing key has been "
             "revoked.");
    } else if (any_validity(GpgSigValidity::kSIG_EXPIRED)) {
      op_info_.description =
          tr("Signature verification failed. This signature has expired.");
    } else if (any_validity(GpgSigValidity::kKEY_EXPIRED)) {
      op_info_.description =
          tr("Signature verification failed. The signing key has expired.");
    } else if (any_validity(GpgSigValidity::kKEY_MISSING)) {
      op_info_.description =
          tr("Cannot verify. The signing key is not available in your "
             "keyring.");
    } else {
      op_info_.description =
          tr("Signature verification failed. Please review the details.");
    }
  }
}

auto GpgFrontend::GpgVerifyResultAnalyse::look_up_signer(
    const GpgSignature& sign) -> Signer {
  LOG_D() << "Looking up key for fingerprint: " << sign.GetFingerprint();
  return {
      .key = AbstractKeyRepository::GetInstance(GetChannel())
                 .GetKey(sign.GetFingerprint()),
      .owners = sharing_key_pairs(sign),
  };
}

auto GpgFrontend::GpgVerifyResultAnalyse::analyse_signature(
    const GpgSignature& sign, Findings& findings) -> GpgVerifySigInfo {
  const auto signer = look_up_signer(sign);
  const auto summary = sign.GetSummary();

  GpgVerifySigInfo sig_info;
  sig_info.trustModel = sign.HasTrustModel();
  findings.trust_model = findings.trust_model || sig_info.trustModel;

  sig_info.signer.fingerprint = sign.GetFingerprint();
  sig_info.signer.pubkeyAlgo = sign.GetPubkeyAlgo();
  sig_info.signer.hashAlgo = sign.GetHashAlgo();
  sig_info.signer.signTime = sign.GetCreateTime().toUTC();

  if (signer.key != nullptr && !signer.owners.isEmpty()) {
    // No single identity: list every key pair that may have signed.
    QStringList uids;
    for (const auto& owner : signer.owners) {
      uids << QString("%1 (%2)").arg(owner->UID(), owner->ID());
    }
    sig_info.signer.uid = uids.join("; ");
    sig_info.signer.keyId = signer.key->ID();
    sig_info.warnings << tr("Signing key is part of more than one "
                            "key pair; any of them may "
                            "have signed: %1")
                             .arg(uids.join("; "));
    op_info_.details << uids;
    findings.shared_signer = true;
  } else if (signer.key != nullptr) {
    sig_info.signer.uid = signer.key->UID();
    sig_info.signer.nickname =
        Shell::KeyNickname(GetChannel(), signer.key.get());
    sig_info.signer.keyId = signer.key->ID();
    op_info_.details << signer.key->UID();
  } else if (!sign.GetFingerprint().isEmpty()) {
    op_info_.details << sign.GetFingerprint();
  }

  stream_ << "- " << tr("Status") << ": ";
  switch (sign.GetStatus().code) {
    case GFErrorCode::kBAD_SIGNATURE:
      stream_ << tr("Invalid Signature") << Qt::endl;
      print_signer(stream_, sign, signer);
      stream_ << "  - " << tr("This signature could not be verified")
              << Qt::endl;
      setStatus(-1);
      sig_info.validity = GpgSigValidity::kINVALID;
      findings.bad_signature = true;
      break;
    case GFErrorCode::kOK: {
      const bool is_fully_valid = (summary & kSIGSUM_VALID) != 0;
      const bool is_green = (summary & kSIGSUM_GREEN) != 0;
      const bool is_red = (summary & kSIGSUM_RED) != 0;
      // GnuPG's own verdict on the key: never valid, as with a TOFU
      // binding marked bad. gpg calls such a signature a likely forgery.
      const bool distrusted = sign.GetValidity() == GpgValidity::kNEVER;
      // A signing key several key pairs carry: valid, but by which of
      // them nobody can tell.
      const bool shared = !signer.owners.isEmpty();

      if (distrusted) {
        stream_ << tr("Signing Key Not to Be Trusted") << Qt::endl;
      } else if (shared) {
        stream_ << tr("Valid but with Issues") << Qt::endl;
      } else if (is_fully_valid && is_green && !sign.HasTrustModel()) {
        // No trust model behind it: sound, but not vouched for.
        stream_ << tr("Valid") << Qt::endl;
      } else if (is_fully_valid && is_green) {
        stream_ << tr("Fully Valid") << Qt::endl;
      } else if (is_red) {
        stream_ << tr("Valid but with Issues") << Qt::endl;
      } else {
        stream_ << tr("Valid but Not Fully Trusted") << Qt::endl;
      }

      if (distrusted) {
        sig_info.validity = GpgSigValidity::kVALID_WITH_ISSUES;
        sig_info.rejected = true;
        findings.distrusted = true;
      } else if (is_fully_valid && is_green) {
        sig_info.validity = GpgSigValidity::kFULLY_VALID;
      } else if (is_red) {
        sig_info.validity = GpgSigValidity::kVALID_WITH_ISSUES;
      } else {
        sig_info.validity = GpgSigValidity::kVALID_NOT_FULLY_TRUSTED;
      }

      // The specific warnings, said in the report and kept with the
      // signature alike.
      QStringList warnings;
      if (distrusted) {
        warnings.append(
            tr("GnuPG marks the signing key as never valid: the signature "
               "may be a forgery"));
      }
      if ((summary & kSIGSUM_SIG_EXPIRED) != 0) {
        warnings.append(tr("Signature has expired"));
      }
      if ((summary & kSIGSUM_KEY_MISSING) != 0) {
        warnings.append(tr("Signing key is missing"));
      }
      if ((summary & kSIGSUM_KEY_REVOKED) != 0) {
        warnings.append(tr("Signing key has been revoked"));
      }
      if ((summary & kSIGSUM_KEY_EXPIRED) != 0) {
        warnings.append(tr("Signing key has expired"));
      }
      if ((summary & kSIGSUM_CRL_MISSING) != 0) {
        warnings.append(tr("Certificate revocation list is missing"));
      }
      sig_info.warnings << warnings;

      if (!warnings.isEmpty()) {
        stream_ << "  - " << tr("Warnings") << ":" << Qt::endl;
        for (const auto& warning : warnings) {
          stream_ << "    - " << warning << Qt::endl;
        }
      }

      // Raising trust cannot help a key GnuPG itself rejected, nor tell
      // apart the key pairs sharing a signing key.
      if (!is_fully_valid && !is_red && !shared && warnings.isEmpty()) {
        stream_ << "  - " << tr("Tips") << ": "
                << tr("Adjust trust level to make it fully valid") << Qt::endl;
      }

      if ((summary & kSIGSUM_KEY_MISSING) == 0U) {
        if (!print_signer(stream_, sign, signer)) setStatus(0);
      } else {
        stream_ << "  - " << tr("Key ID") << ": 0x" << sign.GetFingerprint()
                << " (" << tr("not present in keyring") << ")" << Qt::endl;
      }

      setStatus(distrusted ? -1 : 1);
      break;
    }
    case GFErrorCode::kNO_PUBLIC_KEY:
      stream_ << tr("Cannot Verify due to Key Missing") << Qt::endl;
      stream_ << "  - "
              << tr("The public key needed to verify this signature is not "
                    "available")
              << Qt::endl;
      setStatus(0);  /// < key missing: unverified, not a failure
      print_unknown_signer(stream_, sign);
      print_signature_facts(stream_, sign);
      unknown_signer_fpr_list_.push_back(sign.GetFingerprint());
      sig_info.validity = GpgSigValidity::kKEY_MISSING;
      break;
    case GFErrorCode::kKEY_REVOKED:
      stream_ << tr("Key Revoked") << Qt::endl;
      if (sign.IsKeyRevokedAtSigning()) {
        // rPGP: the key was revoked before it made this signature.
        stream_ << "  - "
                << tr("The signing key had already been revoked when this "
                      "signature was made")
                << Qt::endl;
      } else {
        stream_ << "  - "
                << tr("The signature is mathematically valid but the signing "
                      "key has been revoked")
                << Qt::endl;
      }
      print_signer(stream_, sign, signer);
      setStatus(-1);
      sig_info.validity = GpgSigValidity::kKEY_REVOKED;
      sig_info.rejected = sign.IsKeyRevokedAtSigning();
      break;
    case GFErrorCode::kSIGNATURE_EXPIRED:
      stream_ << tr("Signature Expired") << Qt::endl;
      stream_ << "  - " << tr("The signature is valid but has expired")
              << Qt::endl;
      print_signer(stream_, sign, signer);
      setStatus(-1);
      sig_info.validity = GpgSigValidity::kSIG_EXPIRED;
      break;
    case GFErrorCode::kKEY_EXPIRED:
      stream_ << tr("Signing Key Expired") << Qt::endl;
      if (sign.IsKeyExpiredAtSigning()) {
        // rPGP: the key had expired before it made this signature, so
        // the signature itself is not valid.
        stream_ << "  - "
                << tr("The signing key had already expired when this "
                      "signature was made")
                << Qt::endl;
      } else {
        stream_ << "  - "
                << tr("The signature is valid but the signing key has expired")
                << Qt::endl;
      }
      if (!print_signer(stream_, sign, signer)) setStatus(0);
      if (sign.IsKeyExpiredAtSigning()) setStatus(-1);
      sig_info.validity = GpgSigValidity::kKEY_EXPIRED;
      sig_info.rejected = sign.IsKeyExpiredAtSigning();
      break;
    case GFErrorCode::kWRONG_KEY_USAGE:
      stream_ << tr("Signing Key Not Authorized") << Qt::endl;
      stream_ << "  - "
              << tr("The signature is mathematically valid but the "
                    "certificate does not authorize this key to sign")
              << Qt::endl;
      print_signer(stream_, sign, signer);
      setStatus(-1);
      sig_info.validity = GpgSigValidity::kKEY_NOT_AUTHORIZED;
      sig_info.warnings << tr(
          "Signing key is not authorized by its "
          "certificate");
      findings.not_authorized = true;
      break;
    case GFErrorCode::kUNSUPPORTED_ALGORITHM:
      // Refused for its algorithm, not because it does not match the data.
      // GnuPG reports an unknown public-key algorithm the same way, so only
      // a hash known to be weak is blamed.
      if (IsWeakHashAlgo(sign.GetHashAlgo())) {
        stream_ << tr("Weak Hash Algorithm") << Qt::endl;
        stream_ << "  - "
                << tr("The signature relies on %1, a hash algorithm too "
                      "weak to trust, so it is not accepted")
                       .arg(sign.GetHashAlgo())
                << Qt::endl;
        sig_info.warnings
            << tr("Signature relies on a weak hash algorithm (%1)")
                   .arg(sign.GetHashAlgo());
        findings.weak_hash = true;
      } else {
        stream_ << tr("Unsupported Algorithm") << Qt::endl;
        stream_ << "  - "
                << tr("The signature uses an algorithm that cannot be "
                      "checked here, so it is not accepted")
                << Qt::endl;
        sig_info.warnings << tr(
            "Signature uses an algorithm that cannot be checked here");
        findings.unsupported_algo = true;
      }
      print_signer(stream_, sign, signer);
      setStatus(-1);
      sig_info.validity = GpgSigValidity::kINVALID;
      break;
    case GFErrorCode::kGENERAL:
      if (sign.IsFromTheFuture()) {
        // Refused, like a bad signature, but for its date: the fix is a
        // clock, not the data.
        stream_ << tr("Signature Dated in the Future") << Qt::endl;
        stream_ << "  - "
                << tr("The signature says it was made later than now, so "
                      "it is not accepted. Check this computer's clock, "
                      "or ask the signer to check theirs.")
                << Qt::endl;
        print_signer(stream_, sign, signer);
        setStatus(-1);
        sig_info.validity = GpgSigValidity::kINVALID;
        sig_info.warnings << tr("Signature is dated in the future");
        break;
      }
      stream_ << tr("Verification Error") << Qt::endl;
      stream_ << "  - " << tr("An error occurred during signature verification")
              << Qt::endl;
      setStatus(-1);
      sig_info.validity = GpgSigValidity::kERROR;
      break;
    default:
      stream_ << tr("Unknown Error") << Qt::endl;
      stream_ << "  - " << tr("Key Fingerprint") << ": "
              << Shell::FormatFingerprint(sign.GetFingerprint()) << Qt::endl;
      setStatus(-1);
      sig_info.validity = GpgSigValidity::kUNKNOWN;
  }

  // Valid, but not to be credited to one identity: never shown as a plain
  // good signature.
  if (!signer.owners.isEmpty() &&
      (sig_info.validity == GpgSigValidity::kFULLY_VALID ||
       sig_info.validity == GpgSigValidity::kVALID_NOT_FULLY_TRUSTED)) {
    sig_info.validity = GpgSigValidity::kVALID_WITH_ISSUES;
  }
  return sig_info;
}

void GpgFrontend::GpgVerifyResultAnalyse::print_unknown_signer(
    QTextStream& stream, const GpgSignature& sign) {
  stream << "- " << tr("Signed By") << "(" << tr("Fingerprint") << ")"
         << ": "
         << (sign.GetFingerprint().isEmpty() ? tr("<unknown>")
                                             : sign.GetFingerprint())
         << Qt::endl;
}

void GpgFrontend::GpgVerifyResultAnalyse::print_signature_facts(
    QTextStream& stream, const GpgSignature& sign) {
  stream << "- " << tr("Public Key Algo") << ": " << sign.GetPubkeyAlgo()
         << Qt::endl;
  stream << "- " << tr("Hash Algo") << ": " << sign.GetHashAlgo() << Qt::endl;
  stream << "- " << tr("Sign Date") << "(" << tr("UTC") << ")"
         << ": " << QLocale().toString(sign.GetCreateTime().toUTC())
         << Qt::endl;
  stream << "- " << tr("Sign Date") << "(" << tr("Localized") << ")"
         << ": " << QLocale().toString(sign.GetCreateTime()) << Qt::endl;
}

auto GpgFrontend::GpgVerifyResultAnalyse::print_signer(QTextStream& stream,
                                                       const GpgSignature& sign,
                                                       const Signer& signer)
    -> bool {
  const auto& key = signer.key;
  if (key != nullptr && !signer.owners.isEmpty()) {
    // The key alone cannot tell these key pairs apart, and naming the
    // one a lookup lands on would credit the signature to an identity it
    // does not prove.
    stream << "- " << tr("Signed By") << ": "
           << tr("Cannot be told apart, see below") << Qt::endl;
    stream << "- " << tr("Key ID") << ": " << key->ID() << Qt::endl;
    stream << "  - " << tr("Warning") << ": "
           << tr("This signing key is part of more than one key pair in "
                 "your keyring, and the signature does not say which of "
                 "them made it. Each of them may have signed:")
           << Qt::endl;
    for (const auto& owner : signer.owners) {
      stream << "    - " << owner->UID() << " ("
             << Shell::FormatFingerprint(owner->Fingerprint()) << ")"
             << Qt::endl;
    }
    setStatus(0);
  } else if (key != nullptr) {
    stream << "- " << tr("Signed By") << ": " << key->UID() << Qt::endl;
    writeNickname(stream, key);

    if (key->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY) {
      stream << "- " << tr("Key ID") << ": " << key->ID() << " ("
             << tr("Subkey") << ")" << Qt::endl;
    } else {
      stream << "- " << tr("Key ID") << ": " << key->ID() << " ("
             << tr("Primary Key") << ")" << Qt::endl;
    }
    stream << "- " << tr("Key Create Date") << ": "
           << QLocale().toString(key->CreationTime()) << Qt::endl;

  } else {
    print_unknown_signer(stream, sign);
    setStatus(0);
  }

  print_signature_facts(stream, sign);
  stream << Qt::endl;

  return key != nullptr;
}

auto GpgFrontend::GpgVerifyResultAnalyse::sharing_key_pairs(
    const GpgSignature& sign) -> GpgKeyPtrList {
  if (sign.GetFingerprint().isEmpty()) return {};
  return GpgKeyRepository::GetInstance(GetChannel())
      .KeyPairsSharingKey(sign.GetFingerprint());
}

auto GpgFrontend::GpgVerifyResultAnalyse::TakeChargeOfResult()
    -> GpgFrontend::GpgVerifyResult {
  return result_;
}

auto GpgFrontend::GpgVerifyResultAnalyse::GetUnknownSignatures() const
    -> QStringList {
  return unknown_signer_fpr_list_;
}
