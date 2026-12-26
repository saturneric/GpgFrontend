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

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <optional>

#include "GFShellExport.h"
#include "core/model/GpgKeyGenerateInfo.h"
#include "shell/rules/KeyAlgoNames.h"
#include "shell/rules/KeyGenValidity.h"
#include "shell/rules/UidPattern.h"

namespace GpgFrontend {

/**
 * @brief A named recipe for a new key: the algorithms and how long they live.
 *
 * Kept by name and algorithm id rather than as a KeyAlgo, so a profile saved
 * under one engine survives being read under another that lacks some of its
 * algorithms: it is only hidden there, never rewritten.
 */
struct GF_SHELL_EXPORT KeyGenProfile {
  QString name;
  QString description;  ///< what the profile is for, in a sentence or two
  QString key_algo;
  QString key_algo_type;
  QString key_validity = kDefaultKeyValidity;
  QString key_sub_algo;  ///< the second half of a hybrid primary, if any
  QString key_sub_algo_type;
  bool has_s_key = false;
  QString s_key_algo;
  QString s_key_algo_type;
  QString s_key_validity = kDefaultKeyValidity;
  QString s_key_sub_algo;  ///< the second half of a hybrid subkey, if any
  QString s_key_sub_algo_type;
  /// The key format version asked for (6 for v6), 0 for the engine's
  /// default. A version the algorithms need anyway (post-quantum: 6) is
  /// implied and not written down.
  int key_version = 0;
  bool hidden = false;  ///< kept, but never offered

  auto operator==(const KeyGenProfile& o) const -> bool;

