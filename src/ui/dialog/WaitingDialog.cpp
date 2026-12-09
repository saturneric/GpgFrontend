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

#include "WaitingDialog.h"

#include "ui/dialog/GeneralDialog.h"

namespace GpgFrontend::UI {

// No name for GeneralDialog: the size is fixed and showEvent() centres the
// dialog, so a saved geometry would never be used.
WaitingDialog::WaitingDialog(const QString& title, bool range, QWidget* parent,
                             bool cancelable)
    : GeneralDialog(QString(), parent), pb_(new QProgressBar()) {
  pb_->setRange(0, range ? 100 : 0);
  pb_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  pb_->setTextVisible(false);

  auto* layout = new QVBoxLayout();
  layout->addWidget(pb_);

  if (cancelable) {
    cancel_button_ = new QPushButton(tr("Cancel"));
    connect(cancel_button_, &QPushButton::clicked, this,
            &WaitingDialog::request_cancel);

    auto* button_layout = new QHBoxLayout();
    button_layout->addStretch();
    button_layout->addWidget(cancel_button_);
    layout->addLayout(button_layout);
  }

  this->setLayout(layout);

  this->setModal(true);
  this->setWindowFlags(Qt::Window | Qt::WindowTitleHint |
                       Qt::CustomizeWindowHint);
  this->setWindowTitle(title);
  this->setAttribute(Qt::WA_DeleteOnClose);
  this->setFixedSize(240, cancelable ? 80 : 42);

  connect(this, &WaitingDialog::SignalUpdateValue, this,
          &WaitingDialog::SlotUpdateValue);

  this->movePosition2CenterOfParent();

  // Note: the dialog is intentionally not shown here. Callers decide when to
  // present it (e.g. only after a crypto operation has run long enough to be
  // worth a dialog), so the show/raise/activate logic lives in showEvent().
}

void WaitingDialog::SlotUpdateValue(int value) {
  if (pb_->maximum() > 0) pb_->setValue(value);
}

void WaitingDialog::SlotMarkCancelling() {
  if (cancel_button_ == nullptr) return;
  cancel_button_->setEnabled(false);
  cancel_button_->setText(tr("Cancelling..."));
}

void WaitingDialog::request_cancel() {
  // Ask once: the button is disabled while the request is pending.
  if (cancel_button_ == nullptr || !cancel_button_->isEnabled()) return;
  SlotMarkCancelling();
  emit SignalCancelRequested();
}

void WaitingDialog::SlotFinish() {
  finished_ = true;
  // accept() closes the window too (Qt 6.3 and later). A close() before it
  // went through reject() and said finished twice, Rejected and then
  // Accepted.
  accept();
}

void WaitingDialog::SetUserClosable(bool closable) {
  user_closable_ = closable;
}

void WaitingDialog::reject() {
  if (!user_closable_ && !finished_) return;
  if (cancel_button_ == nullptr || finished_) {
    GeneralDialog::reject();
    return;
  }
  request_cancel();
}

void WaitingDialog::closeEvent(QCloseEvent* event) {
  if (!user_closable_ && !finished_) {
    event->ignore();
    return;
  }
  if (cancel_button_ == nullptr || finished_) {
    GeneralDialog::closeEvent(event);
    return;
  }
  event->ignore();
  request_cancel();
}

void WaitingDialog::showEvent(QShowEvent* event) {
  GeneralDialog::showEvent(event);
  this->movePosition2CenterOfParent();
  this->raise();
  this->activateWindow();
}

}  // namespace GpgFrontend::UI
