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

#include <limits>
#include <optional>
#include <type_traits>

namespace GpgFrontend {

/**
 * @brief Which part of the application a setting belongs to.
 *
 * The unit a person thinks in. A new profile inherits whole groups, the
 * settings dialog could lay itself out by them, and a group is what a
 * migration note talks about -- so every setting has exactly one.
 */
enum class SettingGroup : std::uint8_t {
  kENGINE,       ///< which OpenPGP engine, and how GnuPG is found and run
  kRPGP,         ///< how the rPGP engine asks for and keeps passphrases
  kBEHAVIOUR,    ///< how everyday operations behave
  kAPPEARANCE,   ///< language, theme and what is shown on the way up
  kDIAGNOSTICS,  ///< logging
  kSECURITY,     ///< how this profile's own key is protected
  kNETWORK,      ///< updates and the proxy
  kWORKSPACE,    ///< where files are kept
  kLAYOUT,       ///< what is remembered: tab orders, column choices
};

/**
 * @brief What it takes for a changed value to be in effect.
 */
enum class SettingRestart : std::uint8_t {
  kNONE,  ///< read whenever it is needed
  kUI,    ///< read while the interface is built
  kCORE,  ///< read while the core starts; a new process
};

/**
 * @brief Whether a value means the same thing on another computer.
 *
 * Decides what a profile package carries: a path to a GnuPG installation or
 * the name of this machine's credential store would not merely fail to apply
 * elsewhere, it would point the copy at the wrong thing.
 */
enum class SettingLocality : std::uint8_t {
  kPROFILE,  ///< part of the profile wherever it is opened
  kMACHINE,  ///< names something on this computer, or permits network use or
             ///< native code here; stays here
};

/**
 * @brief Everything known about one setting except its type.
 *
 * One row per key the application reads or writes. Every question that used
 * to be answered by a string list somewhere else -- does this travel in a
 * package, may a new profile start with it, is it secret, what was it called
 * before -- is answered from here instead, so adding a setting means
 * answering all of them once.
 *
 * Plain data, so a catalog of these can be constexpr and a pointer to one is
 * as good as its key.
 */
struct SettingMeta {
  /// The QSettings key, group included. A wire format: every existing
  /// profile already has values under it.
  const char *key;

  SettingGroup group;

  /// What to call it, untranslated; see Title(). Context
  /// "GpgFrontend::SettingItem".
  const char *title = "";

  /// One sentence on what it does, untranslated; see Description().
  const char *description = "";

  /// What a change needs before it takes effect. Recorded only: nothing reads
  /// it yet, and each settings page announces its own restart.
  SettingRestart restart = SettingRestart::kNONE;
  SettingLocality locality = SettingLocality::kPROFILE;

  /// Whether a new profile may start with this window's value. Never for
  /// anything that points at the user's existing data or protects a key.
  bool inheritable = false;

  /// Holds a credential: never on a command line, never in a log.
  bool secret = false;

  /// The key a deployment override in profile.json pins this with, when it
  /// can be pinned at all.
  const char *deployment_key = nullptr;

  /// The key this setting was stored under before, so a migration knows what
  /// to look for. A rename with a value conversion keeps its own rung in
  /// ProfileMigration; this records that there was one.
  const char *legacy_key = nullptr;

  /// The translated name.
  [[nodiscard]] auto Title() const -> QString {
    return QCoreApplication::translate("GpgFrontend::SettingItem", title);
  }

