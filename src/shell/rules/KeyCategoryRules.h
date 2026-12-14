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
#include <optional>

#include "GFShellExport.h"

namespace GpgFrontend {

/**
 * @brief The built-in key categories: those decided by what a key is rather
 * than by the keys put into it (MatchesBuiltinKeyCategory()).
 */
enum class BuiltinKeyCategory {
  kDefault,  ///< the main window's working set: what is still in use
  kAll,
  kKeyGroup,
  kOnlyPublicKey,
  kHasPrivateKey,
  kExpiringSoon,
  kNoPrimaryKey,
  kRevoked,
  kExpired,
  kDisabled,
};

/**
 * @brief One row of kBuiltinKeyCategories.
 */
struct BuiltinKeyCategoryInfo {
  BuiltinKeyCategory category;
  /// Stored with the tab order, the tab colours and the phone's choice, so
  /// never renamed.
  const char* id;
  /// The tab's colour when none was chosen for it (KeyCategoryDefaultColor()).
  const char* color;
};

/**
 * @brief Every built-in key category, its id and its colour, in one place for
 * the desktop's tabs and the phone's list. Each window names its tabs in its
 * own words, so the names are not here.
 */
inline constexpr std::array<BuiltinKeyCategoryInfo, 10> kBuiltinKeyCategories{{
    {BuiltinKeyCategory::kDefault, "default", "#3B82F6"},     // blue
    {BuiltinKeyCategory::kAll, "all", "#64748B"},             // slate
    {BuiltinKeyCategory::kKeyGroup, "key_group", "#8B5CF6"},  // violet
    {BuiltinKeyCategory::kOnlyPublicKey, "only_public_key", "#06B6D4"},  // cyan
    {BuiltinKeyCategory::kHasPrivateKey, "has_private_key", "#F43F5E"},  // rose
    {BuiltinKeyCategory::kExpiringSoon, "expiring_soon", "#F59E0B"},   // amber
    {BuiltinKeyCategory::kNoPrimaryKey, "no_primary_key", "#9CA3AF"},  // gray
    {BuiltinKeyCategory::kRevoked, "revoked", "#EF4444"},              // red
    {BuiltinKeyCategory::kExpired, "expired", "#F97316"},              // orange
    {BuiltinKeyCategory::kDisabled, "disabled", "#71717A"},            // zinc
}};

/**
 * @brief The stored id of a built-in key category.
 */
constexpr auto BuiltinKeyCategoryIdOf(BuiltinKeyCategory c) -> const char* {
  for (const auto& info : kBuiltinKeyCategories) {
    if (info.category == c) return info.id;
  }
  return "";
}

/**
 * @brief BuiltinKeyCategoryIdOf() as a QString, for the tab and list APIs.
 */
auto GF_SHELL_EXPORT BuiltinKeyCategoryId(BuiltinKeyCategory category)
    -> QString;

/**
 * @brief The built-in key category @p id names, if it names one.
 */
auto GF_SHELL_EXPORT BuiltinKeyCategoryOf(const QString& id)
    -> std::optional<BuiltinKeyCategory>;

/**
 * @brief What is wrong with the name a user typed for a key category.
 */
enum class KeyCategoryNameProblem {
  kNone,      ///< the name is usable
  kEmpty,     ///< the name is blank
  kTooLong,   ///< the name is longer than kMaxKeyCategoryNameLength
  kDuplicate  ///< another category already has this name
};

constexpr int kMaxKeyCategoryNameLength = 64;
constexpr int kKeyCategoryPresetColorCount = 20;

/**
 * @brief A colour offered as a swatch when creating or editing a category.
 */
struct KeyCategoryPresetColor {
  QColor color;
  QString name;  ///< translated, for tooltips and screen readers
};

/**
 * @brief Check the name a user typed for a key category.
 *
 * Leading and trailing spaces are ignored, and names are compared without
 * regard to case.
 *
 * @param name the typed name
 * @param taken the names of the other categories (not the one being edited)
 * @return the first problem found, or kNone
 */
auto GF_SHELL_EXPORT ValidateKeyCategoryName(const QString& name,
                                             const QStringList& taken)
    -> KeyCategoryNameProblem;

/**
 * @brief The message to show for a name problem.
 *
 * @param problem as returned by ValidateKeyCategoryName()
 * @return a translated message, or an empty string for kNone
 */
auto GF_SHELL_EXPORT
DescribeKeyCategoryNameProblem(KeyCategoryNameProblem problem) -> QString;

/**
 * @brief The swatches offered for a category, in display order.
 */
auto GF_SHELL_EXPORT KeyCategoryPresetColors()
    -> std::array<KeyCategoryPresetColor, kKeyCategoryPresetColorCount>;

/**
 * @brief The colour to preselect for a new category.
 *
 * The first preset that no existing category (built-in tabs included) uses or
 * comes close to, so a new category stands apart in the rail; once all are
 * taken, the presets are cycled.
 *
 * @param used the colours of the existing categories
 */
auto GF_SHELL_EXPORT SuggestKeyCategoryColor(const QList<QColor>& used)
    -> QColor;

/**
 * @brief The colour of a category that has none of its own, derived from its
 * id: the same on every launch and every machine.
 */
auto GF_SHELL_EXPORT KeyCategoryFallbackColor(const QString& id) -> QColor;

/**
 * @brief The colour a category is shown in when none was chosen for it: the
 * built-in tabs' own ("revoked" is red, "has_private_key" rose), else
 * KeyCategoryFallbackColor(). The desktop's tabs and the phone's list share it.
 */
auto GF_SHELL_EXPORT KeyCategoryDefaultColor(const QString& id) -> QColor;

/// Whether @p id names a user-defined category (kCustomKeyCategoryIdPrefix).
auto GF_SHELL_EXPORT IsCustomCategoryId(const QString& id) -> bool;

/**
 * @brief Order the ids that are actually present to match @p saved, appending
 * any present id that is not in @p saved at the end (in its current order).
 * The desktop's tabs and the phone's list keep the same order with it.
 */
auto GF_SHELL_EXPORT OrderIdsBy(const QStringList& present,
                                const QStringList& saved) -> QStringList;

}  // namespace GpgFrontend
