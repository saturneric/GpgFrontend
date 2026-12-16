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

#include "TextEdit.h"

#include <QtPrintSupport>

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/module/ModuleManager.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/IOUtils.h"
#include "core/utils/MemoryUtils.h"
#include "ui/UIModuleManager.h"
#include "ui/function/DocumentReplace.h"
#include "ui/function/FilePanelPath.h"
#include "ui/lua/LuaMounts.h"
#include "ui/lua/LuaPlacements.h"
#include "ui/widgets/EditorEmptyView.h"
#include "ui/widgets/OpenTabsPopup.h"
#include "ui/widgets/TextEditTabWidget.h"

namespace GpgFrontend::UI {

TextEdit::TextEdit(QWidget* parent)
    : QWidget(parent), prompter_(std::make_unique<TabClosePrompter>()) {
  tab_widget_ = new TextEditTabWidget(this);
  empty_view_ = new EditorEmptyView(this);

  stack_ = new QStackedLayout;
  stack_->addWidget(tab_widget_);
  stack_->addWidget(empty_view_);

  auto* layout = new QVBoxLayout;
  layout->addLayout(stack_);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);
  setLayout(layout);

  connect(tab_widget_, &QTabWidget::tabCloseRequested, this,
          &TextEdit::slot_remove_tab);
  connect(tab_widget_, &TextEditTabWidget::SignalCloseTabsRequested, this,
          [this](const QList<quint64>& ids) { CloseTabs(ids); });
  connect(tab_widget_, &TextEditTabWidget::SignalTabCountChanged, this,
          &TextEdit::update_empty_view);
  connect(tab_widget_, &TextEditTabWidget::SignalOpenTabsListRequested, this,
          &TextEdit::SlotShowOpenTabs);
  connect(empty_view_, &EditorEmptyView::SignalNewTextRequested, this,
          [this]() { SlotNewTab(); });
  connect(empty_view_, &EditorEmptyView::SignalOpenFileRequested, this,
          &TextEdit::SlotOpenFileDialog);

  setAcceptDrops(false);

  SlotNewDefaultWorkspaceTab();
}

auto TextEdit::SlotNewTab() -> QWidget* {
  return tab_widget_->SlotNewPlainTextTab();
}

void TextEdit::SlotNewTabWithContent(QString title, const QString& content) {
  tab_widget_->SlotNewTabWithContent(std::move(title), content);
}

void TextEdit::SlotNewDefaultWorkspaceTab() {
  const auto default_workspace_as =
      SettingItems::kDefaultWorkspaceAs.Read(GetSettings());

  if (default_workspace_as == "file_panel" && IsRunningInSandBox()) {
    // In a sandbox the file panel may not work properly because of the
    // sandbox's restrictions, so the text editor is used as the default
    // workspace instead.
    LOG_W() << "running in a sandbox; switching the default workspace to the "
               "text editor";
    tab_widget_->SlotNewPlainTextTab();

  } else if (default_workspace_as == "file_panel") {
    tab_widget_->SlotOpenDefaultPath();
  } else if (default_workspace_as == "text_editor" ||
             default_workspace_as.isEmpty()) {
    tab_widget_->SlotNewPlainTextTab();
  } else {
    // A module's entry on File > Workspace, such as the Mailbox. Its module
    // places it only after this window is built; if it never does, the text
    // editor, unless restored pages already fill the window.
    Lua::LuaPlacements::OpenWorkspace(
        default_workspace_as, this,
        [this]() { return Lua::LuaPlacements::EditorContext(this); },
        [this]() {
          LOG_W() << "the default workspace is not available; opening the "
                     "text editor";
          if (tab_widget_->count() == 0) tab_widget_->SlotNewPlainTextTab();
        });
  }

  tab_widget_->SlotRestoreTextEditorsCache();
}

