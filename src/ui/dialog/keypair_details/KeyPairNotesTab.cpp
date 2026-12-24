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

#include "KeyPairNotesTab.h"

#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "shell/present/KeyPresentation.h"
#include "ui/UISignalStation.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/UIStyle.h"

namespace {
/// How long the typing has to rest before the note is written.
constexpr int kSaveDelayMs = 1000;

/// A box for a note. Of what is pasted or dropped it takes no more than a note
/// can have, and one character over, so that the cut is made and told as for
/// typed text: laying out one very long line first would freeze the window.
class NoteEdit : public QPlainTextEdit {
 protected:
  void insertFromMimeData(const QMimeData* source) override {
    constexpr auto kMost = GpgFrontend::kMaxKeyNoteLength + 1;
    if (source == nullptr || source->text().size() <= kMost) {
      QPlainTextEdit::insertFromMimeData(source);
      return;
    }
    QMimeData shorter;
    shorter.setText(source->text().left(kMost));
    QPlainTextEdit::insertFromMimeData(&shorter);
  }
};
}  // namespace

namespace GpgFrontend::UI {

KeyPairNotesTab::KeyPairNotesTab(int channel, const GpgAbstractKeyPtr& key,
                                 QWidget* parent)
    : QWidget(parent),
      current_gpg_context_channel_(channel),
      fingerprint_(key->Fingerprint()),
      edit_(new NoteEdit()),
      limit_label_(new QLabel()),
      save_timer_(new QTimer(this)) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone. What could not be saved on the old
  // channel is saved on the new one.
  KeepBoundToKeyDatabase(
      this, [this]() { return current_gpg_context_channel_; },
      [this](int channel) {
        current_gpg_context_channel_ = channel;
        Save();
      });

  edit_->setObjectName(u"keyNoteEdit"_s);
  edit_->setAccessibleName(tr("Notes"));
  edit_->setTabChangesFocus(true);
  edit_->setPlaceholderText(
      key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP
          ? tr("What is this group for?") + u"\n"_s +
                tr("Notes stay in this profile.")
          : tr("Who is this key from?") + u"\n"_s +
                tr("Notes stay in this profile and are never part of the "
                   "key."));
  setFocusProxy(edit_);

  limit_label_->setText(
      tr("A note can have up to %1 characters. The rest was left out.")
          .arg(QLocale().toString(kMaxKeyNoteLength)));
  limit_label_->setWordWrap(true);
  SetLabelTextTone(limit_label_, TextTone::kWARNING);
  limit_label_->hide();

  auto* layout = new QVBoxLayout();
  layout->setContentsMargins(0, 0, 0, 0);
  if (key->KeyType() == GpgAbstractKeyType::kGPG_KEY) {
    nickname_edit_ = new QLineEdit();
    nickname_edit_->setObjectName(u"keyNicknameEdit"_s);
    nickname_edit_->setAccessibleName(Shell::KeyNicknameTitle());
    nickname_edit_->setMaxLength(kMaxKeyNicknameLength);
    // What the key is called without one.
    nickname_edit_->setPlaceholderText(key->Name());
    // Not textEdited: a tool that types for the user sets the text.
    connect(nickname_edit_, &QLineEdit::textChanged, this, [this]() {
      if (loading_) return;
      nickname_unsaved_ = true;
      save_timer_->start();
    });
    // Left, or Enter pressed: shown as it was kept from then on.
    connect(nickname_edit_, &QLineEdit::editingFinished, this, [this]() {
      Save();
      show_kept_nickname();
    });

    auto* nickname_label = new QLabel(Shell::KeyNicknameTitle() + ": ");
    nickname_label->setBuddy(nickname_edit_);
    auto* nickname_row = new QHBoxLayout();
    nickname_row->addWidget(nickname_label);
    nickname_row->addWidget(nickname_edit_, 1);
    layout->addLayout(nickname_row);
  }
  layout->addWidget(edit_);
  layout->addWidget(limit_label_);
  setLayout(layout);

  save_timer_->setSingleShot(true);
  save_timer_->setInterval(kSaveDelayMs);
  connect(save_timer_, &QTimer::timeout, this, &KeyPairNotesTab::Save);

