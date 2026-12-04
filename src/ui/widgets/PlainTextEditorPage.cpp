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

#include "PlainTextEditorPage.h"

#include <QActionGroup>
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QToolButton>

#include "core/function/GFBufferFactory.h"
#include "core/model/SettingsObject.h"
#include "core/thread/FileReadTask.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/MemoryUtils.h"
#include "sdk/GFSDKTypes.h"
#include "ui/function/AppearanceFont.h"
#include "ui/function/DocumentReplace.h"
#include "ui/function/SecureWipe.h"
#include "ui/function/TextDirection.h"
#include "ui/function/UIStyle.h"
#include "ui/lua/NativeInstances.h"
#include "ui/struct/settings_object/AppearanceSO.h"
#include "ui_PlainTextEditor.h"

namespace GpgFrontend::UI {

namespace {

/// Debounce of the footer's SHA-256 after an edit.
constexpr int kSha256DelayMs = 500;
/// The same, for a document of more than kLargeDocumentChars.
constexpr int kSha256LargeDelayMs = 2500;
constexpr int kLargeDocumentChars = 256 * 1024;
/// How soon after an edit a module-persisted view's record is pulled.
constexpr int kModuleSnapshotMs = 3000;

}  // namespace

PlainTextEditorPage::PlainTextEditorPage(QString file_path, QWidget *parent)
    : QWidget(parent),
      ui_(GpgFrontend::SecureCreateSharedObject<Ui_PlainTextEditor>()),
      full_file_path_(std::move(file_path)) {
  ui_->setupUi(this);
  init_editor_style();

  ui_->textPage->setFocus();
  this->setAttribute(Qt::WA_DeleteOnClose);

  connect(ui_->textPage, &QPlainTextEdit::textChanged, this, [this]() {
    if (!read_done_) return;

    update_status_bar();
    set_editor_modified(ui_->textPage->document()->isModified());
    // The hash reads the whole document, so a large one waits for a longer
    // pause before it is hashed again.
    sha256_timer_->start(ui_->textPage->document()->characterCount() >
                                 kLargeDocumentChars
                             ? kSha256LargeDelayMs
                             : kSha256DelayMs);

    // The paragraphs re-resolve themselves during layout, so this is only here
    // for the document anchor: which edge the lines align to and which side the
    // gutter sits on. Automatic is the only mode that has an anchor to move,
    // and resolving it stops at the first strong character.
    if (text_direction_mode_ == kTEXT_DIRECTION_AUTO) apply_text_direction();
  });

  connect(ui_->textPage, &QPlainTextEdit::cursorPositionChanged, this,
          [this]() {
            if (!read_done_) return;
            update_status_bar();
          });

  sha256_timer_ = new QTimer(this);
  sha256_timer_->setSingleShot(true);
  sha256_timer_->setInterval(kSha256DelayMs);
  connect(sha256_timer_, &QTimer::timeout, this,
          &PlainTextEditorPage::slot_update_sha256);

  if (full_file_path_.isEmpty()) {
    read_done_ = true;
    set_loading_state(false);
  } else {
    read_done_ = false;
    set_loading_state(true, tr("Loading..."));
  }
}

void PlainTextEditorPage::init_editor_style() {
  setObjectName(u"PlainTextEditorPage"_s);

  ui_->textPage->setObjectName(u"PlainTextEditor"_s);
  ui_->textPage->setAcceptDrops(false);
  ui_->textPage->setLineWrapMode(QPlainTextEdit::WidgetWidth);
  // Lines wrap at the viewport's width, so a scrollbar that comes and goes
  // with the height -- the Status Panel expanding under the editor, say --
  // would reflow every line sideways. Its gutter is always reserved instead;
  // with nothing to scroll the style draws it inactive.
  ui_->textPage->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
  ui_->textPage->setUndoRedoEnabled(true);
  ui_->textPage->setCursorWidth(2);

  AppearanceSO appearance(SettingsObject("general_settings_state"));

  QFont const editor_font = ResolveAppearanceFont(
      appearance.text_editor_font_family, appearance.text_editor_font_size);

  ui_->textPage->setFont(editor_font);
  ui_->textPage->setTabStopDistance(
      QFontMetricsF(editor_font).horizontalAdvance(' ') *
      appearance.text_editor_tab_size);

  build_text_direction_menu();
  apply_text_direction();

  auto setup_status_label = [](QLabel *label, const QString &width_sample) {
    QFont font = DefaultMonospaceFont();

#ifdef Q_OS_MACOS
    font.setPointSize(std::max(10, font.pointSize()));
#else
    font.setPointSize(std::max(9, font.pointSize()));
#endif

    label->setFont(font);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    label->setAlignment(Qt::AlignCenter);
    label->setMinimumWidth(QFontMetrics(font).horizontalAdvance(width_sample));
  };

  ui_->loadingLabel->setHidden(true);
  ui_->loadingLabel->setAlignment(Qt::AlignCenter);
  ui_->loadingLabel->setText(tr("Loading..."));

  ui_->characterLabel->setText(tr("Ln 1, Col 1 · 0 chars"));
  ui_->characterLabel->setToolTip(tr("Number of characters in the editor."));

  ui_->lfLabel->setText(tr("LF"));
  ui_->lfLabel->setToolTip(tr("Line ending style."));
  ui_->lfLabel->setHidden(false);

  ui_->encodingLabel->setText(tr("UTF-8"));
  ui_->encodingLabel->setToolTip(tr("Text encoding."));

  setup_status_label(ui_->characterLabel,
                     u"Ln 9999, Col 999 · 999999 chars · *"_s);
  setup_status_label(ui_->lfLabel, u"CRLF"_s);
  setup_status_label(ui_->encodingLabel, u"UTF-8"_s);
  setup_status_label(ui_->sha256Label, u"SHA256: a1b2c3d4e5f67890…"_s);

  ui_->sha256Label->setText(u"SHA256: —"_s);
  ui_->sha256Label->setToolTip(tr("SHA-256 checksum of editor content."));

  setAcceptDrops(false);

  // Only the page's own status labels (by name or by the statusBadge
  // property): a rule for every QLabel would also restyle the labels of a
  // mounted view or a notification.
  setStyleSheet(R"(
QWidget#PlainTextEditorPage QPlainTextEdit#PlainTextEditor {
  border: 1px solid palette(mid);
  background: palette(base);
  selection-background-color: palette(highlight);
  selection-color: palette(highlighted-text);
}

QWidget#PlainTextEditorPage QLabel[statusBadge="true"],
QWidget#PlainTextEditorPage QLabel#loadingLabel {
  padding: 1px 5px;
}

QWidget#PlainTextEditorPage QLabel#loadingLabel[loading="true"] {
  color: palette(highlight);
}
)");

  auto polish_label = [](QLabel *label) {
    label->style()->unpolish(label);
    label->style()->polish(label);
  };

  ui_->characterLabel->setProperty("statusBadge", true);
  ui_->lfLabel->setProperty("statusBadge", true);
  ui_->encodingLabel->setProperty("statusBadge", true);
  ui_->sha256Label->setProperty("statusBadge", true);

  polish_label(ui_->characterLabel);
  polish_label(ui_->lfLabel);
  polish_label(ui_->encodingLabel);
  polish_label(ui_->sha256Label);
}