void TextEdit::SlotNewFileBrowserTab() {
  auto const target_path =
      QFileDialog::getOpenFileName(this, tr("Open File"), QDir::home().path());

  if (target_path.isEmpty()) return;
  tab_widget_->SlotOpenPath(target_path);
}

void TextEdit::SlotNewFileBrowserTabWithDirectory() {
  auto const target_path = QFileDialog::getExistingDirectory(
      this, tr("Open File"), QDir::home().path());
  if (target_path.isEmpty()) return;
  tab_widget_->SlotOpenPath(target_path);
}

void TextEdit::SlotOpenFile(const QString& path) {
  // All open-time validation (regular/readable file, size limit, binary
  // detection) and its user-facing messages live in
  // TextEditTabWidget::SlotOpenFile (check_text_file_size, read_text_file),
  // so delegate here instead of duplicating the checks and their strings.
  tab_widget_->SlotOpenFile(path);
}

void TextEdit::SlotSave() {
  if (tab_widget_->count() == 0) {
    return;
  }

  auto* page = CurPage();
  if (page == nullptr) return;

  auto type = page->property("type").toString();
  if (type.isEmpty()) {
    QMessageBox::warning(
        this, tr("Unknown Tab Type"),
        tr("The current tab has an unknown type. Cannot save."));
    return;
  }

  LOG_D() << "Saving file for tab type: " << type
          << ", page object name: " << page->objectName();

  auto* text_page = CurPageTextEdit();

  // A module's record held while the module is away: save_page() refuses.
  if (text_page != nullptr && text_page->AwaitsModule()) {
    save_page(text_page, text_page->GetFilePath());
    return;
  }

  // A document its view persists itself: the view saves it.
  if (text_page != nullptr && text_page->IsModulePersisted()) {
    text_page->ModuleSaveRequested(false);
    return;
  }

  // A view may keep its document elsewhere when asked to save it; Save As
  // always means a file.
  if (text_page != nullptr && text_page->PrimaryViewTakeSave()) return;

  // A plain text tab, or a document whose view is a module's native widget:
  // either way the Host saves it, asking the view to prepare the bytes.
  if (type == "text" ||
      (text_page != nullptr && text_page->NativeInstanceId() != 0)) {
    auto filename = text_page->GetFilePath();
    filename.isEmpty() ? SlotSaveAs() : saveFile(filename);
    return;
  }

  if (type == "file") return;

  QMessageBox::warning(
      this, tr("Unsupported Operation"),
      tr("Saving is not supported for tabs of type '%1'.").arg(type));
}

auto TextEdit::saveFile(const QString& file_name) -> bool {
  return save_page(CurPageTextEdit(), file_name);
}

