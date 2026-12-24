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

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDirIterator>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QTabWidget>
#include <QTableView>

#include "core/function/GlobalSettingStation.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/model/GpgKeyGroup.h"
#include "shot/battle/BattleScenario.h"
#include "shot/battle/prim/Adapt.h"
#include "shot/battle/prim/App.h"
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Keys.h"
#include "shot/battle/prim/Ui.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/main_window/MainWindow.h"
#include "ui/widgets/InfoBoardWidget.h"

/**
 * @file KeyNoteBattles.cpp
 * @brief The user's own notes on keys and key groups: written, found again,
 *        and gone with what they were about.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::KeyDatabasesPage;

constexpr auto kGroupClass = "GpgFrontend::UI::KeyGroupManageDialog";
constexpr auto kKeyDatabasesTab = "GpgFrontend::UI::KeyDatabasesTab";
const auto kTeam = u"Battle Team"_s;
const auto kNote = u"met at the zebra fair"_s;

/// What is kept for @p id, a fingerprint or a key group's id, in the
/// database the main window shows.
auto KeptNote(Battle& b, const QString& id) -> QString {
  if (b.Window() == nullptr) return {};
  return KeyNoteRepository::GetInstance(
             b.Window()->GetCurrentGpgContextChannel())
      .NoteOf(id);
}

/// The nickname kept for the key @p id, as KeptNote() gives the note.
auto KeptNickname(Battle& b, const QString& id) -> QString {
  if (b.Window() == nullptr) return {};
  return KeyNoteRepository::GetInstance(
             b.Window()->GetCurrentGpgContextChannel())
      .NicknameOf(id);
}

/// The keys, or the key groups, of the database the main window shows.
auto KeysOf(Battle& b, bool groups = false) -> GpgAbstractKeyPtrList {
  GpgAbstractKeyPtrList keys;
  if (b.Window() == nullptr) return keys;
  for (const auto& key : AbstractKeyRepository::GetInstance(
                             b.Window()->GetCurrentGpgContextChannel())
                             .Fetch()) {
    if (key != nullptr &&
        (key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP) == groups) {
      keys.append(key);
    }
  }
  return keys;
}

auto GroupId(Battle& b, const QString& name) -> QString {
  for (const auto& group : KeysOf(b, true)) {
    if (group->Name() == name) return group->ID();
  }
  return {};
}

/// The note box that opens from @p act, ready to type in; null after
/// recording why.
auto OpensNotes(Battle& b, const std::function<void()>& act,
                const char* window_class) -> QPlainTextEdit* {
  auto& ctx = b.Ctx();
  auto* dialog = Prim::Opens(ctx, act, window_class, u"notes-shown"_s);
  if (dialog == nullptr) return nullptr;
  auto* edit = dialog->findChild<QPlainTextEdit*>(u"keyNoteEdit"_s);
  if (!b.Expect(edit != nullptr && edit->isVisible(), u"note-box"_s) ||
      !b.Expect(dialog->focusWidget() == edit, u"note-box-has-focus"_s)) {
    return nullptr;
  }
  return edit;
}

/// Notes of the row holding @p needle in @p table, from the menu of the
/// window it is in.
auto OpenNotes(Battle& b, QTableView* table, const QString& needle,
               const char* window_class = kKeyDetailsClass) -> QPlainTextEdit* {
  auto& ctx = b.Ctx();
  if (!Prim::Live(ctx) || table == nullptr ||
      !SelectKeyRow(ctx, table, needle.toLatin1().constData())) {
    return nullptr;
  }
  auto* action = table->window()->findChild<QAction*>(u"key_notes"_s);
  return OpensNotes(
      b, [&]() { Prim::Trigger(ctx, action, u"notes"_s); }, window_class);
}

auto CloseNotes(Battle& b, QPlainTextEdit* edit) -> bool {
  return edit != nullptr &&
         Prim::Close(b.Ctx(), edit->window(), u"notes-closed"_s);
}

/// Write @p note on the row holding @p needle; closing the window keeps it.
auto WriteNote(Battle& b, QTableView* table, const QString& needle,
               const QString& note, const char* window_class = kKeyDetailsClass)
    -> bool {
  auto* edit = OpenNotes(b, table, needle, window_class);
  if (edit == nullptr) return false;
  edit->selectAll();
  edit->insertPlainText(note);
  return CloseNotes(b, edit);
}

/// One key pressed in whatever has the focus of @p widget's window.
void Press(QWidget* widget, int key, const QString& text = {},
           Qt::KeyboardModifiers modifiers = Qt::NoModifier) {
  auto* target = widget->window()->focusWidget();
  QKeyEvent down(QEvent::KeyPress, key, modifiers, text);
  QApplication::sendEvent(target != nullptr ? target : widget, &down);
}

/// Type @p nickname in place of the one in the box above @p edit, or clear it
/// when empty: a press for each, as from a keyboard. The box, or null.
auto TypeNickname(Battle& b, QPlainTextEdit* edit, const QString& nickname)
    -> QLineEdit* {
  if (edit == nullptr) return nullptr;
  auto* box = edit->window()->findChild<QLineEdit*>(u"keyNicknameEdit"_s);
  if (!b.Expect(box != nullptr && box->isVisible(), u"nickname-box"_s)) {
    return nullptr;
  }
  box->setFocus();
  box->selectAll();
  if (nickname.isEmpty()) Press(box, Qt::Key_Delete);
  for (const auto c : nickname) Press(box, 0, QString(c));
  b.Expect(box->text() == nickname, u"nickname-typed"_s, box->text());
  return box;
}

/// Type @p nickname, or clear it when empty, on the row holding @p needle in
/// the main window's list; closing the window keeps it.
auto WriteNickname(Battle& b, const QString& needle, const QString& nickname)
    -> bool {
  auto* edit = OpenNotes(b, b.KeyList(), needle);
  return TypeNickname(b, edit, nickname) != nullptr && CloseNotes(b, edit);
}

/// Search the list @p table is in for @p text: @p rows of it are left,
/// the first of them @p first when given.
auto Finds(Battle& b, QTableView* table, const QString& text, int rows,
           const QString& label, const QString& first = {}) -> bool {
  auto& ctx = b.Ctx();
  if (!Prim::Live(ctx) || table == nullptr) return false;
  auto* search = table->window()->findChild<QLineEdit*>(u"searchBarEdit"_s);
  if (!b.Expect(search != nullptr, u"search-box"_s)) return false;
  return ctx.WaitUntil(
      [&]() { search->setText(text); },
      [&]() {
        return table->model()->rowCount() == rows &&
               (first.isEmpty() || RowOf(table, first) == 0);
      },
      {}, label,
      [&]() { return u"rows=%1"_s.arg(table->model()->rowCount()); });
}

/// Typed, closed and opened again: kept, and it finds the key.
auto KeyNote(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto* edit = OpenNotes(b, b.KeyList(), b.Own());
  if (edit == nullptr ||
      !b.Expect(edit->toPlainText().isEmpty(), u"no-note-yet"_s)) {
    return false;
  }
  edit->insertPlainText(kNote);
  ctx.Step(u"note-typed"_s);
  CloseNotes(b, edit);

  edit = OpenNotes(b, b.KeyList(), b.Own());
  if (edit == nullptr || !b.Expect(edit->toPlainText() == kNote, u"note-kept"_s,
                                   edit->toPlainText())) {
    return false;
  }
  CloseNotes(b, edit);
  Finds(b, b.KeyList(), u"zebra"_s, 1, u"found-by-note"_s, b.Own());
  return b.Ok();
}

/// A nickname typed above the note names the key in the list, finds it as its
/// own name still does, and gives way to that name once it is cleared.
auto KeyNickname(BattleContext& ctx) -> bool {
  const auto nickname = u"Zebra Bob"_s;
  const auto grace = Prim::Grace();
  Battle b(ctx);
  b.Import(grace);
  const auto fpr = b.FingerprintOf(grace.email);
  const auto own = [&]() {
    for (const auto& key : KeysOf(b)) {
      if (key->Fingerprint() == fpr) return key->Name();
    }
    return QString{};
  }();
  const auto rows = b.Ok() ? b.KeyList()->model()->rowCount() : 0;
  if (!WriteNickname(b, grace.email, nickname)) return false;
  b.Expect(RowOf(b.KeyList(), nickname) >= 0, u"list-shows-the-nickname"_s);
  b.Expect(RowOf(b.KeyList(), own) < 0, u"in-the-names-place"_s, own);
  ctx.Step(u"nickname-in-the-list"_s);
  Finds(b, b.KeyList(), u"zebra"_s, 1, u"found-by-nickname"_s, nickname);
  Finds(b, b.KeyList(), own, 1, u"found-by-own-name"_s, nickname);
  Finds(b, b.KeyList(), {}, rows, u"search-cleared"_s);

  // Told to nobody else: a copy of the key has its own name only.
  auto mgmt = b.OpenKeyMgmt(b.Own());
  mgmt.CopyPublicKey(grace.email);
  b.Expect(!Prim::Clipboard().contains(nickname), u"not-on-the-clipboard"_s);
  mgmt.Close();

  // A right-to-left one stands beside its title too, not at the far edge.
  const auto hebrew = u"\u05d3\u05e0\u05d9"_s;
  if (!WriteNickname(b, nickname, hebrew)) return false;
  auto details = b.OpenDetails(grace.email);
  if (!details.IsOpen()) return false;
  auto* value = details.Dialog()->findChild<QLabel*>(u"keyNicknameValue"_s);
  if (!b.Expect(value != nullptr && value->text() == hebrew,
                u"details-show-the-nickname"_s)) {
    return false;
  }
  const auto image = value->grab().toImage();
  int ink = 0;
  for (auto blank = true; blank && ink < image.width(); ++ink) {
    for (int y = 0; y < image.height(); ++y) {
      blank = blank && image.pixel(ink, y) == image.pixel(0, 0);
    }
  }
  b.Expect(ink < image.width() / 2, u"nickname-beside-its-title"_s,
           u"%1 of %2"_s.arg(ink).arg(image.width()));
  Prim::Close(ctx, details.Dialog(), u"details-closed"_s);

  if (!WriteNickname(b, grace.email, {})) return false;
  b.Expect(RowOf(b.KeyList(), own) >= 0, u"own-name-again"_s, own);
  return b.Ok();
}

/// The nickname box from the keyboard: Enter keeps what is there and presses
/// nothing, Tab goes on to the note, a paste is cut at the limit and can be
/// taken back, Esc closes the window and loses nothing.
auto NicknameKeyboard(BattleContext& ctx) -> bool {
  Battle b(ctx);
  const auto fpr = b.FingerprintOf(b.Own());
  auto* edit = OpenNotes(b, b.KeyList(), b.Own());
  auto* box = TypeNickname(b, edit, u"Okapi "_s);
  if (box == nullptr) return false;
  auto* dialog = edit->window();

  Press(box, Qt::Key_Return, u"\r"_s);
  b.Expect(dialog->isVisible(), u"enter-closes-nothing"_s);
  b.Expect(QApplication::activeModalWidget() == nullptr ||
               QApplication::activeModalWidget() == dialog,
           u"enter-opens-nothing"_s);
  b.Expect(KeptNickname(b, fpr) == u"Okapi"_s, u"enter-keeps-it"_s,
           KeptNickname(b, fpr));

  Press(box, Qt::Key_Tab, u"\t"_s);
  b.Expect(dialog->focusWidget() == edit, u"tab-goes-to-the-note"_s);
  Press(edit, Qt::Key_Backtab, {}, Qt::ShiftModifier);
  b.Expect(dialog->focusWidget() == box, u"and-back"_s);

  // Lines and tabs of a paste are one line; what does not fit is not kept.
  QApplication::clipboard()->setText(u"Zebra\n\tBob "_s + QString(99, u'z'));
  box->selectAll();
  box->paste();
  b.Expect(box->text().size() == kMaxKeyNicknameLength, u"paste-is-cut"_s,
           box->text());
  Press(box, Qt::Key_Return, u"\r"_s);
  b.Expect(KeptNickname(b, fpr).startsWith(u"Zebra Bob z"_s),
           u"paste-is-one-line"_s, KeptNickname(b, fpr));
  b.Expect(box->text() == KeptNickname(b, fpr), u"shown-as-kept"_s,
           box->text());

  // Both within one second, and closed by Esc with the box still in use.
  edit->insertPlainText(kNote);
  TypeNickname(b, edit, u"Okapi two"_s);
  box->undo();
  box->redo();
  b.Expect(box->text() == u"Okapi two"_s, u"undo-and-redo"_s, box->text());
  Press(box, Qt::Key_Escape);
  Prim::WaitFor(
      ctx, []() { return Prim::NoneShown(kKeyDetailsClass); },
      u"esc-closes-the-window"_s);
  b.Expect(KeptNickname(b, fpr) == u"Okapi two"_s, u"nickname-kept-by-esc"_s,
           KeptNickname(b, fpr));
  b.Expect(KeptNote(b, fpr) == kNote, u"note-kept-by-esc"_s, KeptNote(b, fpr));
  return b.Ok();
}

/// Two keys of the same nickname are told apart wherever one is chosen or
/// decided on, and stay two rows with checks of their own.
auto SameNickname(BattleContext& ctx) -> bool {
  const auto nickname = u"Okapi"_s;
  const auto grace = Prim::Grace();
  const auto peggy = Prim::Peggy();
  Battle b(ctx, u"text for one okapi"_s);
  b.Import(grace);
  b.Import(peggy);
  WriteNickname(b, grace.email, nickname);
  WriteNickname(b, peggy.email, nickname);
  if (!b.Ok()) return false;
  const auto rows = b.KeyList()->model()->rowCount();
  Finds(b, b.KeyList(), nickname, 2, u"both-found"_s);
  Finds(b, b.KeyList(), peggy.email, 1, u"one-by-its-address"_s, nickname);
  Finds(b, b.KeyList(), {}, rows, u"search-cleared"_s);

  auto settings = b.OpenSettings("GpgFrontend::UI::GeneralTab");
  Prim::Tick(ctx,
             Prim::Await<QCheckBox>(
                 ctx, settings.Page(),
                 Prim::By::Name(u"confirmMultipleRecipientsCheckBox"_s),
                 u"confirm-recipients-offered"_s),
             true, u"confirm-recipients"_s);
  settings.Ok();
  if (!b.Ok()) return false;
  b.Tick({grace.email, peggy.email});
  Prim::OnWindow(
      ctx, u"recipients-asked"_s, u"QMessageBox"_s,
      [&](QWidget* w) {
        auto* box = qobject_cast<QMessageBox*>(w);
        const auto listed = box != nullptr ? box->informativeText() : QString{};
        b.Expect(listed.contains(grace.email) && listed.contains(peggy.email),
                 u"told-apart-by-address"_s, listed);
        if (box != nullptr) box->reject();
      },
      u"Encrypt to 2 recipients"_s);
  b.Do(Prim::Op::kENCRYPT, Prim::Want::kCANCELLED);

  // Deleting one asks about that one, and leaves the other its nickname.
  const auto fpr = b.FingerprintOf(peggy.email);
  auto mgmt = b.OpenKeyMgmt(peggy.email);
  mgmt.Select(grace.email);
  Prim::OnWindow(ctx, u"which-one"_s, u"QMessageBox"_s, [&](QWidget* w) {
    auto* box = qobject_cast<QMessageBox*>(w);
    const auto said =
        box != nullptr ? box->text() + box->informativeText() : QString{};
    b.Expect(said.contains(nickname) && said.contains(grace.email) &&
                 !said.contains(peggy.email),
             u"deletion-names-the-one"_s, said);
    if (box != nullptr) box->button(QMessageBox::Yes)->click();
  });
  Prim::Trigger(ctx, mgmt.Action(u"delete_selected_keys"_s), u"delete"_s);
  Prim::WaitFor(
      ctx,
      [&]() {
        return KeysOf(b).size() > 0 && RowOf(mgmt.Table(), grace.email) < 0;
      },
      u"one-gone"_s);
  b.Expect(KeptNickname(b, fpr) == nickname, u"the-other-keeps-it"_s,
           KeptNickname(b, fpr));
  return b.Ok();
}

/// Where a key is decided on or verified, the nickname comes with the key's
/// own name: the recipients asked about, the passphrase prompt, the report.
auto NicknameInUse(BattleContext& ctx) -> bool {
  const auto nickname = u"Zebra <b>Bob</b>"_s;
  const auto peggy = Prim::Peggy();
  Battle b(ctx, u"text for the zebra"_s);
  b.Import(peggy);
  const auto own = [&]() {
    const auto fpr = b.FingerprintOf(peggy.email);
    for (const auto& key : KeysOf(b)) {
      if (key->Fingerprint() == fpr) return key->Name();
    }
    return QString{};
  }();
  WriteNickname(b, peggy.email, nickname);

  auto settings = b.OpenSettings("GpgFrontend::UI::GeneralTab");
  Prim::Tick(ctx,
             Prim::Await<QCheckBox>(
                 ctx, settings.Page(),
                 Prim::By::Name(u"confirmMultipleRecipientsCheckBox"_s),
                 u"confirm-recipients-offered"_s),
             true, u"confirm-recipients"_s);
  settings.Ok();
  if (!b.Ok()) return false;

  // Shown as typed: its tags are text, not markup.
  b.Tick({b.Own(), peggy.email});
  Prim::OnWindow(
      ctx, u"recipients-asked"_s, u"QMessageBox"_s,
      [&](QWidget* w) {
        auto* box = qobject_cast<QMessageBox*>(w);
        const auto listed = box != nullptr ? box->informativeText() : QString{};
        b.Expect(listed.contains(nickname.toHtmlEscaped() + u" ("_s +
                                 own.toHtmlEscaped() + u')'),
                 u"both-names-listed"_s, listed);
        if (box != nullptr) box->reject();
      },
      u"Encrypt to 2 recipients"_s);
  b.Do(Prim::Op::kENCRYPT, Prim::Want::kCANCELLED);

  b.Tick({peggy.email});
  // GnuPG asks through its own pinentry, which knows no nicknames.
  if (b.Engine() == BattleEngine::kRPGP) {
    Prim::OnWindow(
        ctx, u"passphrase-asked"_s, u"GpgFrontend::UI::PassphraseDialog"_s,
        [&](QWidget* dialog) {
          const auto text = Prim::LabelsText(dialog);
          b.Expect(text.contains(nickname) && text.contains(peggy.email),
                   u"prompt-names-the-key-twice"_s, text);
          for (auto* edit : dialog->findChildren<QLineEdit*>()) {
            if (edit->echoMode() == QLineEdit::Password) {
              edit->setText(peggy.passphrase);
            }
          }
          if (auto* ok = Prim::AcceptButtonOf(dialog); ok != nullptr)
            ok->click();
        });
  } else {
    b.Answer(u"sign-passphrase"_s, {peggy.passphrase});
  }
  b.Do(Prim::Op::kSIGN);
  b.Do(Prim::Op::kVERIFY);
  if (!b.Ok()) return false;
  const auto* board = b.Window()->findChild<UI::InfoBoardWidget*>();
  if (!b.Expect(board != nullptr, u"info-board"_s)) return false;
  QString report;
  for (const auto& object : board->CurrentReport().objects) {
    report += object.raw_report;
  }
  b.Expect(report.contains(nickname) && report.contains(own) &&
               report.contains(peggy.email),
           u"report-names-the-signer-twice"_s, report);
  ctx.Step(u"nickname-in-the-report"_s);
  return b.Ok();
}

/**
 * @brief Every key the database has takes a note of its own: public or with
 *        its secret, revoked, expired, without an email, v4 and v6 alike.
 */
