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

#include <QAction>
#include <QDir>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPointer>
#include <QScopeGuard>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>

#ifdef Q_OS_LINUX
#include <signal.h>
#endif

#include "core/function/ArchiveFileOperator.h"
#include "core/function/CacheManager.h"
#include "sdk/GFSDKHostCommands.hpp"
#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/command/CommandRegistry.h"
#include "ui/main_window/MainWindow.h"
#include "ui/widgets/TextEdit.h"

/**
 * @file NoteBattles.cpp
 * @brief The encrypted notes module: a note written, encrypted, saved,
 *        opened again and decrypted, through the toolbar as a person would.
 *
 * The note's tab (m_notes' NotePageView) is not exported: it is found by
 * class name and read through the properties it publishes for this
 * ("noteState", "notePageReady", "noteEdits"), its save-state label and its
 * status button. Text goes into the editor page as typed input; what the page
 * holds is checked in the files Save writes.
 */

namespace GpgFrontend::Screenshot {

namespace {

using UI::MainWindow;

constexpr auto kNoteViewClass = "gf::notes::NotePageView";
constexpr auto kEditorSlot = "note_editor_slot";
constexpr auto kSymmetricPassphrase = "battle-note-1";

/// The note tab the main window shows now, or null.
auto CurrentNote(MainWindow* window) -> QWidget* {
  for (auto* w : window->findChildren<QWidget*>()) {
    if (w->isVisible() && w->inherits(kNoteViewClass)) return w;
  }
  return nullptr;
}

auto NoteState(const QWidget* view) -> QString {
  return view != nullptr ? view->property("noteState").toString() : QString();
}

/// The editor page holds the note: it answers, and typing reaches it.
auto PageReady(const QWidget* view) -> bool {
  return view != nullptr && view->property("notePageReady").toBool();
}

/// What the header says of saving: "Saved 10:41", "Unsaved changes"...
auto SaveText(const QWidget* view) -> QString {
  if (view == nullptr) return {};
  for (auto* l : view->findChildren<QLabel*>()) {
    if (l->property("noteRole").toString() == u"save_state"_s) return l->text();
  }
  return {};
}

/// The status button's tooltip: "<qt>Encrypted<br><br>...".
auto StatusTip(const QWidget* view) -> QString {
  auto* button = view != nullptr
                     ? view->findChild<QToolButton*>(u"note_status"_s)
                     : nullptr;
  return button != nullptr ? button->toolTip() : QString();
}

auto IsEncryptedState(const QWidget* view) -> bool {
  return StatusTip(view).startsWith(u"<qt>Encrypted<br>"_s);
}

/// All of the above, for a failure's detail.
auto Describe(const QWidget* view) -> QString {
  if (view == nullptr) return u"no note tab"_s;
  QStringList said{
      u"state=%1 ready=%2"_s.arg(NoteState(view)).arg(PageReady(view) ? 1 : 0),
      u"save='%1'"_s.arg(SaveText(view)),
      u"status='%1'"_s.arg(StatusTip(view).left(120))};
  for (auto* l : view->findChildren<QLabel*>()) {
    if (l->isVisible() && !l->text().isEmpty()) said << l->text().left(120);
  }
  return said.join(u" | "_s);
}

auto Action(BattleContext& ctx, MainWindow* window, const QString& name)
    -> QAction* {
  auto* action = window->findChild<QAction*>(name);
  if (action == nullptr) ctx.Fail(kEXIT_USAGE, u"action-missing"_s, name);
  return action;
}

/// Wait for @p action to be enabled, then trigger it.
auto Trigger(BattleContext& ctx, MainWindow* window, const QString& name)
    -> bool {
  auto* action = Action(ctx, window, name);
  if (action == nullptr || !ctx.WaitUntil(
                               {}, [action]() { return action->isEnabled(); },
                               {}, name + u"-enabled"_s)) {
    return false;
  }
  ctx.Step(name);
  action->trigger();
  return true;
}

/// Wait until the note tab shown satisfies @p ready; the tab, or null.
auto WaitNote(BattleContext& ctx, MainWindow* window,
              const std::function<void()>& trigger,
              const std::function<bool(QWidget*)>& ready, const QString& label)
    -> QWidget* {
  QWidget* view = nullptr;
  if (!ctx.WaitUntil(
          trigger,
          [&]() {
            view = CurrentNote(window);
            return view != nullptr && ready(view);
          },
          {}, label, [&]() { return Describe(CurrentNote(window)); })) {
    return nullptr;
  }
  return view;
}

auto OpenForEditing(QWidget* view) -> bool {
  return NoteState(view) == u"open"_s && PageReady(view);
}

/// A new note in a tab of its own, its page ready for typing.
auto NewNote(BattleContext& ctx, MainWindow* window) -> QWidget* {
  ctx.Step(u"new-note"_s);
  return WaitNote(
      ctx, window,
      [&]() {
        gf::cmd::EncodeState state;
        const auto args = gf::cmd::EncodeMap(
            gf::cmd::host::DocumentNew::Args{u"note"_s, u"Battle Note"_s},
            state);
        const auto ticket = UI::CommandRegistry::Instance().Invoke(
            u"org.gpgfrontend.document.new"_s, args, state.blobs,
            UI::CommandCaller{{}, 0, u"host"_s}, {},
            [](const gf::cmd::RawResult&) {});
        ctx.Check(ticket.status == GF_CMD_OK, u"note-new-accepted"_s,
                  QString::number(ticket.status));
      },
      OpenForEditing, u"note-new-ready"_s);
}

/// The widget of the editor page that takes keyboard input.
auto PageInput(QWidget* view) -> QWidget* {
  auto* slot = view->findChild<QWidget*>(QString::fromLatin1(kEditorSlot));
  if (slot == nullptr) return nullptr;
  for (auto* w : slot->findChildren<QWidget*>()) {
    if (w->inherits("QWebEngineView")) {
      return w->focusProxy() != nullptr ? w->focusProxy() : w;
    }
  }
  return nullptr;
}

void SendKey(QWidget* target, int key, Qt::KeyboardModifiers modifiers) {
  QKeyEvent press(QEvent::KeyPress, key, modifiers);
  QKeyEvent release(QEvent::KeyRelease, key, modifiers);
  QCoreApplication::sendEvent(target, &press);
  QCoreApplication::sendEvent(target, &release);
}

/**
 * @brief Type @p text at the end of the note, as input committed by the
 *        keyboard, and wait for the note to count it as an edit.
 */
auto TypeAtEnd(BattleContext& ctx, QWidget* view, const QString& text,
               const QString& label) -> bool {
  auto* input = PageInput(view);
  if (!ctx.Check(input != nullptr, label + u"-page-found"_s, Describe(view))) {
    return false;
  }
  ctx.Step(label);
  // The note counts the page's edits; a new note says "Unsaved changes"
  // before any, so the count is what shows the text arrived.
  const auto edits = [view]() {
    return view->property("noteEdits").toULongLong();
  };
  const auto before = edits();
  return ctx.WaitUntil(
      [&]() {
        view->window()->activateWindow();
        input->setFocus(Qt::OtherFocusReason);
        // Into the text, below the toolbar, then to its very end.
        const QPointF at(input->width() / 2.0, input->height() * 0.6);
        QMouseEvent press(QEvent::MouseButtonPress, at, input->mapToGlobal(at),
                          Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease, at,
                            input->mapToGlobal(at), Qt::LeftButton,
                            Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(input, &press);
        QCoreApplication::sendEvent(input, &release);
        SendKey(input, Qt::Key_End, Qt::ControlModifier);
        QInputMethodEvent commit;
        commit.setCommitString(text);
        QCoreApplication::sendEvent(input, &commit);
      },
      [&]() {
        // After a failed save the header keeps saying so.
        const auto said = SaveText(view);
        return edits() > before &&
               (said == u"Unsaved changes"_s || said == u"Not saved"_s);
      },
      {}, label + u"-edited"_s,
      [&]() {
        return u"edits %1 -> %2 "_s.arg(before).arg(edits()) + Describe(view);
      });
}

/// Answer the next save dialog with @p path, typed as a person would.
void ExpectSaveDialog(BattleContext& ctx, const QString& label,
                      const QString& title, const QString& path) {
  ctx.Expect({label, u"QFileDialog"_s,
              QRegularExpression(QRegularExpression::escape(title)),
              [path](QWidget* w) {
                auto* dialog = qobject_cast<QFileDialog*>(w);
                if (dialog == nullptr) return;
                dialog->selectFile(path);
                QMetaObject::invokeMethod(dialog, "accept");
              }});
}

/// Press the button labelled @p button in the next message box that
/// matches @p pattern.
void ExpectBoxButton(BattleContext& ctx, const QString& label,
                     const QString& pattern, const QString& button) {
  ctx.Expect({label, u"QMessageBox"_s, QRegularExpression(pattern),
              [button](QWidget* w) {
                auto* box = qobject_cast<QMessageBox*>(w);
                if (box == nullptr) return;
                for (auto* b : box->buttons()) {
                  if (b->text().remove(u'&') == button) {
                    b->click();
                    return;
                  }
                }
              }});
}

/// Save (or Save As) and wait for the header to say it is saved, at @p path.
auto SaveNote(BattleContext& ctx, MainWindow* window, QWidget* view,
              const QString& path, const QString& label,
              const QString& action = u"save"_s) -> bool {
  QPointer<QWidget> guard(view);
  return Trigger(ctx, window, action) &&
         ctx.WaitUntil(
             {},
             [&]() {
               return guard != nullptr &&
                      SaveText(guard).startsWith(u"Saved "_s) &&
                      QFileInfo::exists(path);
             },
             {}, label + u"-saved"_s, [&]() { return Describe(guard); });
}

/**
 * @brief Save on the note just decrypted, unedited: the file holds it
 *        already, so nothing is asked and nothing written.
 */
auto SaveUnchanged(BattleContext& ctx, MainWindow* window, QWidget* view,
                   const QString& path) -> bool {
  const auto before = ReadBattleFile(path);
  QElapsedTimer waited;
  waited.start();
  return Trigger(ctx, window, u"save"_s) &&
         ctx.WaitUntil(
             {}, [&]() { return waited.elapsed() > 800; }, {},
             u"save-unchanged-settled"_s) &&
         ctx.Check(SaveText(view).isEmpty() && ReadBattleFile(path) == before,
                   u"save-unchanged-writes-nothing"_s, Describe(view));
}

/// The note's encrypted state: the status button says so once Encrypt ran.
auto EncryptNote(BattleContext& ctx, MainWindow* window, QWidget* view,
                 const QString& label) -> bool {
  QPointer<QWidget> guard(view);
  return Trigger(ctx, window, u"encrypt"_s) &&
         ctx.WaitUntil(
             {},
             [&]() {
               return guard != nullptr && IsEncryptedState(guard) &&
                      !SaveText(guard).startsWith(u"Encrypting"_s);
             },
             {}, label + u"-encrypted"_s, [&]() { return Describe(guard); });
}

/// Close the current tab and wait for it to go.
auto CloseNote(BattleContext& ctx, MainWindow* window, QWidget* view,
               const QString& label) -> bool {
  QPointer<QWidget> guard(view);
  return Trigger(ctx, window, u"close_tab"_s) &&
         ctx.WaitUntil(
             {}, [&]() { return guard == nullptr || !guard->isVisible(); }, {},
             label + u"-closed"_s, [&]() { return Describe(guard); });
}

/// Open the note file @p path into a tab, as double-clicking it would.
auto OpenNoteFile(BattleContext& ctx, MainWindow* window, const QString& path,
                  const std::function<bool(QWidget*)>& ready,
                  const QString& label) -> QWidget* {
  auto* edit = window->findChild<UI::TextEdit*>();
  if (!ctx.Check(edit != nullptr, label + u"-text-edit"_s)) return nullptr;
  ctx.Step(label);
  return WaitNote(
      ctx, window, [&]() { edit->SlotOpenFile(path); }, ready, label);
}

/// Decrypt the encrypted note shown, and wait for the editor to hold it.
auto DecryptNote(BattleContext& ctx, MainWindow* window, const QString& label)
    -> QWidget* {
  if (!Trigger(ctx, window, u"decrypt"_s)) return nullptr;
  return WaitNote(ctx, window, {}, OpenForEditing, label + u"-decrypted"_s);
}

/// The body of the plain TextPack at @p path; nullopt when it is not one.
auto PackBody(const QString& path) -> std::optional<QString> {
  const auto zip = ReadBattleFile(path);
  std::optional<QString> body;
  QString why;
  const auto err = ArchiveFileOperator::ReadArchiveMembersSync(
      zip, ArchiveExtractPolicy::Strict(),
      [&](const QString& name, const QByteArray& data) {
        if (name.endsWith(u"/text.markdown"_s) || name == u"text.markdown"_s ||
            name.endsWith(u"/text.md"_s) || name == u"text.md"_s) {
          body = QString::fromUtf8(data);
        }
        return true;
      },
      &why);
  if (err != 0) return std::nullopt;
  return body;
}

auto CheckPackHolds(BattleContext& ctx, const QString& path,
                    const QStringList& words, const QString& label) -> bool {
  const auto body = PackBody(path);
  bool all = body.has_value();
  for (const auto& w : words) all = all && body->contains(w);
  return ctx.Check(all, label,
                   body.has_value() ? body->left(200) : u"not a TextPack"_s);
}

auto IsOpenPgpFile(const QString& path) -> bool {
  const auto data = ReadBattleFile(path);
  // Binary OpenPGP: a packet header (bit 7 set), never a ZIP's "PK".
  return !data.isEmpty() && (static_cast<unsigned char>(data[0]) & 0x80U) != 0;
}

/// Untick every key: Encrypt then asks for a passphrase.
void CheckNone(MainWindow* window) {
  auto* model = KeyTable(window)->model();
  for (int row = 0; row < model->rowCount(); ++row) {
    model->setData(model->index(row, 0), Qt::Unchecked, Qt::CheckStateRole);
  }
}

/**
 * @brief A note encrypted to the own key, saved, closed, opened and
 *        decrypted again, edited, and saved without encryption.
 */
auto NoteRoundTrip(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note round trip"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty() ||
      !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }
  auto* view = NewNote(ctx, window);
  if (view == nullptr ||
      !TypeAtEnd(ctx, view, u"Battle note alpha"_s, u"type-alpha"_s) ||
      !EncryptNote(ctx, window, view, u"encrypt"_s)) {
    return false;
  }

  const auto sealed = dir + u"/round-trip.textpack.gpg"_s;
  ExpectSaveDialog(ctx, u"save-encrypted-dialog"_s, u"Save Encrypted Note"_s,
                   sealed);
  if (!SaveNote(ctx, window, view, sealed, u"save-encrypted"_s) ||
      !ctx.Check(IsOpenPgpFile(sealed), u"saved-file-is-openpgp"_s) ||
      !CloseNote(ctx, window, view, u"close-saved"_s)) {
    return false;
  }

  view = OpenNoteFile(
      ctx, window, sealed,
      [](QWidget* v) { return NoteState(v) == u"encrypted"_s; },
      u"reopen-encrypted"_s);
  if (view == nullptr) return false;
  view = DecryptNote(ctx, window, u"decrypt"_s);
  if (view == nullptr || !SaveUnchanged(ctx, window, view, sealed) ||
      !TypeAtEnd(ctx, view, u" and beta"_s, u"type-beta"_s)) {
    return false;
  }

  // Decrypted, the note is plain text: saving it asks first, then writes
  // a .textpack beside the encrypted file.
  const auto plain = dir + u"/round-trip.textpack"_s;
  ExpectBoxButton(ctx, u"save-unencrypted-asked"_s,
                  u"Save Without Encryption"_s, u"Save Unencrypted"_s);
  ExpectSaveDialog(ctx, u"save-plain-dialog"_s, u"Save Note (Not Encrypted)"_s,
                   plain);
  return SaveNote(ctx, window, view, plain, u"save-plain"_s) &&
         CheckPackHolds(ctx, plain, {u"Battle note alpha"_s, u"and beta"_s},
                        u"plain-pack-holds-both-edits"_s) &&
         ctx.Check(IsOpenPgpFile(sealed), u"encrypted-file-kept"_s);
}

/// Nothing checked: Encrypt takes a passphrase, and Decrypt asks for it.
auto NotePassphrase(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note passphrase"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty()) return false;
  CheckNone(window);
  auto* view = NewNote(ctx, window);
  const auto pass = QString::fromLatin1(kSymmetricPassphrase);
  AnswerPassphrases(ctx, u"note-passphrase-new"_s, {pass});
  if (view == nullptr ||
      !TypeAtEnd(ctx, view, u"Passphrase note"_s, u"type"_s) ||
      !EncryptNote(ctx, window, view, u"encrypt"_s)) {
    return false;
  }
  const auto sealed = dir + u"/passphrase.textpack.gpg"_s;
  ExpectSaveDialog(ctx, u"save-dialog"_s, u"Save Encrypted Note"_s, sealed);
  if (!SaveNote(ctx, window, view, sealed, u"save"_s) ||
      !CloseNote(ctx, window, view, u"close"_s)) {
    return false;
  }
  view = OpenNoteFile(
      ctx, window, sealed,
      [](QWidget* v) { return NoteState(v) == u"encrypted"_s; }, u"reopen"_s);
  AnswerPassphrases(ctx, u"note-passphrase-open"_s, {pass});
  if (view == nullptr) return false;
  view = DecryptNote(ctx, window, u"decrypt"_s);
  if (view == nullptr) return false;
  const auto plain = dir + u"/passphrase.textpack"_s;
  ExpectBoxButton(ctx, u"save-unencrypted-asked"_s,
                  u"Save Without Encryption"_s, u"Save Unencrypted"_s);
  ExpectSaveDialog(ctx, u"save-plain-dialog"_s, u"Save Note (Not Encrypted)"_s,
                   plain);
  return TypeAtEnd(ctx, view, u" again"_s, u"type-again"_s) &&
         SaveNote(ctx, window, view, plain, u"save-plain"_s) &&
         CheckPackHolds(ctx, plain, {u"Passphrase note again"_s},
                        u"plain-pack-holds-text"_s);
}

/// Never encrypted: a plain TextPack, which opens straight into the editor.
auto NotePlain(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note plain"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty()) return false;
  auto* view = NewNote(ctx, window);
  const auto plain = dir + u"/plain.textpack"_s;
  ExpectSaveDialog(ctx, u"save-dialog"_s, u"Save Note (Not Encrypted)"_s,
                   plain);
  if (view == nullptr || !TypeAtEnd(ctx, view, u"Plain note"_s, u"type"_s) ||
      !SaveNote(ctx, window, view, plain, u"save"_s) ||
      !CheckPackHolds(ctx, plain, {u"Plain note"_s}, u"pack-holds-text"_s) ||
      !CloseNote(ctx, window, view, u"close"_s)) {
    return false;
  }
  view = OpenNoteFile(ctx, window, plain, OpenForEditing, u"reopen"_s);
  // Saved again where it is, with no dialog: the file is already a
  // .textpack.
  return view != nullptr &&
         TypeAtEnd(ctx, view, u" edited"_s, u"type-again"_s) &&
         SaveNote(ctx, window, view, plain, u"save-again"_s) &&
         CheckPackHolds(ctx, plain, {u"Plain note edited"_s},
                        u"pack-holds-edit"_s);
}

/// Wait until the window expected as @p label has been answered.
auto WaitAnswered(BattleContext& ctx, const QString& label) -> bool {
  // Listed as "<label> (hits/times)" while it still has to match.
  const auto unmet = label + u" ("_s;
  return ctx.WaitUntil(
      {},
      [&]() {
        const auto left = ctx.UnmetExpectations();
        return std::none_of(left.begin(), left.end(), [&](const QString& e) {
          return e.startsWith(unmet);
        });
      },
      {}, label + u"-answered"_s);
}

/// Save, refused by the disk: the header says so and a box says why.
auto SaveRefused(BattleContext& ctx, MainWindow* window, QWidget* view,
                 const QString& label, const QString& action = u"save"_s)
    -> bool {
  ExpectMessageBox(ctx, label + u"-told"_s, u"was not saved"_s,
                   QMessageBox::Ok);
  return Trigger(ctx, window, action) &&
         ctx.WaitUntil(
             {}, [&]() { return SaveText(view) == u"Not saved"_s; }, {},
             label + u"-not-saved"_s, [&]() { return Describe(view); }) &&
         WaitAnswered(ctx, label + u"-told"_s);
}

/// Whether this process can still make files in a folder made read-only.
auto IgnoresFolderPermissions(const QString& dir) -> bool {
  QFile probe(dir + u"/probe"_s);
  if (!probe.open(QIODevice::WriteOnly)) return false;
  probe.close();
  probe.remove();
  return true;
}

/**
 * @brief Where Save writes, and what it must not overwrite: a name typed
 *        without the suffix over an existing note, a path with spaces and
 *        other scripts, a file another program changed, a symbolic link, a
 *        read-only folder, and a plain copy that cannot be deleted.
 */
auto NoteSaveDestination(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note save destination"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty() ||
      !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }
  const QByteArray other("another program's file");
  const auto diary = WriteBattleFile(ctx, u"Diary.textpack"_s, other);
  auto* view = NewNote(ctx, window);
  if (diary.isEmpty() || view == nullptr ||
      !TypeAtEnd(ctx, view, u"Destination note"_s, u"type"_s)) {
    return false;
  }

