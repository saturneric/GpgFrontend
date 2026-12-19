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

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAction>
#include <QComboBox>
#include <QLineEdit>
#include <QMessageBox>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <QTableView>
#include <QWidget>
#include <cstdint>
#include <functional>

#include "shot/battle/BattleScenario.h"

/**
 * @file Ui.h
 * @brief The atoms battle scenarios are built from: find a widget, act on
 *        it, answer a window, observe what changed.
 *
 * Failure is sticky. Every atom does nothing and returns false (or null)
 * once the run has failed, and an atom that cannot do its part records why:
 * a scenario can be written as a list of statements that ends in Ok().
 */

namespace GpgFrontend::Screenshot::Prim {

/// Whether the run has not failed yet.
auto Live(const BattleContext& ctx) -> bool;

/// The run's result so far: true while nothing has failed.
auto Ok(const BattleContext& ctx) -> bool;

/**
 * @brief How to find a widget or an action.
 */
struct By {
  enum class Kind : std::uint8_t { kNAME, kTEXT, kPLACEHOLDER, kCLASS };
  Kind kind;
  QString value;

  static auto Name(const QString& name) -> By { return {Kind::kNAME, name}; }
  /// Its text without mnemonics, or "..." at the end.
  static auto Text(const QString& text) -> By { return {Kind::kTEXT, text}; }
  static auto Placeholder(const QString& text) -> By {
    return {Kind::kPLACEHOLDER, text};
  }
  /// QObject::inherits(), for widgets gf_ui does not export.
  static auto Class(const QString& name) -> By { return {Kind::kCLASS, name}; }