auto EveryKind(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.Import(Prim::Peggy());
  b.Import(Prim::Grace());
  b.Import(b.Fixture(u"battle/note-readers.asc"_s), u"Nameless Reader"_s);
  if (!b.Ok()) return false;

  // Key Management lists them all; the main window only those of use.
  auto mgmt = b.OpenKeyMgmt(b.Own());
  auto* all = mgmt.Table();
  if (all == nullptr) return false;
  const auto keys = KeysOf(b);
  b.Expect(keys.size() >= 5, u"several-keys"_s, QString::number(keys.size()));
  for (const auto& key : keys) {
    const auto facts = u"%1 v%2%3%4%5"_s.arg(key->UID())
                           .arg(b.KeyVersionOf(key->Email()))
                           .arg(key->IsRevoked() ? u" revoked"_s : QString())
                           .arg(key->IsExpired() ? u" expired"_s : QString())
                           .arg(key->IsPrivateKey() ? u" secret"_s : QString());
    ctx.Step(u"note-on:"_s + facts);
    auto* edit = OpenNotes(b, all, key->ID());
    if (edit == nullptr) return false;
    edit->insertPlainText(u"zebra <"_s + key->ID() + u'>');
    TypeNickname(b, edit, u"okapi "_s + key->ID().right(8));
    CloseNotes(b, edit);
  }
  for (const auto& key : keys) {
    const auto note = u"zebra <"_s + key->ID() + u'>';
    b.Expect(KeptNote(b, key->Fingerprint()) == note, u"own-note-kept"_s,
             key->UID() + u": "_s + KeptNote(b, key->Fingerprint()));
    Finds(b, all, u'<' + key->ID().toLower() + u'>', 1,
          u"found-by-its-own-note"_s, key->ID());
    const auto nickname = u"okapi "_s + key->ID().right(8);
    b.Expect(RowOf(all, nickname) == 0, u"listed-by-its-nickname"_s,
             key->UID());
    Finds(b, all, nickname, 1, u"found-by-its-nickname"_s, key->ID());
    // The name's tooltip shows the note, as written.
    auto* model = all->model();
    auto told = false;
    for (int col = 0; col < model->columnCount(); ++col) {
      const auto tip = model->index(0, col).data(Qt::ToolTipRole).toString();
      told = told || (tip.contains(note) && !Qt::mightBeRichText(tip));
    }
    b.Expect(told, u"tooltip-shows-the-note"_s, key->UID());
  }
  Finds(b, all, u"zebra"_s, static_cast<int>(keys.size()), u"all-found"_s);
  return b.Ok();
}