  // "Diary" becomes "Diary.textpack" after the dialog asked about "Diary":
  // asked again, refused, and saved under another name.
  const auto named = dir + u"/Tagebuch \u00FC \u65E5\u8BB0 two"_s;
  const auto saved = named + u".textpack"_s;
  ExpectSaveDialog(ctx, u"dialog-diary"_s, u"Save Note (Not Encrypted)"_s,
                   dir + u"/Diary"_s);
  ExpectBoxButton(ctx, u"replace-asked"_s, u"Replace Note"_s, u"No"_s);
  ExpectSaveDialog(ctx, u"dialog-again"_s, u"Save Note (Not Encrypted)"_s,
                   named);
  if (!SaveNote(ctx, window, view, saved, u"save-unicode"_s) ||
      !ctx.Check(ReadBattleFile(diary) == other, u"existing-note-kept"_s) ||
      !CheckPackHolds(ctx, saved, {u"Destination note"_s},
                      u"unicode-pack-holds-text"_s)) {
    return false;
  }

  // Another program writes the file: Save asks; Cancel keeps its version.
  const QByteArray theirs("their edit, longer than before");
  {
    QFile f(saved);
    if (!ctx.Check(f.open(QIODevice::WriteOnly) && f.write(theirs) > 0,
                   u"external-write"_s)) {
      return false;
    }
  }
  ExpectBoxButton(ctx, u"changed-cancel"_s, u"Changed on Disk"_s, u"Cancel"_s);
  if (!TypeAtEnd(ctx, view, u" plus"_s, u"type-plus"_s) ||
      !Trigger(ctx, window, u"save"_s) ||
      !WaitAnswered(ctx, u"changed-cancel"_s) ||
      !ctx.Check(ReadBattleFile(saved) == theirs &&
                     SaveText(view) == u"Unsaved changes"_s,
                 u"external-change-kept"_s, Describe(view))) {
    return false;
  }
  ExpectMessageBox(ctx, u"changed-replace"_s, u"Changed on Disk"_s,
                   QMessageBox::Yes);
  if (!SaveNote(ctx, window, view, saved, u"save-over-theirs"_s) ||
      !WaitAnswered(ctx, u"changed-replace"_s) ||
      !CheckPackHolds(ctx, saved, {u"Destination note plus"_s},
                      u"replaced-pack-holds-text"_s)) {
    return false;
  }

