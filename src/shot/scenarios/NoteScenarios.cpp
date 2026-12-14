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

#include <QAction>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QTemporaryDir>
#include <QToolButton>

#include "shot/ScreenshotEnv.h"
#include "shot/ScreenshotScenario.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"
#include "ui/widgets/StatusDockPresenter.h"
#include "ui/widgets/TextEdit.h"

namespace GpgFrontend::Screenshot {

namespace {

using UI::MainWindow;

/// The notes module's view of a note tab: not exported, reached by class.
constexpr auto kNoteViewClass = "gf::notes::NotePageView";
/// Where the view mounts the editor page.
constexpr auto kEditorSlot = "note_editor_slot";
/// The note, encrypted to Alice (scripts/shot/gen_note_fixtures.sh).
constexpr auto kNoteFixture = "release-plan.textpack.gpg";
/// How long the editor page gets to draw the note once it has loaded.
constexpr int kPageDrawMs = 1500;
/// Whether the note editor is a page Qt draws (QtWebEngine), which a
/// capture sees. macOS and Windows show it in their own web view, a native
/// window of its own that a capture of the Qt window leaves blank.
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
constexpr bool kEditorCapturable = false;
#else
constexpr bool kEditorCapturable = true;
#endif

/**
 * @brief The main window with the encrypted note open in a tab of its own,
 *        not yet decrypted.
 * @return the window and the note's view, or nulls after the failure
 */
auto OpenNote(ScenarioContext& ctx) -> std::pair<MainWindow*, QWidget*> {
  // A copy, modified a few days before the clock: the note shows when it
  // was, which for the fixture itself is whenever it was checked out.
  static QTemporaryDir copies;
  const auto fixture = ctx.FixturePath(QString::fromLatin1(kNoteFixture));
  const auto path = copies.filePath(QString::fromLatin1(kNoteFixture));
  QFile copy(path);
  if (!copies.isValid() || !QFile::copy(fixture, path) ||
      !copy.open(QIODevice::ReadWrite) ||
      !copy.setFileTime(ctx.GetOptions().clock.addDays(-3),
                        QFileDevice::FileModificationTime)) {
    ctx.Fail(kEXIT_USAGE, u"fixture-missing"_s, fixture);
    return {};
  }
  copy.close();
  auto* window =
      OpenMainWindow(ctx, ctx.GetSize(), u"note.txt"_s, LetterText());
  auto* edit = window != nullptr ? window->findChild<UI::TextEdit*>() : nullptr;
  if (edit == nullptr) return {};

  QWidget* view = nullptr;
  if (!ctx.WaitUntil([&]() { edit->SlotOpenFile(path); },
                     [&]() {
                       for (auto* w : window->findChildren<QWidget*>()) {
                         if (w->isVisible() && w->inherits(kNoteViewClass))
                           view = w;
                       }
                       return view != nullptr;
                     },
                     {}, u"note-view-shown"_s)) {
    return {};
  }
  return {window, view};
}

/**
 * @brief The encrypted note before Decrypt: who it is encrypted for, and how
 *        to open it.
 */
auto NoteLockedScenario(ScenarioContext& ctx) -> bool {
  auto [window, view] = OpenNote(ctx);
  if (view == nullptr) return false;
  ctx.SetTarget(window, CaptureMode::kWINDOW);
  return SettleActive(ctx, window, u"note-locked-settled"_s);
}

/**
 * @brief The note decrypted with Alice's key and open in the note editor.
 */
auto NoteEditorScenario(ScenarioContext& ctx) -> bool {
  auto [window, view] = OpenNote(ctx);
  if (view == nullptr) return false;
  auto* decrypt = window->findChild<QAction*>(u"decrypt"_s);
  auto* slot = view->findChild<QWidget*>(QString::fromLatin1(kEditorSlot));
  if (decrypt == nullptr || slot == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"note-decrypt-missing"_s);
    return false;
  }
  if (!ctx.WaitUntil(
          {}, [&]() { return decrypt->isEnabled(); }, {},
          u"note-decrypt-enabled"_s)) {
    return false;
  }

