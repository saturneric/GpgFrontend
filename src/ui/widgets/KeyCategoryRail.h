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

/// Whether @p id names a user-defined category (prefixed "cat:").
auto GF_UI_EXPORT IsCustomCategoryId(const QString& id) -> bool;

/**
 * @brief Order the ids that are actually present to match @p saved, appending
 * any present id that is not in @p saved at the end (in its current order).
 */
auto GF_UI_EXPORT OrderIdsBy(const QStringList& present,
                             const QStringList& saved) -> QStringList;

/**
 * @brief The display colour of a category: the user-chosen colour (or a custom
 * category's own) from the category cache, else @p hint, else the default.
 */
auto GF_UI_EXPORT ResolveKeyCategoryColor(int channel, const QString& id,
                                          const QString& hint) -> QColor;

/**
 * @brief Paint the accent dot that marks checked keys, ringed in @p widget's
 * window colour so it reads over swatches and icons in either theme.
 */
void GF_UI_EXPORT PaintCheckedKeysDot(const QWidget& widget, QPainter& p,
                                      const QPointF& center, qreal radius);

/**
 * @brief A category's colour swatch: a rounded square for a built-in
 * category, a circle for a user-defined one, with the checked-keys dot when
 * @p marked.
 */
auto GF_UI_EXPORT MakeKeyCategoryIcon(const QWidget& widget,
                                      const QColor& color, bool custom,
                                      bool marked) -> QIcon;

/// The style of a compact category rail (a QListWidget named KeyCategoryList).
auto GF_UI_EXPORT CompactKeyCategoryRailStyleSheet() -> QString;

/// The row size of a compact category rail showing icons of @p icon size.
auto GF_UI_EXPORT CompactKeyCategoryRowSize(const QSize& icon) -> QSize;

/// A category a rail offers: its id and its translated name.
struct KeyCategoryEntry {
  QString id;
  QString name;
};

/**
 * @brief The compact colour rail of key categories, as the Key ToolBox shows
 * it: the built-in categories its host gives, then the user's own from the key
 * database, each a swatch with the name in its tooltip.
 *
 * A switcher only: categories are made, ordered and recoloured where the key
 * lists are. The orders saved there apply here too.
 */
class GF_UI_EXPORT KeyCategoryRail : public QListWidget {
  Q_OBJECT

 public:
  explicit KeyCategoryRail(int channel, QWidget* parent = nullptr);

  /**
   * @brief The built-in categories offered, the first kept on top.
   *
   * @param builtins the categories, in their default order
   * @param order_key the saved order they follow, as a key list keeps it
   */
  void SetBuiltinCategories(const QList<KeyCategoryEntry>& builtins,
                            const QString& order_key);

  /**
   * @brief The key database the categories come from; rebuilds the rail.
   */
  void SetChannel(int channel);

  /**
   * @brief Build the rows again from the key database, keeping the category
   * shown when it is still there.
   */
  void Rebuild();

  /// The id of the category shown, empty when there is none.
  [[nodiscard]] auto CurrentId() const -> QString;

  /// The ids of every category offered, in the rail's order.
  [[nodiscard]] auto Ids() const -> QStringList;

  /// Mark the categories holding checked keys with a dot.
  void SetMarked(const QSet<QString>& ids);

 signals:
  /// Another category was chosen, or the one shown went away.
  void SignalCategoryChanged(const QString& id);

 private:
  int channel_;
  QList<KeyCategoryEntry> builtins_;
  QString order_key_;
  QSet<QString> marked_;
  QString last_id_;

  void refresh_icons();
  void emit_if_changed();
};

}  // namespace GpgFrontend::UI