  // The file became a symbolic link: never written through.
  const auto target = WriteBattleFile(ctx, u"link-target"_s, {});
  if (target.isEmpty() ||
      !ctx.Check(QFile::remove(saved) && QFile::link(target, saved),
                 u"make-link"_s)) {
    return false;
  }
  ExpectMessageBox(ctx, u"link-replace"_s, u"Changed on Disk"_s,
                   QMessageBox::Yes);
  if (!TypeAtEnd(ctx, view, u" link"_s, u"type-link"_s) ||
      !SaveRefused(ctx, window, view, u"save-link"_s) ||
      !ctx.Check(
          QFileInfo(saved).isSymLink() && ReadBattleFile(target).isEmpty(),
          u"link-target-untouched"_s)) {
    return false;
  }

  const auto locked = dir + u"/locked"_s;
  const auto plain_dir = dir + u"/plain"_s;
  const auto owner_rx = QFileDevice::ReadOwner | QFileDevice::ExeOwner;
  const auto owner_rwx = owner_rx | QFileDevice::WriteOwner;
  if (!ctx.Check(QDir().mkpath(locked) && QDir().mkpath(plain_dir) &&
                     QFile::setPermissions(locked, owner_rx),
                 u"make-folders"_s)) {
    return false;
  }
  const bool permissions_hold = !IgnoresFolderPermissions(locked);
  if (permissions_hold) {
    // A folder that takes no new file.
    ExpectSaveDialog(ctx, u"dialog-locked"_s, u"Save Note (Not Encrypted)"_s,
                     locked + u"/n"_s);
    if (!SaveRefused(ctx, window, view, u"save-locked"_s, u"save_as"_s) ||
        !ctx.Check(QDir(locked).isEmpty(), u"locked-folder-empty"_s)) {
      return false;
    }
  }
  QFile::setPermissions(locked, owner_rwx);

