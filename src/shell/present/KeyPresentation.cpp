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

#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/function/openpgp/SmartCardEngine.h"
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
#include "shell/models/KeySearchMatcher.h"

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
  // The primary is surfaced as the first of the subkeys.
  const auto subkeys = g_key->SubKeys();
  state.primary_on_card = !subkeys.isEmpty() &&
                          subkeys.front().IsPrivateKey() &&
                          subkeys.front().IsCardKey();
  state.primary_secret = g_key->IsHasMasterKey() || state.primary_on_card;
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
  if (!g_key->IsHasMasterKey()) {
    return KeySecretStateOf(key).primary_on_card
               ? OwnKeyChange::kPrimaryOnCard
               : OwnKeyChange::kPrimaryOffline;
  }
  if (g_key->IsRevoked()) return OwnKeyChange::kRevoked;
  // Only GnuPG has the whole primary key on a card. While cards are the other
  // engine's, it would ask for one it never sees.
  if (KeySecretStateOf(key).primary_on_card &&
      SmartCardEngine() != OpenPGPEngine::kGNUPG) {
    return OwnKeyChange::kCardsElsewhere;
  }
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
    case OwnKeyChange::kPrimaryOnCard:
      return QCoreApplication::translate(
          "GpgFrontend::Shell::KeyPresentation",
          "The primary key is on a smart card. The rPGP engine can sign with "
          "it, but cannot change the key.");
    case OwnKeyChange::kCardsElsewhere:
      return FailureExplanation(u"card_disabled"_s);
    case OwnKeyChange::kRevoked:
      return QCoreApplication::translate(
          "GpgFrontend::Shell::KeyPresentation",
          "This key has been revoked and is changed no more.");
  }
  return {};
}

auto KeyNickname(int channel, const GpgAbstractKey* key) -> QString {
  if (key == nullptr || channel < 0 || IsRetiredChannelHandle(channel)) {
    return {};
  }
  QString fingerprint;
  if (key->KeyType() == GpgAbstractKeyType::kGPG_KEY) {
    fingerprint = key->Fingerprint();
  } else if (const auto* part = dynamic_cast<const GpgSubKey*>(key);
             part != nullptr) {
    fingerprint = part->PrimaryFingerprint();
  }
  if (fingerprint.isEmpty()) return {};
  return KeyNoteRepository::GetInstance(channel).NicknameOf(fingerprint);
}

auto NicknameInText(const QString& nickname) -> QString {
  const auto turns =
      std::any_of(nickname.cbegin(), nickname.cend(), [](QChar c) {
        return c.direction() == QChar::DirR || c.direction() == QChar::DirAL;
      });
  return turns ? QChar(0x2068) + nickname + QChar(0x2069) : nickname;
}

auto KeyNameWithNickname(int channel, const GpgAbstractKey* key) -> QString {
  if (key == nullptr) return {};
  const auto nickname = KeyNickname(channel, key);
  if (nickname.isEmpty()) return key->Name();

  auto own = key->Name();
  if (own.isEmpty()) own = key->Email();
  if (own.isEmpty()) own = key->ID();
  // In one step: a nickname may hold what a second arg() would fill in.
  return QStringLiteral("%1 (%2)").arg(NicknameInText(nickname), own);
}

auto KeyLabelWithNickname(int channel, const GpgAbstractKey* key) -> QString {
  if (key == nullptr) return {};
  auto label = Label(*key);
  if (label.isEmpty()) label = key->ID();
  const auto nickname = KeyNickname(channel, key);
  return nickname.isEmpty()
             ? label
             : QStringLiteral("%1 (%2)").arg(NicknameInText(nickname), label);
}

auto KeyNicknameTitle() -> QString {
  return QCoreApplication::translate("GpgFrontend::Shell::KeyPresentation",
                                     "Nickname");
}

auto KeyDeletionFactsOf(const GpgAbstractKeyPtrList& keys, int channel)
    -> QList<KeyDeletionFacts> {
  QList<KeyDeletionFacts> facts;
  for (const auto& key : keys) {
    if (key == nullptr) continue;
    KeyDeletionFacts entry;
    entry.label = KeyLabelWithNickname(channel, key.get());
    entry.group = key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP;
    entry.secret = !entry.group && key->IsPrivateKey();
    entry.note = channel >= 0 && !KeySearchNotes(channel, key.get()).isEmpty();
    facts << entry;
  }
  return facts;
}

auto KeyNoteExcerpt(const QString& note) -> QString {
  constexpr int kLines = 3;
  constexpr int kLength = 200;

  const auto text = note.trimmed();
  auto excerpt = text.section(u'\n', 0, kLines - 1);
  if (excerpt.size() > kLength) {
    // Not between the two halves of one character.
    excerpt.truncate(excerpt.at(kLength - 1).isHighSurrogate() ? kLength - 1
                                                               : kLength);
  }
  if (excerpt.size() < text.size()) excerpt = excerpt.trimmed() + u'\u2026';

  // Folded where a line may break: a plain tooltip is as wide as its longest
  // line, which would run off the screen.
  constexpr int kWidth = 80;
  QTextBoundaryFinder breaks(QTextBoundaryFinder::Line, excerpt);
  QString folded;
  qsizetype line = 0;
  qsizetype last = 0;
  for (auto at = breaks.toNextBoundary(); at >= 0;
       at = breaks.toNextBoundary()) {
    if (at - line > kWidth && last > line) {
      folded += u'\n';
      line = last;
    }
    const auto piece = QStringView(excerpt).mid(last, at - last);
    folded += piece;
    last = at;
    if (piece.endsWith(u'\n')) line = at;
  }
  return folded;
}