/// A note is about one key: none selected or several, there is nothing to
/// open, in the main window and in Key Management.
auto OneAtATime(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto* table = b.KeyList();
  auto* notes = b.Action(u"key_notes"_s);
  if (!b.Ok()) return false;

  // Several selected by hand, whatever the menu shows.
  table->setFocus();
  table->selectAll();
  b.Expect(table->selectionModel()->selectedRows().size() > 1,
           u"several-selected"_s);
  notes->trigger();
  table->clearSelection();
  notes->trigger();
  b.Expect(!Prim::Within(
               ctx, 500,
               []() { return VisibleTopLevel(kKeyDetailsClass) != nullptr; }),
           u"no-notes-for-none-or-several"_s);

  auto mgmt = b.OpenKeyMgmt(b.Own());
  if (!mgmt.IsOpen()) return false;
  mgmt.Table()->selectAll();
  auto* entry = mgmt.Action(u"key_notes"_s);
  Prim::WaitFor(
      ctx, [&]() { return entry != nullptr && !entry->isEnabled(); },
      u"several-selected-no-notes"_s);
  mgmt.Select(b.Peer());
  Prim::WaitFor(
      ctx, [&]() { return entry->isEnabled(); }, u"one-selected-notes"_s);

  // From here it opens the same box.
  auto* edit = OpensNotes(
      b, [&]() { Prim::Trigger(ctx, mgmt.PopupEntry({u"Notes"_s}), u"n"_s); },
      kKeyDetailsClass);
  if (edit == nullptr) return false;
  edit->insertPlainText(kNote);
  CloseNotes(b, edit);
  mgmt.Close();
  Finds(b, b.KeyList(), u"zebra"_s, 1, u"found-in-the-main-window"_s);
  return b.Ok();
}