  // Saved plain, then encrypted elsewhere: the plain copy cannot be
  // deleted, and the user is told rather than left believing it gone.
  const auto copy = plain_dir + u"/copy.textpack"_s;
  ExpectSaveDialog(ctx, u"dialog-copy"_s, u"Save Note (Not Encrypted)"_s, copy);
  if (!SaveNote(ctx, window, view, copy, u"save-copy"_s, u"save_as"_s) ||
      !EncryptNote(ctx, window, view, u"encrypt"_s)) {
    return false;
  }
  QFile::setPermissions(plain_dir, owner_rx);
  const auto sealed = dir + u"/sealed.textpack.gpg"_s;
  ExpectSaveDialog(ctx, u"dialog-sealed"_s, u"Save Encrypted Note"_s, sealed);
  ExpectBoxButton(ctx, u"delete-copy-asked"_s, u"Delete it\\?"_s, u"Yes"_s);
  if (permissions_hold) {
    ExpectMessageBox(ctx, u"delete-copy-failed"_s, u"could not be deleted"_s,
                     QMessageBox::Ok);
  }
  const bool sealed_ok =
      SaveNote(ctx, window, view, sealed, u"save-sealed"_s) &&
      WaitAnswered(ctx, u"delete-copy-asked"_s) &&
      (!permissions_hold || WaitAnswered(ctx, u"delete-copy-failed"_s));
  QFile::setPermissions(plain_dir, owner_rwx);
  return sealed_ok &&
         ctx.Check(IsOpenPgpFile(sealed), u"sealed-is-openpgp"_s) &&
         ctx.Check(!permissions_hold || QFileInfo::exists(copy),
                   u"undeletable-copy-still-there"_s);
}

/// A plain TextPack holding @p body (and an info.json) as text.md.
auto MakePack(const QByteArray& body) -> QByteArray {
  QList<ArchiveMemberEntry> members;
  members.append({u"N.textbundle/info.json"_s,
                  {},
                  GFBuffer(QByteArray(R"({"version":2,"type":)"
                                      R"("net.daringfireball.markdown"})"))});
  members.append({u"N.textbundle/text.md"_s, {}, GFBuffer(body)});
  qsizetype next = 0;
  QByteArray zip;
  const auto err = ArchiveFileOperator::NewArchiveFromMembersToSink(
      [&](ArchiveMemberEntry& entry) {
        if (next >= members.size()) return false;
        entry = members[next++];
        return true;
      },
      [&](const char* data, qint64 size) {
        zip.append(data, size);
        return true;
      },
      ArchiveCompression::kNONE, ArchiveFormat::kZIP);
  return err == 0 ? zip : QByteArray();
}

/// Open @p name, made from @p body: the tab says it cannot show it, in
/// words matching @p why, and closes without asking; the file is unchanged.
auto RefusedPack(BattleContext& ctx, MainWindow* window, const QString& name,
                 const QByteArray& body, const QString& why) -> bool {
  const auto pack = MakePack(body);
  const auto path = WriteBattleFile(ctx, name, pack);
  if (!ctx.Check(!pack.isEmpty() && !path.isEmpty(), name + u"-made"_s)) {
    return false;
  }
  auto* view = OpenNoteFile(
      ctx, window, path,
      [](QWidget* v) { return NoteState(v) == u"unavailable"_s; }, name);
  return view != nullptr &&
         ctx.Check(Describe(view).contains(why), name + u"-says-why"_s,
                   Describe(view)) &&
         CloseNote(ctx, window, view, name + u"-close"_s) &&
         ctx.Check(ReadBattleFile(path) == pack, name + u"-unchanged"_s);
}

/**
 * @brief Notes the editor must not take as they are: nested past what it
 *        can hold, text that is not UTF-8, and an image the file lacks.
 */
auto NoteHostilePacks(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note hostile packs"_s);
  if (window == nullptr || BattleFilesDir(ctx).isEmpty()) return false;
  if (!RefusedPack(ctx, window, u"deep.textpack"_s,
                   QByteArray("> ").repeated(1000) + "x", u"levels"_s) ||
      !RefusedPack(ctx, window, u"latin1.textpack"_s,
                   QByteArray("Gr\xfc\xdf"
                              "e"),
                   u"not UTF-8"_s)) {
    return false;
  }

  // A link to an image the file does not carry: kept, and the note saves.
  const auto pack = MakePack("Before\n\n![pic](assets/gone.png)\n\nAfter\n");
  const auto path = WriteBattleFile(ctx, u"missing.textpack"_s, pack);
  if (pack.isEmpty() || path.isEmpty()) return false;
  auto* view = OpenNoteFile(ctx, window, path, OpenForEditing, u"missing"_s);
  return view != nullptr &&
         TypeAtEnd(ctx, view, u" edited"_s, u"missing-type"_s) &&
         SaveNote(ctx, window, view, path, u"missing-save"_s) &&
         ctx.Check(StatusTip(view).contains(u"does not hold"_s),
                   u"missing-told"_s, Describe(view)) &&
         CheckPackHolds(ctx, path, {u"assets/gone.png"_s, u"edited"_s},
                        u"missing-link-kept"_s);
}

/**
 * @brief What the editor shows but does not open survives an edit and a
 *        save as it was written: a relative link, an anchor, a tel: number,
 *        a titled link, and a paragraph that starts with a tab.
 */
auto NoteMarkdownKept(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note markdown kept"_s);
  if (window == nullptr) return false;
  const auto path = WriteBattleFile(
      ctx, u"kept.textpack"_s,
      MakePack("See [next](notes/b.md), [top](#top) and [call](tel:+4930123).\n"
               "\n[home](https://example.org \"say \\\"hi\\\"\")\n"
               "\n&#9;Tabbed line\n"));
  auto* view = OpenNoteFile(ctx, window, path, OpenForEditing, u"open"_s);
  return view != nullptr && TypeAtEnd(ctx, view, u" edited"_s, u"type"_s) &&
         SaveNote(ctx, window, view, path, u"save"_s) &&
         CheckPackHolds(ctx, path,
                        {u"[next](notes/b.md)"_s, u"[top](#top)"_s,
                         u"[call](tel:+4930123)"_s,
                         u"[home](https://example.org \"say \\\"hi\\\"\")"_s,
                         u"&#9;Tabbed line"_s, u"edited"_s},
                        u"written-as-it-was"_s);
}

/**
 * @brief Expect the application's passphrase prompt; while it is open, press
 *        each action in @p actions, then cancel it, or answer @p passphrase.
 */
void InsidePassphrasePrompt(BattleContext& ctx, MainWindow* window,
                            const QString& label, const QStringList& actions,
                            const QString& passphrase) {
  ctx.Expect({label, u"GpgFrontend::UI::PassphraseDialog"_s,
              QRegularExpression(), [window, actions, passphrase](QWidget* w) {
                for (const auto& name : actions) {
                  if (auto* a = window->findChild<QAction*>(name);
                      a != nullptr && a->isEnabled()) {
                    a->trigger();
                  }
                }
                auto* dialog = qobject_cast<QDialog*>(w);
                if (dialog == nullptr) return;
                if (passphrase.isEmpty()) {
                  dialog->reject();
                  return;
                }
                for (auto* edit : w->findChildren<QLineEdit*>()) {
                  if (edit->echoMode() == QLineEdit::Password) {
                    edit->setText(passphrase);
                  }
                }
                dialog->accept();
              }});
}

/**
 * @brief Save pressed while Encrypt waits for its passphrase: when that
 *        Encrypt fails, or the encryption is taken off meanwhile, the Save
 *        is not written from the older encrypted version, and the user is
 *        told.
 */
auto NoteEncryptOrder(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note encrypt order"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty()) return false;
  CheckNone(window);
  const auto pass = QString::fromLatin1(kSymmetricPassphrase);
  auto* view = NewNote(ctx, window);
  AnswerPassphrases(ctx, u"first-passphrase"_s, {pass});
  if (view == nullptr || !TypeAtEnd(ctx, view, u"first"_s, u"type"_s) ||
      !EncryptNote(ctx, window, view, u"encrypt"_s)) {
    return false;
  }
  const auto sealed = dir + u"/order.textpack.gpg"_s;
  ExpectSaveDialog(ctx, u"save-dialog"_s, u"Save Encrypted Note"_s, sealed);
  if (!SaveNote(ctx, window, view, sealed, u"save"_s)) return false;
  const auto first = ReadBattleFile(sealed);

  // Encrypt again, Save while it asks, then cancel it.
  InsidePassphrasePrompt(ctx, window, u"cancelled-prompt"_s, {u"save"_s}, {});
  ExpectMessageBox(ctx, u"save-dropped-told"_s, u"was not saved"_s,
                   QMessageBox::Ok);
  if (!TypeAtEnd(ctx, view, u" second"_s, u"type-second"_s) ||
      !Trigger(ctx, window, u"encrypt"_s) ||
      !WaitAnswered(ctx, u"save-dropped-told"_s) ||
      !ctx.Check(
          ReadBattleFile(sealed) == first && SaveText(view) == u"Not saved"_s,
          u"older-version-not-written"_s, Describe(view))) {
    return false;
  }

  // Encrypt again, Save while it asks, then take the encryption off.
  InsidePassphrasePrompt(ctx, window, u"removed-prompt"_s,
                         {u"save"_s, u"decrypt"_s}, pass);
  ExpectMessageBox(ctx, u"remove-dropped-told"_s, u"was not saved"_s,
                   QMessageBox::Ok);
  if (!TypeAtEnd(ctx, view, u" third"_s, u"type-third"_s) ||
      !Trigger(ctx, window, u"encrypt"_s) ||
      !WaitAnswered(ctx, u"remove-dropped-told"_s) ||
      !ctx.WaitUntil(
          {},
          [&]() {
            return !IsEncryptedState(view) && !SaveText(view).isEmpty();
          },
          {}, u"encryption-off"_s, [&]() { return Describe(view); }) ||
      !ctx.Check(ReadBattleFile(sealed) == first, u"file-unchanged"_s)) {
    return false;
  }
  // The host asks for a tab it sees modified, the note for one it does not.
  ExpectMessageBox(ctx, u"close-discard"_s, u"Unsaved (Note|Document)"_s,
                   QMessageBox::Discard);
  return CloseNote(ctx, window, view, u"close"_s);
}

/**
 * @brief A note saved, then encrypted: its file is still the plain one, so
 *        closing asks, and Save from there writes the encrypted note.
 */
auto NoteEncryptedSinceSaved(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note encrypted since saved"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty() ||
      !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }
  auto* view = NewNote(ctx, window);
  const auto plain = dir + u"/since.textpack"_s;
  ExpectSaveDialog(ctx, u"save-plain-dialog"_s, u"Save Note (Not Encrypted)"_s,
                   plain);
  if (view == nullptr || !TypeAtEnd(ctx, view, u"Saved first"_s, u"type"_s) ||
      !SaveNote(ctx, window, view, plain, u"save-plain"_s) ||
      !EncryptNote(ctx, window, view, u"encrypt"_s)) {
    return false;
  }
  const auto sealed = dir + u"/since.textpack.gpg"_s;
  // Encrypted since saved: the tab counts modified, so the Host asks. A Save
  // cancelled there keeps the tab: the file still lacks the encryption.
  ExpectMessageBox(ctx, u"close-asks-first"_s, u"Unsaved (Note|Document)"_s,
                   QMessageBox::Save);
  ctx.Expect({u"save-cancelled"_s, u"QFileDialog"_s,
              QRegularExpression(u"Save Encrypted Note"_s), [](QWidget* w) {
                if (auto* dialog = qobject_cast<QFileDialog*>(w)) {
                  QMetaObject::invokeMethod(dialog, "reject");
                }
              }});
  QPointer<QWidget> guard(view);
  QElapsedTimer after;
  if (!Trigger(ctx, window, u"close_tab"_s) ||
      !WaitAnswered(ctx, u"save-cancelled"_s) ||
      !ctx.WaitUntil(
          [&]() { after.start(); },
          [&]() { return guard == nullptr || after.elapsed() > 1500; }, {},
          u"close-settled"_s) ||
      !ctx.Check(guard != nullptr && guard->isVisible(),
                 u"cancelled-save-keeps-tab"_s) ||
      !ctx.Check(!QFileInfo::exists(sealed), u"nothing-written"_s)) {
    return false;
  }
  ExpectMessageBox(ctx, u"close-asks"_s, u"Unsaved (Note|Document)"_s,
                   QMessageBox::Save);
  ExpectSaveDialog(ctx, u"save-sealed-dialog"_s, u"Save Encrypted Note"_s,
                   sealed);
  ExpectBoxButton(ctx, u"keep-plain-copy"_s, u"Delete it\\?"_s, u"No"_s);
  return CloseNote(ctx, window, view, u"close"_s) &&
         WaitAnswered(ctx, u"close-asks"_s) &&
         ctx.Check(IsOpenPgpFile(sealed), u"closing-saved-encrypted"_s) &&
         CheckPackHolds(ctx, plain, {u"Saved first"_s}, u"plain-copy-kept"_s);
}

