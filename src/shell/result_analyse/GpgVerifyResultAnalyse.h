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

#pragma once

#include "GFShellExport.h"
#include "GpgResultAnalyse.h"
#include "core/model/GpgSignature.h"
#include "core/model/GpgVerifyResult.h"

namespace GpgFrontend {

/**
 * @brief Analyses a GpgVerifyResult and formats a human-readable verification
 * report.
 *
 * The generated report covers the overall success or failure, the sign
 * timestamp, and per-signature details including validity, trust level,
 * expiry, revocation, and missing-key conditions. Fingerprints of signatures
 * whose public key is not present in the keyring are collected and available
 * via GetUnknownSignatures().
 */
class GF_SHELL_EXPORT GpgVerifyResultAnalyse : public GpgResultAnalyse {
  Q_OBJECT
 public:
  /// The operation this analyser describes.
  static constexpr GpgOperation kOperation = GpgOperation::kVERIFY;

  /**
   * @brief Construct the analyser with the verification result to examine.
   *
   * @param channel OpenPGP context channel
   * @param error the error the verify operation returned (either engine)
   * @param result verification result object containing the signature list
   */
  explicit GpgVerifyResultAnalyse(int channel, const GFError &error,
                                  GpgVerifyResult result);

  /**
   * @brief Transfer ownership of the underlying GpgVerifyResult out of this
   * object.
   *
   * @return the GpgVerifyResult held by this analyser
   */
  auto TakeChargeOfResult() -> GpgVerifyResult;

  /**
   * @brief Return fingerprints of signatures whose public key was not found in
   * the keyring.
   *
   * Populated during doAnalyse() for each signature whose status is
   * kNO_PUBLIC_KEY.
   *
   * @return list of fingerprint strings for unknown signers
   */
  [[nodiscard]] auto GetUnknownSignatures() const -> QStringList;

 protected:
  /**
   * @brief Write the formatted verification report to stream_.
   *
   * Reports the overall status and, for each signature, its validity,
   * trust level, and any warnings (expired signature/key, revoked key,
   * missing CRL). Collects unknown-signer fingerprints into
   * unknown_signer_fpr_list_.
   */
  void doAnalyse() final;

 private:
  /// A signing key as found in the keyring, and the key pairs carrying it
  /// when more than one does (see sharing_key_pairs()).
  struct Signer {
    GpgAbstractKeyPtr key;
    GpgKeyPtrList owners;
  };

  /// What the signatures came to, for the summary under the report.
  struct Findings {
    bool bad_signature = false;   ///< one does not match the data
    bool not_authorized = false;  ///< the certificate does not let it sign
    /// A signer's validity comes from a trust model (GnuPG); rPGP has none,
    /// so its valid signatures must not be summarized as trusted.
    bool trust_model = false;
    bool shared_signer = false;  ///< a signing key in several key pairs
    bool distrusted = false;     ///< GnuPG rated a signing key never valid
    bool weak_hash = false;      ///< refused for its weak hash algorithm
    /// Refused for an algorithm that is not a known weak hash.
    bool unsupported_algo = false;
  };

  /// Look up the key that made @p sign, once for the whole analysis.
  auto look_up_signer(const GpgSignature &sign) -> Signer;

  /**
   * @brief Grade one signature: write its section of the report and return
   * what the cards and the phone show for it, from one verdict.
   *
   * @param sign the signature
   * @param findings what the summary needs, added to
   * @return the signature's record
   */
  auto analyse_signature(const GpgSignature &sign, Findings &findings)
      -> GpgVerifySigInfo;

  /**
   * @brief Write who made a signature, as far as the keyring knows.
   *
   * A key the keyring has gives its UID, key ID and creation date; a signing
   * key several key pairs carry names all of them; an unknown one gives the
   * fingerprint. Either of the last two lowers the status to 0. The
   * signature's algorithms and dates follow.
   *
   * @param stream output stream to write into
   * @param sign signature to describe
   * @param signer its key, from look_up_signer()
   * @return true if the key was found, false if the signer is unknown
   */
  auto print_signer(QTextStream &stream, const GpgSignature &sign,
                    const Signer &signer) -> bool;

  /// Write the fingerprint of a signer the keyring does not have.
  static void print_unknown_signer(QTextStream &stream,
                                   const GpgSignature &sign);

  /// Write a signature's algorithms and its dates.
  static void print_signature_facts(QTextStream &stream,
                                    const GpgSignature &sign);

  /**
   * @brief The key pairs carrying the key that made @p sign, when more
   * than one does; empty otherwise.
   *
   * Such a signature cannot say which of them signed, so the report names
   * all of them instead of the one a lookup happens to land on.
   */
  auto sharing_key_pairs(const GpgSignature &sign) -> GpgKeyPtrList;

  // gpgme error code from the verify operation
  GFError error_;
  // Verification result containing the signature list
  GpgVerifyResult result_;
  // Fingerprints of signers whose key was not found
  QStringList unknown_signer_fpr_list_;
};

}  // namespace GpgFrontend