auto TextEdit::save_page(PlainTextEditorPage* page, const QString& file_name)
    -> bool {
  if (page == nullptr) return false;

  // What it holds is the module's record, which only that module can write;
  // written by the Host it would replace the document with that record.
  if (page->AwaitsModule()) {
    prompter_->SaveFailed(
        this, TextEditTabWidget::TabTitleOf(page),
        tr("The module that opened this document is not running. Enable it "
           "again to save the document; until then it is kept in this tab."));
    return false;
  }

  // A file still being read, or one whose read failed, holds only the part
  // read so far: written now, that part would replace the whole file.
  if (!page->ReadDone()) {
    prompter_->SaveFailed(
        this, page->GetFilePath(),
        tr("The file has not been read completely, so saving it now would "
           "replace it with only the part read so far. Wait until it has "
           "loaded, or open it again."));
    return false;
  }

  if (file_name.isEmpty()) return false;

  // A mounted view owns the document's real content until it hands it back, so
  // it is asked for it before the bytes are read. Without this a message edited
  // in the e-mail view and saved without leaving that view writes what the
  // document held BEFORE the edits -- which is what the SDK contract says this
  // call site guarantees against.
  page->FlushPrimaryView();

  // The view's last word on what is written: it may normalise the bytes, or
  // ask the user whether to go ahead at all. A plain tab is written as is.
  const auto bytes = page->PrimaryViewPrepareSave(page->DocumentBytes());
  if (!bytes.has_value()) return false;  // the user cancelled

  // Written to a new file and renamed over the old one on commit, so a failed
  // or short write (a full disk) never leaves the file truncated. Only a
  // directory that cannot take the new file falls back to writing in place.
  QSaveFile file(file_name);
  file.setDirectWriteFallback(true);
  // Written as bytes, and without QIODevice::Text: the document knows which
  // line endings it came with and DocumentBytes() has already applied them.
  // Going through a text-mode stream would translate them a second time.
  if (file.open(QIODevice::WriteOnly)) {
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool written = file.write(*bytes) == bytes->size() && file.commit();
    QApplication::restoreOverrideCursor();

    if (!written) {
      // Read before cancelWriting(), which replaces it with its own.
      const auto error = file.errorString();
      file.cancelWriting();
      prompter_->SaveFailed(this, file_name, error);
      return false;
    }

    QTextDocument* document = page->GetTextPage()->document();

    page->SetFilePath(file_name);
    document->setModified(false);

    const int cur_index = tab_widget_->indexOf(page);
    tab_widget_->SetTabTitle(page, stripped_name(file_name));
    page->NotifyFileSaved();

    Module::TriggerEvent("DOCUMENT_SAVED",
                         {{"file_path", GFBuffer{file_name}},
                          {"tab_index", GFBuffer{QString::number(cur_index)}}});
    Lua::LuaPlacements::Notify("document.saved", page);

    // The document has been saved. Rewrite recovery cache immediately so stale
    // unsaved content will not be restored on next startup.
    tab_widget_->SlotRefreshRecoveryCache();

    return true;
  }

  prompter_->SaveFailed(this, file_name, file.errorString());

  return false;
}

auto TextEdit::SlotSaveAs() -> bool {
  if (tab_widget_->count() == 0 || CurPageTextEdit() == nullptr) {
    return true;
  }

  PlainTextEditorPage* page = CurPageTextEdit();
  if (page->IsModulePersisted()) return page->ModuleSaveRequested(true);
  return save_page_as(page);
}

auto TextEdit::save_page_as(PlainTextEditorPage* page) -> bool {
  if (page == nullptr) return false;
  // Refused by save_page() before a path is asked for.
  if (page->AwaitsModule() || !page->ReadDone()) {
    return save_page(page, page->GetFilePath());
  }
  QString path;
  if (!page->GetFilePath().isEmpty()) {
    path = page->GetFilePath();
  } else {
    // What the content calls itself, asked of the view that knows: a message
    // has a subject, a tab title does not.
    const auto suggested = page->PrimaryViewSuggestedFileName();

    // The tab's own title, never its label: the label may carry the folder
    // that tells two same-named tabs apart.
    const auto title = TextEditTabWidget::TabTitleOf(page);

    path = suggested.isEmpty() ? title : suggested;

    // Offered in the folder this application saves things in, the same one
    // every other export dialog opens at, rather than wherever the process
    // happens to be.
    if (!path.isEmpty()) {
      const auto dir = GetDefaultUserFilePath();
      if (!dir.isEmpty()) path = QDir(dir).filePath(path);
    }
  }

  auto chosen =
      prompter_->ChooseSavePath(this, path, page->PrimaryViewFileTypeFilter());
  // The document type's own suffix, when the user typed a bare name.
  const auto suffix = page->PrimaryViewDefaultSuffix();
  if (!chosen.isEmpty() && !suffix.isEmpty() &&
      QFileInfo(chosen).suffix().isEmpty()) {
    chosen += "." + suffix;
  }
  return save_page(page, chosen);
}