/// The tooltip of the tab that holds @p view: "Unsaved changes" when the
/// host counts it modified.
auto TabTip(QWidget* view) -> QString {
  for (auto* w = view; w != nullptr; w = w->parentWidget()) {
    auto* tabs = qobject_cast<QTabWidget*>(
        w->parentWidget() != nullptr ? w->parentWidget()->parentWidget()
                                     : nullptr);
    if (tabs != nullptr && tabs->indexOf(w) >= 0) {
      return tabs->tabToolTip(tabs->indexOf(w));
    }
  }
  return {};
}

/**
 * @brief Saved right after an edit, the tab stays saved once the note's
 *        recovery capture and the host's snapshot run; and closing a note
 *        whose encrypted version is older than its text asks once, clearly,
 *        instead of keeping the tab open on every try.
 */
auto NoteCloseAndFlag(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note close and flag"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty() ||
      !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }
  auto* view = NewNote(ctx, window);
  const auto plain = dir + u"/flag.textpack"_s;
  ExpectSaveDialog(ctx, u"save-dialog"_s, u"Save Note (Not Encrypted)"_s,
                   plain);
  if (view == nullptr || !TypeAtEnd(ctx, view, u"Flag"_s, u"type"_s) ||
      !SaveNote(ctx, window, view, plain, u"save"_s)) {
    return false;
  }
  // The capture is due 2 s after the edit, the host's snapshot 3 s after it.
  QElapsedTimer waited;
  waited.start();
  if (!ctx.WaitUntil(
          {}, [&]() { return waited.elapsed() > 5500; }, {}, u"timers-ran"_s) ||
      !ctx.Check(!TabTip(view).contains(u"Unsaved changes"_s) &&
                     SaveText(view).startsWith(u"Saved "_s),
                 u"still-saved"_s, TabTip(view) + u" | "_s + Describe(view))) {
    return false;
  }

  // Encrypted, saved, then edited: the encrypted version is older.
  const auto sealed = dir + u"/flag.textpack.gpg"_s;
  ExpectSaveDialog(ctx, u"save-sealed-dialog"_s, u"Save Encrypted Note"_s,
                   sealed);
  ExpectBoxButton(ctx, u"keep-plain"_s, u"Delete it\\?"_s, u"No"_s);
  if (!EncryptNote(ctx, window, view, u"encrypt"_s) ||
      !SaveNote(ctx, window, view, sealed, u"save-sealed"_s) ||
      !WaitAnswered(ctx, u"keep-plain"_s) ||
      !TypeAtEnd(ctx, view, u" newer"_s, u"type-newer"_s)) {
    return false;
  }
  const auto sealed_bytes = ReadBattleFile(sealed);
  QPointer<QWidget> guard(view);
  // Asked, and cancelled: the tab stays, nothing is written.
  ExpectMessageBox(ctx, u"close-save"_s, u"Unsaved (Note|Document)"_s,
                   QMessageBox::Save);
  ExpectBoxButton(ctx, u"older-cancel"_s, u"Encrypted Version Is Older"_s,
                  u"Cancel"_s);
  if (!Trigger(ctx, window, u"close_tab"_s) ||
      !WaitAnswered(ctx, u"older-cancel"_s) ||
      !ctx.Check(guard != nullptr && ReadBattleFile(sealed) == sealed_bytes,
                 u"cancel-keeps-tab"_s)) {
    return false;
  }
  // Asked again, and this time closed with the older version.
  ExpectMessageBox(ctx, u"close-save-again"_s, u"Unsaved (Note|Document)"_s,
                   QMessageBox::Save);
  ExpectBoxButton(ctx, u"older-close"_s, u"Encrypted Version Is Older"_s,
                  u"Save Older Version and Close"_s);
  return CloseNote(ctx, window, view, u"close-older"_s) &&
         ctx.Check(IsOpenPgpFile(sealed), u"sealed-kept"_s);
}

