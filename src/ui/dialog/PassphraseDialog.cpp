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

#include "PassphraseDialog.h"

#include "core/function/CoreSignalStation.h"
#include "shell/present/KeyPresentation.h"
#include "shell/rules/PassphraseEntryRules.h"
#include "ui/function/UIStyle.h"
#include "ui/widgets/SecretEntryPanel.h"

namespace GpgFrontend::UI {

PassphraseDialog::PassphraseDialog(
    const QSharedPointer<GpgPassphraseContext>& ctx, QWidget* parent)
    : QDialog(parent), ctx_(ctx) {
  const bool card_pin = ctx_->IsCardPin();
  const auto code = ctx_->GetCardCode();
  const auto code_name = Shell::CardCodeName(code);
  setWindowTitle(card_pin ? tr("%1 Required").arg(code_name)
                          : tr("Passphrase Required"));
  setModal(true);
  setMinimumWidth(480);
  resize(520, ctx_->ShouldConfirm() ? 360 : 310);

  auto* main_layout = new QVBoxLayout(this);
  main_layout->setContentsMargins(22, 22, 22, 18);
  main_layout->setSpacing(14);

  auto* title_label = new QLabel(!card_pin ? tr("Enter Passphrase")
                                 : ctx_->IsAskForNew()
                                     ? tr("Choose a New %1").arg(code_name)
                                     : tr("Enter Smart Card %1").arg(code_name),
                                 this);
  QFont title_font = title_label->font();
  title_font.setPointSize(title_font.pointSize() + 2);
  title_font.setBold(true);
  title_label->setFont(title_font);

  auto* info_label = new QLabel(
      !card_pin ? tr("Please enter the passphrase required for the current "
                     "operation.")
      : ctx_->IsAskForNew() ? tr("It has at least %1 characters.")
                                  .arg(Shell::CardCodeMinLength(code))
      : ctx_->GetKey() != nullptr
          ? tr("Please enter the PIN of the smart card that holds the key.")
          : tr("Please enter the %1 the smart card has now.").arg(code_name),
      this);
  info_label->setWordWrap(true);

  // A retry means the previous attempt was rejected. Say so plainly: otherwise
  // the dialog simply reappears unchanged and reads as if it had been ignored,
  // leaving the user to retype the same wrong passphrase.
  // A card says how many wrong PINs it still takes instead.
  QLabel* retry_label = nullptr;
  auto retry_text =
      card_pin ? Shell::CardPinTriesLine(ctx_->GetCardTriesLeft(), code)
      : ctx_->IsPreWasBad() ? Shell::PassphraseRetryLine()
                            : QString();
  if (!retry_text.isEmpty()) {
    if (!card_pin) setWindowTitle(tr("Incorrect Passphrase"));

    retry_label = new QLabel(retry_text, this);
    retry_label->setObjectName(u"retryLabel"_s);
    retry_label->setWordWrap(true);

    SetLabelTextColor(retry_label, DangerColor(palette()));

    QFont retry_font = retry_label->font();
    retry_font.setBold(true);
    retry_label->setFont(retry_font);
  }

  auto* details_frame = new QFrame(this);
  details_frame->setObjectName("detailsFrame");
  details_frame->setFrameShape(QFrame::StyledPanel);
  details_frame->setFrameShadow(QFrame::Plain);

  auto* details_layout = new QVBoxLayout(details_frame);
  details_layout->setContentsMargins(12, 10, 12, 10);
  details_layout->setSpacing(6);

  // What it is for, in the words the phone uses, rather than the engine's
  // own name for what it asks; then the key, where there is one.
  auto key = ctx_->GetKey();
  QStringList details;
  const auto purpose = card_pin ? QString()
                                : Shell::DescribePassphrasePurpose(
                                      ctx_->IsAskForNew(), key != nullptr,
                                      ctx_->GetPassphraseInfo());
  if (!purpose.isEmpty()) details << purpose;
  if (card_pin) details << tr("Smart Card: %1").arg(ctx_->GetCardSerial());
  if (key != nullptr) {
    if (const auto nickname = Shell::KeyNickname(ctx_->GetChannel(), key.get());
        !nickname.isEmpty()) {
      details << Shell::KeyNicknameTitle() + ": " + nickname;
    }
    details << tr("Key ID: %1").arg(key->ID());
    details << tr("Key UID: %1").arg(key->UID());
  }

  auto* details_label = new QLabel(details.join('\n'), details_frame);
  // A nickname and a user ID are shown as they are, never read as markup.
  details_label->setTextFormat(Qt::PlainText);
  details_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
  details_label->setWordWrap(true);
  details_layout->addWidget(details_label);

  auto* form_layout = new QFormLayout();
  form_layout->setContentsMargins(0, 2, 0, 0);
  form_layout->setHorizontalSpacing(14);
  form_layout->setVerticalSpacing(10);
  form_layout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
  form_layout->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

  password_edit_ = new QLineEdit(this);
  password_edit_->setObjectName(u"passwordEdit"_s);
  password_edit_->setEchoMode(QLineEdit::Password);
  password_edit_->setPlaceholderText(
      card_pin ? QString() : tr("Enter your passphrase here"));
#ifndef Q_OS_MACOS
  password_edit_->setMinimumHeight(30);
#endif

  confirm_password_edit_ = new QLineEdit(this);
  confirm_password_edit_->setEchoMode(QLineEdit::Password);
  confirm_password_edit_->setObjectName(u"confirmPasswordEdit"_s);
  confirm_password_edit_->setPlaceholderText(
      card_pin ? QString() : tr("Enter your passphrase again"));
#ifndef Q_OS_MACOS
  confirm_password_edit_->setMinimumHeight(30);
#endif

  auto* password_row = new QWidget(this);
  auto* password_row_layout = new QHBoxLayout(password_row);
  password_row_layout->setContentsMargins(0, 0, 0, 0);
  password_row_layout->setSpacing(8);

  show_password_checkbox_ = new QCheckBox(tr("Show"), this);

  connect(show_password_checkbox_, &QCheckBox::toggled, this,
          [this](bool checked) {
            const auto echo_mode =
                checked ? QLineEdit::Normal : QLineEdit::Password;

            password_edit_->setEchoMode(echo_mode);

            if (confirm_password_edit_ != nullptr) {
              confirm_password_edit_->setEchoMode(echo_mode);
            }
          });

  connect(password_edit_, &QLineEdit::textChanged, this,
          [this](const QString& text) { update_passphrase_strength(text); });

  password_row_layout->addWidget(password_edit_, 1);
  password_row_layout->addWidget(show_password_checkbox_);

  form_layout->addRow(card_pin ? code_name + ':' : tr("Passphrase:"),
                      password_row);

  auto* strength_widget = new QWidget(this);
  auto* strength_layout = new QHBoxLayout(strength_widget);
  strength_layout->setContentsMargins(0, 0, 0, 0);
  strength_layout->setSpacing(8);

  passphrase_strength_bar_ = new QProgressBar(strength_widget);
  passphrase_strength_bar_->setRange(0, 100);
  passphrase_strength_bar_->setTextVisible(false);
  passphrase_strength_bar_->setFixedHeight(8);

  passphrase_strength_label_ = new QLabel(strength_widget);
  passphrase_strength_label_->setMinimumWidth(80);
  passphrase_strength_label_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

  strength_layout->addWidget(passphrase_strength_bar_, 1);
  strength_layout->addWidget(passphrase_strength_label_);

  // A card's code is short and mostly digits; the tries protect it.
  if (ctx_->IsAskForNew() && !card_pin) {
    form_layout->addRow(tr("Strength:"), strength_widget);
  } else {
    passphrase_strength_bar_->setVisible(false);
    passphrase_strength_label_->setVisible(false);
    strength_widget->hide();
  }

  if (ctx_->ShouldConfirm()) {
    form_layout->addRow(tr("Confirm:"), confirm_password_edit_);
  } else {
    confirm_password_edit_->hide();
  }

  auto* button_layout = new QHBoxLayout();
  button_layout->setContentsMargins(0, 6, 0, 0);

  timeout_label_ = new QLabel(this);
  button_layout->addWidget(timeout_label_);
  button_layout->addStretch();

  auto* cancel_button = new QPushButton(tr("Cancel"), this);
  auto* ok_button = new QPushButton(tr("OK"), this);
  ok_button->setObjectName(u"okButton"_s);

  ok_button->setDefault(true);
  ok_button->setAutoDefault(true);
  if (card_pin) {
    // Too short for any card: nothing to send yet.
    ok_button->setEnabled(false);
    connect(password_edit_, &QLineEdit::textChanged, ok_button,
            [ok_button, code](const QString& text) {
              ok_button->setEnabled(text.toUtf8().size() >=
                                    Shell::CardCodeMinLength(code));
            });
  }

  connect(ok_button, &QPushButton::clicked, this, [this]() {
    if (!validate_passphrase_input()) return;
    accept();
  });
  connect(cancel_button, &QPushButton::clicked, this, [this]() { reject(); });

  button_layout->addWidget(cancel_button);
  button_layout->addWidget(ok_button);

  main_layout->addWidget(title_label);
  main_layout->addWidget(info_label);
  if (retry_label != nullptr) main_layout->addWidget(retry_label);
  main_layout->addWidget(details_frame);
  main_layout->addLayout(form_layout);
  main_layout->addLayout(button_layout);

  update_passphrase_strength(password_edit_->text());
  password_edit_->setFocus();

  // Abort the operation if the user does not respond within the timeout window.
  // A rejected dialog yields an empty passphrase, which the caller treats as
  // cancellation. A timeout of 0 means the user is never rushed: no countdown
  // is shown and the prompt waits for as long as it takes.
  remaining_seconds_ = ctx_->GetTimeoutSeconds();
  if (remaining_seconds_ > 0) {
    update_timeout_label();
    timeout_timer_ = new QTimer(this);
    timeout_timer_->setInterval(1000);
    connect(timeout_timer_, &QTimer::timeout, this, [this]() {
      if (--remaining_seconds_ <= 0) {
        timeout_timer_->stop();
        reject();
        return;
      }
      update_timeout_label();
    });
    timeout_timer_->start();
  } else {
    timeout_label_->hide();
  }

  // The requester gave up on this prompt (its own deadline elapsed). Close, so
  // the prompt cannot outlive the operation it belongs to and sit on screen
  // holding the modal stack with nobody listening for its answer.
  connect(CoreSignalStation::GetInstance(),
          &CoreSignalStation::SignalCloseUserInputPassphrase, this,
          [this](const QSharedPointer<GpgPassphraseContext>& ctx) {
            if (ctx != ctx_) return;
            reject();
          });

  adjustSize();
  resize(std::max(width(), 520), height());
}

[[nodiscard]] auto PassphraseDialog::Passphrase() const -> GFBuffer {
  return password_edit_ != nullptr ? GFBuffer(password_edit_->text())
                                   : GFBuffer();
}

[[nodiscard]] auto PassphraseDialog::validate_passphrase_input() -> bool {
  if (password_edit_ == nullptr) {
    return false;
  }

  if (!ctx_->ShouldConfirm()) {
    return true;
  }

  if (confirm_password_edit_ == nullptr) {
    return false;
  }

  // The phone's sheet applies the same rule.
  const auto problem = Shell::CheckPassphraseEntry(
      password_edit_->text(), confirm_password_edit_->text(), true);
  if (problem == Shell::PassphraseEntryProblem::kNone) return true;

  auto words = Shell::DescribePassphraseEntryProblem(problem);
  if (ctx_->IsCardPin()) {
    words = {tr("%1 Mismatch").arg(Shell::CardCodeName(ctx_->GetCardCode())),
             tr("The two entries do not match. Please enter them again.")};
  }
  QMessageBox::warning(this, words.title, words.text);
  auto* again = problem == Shell::PassphraseEntryProblem::kEmpty
                    ? password_edit_
                    : confirm_password_edit_;
  if (problem == Shell::PassphraseEntryProblem::kMismatch) {
    confirm_password_edit_->clear();
  }
  again->setFocus();
  again->selectAll();
  return false;
}

PassphraseDialog::~PassphraseDialog() { Clear(); }

void PassphraseDialog::Clear() {
  // Zeroed where it lay, undo history included, as the other secret prompts
  // wipe their fields; clear() alone is an undoable edit, which kept the
  // passphrase one undo away for the dialog's lifetime.
  for (auto* edit : {password_edit_, confirm_password_edit_}) {
    if (edit != nullptr) SecretEntryPanel::ScrubField(edit);
  }
}

void PassphraseDialog::update_timeout_label() {
  if (timeout_label_ == nullptr) {
    return;
  }

  const auto minutes = remaining_seconds_ / 60;
  const auto seconds = remaining_seconds_ % 60;
  timeout_label_->setText(tr("Closing in %1:%2")
                              .arg(minutes)
                              .arg(seconds, 2, 10, QLatin1Char('0')));
}

void PassphraseDialog::update_passphrase_strength(const QString& text) {
  // Graded and painted as every other passphrase prompt does it.
  SecretEntryPanel::ShowStrength(passphrase_strength_bar_,
                                 passphrase_strength_label_, text, false);
}

}  // namespace GpgFrontend::UI