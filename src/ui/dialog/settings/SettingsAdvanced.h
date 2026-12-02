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

class QCheckBox;
class QComboBox;
class QSpinBox;
class QLabel;
class QPushButton;

namespace GpgFrontend::UI {

/**
 * @brief Settings tab for the startup-time security and diagnostic knobs.
 *
 * These four settings are read once during startup, before the UI exists, so
 * every change here needs a restart to take effect — hence one tab rather than
 * four widgets scattered across the other pages.
 *
 * The profile's deployment overrides (the `deployment` object in its
 * profile.json, which replaced ENV.ini) win: any key they pin is shown here
 * read-only, because accepting an edit that reverts on the next start would be
 * worse than refusing it.
 */
class AdvancedTab : public QWidget {
  Q_OBJECT

 public:
  explicit AdvancedTab(QWidget* parent = nullptr);

  /// Load current values from the global settings into the controls.
  void SetSettings();

  /// Persist the controls' values back to the global settings.
  void ApplySettings();

 signals:

  /**
   * @brief Emitted when a changed value only takes effect on the next start.
   *
   * A deep restart relaunches the process, which is what re-runs the ENV/user
   * settings resolution these knobs come from.
   */
  void SignalDeepRestartNeeded();

 private:
  /**
   * @brief Disable a control pinned by a deployment override and explain why.
   *
   * @param widget control to lock
   * @param user_key settings key to test against GFEnvLockedKeys
   * @return true when the key is pinned by a deployment override
   */
  auto lock_if_pinned(QWidget* widget, const QString& user_key) -> bool;

  /**
   * @brief Re-seal the key file for the newly chosen protection.
   *
   * Runs before the setting is stored, so a failed transition never leaves the
   * recorded protection disagreeing with the file on disk — which would be a
   * refusal to launch on the next start. The PIN is asked for here rather than
   * at that next start, where a wrong answer would be indistinguishable from a
   * corrupted key file.
   *
   * @return true when the file now matches the combo, or nothing had to change
   */
  auto apply_app_key_protection() -> bool;

  /// @brief Enable the protection controls for this profile's shape: none at
  /// all for a profile file or a temporary profile, no keychain for one that
  /// travels or where no credential store is available.
  void configure_protection_items();

  /// @brief Show the level-3-without-protection advice when it applies.
  void refresh_protection_advice();

  /// @brief Prompt for a new PIN and re-seal the key under it.
  void change_pin();

  QComboBox* secure_level_combo_{};    ///< memory-hardening level
  QComboBox* protection_combo_{};      ///< at-rest protection of the app key
  QPushButton* change_pin_button_{};   ///< rotate the PIN, when one is set
  QLabel* protection_advice_label_{};  ///< level-3-without-protection hint
  QComboBox* log_level_combo_{};       ///< minimum severity that gets logged
  QSpinBox* ring_capacity_spin_{};     ///< in-memory log ring buffer entries
  QLabel* env_notice_label_{};   ///< shown only when an override pins a key
  QStringList env_locked_keys_;  ///< keys the deployment overrides pin

  /// What SetSettings() put in the controls, to store only what moved.
  int shown_secure_level_ = 0;
  int shown_log_level_ = 0;
  int shown_ring_capacity_ = 0;
};

}  // namespace GpgFrontend::UI
