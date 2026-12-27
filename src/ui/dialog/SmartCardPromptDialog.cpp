/*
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

#include "SmartCardPromptDialog.h"

namespace GpgFrontend::UI {

SmartCardPromptDialog::SmartCardPromptDialog(QWidget* parent)
    : QDialog(parent) {
  setWindowTitle(tr("Smart Card"));
  setModal(true);
  setMinimumWidth(380);

  auto* icon = new QLabel(this);
  icon->setPixmap(QIcon(u":/icons/smart-card.png"_s).pixmap(QSize(40, 40)));
  icon->setAlignment(Qt::AlignTop);

  title_label_ = new QLabel(this);
  title_label_->setObjectName(u"cardPromptTitle"_s);
  auto title_font = title_label_->font();
  title_font.setBold(true);
  title_font.setPointSizeF(title_font.pointSizeF() + 1);
  title_label_->setFont(title_font);
  title_label_->setWordWrap(true);
  text_label_ = new QLabel(this);
  text_label_->setObjectName(u"cardPromptText"_s);
  text_label_->setTextFormat(Qt::PlainText);
  text_label_->setWordWrap(true);

  auto* box = new QDialogButtonBox(this);
  button_ = box->addButton(QDialogButtonBox::Cancel);
  button_->setObjectName(u"cardPromptButton"_s);
  connect(box, &QDialogButtonBox::rejected, this,
          &SmartCardPromptDialog::reject);

  auto* texts = new QVBoxLayout();
  texts->addWidget(title_label_);
  texts->addWidget(text_label_);
  texts->addStretch();
  auto* top = new QHBoxLayout();
  top->setSpacing(14);
  top->addWidget(icon);
  top->addLayout(texts, 1);
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(20, 20, 20, 16);
  layout->setSpacing(14);
  layout->addLayout(top);
  layout->addWidget(box);
}

auto SmartCardPromptDialog::Asks(CardPrompt prompt) -> bool {
  return prompt == CardPrompt::kINSERT || prompt == CardPrompt::kWRONG_CARD ||
         prompt == CardPrompt::kTOUCH;
}

void SmartCardPromptDialog::SetPrompt(CardPrompt prompt,
                                      const QString& serial) {
  prompt_ = prompt;
  const auto needed =
      serial.isEmpty()
          ? tr("Insert it or plug in your security key.")
          : tr("Insert card %1 or plug in that security key.").arg(serial);
  switch (prompt) {
    case CardPrompt::kINSERT:
      title_label_->setText(tr("A smart card is needed"));
      text_label_->setText(needed);
      break;
    case CardPrompt::kWRONG_CARD:
      title_label_->setText(tr("This is not the right smart card"));
      text_label_->setText(needed);
      break;
    case CardPrompt::kTOUCH:
      title_label_->setText(tr("Touch your security key"));
      text_label_->setText(tr("It waits for a touch before it goes on."));
      break;
    case CardPrompt::kNONE:
    case CardPrompt::kWORKING:
      break;
  }
  button_->setText(prompt == CardPrompt::kTOUCH ? tr("Hide") : tr("Cancel"));
}

void SmartCardPromptDialog::reject() {
  if (prompt_ == CardPrompt::kINSERT || prompt_ == CardPrompt::kWRONG_CARD) {
    CardPromptService::Cancel();
  }
  QDialog::reject();
}

}  // namespace GpgFrontend::UI