  /// The translated description.
  [[nodiscard]] auto Description() const -> QString {
    return QCoreApplication::translate("GpgFrontend::SettingItem", description);
  }
};

/**
 * @brief A setting with a type and the one default every reader shares.
 *
 * Reading through this rather than through QSettings::value() is what keeps
 * two places from disagreeing about what an unset value means -- which they
 * did: one reader of "confirm before importing" assumed yes and the dialog
 * that edits it assumed no, so opening Settings and pressing OK turned it off.
 *
 * @tparam T the value's type: bool, int, qint64 or QString
 */
/**
 * @brief The defaults a settings policy gives, by key.
 *
 * A policy is `{"defaults": {"<key>": <value>}}`. A key the catalog does not
 * have is left out, with a warning, and so is a value that is not a boolean,
 * number or string.
 */
auto GF_CORE_EXPORT ParseSettingsPolicy(const QByteArray &json)
    -> QHash<QString, QVariant>;

/**
 * @brief The default this build's flavor gives @p key in place of the
 * catalog's, or an invalid QVariant when it gives none.
 *
 * From the flavor's settings policy, resource/settings_policy/<flavor>.json,
 * which the build compiles into gf_core when there is one, and read once. A
 * desktop flavor has none.
 */
auto GF_CORE_EXPORT FlavorSettingDefault(const char *key) -> QVariant;

template <typename T>
struct SettingItem : SettingMeta {
  /// QString cannot be constexpr; a string default is kept as a literal.
  using Stored =
      std::conditional_t<std::is_same_v<T, QString>, const char *, T>;

  Stored default_value{};

  /// The default, as the type a reader gets: the flavor's, where its settings
  /// policy gives one a T can be made of, otherwise the catalog's.
  [[nodiscard]] auto Default() const -> T {
    if (const auto flavor = Parse(FlavorSettingDefault(key)); flavor) {
      return *flavor;
    }
    return T(default_value);
  }

  /// The stored value, or the default when there is none or it is not a T:
  /// a mistyped value must not read as 0 or false.
  [[nodiscard]] auto Read(const QSettings &settings) const -> T {
    return Parse(settings.value(QLatin1StringView(key))).value_or(Default());
  }

  /**
   * @brief @p value as a T, or nothing when it is absent or is not one.
   *
   * A boolean is true, false, 1 or 0, also as text (an INI store keeps text);
   * a number is a whole number in range; any value is a string.
   */
  [[nodiscard]] static auto Parse(const QVariant &value) -> std::optional<T> {
    if (!value.isValid()) return std::nullopt;
    if constexpr (std::is_same_v<T, bool>) {
      if (value.typeId() == QMetaType::Bool) return value.toBool();
      const auto text = value.toString().trimmed().toLower();
      if (text == u"true" || text == u"1") return true;
      if (text == u"false" || text == u"0") return false;
      return std::nullopt;
    } else if constexpr (std::is_same_v<T, QString>) {
      return value.toString();
    } else {
      bool ok = false;
      const auto number = value.toLongLong(&ok);
      if (!ok || number < std::numeric_limits<T>::min() ||
          number > std::numeric_limits<T>::max()) {
        return std::nullopt;
      }
      return static_cast<T>(number);
    }
  }

  void Write(QSettings &settings, const T &value) const {
    settings.setValue(QLatin1StringView(key), value);
  }

  /// The key as a QString, for APIs that take one.
  [[nodiscard]] auto Key() const -> QString { return QLatin1StringView(key); }
};

using BoolSetting = SettingItem<bool>;
using IntSetting = SettingItem<int>;
using Int64Setting = SettingItem<qint64>;
using StringSetting = SettingItem<QString>;

/**
 * @brief An int setting resolved over a pinned and a stored layer.
 *
 * The first layer that holds a number wins, brought into
 * [@p lowest, @p highest]; a layer whose value is not a number counts as
 * absent, so a mistyped value never means 0. Neither: the item's default.
 *
 * @param item the setting
 * @param pinned the deployment override, invalid when there is none
 * @param stored the user's stored value, invalid when there is none
 * @param lowest the lowest value that means anything
 * @param highest the highest value that means anything
 * @return the value in effect
 */
auto GF_CORE_EXPORT ResolveLayeredIntSetting(const IntSetting &item,
                                             const QVariant &pinned,
                                             const QVariant &stored, int lowest,
                                             int highest) -> int;

/**
 * @brief A setting the application remembers rather than one a user sets.
 *
 * Tab orders and column choices: their shape belongs to the widget that owns
 * them, so there is no one type or default to give, only the metadata.
 */
using StateSetting = SettingMeta;

}  // namespace GpgFrontend
