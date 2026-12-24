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

#include "ui/widgets/InfoBoardWidget.h"

namespace GpgFrontend {
class GpgPassphraseContext;
}

namespace GpgFrontend::UI {

/**
 * @brief
 *
 */
class GF_UI_EXPORT UISignalStation : public QObject {
  Q_OBJECT
  static std::unique_ptr<UISignalStation> instance;

 public:
  /**
   * @brief Get the Instance object
   *
   * @return SignalStation*
   */
  static auto GetInstance() -> UISignalStation*;

 signals:
  /**
   * @brief
   *
   */
  void SignalKeyDatabaseRefresh();

  /**
   * @brief
   *
   */
  void SignalKeyDatabaseRefreshDone();

  /**
   * @brief A new key database Runtime is in use; channels from before name
   * nothing any more.
   *
   * Delivered on the GUI thread. Anything holding a channel finds its database
   * again by id (KeepBoundToKeyDatabase() does it for a widget), and anything
   * listing databases lists them again. Distinct from
   * SignalKeyDatabaseRefreshDone, which is about the keys inside them.
   *
   * @param from_generation the Runtime replaced
   * @param to_generation the Runtime now in use
   */
  void SignalKeyDatabaseRuntimeChanged(int from_generation, int to_generation);

  /**
   * @brief Channels in use were retired ahead of a new Runtime, so a key
   * database folder can move. Whatever holds one lets go of it now, and finds
   * its database again on SignalKeyDatabaseRuntimeChanged.
   */
  void SignalKeyDatabaseChannelsSuspended();

  /**
   * @brief ApplyKeyDatabaseChanges() has finished, follow-ups included.
   *
   * Anything that must not run beside an apply -- a restart tearing the core
   * down while folders are still being moved -- waits for this.
   */
  void SignalKeyDatabaseChangesApplied();

  /**
   * @brief
   *
   */
  void SignalUIRefresh();

  /**
   * @brief
   *
   */
  void SignalMainWindowUpdateBasicOperaMenu(unsigned int);

  /**
   * @brief
   *
   */
  void SignalMainWindowOpenFile(QString);

  /**
   * @brief
   *
   */
  void SignalKeyRevoked(QString);

  /**
   * @brief
   *
   * @param text
   * @param verify_label_status
   */
  void SignalRefreshInfoBoard(const QString& text,
                              InfoBoardStatus verify_label_status);

  void SignalRefreshInfoBoardCards(const QString& text,
                                   InfoBoardStatus verify_label_status,
                                   const QList<InfoBoardCard>& cards,
                                   const QString& operation,
                                   const QString& description,
                                   const QString& details_title,
                                   const QStringList& details_items);

  /**
   * @brief
   *
   * @param message
   * @param timeout
   */
  void SignalRefreshStatusBar(const QString& message, int timeout);

  /**
   * @brief
   *
   */
  void SignalRestartApplication(int);

  /**
   * @brief Emitted when a key list persists a new category order, so that other
   * key lists sharing the same order settings key re-apply it immediately.
   *
   * @param settings_key the QSettings key the order was stored under
   */
  void SignalKeyCategoryTabOrderChanged(const QString& settings_key);

  /**
   * @brief Emitted when a category colour is changed, so every open key list
   * re-renders its colour swatches.
   */
  void SignalKeyCategoryColorsChanged();

  /**
   * @brief Emitted when any key category is added, removed or renamed, so the
   * key tables refresh their filtered views and category tabs.
   */
  void SignalKeyCategoriesChanged();

  /**
   * @brief Emitted when the user's note on a key or nickname for it changes,
   * so that the key lists filter again, as their search finds a key by its
   * note, and show the name anew.
   */
  void SignalKeyNotesChanged();

  /**
   * @brief Emitted when the appearance preferences change, so every open main
   * window re-reads its icon size and button style.
   *
   * Broadcast rather than walked down from the main window: the key management
   * window is normally parented to it, but nothing enforces that, and a window
   * that missed the change keeps serving stale metrics until it is reopened.
   */
  void SignalAppearanceSettingsChanged();

  /**
   * @brief Command @p id may answer State() differently now: whatever shows
   * its state (a menu entry's badge, the status strip) asks again.
   *
   * Always emitted on the GUI thread, by CommandRegistry::NotifyStateChanged.
   */
  void SignalCommandStateChanged(const QString& id);

 private:
  UISignalStation();
};

}  // namespace GpgFrontend::UI