auto KeyNoteTextOf(const QTextDocument& document) -> QString {
  auto text = document.toRawText();
  for (auto& c : text) {
    // What a document ends its lines with: between paragraphs, within one,
    // and around a frame.
    if (c == QChar::ParagraphSeparator || c == QChar::LineSeparator ||
        c == QChar(0xfdd0) || c == QChar(0xfdd1)) {
      c = u'\n';
    }
  }
  return text;
}

auto CutKeyNoteToLimit(QTextDocument& document, int inserted_end, int limit)
    -> bool {
  // The document counts the end of its last paragraph too.
  if (document.characterCount() - 1 <= limit) return false;

  auto text = KeyNoteTextOf(document);
  const auto over = text.size() - limit;
  const auto end = std::clamp<qsizetype>(inserted_end, over, text.size());
  // Not between the two halves of one character.
  auto begin = end - over;
  if (begin > 0 && text.at(begin).isLowSurrogate()) --begin;
  text.remove(begin, end - begin);

  // Taken back and put in again as what fits. Removing the rest would be a
  // step of its own, and undoing that brings back a text to be cut again.
  document.undo();
  const auto before = KeyNoteTextOf(document);
  const auto shorter = std::min(before.size(), text.size());
  qsizetype head = 0;
  while (head < shorter && before.at(head) == text.at(head)) ++head;
  qsizetype tail = 0;
  while (tail < shorter - head && before.at(before.size() - 1 - tail) ==
                                      text.at(text.size() - 1 - tail)) {
    ++tail;
  }

  QTextCursor cursor(&document);
  cursor.beginEditBlock();
  cursor.setPosition(static_cast<int>(head));
  cursor.setPosition(static_cast<int>(before.size() - tail),
                     QTextCursor::KeepAnchor);
  cursor.insertText(text.mid(head, text.size() - tail - head));
  cursor.endEditBlock();
  return true;
}

auto DescribeKeyDeletion(const QList<KeyDeletionFacts>& entries)
    -> KeyDeletionText {
  KeyDeletionText text;
  if (entries.isEmpty()) return text;

  const auto count = static_cast<int>(entries.size());
  int secrets = 0;
  int groups = 0;
  int notes = 0;
  for (const auto& entry : entries) {
    text.keys << entry.label;
    if (entry.secret) ++secrets;
    if (entry.group) ++groups;
    if (entry.note) ++notes;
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

  if (notes > 0) {
    text.consequence +=
        u"\n\n"_s + DescribeNoteDeletion(groups == count, count > 1);
  }
  return text;
}

auto DescribeNoteDeletion(bool on_group, bool several) -> QString {
  if (on_group) {
    return several ? QCoreApplication::translate(
                         "GpgFrontend::Shell::KeyPresentation",
                         "Your notes on these groups are deleted too.")
                   : QCoreApplication::translate(
                         "GpgFrontend::Shell::KeyPresentation",
                         "Your note on this group is deleted too.");
  }
  return several ? QCoreApplication::translate(
                       "GpgFrontend::Shell::KeyPresentation",
                       "Your notes on these keys are deleted too.")
                 : QCoreApplication::translate(
                       "GpgFrontend::Shell::KeyPresentation",
                       "Your note on this key is deleted too.");
}

auto FailureKindOf(const GFError& err) -> QString {
  if (err.origin == GFErrorOrigin::kGNUPG) {
    // Any file or lock in use, to GnuPG.
    if (err.code == GFErrorCode::kCARD_BUSY) return {};
    // Its card daemon is not installed, unless cards are not its to use.
    if (err.code == GFErrorCode::kCARD_DISABLED &&
        SmartCardEngine() == OpenPGPEngine::kGNUPG) {
      return {};
    }
  }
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
    case GFErrorCode::kNO_CARD:
      return u"no_card"_s;
    case GFErrorCode::kCARD_REMOVED:
      return u"card_removed"_s;
    case GFErrorCode::kWRONG_CARD:
      return u"wrong_card"_s;
    case GFErrorCode::kCARD_BUSY:
      return u"card_busy"_s;
    case GFErrorCode::kCARD_WRONG_PIN:
      return u"card_wrong_pin"_s;
    case GFErrorCode::kCARD_PIN_BLOCKED:
      return u"card_pin_blocked"_s;
    case GFErrorCode::kCARD_FAILED:
      return u"card_failed"_s;
    case GFErrorCode::kCARD_DISABLED:
      return u"card_disabled"_s;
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
  if (kind == u"no_card"_s) {
    return QCoreApplication::translate(
        "Wording", "This needs a smart card, and none was found.");
  }
  if (kind == u"card_removed"_s) {
    return QCoreApplication::translate(
        "Wording",
        "The smart card was removed before it had finished. Try again and "
        "leave it in place.");
  }
  if (kind == u"wrong_card"_s) {
    return QCoreApplication::translate(
        "Wording", "This smart card does not hold the key this needs.");
  }
  if (kind == u"card_busy"_s) {
    return QCoreApplication::translate(
        "Wording",
        "Another program is using the smart card. Close it, or remove the "
        "card and insert it again.");
  }
  if (kind == u"card_wrong_pin"_s) {
    return QCoreApplication::translate(
        "Wording",
        "The PIN was wrong. A smart card blocks its PIN after a few wrong "
        "tries.");
  }
  if (kind == u"card_pin_blocked"_s) {
    return QCoreApplication::translate(
        "Wording",
        "The PIN of the smart card is blocked after too many wrong tries.");
  }
  if (kind == u"card_failed"_s) {
    return QCoreApplication::translate(
        "Wording", "The smart card reported an error. Insert it again.");
  }
  if (kind == u"card_disabled"_s) {
    return QCoreApplication::translate(
        "Wording",
        "Smart cards are set to be used by the other engine. You can change "
        "this in the settings.");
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