/// The encrypted content of the note's entry in the host's recovery cache,
/// empty while there is none.
auto CachedNoteEntry() -> QString {
  const auto doc =
      CacheManager::GetInstance().LoadDurableCache(u"editor_pages_cache"_s);
  const auto pages =
      doc.isArray() ? doc.array() : doc.object().value(u"pages"_s).toArray();
  for (const auto& page : pages) {
    const auto entry = page.toObject();
    if (entry.value(u"module_persisted"_s).toBool()) {
      return entry.value(u"content"_s).toString();
    }
  }
  return {};
}

/**
 * @brief Stage 1 of a crash: a new note typed and encrypted, never saved.
 *        The stage ends once the host's recovery cache holds the note as
 *        encrypted, with the tab still open, as a crash would leave it.
 */
auto NoteBeforeCrash(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note before the crash"_s);
  if (window == nullptr || !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }
  auto* view = NewNote(ctx, window);
  QString typed;
  if (view == nullptr || !TypeAtEnd(ctx, view, u"Kept across"_s, u"type"_s) ||
      !ctx.WaitUntil(
          {},
          [&]() {
            typed = CachedNoteEntry();
            return !typed.isEmpty();
          },
          {}, u"typed-cached"_s, [&]() { return Describe(view); }) ||
      !EncryptNote(ctx, window, view, u"encrypt"_s)) {
    return false;
  }
  // Encrypt changes no text: the record says it ran, and is cached anew.
  return ctx.WaitUntil(
      {},
      [&]() {
        const auto now = CachedNoteEntry();
        return !now.isEmpty() && now != typed;
      },
      {}, u"encrypted-cached"_s, [&]() { return Describe(view); });
}

/**
 * @brief Stage 2: the note comes back with its text, says it is to be
 *        encrypted again, and is not saved in plain without asking.
 */
auto NoteAfterCrash(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note after the crash"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty()) return false;
  ctx.Step(u"restored"_s);
  auto* view = WaitNote(ctx, window, {}, OpenForEditing, u"note-restored"_s);
  if (view == nullptr ||
      !ctx.Check(Describe(view).contains(u"Encrypt again"_s),
                 u"told-to-encrypt-again"_s, Describe(view))) {
    return false;
  }
  const auto plain = dir + u"/restored.textpack"_s;
  // Cancelled: nothing written.
  ExpectBoxButton(ctx, u"plain-cancel"_s, u"Save Without Encryption\\?"_s,
                  u"Cancel"_s);
  if (!Trigger(ctx, window, u"save"_s) ||
      !WaitAnswered(ctx, u"plain-cancel"_s) ||
      !ctx.Check(!QFileInfo::exists(plain), u"cancel-writes-nothing"_s)) {
    return false;
  }
  // Asked, and saved in plain as the user chose: the text survived.
  ExpectBoxButton(ctx, u"plain-yes"_s, u"Save Without Encryption\\?"_s,
                  u"Save Unencrypted"_s);
  ExpectSaveDialog(ctx, u"save-dialog"_s, u"Save Note (Not Encrypted)"_s,
                   plain);
  return SaveNote(ctx, window, view, plain, u"save-plain"_s) &&
         CheckPackHolds(ctx, plain, {u"Kept across"_s},
                        u"restored-text-saved"_s);
}

/**
 * @brief A reader whose key has no e-mail address, and whose secret part is
 *        elsewhere: a note encrypted only for it, which its writer could not
 *        open again, is asked about first, once for that reader.
 */
