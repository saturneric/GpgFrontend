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

#include "core/model/GFBuffer.h"
#include "ui/dialog/SecretPrompt.h"
#include "ui/widgets/SecretEntryState.h"

class QCheckBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;

namespace GpgFrontend::UI {

/**
 * @brief The fields a secret is typed into, and everything that belongs beside
 * them.
 *
 * Extracted from AppKeyPinDialog so the export dialog can hold exactly the same
 * cluster inside a group box. Composition rather than a shared base class,
 * because the two dialogs that need this do not share one: AppKeyPinDialog is a
 * QDialog and ProfileExportDialog is a GeneralDialog. A widget is the only seam
 * that fits both, which also makes that divergence stop mattering.
 *
 * What it carries: the fields, a reveal toggle that flips all of them at once,
 * a strength meter, an optional generator, and a message row whose height is
 * reserved so that showing an error never moves anything else on screen.
 */
class GF_UI_EXPORT SecretEntryPanel : public QWidget {
  Q_OBJECT

 public:
  /**
   * @brief Which fields exist, and what everything is called.
   *
   * Structure and wording arrive together because the panel needs both and
   * neither is derivable from the other: whether a confirmation field exists is
   * a decision, and what to call the secret in it is a different one.
   */
  struct Config {
    bool ask_current = false;  ///< a field for a secret that already exists
    bool ask_new = true;       ///< a new secret, its confirmation, and strength

    /// Offer to invent a secret. Only worth showing where the secret is going
    /// to be written down rather than remembered — which is a profile file's
    /// passphrase, and not the PIN typed at every startup.
    bool offer_generation = false;

    /// Name a short or mismatched secret only once its field is committed --
    /// left for another field, or Return -- and keep the strength row quiet
    /// while nothing is typed. The reveal toggle and the generator stop taking
    /// focus, so using them never commits a field half way through. Off by
    /// default: every prompt that predates the export wizard keeps reporting
    /// as the user types.
    bool defer_validation = false;

    /// Fields at the platform's own height, tighter spacing, and every control
    /// aligned under the fields, for a panel that shares its page with other
    /// content. Off by default: a prompt that is nothing but the secret keeps
    /// its larger fields and its own layout.
    bool compact = false;

    SecretPromptTexts texts;
  };

  /**
   * @brief Build the panel.
   *
   * @param config which fields to show and what to call them
   * @param parent parent widget
   */
  explicit SecretEntryPanel(Config config, QWidget* parent = nullptr);

  /// @brief Wipe the fields on the way out; see Clear().
  ~SecretEntryPanel() override;

  /**
   * @brief The secret the user chose or entered.
   *
   * @return the new secret, or the existing one when no new secret is asked for
   */
  [[nodiscard]] auto Secret() const -> GFBuffer;

  /**
   * @brief The existing secret, where one was asked for.
   *
   * @return the current secret, or an empty buffer
   */
  [[nodiscard]] auto CurrentSecret() const -> GFBuffer;

  /**
   * @brief Whether what has been typed satisfies the configuration.
   *
   * @return true when it can be accepted
   */
  [[nodiscard]] auto Acceptable() const -> bool;

  /**
   * @brief Show why the previous attempt failed, for a retry loop.
   *
   * @param text message to display, or empty to fall back to the idle hint
   */
  void SetErrorText(const QString& text);

  /**
   * @brief Wipe every field.
   *
   * See ScrubField() for what that achieves and what it cannot. That is also
   * why Secret() hands the value straight into a GFBuffer, which is secure
   * storage and can actually be zeroed.
   */
  void Clear();

  /**
   * @brief Empty @p edit and zero the text it held, where it lay.
   *
   * The field is made to let go of its buffer first (setText(), which also
   * drops its undo history), so the copy taken here is the last share of it
   * and is overwritten in place. Honest about the limits: Qt's input
   * machinery (an input method, a drag) may have made copies of its own,
   * which nothing here can reach. Silent: no signal of @p edit is emitted.
   *
   * @return true when the text was overwritten in place, false when another
   *         share of it remained somewhere (it is still released)
   */
  static auto ScrubField(QLineEdit* edit) -> bool;

  /**
   * @brief Grade @p text on a strength bar and the label beside it.
   *
   * Every passphrase prompt paints its meter through this, so they grade and
   * colour alike: the shell's score, the bar's chunk in its colour, and the
   * label through its palette rather than a style sheet, which would fight
   * the theme's own.
   *
   * @param quiet leave both empty while nothing is typed, instead of a red
   *        "Very weak" before the user has begun
   */
  static void ShowStrength(QProgressBar* bar, QLabel* label,
                           const QString& text, bool quiet);

  /// @brief Put the caret in the first field the user has to fill.
  void FocusFirstField();

 protected:
  /// @brief Commit a field when focus leaves it for somewhere that counts.
  auto eventFilter(QObject* watched, QEvent* event) -> bool override;

 signals:
  /// @brief Something was typed. Carries no secret, by design: a signal
  /// argument is copied to every connection, and none of them needs the value.
  void SignalStateChanged();

 private:
  /// @brief Wipe every field without announcing it.
  ///
  /// Split out of Clear() because the destructor needs the wipe and must not
  /// have the announcement; see the comment there.
  void scrub();

  /// @brief Build one password field, sized and cleared like all the others.
  auto make_field() -> QLineEdit*;

  /// @brief The prompt layout: fields, then controls, strength and message as
  /// full-width rows.
  void lay_out_standard();

  /// @brief Config::compact: everything but the labels in the field column,
  /// with the strength right under the field it grades.
  void lay_out_compact();

  /// @brief Update the strength bar from the new-secret field.
  void refresh_strength();

  /// @brief Restore the idle guidance: the configured hint, dimmed, so the
  /// reserved space reads as advice rather than an empty gap and never as an
  /// alarm.
  void show_default_hint();

  /// @brief Re-read the fields, re-render the message row, and announce it.
  void refresh();

  /// @brief Fill both fields with a secret nobody has to invent.
  void generate();

  /// @brief Hook up Config::defer_validation: which controls may take focus,
  /// and what commits a field.
  void wire_deferred_validation();

  Config config_;

  QLineEdit* current_edit_{};
  QLineEdit* new_edit_{};
  QLineEdit* confirm_edit_{};
  QCheckBox* reveal_box_{};
  QPushButton* generate_button_{};
  QProgressBar* strength_bar_{};
  QLabel* strength_label_{};
  QLabel* message_label_{};

  SecretEntryState state_;

  bool secret_committed_ = false;   ///< see Config::defer_validation
  bool confirm_committed_ = false;  ///< see Config::defer_validation
};

}  // namespace GpgFrontend::UI