  /// Whether @p object is the one this finds.
  [[nodiscard]] auto Matches(const QObject* object) const -> bool;
  [[nodiscard]] auto Describe() const -> QString;
};

/**
 * @brief The first child of @p root of type @p T that @p by finds, or null.
 */
template <typename T>
auto Find(QWidget* root, const By& by) -> T* {
  if (root == nullptr) return nullptr;
  for (auto* child : root->findChildren<T*>()) {
    if (by.Matches(child)) return child;
  }
  return nullptr;
}

/**
 * @brief Find<T>, waiting until it is there; records the failure when it
 *        never is.
 */
template <typename T>
auto Await(BattleContext& ctx, QWidget* root, const By& by,
           const QString& label) -> T* {
  if (!Live(ctx) || root == nullptr) return nullptr;
  T* found = nullptr;
  ctx.WaitUntil(
      {},
      [&]() {
        found = Find<T>(root, by);
        return found != nullptr;
      },
      {}, label, [&]() { return by.Describe(); });
  return found;
}

/**
 * @brief Wait until @p predicate holds.
 *
 * @param describe what is there instead, for the failure
 */
auto WaitFor(BattleContext& ctx, const std::function<bool()>& predicate,
             const QString& label,
             const std::function<QString()>& describe = {}) -> bool;

/// How long Within() gives a widget to catch up with what it follows.
inline constexpr int kSettleMs = 2000;

/**
 * @brief Let events run for up to @p ms until @p predicate holds; whether it
 *        did. Records nothing: the step after it says what was missing.
 */
auto Within(BattleContext& ctx, int ms, const std::function<bool()>& predicate)
    -> bool;

/// Record a check, unless the run has already failed.
auto Expect(BattleContext& ctx, bool ok, const QString& label,
            const QString& detail = {}) -> bool;

// --- Acting ----------------------------------------------------------------

/// Click @p button, which must be there and enabled.
auto Click(BattleContext& ctx, QAbstractButton* button, const QString& label)
    -> bool;

/// Click the button of @p root that @p by finds.
auto Click(BattleContext& ctx, QWidget* root, const By& by,
           const QString& label) -> bool;

/// Trigger @p action, which must be there and enabled.
auto Trigger(BattleContext& ctx, QAction* action, const QString& label) -> bool;

/// Replace the text of @p edit, as typing it would.
auto Type(BattleContext& ctx, QLineEdit* edit, const QString& text,
          const QString& label) -> bool;

/// Pick the entry of @p combo whose text or data is @p entry.
auto Choose(BattleContext& ctx, QComboBox* combo, const QString& entry,
            const QString& label) -> bool;

/// Tick or untick the button @p box (a check box or radio button).
auto Tick(BattleContext& ctx, QAbstractButton* box, bool on,
          const QString& label) -> bool;

/**
 * @brief The menu bar entry of @p window at @p path, such as
 *        {"Keys", "Import Key", "Editor"}; null after recording why.
 */
auto MenuEntry(BattleContext& ctx, QWidget* window, const QStringList& path)
    -> QAction*;

/// Trigger the menu bar entry of @p window at @p path.
auto Menu(BattleContext& ctx, QWidget* window, const QStringList& path) -> bool;

/**
 * @brief The entry at @p path in @p menu or below it; null after recording
 *        why.
 */
auto MenuEntryIn(BattleContext& ctx, const QList<QAction*>& actions,
                 const QStringList& path, const QString& where) -> QAction*;

/// The page of @p dialog's tab widget that inherits @p tab_class, shown.
auto Tab(BattleContext& ctx, QWidget* dialog, const char* tab_class)
    -> QWidget*;

/**
 * @brief Run @p act and wait for a top-level window of @p class_name.
 */
auto Opens(BattleContext& ctx, const std::function<void()>& act,
           const char* class_name, const QString& label) -> QWidget*;

/// Close @p window and wait until it is gone or hidden.
auto Close(BattleContext& ctx, QWidget* window, const QString& label) -> bool;

// --- Answering the windows a step opens
// ---------------------------------------
//
// Each registers an expectation: put it before the step that opens the
// window. The run fails if the window never came.

/// A message box whose text matches @p pattern, answered with @p button.
void OnMessageBox(BattleContext& ctx, const QString& label,
                  const QString& pattern, QMessageBox::StandardButton button,
                  int times = 1);

/**
 * @brief A message box whose text matches @p pattern, answered with the
 *        button whose label is @p button_text.
 */
void OnMessageBoxButton(BattleContext& ctx, const QString& label,
                        const QString& pattern, const QString& button_text);

/**
 * @brief The information box a step ends with, answered with Ok.
 * @return set once it came, and its text
 */
auto OnDone(BattleContext& ctx, const QString& label, const QString& pattern)
    -> QSharedPointer<QString>;

/// Wait for the box @p done was returned for.
auto Came(BattleContext& ctx, const QSharedPointer<QString>& done,
          const QString& label) -> bool;

/**
 * @brief A window of @p class_name whose title or text matches @p pattern
 *        (any when empty), handed to @p fill, which answers it.
 * @return set once it came
 */
auto OnWindow(BattleContext& ctx, const QString& label,
              const QString& class_name,
              const std::function<void(QWidget*)>& fill,
              const QString& pattern = {}) -> QSharedPointer<bool>;

/// A dialog of @p class_name, filled by @p fill and then accepted.
auto OnForm(BattleContext& ctx, const QString& label, const QString& class_name,
            const std::function<void(QWidget*)>& fill) -> QSharedPointer<bool>;

/// A file dialog titled @p title, answered with @p path.
void OnFileDialog(BattleContext& ctx, const QString& label,
                  const QString& title, const QString& path);

/**
 * @brief The passphrase prompts the next step brings, answered in order;
 *        kCancelPassphrase cancels one. Works on either engine.
 */
void OnPassphrases(BattleContext& ctx, const QString& label,
                   const QStringList& answers);

// --- Observing
// ----------------------------------------------------------------

/// The texts of every label below @p root, one per line.
auto LabelsText(QWidget* root) -> QString;

/// The display text of every cell of @p view, one per line.
auto ViewText(QAbstractItemView* view) -> QString;

/// The row of @p view one of whose cells contains @p needle, or -1.
auto RowHolding(QAbstractItemView* view, const QString& needle) -> int;

/// The text of the cell in @p row under the header titled @p header.
auto CellUnder(QTableView* view, int row, const QString& header) -> QString;

/// The text the clipboard holds.
auto Clipboard() -> QString;

/// Whether no window of @p class_name is shown.
auto NoneShown(const char* class_name) -> bool;

}  // namespace GpgFrontend::Screenshot::Prim
