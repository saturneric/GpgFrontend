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

#include <QPlainTextEdit>
#include <QTextDocument>

#include "GpgFrontendTest.h"
#include "ui/function/DocumentReplace.h"
#include "ui/function/UIStyle.h"
#include "ui/widgets/PlainTextEditorPage.h"
#include "ui/widgets/TextEdit.h"
#include "ui/widgets/TextEditTabWidget.h"

namespace GpgFrontend::Test {

// A bare QTextDocument is safe to build on the worker thread these tests run
// on; a QWidget would not be.

TEST(DocumentReplaceTest, UndoableReplaceComesBackWithOneUndo) {
  QTextDocument doc;
  doc.setUndoRedoEnabled(true);
  doc.setPlainText(u"hello"_s);

  UI::ReplaceDocumentText(&doc, u"-----BEGIN PGP MESSAGE-----"_s, true);
  ASSERT_EQ(doc.toPlainText(), "-----BEGIN PGP MESSAGE-----");

  doc.undo();
  EXPECT_EQ(doc.toPlainText(), "hello");

  doc.redo();
  EXPECT_EQ(doc.toPlainText(), "-----BEGIN PGP MESSAGE-----");
}

// Typing before the operation must still be undoable after undoing it.
TEST(DocumentReplaceTest, UndoableReplaceKeepsEarlierHistory) {
  QTextDocument doc;
  doc.setUndoRedoEnabled(true);
  QTextCursor cursor(&doc);
  cursor.insertText(u"typed"_s);

  UI::ReplaceDocumentText(&doc, u"result"_s, true);
  doc.undo();
  ASSERT_EQ(doc.toPlainText(), "typed");

  doc.undo();
  EXPECT_TRUE(doc.toPlainText().isEmpty());
}

// The default: the operation drops the history, so the previous text (the
// plaintext, after an encryption) cannot be brought back.
TEST(DocumentReplaceTest, PlainReplaceDropsTheHistory) {
  QTextDocument doc;
  doc.setUndoRedoEnabled(true);
  QTextCursor cursor(&doc);
  cursor.insertText(u"secret"_s);

  UI::ReplaceDocumentText(&doc, u"result"_s, false);
  doc.undo();

  EXPECT_EQ(doc.toPlainText(), "result");
  EXPECT_TRUE(doc.isUndoRedoEnabled());
}

TEST(DocumentReplaceTest, NullDocumentIsIgnored) {
  UI::ReplaceDocumentText(nullptr, u"x"_s, true);
  UI::ReplaceDocumentText(nullptr, u"x"_s, false);
}

// What a crypto operation reads. toPlainText() turns a no-break space into a
// space and U+2028 into a newline; a signature over either is then a
// signature over text the user never had.
TEST(DocumentReplaceTest, DocumentTextKeepsEveryCharacterAsHeld) {
  QTextDocument doc;
  const auto text = u"price:\u00A0100\u2028next\nline\t \n"_s;
  QTextCursor(&doc).insertText(text);

  EXPECT_EQ(UI::DocumentText(&doc), text);
  EXPECT_EQ(UI::DocumentText(&doc).toUtf8(), QByteArray("price:\xC2\xA0"
                                                        "100\xE2\x80\xA8"
                                                        "next\nline\t \n"));
  // The difference this exists for.
  EXPECT_NE(doc.toPlainText(), text);
}

TEST(DocumentReplaceTest, DocumentTextOfNothingIsEmpty) {
  QTextDocument doc;
  EXPECT_TRUE(UI::DocumentText(&doc).isEmpty());
  EXPECT_TRUE(UI::DocumentText(nullptr).isEmpty());
}

// Quoting marks the document's own lines, never the places a long paragraph
// wraps on screen; an empty last line is left alone.
TEST(DocumentReplaceTest, QuotingMarksEachLineOnce) {
  QTextDocument doc;
  doc.setPlainText(u"first line\n"_s + QString(500, u'x') + u"\n\nlast\n"_s);

  UI::TextEdit::QuoteDocumentLines(&doc);
  EXPECT_EQ(doc.toPlainText(),
            u"> first line\n> "_s + QString(500, u'x') + u"\n> \n> last\n"_s);

  doc.undo();
  EXPECT_EQ(doc.toPlainText(),
            u"first line\n"_s + QString(500, u'x') + u"\n\nlast\n"_s)
      << "one undo step";

  QTextDocument empty;
  UI::TextEdit::QuoteDocumentLines(&empty);
  EXPECT_EQ(empty.toPlainText(), u"> "_s);
}

// A document is written back with the line breaks most of its lines had, so
// one stray LF in a CRLF file does not rewrite every line (nor the reverse).
TEST(DocumentReplaceTest, LineBreaksAreCountedByKind) {
  using UI::PlainTextEditorPage;
  EXPECT_EQ(PlainTextEditorPage::CountLineBreaks("a\r\nb\r\nc\nd"),
            std::make_pair(qsizetype{2}, qsizetype{1}));
  EXPECT_EQ(PlainTextEditorPage::CountLineBreaks("\na\nb\r\n"),
            std::make_pair(qsizetype{1}, qsizetype{2}));
  EXPECT_EQ(PlainTextEditorPage::CountLineBreaks("no breaks\r"),
            std::make_pair(qsizetype{0}, qsizetype{0}));
}

// Only UTF-8 text is opened in the editor: anything else would be shown with
// replacement characters and written back that way by the first save.
TEST(DocumentReplaceTest, OnlyUtf8TextOpensInTheEditor) {
  using W = UI::TextEditTabWidget;
  using P = W::TextFileProblem;
  EXPECT_EQ(W::ClassifyTextFile({}), P::kNONE);
  EXPECT_EQ(W::ClassifyTextFile(u"plain, ümlaut, 鍵"_s.toUtf8()), P::kNONE);
  EXPECT_EQ(W::ClassifyTextFile("\xEF\xBB\xBFwith a BOM"), P::kNONE);
  EXPECT_EQ(W::ClassifyTextFile("caf\xE9 in Latin-1"), P::kNOT_UTF8);
  EXPECT_EQ(W::ClassifyTextFile("cut off \xE9\xA5"), P::kNOT_UTF8);
  EXPECT_EQ(W::ClassifyTextFile(QByteArray("a\0b", 3)), P::kBINARY);
  EXPECT_EQ(W::ClassifyTextFile(QByteArray("\xFF\xFEh\0i\0", 6)), P::kUTF16);
}

// A clear-signed file opens unmodified, with nothing to undo. Its armor is
// dimmed, and that dimming was a format change of the document: made after
// undo was back on, the file showed as changed, and the first Ctrl+Z took the
// dimming away. It is painted now, in the theme's grey of the moment.
TEST(DocumentReplaceTest, ASignedFileOpensUnmodifiedWithItsArmorDimmed) {
  const QByteArray signed_text =
      "-----BEGIN PGP SIGNED MESSAGE-----\n"
      "Hash: SHA256\n"
      "\n"
      "hello\n"
      "-----BEGIN PGP SIGNATURE-----\n"
      "\n"
      "iHUEARYKAB0WIQQ=\n"
      "-----END PGP SIGNATURE-----\n";
  RunOnMainThread([&] {
    UI::PlainTextEditorPage page(u"signed.txt.asc"_s);
    page.LoadFileBytes(signed_text);
    // The highlighter paints on the next turn of the event loop.
    QCoreApplication::processEvents();
    auto* doc = page.GetTextPage()->document();

    EXPECT_FALSE(doc->isModified());
    EXPECT_FALSE(doc->isUndoAvailable());

    // The grey a block is painted in; invalid where it is not dimmed.
    const auto grey_of = [doc](const QString& line) -> QColor {
      const auto block =
          doc->findBlock(static_cast<int>(doc->toPlainText().indexOf(line)));
      for (const auto& range : block.layout()->formats()) {
        if (range.format.hasProperty(QTextFormat::ForegroundBrush)) {
          return range.format.foreground().color();
        }
      }
      return {};
    };
    EXPECT_EQ(grey_of(u"iHUEAR"_s), UI::MutedTextColor(page.palette()));
    EXPECT_EQ(grey_of(u"Hash: SHA256"_s), UI::MutedTextColor(page.palette()));
    EXPECT_FALSE(grey_of(u"hello"_s).isValid());

    // Another theme: the armor follows it, still with nothing to undo.
    auto dark = page.palette();
    dark.setColor(QPalette::WindowText, Qt::white);
    dark.setColor(QPalette::Text, Qt::white);
    dark.setColor(QPalette::Window, Qt::black);
    dark.setColor(QPalette::Base, Qt::black);
    page.setPalette(dark);
    EXPECT_EQ(grey_of(u"iHUEAR"_s), UI::MutedTextColor(page.palette()));
    EXPECT_FALSE(doc->isModified());
    EXPECT_FALSE(doc->isUndoAvailable());
  });
}

// A page still waiting for its file and filled some other way meanwhile (a
// module, an operation's result) keeps what it was given: it stops loading,
// and the file's bytes, arriving late, do not overwrite it.
TEST(DocumentReplaceTest, AFileReadLaterDoesNotOverwriteWhatThePageWasGiven) {
  RunOnMainThread([&] {
    UI::PlainTextEditorPage page(u"loading.txt"_s);
    ASSERT_FALSE(page.ReadDone());
    ASSERT_TRUE(page.GetTextPage()->isReadOnly());

    page.SetOperationResultBytes("result\n");
    EXPECT_TRUE(page.ReadDone());
    EXPECT_FALSE(page.GetTextPage()->isReadOnly());
    EXPECT_TRUE(page.GetTextPage()->isEnabled());

    page.LoadFileBytes("the file\n");
    EXPECT_EQ(page.DocumentBytes(), QByteArray("result\n"));
    EXPECT_TRUE(page.GetTextPage()->document()->isModified());
  });
  RunOnMainThread([&] {
    UI::PlainTextEditorPage page(u"loading.txt"_s);
    page.SetContentFromBytes("module\n");
    EXPECT_TRUE(page.ReadDone());
    page.LoadFileBytes("the file\n");
    EXPECT_EQ(page.DocumentBytes(), QByteArray("module\n"));
  });
}

}  // namespace GpgFrontend::Test