void PlainTextEditorPage::set_loading_state(bool loading,
                                            const QString &message) {
  // The whole status row stays collapsed once a module view is mounted (see
  // mount_primary_view()), loading or not.
  const bool status_row_hidden = !primary_view_.isNull();
  ui_->loadingLabel->setHidden(status_row_hidden || !loading);
  ui_->sha256Label->setHidden(status_row_hidden || loading);
  ui_->loadingLabel->setProperty("loading", loading);
  ui_->loadingLabel->style()->unpolish(ui_->loadingLabel);
  ui_->loadingLabel->style()->polish(ui_->loadingLabel);

  if (loading) {
    ui_->loadingLabel->setText(message.isEmpty() ? tr("Loading...") : message);
  }

  ui_->textPage->setEnabled(!loading);
  ui_->textPage->setReadOnly(loading);
}

void PlainTextEditorPage::update_status_bar() {
  // Collapsed for good once a module view is mounted (see mount_primary_view())
  // -- line/column, char count and line-ending all describe the raw editor
  // text, which nobody is looking at behind that view.
  if (!primary_view_.isNull()) return;

  const auto char_count =
      std::max(0, ui_->textPage->document()->characterCount() - 1);

  const auto cursor = ui_->textPage->textCursor();
  const int line = cursor.blockNumber() + 1;
  const int column = cursor.positionInBlock() + 1;
  const auto modified_mark =
      ui_->textPage->document()->isModified() ? u" · *"_s : QString();

  ui_->characterLabel->setText(tr("Ln %1, Col %2 · %3 chars%4")
                                   .arg(line)
                                   .arg(column)
                                   .arg(char_count)
                                   .arg(modified_mark));

  ui_->lfLabel->setText(is_crlf_ ? tr("CRLF") : tr("LF"));
  ui_->encodingLabel->setText(tr("UTF-8"));
}

void PlainTextEditorPage::set_editor_modified(bool modified) {
  ui_->characterLabel->setToolTip(modified
                                      ? tr("The document has unsaved changes.")
                                      : tr("The document is unchanged."));
}

void PlainTextEditorPage::closeEvent(QCloseEvent *event) {
  // A backstop for close routes other than the tab bar; the tab close and the
  // window close both call WipeContent() directly.
  WipeContent();
  QWidget::closeEvent(event);
}

auto PlainTextEditorPage::GetFilePath() -> QString { return full_file_path_; }

auto PlainTextEditorPage::GetTextPage() -> QPlainTextEdit * {
  return ui_->textPage;
}

auto PlainTextEditorPage::GetPlainText() -> QString {
  return DocumentText(ui_->textPage->document());
}

auto PlainTextEditorPage::CountLineBreaks(const QByteArray &bytes)
    -> std::pair<qsizetype, qsizetype> {
  qsizetype crlf = 0;
  qsizetype lf = 0;
  for (qsizetype i = bytes.indexOf('\n'); i >= 0;
       i = bytes.indexOf('\n', i + 1)) {
    if (i > 0 && bytes.at(i - 1) == '\r') {
      ++crlf;
    } else {
      ++lf;
    }
  }
  return {crlf, lf};
}

void PlainTextEditorPage::load_bytes_into_editor(const QByteArray &bytes) {
  // Recorded before the text goes in, because once it is in the document the
  // evidence is gone: the editor stores bare LF either way.
  const auto [crlf, lf] = CountLineBreaks(bytes);
  is_crlf_ = crlf > lf;

  ui_->textPage->setPlainText(QString::fromUtf8(bytes));
}

void PlainTextEditorPage::SetContentFromBytes(const QByteArray &bytes) {
  load_bytes_into_editor(bytes);
  ui_->textPage->document()->setModified(false);

  read_done_ = true;
  read_bytes_ = static_cast<size_t>(bytes.size());

  update_status_bar();
}

void PlainTextEditorPage::SetOperationResultBytes(const QByteArray &bytes) {
  if (IsOperationUndoEnabled()) {
    // One edit block, so a single Ctrl+Z brings back the text the operation
    // replaced. Only on request: that history keeps the old text, and after
    // an encryption the old text is the plaintext.
    const auto [crlf, lf] = CountLineBreaks(bytes);
    is_crlf_ = crlf > lf;
    ReplaceDocumentText(ui_->textPage->document(), QString::fromUtf8(bytes),
                        true);
  } else {
    load_bytes_into_editor(bytes);
  }

  // setPlainText() CLEARS the modified flag, which would say this document
  // matches a file on disk. These bytes are the RESULT of an operation and
  // exist nowhere else, so the flag is what makes the tab show its asterisk,
  // prompt before closing, and be written to the recovery cache. Cleared, a
  // freshly signed message is discarded on close without a word.
  ui_->textPage->document()->setModified(true);

  read_done_ = true;
  read_bytes_ = static_cast<size_t>(bytes.size());

  update_status_bar();
}

auto PlainTextEditorPage::DocumentBytes() const -> QByteArray {
  // QPlainTextEdit stores line breaks as paragraph separators, so whatever
  // the document was loaded from, toPlainText() hands back bare LF. Writing
  // that out, or handing it to a view, silently rewrites every line ending in
  // the file.
  //
  // For prose that is merely untidy. For a PGP/MIME message it is fatal: the
  // signature covers exact octets in canonical CRLF form, so a document that
  // came in as CRLF must go back out as CRLF or nothing it carries can ever
  // verify again.
  auto bytes = DocumentText(ui_->textPage->document()).toUtf8();
  if (is_crlf_) bytes.replace('\n', "\r\n");
  return bytes;
}

void PlainTextEditorPage::NotifyFileSaved() {
  ui_->textPage->document()->setModified(false);
  set_editor_modified(false);
  update_status_bar();
}

