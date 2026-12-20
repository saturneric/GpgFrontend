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

#include <QPointer>
#include <QString>
#include <QWidget>

#include "shot/battle/prim/Battle.h"

class QTableWidget;

/**
 * @file App.h
 * @brief The user's moves on the application around the operations: the
 *        settings dialog.
 */

namespace GpgFrontend::Screenshot::Prim {

inline constexpr auto kSettingsDialogClass = "GpgFrontend::UI::SettingsDialog";

/**
 * @brief Apply @p settings, an open settings dialog, as a person does: its
 *        OK, or on macOS, where the dialog has no buttons and applies as it
 *        closes, closing it.
 */
auto ApplySettings(BattleContext& ctx, QWidget* settings) -> bool;

/**
 * @brief The settings dialog, on one of its pages.
 */
class SettingsDialog {
 public:
  SettingsDialog(Battle& battle, QWidget* dialog, QWidget* page);

  [[nodiscard]] auto Owner() const -> Battle& { return *battle_; }
  [[nodiscard]] auto Dialog() const -> QWidget* { return dialog_; }
  [[nodiscard]] auto Page() const -> QWidget* { return page_; }
  [[nodiscard]] auto IsOpen() const -> bool { return page_ != nullptr; }

  /**
   * @brief Show each page from the sidebar in turn, checking that it fills
   *        in; how many were shown.
   */
  auto ShowEveryPage() -> int;

  /// OK, when the changes need no restart: the dialog closes.
  auto Ok() -> bool;
  /// OK, answering the restart it asks for: a restart is requested.
  auto OkAndRestart() -> bool;
  /// Cancel: the dialog closes and nothing is kept.
  auto Cancel() -> bool;

 private:
  Battle* battle_;
  // Guarded: the dialog deletes itself once closed, and on macOS closing it
  // applies the changes, which can delete it before the close returns.
  QPointer<QWidget> dialog_;
  QPointer<QWidget> page_;

  auto wait_closed(const QString& label) -> bool;
};

// --- Profiles --------------------------------------------------------------

/**
 * @brief Profiles > New Profile..., named @p name, with the wizard's
 *        defaults; it is not opened. Profiles On This Computer lists it.
 */
auto CreateProfile(Battle& b, const QString& name) -> bool;
/**
 * @brief Delete @p name from Profiles On This Computer, past both warnings:
 *        the list no longer has it.
 */
auto DeleteProfile(Battle& b, const QString& name) -> bool;

/**
 * @brief The Key Databases page of an open settings dialog. The changes
 *        apply on the dialog's OK, in the running application.
 */
class KeyDatabasesPage {
 public:
  explicit KeyDatabasesPage(SettingsDialog& settings);

  /// Add Key Database named @p name, in the profile, on the run's engine:
  /// the page lists it.
  auto Add(const QString& name) -> bool;
  /// Move @p name to the Recycle Bin: the page lists it there instead.
  auto MoveToRecycleBin(const QString& name) -> bool;
  /// Restore @p name from the Recycle Bin: the page lists it again.
  auto Restore(const QString& name) -> bool;

 private:
  SettingsDialog* settings_;

  [[nodiscard]] auto ctx() const -> BattleContext&;
  auto table(const QString& object_name) -> QTableWidget*;
};

}  // namespace GpgFrontend::Screenshot::Prim