/// A key group carries a note as a key does: from the menu and from its own
/// window, in the search, and gone when the group is deleted.
auto GroupNote(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.NewGroup(kTeam, {b.Own(), b.Peer()});
  auto* groups = b.ShowCategory(u"key_group"_s);
  if (!b.Ok()) return false;
  const auto rows = groups->model()->rowCount();

  auto* edit = OpenNotes(b, groups, kTeam, kGroupClass);
  if (edit == nullptr) return false;
  b.Expect(edit->placeholderText().contains(u"group"_s), u"asks-of-a-group"_s,
           edit->placeholderText());
  edit->insertPlainText(kNote);
  CloseNotes(b, edit);
  const auto id = GroupId(b, kTeam);
  b.Expect(KeptNote(b, id) == kNote, u"group-note-kept"_s);
  Finds(b, groups, u"zebra"_s, 1, u"group-found-by-note"_s);
  Finds(b, groups, {}, rows, u"search-cleared"_s);

  // Opened as usual the members show, and the note is one tab away.
  auto group = b.OpenGroup(kTeam);
  if (!group.IsOpen()) return false;
  auto* tabs = group.Dialog()->findChild<QTabWidget*>();
  edit = group.Dialog()->findChild<QPlainTextEdit*>(u"keyNoteEdit"_s);
  if (!b.Expect(tabs != nullptr && tabs->currentIndex() == 0 &&
                    edit != nullptr && !edit->isVisible(),
                u"members-shown-first"_s)) {
    return false;
  }
  tabs->setCurrentIndex(1);
  b.Expect(edit->isVisible() && edit->toPlainText() == kNote,
           u"note-one-tab-away"_s);
  edit->moveCursor(QTextCursor::End);
  edit->insertPlainText(u" and since"_s);
  tabs->setCurrentIndex(0);
  b.Expect(KeptNote(b, id) == kNote + u" and since"_s,
           u"kept-on-leaving-the-tab"_s, KeptNote(b, id));

  // The members' filter reads the keys' notes, and follows them.
  auto* members = Prim::Find<QAbstractItemView>(
      group.Dialog(), Prim::By::Class(u"GpgFrontend::UI::KeyTreeView"_s));
  QLineEdit* filter = nullptr;
  for (auto* line : group.Dialog()->findChildren<QLineEdit*>()) {
    if (line->placeholderText().contains(u"member"_s, Qt::CaseInsensitive))
      filter = line;
  }
  if (!b.Expect(members != nullptr && filter != nullptr,
                u"members-and-filter"_s)) {
    return false;
  }
  filter->setText(u"okapi"_s);
  Prim::WaitFor(
      ctx, [&]() { return members->model()->rowCount() == 0; },
      u"no-member-by-that-note"_s);
  b.ShowCategory(u"default"_s);
  WriteNote(b, b.KeyList(), b.Peer(), u"okapi keeper"_s);
  Prim::WaitFor(
      ctx, [&]() { return members->model()->rowCount() == 1; },
      u"member-filter-follows-the-note"_s,
      [&]() { return QString::number(members->model()->rowCount()); });
  filter->clear();

  // Refused, nothing goes; confirmed, the note goes with the group.
  Prim::OnMessageBox(ctx, u"keep-the-group"_s, u"Your note on this group"_s,
                     QMessageBox::No);
  Prim::Click(ctx, group.Dialog(), Prim::By::Text(u"Delete Group"_s),
              u"delete-group"_s);
  b.Expect(!KeptNote(b, id).isEmpty(), u"kept-when-refused"_s);
  Prim::OnMessageBox(ctx, u"delete-the-group"_s, u"Your note on this group"_s,
                     QMessageBox::Yes);
  edit->insertPlainText(u" typed last"_s);
  Prim::Click(ctx, group.Dialog(), Prim::By::Text(u"Delete Group"_s),
              u"delete-group-again"_s);
  Prim::WaitFor(
      ctx, []() { return Prim::NoneShown(kGroupClass); },
      u"group-window-gone"_s);
  b.Expect(GroupId(b, kTeam).isEmpty(), u"group-gone"_s);
  b.Expect(KeptNote(b, id).isEmpty(), u"group-note-gone"_s, KeptNote(b, id));
  return b.Ok();
}