void PlainTextEditorPage::SetFilePath(const QString &filePath) {
  full_file_path_ = filePath;
}

void PlainTextEditorPage::ShowNotificationWidget(QWidget *widget,
                                                 const char *className) {
  widget->setProperty(className, true);
  ui_->verticalLayout->addWidget(widget);
}

void PlainTextEditorPage::CloseNoteByClass(const char *className) {
  auto widgets = findChildren<QWidget *>();
  for (auto *widget : widgets) {
    if (widget->property(className) == true) {
      widget->close();
    }
  }
}

void PlainTextEditorPage::slot_format_gpg_header() {
  const QString content = ui_->textPage->toPlainText();

  const auto start = content.indexOf(GpgFrontend::kPgpSignedBegin);
  const auto start_sig = content.indexOf(GpgFrontend::kPgpSignatureBegin);
  const auto end_sig = content.indexOf(GpgFrontend::kPgpSignatureEnd);

  if (start < 0 || start_sig < 0 || end_sig < 0 || sign_marked_) {
    return;
  }

  sign_marked_ = true;

  QTextCharFormat sign_format;
  sign_format.setForeground(QBrush(MutedTextColor(palette())));
  sign_format.setFontPointSize(
      std::max(8, ui_->textPage->font().pointSize() - 1));

  QTextCursor cursor(ui_->textPage->document());

  const int signature_end =
      end_sig + QString(GpgFrontend::kPgpSignatureEnd).size();

  cursor.setPosition(start_sig, QTextCursor::MoveAnchor);
  cursor.setPosition(signature_end, QTextCursor::KeepAnchor);
  cursor.setCharFormat(sign_format);

  const int head_end = content.indexOf("\n\n", start);
  if (head_end > start) {
    cursor.setPosition(start, QTextCursor::MoveAnchor);
    cursor.setPosition(head_end, QTextCursor::KeepAnchor);
    cursor.setCharFormat(sign_format);
  }
}

void PlainTextEditorPage::slot_update_sha256() {
  if (!read_done_) return;

  // Hidden behind a mounted module view (see mount_primary_view()) -- skip the
  // full-document hash, there is no label left to show it in.
  if (!primary_view_.isNull()) return;

  const auto *doc = ui_->textPage->document();
  // The hash of what Save writes (DocumentBytes()), line endings included.
  const QByteArray line_end = is_crlf_ ? "\r\n" : "\n";
  const auto result = GFBufferFactory::ToSha256(
      [doc, &line_end](const GFBufferFactory::Sha256Chunk &update) -> void {
        auto block = doc->begin();
        while (block != doc->end()) {
          // Wiped rather than dropped: this runs on a debounce timer while
          // the user types, so leaving the copies behind would strew the whole
          // document across the heap every few keystrokes.
          auto utf8 = block.text().toUtf8();
          update(utf8.constData(), static_cast<size_t>(utf8.size()));
          WipeByteArray(utf8);
          block = block.next();
          if (block != doc->end()) {
            update(line_end.constData(), static_cast<size_t>(line_end.size()));
          }
        }
      });

  if (!result) return;

  const auto hex = result->ConvertToQByteArray().toHex();
  ui_->sha256Label->setText(u"SHA256: %1…"_s.arg(QString(hex.left(16))));
  ui_->sha256Label->setToolTip(u"SHA256: %1"_s.arg(QString(hex)));
}

namespace {

/// How many bytes at the end of @p bytes start a UTF-8 sequence that the
/// bytes do not finish.
auto IncompleteUtf8TailLength(const QByteArray &bytes) -> qsizetype {
  const auto size = bytes.size();
  for (qsizetype back = 1; back <= 3 && back <= size; ++back) {
    const auto byte = static_cast<unsigned char>(bytes.at(size - back));
    if ((byte & 0xC0) == 0x80) continue;  // continuation byte, keep looking
    qsizetype needed = 1;
    if ((byte & 0xE0) == 0xC0) needed = 2;
    if ((byte & 0xF0) == 0xE0) needed = 3;
    if ((byte & 0xF8) == 0xF0) needed = 4;
    return back < needed ? back : 0;
  }
  return 0;
}

}  // namespace

void PlainTextEditorPage::ReadFile() {
  read_done_ = false;
  read_bytes_ = 0;
  last_insert_has_partial_cr_ = false;
  partial_utf8_.clear();
  sign_marked_ = false;
  is_crlf_ = false;
  crlf_breaks_ = 0;
  lf_breaks_ = 0;

  auto *text_page = this->GetTextPage();

  set_loading_state(true, tr("Loading..."));

  text_page->clear();
  text_page->blockSignals(true);
  text_page->document()->blockSignals(true);
  text_page->setUndoRedoEnabled(false);
  text_page->document()->setModified(false);

  const auto target_path = this->full_file_path_;

  auto task_runner =
      GpgFrontend::Thread::TaskRunnerGetter::GetInstance().GetTaskRunner();

  auto *read_task = new FileReadTask(target_path);

  connect(read_task, &FileReadTask::SignalFileBytesRead, this,
          &PlainTextEditorPage::slot_insert_text, Qt::QueuedConnection);
  connect(this, &PlainTextEditorPage::SignalUIBytesDisplayed, read_task,
          &FileReadTask::SignalFileBytesReadNext, Qt::QueuedConnection);

  // A page closed or destroyed mid-load stops the read: the task holds the
  // file open until it is told to end. QWidget::close() is a slot, not a
  // signal, so it is the page's destroyed() that is listened to (the page is
  // WA_DeleteOnClose, and a tab close deletes it). The task lives on the
  // runner thread; the guard covers a task that already ended by itself.
  connect(this, &QObject::destroyed, read_task,
          [read_task = QPointer<FileReadTask>(read_task)]() {
            if (!read_task.isNull()) emit read_task->SignalTaskShouldEnd(0);
          });

  connect(read_task, &FileReadTask::SignalFileBytesReadEnd, this, [=]() {
    FLOG_D("file read done");

    // The file ended in a lone CR held back for a following LF, or in a
    // truncated UTF-8 sequence: both are still part of the file.
    QString tail = QString::fromUtf8(partial_utf8_);
    read_bytes_ += static_cast<size_t>(partial_utf8_.size());
    if (last_insert_has_partial_cr_) {
      tail += QLatin1Char('\r');
      read_bytes_ += 1;
    }
    partial_utf8_.clear();
    last_insert_has_partial_cr_ = false;
    if (!tail.isEmpty()) text_page->insertPlainText(tail);

    this->read_done_ = true;

    text_page->blockSignals(false);
    text_page->document()->blockSignals(false);
    text_page->setUndoRedoEnabled(true);
    text_page->document()->setModified(false);
    text_page->document()->clearUndoRedoStacks();

    set_loading_state(false);
    update_status_bar();
    slot_format_gpg_header();
    slot_update_sha256();
    apply_text_direction();

    text_page->setFocus();
  });

  // What was read so far is not the file: it stays read-only, so it can
  // never be saved over the file as if it were the whole of it.
  connect(read_task, &FileReadTask::SignalFileReadFailed, this, [=]() {
    LOG_W() << "reading the file for the editor failed:" << target_path;
    partial_utf8_.clear();
    last_insert_has_partial_cr_ = false;
    text_page->blockSignals(false);
    text_page->document()->blockSignals(false);
    text_page->setUndoRedoEnabled(true);
    text_page->document()->setModified(false);
    text_page->document()->clearUndoRedoStacks();
    set_loading_state(true, tr("The file could not be read."));
  });

  task_runner->PostTask(read_task);
}