  auto operator!=(const KeyGenProfile& o) const -> bool {
    return !(*this == o);
  }
};

/// The translation context of the built-in profiles' names and descriptions.
inline constexpr const char* kKeyGenProfileTrContext =
    "GpgFrontend::KeyGenProfile";

/**
 * @brief A profile's name as shown.
 *
 * The built-in profiles are stored in English, like any other, so a name
 * survives a change of language; they are translated only when shown. A name
 * the user gave has no translation and is shown as it is.
 */
auto GF_SHELL_EXPORT KeyGenProfileDisplayName(const KeyGenProfile& profile)
    -> QString;

/**
 * @brief A profile's description as shown; see KeyGenProfileDisplayName().
 */
auto GF_SHELL_EXPORT
KeyGenProfileDisplayDescription(const KeyGenProfile& profile) -> QString;

/// The longest description a profile may have.
constexpr int kKeyGenProfileDescriptionMaxLen = 200;

/// The longest name a profile may have. Room for a name that says what the
/// profile is made of, as the built-in ones do ("ML-DSA-65 + Ed25519 /
/// ML-KEM-768 + X25519 (Full PQC Hybrid)"), with space to spare for a
/// translation or a copy's " (2)"; a list cell elides what it cannot show.
constexpr int kKeyGenProfileNameMaxLen = 96;

/**
 * @brief The type of an algorithm id a stored profile names without one.
 *
 * @p primary says the id is a primary key's, which a subkey table may not know
 * (a hybrid signing algorithm). Empty when the id is unknown.
 */
using KeyAlgoTypeOf = std::function<QString(const QString& id, bool primary)>;

/**
 * @brief KeyAlgoTypeOf as the engine in use offers the algorithms.
 *
 * Asked only for an id stored without its type, so a profile that names every
 * type is read without an engine.
 */
auto GF_SHELL_EXPORT EngineKeyAlgoTypeOf() -> KeyAlgoTypeOf;

/**
 * @brief Read one profile from its stored form.
 *
 * The form is the one the old dialog cached, so profiles saved by an earlier
 * release read unchanged.
 *
 * @param obj the stored object
 * @param type_of the type of an id stored without one
 * @return the profile, or nothing when the object is not one
 */
auto GF_SHELL_EXPORT
KeyGenProfileFromJson(const QJsonObject& obj,
                      const KeyAlgoTypeOf& type_of = EngineKeyAlgoTypeOf())
    -> std::optional<KeyGenProfile>;

/**
 * @brief The stored form of a profile.
 */
auto GF_SHELL_EXPORT KeyGenProfileToJson(const KeyGenProfile& profile)
    -> QJsonObject;

/**
 * @brief Read a stored list, skipping entries that are not profiles.
 */
auto GF_SHELL_EXPORT
KeyGenProfilesFromJson(const QJsonArray& array,
                       const KeyAlgoTypeOf& type_of = EngineKeyAlgoTypeOf())
    -> QList<KeyGenProfile>;

/**
 * @brief The stored form of a list of profiles.
 */
auto GF_SHELL_EXPORT KeyGenProfilesToJson(const QList<KeyGenProfile>& profiles)
    -> QJsonArray;

/**
 * @brief The profiles a new installation starts with.
 *
 * The first is the recommended default (NIST P-384). Profiles on 256-bit
 * curves are kept, but hidden.
 */
auto GF_SHELL_EXPORT MakeDefaultKeyGenProfiles() -> QList<KeyGenProfile>;

/**
 * @brief What a profile makes, as one string: equal for two profiles exactly
 * when they generate the same keys.
 *
 * Taken from the algorithms (id, type and hybrid pairing, ignoring case), the
 * subkey and the validities; never from the name, the description or whether
 * it is hidden, so a renamed or reworded copy of a profile is still that
 * profile.
 */
auto GF_SHELL_EXPORT KeyGenProfileFingerprint(const KeyGenProfile& profile)
    -> QString;

/**
 * @brief The profiles with the built-in ones that are missing added back.
 *
 * Nothing is removed or changed: the user's own profiles stay, and a built-in
 * profile that is still there, renamed, edited in its wording or hidden, is
 * not added a second time. A built-in whose name another profile has taken
 * meanwhile comes back as "Name (2)".
 *
 * @param current the profiles as they are
 * @return them, followed by the missing built-ins in their usual order
 */
auto GF_SHELL_EXPORT RestoreDefaultKeyGenProfiles(
    const QList<KeyGenProfile>& current) -> QList<KeyGenProfile>;

/**
 * @brief Why a name cannot be given to a profile.
 */
enum class KeyGenProfileNameProblem {
  kNone,
  kEmpty,
  kTooLong,
  kReserved,  ///< "Custom", which names the unsaved choice
  kTaken,
};

/**
 * @brief Whether a name may be given to a profile among @p profiles.
 *
 * @param name what was typed
 * @param profiles the profiles it would join
 * @param ignore_index a profile not to compare against: the one being renamed,
 * or -1
 * @return the reason it may not, or kNone
 */
auto GF_SHELL_EXPORT CheckKeyGenProfileName(
    const QString& name, const QList<KeyGenProfile>& profiles,
    int ignore_index = -1) -> KeyGenProfileNameProblem;

/**
 * @brief The translated sentence for a name problem; empty for kNone.
 */
auto GF_SHELL_EXPORT
DescribeKeyGenProfileNameProblem(KeyGenProfileNameProblem problem) -> QString;

/**
 * @brief A profile matched against what an engine can generate.
 */
struct GF_SHELL_EXPORT ResolvedKeyGenProfile {
  KeyGenProfile profile;
  KeyAlgo primary;
  KeyAlgo primary_sub;  ///< kNoneAlgo unless the primary is a hybrid
  KeyAlgo subkey;       ///< kNoneAlgo when there is no subkey
  KeyAlgo subkey_sub;   ///< kNoneAlgo unless the subkey is a hybrid
  bool post_quantum = false;
  bool ecc = false;
};

/// The second algorithms a hybrid algorithm may be paired with here.
using SubAlgosOf = std::function<QList<KeyAlgo>(const KeyAlgo&)>;

/**
 * @brief Match a profile against the algorithms an engine offers.
 *
 * @param profile the profile
 * @param primary_algos what the engine can generate as a primary key
 * @param subkey_algos what it can generate as a subkey
 * @param sub_algos_of the pairings a hybrid algorithm allows
 * @return the match, or nothing when any part of the profile is unavailable
 */
auto GF_SHELL_EXPORT ResolveKeyGenProfile(const KeyGenProfile& profile,
                                          const QList<KeyAlgo>& primary_algos,
                                          const QList<KeyAlgo>& subkey_algos,
                                          const SubAlgosOf& sub_algos_of)
    -> std::optional<ResolvedKeyGenProfile>;

/**
 * @brief The profiles that can be offered: visible and fully available.
 *
 * In stored order. Hidden profiles and ones the engine cannot generate are
 * left out.
 */
auto GF_SHELL_EXPORT ResolveKeyGenProfiles(const QList<KeyGenProfile>& profiles,
                                           const QList<KeyAlgo>& primary_algos,
                                           const QList<KeyAlgo>& subkey_algos,
                                           const SubAlgosOf& sub_algos_of)
    -> QList<ResolvedKeyGenProfile>;

/**
 * @brief Which offered profile is chosen when nothing else is said.
 *
 * The one named @p default_name (ignoring case), else the first classical
 * NIST P-384 one, else the first classical Ed448 one, else the first.
 *
 * @return its index in @p offered, or -1 when there are none
 */
auto GF_SHELL_EXPORT PickDefaultKeyGenProfile(
    const QList<ResolvedKeyGenProfile>& offered, const QString& default_name)
    -> int;

/**
 * @brief Whether a default profile is named but not offered (deleted, hidden
 * or not made by this engine), so PickDefaultKeyGenProfile() would fall back
 * to another.
 *
 * A one-click key is only safe to make when it is the key the user asked
 * for: when this holds, ask rather than quietly make another.
 *
 * @param offered the profiles offered here
 * @param default_name the name the settings give; empty names none
 * @return bool
 */
auto GF_SHELL_EXPORT IsDefaultKeyGenProfileMissing(
    const QList<ResolvedKeyGenProfile>& offered, const QString& default_name)
    -> bool;

/**
 * @brief What a tile on the key generation wizard's Key Type step stands for.
 */
enum class KeyGenTileRole {
  kModern,            ///< classical elliptic curves: the usual choice
  kCompatibility,     ///< RSA: for software that accepts nothing newer
  kHybridEncryption,  ///< classical signing, post-quantum encryption
};

/// Every tile role, in the order the wizard shows them.
inline constexpr std::array<KeyGenTileRole, 3> kKeyGenTileRoles = {
    KeyGenTileRole::kModern,
    KeyGenTileRole::kCompatibility,
    KeyGenTileRole::kHybridEncryption,
};

/**
 * @brief Whether a profile is the kind of key a tile stands for, so it may be
 * chosen for that tile.
 *
 * - Modern: classical, on elliptic curves, the subkey too.
 * - Compatibility: classical RSA, the subkey too.
 * - Hybrid encryption: a classical primary key and a post-quantum subkey. A
 *   profile that signs post-quantum too is no "hybrid encryption".
 *
 * No profile fits two roles, so a tile always means what its title says.
 */
auto GF_SHELL_EXPORT KeyGenProfileFitsTile(const ResolvedKeyGenProfile& r,
                                           KeyGenTileRole role) -> bool;

/**
 * @brief Set up a key, and its subkey, the way a profile says.
 *
 * @param resolved the profile, resolved for the engine at hand
 * @param now when validity is counted from
 * @param key the primary key's parameters, updated
 * @param subkey replaced by a new subkey when the profile has one, else null.
 * A new subkey shares the primary key's "no passphrase" choice.
 */
void GF_SHELL_EXPORT ApplyKeyGenProfile(
    const ResolvedKeyGenProfile& resolved, const QDateTime& now,
    KeyGenerateInfo& key, QSharedPointer<KeyGenerateInfo>& subkey);

/**
 * @brief The profile that describes keys set up like these.
 *
 * Used by "Save as profile": the algorithms and validity are taken as they
 * stand, and the name is left for the caller.
 */
auto GF_SHELL_EXPORT KeyGenProfileFromInfo(
    const KeyGenerateInfo& key, const QSharedPointer<KeyGenerateInfo>& subkey,
    const QDateTime& now) -> KeyGenProfile;

/**
 * @brief The profile an edit of @p base describes, for an editor that shows
 * the algorithms and validity but not the key format.
 *
 * As KeyGenProfileFromInfo(), except for the format: the one @p base chose
 * is kept, and one that only its old algorithms needed is dropped rather
 * than written down as a choice nobody made.
 */
auto GF_SHELL_EXPORT
KeyGenProfileFromEdit(const KeyGenProfile& base, const KeyGenerateInfo& key,
                      const QSharedPointer<KeyGenerateInfo>& subkey,
                      const QDateTime& now) -> KeyGenProfile;

/**
 * @brief The key format a key must have to hold these algorithms.
 *
 * Post-quantum algorithms exist only in the v6 format.
 *
 * @return 6 when any of them is post-quantum, else 0 (no requirement)
 */
auto GF_SHELL_EXPORT RequiredKeyVersion(
    const KeyGenerateInfo& key, const QSharedPointer<KeyGenerateInfo>& subkey)
    -> int;

/**
 * @brief The algorithm with this id, and this type when one is given.
 *
 * An algorithm whose id is unique is found whatever the type says, so a
 * profile stored before types were recorded still resolves.
 */
auto GF_SHELL_EXPORT GetAlgoByIdType(const QString& id, const QString& type,
                                     const QList<KeyAlgo>& algos)
    -> std::tuple<bool, KeyAlgo>;

/**
 * @brief ResolveKeyGenProfile() against what the engine on @p channel can
 * generate.
 */
auto GF_SHELL_EXPORT ResolveKeyGenProfileOn(int channel,
                                            const KeyGenProfile& profile)
    -> std::optional<ResolvedKeyGenProfile>;

/**
 * @brief The profiles a channel's engine can generate, in stored order.
 */
auto GF_SHELL_EXPORT OfferedKeyGenProfiles(int channel,
                                           const QList<KeyGenProfile>& profiles)
    -> QList<ResolvedKeyGenProfile>;

/**
 * @brief What is wrong with each part of a user id, as sentences to show.
 *
 * Empty strings where nothing is.
 */
struct GF_SHELL_EXPORT KeyGenIdentityCheck {
  QString name;
  QString email;
  QString comment;