/// Deleted, a key takes its note along, also one still being typed in a
/// window left open; kept when the deletion is refused.
auto DeletedKey(BattleContext& ctx) -> bool {
  const auto grace = Prim::Grace();
  Battle b(ctx);
  b.Import(grace);
  const auto fpr = b.FingerprintOf(grace.email);
  WriteNote(b, b.KeyList(), grace.email, kNote);
  WriteNickname(b, grace.email, u"Okapi"_s);
  auto* edit = OpenNotes(b, b.KeyList(), grace.email);
  if (edit == nullptr) return false;
  auto* details = edit->window();
  TypeNickname(b, edit, u"Okapi typing"_s);
  edit->moveCursor(QTextCursor::End);
  edit->insertPlainText(u", typing"_s);

  auto mgmt = b.OpenKeyMgmt(grace.email);
  mgmt.Select(grace.email);
  Prim::OnMessageBox(ctx, u"deletion-refused"_s, u"Your note on this key"_s,
                     QMessageBox::No);
  Prim::Trigger(ctx, mgmt.Action(u"delete_selected_keys"_s), u"delete"_s);
  b.Expect(!KeptNote(b, fpr).isEmpty(), u"kept-when-refused"_s);
  b.Expect(!KeptNickname(b, fpr).isEmpty(), u"nickname-kept-when-refused"_s);
  if (!b.Ok()) return false;

  edit->insertPlainText(u" more"_s);
  mgmt.Delete(grace.email);
  b.Expect(KeptNote(b, fpr).isEmpty(), u"note-gone-with-the-key"_s,
           KeptNote(b, fpr));
  // The window of the deleted key, if it is still there.
  if (details->isVisible()) {
    edit->insertPlainText(u" and more"_s);
    TypeNickname(b, edit, u"Okapi again"_s);
    Prim::Close(ctx, details, u"details-closed"_s);
  }
  b.Expect(KeptNickname(b, fpr).isEmpty(), u"no-nickname-on-a-deleted-key"_s,
           KeptNickname(b, fpr));
  b.Expect(KeptNote(b, fpr).isEmpty(), u"no-note-on-a-deleted-key"_s,
           KeptNote(b, fpr));
  mgmt.Close();

  b.Import(grace);
  edit = OpenNotes(b, b.KeyList(), grace.email);
  if (edit == nullptr) return false;
  b.Expect(edit->toPlainText().isEmpty(), u"starts-without-a-note"_s,
           edit->toPlainText());
  b.Expect(edit->window()
               ->findChild<QLineEdit*>(u"keyNicknameEdit"_s)
               ->text()
               .isEmpty(),
           u"starts-without-a-nickname"_s);
  CloseNotes(b, edit);
  return b.Ok();
}

