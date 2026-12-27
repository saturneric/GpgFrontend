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

#include <optional>

#include "GFShellExport.h"
#include "core/model/GpgAbstractKey.h"
#include "core/typedef/GFError.h"
#include "core/typedef/GpgTypedef.h"

// How a key is shown and talked about, the same on the desktop and the phone:
// its dates, what it can do, its fingerprint, what may be changed on it, what
// deleting it means, and an error in plain words.

class QTextDocument;

namespace GpgFrontend::Shell {

/**
 * @brief An expiry date, or a null QDateTime for one that never comes.
 *
 * The engines give the epoch (0) for "never expires"; shown as a date it
 * reads "1970-01-01".
 *
 * @param expires a key's or subkey's ExpirationTime()
 * @return @p expires, or a null QDateTime
 */
auto GF_SHELL_EXPORT ExpiryOrNull(const QDateTime& expires) -> QDateTime;

/// ExpiryOrNull() of @p key's ExpirationTime(); null for nullptr.
auto GF_SHELL_EXPORT ExpiryOrNull(const GpgAbstractKey* key) -> QDateTime;

/**
 * @brief What a key, subkey or key group can do.
 */
struct GF_SHELL_EXPORT KeyCapabilities {
  bool certify = false;
  bool encrypt = false;
  bool sign = false;
  bool authenticate = false;
  /// An ADSK: a subkey others may encrypt to for its owner's re-encryption.
  bool restricted_encrypt = false;

