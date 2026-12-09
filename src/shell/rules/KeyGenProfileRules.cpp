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

#include "shell/rules/KeyGenProfileRules.h"

namespace GpgFrontend::Shell {

auto CheckKeyGenProfileAction(const KeyGenProfileState& state,
                              KeyGenProfileAction action)
    -> KeyGenProfileRefusal {
  switch (action) {
    case KeyGenProfileAction::kEdit:
      // Edited with the current engine's algorithms, which this one lacks;
      // everything else still works on it.
      return state.available ? KeyGenProfileRefusal::kNone
                             : KeyGenProfileRefusal::kUnavailable;
    case KeyGenProfileAction::kDelete:
      return state.is_default ? KeyGenProfileRefusal::kIsDefault
                              : KeyGenProfileRefusal::kNone;
    case KeyGenProfileAction::kToggleHidden:
      // Showing one again is always fine; hiding the default is not.
      return state.is_default && !state.hidden
                 ? KeyGenProfileRefusal::kIsDefault
                 : KeyGenProfileRefusal::kNone;
    case KeyGenProfileAction::kMakeDefault:
      if (state.is_default) return KeyGenProfileRefusal::kAlreadyDefault;
      if (state.hidden || !state.available) {
        return KeyGenProfileRefusal::kNotOffered;
      }
      return KeyGenProfileRefusal::kNone;
    case KeyGenProfileAction::kToggleTile:
      // Giving the tile back is always fine.
      if (state.is_tile) return KeyGenProfileRefusal::kNone;
      if (state.hidden || !state.available) {
        return KeyGenProfileRefusal::kTileNotOffered;
      }
      return state.fits_tile ? KeyGenProfileRefusal::kNone
                             : KeyGenProfileRefusal::kTileMismatch;
  }
  return KeyGenProfileRefusal::kNone;
}

auto DescribeKeyGenProfileRefusal(KeyGenProfileRefusal refusal) -> QString {
  // The desktop's settings page said these first; its context keeps their
  // translations.
  switch (refusal) {
    case KeyGenProfileRefusal::kNone:
      return {};
    case KeyGenProfileRefusal::kIsDefault:
      return QCoreApplication::translate(
          "GpgFrontend::UI::KeyGenerationTab",
          "This is the default profile. Choose another default first.");
    case KeyGenProfileRefusal::kAlreadyDefault:
      return QCoreApplication::translate("GpgFrontend::UI::KeyGenerationTab",
                                         "This is already the default.");
    case KeyGenProfileRefusal::kNotOffered:
      return QCoreApplication::translate(
          "GpgFrontend::UI::KeyGenerationTab",
          "Only a profile the wizard offers can be the default.");
    case KeyGenProfileRefusal::kUnavailable:
      return QCoreApplication::translate(
          "GpgFrontend::UI::KeyGenerationTab",
          "The current key database cannot make this profile, so it cannot "
          "be edited here.");
    case KeyGenProfileRefusal::kTileNotOffered:
      return QCoreApplication::translate(
          "GpgFrontend::UI::KeyGenerationTab",
          "Only a profile the wizard offers can be shown as a tile.");
    case KeyGenProfileRefusal::kTileMismatch:
      return QCoreApplication::translate(
          "GpgFrontend::UI::KeyGenerationTab",
          "This profile is not the kind of key this tile stands for.");
  }
  return {};
}

auto DescribeKeyGenProfileFacts(const KeyGenProfile& profile,
                                const QList<KeyAlgo>& primary_algos,
                                const QList<KeyAlgo>& subkey_algos,
                                const SubAlgosOf& sub_algos_of)
    -> KeyGenProfileFacts {
  // Every algorithm the application knows, to name what an engine lacks.
  const auto known_primary = KeyGenerateInfo::kPrimaryKeyAlgos +
                             KeyGenerateInfo::kHybridPrimaryKeyAlgo;
  const auto known_subkey =
      KeyGenerateInfo::kSubKeyAlgos + KeyGenerateInfo::kHybridSubKeyAlgos;
  const auto known_any = known_primary + known_subkey;

  const auto known = [](const QString& id, const QString& type,
                        const QList<KeyAlgo>& in) -> std::optional<KeyAlgo> {
    if (id.isEmpty()) return std::nullopt;
    auto [found, algo] = GetAlgoByIdType(id, type, in);
    return found ? std::optional<KeyAlgo>(algo) : std::nullopt;
  };
  const auto name = [&known, &known_any](const QString& id,
                                         const QString& type) -> QString {
    const auto algo = known(id, type, known_any);
    return algo ? DescribeKeyAlgo(*algo, KeyGenerateInfo::kNoneAlgo) : id;
  };
  const auto pair = [&name](const QString& id, const QString& type,
                            const QString& sub_id, const QString& sub_type) {
    return sub_id.isEmpty()
               ? name(id, type)
               : u"%1 + %2"_s.arg(name(id, type), name(sub_id, sub_type));
  };

  KeyGenProfileFacts facts;
  facts.signing = pair(profile.key_algo, profile.key_algo_type,
                       profile.key_sub_algo, profile.key_sub_algo_type);

  if (profile.has_s_key) {
    facts.encryption =
        pair(profile.s_key_algo, profile.s_key_algo_type,
             profile.s_key_sub_algo, profile.s_key_sub_algo_type);
  } else if (const auto primary =
                 known(profile.key_algo, profile.key_algo_type, known_primary);
             primary && primary->CanEncrypt()) {
    facts.encryption = QObject::tr("%1, the primary key").arg(facts.signing);
  } else {
    facts.encryption = QObject::tr("None");
  }

  facts.validity = KeyGenValidityDisplayName(profile.key_validity);
  if (profile.has_s_key && profile.s_key_validity != profile.key_validity) {
    facts.validity =
        QObject::tr("Primary key %1, subkey %2")
            .arg(facts.validity,
                 KeyGenValidityDisplayName(profile.s_key_validity));
  }

  facts.algorithms = facts.signing;
  if (profile.has_s_key) facts.algorithms += u" \u00b7 "_s + facts.encryption;

  // What this engine lacks, each named once, the hybrid halves included.
  const auto check = [&](const QString& id, const QString& type,
                         const QString& sub_id, const QString& sub_type,
                         const QList<KeyAlgo>& offered) {
    const auto algo = known(id, type, offered);
    if (!algo) {
      facts.missing << name(id, type);
      return;
    }
    if (!sub_id.isEmpty() && !known(sub_id, sub_type, sub_algos_of(*algo))) {
      facts.missing << name(sub_id, sub_type);
    }
  };
  check(profile.key_algo, profile.key_algo_type, profile.key_sub_algo,
        profile.key_sub_algo_type, primary_algos);
  if (profile.has_s_key) {
    check(profile.s_key_algo, profile.s_key_algo_type, profile.s_key_sub_algo,
          profile.s_key_sub_algo_type, subkey_algos);
  }
  facts.missing.removeDuplicates();
  return facts;
}

auto DescribeKeyGenProfileFactsOn(int channel, const KeyGenProfile& profile)
    -> KeyGenProfileFacts {
  return DescribeKeyGenProfileFacts(
      profile, KeyGenerateInfo::GetSupportedKeyAlgo(channel),
      KeyGenerateInfo::GetSupportedSubkeyAlgo(channel),
      [channel](const KeyAlgo& algo) { return algo.SubAlgos(channel); });
}

}  // namespace GpgFrontend::Shell
