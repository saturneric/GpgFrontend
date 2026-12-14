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

#include "shell/present/KeyPresentation.h"

#include "core/function/openpgp/helper/OpSupport.h"
#include "core/function/openpgp/support/KeyGenerationOpSupport.h"
#include "core/function/openpgp/support/KeyImportExportOpSupport.h"
#include "core/function/openpgp/support/KeyManagementOpSupport.h"
#include "core/function/openpgp/support/UserIdOperaOpSupport.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGroup.h"
#include "core/model/GpgSubKey.h"
#include "core/model/GpgUID.h"
#include "core/utils/GpgUtils.h"

namespace GpgFrontend::Shell {

// Every translate() spells its context out: lupdate reads no helper that
// hides it. Words the phone's QML said first keep its context ("Wording"),
// and so their translations.

namespace {

auto IsUsablePart(const GpgSubKey& part) -> bool {
  return !part.IsRevoked() && !part.IsExpired() && !part.IsDisabled();
}

auto Label(const GpgAbstractKey& key) -> QString {
  if (key.Email().isEmpty()) return key.Name();
  if (key.Name().isEmpty()) return key.Email();
  return QStringLiteral("%1 <%2>").arg(key.Name(), key.Email());
}

}  // namespace

auto ExpiryOrNull(const QDateTime& expires) -> QDateTime {
  if (!expires.isValid() || expires.toSecsSinceEpoch() <= 0) return {};
  return expires;
}

auto ExpiryOrNull(const GpgAbstractKey* key) -> QDateTime {
  return key == nullptr ? QDateTime() : ExpiryOrNull(key->ExpirationTime());
}

auto KeyCapabilitiesOf(const GpgAbstractKey* key) -> KeyCapabilities {
  KeyCapabilities caps;
  if (key == nullptr) return caps;

  switch (key->KeyType()) {
    case GpgAbstractKeyType::kGPG_KEYGROUP:
      caps.encrypt = true;
      return caps;
    case GpgAbstractKeyType::kGPG_SUBKEY: {
      caps.certify = key->IsHasCertCap();
      caps.encrypt = key->IsHasEncrCap();
      caps.sign = key->IsHasSignCap();
      caps.authenticate = key->IsHasAuthCap();
      const auto* s_key = dynamic_cast<const GpgSubKey*>(key);
      caps.restricted_encrypt = s_key != nullptr && s_key->IsADSK();
      return caps;
    }
    case GpgAbstractKeyType::kGPG_KEY:
      break;
    case GpgAbstractKeyType::kNONE:
      return caps;
  }

  if (key->IsRevoked() || key->IsExpired() || key->IsDisabled()) return caps;
  const auto* g_key = dynamic_cast<const GpgKey*>(key);
  if (g_key == nullptr) return caps;

  for (const auto& part : g_key->SubKeys()) {
    if (!IsUsablePart(part)) continue;
    // An ADSK is not the owner's own encryption key.
    if (part.IsADSK()) {
      caps.restricted_encrypt = true;
      continue;
    }
    caps.certify = caps.certify || part.IsHasCertCap();
    caps.encrypt = caps.encrypt || part.IsHasEncrCap();
    caps.sign = caps.sign || part.IsHasSignCap();
    caps.authenticate = caps.authenticate || part.IsHasAuthCap();
  }
  return caps;
}

auto CapabilityLetters(const KeyCapabilities& caps) -> QString {
  QString letters;
  if (caps.certify) letters += QLatin1Char('C');
  if (caps.encrypt) letters += QLatin1Char('E');
  if (caps.sign) letters += QLatin1Char('S');
  if (caps.authenticate) letters += QLatin1Char('A');
  if (caps.restricted_encrypt) letters += QLatin1Char('R');
  return letters;
}

auto KeySecretStateOf(const GpgAbstractKey* key) -> KeySecretState {
  KeySecretState state;
  const auto* g_key = dynamic_cast<const GpgKey*>(key);
  if (g_key == nullptr || key->KeyType() != GpgAbstractKeyType::kGPG_KEY) {
    return state;
  }
  if (!g_key->IsPrivateKey()) return state;

  state.secret = true;
  state.primary_secret = g_key->IsHasMasterKey();
  // The primary is surfaced as the first of the subkeys.
  const auto subkeys = g_key->SubKeys();
  state.primary_on_card =
      state.primary_secret && !subkeys.isEmpty() && subkeys.front().IsCardKey();
  state.any_on_card =
      std::any_of(subkeys.cbegin(), subkeys.cend(),
                  [](const GpgSubKey& s_key) { return s_key.IsCardKey(); });
  return state;
}

auto KeyTypeMark(const KeySecretState& state) -> QString {
  if (!state.secret) return QStringLiteral("pub");
  QString mark = QStringLiteral("pub/sec");
  if (!state.primary_secret) mark += QLatin1Char('#');
  if (state.any_on_card) mark += QLatin1Char('^');
  return mark;
}

auto CapabilityWords(const KeyCapabilities& caps) -> QStringList {
  QStringList words;
  if (caps.certify) words << QCoreApplication::translate("Wording", "Certify");
  if (caps.encrypt) words << QCoreApplication::translate("Wording", "Encrypt");
  if (caps.sign) words << QCoreApplication::translate("Wording", "Sign");
  if (caps.authenticate) {
    words << QCoreApplication::translate("Wording", "Authenticate");
  }
  if (caps.restricted_encrypt) {
    words << QCoreApplication::translate("Wording", "Re-encrypt");
  }
  return words;
}

auto FingerprintGroups(const QString& fingerprint) -> QStringList {
  QString digits;
  digits.reserve(fingerprint.size());
  for (const auto c : fingerprint) {
    if (!c.isSpace()) digits.append(c);
  }

  // As gpg prints them: 40 digits in fours, the 64 of a v5 or v6 key in
  // fives.
  const qsizetype width = digits.size() == 64 ? 5 : 4;
  QStringList groups;
  for (qsizetype at = 0; at < digits.size(); at += width) {
    groups << digits.mid(at, width);
  }
  return groups;
}

auto FormatFingerprint(const QString& fingerprint) -> QString {
  return FingerprintGroups(fingerprint).join(QLatin1Char(' '));
}

auto KeyIdOfFingerprint(const QString& fingerprint) -> QString {
  const auto digits = FingerprintGroups(fingerprint).join(QString{});
  if (digits.size() == 40) return digits.right(16);
  if (digits.size() == 64) return digits.left(16);
  return digits;
}

auto CheckOwnKeyChange(const GpgAbstractKey* key) -> OwnKeyChange {
  if (key == nullptr || key->KeyType() != GpgAbstractKeyType::kGPG_KEY) {
    return OwnKeyChange::kNotAKey;
  }
  const auto* g_key = dynamic_cast<const GpgKey*>(key);
  if (g_key == nullptr) return OwnKeyChange::kNotAKey;
  if (!g_key->IsPrivateKey()) return OwnKeyChange::kNotOwn;
  // Every change is certified by the primary key, whose secret it takes.
  if (!g_key->IsHasMasterKey()) return OwnKeyChange::kPrimaryOffline;
  if (g_key->IsRevoked()) return OwnKeyChange::kRevoked;
  return OwnKeyChange::kAllowed;
}

auto KeyEditCapabilitiesOf(const GpgAbstractKey* key, int channel)
    -> KeyEditCapabilities {
  if (CheckOwnKeyChange(key) != OwnKeyChange::kAllowed) return {};
  return {
      .add_subkey = IsOpSupported<GenerateSubKeyTag>(channel),
      .set_expiration = IsOpSupported<SetExpireOpTag>(channel),
      .revoke_subkey = IsOpSupported<RevokeSubKeyOpTag>(channel),
      .delete_subkey = IsOpSupported<DeleteSubKeyOpTag>(channel),
      .change_passphrase = IsOpSupported<ModifyKeyPassphraseOpTag>(channel),
      .revoke_key = IsOpSupported<GenerateRevCertOpTag>(channel) &&
                    IsOpSupported<ImportRevCertOpTag>(channel),
      .save_revocation = IsOpSupported<GenerateRevCertOpTag>(channel),
      .add_uid = IsOpSupported<AddUserIdOpTag>(channel),
      .set_primary_uid = IsOpSupported<SetPrimaryUserIdOpTag>(channel),
      .revoke_uid = IsOpSupported<RevokeUserIdOpTag>(channel),
      .delete_uid = IsOpSupported<DeleteUserIdOpTag>(channel),
  };
}

auto IsSecondaryUserId(const GpgKey& key, const QString& uid) -> bool {
  const auto uids = key.UIDs();
  if (uids.isEmpty() || uids.front().GetUID() == uid) return false;
  return std::any_of(uids.cbegin(), uids.cend(),
                     [&uid](const GpgUID& u) { return u.GetUID() == uid; });
}

auto SubkeyPositions(const GpgKey& key, const QStringList& fingerprints)
    -> std::optional<QList<int>> {
  const auto parts = key.SubKeys();
  QList<int> positions;
  for (const auto& fpr : fingerprints) {
    const auto it = std::find_if(
        parts.cbegin(), parts.cend(), [&fpr](const GpgSubKey& part) {
          return part.Fingerprint().compare(fpr, Qt::CaseInsensitive) == 0;
        });
    if (it == parts.cend()) return std::nullopt;
    positions.append(static_cast<int>(std::distance(parts.cbegin(), it)));
  }
  return positions;
}

auto DescribeOwnKeyChange(OwnKeyChange change) -> QString {
  switch (change) {
    case OwnKeyChange::kAllowed:
      return {};
    case OwnKeyChange::kNotAKey:
      return QCoreApplication::translate("GpgFrontend::UI::KeyActionState",
                                         "Only available for a key, not a key "
                                         "group.");
    case OwnKeyChange::kNotOwn:
      return QCoreApplication::translate(
          "GpgFrontend::UI::KeyActionState",
          "Only available for a key you own the private half of.");
    case OwnKeyChange::kPrimaryOffline:
      return QCoreApplication::translate(
          "GpgFrontend::Shell::KeyPresentation",
          "The secret of this key's primary key is not here, so the key "
          "cannot be changed here.");
    case OwnKeyChange::kRevoked:
      return QCoreApplication::translate(
          "GpgFrontend::Shell::KeyPresentation",
          "This key has been revoked and is changed no more.");
  }
  return {};
}

auto KeyDeletionFactsOf(const GpgAbstractKeyPtrList& keys)
    -> QList<KeyDeletionFacts> {
  QList<KeyDeletionFacts> facts;
  for (const auto& key : keys) {
    if (key == nullptr) continue;
    KeyDeletionFacts entry;
    entry.label = Label(*key);
    if (entry.label.isEmpty()) entry.label = key->ID();
    entry.group = key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP;
    entry.secret = !entry.group && key->IsPrivateKey();
    facts << entry;
  }
  return facts;
}

auto DescribeKeyDeletion(const QList<KeyDeletionFacts>& entries)
    -> KeyDeletionText {
  KeyDeletionText text;
  if (entries.isEmpty()) return text;

  const auto count = static_cast<int>(entries.size());
  int secrets = 0;
  int groups = 0;
  for (const auto& entry : entries) {
    text.keys << entry.label;
    if (entry.secret) ++secrets;
    if (entry.group) ++groups;
  }
  text.removes_secret = secrets > 0;

  text.title =
      QCoreApplication::translate("GpgFrontend::UI::KeyMgmt", "Deleting Keys");
  text.question =
      count == 1
          ? QCoreApplication::translate("GpgFrontend::Shell::KeyPresentation",
                                        "Delete this key?")
          : QCoreApplication::translate("GpgFrontend::Shell::KeyPresentation",
                                        "Delete these %n keys?", nullptr,
                                        count);

  if (secrets > 0) {
    text.consequence =
        count == 1
            ? QCoreApplication::translate(
                  "GpgFrontend::Shell::KeyPresentation",
                  "This is your own key: its secret key is deleted with it. "
                  "Without it you can no longer read messages encrypted to "
                  "it or sign with it. Back it up first if you may need it "
                  "again. This cannot be undone.")
            : QCoreApplication::translate(
                  "GpgFrontend::Shell::KeyPresentation",
                  "%n of them are your own keys: their secret keys are "
                  "deleted with them. Without them you can no longer read "
                  "messages encrypted to them or sign with them. Back them "
                  "up first if you may need them again. This cannot be "
                  "undone.",
                  nullptr, secrets);
  } else if (groups == count) {
    text.consequence =
        QCoreApplication::translate("GpgFrontend::Shell::KeyPresentation",
                                    "Only the key groups are deleted; the "
                                    "keys in them stay.");
  } else if (count == 1) {
    text.consequence = QCoreApplication::translate(
        "GpgFrontend::Shell::KeyPresentation",
        "You will no longer be able to encrypt to this key or check its "
        "signatures until you import it again.");
  } else {
    text.consequence = QCoreApplication::translate(
        "GpgFrontend::Shell::KeyPresentation",
        "You will no longer be able to encrypt to these keys or check "
        "their signatures until you import them again.");
  }
  return text;
}

auto FailureKindOf(const GFError& err) -> QString {
  switch (err.code) {
    case GFErrorCode::kNO_SECRET_KEY:
    case GFErrorCode::kUNUSABLE_SECRET_KEY:
      return u"no_secret_key"_s;
    case GFErrorCode::kNO_PUBLIC_KEY:
    case GFErrorCode::kUNUSABLE_PUBLIC_KEY:
      return u"no_public_key"_s;
    case GFErrorCode::kNO_KEY:
      return u"no_key"_s;
    case GFErrorCode::kBAD_PASSPHRASE:
      return u"bad_passphrase"_s;
    case GFErrorCode::kNO_PASSPHRASE:
      return u"no_passphrase"_s;
    case GFErrorCode::kNO_DATA:
    case GFErrorCode::kBAD_ARMOR:
    case GFErrorCode::kINVALID_DATA:
      return u"not_openpgp"_s;
    case GFErrorCode::kBAD_DATA:
      return u"damaged"_s;
    case GFErrorCode::kDECRYPT_FAILED:
      return u"decrypt_failed"_s;
    case GFErrorCode::kBAD_SIGNATURE:
      return u"bad_signature"_s;
    case GFErrorCode::kKEY_EXPIRED:
      return u"key_expired"_s;
    case GFErrorCode::kKEY_REVOKED:
      return u"key_revoked"_s;
    case GFErrorCode::kUNSUPPORTED_ALGORITHM:
      return u"unsupported_algorithm"_s;
    default:
      return {};
  }
}

auto FailureExplanation(const QString& kind) -> QString {
  // Spelled out per kind: lupdate reads only literal contexts and sources.
  if (kind == u"no_secret_key"_s) {
    return QCoreApplication::translate("Wording",
                                       "This cannot be decrypted because no "
                                       "matching secret key is available.");
  }
  if (kind == u"no_public_key"_s) {
    return QCoreApplication::translate(
        "Wording", "The public key this needs is not in your keys.");
  }
  if (kind == u"no_key"_s) {
    return QCoreApplication::translate(
        "Wording", "The key this needs is not in your keys.");
  }
  if (kind == u"bad_passphrase"_s) {
    return QCoreApplication::translate(
        "Wording", "The passphrase was wrong. Try again with the right one.");
  }
  if (kind == u"no_passphrase"_s) {
    return QCoreApplication::translate(
        "Wording", "No passphrase was given, so the key could not be used.");
  }
  if (kind == u"not_openpgp"_s) {
    return QCoreApplication::translate(
        "Wording", "This is not OpenPGP data, or not complete.");
  }
  if (kind == u"damaged"_s) {
    return QCoreApplication::translate(
        "Wording", "The OpenPGP data is damaged and cannot be read.");
  }
  if (kind == u"decrypt_failed"_s) {
    return QCoreApplication::translate("Wording",
                                       "The message could not be decrypted. "
                                       "It may be damaged or made for another "
                                       "key.");
  }
  if (kind == u"bad_signature"_s) {
    return QCoreApplication::translate(
        "Wording", "The signature does not match the data.");
  }
  if (kind == u"key_expired"_s) {
    return QCoreApplication::translate(
        "Wording", "The key has expired and can no longer be used for this.");
  }
  if (kind == u"key_revoked"_s) {
    return QCoreApplication::translate(
        "Wording", "The key was revoked and can no longer be used for this.");
  }
  if (kind == u"unsupported_algorithm"_s) {
    return QCoreApplication::translate(
        "Wording", "This uses an algorithm this app does not support.");
  }
  return {};
}

auto DescribeErrorForPeople(const GFError& err) -> FriendlyErrorText {
  // An engine that reports success but hands back nothing has still failed:
  // describing its success code would read as "Success". The words were the
  // phone's first; their context keeps their translations.
  const auto failed =
      err.Ok() ? GFError::Application(GFErrorCode::kGENERAL) : err;
  if (failed.Canceled()) {
    return {u"cancelled"_s,
            QCoreApplication::translate("GpgFrontend::Mobile::ErrorWording",
                                        "Cancelled.")};
  }
  // The passphrase kinds as every failure is classed, so a sheet and an
  // operation's report never tell one error two ways.
  const auto kind = FailureKindOf(failed);
  if (kind == u"bad_passphrase"_s) {
    return {kind,
            QCoreApplication::translate("GpgFrontend::Mobile::ErrorWording",
                                        "The passphrase was wrong. Try "
                                        "again with the right one.")};
  }
  if (kind == u"no_passphrase"_s) {
    return {kind,
            QCoreApplication::translate("GpgFrontend::Mobile::ErrorWording",
                                        "No passphrase was given, so the "
                                        "key could not be used.")};
  }
  switch (failed.code) {
    case GFErrorCode::kINVALID_VALUE:
    case GFErrorCode::kINVALID_ARGUMENT:
      return {u"invalid"_s,
              QCoreApplication::translate("GpgFrontend::Mobile::ErrorWording",
                                          "This cannot be used. Check what "
                                          "you entered and try again.")};
    default:
      return {u"failed"_s, DescribeGFError(failed).second};
  }
}

}  // namespace GpgFrontend::Shell