void PlainTextEditorPage::slot_insert_text(QByteArray bytes_data) {
  // The CR held back from the last chunk, whether or not an LF follows it.
  if (last_insert_has_partial_cr_) bytes_data.prepend('\r');

  if (!bytes_data.isEmpty() && bytes_data.endsWith('\r')) {
    last_insert_has_partial_cr_ = true;
    bytes_data.chop(1);
  } else {
    last_insert_has_partial_cr_ = false;
  }

  // The CR held back above is counted with the LF that follows it.
  const auto [crlf, lf] = CountLineBreaks(bytes_data);
  crlf_breaks_ += crlf;
  lf_breaks_ += lf;
  is_crlf_ = crlf_breaks_ > lf_breaks_;

  // A UTF-8 sequence cut by the chunk boundary waits for the rest of it in
  // the next chunk instead of becoming replacement characters.
  bytes_data.prepend(partial_utf8_);
  partial_utf8_ = bytes_data.right(IncompleteUtf8TailLength(bytes_data));
  bytes_data.chop(partial_utf8_.size());

  read_bytes_ += static_cast<size_t>(bytes_data.size());

  ui_->textPage->insertPlainText(QString::fromUtf8(bytes_data));

  update_status_bar();

  if (read_bytes_ > 0) {
    ui_->loadingLabel->setText(tr("Loading... %1 KB").arg(read_bytes_ / 1024));
  }

  QTimer::singleShot(25, this, &PlainTextEditorPage::SignalUIBytesDisplayed);
}

auto PlainTextEditorPage::ReadDone() const -> bool { return this->read_done_; }

void PlainTextEditorPage::Clear() {
  if (ui_ == nullptr || ui_->textPage == nullptr) return;

  WipeTextDocument(ui_->textPage->document());

  update_status_bar();
  set_editor_modified(false);
}

namespace {

/// The crypto operations by the names the menu and module events use, and
/// by the bits a native view answers with.
constexpr std::array<std::pair<const char *, uint32_t>, 6> kCryptoOps{{
    {"encrypt", GF_CRYPTO_OP_ENCRYPT},
    {"decrypt", GF_CRYPTO_OP_DECRYPT},
    {"sign", GF_CRYPTO_OP_SIGN},
    {"verify", GF_CRYPTO_OP_VERIFY},
    {"encrypt_sign", GF_CRYPTO_OP_ENCRYPT_SIGN},
    {"decrypt_verify", GF_CRYPTO_OP_DECRYPT_VERIFY},
}};

}  // namespace

/**
 * @brief How a native document view's notifications reach its page.
 *
 * The instance registry has already checked they come from the module that
 * owns the view; this only turns each into what the page does anyway.
 */
class NativeDocumentPort : public NativeContainer {
 public:
  explicit NativeDocumentPort(PlainTextEditorPage *page) : page_(page) {}

  void OnModified() override {
    if (!page_.isNull()) page_->slot_primary_view_modified();
  }
  void OnShowSource(bool source) override {
    if (!page_.isNull()) page_->show_primary_view(!source);
  }
  void OnRequestCrypto(uint32_t op) override {
    if (page_.isNull()) return;
    for (const auto &[name, bit] : kCryptoOps) {
      if (bit == op) {
        emit page_->SignalCryptoOperationRequested(QString::fromLatin1(name));
      }
    }
  }
  void OnOpsChanged() override {
    if (page_.isNull()) return;
    emit page_->SignalCryptoOperationsChanged();
    // What may be edited can change with the content: a message just signed
    // is protected now, and an unlock already in force is withdrawn.
    page_->refresh_source_lock();
  }
  void OnWithdrawn() override {
    if (!page_.isNull()) page_->withdraw_native_view();
  }
  void OnSaved(const QString &path, const QString &title) override {
    if (!page_.isNull()) page_->module_saved(path, title);
  }
  void OnResult(const GpgOperaResult &result,
                const InfoBoardBatchContext &context) override {
    if (!page_.isNull()) emit page_->SignalModuleResult({result}, context);
  }

 private:
  QPointer<PlainTextEditorPage> page_;
};

void PlainTextEditorPage::withdraw_native_view() {
  // The module that drew this document is gone, and its entry with it: the
  // view can no longer be asked anything, not even for its latest copy.
  const bool was_module_persisted = module_persisted_;
  native_instance_ = 0;
  module_persisted_ = false;
  if (module_snapshot_timer_ != nullptr) module_snapshot_timer_->stop();
  QObject::disconnect(primary_view_reload_);
  if (!primary_view_.isNull()) delete primary_view_.data();
  if (view_switcher_ != nullptr) {
    // The source unlock button lives in the switcher.
    delete view_switcher_;
    view_switcher_ = nullptr;
    source_unlock_ = nullptr;
  }
  source_unlocked_ = false;

  // A document the module persisted itself: what the page holds is the last
  // record its view handed over, which only that module can read or save.
  // Shown as editable source it would be saved by the Host as a file, and
  // closed without a word; it is held instead, still unsaved work.
  if (was_module_persisted) {
    HoldForModule();
    return;
  }

  // Otherwise the document was always this page's -- it keeps its bytes --
  // so what remains is to stop showing the module's view of it and show the
  // source instead, editable, since no module is left to have an opinion
  // about editing it.
  ui_->textPage->setVisible(true);
  ui_->textPage->setReadOnly(false);
  set_status_row_visible(true);
  emit SignalCryptoOperationsChanged();
}

