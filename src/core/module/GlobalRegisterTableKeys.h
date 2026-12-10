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

#include <array>

/**
 * @file GlobalRegisterTableKeys.h
 * @brief The keys the host itself keeps up to date in the register table.
 *
 * Everything here lives in the "core" namespace, which only the host writes.
 * Keys are lower case throughout: the SDK lower-cases every module lookup, so
 * a key with a capital in it could be published but never read back.
 *
 *   engine.<gnupg|rpgp>.supported      bool     engine usable this session
 *   engine.<gnupg|rpgp>.version        text     engine version
 *   engine.default                     text     engine new work goes to
 *   modules.<seg>.state                text     lifecycle state name
 *   modules.<seg>.integrated           bool     shipped with the application
 *   modules.<seg>.listening            int      events it listens to
 *   modules.<seg>.version              text     what the loaded binary reports
 *   modules.<seg>.packaged             bool     from a signed package
 *   modules.<seg>.refusal              text     why loading it was refused
 *   commands.<seg>.owner               text     module (or "host") providing it
 *   commands.<seg>.title               text     untranslated descriptor title
 *   commands.<seg>.flags               int      GF command flags
 *   commands.<seg>.caps                text     capabilities it requires
 *   stats.events.<event>.fired         int      times triggered
 *   stats.events.<event>.unheard       int      times no active module listened
 *   stats.commands.<seg>.<outcome>     int      invoked/refused/finished/
 *                                               failed/cancelled
 *   stats.operations.<op>.run          int      OpenPGP operations started
 *   stats.operations.<op>.failed       int      ...and those that errored
 *   stats.module_load.<field>          int      loaded/refused/hashed_bytes/
 *                                               peak_native
 *   keydb.list.<channel>.<field>       mixed    the key databases in use:
 *                                               channel/database_id/
 *                                               database_name/database_path/
 *                                               backend_type ("gnupg"/"rpgp")
 *   gpgme.ctx.list.<channel>.<field>   mixed    the same, under its old name
 *
 * A module or command id holds dots, and the table splits keys on dots, so an
 * id is folded into ONE path segment (<seg>) with GRTSegment(). Without that,
 * "a.b" and "a.b.c" would land as parent and child of each other.
 */

namespace GpgFrontend::Module {

/// The namespace the host publishes into; modules may read it, never write.
inline const QString kGRTCoreNamespace = u"core"_s;

/**
 * @brief The core's startup state, one key per stage, under kGRTCoreNamespace.
 *
 * Read by the startup screen, by the UI before it touches an engine and by
 * modules: 0 while the stage runs, 1 once it is done, -1 when it failed. Named
 * here because a key spelled wrong at one site reads as the default and leaves
 * startup waiting forever, with nothing to say why.
 */
inline const QString kCoreStateGpgme = u"env.state.gpgme"_s;
inline const QString kCoreStateCtx = u"env.state.ctx"_s;
inline const QString kCoreStateBasic = u"env.state.basic"_s;
inline const QString kCoreStateKeyDbs = u"env.state.key_dbs"_s;
inline const QString kCoreStateAll = u"env.state.all"_s;
inline const QString kCoreStateOpenPGPEngine = u"env.state.openpgp_engine"_s;
/// 1 under the unit-test runner, 0 otherwise.
inline const QString kCoreStateUnitTestMode = u"env.state.unit_test_mode"_s;
/// 1 for a portable installation.
inline const QString kCoreStatePortable = u"env.state.portable"_s;

/**
 * @brief Fold an id into one lower-case register table path segment.
 *
 * Dots become '/', which the table does not split on.
 */
inline auto GRTSegment(const QString& id) -> QString {
  return id.toLower().replace('.', '/');
}

inline auto GRTEngineKey(const QString& engine, const QString& field)
    -> QString {
  return u"engine.%1.%2"_s.arg(GRTSegment(engine), field);
}

inline auto GRTDefaultEngineKey() -> QString { return u"engine.default"_s; }

inline auto GRTModuleKey(const QString& module_id) -> QString {
  return u"modules.%1"_s.arg(GRTSegment(module_id));
}

inline auto GRTModuleKey(const QString& module_id, const QString& field)
    -> QString {
  return GRTModuleKey(module_id) + "." + field;
}

inline auto GRTCommandKey(const QString& command_id) -> QString {
  return u"commands.%1"_s.arg(GRTSegment(command_id));
}

inline auto GRTCommandKey(const QString& command_id, const QString& field)
    -> QString {
  return GRTCommandKey(command_id) + "." + field;
}

inline auto GRTEventStatKey(const QString& event_id, const QString& field)
    -> QString {
  return u"stats.events.%1.%2"_s.arg(GRTSegment(event_id), field);
}

inline auto GRTCommandStatKey(const QString& command_id, const QString& field)
    -> QString {
  return u"stats.commands.%1.%2"_s.arg(GRTSegment(command_id), field);
}

inline auto GRTOperationStatKey(const QString& operation, const QString& field)
    -> QString {
  return u"stats.operations.%1.%2"_s.arg(GRTSegment(operation), field);
}

inline auto GRTModuleLoadStatKey(const QString& field) -> QString {
  return u"stats.module_load.%1"_s.arg(field);
}

/// The list of key databases in use, one child per channel, for every engine,
/// GnuPG or not.
inline auto GRTKeyDatabaseListKey() -> QString { return u"keydb.list"_s; }

inline auto GRTKeyDatabaseListKey(int channel) -> QString {
  return GRTKeyDatabaseListKey() + "." + QString::number(channel);
}

/// The same list under the GnuPG-only name it had before, which modules may
/// still read. Published and removed together with GRTKeyDatabaseListKey(),
/// for one release; drop it after that.
inline auto GRTLegacyKeyDatabaseListKey() -> QString {
  return u"gpgme.ctx.list"_s;
}

/// Both names of the key database list, for publishing and removing.
inline auto GRTKeyDatabaseListKeys() -> std::array<QString, 2> {
  return {GRTKeyDatabaseListKey(), GRTLegacyKeyDatabaseListKey()};
}

inline auto GRTKeyDatabaseListKeys(int channel) -> std::array<QString, 2> {
  const auto suffix = "." + QString::number(channel);
  return {GRTKeyDatabaseListKey() + suffix,
          GRTLegacyKeyDatabaseListKey() + suffix};
}

}  // namespace GpgFrontend::Module
