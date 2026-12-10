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

#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend::UI {

struct AppearanceSO {
  /// The SettingsObject it is kept in.
  static constexpr auto kName = "general_settings_state";

  /// What the Appearance page offers. A stored value outside these is read as
  /// the default, so nothing that uses one has to check it again.
  static constexpr int kMinFontSize = 9;
  static constexpr int kMaxFontSize = 18;
  static constexpr int kMinTabSize = 1;
  static constexpr int kMaxTabSize = 16;
  static constexpr int kMinIconSize = 12;
  static constexpr int kMaxIconSize = 64;

  QString text_editor_font_family;
  int text_editor_tab_size = 4;
  QString info_board_font_family;
  int text_editor_font_size = 12;
  int info_board_font_size = 12;
  int tool_bar_icon_width = 24;
  int tool_bar_icon_height = 24;
  Qt::ToolButtonStyle tool_bar_button_style = Qt::ToolButtonTextUnderIcon;
  int tool_bar_crypto_operas_type = GpgOperation::kENCRYPT |
                                    GpgOperation::kDECRYPT |
                                    GpgOperation::kSIGN | GpgOperation::kVERIFY;
  /// Per family, the operation its toolbar button runs on a click.
  int tool_bar_crypto_default_operas =
      GpgOperation::kENCRYPT | GpgOperation::kDECRYPT;

  explicit AppearanceSO(const QJsonObject& j) {
    if (const auto v = j["text_editor_font_family"]; v.isString()) {
      text_editor_font_family = v.toString();
    }
    // A number from the profile, kept only when it is in [low, high].
    const auto read = [&j](const char* key, int& field, int low, int high) {
      if (const auto v = j[key]; v.isDouble()) {
        const auto n = v.toInt(low - 1);
        if (n >= low && n <= high) field = n;
      }
    };
    read("text_editor_font_size", text_editor_font_size, kMinFontSize,
         kMaxFontSize);
    read("text_editor_tab_size", text_editor_tab_size, kMinTabSize,
         kMaxTabSize);
    if (const auto v = j["info_board_font_family"]; v.isString()) {
      info_board_font_family = v.toString();
    }
    read("info_board_font_size", info_board_font_size, kMinFontSize,
         kMaxFontSize);
    read("tool_bar_icon_width", tool_bar_icon_width, kMinIconSize,
         kMaxIconSize);
    read("tool_bar_icon_height", tool_bar_icon_height, kMinIconSize,
         kMaxIconSize);
    auto style = static_cast<int>(tool_bar_button_style);
    read("tool_bar_button_style", style, Qt::ToolButtonIconOnly,
         Qt::ToolButtonFollowStyle);
    tool_bar_button_style = static_cast<Qt::ToolButtonStyle>(style);
    if (const auto v = j["tool_bar_crypto_operas_type"]; v.isDouble()) {
      tool_bar_crypto_operas_type = static_cast<int>(v.toInt());
    }
    if (const auto v = j["tool_bar_crypto_default_operas"]; v.isDouble()) {
      tool_bar_crypto_default_operas = static_cast<int>(v.toInt());
    }
  }

  [[nodiscard]] auto ToJson() const -> QJsonObject {
    QJsonObject j;
    j["text_editor_font_family"] = text_editor_font_family;
    j["text_editor_font_size"] = text_editor_font_size;
    j["text_editor_tab_size"] = text_editor_tab_size;
    j["info_board_font_family"] = info_board_font_family;
    j["info_board_font_size"] = info_board_font_size;
    j["tool_bar_icon_width"] = tool_bar_icon_width;
    j["tool_bar_icon_height"] = tool_bar_icon_height;
    j["tool_bar_button_style"] = tool_bar_button_style;
    j["tool_bar_crypto_operas_type"] = tool_bar_crypto_operas_type;
    j["tool_bar_crypto_default_operas"] = tool_bar_crypto_default_operas;
    return j;
  }
};

}  // namespace GpgFrontend::UI