/// The key databases are reloaded under an open note: what was typed goes on
/// to the database's new channel.
auto Reload(BattleContext& ctx) -> bool {
  Battle b(ctx);
  const auto fpr = b.FingerprintOf(b.Own());
  auto* edit = OpenNotes(b, b.KeyList(), b.Own());
  if (edit == nullptr) return false;
  const QPointer<QPlainTextEdit> box(edit);
  const auto before = b.Window()->GetCurrentGpgContextChannel();
  for (int round = 0; round < 3 && b.Ok(); ++round) {
    edit->insertPlainText(u"round %1. "_s.arg(round));
    TypeNickname(b, edit, u"Okapi %1"_s.arg(round));
    UI::ApplyKeyDatabaseChanges({}, b.Window());
    edit->insertPlainText(u"meanwhile %1. "_s.arg(round));
    Prim::WaitFor(
        ctx, []() { return !UI::IsApplyingKeyDatabaseChanges(); },
        u"reloaded"_s);
  }
  const auto want =
      u"round 0. meanwhile 0. round 1. meanwhile 1. round 2. meanwhile 2. "_s;
  if (!b.Expect(box != nullptr && box->isEnabled(), u"box-still-usable"_s)) {
    return false;
  }
  b.Expect(b.Window()->GetCurrentGpgContextChannel() != before,
           u"on-another-channel"_s);
  Prim::WaitFor(
      ctx, [&]() { return KeptNote(b, fpr) == want; }, u"kept-after-reload"_s,
      [&]() { return KeptNote(b, fpr); });
  b.Expect(KeptNickname(b, fpr) == u"Okapi 2"_s,
           u"nickname-kept-after-reload"_s, KeptNickname(b, fpr));
  CloseNotes(b, edit);
  b.Expect(RowOf(b.KeyList(), u"Okapi 2"_s) >= 0,
           u"listed-by-it-after-reload"_s);
  return b.Ok();
}