void PlainTextEditorPage::HoldForModule() {
  awaiting_module_ = true;
  ui_->textPage->setVisible(false);
  ui_->textPage->setReadOnly(true);
  set_status_row_visible(false);

  if (awaiting_module_label_ == nullptr) {
    awaiting_module_label_ = new QLabel(this);
    awaiting_module_label_->setWordWrap(true);
    awaiting_module_label_->setAlignment(Qt::AlignCenter);
    awaiting_module_label_->setTextFormat(Qt::PlainText);
    awaiting_module_label_->setText(
        tr("The module that opened this document is not running. Its last "
           "copy is kept in this tab and comes back when the module is "
           "enabled again."));
    SetLabelTextColor(awaiting_module_label_, MutedTextColor(palette()));
    ui_->verticalLayout->insertWidget(
        ui_->verticalLayout->indexOf(ui_->textPage), awaiting_module_label_, 1);
  }
  awaiting_module_label_->setVisible(true);
  emit SignalCryptoOperationsChanged();
}

void PlainTextEditorPage::set_status_row_visible(bool visible) {
  ui_->loadingLabel->setHidden(true);
  ui_->sha256Label->setHidden(!visible);
  ui_->characterLabel->setHidden(!visible);
  ui_->lfLabel->setHidden(!visible);
  ui_->encodingLabel->setHidden(!visible);
  if (visible) {
    ui_->horizontalSpacer->changeSize(40, 20, QSizePolicy::Expanding,
                                      QSizePolicy::Minimum);
  } else {
    ui_->horizontalSpacer->changeSize(0, 0, QSizePolicy::Fixed,
                                      QSizePolicy::Fixed);
    ui_->horizontalLayout->setContentsMargins(0, 0, 0, 0);
  }
  ui_->horizontalLayout->invalidate();
}

PlainTextEditorPage::~PlainTextEditorPage() {
  // The module forgets the instance before its widget, a child of this page,
  // is destroyed with it.
  if (native_instance_ != 0)
    NativeInstances::Instance().Destroy(native_instance_);
}

auto PlainTextEditorPage::MountNativeView(const QString &widget_id) -> bool {
  if (native_instance_ != 0 || primary_view_ != nullptr) return false;
  // The port exists before the instance: the widget may notify from its
  // constructor, and must find somewhere to go.
  native_port_ = std::make_unique<NativeDocumentPort>(this);
  const auto instance =
      NativeInstances::Instance().Create(widget_id, {}, native_port_.get());
  if (!instance.has_value() || instance->kind != NativeWidgetKind::kDOCUMENT) {
    // The module built a widget; not mounted, it is the Host's to delete.
    if (instance.has_value()) {
      NativeInstances::Instance().Destroy(instance->id);
      delete instance->widget.data();
    }
    native_port_.reset();
    return false;
  }
  native_instance_ = instance->id;
  if (!mount_primary_view(instance->widget)) {
    NativeInstances::Instance().Destroy(native_instance_);
    delete instance->widget.data();
    native_instance_ = 0;
    native_port_.reset();
    return false;
  }
  return true;
}

auto PlainTextEditorPage::PrimaryViewPrepareSave(const QByteArray &bytes)
    -> std::optional<QByteArray> {
  if (native_instance_ == 0) return bytes;
  const auto e = NativeInstances::Instance().Entry(native_instance_);
  if (!e.has_value() || !e->document.prepare_save) return bytes;
  const auto answer = e->document.prepare_save(native_instance_, bytes);
  if (!answer.has_value()) return std::nullopt;  // the user cancelled
  return answer->has_value() ? **answer : bytes;
}

auto PlainTextEditorPage::PrimaryViewDefaultSuffix() const -> QString {
  if (native_instance_ == 0) return {};
  const auto e = NativeInstances::Instance().Entry(native_instance_);
  return e.has_value() ? e->suffix : QString();
}

void PlainTextEditorPage::WipeContent() {
  // The primary view holds its own copy of whatever it parsed out of the
  // document -- a decrypted body, attachment buffers -- and clearing the
  // document alone would leave all of that in memory. Ask it first, while it
  // still exists, then clear the document.
  if (native_instance_ != 0) {
    const auto e = NativeInstances::Instance().Entry(native_instance_);
    if (e.has_value() && e->document.wipe_content) {
      e->document.wipe_content(native_instance_);
    }
  }
  Clear();
}

auto PlainTextEditorPage::mount_primary_view(QWidget *view) -> bool {
  if (view == nullptr) {
    LOG_W() << "refusing to mount a null primary view";
    return false;
  }

  if (primary_view_ != nullptr) {
    LOG_W() << "page already has a primary view";
    return false;
  }

  primary_view_ = view;
  view->setParent(this);

  // The module is back: what the page held for it goes to the view below,
  // through the same reload every mount does.
  if (awaiting_module_) {
    awaiting_module_ = false;
    delete awaiting_module_label_;
    awaiting_module_label_ = nullptr;
  }

  // A mounted module view (currently just email) replaces the raw editor as
  // what the tab is actually about: line/column, char count, line-ending and
  // checksum all describe the raw editor text, which nobody is looking at
  // behind that view. Collapse the whole status row rather than leave an
  // empty strip -- shrink the spacer and margins along with the labels, or
  // the row keeps its height even with every label hidden.
  set_status_row_visible(false);

  const int editor_index = ui_->verticalLayout->indexOf(ui_->textPage);
  ui_->verticalLayout->insertWidget(editor_index, view);

  build_view_switcher();
  // The switcher sits above both views, the mounted view directly above the
  // editor. The editor keeps its place in the layout so everything that
  // reaches for it by name still finds it.
  ui_->verticalLayout->insertWidget(editor_index, view_switcher_);

  // Content can also arrive from outside the view: a file being opened, or the
  // result of a crypto operation replacing the whole document. The view has to
  // follow that, but must not react to its own writes coming back -- hence the
  // flag and, for the queued case where the flag has already been cleared, the
  // revision check.
  primary_view_reload_ = connect(
      ui_->textPage->document(), &QTextDocument::contentsChanged, this,
      [this]() {
        if (primary_view_syncing_ || primary_view_.isNull()) return;
        if (ui_->textPage->document()->revision() == source_generation_) {
          return;
        }
        ReloadPrimaryView();
      });

  show_primary_view(true);

  // The editor font was resolved in the constructor, before this view existed.
  // Re-applying now is what gets the user's chosen font and size into it from
  // the start rather than only after they next change a setting.
  ApplyAppearanceSettings();

  ReloadPrimaryView();
  return true;
}