  [[nodiscard]] auto None() const -> bool {
    return !certify && !encrypt && !sign && !authenticate &&
           !restricted_encrypt;
  }
};

/**
 * @brief What @p key can do, whoever holds its secrets.
 *
 * For a key: what its usable parts (the primary key first, then the subkeys;
 * not revoked, expired or disabled) can do together, and nothing while the
 * key itself is revoked, expired or disabled, as GnuPG lists a key's overall
 * capabilities only for a usable key. A key's own capability getters ask
 * whether this device can do it (sign and certify need the secret here), so
 * someone else's key would read as encrypt-only. For a subkey: its own flags.
 * For a key group: it encrypts, to its members.
 *
 * @param key a key, subkey or key group; nullptr gives none
 * @return KeyCapabilities
 */
auto GF_SHELL_EXPORT KeyCapabilitiesOf(const GpgAbstractKey* key)
    -> KeyCapabilities;

/**
 * @brief GnuPG's letters for @p caps: C, E, S, A in that order, then R for
 * an ADSK. "CESA", "ES", "".
 */
auto GF_SHELL_EXPORT CapabilityLetters(const KeyCapabilities& caps) -> QString;

/**
 * @brief @p caps in words, in the letters' order: "Certify", "Encrypt",
 * "Sign", "Authenticate", "Re-encrypt". Join them with ", " to show.
 */
auto GF_SHELL_EXPORT CapabilityWords(const KeyCapabilities& caps)
    -> QStringList;

/**
 * @brief How much of a key's secret is here, and what of it is on a smart
 * card: read once, for the desktop's lists and the phone's alike.
 */
struct GF_SHELL_EXPORT KeySecretState {
  /// Some secret part of the key is here.
  bool secret = false;
  /// The primary key's own secret is here (on this device or on a card); a
  /// key with secret subkeys only has it offline.
  bool primary_secret = false;
  /// The primary key's secret is on a smart card.
  bool primary_on_card = false;
  /// Some secret part, the primary's or a subkey's, is on a smart card.
  bool any_on_card = false;
};

/**
 * @brief The secret state of @p key; all false for a subkey, a key group or
 * nullptr.
 */
auto GF_SHELL_EXPORT KeySecretStateOf(const GpgAbstractKey* key)
    -> KeySecretState;

/**
 * @brief The desktop lists' type mark: "pub", or "pub/sec" with "#" when the
 * primary's secret is not here and "^" when any secret part is on a card.
 */
auto GF_SHELL_EXPORT KeyTypeMark(const KeySecretState& state) -> QString;

/**
 * @brief A fingerprint in the groups GnuPG prints it in: fours for a v4 key
 * (40 hex digits), fives for a longer one (v5 and v6, 64). Whitespace in
 * @p fingerprint is ignored; anything else of another length is grouped in
 * fours.
 *
 * @param fingerprint the fingerprint
 * @return the groups, in order
 */
auto GF_SHELL_EXPORT FingerprintGroups(const QString& fingerprint)
    -> QStringList;

/// FingerprintGroups() joined by single spaces.
auto GF_SHELL_EXPORT FormatFingerprint(const QString& fingerprint) -> QString;

/**
 * @brief The key ID a fingerprint carries, for a key that is not at hand.
 *
 * A v4 key's ID is the last 16 digits of its fingerprint; a v5 or v6 key's the
 * first 16. Whitespace is ignored; anything of another length comes back as
 * it is, spaces dropped.
 *
 * @param fingerprint the fingerprint
 * @return the key ID
 */
auto GF_SHELL_EXPORT KeyIdOfFingerprint(const QString& fingerprint) -> QString;

/**
 * @brief Whether a key can be changed here: its expiry, its subkeys, its user
 * IDs, its passphrase, or a revocation made for it.
 */
// NOLINTNEXTLINE(performance-enum-size)
enum class OwnKeyChange {
  kAllowed,
  kNotAKey,         ///< nothing, or a key group or a subkey
  kNotOwn,          ///< no secret key here
  kPrimaryOffline,  ///< secret subkeys only: the primary's secret is not here
  kPrimaryOnCard,   ///< the engine cannot certify with the card it is on
  kCardsElsewhere,  ///< on a card of GnuPG's, which may not use cards now
  kRevoked,         ///< revoked keys are changed no more
};

/**
 * @brief Whether @p key may be changed here, and if not, why. Whether the
 * engine supports a given change is the caller's to add.
 *
 * Exporting a secret key needs only its secret here; this is for changes.
 *
 * @param key the key
 * @return OwnKeyChange
 */
auto GF_SHELL_EXPORT CheckOwnKeyChange(const GpgAbstractKey* key)
    -> OwnKeyChange;

/// Why a change is refused, in one sentence; empty for kAllowed.
auto GF_SHELL_EXPORT DescribeOwnKeyChange(OwnKeyChange change) -> QString;

/**
 * @brief The changes a key offers: each needs CheckOwnKeyChange() to allow
 * changing the key, and the engine to support the change.
 */
struct GF_SHELL_EXPORT KeyEditCapabilities {
  bool add_subkey = false;
  bool set_expiration = false;
  bool revoke_subkey = false;
  bool delete_subkey = false;
  bool change_passphrase = false;
  bool revoke_key = false;       ///< made and applied at once: both ops
  bool save_revocation = false;  ///< a revocation certificate to keep
  bool add_uid = false;
  bool set_primary_uid = false;
  bool revoke_uid = false;
  bool delete_uid = false;
};

/**
 * @brief What may be changed on @p key with the engine on @p channel; nothing
 * when the key may not be changed at all.
 */
auto GF_SHELL_EXPORT KeyEditCapabilitiesOf(const GpgAbstractKey* key,
                                           int channel) -> KeyEditCapabilities;

/**
 * @brief Whether @p uid is one of @p key's user IDs and not its primary one:
 * the user IDs that are deleted, revoked or made primary on their own.
 *
 * Asked again once a confirmation has been answered, of the key as it is
 * then: the list the user picked from may have been read again meanwhile.
 */
auto GF_SHELL_EXPORT IsSecondaryUserId(const GpgKey& key, const QString& uid)
    -> bool;

/**
 * @brief Where each of @p fingerprints is among @p key's parts, numbered as
 * the engines number them when they delete or revoke one: the primary is 0.
 *
 * A subkey is named by its fingerprint until the change is made, and its
 * position is looked up in the key as it is then: a position taken from an
 * older reading of the key names a different subkey once one before it has
 * gone.
 *
 * @return the positions, in the order of @p fingerprints; nullopt when one of
 * them is not on @p key
 */
auto GF_SHELL_EXPORT SubkeyPositions(const GpgKey& key,
                                     const QStringList& fingerprints)
    -> std::optional<QList<int>>;

/**
 * @brief The user's own name for @p key, or for the key a subkey is part of.
 * None for a key group, which has a name of the user's already, nor on a
 * channel no longer in use.
 *
 * It says nothing about whose key it is: where that is decided or checked, the
 * key's own name stands beside it (KeyNameWithNickname()).
 *
 * @param channel the channel of the key's database; negative gives none
 * @param key the key
 * @return the nickname, or empty
 */
auto GF_SHELL_EXPORT KeyNickname(int channel, const GpgAbstractKey* key)
    -> QString;

/**
 * @brief @p nickname to stand in one line with other text. One with
 * right-to-left letters is isolated, or it would trade places with the name
 * beside it.
 */
auto GF_SHELL_EXPORT NicknameInText(const QString& nickname) -> QString;

/**
 * @brief @p key's name with the user's nickname before it, "Bob (Robert
 * Smith)"; its name alone without one. A key with no name is told by its
 * email address, then by its ID, beside the nickname.
 */
auto GF_SHELL_EXPORT KeyNameWithNickname(int channel, const GpgAbstractKey* key)
    -> QString;

/**
 * @brief "Name <email>" with the user's nickname before it, "Bob (Robert Smith
 * <r.smith@example.org>)", for a sentence about a key a list shows by its
 * nickname. By its ID where it has neither name nor address.
 */
auto GF_SHELL_EXPORT KeyLabelWithNickname(int channel,
                                          const GpgAbstractKey* key) -> QString;

/// The word a nickname is shown under: "Nickname".
auto GF_SHELL_EXPORT KeyNicknameTitle() -> QString;

/**
 * @brief What deleting one entry means.
 */
struct GF_SHELL_EXPORT KeyDeletionFacts {
  QString label;        ///< "Name <email>", with the nickname lists show
  bool secret = false;  ///< its secret key is here and goes with it
  bool group = false;   ///< a key group: its keys stay
  bool note = false;    ///< the user's note on it goes with it
};

/**
 * @brief The facts of each of @p keys; every entry, whatever its state, so
 * the confirmation lists all that will go.
 *
 * @param keys the entries to delete
 * @param channel the channel of their database, for the user's nicknames and
 * to tell which carry a note; negative leaves both out
 */
auto GF_SHELL_EXPORT KeyDeletionFactsOf(const GpgAbstractKeyPtrList& keys,
                                        int channel = -1)
    -> QList<KeyDeletionFacts>;

/**
 * @brief What a deletion confirmation says of the user's notes going with it.
 *
 * @param on_group whether what is deleted is a key group (nothing but groups)
 * @param several whether more than one entry is deleted
 */
auto GF_SHELL_EXPORT DescribeNoteDeletion(bool on_group, bool several)
    -> QString;

/**
 * @brief The start of the user's note on a key, for a tooltip: at most three
 * lines, short, and marked with an ellipsis when there is more.
 */
auto GF_SHELL_EXPORT KeyNoteExcerpt(const QString& note) -> QString;

/**
 * @brief The note in an editor's @p document, every character as typed:
 * QTextDocument's own plain text makes a non-breaking space a common one.
 */
auto GF_SHELL_EXPORT KeyNoteTextOf(const QTextDocument& document) -> QString;

/**
 * @brief Cut a note being written to @p limit characters. What goes is the end
 * of what was put in last, whole characters only; the text that was there
 * before stays. One step with that insertion for undo, which would otherwise
 * bring back a text to be cut again.
 *
 * @param document the editor's document
 * @param inserted_end where the last inserted text ends
 * @param limit the most characters it may have
 * @return whether anything had to be cut
 */
auto GF_SHELL_EXPORT CutKeyNoteToLimit(QTextDocument& document,
                                       int inserted_end, int limit) -> bool;

/**
 * @brief A deletion confirmation in words, plain text throughout.
 */
struct GF_SHELL_EXPORT KeyDeletionText {
  QString title;        ///< "Delete Keys"
  QString question;     ///< "Delete this key?", "Delete these 3 keys?"
  QStringList keys;     ///< one label per entry
  QString consequence;  ///< what is lost, and that it cannot be undone
  /// A secret key goes too: say it loudly, and offer a backup first.
  bool removes_secret = false;
};

/**
 * @brief What deleting @p entries means, with a warning when a secret key
 * goes too: messages encrypted to it can no longer be read.
 *
 * @param entries the entries to delete
 * @return KeyDeletionText; empty for no entries
 */
auto GF_SHELL_EXPORT DescribeKeyDeletion(const QList<KeyDeletionFacts>& entries)
    -> KeyDeletionText;

/**
 * @brief What kind of failure @p err is, for an interface to put in its own
 * words; from the error's code, never its wording. One of "no_secret_key",
 * "no_public_key", "no_key", "bad_passphrase" (the passphrase was wrong: ask
 * again), "no_passphrase" (none was given), "not_openpgp", "damaged",
 * "decrypt_failed", "bad_signature", "key_expired", "key_revoked",
 * "unsupported_algorithm", or, for a smart card, "no_card", "card_removed",
 * "wrong_card", "card_busy", "card_wrong_pin", "card_pin_blocked",
 * "card_failed", "card_disabled"; empty where no kind says more than the
 * engine's own text.
 *
 * A passphrase that could not be accepted (kINVALID_PASSPHRASE: the two
 * entries differ, or the engine refuses it) is not a wrong one: asked again
 * for the same, nothing would change.
 *
 * @param err the error
 * @return the kind, or empty
 */
auto GF_SHELL_EXPORT FailureKindOf(const GFError& err) -> QString;

/**
 * @brief A failure kind (FailureKindOf()) as a sentence that says what it
 * means, for a report that names the outcome already.
 *
 * The words are the phone's (Wording.failureExplanation), in its context, so
 * both interfaces say one thing and share its translations.
 *
 * @param kind a kind from FailureKindOf()
 * @return the sentence, or empty for an empty or unknown kind
 */
auto GF_SHELL_EXPORT FailureExplanation(const QString& kind) -> QString;

/**
 * @brief An error told to people: a kind the caller can act on, and words.
 *
 * reason is one of "cancelled" (nothing to say), "bad_passphrase" and
 * "no_passphrase" (ask again, as FailureKindOf() names them), "invalid" (what
 * was entered cannot be used),
 * "failed" (anything else, in the engine's own words).
 */
struct GF_SHELL_EXPORT FriendlyErrorText {
  QString reason;
  QString text;
};

/**
 * @brief @p err in plain words. Only what the engine reported is said: an
 * error it did not attribute to the passphrase is never told as one. An Ok
 * error is told as a general failure: a caller asks only after something did
 * not work.
 *
 * @param err the error
 * @return FriendlyErrorText
 */
auto GF_SHELL_EXPORT DescribeErrorForPeople(const GFError& err)
    -> FriendlyErrorText;

}  // namespace GpgFrontend::Shell