  [[nodiscard]] auto Ok() const -> bool {
    return name.isEmpty() && email.isEmpty() && comment.isEmpty();
  }
};

/**
 * @brief Whether a user id can be given to a new key.
 *
 * A name is required; an email is optional but must be an address when
 * given. The name and comment become part of a mail address, so its delimiters
 * are not allowed in them.
 */
auto GF_SHELL_EXPORT CheckKeyGenIdentity(const QString& name,
                                         const QString& email,
                                         const QString& comment)
    -> KeyGenIdentityCheck;

/**
 * @brief What a new subkey is for.
 */
enum class SubkeyPurpose {
  kEncrypt,
  kSign,
  kAuthenticate,
};

/**
 * @brief The algorithm a subkey for @p purpose should use under @p primary.
 *
 * The primary key's own family when it has one for the purpose: an Ed25519
 * key gets an X25519 encryption subkey and an Ed25519 signing one, an RSA key
 * an RSA subkey of the same length, a post-quantum key a post-quantum one.
 * Otherwise NIST P-384, as new keys are, or else the first algorithm on offer
 * that can do the job.
 *
 * @param purpose what the subkey is for
 * @param primary the primary key's algorithm id ("ed25519", "rsa3072")
 * @param supported what may be generated under this key
 * @return the algorithm, or kNoneAlgo when nothing on offer can do the job
 */
auto GF_SHELL_EXPORT SuggestSubkeyAlgo(SubkeyPurpose purpose,
                                       const QString& primary,
                                       const QList<KeyAlgo>& supported)
    -> KeyAlgo;

/**
 * @brief A purpose by its stored or scripted name: "encrypt", "sign" or
 * "authenticate"; nullopt for anything else.
 */
auto GF_SHELL_EXPORT ParseSubkeyPurpose(const QString& name)
    -> std::optional<SubkeyPurpose>;

/**
 * @brief The name ParseSubkeyPurpose() reads back: "encrypt", "sign" or
 * "authenticate".
 */
auto GF_SHELL_EXPORT SubkeyPurposeName(SubkeyPurpose purpose) -> QString;

/**
 * @brief What a new subkey can be for under @p primary: the purposes
 * SuggestSubkeyAlgo() finds an algorithm for in @p supported, encryption
 * first. The others are offered, but cannot be chosen.
 */
auto GF_SHELL_EXPORT AvailableSubkeyPurposes(const QString& primary,
                                             const QList<KeyAlgo>& supported)
    -> QList<SubkeyPurpose>;

/**
 * @brief Make @p info a subkey of @p algo for one job only: an algorithm that
 * could also sign is not made to.
 */
void GF_SHELL_EXPORT ApplySubkeyPurpose(KeyGenerateInfo& info,
                                        SubkeyPurpose purpose,
                                        const KeyAlgo& algo);

/**
 * @brief ApplySubkeyPurpose(), and for a hybrid (ML-KEM) @p algo the first
 * second half @p channel's engine pairs it with: alone, its id names no
 * algorithm.
 */
void GF_SHELL_EXPORT ApplySubkeyPurpose(KeyGenerateInfo& info,
                                        SubkeyPurpose purpose,
                                        const KeyAlgo& algo, int channel);

/**
 * @brief Give @p key the format its algorithms need: v6 for a post-quantum
 * one (RequiredKeyVersion()). Otherwise a format already chosen (a profile's,
 * after ApplyKeyGenProfile()) stays, and no choice becomes the interoperable
 * v4.
 */
void GF_SHELL_EXPORT ApplyDefaultKeyVersion(
    KeyGenerateInfo& key, const QSharedPointer<KeyGenerateInfo>& subkey);

/**
 * @brief A profile's algorithms in one line: "Ed25519 · X25519".
 */
auto GF_SHELL_EXPORT DescribeKeyGenProfileAlgos(const ResolvedKeyGenProfile& r)
    -> QString;

// ---- 256-bit curves. Reports from December 2026 suggest they may be weaker
// than thought; nothing is confirmed, so a new key on one is warned about,
// never refused. Existing keys are left alone.

/**
 * @brief The warning shown wherever a new key would use a 256-bit curve.
 */
auto GF_SHELL_EXPORT Curve256Warning() -> QString;

/**
 * @brief Whether generating @p algo deserves Curve256Warning(): a curve of
 * at most 256 bits on its own. A post-quantum hybrid is not, whatever its
 * classical half: ML-KEM or ML-DSA still protect it.
 */
auto GF_SHELL_EXPORT KeyAlgoNeedsCurveWarning(const KeyAlgo& algo) -> bool;

/**
 * @brief Curve256Warning() when the key or its subkey about to be generated
 * needs it, else empty.
 *
 * @param subkey the subkey, or null when there is none
 */
auto GF_SHELL_EXPORT KeyGenCurveWarning(
    const KeyGenerateInfo& key, const QSharedPointer<KeyGenerateInfo>& subkey)
    -> QString;

/**
 * @brief Curve256Warning() when a key made from @p r needs it, else empty.
 */
auto GF_SHELL_EXPORT KeyGenProfileCurveWarning(const ResolvedKeyGenProfile& r)
    -> QString;

/**
 * @brief The name a tile role is stored under.
 */
inline auto KeyGenTileRoleKey(KeyGenTileRole role) -> QString {
  switch (role) {
    case KeyGenTileRole::kModern:
      return u"modern"_s;
    case KeyGenTileRole::kCompatibility:
      return u"compatibility"_s;
    case KeyGenTileRole::kHybridEncryption:
      return u"hybrid_encryption"_s;
  }
  return {};
}

/**
 * @brief The key generation settings (kKeyGenSettingsObject): the profiles,
 * which one Quick Generate uses, and how it makes up a user id.
 */
struct KeyGenSO {
  QList<KeyGenProfile> profiles;
  QString default_profile;  ///< a profile's stored name; empty for the built-in
  /// The profile the user chose for a Key Type tile, by stored name. A tile
  /// not here, or whose profile is not offered or does not fit it, takes its
  /// automatic choice.
  QMap<KeyGenTileRole, QString> tile_profiles;
  UidPattern uid_pattern;
  /// Whether the key and subkey dialogs open with every choice shown. One
  /// switch for all of them: whoever wants it in one wants it in the others.
  bool expert_mode = false;
  /// Whether `profiles` was ever written. An installation that has deleted
  /// every profile is not one that never had any.
  bool profiles_stored = false;
  /// The revision of the built-in profiles the stored ones were brought up to
  /// (MigrateKeyGenSettings()); 0 for never. A newer build's revision is kept
  /// as it is, never lowered.
  int profiles_revision = 0;
  /// Not stored: how many stored entries were not profiles. Writing the
  /// settings drops them, so an upgrade is not written on its own.
  qsizetype unreadable_profiles = 0;
  /// Not stored: whether MigrateKeyGenSettings() moved the revision on while
  /// reading, so the settings are to be written back.
  bool profiles_migrated = false;