namespace {

/**
 * @brief Hand an operation's result bytes to @p page, leaving no copy behind.
 *
 * Bytes rather than text, and through the page rather than into its editor:
 * the page is what records which line endings the document has, and a write
 * that goes straight to the QPlainTextEdit throws that away -- which is how a
 * message signed over CRLF came back out as bare LF and stopped verifying.
 *
 * ConvertToQByteArray() hands back an ordinary QByteArray, which cannot be
 * wiped once it has been shared. Wiping the intermediate removes one of the
 * two copies; the document keeps its own, and only clearing the document
 * releases that.
 */
void SetOperationResultFromBuffer(PlainTextEditorPage* page,
                                  const GFBuffer& buffer) {
  auto bytes = buffer.ConvertToQByteArray();
  page->SetOperationResultBytes(bytes);
  WipeByteArray(bytes);
}

}  // namespace

void TextEdit::WipeAllTabs() {
  for (int i = 0; i < tab_widget_->count(); ++i) {
    if (auto* page =
            qobject_cast<PlainTextEditorPage*>(tab_widget_->widget(i))) {
      page->WipeContent();
    } else if (auto* module_page =
                   qobject_cast<Lua::NativePageTab*>(tab_widget_->widget(i))) {
      module_page->WipeContent();
    }
  }
}

void TextEdit::SlotSetGFBuffer2CurTextPage(const GFBuffer& buffer) {
  if (CurTextPage() == nullptr) SlotNewTab();
  SetOperationResultFromBuffer(CurTextPage(), buffer);
}

auto TextEdit::ClassifyResultTarget(bool page_alive, int tab_index,
                                    bool is_text_page) -> ResultTarget {
  if (!page_alive) return ResultTarget::kPageDestroyed;
  // Still alive is not the same as still ours: a page removed from the tab
  // widget but not yet deleted must not be written to either.
  if (tab_index < 0) return ResultTarget::kPageDetached;
  if (!is_text_page) return ResultTarget::kNotATextPage;
  return ResultTarget::kDeliver;
}

auto TextEdit::SetGFBuffer2Page(const QPointer<QWidget>& page,
                                const GFBuffer& buffer, quint64 token) -> bool {
  // A module page: the output goes to the page, with the token of the subject
  // it was made from. The page drops it if it has moved on since.
  if (auto* module_page = qobject_cast<Lua::NativePageTab*>(page.data())) {
    if (tab_widget_->indexOf(module_page) < 0) return false;
    auto bytes = buffer.ConvertToQByteArray();
    module_page->ApplyOutput(token, bytes);
    WipeByteArray(bytes);
    return true;
  }

  // QPointer, so a destroyed page reads as null rather than as a stale
  // address. That is the whole reason the caller hands one over.
  auto* text_page = qobject_cast<PlainTextEditorPage*>(page.data());
  const auto target = ClassifyResultTarget(
      !page.isNull(), page.isNull() ? -1 : tab_widget_->indexOf(page),
      text_page != nullptr && text_page->GetTextPage() != nullptr);

  if (target != ResultTarget::kDeliver) {
    LOG_W() << "discarding an operation result; target state: "
            << static_cast<int>(target);
    return false;
  }

  // As SlotFillTextEditWithText(): without undo for operations, the history
  // goes, so the text an operation replaced (often the plaintext) is not left
  // one Ctrl+Z away.
  auto* edit = text_page->GetTextPage();
  const bool keep_history = IsOperationUndoEnabled();
  if (!keep_history) edit->setUndoRedoEnabled(false);
  SetOperationResultFromBuffer(text_page, buffer);
  if (!keep_history) edit->setUndoRedoEnabled(true);
  return true;
}

auto TextEdit::ApplyVerificationToPage(const QPointer<QWidget>& page,
                                       const QByteArray& payload, quint64 token)
    -> bool {
  if (auto* module_page = qobject_cast<Lua::NativePageTab*>(page.data())) {
    if (tab_widget_->indexOf(module_page) < 0) return false;
    module_page->ApplyVerification(token, payload);
    return true;
  }

  auto* text_page = qobject_cast<PlainTextEditorPage*>(page.data());
  const auto target = ClassifyResultTarget(
      !page.isNull(), page.isNull() ? -1 : tab_widget_->indexOf(page),
      text_page != nullptr && text_page->GetTextPage() != nullptr);

  if (target != ResultTarget::kDeliver) {
    LOG_W() << "discarding a verification result; target state: "
            << static_cast<int>(target);
    return false;
  }

  return text_page->ApplyVerificationToPrimaryView(payload);
}