/// The same key in two key databases has a note in each.
auto TwoDatabases(BattleContext& ctx) -> bool {
  const auto name = u"Battle Second"_s;
  const auto grace = Prim::Grace();
  const auto home = ctx.Keys().database_name.isEmpty()
                        ? u"Built-in"_s
                        : ctx.Keys().database_name;
  Battle b(ctx);
  b.Import(grace);
  WriteNote(b, b.KeyList(), grace.email, u"at home"_s);
  WriteNickname(b, grace.email, u"Home Okapi"_s);

  auto add = b.OpenSettings(kKeyDatabasesTab);
  KeyDatabasesPage(add).Add(name);
  add.Ok();
  Prim::WaitFor(
      ctx, [&]() { return b.DatabaseOffered(name); }, u"database-offered"_s);
  b.SwitchDatabase(name, {});
  b.Import(grace);
  const auto fpr = b.FingerprintOf(grace.email);
  b.Expect(KeptNote(b, fpr).isEmpty(), u"no-note-in-the-new-database"_s,
           KeptNote(b, fpr));
  b.Expect(RowOf(b.KeyList(), u"Okapi"_s) < 0,
           u"no-nickname-in-the-new-database"_s);
  WriteNote(b, b.KeyList(), grace.email, u"at work"_s);
  WriteNickname(b, grace.email, u"Work Okapi"_s);
  Finds(b, b.KeyList(), u"at home"_s, 0, u"home-note-not-found-here"_s);
  Finds(b, b.KeyList(), {}, 1, u"search-cleared"_s);

  b.SwitchDatabase(home, b.Own());
  b.Expect(KeptNote(b, fpr) == u"at home"_s, u"home-note-untouched"_s,
           KeptNote(b, fpr));
  b.Expect(RowOf(b.KeyList(), u"Home Okapi"_s) >= 0 &&
               RowOf(b.KeyList(), u"Work Okapi"_s) < 0,
           u"home-nickname-shown"_s, KeptNickname(b, fpr));
  auto* edit = OpenNotes(b, b.KeyList(), grace.email);
  if (edit == nullptr) return false;
  b.Expect(edit->toPlainText() == u"at home"_s, u"home-note-shown"_s);
  CloseNotes(b, edit);
  return b.Ok();
}

/// Notes and nicknames are for this profile only: in no export, no log, and not
/// readable in any file of it.
auto StaysHere(BattleContext& ctx) -> bool {
  const auto secret = u"zebra-crossing-at-midnight"_s;
  Battle b(ctx);
  const auto nickname = u"okapi-of-the-night"_s;
  WriteNote(b, b.KeyList(), b.Own(), secret);
  WriteNickname(b, b.Own(), nickname);
  auto mgmt = b.OpenKeyMgmt(b.Own());
  mgmt.CopyPublicKey(b.Own());
  b.Expect(!Prim::Clipboard().contains(secret) &&
               !Prim::Clipboard().contains(nickname),
           u"not-on-the-clipboard"_s);
  const auto path = b.NewPath(u"own-secret.asc"_s);
  mgmt.ExportPrivate(b.Own(), path);
  const auto exported = b.ReadFile(path);
  b.Expect(!exported.contains(secret.toUtf8()) &&
               !exported.contains(nickname.toUtf8()),
           u"not-in-an-export"_s);
  mgmt.Close();
  if (!b.Ok()) return false;

  // The bytes as they are, and as Qt would write the text.
  QList<QByteArray> needles;
  for (const auto& text : {secret, nickname}) {
    needles << text.toUtf8()
            << QByteArray(reinterpret_cast<const char*>(text.utf16()),
                          text.size() * 2);
  }
  int files = 0;
  QStringList readable;
  auto& station = GlobalSettingStation::GetInstance();
  for (const auto& root : {station.GetAppDataPath(), station.GetAppLogPath()}) {
    QDirIterator it(root, QDir::Files | QDir::Hidden,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
      QFile file(it.next());
      if (!file.open(QIODevice::ReadOnly)) continue;
      ++files;
      const auto data = file.readAll();
      for (const auto& needle : needles) {
        if (data.contains(needle)) readable << file.fileName();
      }
    }
  }
  b.Expect(files > 0, u"files-read"_s, QString::number(files));
  b.Expect(readable.isEmpty(), u"not-readable-on-disk"_s,
           readable.join(u", "_s));
  return b.Ok();
}