  explicit KeyGenSO(const QJsonObject& j) {
    if (const auto v = j["profiles"]; v.isArray()) {
      const auto array = v.toArray();
      profiles = KeyGenProfilesFromJson(array);
      unreadable_profiles = array.size() - profiles.size();
      profiles_stored = true;
    }
    // Anything but a whole positive number reads as never brought up to date.
    if (const auto v = j["profiles_revision"]; v.isDouble()) {
      profiles_revision = std::max(0, v.toInt(0));
    }
    if (const auto v = j["default_profile"]; v.isString()) {
      default_profile = v.toString();
    }
    if (const auto v = j["tile_profiles"]; v.isObject()) {
      const auto tiles = v.toObject();
      for (const auto role : kKeyGenTileRoles) {
        const auto name = tiles.value(KeyGenTileRoleKey(role)).toString();
        if (!name.isEmpty()) tile_profiles.insert(role, name);
      }
    }
    if (const auto v = j["uid_pattern"]; v.isObject()) {
      uid_pattern = UidPatternFromJson(v.toObject());
    }
    if (const auto v = j["expert_mode"]; v.isBool()) {
      expert_mode = v.toBool();
    }
  }

  [[nodiscard]] auto ToJson() const -> QJsonObject {
    QJsonObject j;
    j["profiles"] = KeyGenProfilesToJson(profiles);
    j["profiles_revision"] = profiles_revision;
    j["default_profile"] = default_profile;
    QJsonObject tiles;
    for (auto it = tile_profiles.cbegin(); it != tile_profiles.cend(); ++it) {
      if (it.value().isEmpty()) continue;
      tiles[KeyGenTileRoleKey(it.key())] = it.value();
    }
    j["tile_profiles"] = tiles;
    j["uid_pattern"] = UidPatternToJson(uid_pattern);
    j["expert_mode"] = expert_mode;
    return j;
  }