void TextEdit::SlotAppendText2CurTextPage(const QString& text) {
  SlotAppendText2CurTextPage(text, false);
}

void TextEdit::SlotAppendText2CurTextPage(const QString& text, bool reveal) {
  if (text.isEmpty()) return;

  if (CurTextPage() == nullptr) {
    SlotNewTab();
  }

  auto* page = CurTextPage();
  if (page == nullptr) return;

  // A page with a mounted view gets asked first. "Append this" means "put it
  // in what I am writing", and for a structured document that is somewhere
  // inside the message -- never a paste into the middle of its raw bytes.
  // Only a view that declares no opinion falls through to the document.
  if (page->AppendTextToPrimaryView(text) != 0) return;

  auto* edit = page->GetTextPage();
  if (edit == nullptr) return;

  auto* scroll_bar = edit->verticalScrollBar();
  const int old_scroll_value = scroll_bar != nullptr ? scroll_bar->value() : 0;
  const QTextCursor old_cursor = edit->textCursor();

  QTextCursor append_cursor(edit->document());
  append_cursor.movePosition(QTextCursor::End);

  append_cursor.beginEditBlock();

  const auto current_text = edit->toPlainText();
  if (!current_text.isEmpty() && !current_text.endsWith('\n') &&
      !text.startsWith('\n')) {
    append_cursor.insertText(u"\n"_s);
  }

  append_cursor.insertText(text);

  if (!text.endsWith('\n')) {
    append_cursor.insertText(u"\n"_s);
  }

  append_cursor.endEditBlock();

  if (reveal) {
    edit->setTextCursor(append_cursor);
    edit->ensureCursorVisible();
  } else {
    edit->setTextCursor(old_cursor);
    if (scroll_bar != nullptr) {
      scroll_bar->setValue(old_scroll_value);
      QTimer::singleShot(0, edit, [edit, old_scroll_value]() {
        if (edit == nullptr || edit->verticalScrollBar() == nullptr) return;
        edit->verticalScrollBar()->setValue(old_scroll_value);
      });
    }
  }

  edit->document()->setModified(true);
}

auto TextEdit::CurTextPage() const -> PlainTextEditorPage* {
  return tab_widget_->CurTextPage();
}

auto TextEdit::CurPageTextEdit() const -> PlainTextEditorPage* {
  return tab_widget_->CurPageTextEdit();
}

auto TextEdit::CurPageIsPlainText() const -> bool {
  return tab_widget_->CurPageIsPlainText();
}

auto TextEdit::CurPageCryptoOperations(bool& has_opinion) const -> QStringList {
  return tab_widget_->CurPageCryptoOperations(has_opinion);
}

auto TextEdit::AttachPublicKeyToCurPage(const QByteArray& key,
                                        const QString& name) -> int {
  auto* page = CurTextPage();
  if (page == nullptr) return 0;
  return page->AttachPublicKeyToPrimaryView(key, name);
}
auto TextEdit::CurFilePage() const -> FilePage* {
  return tab_widget_->CurFilePage();
}

auto TextEdit::TabCount() const -> int { return tab_widget_->count(); }

auto TextEdit::CurPageFileTreeView() const -> FilePage* {
  return tab_widget_->CurFilePage();
}

