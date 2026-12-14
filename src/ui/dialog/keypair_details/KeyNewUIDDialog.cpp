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

#include "KeyNewUIDDialog.h"

#include "core/function/openpgp/UserIdOperation.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "shell/rules/KeyGenProfile.h"
#include "ui/UISignalStation.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/KeyGenerateHelper.h"

namespace GpgFrontend::UI {
KeyNewUIDDialog::KeyNewUIDDialog(int channel, GpgKeyPtr key, QWidget* parent)
    : GeneralDialog(typeid(KeyNewUIDDialog).name(), parent),
      current_gpg_context_channel_(channel),
      m_key_(std::move(key)) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return current_gpg_context_channel_; },
      [this](int channel) { current_gpg_context_channel_ = channel; });

  assert(m_key_ != nullptr);

  auto* title_label = new QLabel(tr("Add a new User ID"));
  QFont title_font = title_label->font();
  title_font.setBold(true);
  title_font.setPointSize(title_font.pointSize() + 1);
  title_label->setFont(title_font);

  auto* hint_label = new QLabel(
      tr("A User ID pairs a name with an optional email and comment. The name "
         "is required."));
  hint_label->setWordWrap(true);

  name_ = new QLineEdit();
  name_->setClearButtonEnabled(true);
  name_->setPlaceholderText(tr("Full name"));
  email_ = new QLineEdit();
  email_->setClearButtonEnabled(true);
  email_->setPlaceholderText(tr("name@example.com"));
  comment_ = new QLineEdit();
  comment_->setClearButtonEnabled(true);
  comment_->setPlaceholderText(tr("Optional comment"));

  // What is wrong with a field is said under it, in the words key generation
  // uses.
  name_problem_ = CreateFieldProblemLabel(this);
  email_problem_ = CreateFieldProblemLabel(this);
  comment_problem_ = CreateFieldProblemLabel(this);

  auto* form_layout = new QFormLayout();
  form_layout->setContentsMargins(0, 0, 0, 0);
  form_layout->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
  form_layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
  form_layout->addRow(tr("Name"), FieldWithProblem(name_, name_problem_, this));
  form_layout->addRow(tr("Email"),
                      FieldWithProblem(email_, email_problem_, this));
  form_layout->addRow(tr("Comment"),
                      FieldWithProblem(comment_, comment_problem_, this));

  button_box_ =
      new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  button_box_->button(QDialogButtonBox::Ok)->setText(tr("Create"));

  auto* header_layout = new QVBoxLayout();
  header_layout->setSpacing(4);
  header_layout->addWidget(title_label);
  header_layout->addWidget(hint_label);

  auto engine =
      OpenPGPContext::GetInstance(current_gpg_context_channel_).Engine();
  if (engine == OpenPGPEngine::kGNUPG) {
    auto* primary_notice =
        new QLabel(tr("The new User ID will be set as the primary User ID."));
    primary_notice->setWordWrap(true);
    header_layout->addWidget(primary_notice);
  }

  auto* layout = new QVBoxLayout();
  layout->setContentsMargins(18, 18, 18, 18);
  layout->setSpacing(12);
  layout->addLayout(header_layout);
  layout->addLayout(form_layout);
  layout->addWidget(button_box_);

  connect(name_, &QLineEdit::textChanged, this,
          &KeyNewUIDDialog::refresh_widgets_state);
  connect(email_, &QLineEdit::textChanged, this,
          &KeyNewUIDDialog::refresh_widgets_state);
  connect(comment_, &QLineEdit::textChanged, this,
          &KeyNewUIDDialog::refresh_widgets_state);
  connect(button_box_, &QDialogButtonBox::accepted, this,
          &KeyNewUIDDialog::slot_create_new_uid);
  connect(button_box_, &QDialogButtonBox::rejected, this,
          &KeyNewUIDDialog::reject);

  this->setLayout(layout);
  this->setMinimumWidth(460);
  this->setWindowTitle(tr("Create New UID"));
  this->setAttribute(Qt::WA_DeleteOnClose, true);
  this->setModal(true);

  connect(this, &KeyNewUIDDialog::SignalUIDCreated,
          UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyDatabaseRefresh);

  refresh_widgets_state();
  name_->setFocus();
}

void KeyNewUIDDialog::refresh_widgets_state() {
  // The rule and the words key generation uses (shell). The name's length is
  // only advisory (handled at submit).
  const auto check =
      CheckKeyGenIdentity(name_->text(), email_->text(), comment_->text());

  // An empty name is not yet a mistake: the hint above says a name is needed,
  // and Create stays off until there is one.
  ShowFieldProblem(name_problem_,
                   name_->text().trimmed().isEmpty() ? QString() : check.name);
  ShowFieldProblem(email_problem_, check.email);
  ShowFieldProblem(comment_problem_, check.comment);

  button_box_->button(QDialogButtonBox::Ok)->setEnabled(check.Ok());
}

void KeyNewUIDDialog::slot_create_new_uid() {
  const auto name = name_->text().trimmed();
  const auto email = email_->text().trimmed();
  const auto comment = comment_->text().trimmed();

  // Guard again: the Create button is only enabled when input is valid, but a
  // programmatic accept() could still land here on invalid input.
  refresh_widgets_state();
  if (!button_box_->button(QDialogButtonBox::Ok)->isEnabled()) return;

  if (!ConfirmShortUserIdName(this, name)) return;

  auto f = [this, name, comment, email](const OperaWaitingHd& hd) {
    UserIdOperation::GetInstance(current_gpg_context_channel_)
        .AddUID(m_key_, name, comment, email,
                [this, alive = QPointer<QObject>(this), hd](
                    GFError err, const DataObjectPtr&) {
                  // stop showing the waiting dialog
                  hd();
                  // The wait is over either way; the dialog may not be.
                  if (alive.isNull()) return;

                  if (err.Ok()) {
                    emit SignalUIDCreated();

                    // Present the notice over the parent window and close the
                    // form first, so it never stacks above a dialog that is
                    // about to vanish.
                    auto* msg_box =
                        new QMessageBox(qobject_cast<QWidget*>(this->parent()));
                    msg_box->setAttribute(Qt::WA_DeleteOnClose);
                    msg_box->setStandardButtons(QMessageBox::Ok);
                    msg_box->setIcon(QMessageBox::Information);
                    msg_box->setWindowTitle(tr("Successful Operation"));
                    msg_box->setText(tr("Successfully added a new UID."));
                    msg_box->setModal(true);
                    msg_box->open();

                    this->close();
                  } else if (!err.Canceled()) {
                    // Keep the dialog open so the user can retry.
                    QMessageBox::critical(
                        this, tr("Operation Failed"),
                        tr("An error occurred during the operation.") + "\n\n" +
                            DescribeGFError(err).second);
                  }
                });
  };
  GpgOperaHelper::WaitForOpera(this, tr("Creating UID"), f);
}

}  // namespace GpgFrontend::UI
