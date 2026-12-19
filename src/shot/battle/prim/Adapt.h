/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

#include <QAbstractButton>
#include <QAction>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

#include "shot/battle/BattleScenario.h"

/**
 * @file Adapt.h
 * @brief The one place that knows how the engines and the platforms differ.
 *
 * The primitives above read these and adapt; a scenario asks a trait where a
 * step does not apply on an engine, and never tests the engine or the
 * platform itself.
 */

namespace GpgFrontend::Screenshot::Prim {

/**
 * @brief What an engine does differently, as far as a scenario can see.
 */
struct EngineTraits {
  /// Exporting a protected private key asks for its passphrase first.
  bool asks_passphrase_on_export = false;
  /// A wrong passphrase is asked for again within the same operation; on the
  /// other engine it fails the operation.
  bool reprompts_wrong_passphrase = false;
  /// Its passphrase prompts come from the agent's pinentry, which battle mode
  /// scripts, rather than from the application's own dialog.
  bool prompts_through_pinentry = false;
  /// The owner trust of a key can be set.
  bool has_owner_trust = false;
  /// A certification can be revoked.
  bool revokes_certifications = false;
};

auto TraitsFor(BattleEngine engine) -> EngineTraits;

/**
 * @brief The time an expiry the engine is given counts from: GnuPG takes
 *        "seconds from now" on the clock battle runs pin, rPGP the real one.
 */
auto ExpiryBase(BattleContext& ctx) -> QDateTime;

/**
 * @brief @p text as a person reads it: without the mnemonic marks.
 */
auto PlainText(const QString& text) -> QString;

/**
 * @brief Whether a menu entry or button reading @p shown is the one called
 *        @p wanted: the same plain text, with or without a trailing "...".
 */
auto SameLabel(const QString& shown, const QString& wanted) -> bool;

/**
 * @brief The button that accepts @p dialog: the Ok of its button box, else
 *        its default push button.
 *
 * In that order: a dialog that names no default gets the first auto-default
 * button, which some platform layouts put Cancel in.
 */
auto AcceptButtonOf(QWidget* dialog) -> QAbstractButton*;

/**
 * @brief Every action reachable from @p window's menu bar, submenus
 *        included.
 *
 * Searched as a whole, not menu by menu: macOS moves the entries with an
 * application role (Settings, About, Quit) into a menu of its own.
 */
auto MenuBarActions(QWidget* window) -> QList<QAction*>;

/**
 * @brief The entry at @p path below @p actions, each element the label of
 *        one level ("Keys", "Import Key", "Editor").
 *
 * An object name works in place of a label. Where the path does not lead
 * there, the entry is the one with the last label anywhere below: macOS
 * moves some entries out of the menu they were put in.
 */
auto ActionAtPath(const QList<QAction*>& actions, const QStringList& path)
    -> QAction*;

/// The labels of @p actions, separators left out, for a failure's detail.
auto ActionLabels(const QList<QAction*>& actions) -> QStringList;

}  // namespace GpgFrontend::Screenshot::Prim