void TextEdit::QuoteDocumentLines(QTextDocument* document) {
  if (document == nullptr) return;

  // Block by block: QTextCursor::EndOfLine is the end of the line on screen,
  // so walking by it put "> " in the middle of every wrapped paragraph.
  QTextCursor cursor(document);
  cursor.beginEditBlock();
  const auto last = document->lastBlock();
  for (auto block = document->begin(); block.isValid(); block = block.next()) {
    const bool trailing_empty =
        block == last && block.length() <= 1 && block != document->begin();
    if (trailing_empty) break;
    cursor.setPosition(block.position());
    cursor.insertText(u"> "_s);
  }
  cursor.endEditBlock();
}

void TextEdit::SlotQuote() const {
  if (tab_widget_->count() == 0 || CurTextPage() == nullptr) {
    return;
  }
  QuoteDocumentLines(CurTextPage()->GetTextPage()->document());
}

void TextEdit::SlotFillTextEditWithText(const QString& text) const {
  // The current tab can be a file browser or a module's page, which has no
  // text to replace.
  auto* page = this->CurTextPage();
  if (page == nullptr) return;
  auto* edit = page->GetTextPage();
  if (IsOperationUndoEnabled()) {
    ReplaceDocumentText(edit->document(), text, true);
  } else {
    edit->setUndoRedoEnabled(false);
    edit->setPlainText(text);
    edit->setUndoRedoEnabled(true);
  }
  edit->document()->setModified(true);
}

void TextEdit::SlotFillTextEditWithText(const GFBuffer& buffer) const {
  auto* page = this->CurTextPage();
  if (page == nullptr) return;
  auto* edit = page->GetTextPage();
  // Toggling undo off discards the history, which is exactly what an
  // undoable result must keep; SetOperationResultBytes handles both modes.
  const bool keep_history = IsOperationUndoEnabled();
  if (!keep_history) edit->setUndoRedoEnabled(false);
  SetOperationResultFromBuffer(page, buffer);
  if (!keep_history) edit->setUndoRedoEnabled(true);
}

auto TextEdit::stripped_name(const QString& full_file_name) -> QString {
  return QFileInfo(full_file_name).fileName();
}

void TextEdit::SlotPrint() {
  if (tab_widget_->count() == 0) {
    return;
  }

#ifndef QT_NO_PRINTER
  QTextDocument* document = nullptr;
  if (CurTextPage() != nullptr) {
    document = CurTextPage()->GetTextPage()->document();
  }
  QPrinter printer;

  QPrintDialog dlg(&printer, this);
  if (dlg.exec() != QDialog::Accepted) {
    return;
  }
  if (document != nullptr) {
    document->print(&printer);
  } else {
    QMessageBox::warning(this, tr("Warning"), tr("No document to print."));
  }

  // statusBar()->showMessage(tr("Ready"), 2000);
#endif
}

void TextEdit::SlotSwitchTabUp() const {
  if (tab_widget_->count() > 1) {
    int new_index = (tab_widget_->currentIndex() + 1) % (tab_widget_->count());
    tab_widget_->setCurrentIndex(new_index);
  }
}

void TextEdit::SlotSwitchTabDown() const {
  if (tab_widget_->count() > 1) {
    int newindex = (tab_widget_->currentIndex() - 1 + tab_widget_->count()) %
                   tab_widget_->count();
    tab_widget_->setCurrentIndex(newindex);
  }
}

void TextEdit::SlotCut() const {
  if (tab_widget_->count() == 0 || CurTextPage() == nullptr) {
    return;
  }

  CurTextPage()->GetTextPage()->cut();
}

void TextEdit::SlotCopy() const {
  if (tab_widget_->count() == 0) {
    return;
  }

  if (CurTextPage() != nullptr) {
    CurTextPage()->GetTextPage()->copy();
  }
}

void TextEdit::SlotPaste() const {
  if (tab_widget_->count() == 0 || CurTextPage() == nullptr) {
    return;
  }

  CurTextPage()->GetTextPage()->paste();
}

void TextEdit::SlotUndo() const {
  if (tab_widget_->count() == 0 || CurTextPage() == nullptr) {
    return;
  }

  CurTextPage()->GetTextPage()->undo();
}

