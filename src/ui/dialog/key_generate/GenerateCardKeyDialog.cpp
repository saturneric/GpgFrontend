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

#include "GenerateCardKeyDialog.h"

#include "core/function/gpg/GpgSmartCardManager.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "shell/rules/KeyGenProfile.h"
#include "ui/UISignalStation.h"
#include "ui/function/GpgErrorMessageBox.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/KeyGenerateHelper.h"
#include "ui_GenerateCardKeyDialog.h"

namespace GpgFrontend::UI {

GenerateCardKeyDialog::GenerateCardKeyDialog(int channel,
                                             const QString& serial_number,
                                             QWidget* parent)
    : GeneralDialog("GenerateCardKeyDialog", parent),
      channel_(channel),
      serial_number_(serial_number),
      ui_(QSharedPointer<Ui_GenerateCardKeyDialog>::create()) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return channel_; },
      [this](int channel) { channel_ = channel; });

  ui_->setupUi(this);

  ui_->nameLabel->setText(tr("Name"));
  ui_->emailLabel->setText(tr("Email"));
  ui_->commentLabel->setText(tr("Comment"));
  ui_->expireLabel->setText(tr("Expire Date"));
  ui_->nonExpireCheckBox->setText(tr("Non Expire"));
  ui_->tipLabel->setText(
      tr("Warning: This Operation will overwrite keys which exist on card!"));
  ui_->generateButton->setText(tr("Generate"));

  // What is wrong with a field is said under it, in the words key generation
  // uses. Each caption keeps the height of its edit, so it stays level with
  // the edit when a line shows under it.
  name_problem_ = CreateFieldProblemLabel(this);
  email_problem_ = CreateFieldProblemLabel(this);
  comment_problem_ = CreateFieldProblemLabel(this);
  const std::array fields = {
      std::tuple{ui_->nameLabel, ui_->nameEdit, name_problem_},
      std::tuple{ui_->emailLabel, ui_->emailEdit, email_problem_},
      std::tuple{ui_->commentLabel, ui_->commentEdit, comment_problem_},
  };
  for (const auto& [caption, edit, problem] : fields) {
    int row = 0;
    int column = 0;
    int row_span = 0;
    int column_span = 0;
    ui_->gridLayout->getItemPosition(ui_->gridLayout->indexOf(edit), &row,
                                     &column, &row_span, &column_span);
    ui_->gridLayout->removeWidget(edit);
    ui_->gridLayout->addWidget(FieldWithProblem(edit, problem, this), row,
                               column, row_span, column_span);
    caption->setMinimumHeight(edit->sizeHint().height());
    ui_->gridLayout->setAlignment(caption, Qt::AlignLeft | Qt::AlignTop);
    connect(edit, &QLineEdit::textChanged, this,
            [this]() { refresh_identity_problems(false); });
  }
  ui_->errLabel->hide();

  // At least three days, two years to start with. Setting the minimum twice
  // made two years the shortest expiry there was.
  const auto now = CurrentDateTime();
  ui_->dateEdit->setMinimumDateTime(now.addDays(3));
  ui_->dateEdit->setDateTime(now.addYears(2));

  connect(ui_->generateButton, &QPushButton::clicked, this,
          &GenerateCardKeyDialog::slot_generate_card_key);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
  connect(ui_->nonExpireCheckBox, &QCheckBox::checkStateChanged, this,
          [this](Qt::CheckState state) {
            ui_->dateEdit->setDisabled(state == Qt::Checked);
          });
#else
  connect(
      ui_->nonExpireCheckBox, &QCheckBox::stateChanged, this,
      [this](int state) { ui_->dateEdit->setDisabled(state == Qt::Checked); });
#endif

  setWindowTitle(tr("Card Key Generation"));
  movePosition2CenterOfParent();
  setModal(true);

  this->show();
  this->raise();
  this->activateWindow();
}

auto GenerateCardKeyDialog::refresh_identity_problems(bool generating) -> bool {
  const auto name = ui_->nameEdit->text().trimmed();
  const auto email = ui_->emailEdit->text().trimmed();

  // The rule key generation uses; the card's generation also needs an
  // email address, which GnuPG's card dialog asks for. An empty field is
  // only a mistake once Generate is pressed.
  const auto check = CheckKeyGenIdentity(name, email, ui_->commentEdit->text());
  const auto email_missing = email.isEmpty();

  ShowFieldProblem(name_problem_,
                   name.isEmpty() && !generating ? QString() : check.name);
  ShowFieldProblem(email_problem_,
                   email_missing && generating
                       ? tr("Please give a valid email address.")
                       : check.email);
  ShowFieldProblem(comment_problem_, check.comment);

  return check.Ok() && !email_missing;
}

void GenerateCardKeyDialog::slot_generate_card_key() {
  const auto name = ui_->nameEdit->text().trimmed();
  const auto email = ui_->emailEdit->text().trimmed();
  const auto comment = ui_->commentEdit->text().trimmed();

  if (!refresh_identity_problems(true)) {
    this->show();
    this->raise();
    this->activateWindow();
    return;
  }

  if (!ConfirmShortUserIdName(this, name)) return;

  // On a worker thread: the card makes its keys itself, which can take
  // minutes, and the window must not freeze meanwhile.
  const auto channel = channel_;
  const auto serial_number = serial_number_;
  const auto expire = ui_->dateEdit->dateTime();
  const auto non_expire = ui_->nonExpireCheckBox->isChecked();
  auto card_err = std::make_shared<GpgError>(GPG_ERR_NO_ERROR);
  const QPointer<GenerateCardKeyDialog> self = this;
  GpgOperaHelper::RunOffGuiThread(this, tr("Generating"), channel, [=]() {
    auto [err, detail] = GpgSmartCardManager::GetInstance(channel).GenerateKey(
        serial_number, name, email, comment, expire, non_expire);
    *card_err = err;
    return GFError{};
  });
  if (self.isNull()) {
    if (*card_err == GPG_ERR_NO_ERROR) {
      emit UISignalStation::GetInstance() -> SignalKeyDatabaseRefresh();
    }
    return;
  }

  if (*card_err != GPG_ERR_NO_ERROR) {
    // Report the failure on the still-open dialog so the user can adjust and
    // retry; success is handled below.
    RaiseMessageBox(this, *card_err);
    return;
  }

  // Success: refresh the key database, then close the dialog and confirm to
  // the user anchored to the parent window, so the success notice doesn't
  // appear layered over a dialog that is about to disappear. accept() says
  // finished once, with the right result.
  connect(
      UISignalStation::GetInstance(),
      &UISignalStation::SignalKeyDatabaseRefreshDone, this,
      [this]() {
        auto* notify_parent = this->parentWidget();
        this->accept();
        QMessageBox::information(
            notify_parent, tr("Success"),
            tr("Card key generation completed successfully."));
      },
      Qt::SingleShotConnection);

  emit UISignalStation::GetInstance() -> SignalKeyDatabaseRefresh();
}

}  // namespace GpgFrontend::UI