auto PlainTextEditorPage::AttachPublicKeyToPrimaryView(const QByteArray &key,
                                                       const QString &name)
    -> int {
  if (primary_view_.isNull()) return 0;
  const auto e = NativeInstances::Instance().Entry(native_instance_);
  if (!e.has_value() || !e->document.attach_public_key) return 0;
  return e->document.attach_public_key(native_instance_, key, name) ? 1 : 0;
}

void PlainTextEditorPage::SetModulePersisted(bool persisted) {
  module_persisted_ = persisted;
  if (!persisted || primary_view_.isNull()) return;
  // Nothing of the document lives in the page, so there is no source to
  // switch to: the view is all there is.
  if (view_switcher_ != nullptr) view_switcher_->setVisible(false);
  show_primary_view(true);
  ui_->textPage->setVisible(false);
}

auto PlainTextEditorPage::module_document() const
    -> std::optional<NativeWidgetEntry> {
  if (!module_persisted_ || native_instance_ == 0) return std::nullopt;
  return NativeInstances::Instance().Entry(native_instance_);
}

auto PlainTextEditorPage::ModuleOpenPath(const QString &path) -> bool {
  const auto e = module_document();
  if (!e.has_value() || !e->document.open_path ||
      !e->document.open_path(native_instance_, path)) {
    return false;
  }
  SetFilePath(path);
  return true;
}

auto PlainTextEditorPage::ModuleSaveRequested(bool save_as) -> bool {
  const auto e = module_document();
  return e.has_value() && e->document.save_requested &&
         e->document.save_requested(native_instance_, save_as);
}

auto PlainTextEditorPage::ModuleCloseRequested() -> bool {
  const auto e = module_document();
  return !e.has_value() || !e->document.close_requested ||
         e->document.close_requested(native_instance_);
}

void PlainTextEditorPage::ModuleFindRequested() {
  const auto e = module_document();
  if (e.has_value() && e->document.find_requested) {
    e->document.find_requested(native_instance_);
  }
}

auto PlainTextEditorPage::ModuleEncryptRequested() -> bool {
  const auto e = module_document();
  return e.has_value() && e->document.encrypt_requested &&
         e->document.encrypt_requested(native_instance_);
}

auto PlainTextEditorPage::ModuleDecryptRequested() -> bool {
  const auto e = module_document();
  return e.has_value() && e->document.decrypt_requested &&
         e->document.decrypt_requested(native_instance_);
}

auto PlainTextEditorPage::ModuleCryptoTip(uint32_t op) const
    -> std::optional<QString> {
  const auto e = module_document();
  if (!e.has_value() || !e->document.crypto_op_tip) return std::nullopt;
  return e->document.crypto_op_tip(native_instance_, op);
}

auto PlainTextEditorPage::ModuleCloseDecided(bool save) -> std::optional<bool> {
  const auto e = module_document();
  if (!e.has_value()) return true;
  if (!e->document.close_decided) return std::nullopt;
  return e->document.close_decided(native_instance_, save);
}

auto PlainTextEditorPage::ModuleTakesCloseDecision() const -> bool {
  const auto e = module_document();
  return e.has_value() && static_cast<bool>(e->document.close_decided);
}

auto PlainTextEditorPage::ModulePrepareRecovery() -> bool {
  const auto e = module_document();
  if (!e.has_value() || !e->document.prepare_recovery) return false;
  if (!e->document.prepare_recovery(native_instance_)) return false;
  // What the view now hands over goes into the page, which is what the
  // recovery cache reads.
  FlushPrimaryView();
  return true;
}

auto PlainTextEditorPage::ModuleKeepsRecovery() const -> bool {
  const auto e = module_document();
  return e.has_value() && static_cast<bool>(e->document.prepare_recovery);
}

auto PlainTextEditorPage::ModuleSaveAllowed() const -> bool {
  const auto e = module_document();
  return !e.has_value() || !e->document.save_allowed ||
         e->document.save_allowed(native_instance_);
}

void PlainTextEditorPage::module_saved(const QString &path,
                                       const QString &title) {
  if (!module_persisted_) return;
  if (!path.isEmpty()) SetFilePath(path);
  NotifyFileSaved();
  emit SignalModuleSaved(full_file_path_, title);
}

auto PlainTextEditorPage::PrimaryViewCryptoOperations(bool &has_opinion) const
    -> QStringList {
  has_opinion = false;
  // A module's record held while the module is away: nothing applies to it.
  if (awaiting_module_) {
    has_opinion = true;
    return {};
  }
  // The Host's crypto never touches a document it does not hold. Encrypt
  // and Decrypt alone may be offered: the view does them itself, when it
  // says it can.
  if (module_persisted_) {
    has_opinion = true;
    const auto e = module_document();
    if (!e.has_value() || !e->document.crypto_ops) return {};
    const auto bits = e->document.crypto_ops(native_instance_);
    if (!bits.has_value()) return {};
    QStringList ops;
    if ((*bits & GF_CRYPTO_OP_ENCRYPT) != 0 && e->document.encrypt_requested) {
      ops << u"encrypt"_s;
    }
    if ((*bits & GF_CRYPTO_OP_DECRYPT) != 0 && e->document.decrypt_requested) {
      ops << u"decrypt"_s;
    }
    return ops;
  }
  if (primary_view_.isNull()) return {};
  const auto e = NativeInstances::Instance().Entry(native_instance_);
  if (!e.has_value() || !e->document.crypto_ops) return {};
  const auto bits = e->document.crypto_ops(native_instance_);
  if (!bits.has_value()) return {};
  has_opinion = true;
  QStringList names;
  for (const auto &[name, bit] : kCryptoOps) {
    if ((*bits & bit) != 0) names << QString::fromLatin1(name);
  }
  return names;
}

auto PlainTextEditorPage::PrimaryViewSuggestedFileName() const -> QString {
  if (primary_view_.isNull()) return {};
  const auto e = NativeInstances::Instance().Entry(native_instance_);
  if (!e.has_value() || !e->document.suggested_file_name) return {};
  return e->document.suggested_file_name(native_instance_);
}

auto PlainTextEditorPage::PrimaryViewFileTypeFilter() const -> QString {
  if (primary_view_.isNull()) return {};
  const auto e = NativeInstances::Instance().Entry(native_instance_);
  if (!e.has_value() || e->filter.isEmpty()) return {};
  return e->Translate(e->filter);
}

