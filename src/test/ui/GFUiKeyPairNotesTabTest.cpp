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

#include <gtest/gtest.h>

#include "GpgFrontendTest.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGroup.h"
#include "core/model/GpgPassphraseContext.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/PassphraseDialog.h"
#include "ui/dialog/keypair_details/KeyPairNotesTab.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/widgets/KeyTable.h"

namespace GpgFrontend::Test {

namespace {

constexpr int kChannel = kRpgpChannelForUnitTest;

auto PlainKey(QChar mark) -> GpgKeyPtr {
  GFKeyMetadata meta;
  meta.fpr = QString(40, mark);
  meta.key_id = meta.fpr.right(16);
  meta.key_ver = 4;
  GFSubKeyMetadata primary;
  primary.fpr = meta.fpr;
  primary.key_id = meta.key_id;
  meta.subkeys.append(primary);
  return QSharedPointer<GpgKey>::create(meta);
}

auto EditOf(const UI::KeyPairNotesTab& tab) -> QPlainTextEdit* {
  return tab.findChild<QPlainTextEdit*>(u"keyNoteEdit"_s);
}

}  // namespace

// Nothing to press: leaving the tab is enough, and so is waiting a moment.
TEST(KeyPairNotesTabTest, WhatIsTypedIsKeptWithoutSaving) {
  RunOnMainThread([] {
    const auto key = PlainKey(u'B');
    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    const auto cleanup =
        qScopeGuard([&] { notes.SetNote(key->Fingerprint(), {}); });

    {
      UI::KeyPairNotesTab tab(kChannel, key);
      tab.setAttribute(Qt::WA_DeleteOnClose, false);
      tab.show();
      EditOf(tab)->insertPlainText(u"from the fair"_s);
      tab.hide();
      EXPECT_EQ(notes.NoteOf(key->Fingerprint()), u"from the fair"_s);
    }

    UI::KeyPairNotesTab tab(kChannel, key);
    // Shown again, ready to be added to at its end.
    EXPECT_EQ(EditOf(tab)->toPlainText(), u"from the fair"_s);
    EditOf(tab)->insertPlainText(u" in May"_s);
    QEventLoop loop;
    QObject::connect(UI::UISignalStation::GetInstance(),
                     &UI::UISignalStation::SignalKeyNotesChanged, &loop,
                     &QEventLoop::quit);
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    loop.exec();
    EXPECT_EQ(notes.NoteOf(key->Fingerprint()), u"from the fair in May"_s);
  });
}

// Too much pasted into the middle: the paste is cut, not the note around it.
TEST(KeyPairNotesTabTest, OnlyWhatWasAddedIsCutAtTheLimit) {
  RunOnMainThread([] {
    const auto key = PlainKey(u'C');
    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    ASSERT_TRUE(notes.SetNote(key->Fingerprint(), u"start end"_s));
    const auto cleanup =
        qScopeGuard([&] { notes.SetNote(key->Fingerprint(), {}); });

    UI::KeyPairNotesTab tab(kChannel, key);
    tab.setAttribute(Qt::WA_DeleteOnClose, false);
    tab.show();
    auto* edit = EditOf(tab);
    auto cursor = edit->textCursor();
    cursor.setPosition(5);
    edit->setTextCursor(cursor);
    edit->insertPlainText(QString(kMaxKeyNoteLength, u'x'));

    const auto text = edit->toPlainText();
    EXPECT_EQ(text.size(), int{kMaxKeyNoteLength});
    EXPECT_TRUE(text.startsWith(u"startx"_s));
    EXPECT_TRUE(text.endsWith(u"x end"_s));
    tab.hide();
    EXPECT_EQ(notes.NoteOf(key->Fingerprint()), text);
  });
}

// The search on show follows a note written while it is on.
TEST(KeyPairNotesTabTest, TheKeyTableFindsAKeyByItsNote) {
  RunOnMainThread([] {
    const auto key = PlainKey(u'D');
    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    const auto cleanup =
        qScopeGuard([&] { notes.SetNote(key->Fingerprint(), {}); });

    UI::KeyTable table(
        nullptr,
        QSharedPointer<GpgKeyTableModel>::create(
            kChannel, GpgAbstractKeyPtrList{key, PlainKey(u'E')}),
        GpgKeyTableDisplayMode::kALL, GpgKeyTableColumn::kALL);
    table.SetFilterKeyword(u"fair"_s);
    EXPECT_EQ(table.model()->rowCount(), 0);

    UI::KeyPairNotesTab tab(kChannel, key);
    tab.setAttribute(Qt::WA_DeleteOnClose, false);
    tab.show();
    EditOf(tab)->insertPlainText(u"met at the Fair"_s);
    tab.hide();
    EXPECT_EQ(table.model()->rowCount(), 1);
  });
}

// Text over the limit is cut where it came in; undo then takes back what was
// left of it, and goes on to what was typed before.
TEST(KeyPairNotesTabTest, UndoGetsPastTextThatWasCut) {
  RunOnMainThread([] {
    const auto key = PlainKey(u'A');
    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    const auto cleanup =
        qScopeGuard([&] { notes.SetNote(key->Fingerprint(), {}); });

    UI::KeyPairNotesTab tab(kChannel, key);
    tab.setAttribute(Qt::WA_DeleteOnClose, false);
    tab.show();
    auto* edit = EditOf(tab);
    edit->insertPlainText(u"before"_s);
    // Not right behind it: Qt makes one step of text that follows on.
    edit->moveCursor(QTextCursor::Start);
    edit->insertPlainText(QString(kMaxKeyNoteLength, u'x'));
    ASSERT_EQ(edit->toPlainText().size(), int{kMaxKeyNoteLength});
    ASSERT_TRUE(edit->toPlainText().endsWith(u"xbefore"_s));
    // The typing goes on behind what was put in, not at the note's end.
    EXPECT_EQ(edit->textCursor().position(), kMaxKeyNoteLength - 6);

    edit->undo();
    EXPECT_EQ(edit->toPlainText(), u"before"_s);
    edit->redo();
    EXPECT_EQ(edit->toPlainText().size(), int{kMaxKeyNoteLength});
    edit->undo();
    edit->undo();
    EXPECT_TRUE(edit->toPlainText().isEmpty());
    tab.hide();
  });
}

// What was typed or pasted is what is kept: Qt's own plain text turns a
// non-breaking space into a common one.
TEST(KeyPairNotesTabTest, EveryCharacterIsKeptAsItIs) {
  RunOnMainThread([] {
    const auto key = PlainKey(u'F');
    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    const auto cleanup =
        qScopeGuard([&] { notes.SetNote(key->Fingerprint(), {}); });

    const auto text =
        u"10\u00A0000 \u20AC\ttab \U0001F469\u200D\U0001F4BB e\u0301\n"
        "\u0645\u0631\u062D\u0628\u0627 <b>&amp;</b> \u5F20\u4F1F\n\nend"_s;
    {
      UI::KeyPairNotesTab tab(kChannel, key);
      tab.setAttribute(Qt::WA_DeleteOnClose, false);
      tab.show();
      EditOf(tab)->insertPlainText(text);
      tab.hide();
    }
    EXPECT_EQ(notes.NoteOf(key->Fingerprint()), text);
    EXPECT_TRUE(notes.FlushCache());
    EXPECT_EQ(notes.NoteOf(key->Fingerprint()), text);

    // Opened and only looked at, nothing is written.
    UI::KeyPairNotesTab tab(kChannel, key);
    tab.setAttribute(Qt::WA_DeleteOnClose, false);
    tab.show();
    tab.hide();
    EXPECT_EQ(notes.NoteOf(key->Fingerprint()), text);
  });
}

// Line ends of every kind are line ends, and a character that ends a C string
// does not end the note.
TEST(KeyPairNotesTabTest, OddTextIsNeitherLostNorCutShort) {
  RunOnMainThread([] {
    const auto key = PlainKey(u'2');
    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    const auto cleanup =
        qScopeGuard([&] { notes.SetNote(key->Fingerprint(), {}); });

    UI::KeyPairNotesTab tab(kChannel, key);
    tab.setAttribute(Qt::WA_DeleteOnClose, false);
    tab.show();
    auto* edit = EditOf(tab);
    edit->insertPlainText(u"one\r\ntwo\u2028three\u2029four"_s);
    edit->insertPlainText(u"five"_s + QChar(u'\0') + u"six"_s);
    tab.Save();
    EXPECT_TRUE(notes.FlushCache());
    const auto kept = notes.NoteOf(key->Fingerprint());
    EXPECT_TRUE(kept.startsWith(u"one\ntwo\nthree\nfourfive"_s))
        << kept.toStdString();
    EXPECT_TRUE(kept.endsWith(u"six"_s)) << kept.toStdString();

    // A whole file dropped, or pasted, by mistake: cut before it is laid out,
    // which would take minutes.
    edit->setPlainText(u"end"_s);
    QMimeData file;
    file.setText(QString(20'000'000, u'x'));
    QDragEnterEvent enter(QPoint(1, 1), Qt::CopyAction, &file, Qt::LeftButton,
                          Qt::NoModifier);
    QApplication::sendEvent(edit->viewport(), &enter);
    QDropEvent drop(QPointF(1, 1), Qt::CopyAction, &file, Qt::LeftButton,
                    Qt::NoModifier);
    QElapsedTimer timer;
    timer.start();
    QApplication::sendEvent(edit->viewport(), &drop);
    EXPECT_LT(timer.elapsed(), 5'000);
    EXPECT_EQ(edit->toPlainText().size(), int{kMaxKeyNoteLength});
    // On whichever side it landed, what was there before is whole.
    EXPECT_TRUE(edit->toPlainText().endsWith(u"xend"_s) ||
                edit->toPlainText().startsWith(u"endx"_s))
        << edit->toPlainText().left(20).toStdString();
    tab.hide();
  });
}

// Its key database went away and came back: the box, a part of a window and
// not a window itself, can be typed into again.
TEST(KeyPairNotesTabTest, TheBoxWorksAgainOnceItsDatabaseIsBack) {
  RunOnMainThread([] {
    QWidget window;
    window.setWindowTitle(u"Key Details"_s);
    auto* tab = new UI::KeyPairNotesTab(kChannel, PlainKey(u'3'), &window);
    for (auto* widget : {&window, static_cast<QWidget*>(tab)}) {
      UI::MarkKeyDatabaseLost(widget);
      UI::MarkKeyDatabaseLost(widget);
    }
    EXPECT_FALSE(tab->isEnabled());
    EXPECT_NE(window.windowTitle(), u"Key Details"_s);

    for (auto* widget : {&window, static_cast<QWidget*>(tab)}) {
      UI::MarkKeyDatabaseFound(widget);
    }
    EXPECT_TRUE(tab->isEnabled());
    EXPECT_EQ(window.windowTitle(), u"Key Details"_s);
    EXPECT_TRUE(tab->windowTitle().isEmpty());
  });
}

// The same key open twice: what one box keeps, the other shows, unless it is
// being typed into itself.
TEST(KeyPairNotesTabTest, ASecondBoxOnTheSameKeyFollows) {
  RunOnMainThread([] {
    const auto key = PlainKey(u'1');
    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    const auto cleanup =
        qScopeGuard([&] { notes.SetNote(key->Fingerprint(), {}); });

    UI::KeyPairNotesTab one(kChannel, key);
    UI::KeyPairNotesTab two(kChannel, key);
    for (auto* tab : {&one, &two}) {
      tab->setAttribute(Qt::WA_DeleteOnClose, false);
      tab->show();
    }

    EditOf(one)->insertPlainText(u"from the fair"_s);
    one.Save();
    EXPECT_EQ(EditOf(two)->toPlainText(), u"from the fair"_s);

    EditOf(two)->insertPlainText(u" in May"_s);
    EditOf(one)->insertPlainText(u" in June"_s);
    one.Save();
    EXPECT_EQ(EditOf(two)->toPlainText(), u"from the fair in May"_s);
    two.Save();
    EXPECT_EQ(EditOf(one)->toPlainText(), u"from the fair in May"_s);
    EXPECT_EQ(notes.NoteOf(key->Fingerprint()), u"from the fair in May"_s);
  });
}

// The nickname keeps itself as the note does, apart from it, and every list on
// show names the key by it at once.
TEST(KeyPairNotesTabTest, ANicknameIsKeptAndShownInTheKeyTable) {
  RunOnMainThread([] {
    const auto key = PlainKey(u'F');
    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    const auto cleanup =
        qScopeGuard([&] { notes.RemoveNotes({key->Fingerprint()}); });

    UI::KeyTable table(nullptr,
                       QSharedPointer<GpgKeyTableModel>::create(
                           kChannel, GpgAbstractKeyPtrList{key}),
                       GpgKeyTableDisplayMode::kALL, GpgKeyTableColumn::kALL);
    const auto shown = [&table]() {
      return table.model()
          ->index(0, GpgKeyTableModel::kNAME_COLUMN)
          .data()
          .toString();
    };

    UI::KeyPairNotesTab one(kChannel, key);
    UI::KeyPairNotesTab two(kChannel, key);
    for (auto* tab : {&one, &two}) {
      tab->setAttribute(Qt::WA_DeleteOnClose, false);
      tab->show();
    }
    const auto box = [](const UI::KeyPairNotesTab& tab) {
      return tab.findChild<QLineEdit*>(u"keyNicknameEdit"_s);
    };
    const auto type = [](QLineEdit* edit, const QString& text) {
      edit->selectAll();
      edit->insert(text);
    };
    ASSERT_NE(box(one), nullptr);
    EXPECT_EQ(one.focusProxy(), EditOf(one));

    EditOf(one)->insertPlainText(u"from the fair"_s);
    type(box(one), u" Zebra  Bob "_s);
    one.Save();
    EXPECT_EQ(notes.NicknameOf(key->Fingerprint()), u"Zebra Bob"_s);
    EXPECT_EQ(notes.NoteOf(key->Fingerprint()), u"from the fair"_s);
    EXPECT_EQ(box(two)->text(), u"Zebra Bob"_s);
    EXPECT_EQ(shown(), u"Zebra Bob"_s);
    table.SetFilterKeyword(u"zebra"_s);
    EXPECT_EQ(table.model()->rowCount(), 1);

    // Not over what is being typed in the other window.
    type(box(two), u"Typing"_s);
    type(box(one), u"Robert"_s);
    one.Save();
    EXPECT_EQ(box(two)->text(), u"Typing"_s);
    two.Save();
    EXPECT_EQ(box(one)->text(), u"Typing"_s);

    type(box(one), {});
    one.hide();
    EXPECT_TRUE(notes.NicknameOf(key->Fingerprint()).isEmpty());
    EXPECT_EQ(notes.NoteOf(key->Fingerprint()), u"from the fair"_s);
    table.SetFilterKeyword({});
    EXPECT_EQ(shown(), key->Name());
  });
}

// Named anew, a key goes to its new place in a list sorted by name, still
// selected and checked.
TEST(KeyPairNotesTabTest, ANewNicknameMovesTheKeyInASortedTable) {
  RunOnMainThread([] {
    const auto named = [](QChar mark, const QString& name) {
      GFKeyMetadata meta;
      meta.fpr = QString(40, mark);
      meta.key_id = meta.fpr.right(16);
      meta.key_ver = 4;
      GFUserId uid;
      uid.name = name;
      meta.user_ids.append(uid);
      GFSubKeyMetadata primary;
      primary.fpr = meta.fpr;
      primary.key_id = meta.key_id;
      meta.subkeys.append(primary);
      return QSharedPointer<GpgKey>::create(meta);
    };
    const auto carol = named(u'3', u"Carol"_s);
    UI::KeyTable table(
        nullptr,
        QSharedPointer<GpgKeyTableModel>::create(
            kChannel, GpgAbstractKeyPtrList{named(u'1', u"Ann"_s),
                                            named(u'2', u"Bea"_s), carol}),
        GpgKeyTableDisplayMode::kALL, GpgKeyTableColumn::kALL);
    const auto order = [&table]() {
      QStringList names;
      for (int row = 0; row < table.model()->rowCount(); ++row) {
        names << table.model()
                     ->index(row, GpgKeyTableModel::kNAME_COLUMN)
                     .data()
                     .toString();
      }
      return names.join(u' ');
    };
    table.sortByColumn(GpgKeyTableModel::kNAME_COLUMN, Qt::AscendingOrder);
    ASSERT_EQ(order(), u"Ann Bea Carol"_s);
    table.setCurrentIndex(
        table.model()->index(2, GpgKeyTableModel::kNAME_COLUMN));
    table.model()->setData(table.model()->index(2, 0), Qt::Checked,
                           Qt::CheckStateRole);
    ASSERT_EQ(table.GetCheckedKeys().size(), 1);

    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    const auto cleanup =
        qScopeGuard([&] { notes.RemoveNotes({carol->Fingerprint()}); });
    ASSERT_TRUE(notes.SetNickname(carol->Fingerprint(), u"Aardvark"_s));
    emit UI::UISignalStation::GetInstance() -> SignalKeyNotesChanged();
    EXPECT_EQ(order(), u"Aardvark Ann Bea"_s);
    EXPECT_EQ(table.currentIndex().row(), 0);
    ASSERT_EQ(table.GetSelectedKeys().size(), 1);
    EXPECT_EQ(table.GetSelectedKeys().front()->ID(), carol->ID());
    ASSERT_EQ(table.GetCheckedKeys().size(), 1);
    EXPECT_EQ(table.GetCheckedKeys().front()->ID(), carol->ID());
  });
}

// However it got into the field: a screen reader or a tool that types for the
// user sets the text without a key press. What the box shows of its own is no
// change to keep.
TEST(KeyPairNotesTabTest, ANicknameSetByAnAssistiveToolIsKept) {
  RunOnMainThread([] {
    const auto key = PlainKey(u'7');
    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    const auto cleanup =
        qScopeGuard([&] { notes.RemoveNotes({key->Fingerprint()}); });
    UI::KeyPairNotesTab tab(kChannel, key);
    tab.setAttribute(Qt::WA_DeleteOnClose, false);
    tab.show();
    auto* box = tab.findChild<QLineEdit*>(u"keyNicknameEdit"_s);
    ASSERT_NE(box, nullptr);
    box->setText(u"Zebra Bob"_s);
    tab.Save();
    EXPECT_EQ(notes.NicknameOf(key->Fingerprint()), u"Zebra Bob"_s);

    // Changed elsewhere, and shown here: written by nobody a second time.
    ASSERT_TRUE(notes.SetNickname(key->Fingerprint(), u"Elsewhere"_s));
    emit UI::UISignalStation::GetInstance() -> SignalKeyNotesChanged();
    EXPECT_EQ(box->text(), u"Elsewhere"_s);
    ASSERT_TRUE(notes.SetNickname(key->Fingerprint(), u"Again"_s));
    tab.Save();
    EXPECT_EQ(notes.NicknameOf(key->Fingerprint()), u"Again"_s);
  });
}

// A key group has a name of the user's already.
TEST(KeyPairNotesTabTest, AKeyGroupHasNoNickname) {
  RunOnMainThread([] {
    const GpgAbstractKeyPtr group = QSharedPointer<GpgKeyGroup>::create(
        u"Zebra team"_s, QString{}, QString{}, QStringList{});
    const UI::KeyPairNotesTab tab(kChannel, group);
    EXPECT_EQ(tab.findChild<QLineEdit*>(u"keyNicknameEdit"_s), nullptr);
    EXPECT_NE(EditOf(tab), nullptr);
  });
}

// The prompt says which key it is for in the user's words and in the key's.
TEST(KeyPairNotesTabTest, APassphrasePromptAddsTheNickname) {
  RunOnMainThread([] {
    const auto key = PlainKey(u'9');
    auto& notes = KeyNoteRepository::GetInstance(kChannel);
    ASSERT_TRUE(notes.SetNickname(key->Fingerprint(), u"Zebra <b>Bob</b>"_s));
    const auto cleanup =
        qScopeGuard([&] { notes.RemoveNotes({key->Fingerprint()}); });

    const UI::PassphraseDialog dialog(
        QSharedPointer<GpgPassphraseContext>::create(kChannel, key));
    const QLabel* details = nullptr;
    for (const auto* label : dialog.findChildren<QLabel*>()) {
      if (label->text().contains(u"Nickname: Zebra <b>Bob</b>\n"_s)) {
        details = label;
      }
    }
    ASSERT_NE(details, nullptr);
    EXPECT_TRUE(details->text().contains(key->ID()));
    // As typed: read as markup, it would change how the prompt looks.
    EXPECT_EQ(details->textFormat(), Qt::PlainText);
  });
}

}  // namespace GpgFrontend::Test