void TextEdit::SlotRedo() const {
  if (tab_widget_->count() == 0 || CurTextPage() == nullptr) {
    return;
  }

  CurTextPage()->GetTextPage()->redo();
}

void TextEdit::SlotZoomIn() const {
  if (tab_widget_->count() == 0) {
    return;
  }

  if (CurTextPage() != nullptr) {
    CurTextPage()->GetTextPage()->zoomIn();
  }
}

void TextEdit::SlotZoomOut() const {
  if (tab_widget_->count() == 0) {
    return;
  }

  if (CurTextPage() != nullptr) {
    CurTextPage()->GetTextPage()->zoomOut();
  }
}

void TextEdit::SlotSelectAll() const {
  if (tab_widget_->count() == 0 || CurTextPage() == nullptr) {
    return;
  }
  CurTextPage()->GetTextPage()->selectAll();
}

auto TextEdit::CurPlainText() const -> QString {
  // Flushed too: a module view keeps its edits until asked, and a caller
  // reading the document behind it would get the text from before them.
  return CurPlainTextForOperation();
}

auto TextEdit::CurPlainTextForOperation() const -> QString {
  auto* plain_text_tab = CurTextPage();
  if (plain_text_tab == nullptr) return {};
  plain_text_tab->FlushPrimaryView();
  return plain_text_tab->GetPlainText();
}

auto TextEdit::CurDocumentBytesForOperation() const -> QByteArray {
  auto* plain_text_tab = CurTextPage();
  if (plain_text_tab == nullptr) return {};
  plain_text_tab->FlushPrimaryView();

  // DocumentBytes(), not the text: it puts back the line endings the document
  // actually has, which for anything carrying a signature is the difference
  // between the bytes that were signed and a rewrite of them.
  return plain_text_tab->DocumentBytes();
}

auto TextEdit::CurPageSubjectForOperation(quint64* token) const
    -> std::optional<QByteArray> {
  auto* module_page = tab_widget_->CurModulePage();
  if (module_page == nullptr) return std::nullopt;
  const auto subject = module_page->CryptoSubject();
  if (!subject.has_value()) return std::nullopt;
  if (token != nullptr) *token = subject->second;
  return subject->first;
}

auto TextEdit::TabWidget() const -> TextEditTabWidget* { return tab_widget_; }

void TextEdit::SlotOpenDefaultFileBrowserTab() {
  tab_widget_->SlotOpenDefaultPath();
}

auto TextEdit::CurPage() -> QWidget* { return tab_widget_->CurPage(); }

auto TextEdit::SlotNewCustomTab(const QString& type, const QString& title,
                                const QIcon& icon, const QString& icon_name)
    -> QWidget* {
  return tab_widget_->SlotNewTab(type, title, icon, icon_name);
}

auto TextEdit::SlotGetTabWidget() -> QTabWidget* { return tab_widget_; }
auto TextEdit::OpenDocument(const QString& type, const QString& title,
                            const QString& path, const GFBuffer& content,
                            bool saved, bool modified) -> qint64 {
  auto* page = qobject_cast<PlainTextEditorPage*>(tab_widget_->SlotNewTab(
      type.isEmpty() ? u"text"_s : type, title, QIcon(), {}));
  if (page == nullptr) return 0;

  page->SetContentFromBytes(content.ConvertToQByteArray());
  if (!path.isEmpty()) page->SetFilePath(path);
  // Loading content never marks a document modified -- the same as a tab a
  // module filled by hand used to be -- so `saved` only adds the file's
  // saved state on top.
  if (saved) page->NotifyFileSaved();
  // A draft -- a reply, say -- exists nowhere yet, so closing it asks first.
  if (modified) page->GetTextPage()->document()->setModified(true);
  tab_widget_->RefreshTabLabels();
  return TextEditTabWidget::DocumentIdOf(page);
}

}  // namespace GpgFrontend::UI
