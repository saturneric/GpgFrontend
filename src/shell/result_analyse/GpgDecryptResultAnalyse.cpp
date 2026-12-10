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

#include "GpgDecryptResultAnalyse.h"

#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/utils/GpgUtils.h"

GpgFrontend::GpgDecryptResultAnalyse::GpgDecryptResultAnalyse(
    int channel, const GFError& m_error, GpgDecryptResult m_result)
    : GpgResultAnalyse(channel), error_(m_error), result_(m_result) {}

void GpgFrontend::GpgDecryptResultAnalyse::doAnalyse() {
  auto recipients = this->result_.Recipients();

  setOperation(kOperation);
  recordEngineError(error_, result_.ErrorDetail());

  stream_ << "# " << tr("Decrypt Operation") << " (" << EngineInfo() << ") ";

  if (error_.Ok()) {
    stream_ << "- " << tr("Success") << " " << Qt::endl;
  } else {
    stream_ << "- " << tr("Failed") << ": " << DescribeGFError(error_).second
            << Qt::endl;
    setStatus(-1);
    if (!result_.ErrorDetail().isEmpty()) {
      stream_ << "    - " << tr("Detail") << ": " << result_.ErrorDetail()
              << Qt::endl;
    }
    if (!result_.UnsupportedAlgorithm().isEmpty()) {
      stream_ << Qt::endl;
      stream_ << "## " << tr("Unsupported Algo") << ": "
              << result_.UnsupportedAlgorithm() << Qt::endl;
    }
  }

  stream_ << Qt::endl;

  // Without integrity protection a tampered message decrypts to altered
  // plaintext that nothing can detect, so the output is withheld (status -1)
  // rather than released with a warning. This holds for symmetric messages
  // too, which carry no recipients.
  bool unprotected = false;
  if (error_.Ok() && result_.IsGood()) {
    op_info_.messageIntegrityProtected = result_.MessageIntegrityProtected();
    unprotected = !op_info_.messageIntegrityProtected;
    if (unprotected) setStatus(-1);
  }

  // RFC 9580 §9.3 / §12.2: a deprecated cipher, or one the decrypting key does
  // not prefer, is still decrypted, but the user is told. Password messages
  // carry no recipients, so this is reported outside the recipient section.
  const auto cipher_warning = result_.CipherWarning();
  if (error_.Ok() && !cipher_warning.isEmpty()) {
    stream_ << "- " << tr("Cipher Warning") << ": " << cipher_warning
            << Qt::endl;
    setStatus(0);
  }

  // The message's own facts. A message encrypted to a passphrase carries no
  // recipients, but once decrypted it has them all the same.
  const bool decrypted = error_.Ok() && result_.IsGood();
  if (!recipients.empty() || decrypted) {
    stream_ << Qt::endl;

    stream_ << "## " << tr("General State") << ": " << Qt::endl;

    op_info_.filename = result_.Filename();
    op_info_.mimeEncoded = result_.MIME();
    op_info_.symmetricAlgo = result_.SymmetricEncryptionAlgorithm();

    if (!result_.Filename().isEmpty()) {
      stream_ << "- " << tr("File Name") << ": " << result_.Filename()
              << Qt::endl;
    }
    stream_ << "- " << tr("MIME") << ": "
            << (result_.MIME() ? tr("true") : tr("false")) << Qt::endl;

    stream_ << "- " << tr("Message Integrity Protection") << ": "
            << (result_.MessageIntegrityProtected() ? tr("true") : tr("false"))
            << Qt::endl;

    if (!result_.SymmetricEncryptionAlgorithm().isEmpty()) {
      stream_ << "- " << tr("Symmetric Encryption Algorithm") << ": "
              << result_.SymmetricEncryptionAlgorithm() << Qt::endl;
    }

    stream_ << Qt::endl << Qt::endl;

    if (recipients.size() > 0) {
      stream_ << "## " << tr("Recipient(s)") << ": " << Qt::endl << Qt::endl;
    }

    int index = 0;
    for (const auto& recipient : recipients) {
      // check
      if (recipient.keyid == nullptr) continue;
      stream_ << "### " << tr("Recipient") << " [" << ++index << "]: ";
      print_recipient(stream_, recipient);
      stream_ << Qt::endl
              << "---------------------------------------" << Qt::endl
              << Qt::endl;
    }

    stream_ << Qt::endl;
  }

  stream_ << Qt::endl;

  if (status_ > 0) {
    if (!op_info_.filename.isEmpty()) {
      op_info_.description =
          tr("Decrypted successfully. The original filename is \"%1\".")
              .arg(op_info_.filename);
    } else {
      op_info_.description = tr(
          "The message has been decrypted successfully and is now readable.");
    }
  } else if (status_ == 0) {
    int unknown = 0;
    for (const auto& r : op_info_.recipients) {
      if (!r.keyFound && !r.hidden) unknown++;
    }
    op_info_.description =
        unknown > 0
            ? tr("Decrypted, but %n recipient key(s) could not be found in "
                 "your keyring.",
                 "", unknown)
            : tr("Decrypted with warnings. Please review the details.");
  } else if (unprotected) {
    op_info_.description =
        tr("The output was withheld: this message has no integrity "
           "protection, so tampering with it cannot be detected. It may be a "
           "legacy message.");
  } else {
    const auto detail = result_.ErrorDetail();
    op_info_.description =
        tr("Decryption failed: %1.")
            .arg(detail.isEmpty() ? DescribeGFError(error_).second : detail);
  }
}

void GpgFrontend::GpgDecryptResultAnalyse::print_recipient(
    QTextStream& stream, const GpgRecipient& recipient) {
  // The sender hid who the message is for (gpg --throw-keyids): such a
  // recipient is listed by the all-zero wildcard key ID. No key can be looked
  // up for it, and none is missing, so it lowers nothing.
  const bool hidden = recipient.keyid == QString(16, QChar('0'));
  GpgAbstractKeyPtr key;
  if (!hidden) {
    key = AbstractKeyRepository::GetInstance(GetChannel())
              .GetKey(recipient.keyid);
  }

  GpgRecipientInfo ri;
  ri.keyId = recipient.keyid;
  ri.pubkeyAlgo = recipient.pubkey_algo;

  if (hidden) {
    ri.uid = tr("Hidden recipient");
    ri.hidden = true;
    op_info_.details << ri.uid;
    stream << ri.uid;
  } else if (key != nullptr) {
    ri.uid = key->UID();
    ri.fingerprint = key->Fingerprint();
    ri.keyFound = true;
    op_info_.details << key->UID();
    stream << key->Name();
    if (!key->Comment().isEmpty()) stream << "(" << key->Comment() << ")";
    if (!key->Email().isEmpty()) stream << "<" << key->Email() << ">";
  } else {
    const auto kid = u"0x%1"_s.arg(recipient.keyid);
    ri.keyFound = false;
    op_info_.details << kid;
    stream << tr("<unknown>") << " (" << kid << ")";
    setStatus(0);
  }

  op_info_.recipients.append(ri);

  stream << Qt::endl;

  stream << "- " << tr("Key ID") << ": " << recipient.keyid;
  if (key != nullptr) {
    stream << " ("
           << (key->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY
                   ? tr("Subkey")
                   : tr("Primary Key"))
           << ")";
  }

  stream << Qt::endl;

  stream << "- " << tr("Public Key Algo") << ": " << recipient.pubkey_algo
         << Qt::endl;
  stream << "- " << tr("Status") << ": "
         << DescribeGFError(recipient.status).second << Qt::endl;
}