  connect(edit_, &QPlainTextEdit::textChanged, this,
          &KeyPairNotesTab::slot_text_changed);

  // Written elsewhere: another window on the same key.
  connect(UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyNotesChanged, this,
          &KeyPairNotesTab::slot_notes_changed);

  listed_ = is_listed();
  show_kept_nickname();
  show_note(KeyNoteRepository::GetInstance(channel).NoteOf(fingerprint_));

  setAttribute(Qt::WA_DeleteOnClose, true);
}

void KeyPairNotesTab::hideEvent(QHideEvent* event) {
  Save();
  QWidget::hideEvent(event);
}

void KeyPairNotesTab::slot_text_changed() {
  if (loading_) return;

  // What was just put in ends at the cursor; the range Qt reports as changed
  // can reach further. Cutting changes the text, which comes back here with
  // one that fits.
  if (Shell::CutKeyNoteToLimit(*edit_->document(),
                               edit_->textCursor().position(),
                               kMaxKeyNoteLength)) {
    limit_label_->show();
    return;
  }
  if (edit_->document()->characterCount() < kMaxKeyNoteLength) {
    limit_label_->hide();
  }

  unsaved_ = true;
  save_timer_->start();
}

void KeyPairNotesTab::show_kept_nickname() {
  if (nickname_edit_ == nullptr || nickname_unsaved_ ||
      IsRetiredChannelHandle(current_gpg_context_channel_)) {
    return;
  }
  const auto nickname =
      KeyNoteRepository::GetInstance(current_gpg_context_channel_)
          .NicknameOf(fingerprint_);
  // Kept while it was being typed, it may differ from the text by the space
  // at its end: that stays until the box is left.
  if (nickname == nickname_edit_->text() ||
      (nickname_edit_->hasFocus() &&
       nickname == KeyNoteRepository::CleanNickname(nickname_edit_->text()))) {
    return;
  }
  const QScopedValueRollback<bool> loading(loading_, true);
  nickname_edit_->setText(nickname);
}

void KeyPairNotesTab::slot_notes_changed() {
  show_kept_nickname();
  if (unsaved_ || IsRetiredChannelHandle(current_gpg_context_channel_)) return;

  const auto note = KeyNoteRepository::GetInstance(current_gpg_context_channel_)
                        .NoteOf(fingerprint_);
  const auto text = Shell::KeyNoteTextOf(*edit_->document());
  // Blank text is kept as no note, and stays as it was typed.
  if (note == text || (note.isEmpty() && text.trimmed().isEmpty())) return;
  show_note(note);
}

auto KeyPairNotesTab::is_listed() const -> bool {
  return AbstractKeyRepository::GetInstance(current_gpg_context_channel_)
             .GetKey(fingerprint_) != nullptr;
}

void KeyPairNotesTab::show_note(const QString& note) {
  const QScopedValueRollback<bool> loading(loading_, true);
  edit_->setPlainText(note);
  edit_->moveCursor(QTextCursor::End);
  limit_label_->hide();
}

void KeyPairNotesTab::Save() {
  save_timer_->stop();
  if (!unsaved_ && !nickname_unsaved_) return;

  // While the key databases are being replaced: still unsaved then, and
  // written once this tab is on the new channel.
  if (IsRetiredChannelHandle(current_gpg_context_channel_)) return;

  // Deleted while this was open: its note went with it, and must not wait
  // here for the key to come back.
  if (listed_ && !is_listed()) return;

  auto& notes = KeyNoteRepository::GetInstance(current_gpg_context_channel_);
  if (unsaved_ &&
      !notes.SetNote(fingerprint_, Shell::KeyNoteTextOf(*edit_->document()))) {
    return;
  }
  unsaved_ = false;
  if (nickname_unsaved_ &&
      !notes.SetNickname(fingerprint_, nickname_edit_->text())) {
    return;
  }
  nickname_unsaved_ = false;
  emit UISignalStation::GetInstance() -> SignalKeyNotesChanged();
}

}  // namespace GpgFrontend::UI