/// What is done to a key leaves its note alone, and revoking it, which closes
/// the window, keeps what was just typed.
auto ChangedKey(BattleContext& ctx) -> bool {
  Battle b(ctx);
  const auto fpr = b.FingerprintOf(b.Own());
  const auto path = b.NewPath(u"revoke.asc"_s);
  auto details = b.OpenDetails(b.Own());
  if (!details.IsOpen()) return false;
  auto* tabs = details.Dialog()->findChild<QTabWidget*>();
  auto* edit = details.Dialog()->findChild<QPlainTextEdit*>(u"keyNoteEdit"_s);
  if (!b.Expect(tabs != nullptr && edit != nullptr, u"note-box"_s)) {
    return false;
  }
  tabs->setCurrentIndex(tabs->count() - 1);
  edit->insertPlainText(kNote);
  TypeNickname(b, edit, u"Okapi"_s);
  details.SetExpiry(400);
  details.AddUid(u"Another Name"_s, u"another@example.org"_s);
  b.Expect(KeptNote(b, fpr) == kNote, u"note-kept-through-changes"_s,
           KeptNote(b, fpr));
  b.Expect(RowOf(b.KeyList(), u"Okapi"_s) >= 0,
           u"nickname-kept-through-changes"_s, KeptNickname(b, fpr));

  details.GenerateRevocation(path);
  tabs->setCurrentIndex(tabs->count() - 1);
  edit->moveCursor(QTextCursor::End);
  edit->insertPlainText(u", revoked"_s);
  details.ImportRevocation(path);
  Prim::WaitFor(
      ctx, []() { return Prim::NoneShown(kKeyDetailsClass); },
      u"details-closed-by-revoking"_s);
  b.Expect(KeptNote(b, fpr) == kNote + u", revoked"_s,
           u"typed-text-kept-when-revoked"_s, KeptNote(b, fpr));
  b.Expect(KeptNickname(b, fpr) == u"Okapi"_s, u"nickname-kept-when-revoked"_s,
           KeptNickname(b, fpr));

  // The main window lists it no longer.
  auto mgmt = b.OpenKeyMgmt(b.Peer());
  edit = OpenNotes(b, mgmt.Table(), b.Own());
  if (edit == nullptr) return false;
  b.Expect(edit->isEnabled() && !edit->isReadOnly(),
           u"revoked-key-still-takes-a-note"_s);
  CloseNotes(b, edit);
  return b.Ok();
}

/// Typed, and the application quit at once with the window still open.
auto TypedThenQuit(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto* edit = OpenNotes(b, b.KeyList(), b.Own());
  if (edit == nullptr) return false;
  edit->insertPlainText(kNote);
  TypeNickname(b, edit, u"Okapi"_s);
  // The run owns the window, and deletes it, and the note's with it, next.
  b.Window()->setAttribute(Qt::WA_DeleteOnClose, false);
  b.Window()->close();
  return b.Expect(!b.Window()->isVisible(), u"window-closed"_s);
}

auto KeptAfterQuit(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.Expect(KeptNote(b, b.FingerprintOf(b.Own())) == kNote,
           u"kept-after-quitting"_s, KeptNote(b, b.FingerprintOf(b.Own())));
  Finds(b, b.KeyList(), u"zebra"_s, 1, u"found-after-quitting"_s);
  b.Expect(RowOf(b.KeyList(), u"Okapi"_s) == 0, u"nickname-after-quitting"_s,
           KeptNickname(b, b.FingerprintOf(b.Own())));
  return b.Ok();
}

}  // namespace

void RegisterKeyNoteBattles(QList<BattleScenario>& scenarios) {
  auto windows = BattleBaseWindows();
  windows.append({QString::fromLatin1(kKeyDetailsClass),
                  QString::fromLatin1(kGroupClass),
                  u"GpgFrontend::UI::KeyMgmt"_s,
                  QString::fromLatin1(Prim::kSettingsDialogClass)});
  const QList<BattleEngine> both{BattleEngine::kGNUPG, BattleEngine::kRPGP};
  const auto add = [&](const QString& name, const QString& tier,
                       const std::function<bool(BattleContext&)>& run) {
    scenarios.append({name, {tier}, both, windows, run});
  };
  add(u"key-note"_s, u"smoke"_s, KeyNote);
  add(u"key-nickname"_s, u"smoke"_s, KeyNickname);
  add(u"key-nickname-in-use"_s, u"full"_s, NicknameInUse);
  add(u"key-nickname-keyboard"_s, u"full"_s, NicknameKeyboard);
  add(u"key-nickname-same"_s, u"full"_s, SameNickname);
  add(u"key-note-every-kind"_s, u"full"_s, EveryKind);
  add(u"key-note-one-at-a-time"_s, u"full"_s, OneAtATime);
  add(u"key-note-group"_s, u"full"_s, GroupNote);
  add(u"key-note-deleted-key"_s, u"full"_s, DeletedKey);
  add(u"key-note-reload"_s, u"full"_s, Reload);
  add(u"key-note-two-databases"_s, u"full"_s, TwoDatabases);
  add(u"key-note-stays-here"_s, u"full"_s, StaysHere);
  add(u"key-note-changed-key"_s, u"full"_s, ChangedKey);
  add(u"key-note-quit"_s, u"full"_s, TypedThenQuit);
  scenarios.last().next_stages = {KeptAfterQuit};
}

}  // namespace GpgFrontend::Screenshot