auto NoteReaders(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note readers"_s);
  const auto keys = ReadFixture(ctx, u"battle/note-readers.asc"_s);
  if (window == nullptr || keys.isEmpty() || !ImportKeyData(ctx, keys) ||
      !WaitKeyListed(ctx, KeyTable(window), u"Nameless Reader"_s, true,
                     u"nameless-listed"_s)) {
    return false;
  }
  auto* view = NewNote(ctx, window);
  if (view == nullptr || !TypeAtEnd(ctx, view, u"For readers"_s, u"type"_s)) {
    return false;
  }
  // Only a key whose secret part is elsewhere: asked, and cancelled.
  if (!CheckOnly(ctx, window, u"Nameless Reader"_s)) return false;
  ExpectBoxButton(ctx, u"lockout-cancel"_s, u"You Cannot Decrypt This Note"_s,
                  u"Cancel"_s);
  if (!Trigger(ctx, window, u"encrypt"_s) ||
      !WaitAnswered(ctx, u"lockout-cancel"_s) ||
      !ctx.Check(!IsEncryptedState(view) &&
                     !SaveText(view).startsWith(u"Encrypting"_s),
                 u"cancel-encrypts-nothing"_s, Describe(view))) {
    return false;
  }
  // Encrypted anyway; asked no more for the same reader.
  ExpectBoxButton(ctx, u"lockout-anyway"_s, u"You Cannot Decrypt This Note"_s,
                  u"Encrypt Anyway"_s);
  return EncryptNote(ctx, window, view, u"encrypt-anyway"_s) &&
         TypeAtEnd(ctx, view, u" again"_s, u"type-again"_s) &&
         EncryptNote(ctx, window, view, u"encrypt-again"_s);
}

#ifdef Q_OS_LINUX
/// This process's descendants run from QtWebEngineProcess (renderers fork
/// from Chromium's zygote and keep its command line), each with its parent.
auto WebEngineTree() -> QHash<qint64, qint64> {
  const auto self = QCoreApplication::applicationPid();
  QHash<qint64, qint64> parent;
  for (const auto& name : QDir(u"/proc"_s).entryList(QDir::Dirs)) {
    bool ok = false;
    const auto pid = name.toLongLong(&ok);
    QFile stat(u"/proc/%1/stat"_s.arg(pid));
    if (!ok || !stat.open(QIODevice::ReadOnly)) continue;
    // "pid (comm) state ppid ...": the name may hold spaces and brackets.
    const auto line = stat.readAll();
    const auto fields = line.mid(line.lastIndexOf(')') + 2).split(' ');
    if (fields.size() > 1) parent.insert(pid, fields[1].toLongLong());
  }
  QHash<qint64, qint64> found;
  for (auto it = parent.cbegin(); it != parent.cend(); ++it) {
    auto up = it.value();
    for (int hops = 0; up > 1 && up != self && hops < 16; ++hops) {
      up = parent.value(up, 0);
    }
    QFile cmdline(u"/proc/%1/cmdline"_s.arg(it.key()));
    if (up == self && cmdline.open(QIODevice::ReadOnly) &&
        cmdline.readAll().contains("QtWebEngineProcess")) {
      found.insert(it.key(), it.value());
    }
  }
  return found;
}

/// Send @p sig to every web engine process; how many there were.
auto SignalWebEngine(int sig) -> int {
  const auto pids = WebEngineTree().keys();
  for (const auto pid : pids) ::kill(static_cast<pid_t>(pid), sig);
  return static_cast<int>(pids.size());
}

/// The process rendering the note's editor page, 0 while there is none: a
/// crash kills that one, not the web engine's helpers beside it.
auto PageRendererPid(QWidget* view) -> qint64 {
  if (view == nullptr) return 0;
  for (auto* o : view->findChildren<QObject*>()) {
    if (o->inherits("QWebEnginePage")) {
      return o->property("renderProcessPid").toLongLong();
    }
  }
  return 0;
}

/**
 * @brief The page stops answering while Encrypt waits on it: Encrypt gives
 *        up and says so, the late answer is ignored, and the next Encrypt
 *        and Save work.
 */
auto NoteLateReply(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note late reply"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty() ||
      !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }
  auto* view = NewNote(ctx, window);
  if (view == nullptr || !TypeAtEnd(ctx, view, u"Late reply"_s, u"type"_s)) {
    return false;
  }
  // Frozen, not killed: its answer comes, after the module gave up.
  ctx.Step(u"freeze-page"_s);
  if (!ctx.Check(SignalWebEngine(SIGSTOP) > 0, u"page-frozen"_s)) {
    return false;
  }
  auto thaw = qScopeGuard([] { SignalWebEngine(SIGCONT); });
  if (!Trigger(ctx, window, u"encrypt"_s) ||
      !ctx.WaitUntil(
          {}, [&]() { return StatusTip(view).contains(u"did not answer"_s); },
          {}, u"encrypt-gives-up"_s, [&]() { return Describe(view); }) ||
      !ctx.Check(
          !IsEncryptedState(view) && SaveText(view) == u"Unsaved changes"_s,
          u"not-encrypted-and-said"_s, Describe(view))) {
    return false;
  }
  thaw.dismiss();
  ctx.Step(u"thaw-page"_s);
  SignalWebEngine(SIGCONT);
  // The late answer arrives and must change nothing.
  QElapsedTimer settle;
  settle.start();
  if (!ctx.WaitUntil(
          {}, [&]() { return settle.elapsed() > 1000; }, {},
          u"late-answer-settled"_s) ||
      !ctx.Check(!IsEncryptedState(view) && PageReady(view),
                 u"late-answer-ignored"_s, Describe(view))) {
    return false;
  }
  const auto sealed = dir + u"/late.textpack.gpg"_s;
  ExpectSaveDialog(ctx, u"save-dialog"_s, u"Save Encrypted Note"_s, sealed);
  return TypeAtEnd(ctx, view, u" then on time"_s, u"type-again"_s) &&
         EncryptNote(ctx, window, view, u"encrypt-again"_s) &&
         SaveNote(ctx, window, view, sealed, u"save"_s) &&
         ctx.Check(IsOpenPgpFile(sealed), u"saved-is-openpgp"_s);
}

/**
 * @brief Closed again, and quit, while a close waits for the note's save:
 *        the second close neither asks anything nor tears the tab down under
 *        the first, and the first ends as the save did.
 */
