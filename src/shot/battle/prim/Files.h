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

#include <QString>
#include <QStringList>

#include "shot/battle/prim/Battle.h"

class QFileSystemModel;
class QTreeView;

/**
 * @file Files.h
 * @brief The user's moves on a File Panel: going to a folder, choosing what
 *        is in it, and the context menu's New, Rename and Move to Trash.
 */

namespace GpgFrontend::Screenshot::Prim {

/**
 * @brief Whether Move to Trash keeps to the run's own folders. Where the
 *        Trash is the account's (macOS, Windows), a run must not put
 *        anything in it.
 */
auto RunHasOwnTrash() -> bool;

/**
 * @brief A File Panel tab of the main window, on one folder.
 */
class FilePanel {
 public:
  /// File > Open > Directory..., answered with @p folder: a panel on it.
  static auto Open(Battle& b, const QString& folder) -> FilePanel;

  [[nodiscard]] auto IsOpen() const -> bool { return tree_ != nullptr; }
  /// The folder it shows.
  [[nodiscard]] auto Folder() const -> QString;
  /// Whether it lists @p name in its folder.
  [[nodiscard]] auto Lists(const QString& name) const -> bool;

  /// Select the items @p names of its folder, and nothing else.
  auto Select(const QStringList& names) -> bool;
  /// Open @p name in an editor tab of its own, from the context menu.
  auto OpenInEditor(const QString& name) -> bool;
  /// New > Folder, named @p name: it is listed, and on disk.
  auto NewFolder(const QString& name) -> bool;
  /// Rename @p from to @p to: listed and on disk under the new name only.
  auto Rename(const QString& from, const QString& to) -> bool;
  /// Move @p name to Trash, past its warning: gone from the panel and the
  /// folder. Where the Trash is not the run's, the warning is cancelled
  /// and @p name stays.
  auto Trash(const QString& name) -> bool;
  /// Trigger the entry at @p path of the context menu of what is selected,
  /// modules' entries included.
  auto ContextMenu(const QStringList& path, const QString& label) -> bool;
  /// Its options' "Encrypt Folders File by File", set to @p on.
  auto EachFileInside(bool on) -> bool;

 private:
  FilePanel(Battle& b, QWidget* page, QTreeView* tree);

  Battle* b_;
  QWidget* page_;
  QTreeView* tree_;

  [[nodiscard]] auto ctx() const -> BattleContext& { return b_->Ctx(); }
  [[nodiscard]] auto model() const -> QFileSystemModel*;
  [[nodiscard]] auto path_of(const QString& name) const -> QString;
  /// Wait until whether it lists @p name is @p listed.
  auto wait_listed(const QString& name, bool listed, const QString& label)
      -> bool;
  /// The name dialog New and Rename open, answered with @p name.
  void on_name_dialog(const QString& name, const QString& label);
};

}  // namespace GpgFrontend::Screenshot::Prim