auto PlainTextEditorPage::AppendTextToPrimaryView(const QString &text) -> int {
  if (primary_view_.isNull()) return 0;
  const auto e = NativeInstances::Instance().Entry(native_instance_);
  if (!e.has_value() || !e->document.append_text) return 0;
  return e->document.append_text(native_instance_, text) ? 1 : 0;
}

auto PlainTextEditorPage::PrimaryViewPreferredSigner() const -> QString {
  if (primary_view_.isNull()) return {};
  const auto e = NativeInstances::Instance().Entry(native_instance_);
  if (!e.has_value() || !e->document.preferred_signer) return {};
  return e->document.preferred_signer(native_instance_);
}

auto PlainTextEditorPage::ApplyVerificationToPrimaryView(
    const QByteArray &payload) -> bool {
  if (primary_view_.isNull()) return false;
  const auto e = NativeInstances::Instance().Entry(native_instance_);
  if (!e.has_value() || !e->document.apply_verification) return false;
  e->document.apply_verification(native_instance_, payload);
  return true;
}

void PlainTextEditorPage::slot_primary_view_modified() {
  if (primary_view_syncing_) return;
  ui_->textPage->document()->setModified(true);
  set_editor_modified(true);

  // A module-persisted view's record is pulled within a few seconds of an
  // edit, whether or not the recovery cache is on: if the module is withdrawn
  // the page can no longer ask for it, and holds only what it pulled last.
  // Not restarted by later edits, so someone who never pauses still gets one.
  if (module_persisted_) {
    if (module_snapshot_timer_ == nullptr) {
      module_snapshot_timer_ = new QTimer(this);
      module_snapshot_timer_->setSingleShot(true);
      module_snapshot_timer_->setInterval(kModuleSnapshotMs);
      connect(module_snapshot_timer_, &QTimer::timeout, this,
              [this]() { FlushPrimaryView(); });
    }
    if (!module_snapshot_timer_->isActive()) module_snapshot_timer_->start();
  }

  emit SignalPrimaryViewEdited();
}

auto PlainTextEditorPage::PrimaryView() const -> QWidget * {
  return primary_view_.data();
}

void PlainTextEditorPage::FlushPrimaryView() {
  if (primary_view_.isNull() || primary_view_syncing_) return;
  if (!PrimaryViewIsDirty()) return;

  const auto e = NativeInstances::Instance().Entry(native_instance_);
  if (!e.has_value() || !e->document.save) return;
  const auto saved = e->document.save(native_instance_);
  if (!saved.has_value()) return;
  const QByteArray &bytes = *saved;

  // The view has just told us what the message's canonical form is. A message
  // it built with CRLF endings has to be remembered as a CRLF document, or
  // saving it would write back the LF the editor stores internally and break
  // the signature that was just made over it.
  // A record with no line breaks at all says nothing about them.
  if (const auto [crlf, lf] = CountLineBreaks(bytes); crlf + lf > 0) {
    is_crlf_ = crlf > lf;
  }

  // Guarded on both sides: this write raises contentsChanged, and without the
  // flag the handler would push the text straight back into the view, which
  // would mark it dirty again and flush again.
  //
  // setPlainText() CLEARS the modified flag, which would say this document
  // matches a file on disk. Re-asserted rather than restored: a flush only
  // happens when the view had edits the document did not have, so the document
  // is modified afterwards whatever it was before. For a document that was
  // already modified this happens inside the guard, because the flag only dips
  // and comes back: to anyone watching modificationChanged it would look like
  // the document had just become modified, once per flush rather than once per
  // edit. For one that was clean it is a real change, and is let through.
  auto *document = ui_->textPage->document();
  const bool was_modified = document->isModified();
  {
    primary_view_syncing_ = true;
    ui_->textPage->setPlainText(QString::fromUtf8(bytes));
    if (was_modified) document->setModified(true);
    primary_view_syncing_ = false;
  }
  source_generation_ = document->revision();
  if (!was_modified) document->setModified(true);
}

auto PlainTextEditorPage::IsSyncingPrimaryView() const -> bool {
  return primary_view_syncing_;
}

auto PlainTextEditorPage::PrimaryViewIsDirty() const -> bool {
  if (primary_view_.isNull()) return false;
  const auto e = NativeInstances::Instance().Entry(native_instance_);
  return e.has_value() && e->document.is_dirty &&
         e->document.is_dirty(native_instance_);
}

void PlainTextEditorPage::ReloadPrimaryView() {
  if (primary_view_.isNull()) return;
  if (primary_view_syncing_) return;

  const auto e = NativeInstances::Instance().Entry(native_instance_);
  if (!e.has_value() || !e->document.load) return;
  const auto bytes = DocumentBytes();
  primary_view_syncing_ = true;
  e->document.load(native_instance_, bytes);
  primary_view_syncing_ = false;
  source_generation_ = ui_->textPage->document()->revision();
}

void PlainTextEditorPage::build_view_switcher() {
  view_switcher_ = new QWidget(this);
  auto *layout = new QHBoxLayout();
  layout->setContentsMargins(6, 2, 6, 0);
  layout->setSpacing(2);

  // Flat and adjacent, so the pair reads as two views of one document rather
  // than as two buttons that do something.
  const auto make_tab = [this](const QString &text, bool checked) {
    auto *button = new QToolButton(view_switcher_);
    button->setText(text);
    button->setCheckable(true);
    button->setChecked(checked);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setCursor(Qt::PointingHandCursor);
    return button;
  };

  auto *message_button = make_tab(tr("Message"), true);
  auto *source_button = make_tab(tr("Raw Source"), false);

  auto *group = new QButtonGroup(view_switcher_);
  group->setExclusive(true);
  group->addButton(message_button);
  group->addButton(source_button);

  layout->addWidget(message_button);
  layout->addWidget(source_button);
  layout->addStretch();

  {
    source_unlock_ = new QToolButton(view_switcher_);
    source_unlock_->setCheckable(true);
    source_unlock_->setAutoRaise(true);
    source_unlock_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    source_unlock_->setVisible(false);
    layout->addWidget(source_unlock_);
    connect(source_unlock_, &QToolButton::toggled, this,
            [this](bool on) { set_source_unlocked(on); });
  }

  // A hairline under the row, which is what turns two flat buttons into a tab
  // strip. Drawn from the palette so it follows the theme, like every other
  // rule in the application.
  auto *rule = new QFrame(view_switcher_);
  rule->setFrameShape(QFrame::HLine);
  rule->setFrameShadow(QFrame::Plain);
  rule->setFixedHeight(1);
  auto rule_palette = rule->palette();
  rule_palette.setColor(QPalette::WindowText, BorderColor(palette()));
  rule->setPalette(rule_palette);

  auto *column = new QVBoxLayout();
  column->setContentsMargins(0, 0, 0, 0);
  column->setSpacing(0);
  column->addLayout(layout);
  column->addWidget(rule);

  auto *wrapper = new QVBoxLayout(view_switcher_);
  wrapper->setContentsMargins(0, 0, 0, 0);
  wrapper->setSpacing(0);
  wrapper->addLayout(column);

  connect(message_button, &QToolButton::clicked, this,
          [this]() { show_primary_view(true); });
  connect(source_button, &QToolButton::clicked, this,
          [this]() { show_primary_view(false); });
}

