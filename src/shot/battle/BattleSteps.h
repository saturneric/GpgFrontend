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

#include <QMessageBox>
#include <QString>
#include <QTableView>
#include <functional>
#include <optional>

#include "shot/battle/BattleScenario.h"

namespace GpgFrontend::UI {
class MainWindow;
}  // namespace GpgFrontend::UI

/**
 * @file BattleSteps.h
 * @brief The steps battle scenarios are written in, on top of the
 *        screenshot scenarios' helpers.
 */

namespace GpgFrontend::Screenshot {

/// The environment variable naming the file the scripted pinentry answers
/// from (scripts/battle/pinentry.py). No file: it cancels.
inline constexpr auto kBattlePinentryAnswerEnv = "GF_BATTLE_PINENTRY_ANSWER";

/// What the InfoBoard says of an operation: kINFO_ERROR_OK and so on.
using BattleStatus = int;

/**
 * @brief The main window with a text tab holding @p text, on the engine's
 *        database.
 */
auto OpenBattleWindow(BattleContext& ctx, const QString& text)
    -> UI::MainWindow*;

/**
 * @brief Switch the key list under @p root to the database @p name and wait
 *        for @p email to be listed in @p table.
 */
auto SwitchDatabaseIn(BattleContext& ctx, QWidget* root, QTableView* table,
                      const QString& name, const QString& email) -> bool;

/**
 * @brief Open Key Management on the engine's database and wait for
 *        @p listed_email to be listed there.
 * @return its "All" table, or null after recording the failure
 */
auto OpenKeyMgmtTable(BattleContext& ctx, UI::MainWindow* window,
                      const QString& listed_email) -> QTableView*;

/**
 * @brief Answer the next file dialog titled @p title with @p path, typed as
 *        a person would: a save dialog, an open dialog or a folder dialog.
 */
void ExpectFileDialog(BattleContext& ctx, const QString& label,
                      const QString& title, const QString& path);

/**
 * @brief Tick @p email's row in the main window's key list, and only it.
 */
auto CheckOnly(BattleContext& ctx, UI::MainWindow* window, const QString& email)
    -> bool;

/// The current text tab's text; empty when there is none.
auto EditorText(UI::MainWindow* window) -> QString;

void SetEditorText(UI::MainWindow* window, const QString& text);

/**
 * @brief Run @p slot and wait for the InfoBoard to post its result.
 *
 * @return the status it posted, or nothing on a timeout
 */
auto RunTextOperation(BattleContext& ctx, UI::MainWindow* window,
                      void (UI::MainWindow::*slot)(), const QString& label)
    -> std::optional<BattleStatus>;

/**
 * @brief Run @p action, an operation on files or text, and wait for the
 *        InfoBoard to post its result.
 */
auto RunOperation(BattleContext& ctx, UI::MainWindow* window,
                  const std::function<void()>& action, const QString& label)
    -> std::optional<BattleStatus>;

/**
 * @brief Expect a message box whose title or text matches @p pattern and
 *        press @p button in it.
 */
void ExpectMessageBox(BattleContext& ctx, const QString& label,
                      const QString& pattern,
                      QMessageBox::StandardButton button, int times = 1);

/**
 * @brief Expect the application's passphrase prompt and answer it with
 *        @p passphrase (every password field of it), @p times times.
 */
void ExpectPassphraseDialog(BattleContext& ctx, const QString& label,
                            const QString& passphrase, int times = 1);

/**
 * @brief Expect the signing key picker and pick @p email's key in it.
 */
void ExpectSigningKeyPicker(BattleContext& ctx, const QString& email);

/// An answer of AnswerPassphrases() that cancels its prompt.
inline constexpr auto kCancelPassphrase = "!cancel";

/**
 * @brief Answer the next passphrase prompts, in order, with @p answers;
 *        kCancelPassphrase cancels its prompt.
 *
 * GnuPG asks through its agent's pinentry, the scripted one, which takes one
 * answer per prompt and cancels once none is left. rPGP asks through the
 * application's prompt: each answer is an expectation, which must be met.
 */
void AnswerPassphrases(BattleContext& ctx, const QString& label,
                       const QStringList& answers);

/**
 * @brief The passphrase the next new key gets: through the scripted
 *        pinentry on GnuPG, the application's prompt on rPGP.
 */
void AnswerNewKeyPassphrase(BattleContext& ctx, const QString& passphrase);

/// How often the scripted pinentry was asked so far, and how often it gave
/// a passphrase rather than cancel.
struct PinentryLog {
  int asked = 0;
  int answered = 0;
};
auto ReadPinentryLog() -> PinentryLog;

/// A file of the run's fixtures, by its path below the fixtures folder.
auto ReadFixture(BattleContext& ctx, const QString& name) -> QByteArray;

/**
 * @brief A folder of the run's own for the files a scenario works on, kept
 *        with the run's output. Empty after recording the failure.
 */
auto BattleFilesDir(BattleContext& ctx) -> QString;

/**
 * @brief Write @p data to @p name in BattleFilesDir().
 * @return its path, or empty after recording the failure
 */
auto WriteBattleFile(BattleContext& ctx, const QString& name,
                     const QByteArray& data) -> QString;

/// The bytes of @p path; empty when it cannot be read.
auto ReadBattleFile(const QString& path) -> QByteArray;

/**
 * @brief Import @p data into the database the main window shows, through
 *        the Host command a module would use, and wait for its import report
 * and close it.
 */
auto ImportKeyData(BattleContext& ctx, const QByteArray& data) -> bool;

/**
 * @brief Wait until @p email is listed in @p table, or no longer is.
 */
auto WaitKeyListed(BattleContext& ctx, QTableView* table, const QString& email,
                   bool listed, const QString& label) -> bool;

}  // namespace GpgFrontend::Screenshot