  /**
   * @brief The default and the tiles follow a profile renamed from @p from to
   * @p to.
   */
  void FollowRename(const QString& from, const QString& to) {
    if (default_profile.compare(from, Qt::CaseInsensitive) == 0) {
      default_profile = to;
    }
    for (auto& name : tile_profiles) {
      if (name.compare(from, Qt::CaseInsensitive) == 0) name = to;
    }
  }

  /**
   * @brief The tiles that named @p name go back to their automatic choice, as
   * when the profile is deleted.
   */
  void ForgetTiles(const QString& name) {
    tile_profiles.removeIf([&name](const auto& it) -> bool {
      return it.value().compare(name, Qt::CaseInsensitive) == 0;
    });
  }
};

/**
 * @brief The revision of the built-in profiles this build has: the highest in
 * KeyGenProfileUpgrades(). Raise it with every new row there.
 */
constexpr int kKeyGenProfilesRevision = 1;

/// What one upgrade step does to the stored profiles.
enum class KeyGenProfileUpgradeKind : std::uint8_t {
  /// Add the built-in `to`, unless a profile making the same keys is stored
  /// or the user emptied the list.
  kAdd,
  /// Hide `from`, unless the user chose it.
  kHide,
  /// Give `from` the name and the description of the built-in `to`. A
  /// description the user wrote is kept; choices follow the new name.
  kRetext,
  /// Give `from` the algorithms of the built-in `to`, and its texts as
  /// kRetext does, keeping how long its keys live and whether it is hidden.
  /// A profile the user chose, or a `to` already stored, is left alone.
  kReplace,
};

/**
 * @brief One step bringing stored profiles up to the built-ins of a revision.
 *
 * A step acts only on a profile that is still the built-in `from`: its name
 * (ignoring case) and its algorithms. A profile the user renamed or made is
 * theirs and never touched; nothing is deleted. Every step checks before it
 * acts, so running it twice changes nothing.
 */
struct KeyGenProfileUpgrade {
  int revision = 0;  ///< the revision it belongs to
  KeyGenProfileUpgradeKind kind = KeyGenProfileUpgradeKind::kAdd;
  KeyGenProfile from;  ///< a built-in as an earlier release stored it
  QString to;          ///< the stored name of a current built-in profile
};

/**
 * @brief Every upgrade step, oldest revision first.
 *
 * To change a built-in profile for existing users, add rows here under a new
 * revision and raise kKeyGenProfilesRevision.
 */
auto GF_SHELL_EXPORT KeyGenProfileUpgrades() -> QList<KeyGenProfileUpgrade>;

/**
 * @brief Apply one step, whatever its revision.
 *
 * @return whether a profile, or a choice made of one, changed
 */
auto GF_SHELL_EXPORT ApplyKeyGenProfileUpgrade(KeyGenSO& settings,
                                               const KeyGenProfileUpgrade& step)
    -> bool;

/**
 * @brief Bring stored profiles up to this build's built-ins.
 *
 * Runs, in order, the steps of every revision after the stored one, then sets
 * the revision. A revision newer than this build's is left as it is.
 *
 * @return whether the revision moved on, so the settings are to be written
 * back (even when no profile changed: a profile the user shows again must
 * not be hidden again)
 */
auto GF_SHELL_EXPORT MigrateKeyGenSettings(KeyGenSO& settings) -> bool;

/**
 * @brief The settings as they should be, from what is stored.
 *
 * Profiles never written to the settings come from the cache the old dialog
 * kept them in, and failing that from the defaults. Stored or moved profiles
 * are brought up to date (MigrateKeyGenSettings()).
 *
 * @param stored the settings object's content
 * @param legacy the old cache's profile array; empty when there is none
 * @return the settings, with `profiles_stored` saying whether they changed
 */
auto GF_SHELL_EXPORT KeyGenSettingsFromStored(const QJsonObject& stored,
                                              const QJsonArray& legacy)
    -> KeyGenSO;

}  // namespace GpgFrontend