auto NoteCloseInFlight(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note close in flight"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty() ||
      !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }
  auto* view = NewNote(ctx, window);
  if (view == nullptr || !TypeAtEnd(ctx, view, u"In flight"_s, u"type"_s)) {
    return false;
  }
  QPointer<QWidget> guard(view);
  // The save waits for a page that does not answer, for 5 s.
  ctx.Step(u"freeze-page"_s);
  if (!ctx.Check(SignalWebEngine(SIGSTOP) > 0, u"page-frozen"_s)) return false;
  auto thaw = qScopeGuard([] { SignalWebEngine(SIGCONT); });
  const auto plain = dir + u"/flight.textpack"_s;
  ExpectMessageBox(ctx, u"close-save"_s, u"Unsaved (Note|Document)"_s,
                   QMessageBox::Save);
  ExpectSaveDialog(ctx, u"save-dialog"_s, u"Save Note (Not Encrypted)"_s,
                   plain);
  bool second_returned = false;
  bool quit_refused = false;
  QTimer::singleShot(1500, window, [&]() {
    ctx.Step(u"second-close"_s);
    Trigger(ctx, window, u"close_tab"_s);
    second_returned = true;
  });
  QTimer::singleShot(2500, window, [&]() {
    ctx.Step(u"quit"_s);
    window->close();
    quit_refused = window->isVisible();
  });
  QElapsedTimer closing;
  closing.start();
  if (!Trigger(ctx, window, u"close_tab"_s)) return false;
  thaw.dismiss();
  SignalWebEngine(SIGCONT);
  // The save gave up on the frozen page: the close keeps the tab, told why,
  // without waiting on autosave's own requests to the same page.
  if (!ctx.Check(closing.elapsed() < 20000, u"close-gives-up-in-time"_s,
                 QString::number(closing.elapsed())) ||
      !ctx.Check(second_returned, u"second-close-returned"_s) ||
      !ctx.Check(quit_refused, u"quit-waits-for-the-close"_s) ||
      !ctx.Check(guard != nullptr && NoteState(guard) == u"open"_s &&
                     SaveText(guard) == u"Not saved"_s,
                 u"tab-kept-after-failed-save"_s, Describe(guard))) {
    return false;
  }
  // Thawed, it closes as asked, once.
  ExpectMessageBox(ctx, u"close-save-again"_s, u"Unsaved (Note|Document)"_s,
                   QMessageBox::Save);
  ExpectSaveDialog(ctx, u"save-dialog-again"_s, u"Save Note (Not Encrypted)"_s,
                   plain);
  if (!CloseNote(ctx, window, guard, u"close-again"_s) ||
      !CheckPackHolds(ctx, plain, {u"In flight"_s}, u"saved-on-close"_s)) {
    return false;
  }

  // Closed while it decrypts: nothing is asked, and the answer arriving
  // after the tab went shows nothing.
  auto* sealed_view = NewNote(ctx, window);
  const auto sealed = dir + u"/flight.textpack.gpg"_s;
  ExpectSaveDialog(ctx, u"save-sealed-dialog"_s, u"Save Encrypted Note"_s,
                   sealed);
  if (sealed_view == nullptr ||
      !TypeAtEnd(ctx, sealed_view, u"Decrypting"_s, u"type-sealed"_s) ||
      !EncryptNote(ctx, window, sealed_view, u"encrypt"_s) ||
      !SaveNote(ctx, window, sealed_view, sealed, u"save-sealed"_s) ||
      !CloseNote(ctx, window, sealed_view, u"close-sealed"_s)) {
    return false;
  }
  auto* reopened = OpenNoteFile(
      ctx, window, sealed,
      [](QWidget* v) { return NoteState(v) == u"encrypted"_s; },
      u"open-sealed"_s);
  if (reopened == nullptr || !Trigger(ctx, window, u"decrypt"_s)) return false;
  QPointer<QWidget> decrypting(reopened);
  if (!ctx.Check(NoteState(reopened) == u"decrypting"_s, u"still-decrypting"_s,
                 Describe(reopened)) ||
      !CloseNote(ctx, window, reopened, u"close-decrypting"_s)) {
    return false;
  }
  QElapsedTimer after;
  after.start();
  return ctx.WaitUntil(
             {}, [&]() { return after.elapsed() > 1500; }, {},
             u"decrypt-answer-settled"_s) &&
         ctx.Check(decrypting == nullptr || !decrypting->isVisible(),
                   u"closed-while-decrypting"_s) &&
         ctx.Check(IsOpenPgpFile(sealed), u"sealed-untouched"_s);
}

/**
 * @brief The editor's renderer dies again and again until the module gives
 *        it up: the note is then the latest snapshot (an Encrypt's, newer
 *        than the last autosave), Encrypt still works on it, and Save writes
 *        it.
 */
auto NoteEditorLost(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"note editor lost"_s);
  const auto dir = BattleFilesDir(ctx);
  if (window == nullptr || dir.isEmpty() ||
      !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }
  auto* view = NewNote(ctx, window);
  if (view == nullptr || !TypeAtEnd(ctx, view, u"alpha"_s, u"type"_s)) {
    return false;
  }
  // Autosave takes "alpha" 2 s after the edit; " beta" reaches only the
  // snapshot Encrypt takes right away.
  QElapsedTimer waited;
  waited.start();
  if (!ctx.WaitUntil(
          {}, [&]() { return waited.elapsed() > 3500; }, {},
          u"alpha-captured"_s) ||
      !TypeAtEnd(ctx, view, u" beta"_s, u"type-beta"_s) ||
      !EncryptNote(ctx, window, view, u"encrypt"_s) ||
      !Trigger(ctx, window, u"decrypt"_s) ||
      !ctx.WaitUntil(
          {}, [&]() { return !IsEncryptedState(view); }, {},
          u"encryption-off"_s, [&]() { return Describe(view); })) {
    return false;
  }
  // Four renderer deaths in a row: the editor is given up after three.
  for (int i = 0; i < 6 && NoteState(view) != u"unavailable"_s; ++i) {
    const auto renderer = PageRendererPid(view);
    if (!ctx.Check(renderer > 0, u"renderer-found-%1"_s.arg(i))) return false;
    ctx.Step(u"kill-renderer"_s);
    ::kill(static_cast<pid_t>(renderer), SIGKILL);
    ctx.WaitUntil(
        {},
        [&]() {
          return NoteState(view) == u"unavailable"_s ||
                 (PageReady(view) && PageRendererPid(view) > 0 &&
                  PageRendererPid(view) != renderer);
        },
        {}, u"renderer-back-%1"_s.arg(i), [&]() { return Describe(view); });
  }
  if (!ctx.Check(NoteState(view) == u"unavailable"_s, u"editor-given-up"_s,
                 Describe(view)) ||
      !ctx.Check(Action(ctx, window, u"encrypt"_s) != nullptr &&
                     Action(ctx, window, u"encrypt"_s)->isEnabled(),
                 u"encrypt-still-offered"_s, Describe(view))) {
    return false;
  }
  const auto plain = dir + u"/lost.textpack"_s;
  ExpectSaveDialog(ctx, u"save-dialog"_s, u"Save Note (Not Encrypted)"_s,
                   plain);
  return SaveNote(ctx, window, view, plain, u"save-lost"_s) &&
         CheckPackHolds(ctx, plain, {u"alpha beta"_s},
                        u"latest-snapshot-saved"_s);
}
#endif

}  // namespace

void RegisterNoteBattles(QList<BattleScenario>& scenarios) {
  const auto windows = BattleBaseWindows();
  const QList<BattleEngine> both{BattleEngine::kGNUPG, BattleEngine::kRPGP};
  scenarios.append(
      {u"note-roundtrip"_s, {u"smoke"_s}, both, windows, NoteRoundTrip});
  scenarios.append({u"note-passphrase"_s,
                    {u"full"_s, u"needs:pinentry"_s},
                    both,
                    windows,
                    NotePassphrase});
  scenarios.append({u"note-plain"_s, {u"full"_s}, both, windows, NotePlain});
  scenarios.append({u"note-save-destination"_s,
                    {u"full"_s},
                    both,
                    windows,
                    NoteSaveDestination});
  scenarios.append(
      {u"note-hostile-packs"_s, {u"full"_s}, both, windows, NoteHostilePacks});
  // Acts inside the application's passphrase prompt, which only rPGP shows
  // (GnuPG asks through the scripted pinentry).
  scenarios.append({u"note-encrypt-order"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    NoteEncryptOrder});
  scenarios.append({u"note-encrypted-since-saved"_s,
                    {u"full"_s},
                    both,
                    windows,
                    NoteEncryptedSinceSaved});
  scenarios.append(
      {u"note-close-and-flag"_s, {u"full"_s}, both, windows, NoteCloseAndFlag});
  scenarios.append(
      {u"note-markdown-kept"_s, {u"full"_s}, both, windows, NoteMarkdownKept});
  scenarios.append(
      {u"note-readers"_s, {u"full"_s}, both, windows, NoteReaders});
  BattleScenario crash{
      u"note-crash-recovery"_s, {u"full"_s}, both, windows, NoteBeforeCrash};
  crash.next_stages = {NoteAfterCrash};
  scenarios.append(crash);
#ifdef Q_OS_LINUX
  scenarios.append(
      {u"note-late-reply"_s, {u"full"_s}, both, windows, NoteLateReply});
  scenarios.append({u"note-close-in-flight"_s,
                    {u"full"_s},
                    both,
                    windows,
                    NoteCloseInFlight});
  scenarios.append(
      {u"note-editor-lost"_s, {u"full"_s}, both, windows, NoteEditorLost});
#endif
}

}  // namespace GpgFrontend::Screenshot
