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

namespace GpgFrontend::UI {

/**
 * @brief Open @p url in the system's browser.
 *
 * Where nothing can open it (a hardened, offline machine), the link is copied
 * to the clipboard and the user is told, so it is never a dead end. Nothing is
 * opened unless the user asked for it.
 *
 * @param parent the window the notice belongs to
 * @param url the link
 */
void GF_UI_EXPORT OpenExternalUrlWithFallback(QWidget* parent,
                                              const QString& url);

/**
 * @brief A card that opens one link: a title, a sentence under it, and the
 * whole card to click.
 *
 * It takes focus by Tab or click and opens on Enter or Space as well. The link
 * is its tooltip, so where a click leads can be seen before clicking.
 *
 * No Q_OBJECT: it declares no signals or slots.
 */
class GF_UI_EXPORT LinkCard : public QFrame {
 public:
  /**
   * @brief Construct a card for @p url.
   *
   * @param url the link it opens
   * @param highlighted a call to action (a star before the title, an amber
   * border) rather than a plain link
   * @param parent the parent widget
   */
  explicit LinkCard(QString url, bool highlighted = false,
                    QWidget* parent = nullptr);

  /**
   * @brief Set the card's words, again after a language change.
   *
   * @param title the title, as plain text
   * @param description the sentence under it, as plain text
   */
  void SetText(const QString& title, const QString& description);

 protected:
  void mouseReleaseEvent(QMouseEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;
  void paintEvent(QPaintEvent* event) override;

 private:
  void open_url();

  QString url_;
  bool highlighted_;
  QLabel* title_label_;
  QLabel* desc_label_;
};

}  // namespace GpgFrontend::UI