  // Decrypt opens the note into the editor page, which loads on its own.
  QWidget* page = nullptr;
  if (!ctx.WaitUntil([&]() { decrypt->trigger(); },
                     [&]() {
                       if (page == nullptr) {
                         for (auto* w : slot->findChildren<QWidget*>()) {
                           if (w->inherits("QWebEngineView")) page = w;
                         }
                       }
                       return page != nullptr && slot->isVisible();
                     },
                     {}, u"note-editor-shown"_s,
                     [&]() {
                       // Without QtWebEngine the view says so instead.
                       QStringList said;
                       for (auto* l : view->findChildren<QLabel*>()) {
                         if (l->isVisible()) said << l->text();
                       }
                       return said.join(u" | "_s);
                     })) {
    return false;
  }

  // Decrypted, the note is plain text again until it is encrypted: to the
  // keys checked in the Key ToolBox, Alice's here, by the Host's Encrypt.
  auto* encrypt = window->findChild<QAction*>(u"encrypt"_s);
  if (encrypt == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"note-encrypt-missing"_s);
    return false;
  }
  const auto encrypted = [&]() {
    for (auto* button : view->findChildren<QToolButton*>()) {
      if (button->isVisible() &&
          button->toolTip().startsWith(u"<qt>Encrypted<br>"_s)) {
        return true;
      }
    }
    return false;
  };
  if (!CheckKeyRow(ctx, KeyTable(window), kAliceEmail) ||
      !ctx.WaitUntil(
          {}, [&]() { return encrypt->isEnabled(); }, {},
          u"note-encrypt-enabled"_s) ||
      !ctx.WaitUntil([&]() { encrypt->trigger(); }, encrypted, {},
                     u"note-encrypted"_s,
                     [&]() {
                       // What the header and the save state say instead.
                       QStringList said;
                       for (auto* b : view->findChildren<QToolButton*>()) {
                         if (b->isVisible()) said << b->toolTip().left(60);
                       }
                       for (auto* l : view->findChildren<QLabel*>()) {
                         if (l->isVisible()) said << l->text();
                       }
                       return said.join(u" | "_s);
                     })) {
    return false;
  }

  // The operation's report expands the Status Panel; the note is the subject.
  auto* panel = window->findChild<UI::StatusDockPresenter*>();
  if (panel == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"status-panel-missing"_s);
    return false;
  }
  if (!ctx.WaitUntil([&]() { panel->Collapse(); },
                     [&]() {
                       return panel->Presentation() ==
                                  UI::StatusDockPresentation::kCollapsed &&
                              !panel->IsTransitioning();
                     },
                     {}, u"status-panel-collapsed"_s)) {
    return false;
  }

  ctx.SetTarget(window, CaptureMode::kWINDOW);
  // The page draws the note after its own load, which nothing outside it
  // sees: give it a moment, then wait for the frame to settle.
  QElapsedTimer drawn;
  drawn.start();
  return ctx.WaitSettled(
      window,
      [&]() {
        if (!window->isActiveWindow()) window->activateWindow();
        return window->isActiveWindow() && drawn.elapsed() >= kPageDrawMs;
      },
      u"note-editor-settled"_s);
}

}  // namespace

void RegisterNoteScenarios(QList<Scenario>& scenarios) {
  const QString main_window = u"GpgFrontend::UI::MainWindow"_s;
  const QString waiting = u"GpgFrontend::UI::WaitingDialog"_s;

  scenarios.append({u"note-locked"_s,
                    kMainWindowSize,
                    CaptureMode::kWINDOW,
                    {main_window},
                    false,
                    true,
                    NoteLockedScenario});
  scenarios.append({u"note-editor"_s,
                    kMainWindowSize,
                    CaptureMode::kWINDOW,
                    {main_window, waiting},
                    false,
                    kEditorCapturable,
                    NoteEditorScenario});
}

}  // namespace GpgFrontend::Screenshot