void PlainTextEditorPage::show_primary_view(bool primary) {
  if (primary_view_.isNull()) return;

  // Leaving the structured view means the raw document is about to be read by
  // a human, so it has to be current first.
  if (!primary) FlushPrimaryView();

  primary_view_->setVisible(primary);
  ui_->textPage->setVisible(!primary);

  // The raw source opens read-only, every time.
  set_source_unlocked(false);
  source_unlock_->setVisible(!primary);

  if (primary) {
    ReloadPrimaryView();
  } else {
    ui_->textPage->setFocus();
  }
}

void PlainTextEditorPage::set_source_unlocked(bool on) {
  if (native_instance_ == 0) return;
  if (on) {
    const auto e = NativeInstances::Instance().Entry(native_instance_);
    const auto reason = e.has_value() && e->document.source_lock
                            ? e->document.source_lock(native_instance_)
                            : std::nullopt;
    if (reason.has_value()) {
      QMessageBox::information(this, tr("Protected Document"), *reason);
      on = false;
    }
  }
  source_unlocked_ = on;
  ui_->textPage->setReadOnly(!on);
  refresh_source_lock();
}

void PlainTextEditorPage::refresh_source_lock() {
  if (native_instance_ == 0 || source_unlock_ == nullptr) return;

  const auto e = NativeInstances::Instance().Entry(native_instance_);
  const auto reason = e.has_value() && e->document.source_lock
                          ? e->document.source_lock(native_instance_)
                          : std::nullopt;
  if (source_unlocked_ && reason.has_value()) {
    source_unlocked_ = false;  // protected now: the unlock does not survive
    ui_->textPage->setReadOnly(true);
  }

  const QSignalBlocker blocker(source_unlock_);
  source_unlock_->setChecked(source_unlocked_);
  source_unlock_->setEnabled(source_unlocked_ || !reason.has_value());
  source_unlock_->setIcon(
      QIcon(source_unlocked_ ? ":/icons/unlock.png" : ":/icons/read-only.png"));
  source_unlock_->setText(source_unlocked_ ? tr("Stop Editing")
                                           : tr("Edit Raw Source"));
  // Why it is locked goes in the tooltip: a sentence of prose in the tab row
  // crowds the switcher and gets cut off.
  source_unlock_->setToolTip(source_unlocked_ ? QString()
                                              : reason.value_or(QString()));
}

void PlainTextEditorPage::ApplyAppearanceSettings() {
  AppearanceSO appearance(SettingsObject("general_settings_state"));

  QFont const editor_font = ResolveAppearanceFont(
      appearance.text_editor_font_family, appearance.text_editor_font_size);

  ui_->textPage->setFont(editor_font);
  ui_->textPage->setTabStopDistance(
      QFontMetricsF(editor_font).horizontalAdvance(QLatin1Char(' ')) *
      appearance.text_editor_tab_size);

  // A mounted view edits the same document in the same tab, so the editor
  // font the user chose has to reach it too -- otherwise the setting appears
  // to do nothing for exactly the tabs that have a view. Only the view knows
  // which of its widgets are editors rather than chrome, so it is asked
  // rather than restyled from here.
  if (native_instance_ != 0) {
    const auto e = NativeInstances::Instance().Entry(native_instance_);
    if (e.has_value() && e->document.apply_font) {
      e->document.apply_font(native_instance_, editor_font.family(),
                             editor_font.pointSize());
    }
  }
}

void PlainTextEditorPage::SetTextDirectionMode(TextDirectionMode mode) {
  const auto changed = mode != text_direction_mode_;

  text_direction_mode_ = mode;
  apply_text_direction();

  for (auto *action : text_direction_group_->actions()) {
    if (action->data().toInt() == static_cast<int>(mode)) {
      action->setChecked(true);
      break;
    }
  }

  if (changed) emit SignalTextDirectionModeChanged();
}

auto PlainTextEditorPage::TextDirectionMenuAction() const -> QAction * {
  return text_direction_menu_->menuAction();
}

void PlainTextEditorPage::apply_text_direction() {
  ApplyTextDirectionToDocument(ui_->textPage, ui_->textPage->document(),
                               text_direction_mode_);
}

void PlainTextEditorPage::build_text_direction_menu() {
  text_direction_menu_ = new QMenu(tr("Text Direction"), this);
  text_direction_group_ = new QActionGroup(this);
  text_direction_group_->setExclusive(true);

  // Carried as a plain int: QVariant would otherwise hold an unregistered enum
  // type, which toInt() handles badly.
  const std::array<std::pair<TextDirectionMode, QString>, 3> modes{{
      {kTEXT_DIRECTION_AUTO, tr("Automatic")},
      {kTEXT_DIRECTION_LTR, tr("Left-to-Right")},
      {kTEXT_DIRECTION_RTL, tr("Right-to-Left")},
  }};

  for (const auto &[mode, text] : modes) {
    auto *action = text_direction_group_->addAction(text);
    action->setCheckable(true);
    action->setData(static_cast<int>(mode));
    action->setChecked(mode == text_direction_mode_);
    connect(action, &QAction::triggered, this,
            [this, mode = mode]() { SetTextDirectionMode(mode); });
    text_direction_menu_->addAction(action);
  }

  text_direction_menu_->setToolTip(
      tr("Which way the text runs. Automatic gives every line the direction of "
         "its own first letter."));

  // This is what puts the submenu in the editor's context menu.
  ui_->textPage->addAction(text_direction_menu_->menuAction());
}

}  // namespace GpgFrontend::UI
