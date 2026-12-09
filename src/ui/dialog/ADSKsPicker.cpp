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

#include "ADSKsPicker.h"

#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/GpgUtils.h"
#include "ui/UISignalStation.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/widgets/KeyTreeView.h"

namespace GpgFrontend::UI {

ADSKsPicker::ADSKsPicker(int channel, GpgKeyPtr key,
                         const GpgKeyTreeProxyModel::KeyFilter& filter,
                         QWidget* parent)
    : GeneralDialog(typeid(ADSKsPicker).name(), parent),
      tree_view_(new KeyTreeView(
          channel,
          [](GpgAbstractKey* k) {
            return k->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY;
          },
          [=](const GpgAbstractKey* k) {
            return (k->KeyType() != GpgAbstractKeyType::kGPG_SUBKEY ||
                    (k->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY &&
                     k->IsHasEncrCap())) &&
                   filter(k);
          })),
      channel_(channel),
      key_(std::move(key)) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return channel_; },
      [this](int channel) { channel_ = channel; });

  tree_view_->setStyleSheet("QTreeView::item { height: 28px; }");

  auto* confirm_button = new QPushButton(tr("Confirm"));
  auto* cancel_button = new QPushButton(tr("Cancel"));

  confirm_button->setDisabled(true);

  connect(tree_view_, &KeyTreeView::SignalKeysChecked, this,
          [=](const GpgAbstractKeyPtrList& keys) {
            confirm_button->setDisabled(adding_ || keys.empty());
          });

  connect(confirm_button, &QPushButton::clicked, this, [=]() {
    if (adding_) return;
    if (tree_view_->GetAllCheckedSubKey().isEmpty()) {
      QMessageBox::information(this, tr("No Subkeys Selected"),
                               tr("Please select at least one Subkey."));

      return;
    }
    adding_ = true;
    confirm_button->setDisabled(true);
    slot_add_adsk(tree_view_->GetAllCheckedSubKey());
  });

  connect(cancel_button, &QPushButton::clicked, this, &QDialog::reject);

  auto* main_layout = new QVBoxLayout();
  auto* title_label = new QLabel(tr("Subkeys to add as ADSKs:"));
  main_layout->addWidget(title_label);
  main_layout->addWidget(tree_view_, 1);

  auto* tips_label = new QLabel(
      tr("ADSK (Additional Decryption Subkey) allows others to encrypt data "
         "for you without having access to your private key. You are only "
         "allow to check subkeys with encryption capability."));
  tips_label->setWordWrap(true);
  main_layout->addWidget(tips_label);

  main_layout->addStretch();

  auto* btn_layout = new QHBoxLayout();
  btn_layout->addStretch();
  btn_layout->addWidget(confirm_button);
  btn_layout->addWidget(cancel_button);

  main_layout->addLayout(btn_layout);

  setLayout(main_layout);

  this->setMinimumSize(480, 420);
  this->resize(640, 560);

  this->setWindowFlags(Qt::Window | Qt::WindowTitleHint |
                       Qt::CustomizeWindowHint);

  this->setModal(true);
  this->setWindowTitle(tr("ADSKs Picker"));

  movePosition2CenterOfParent();

  this->show();
  this->raise();
  this->activateWindow();
}

void ADSKsPicker::slot_add_adsk(const QList<GpgSubKey>& s_keys) {
  // Under the channel's engine lease, so a reload of the key databases cannot
  // reclaim the context while the subkeys are added.
  RunGpgOperaAsync(
      channel_,
      [=, channel = channel_,
       key = key_](const DataObjectPtr& data_object) -> GFError {
        QStringList err_sub_key_infos;
        for (const auto& s_key : s_keys) {
          auto [err, _] =
              KeyManagementOperation::GetInstance(channel).AddADSKSync(key,
                                                                       s_key);
          if (err.Ok()) continue;

          err_sub_key_infos.append(tr("Key ID: %1 Reason: %2")
                                       .arg(s_key.ID())
                                       .arg(DescribeGFError(err).second));
        }
        data_object->Swap({err_sub_key_infos});
        return {};
      },
      [=, self = QPointer<ADSKsPicker>(this)](
          const GFError& ret, const DataObjectPtr& data_object) {
        // Thrown, or refused: its key database is gone.
        if (!ret.Ok()) {
          QMessageBox::critical(
              self, tr("Unknown Error"),
              tr("Caught unknown error while adding the subkeys as ADSKs."));
          if (self != nullptr) self->close();
          return;
        }

        if (data_object == nullptr || !data_object->Check<QStringList>()) {
          return;
        }
        auto err_sub_key_infos = ExtractParams<QStringList>(data_object, 0);

        if (!err_sub_key_infos.isEmpty()) {
          QStringList failed_info;
          for (const auto& info : err_sub_key_infos) {
            failed_info.append(info);
          }
          auto details = failed_info.join("\n\n");

          // Deleted when exec() returns (it was never deleted at all); on
          // the heap, so this picker going meanwhile cannot free it twice.
          auto* msg_box = new QMessageBox(self);
          msg_box->setAttribute(Qt::WA_DeleteOnClose);
          msg_box->setIcon(QMessageBox::Warning);
          msg_box->setWindowTitle(err_sub_key_infos.size() == s_keys.size()
                                      ? tr("Failed")
                                      : tr("Partially Failed"));
          msg_box->setText(
              err_sub_key_infos.size() == s_keys.size()
                  ? tr("Failed to add all selected subkeys.")
                  : tr("Some subkeys failed to be added as ADSKs."));
          msg_box->setDetailedText(details);
          msg_box->exec();
        }

        emit UISignalStation::GetInstance()->SignalKeyDatabaseRefresh();

        // accept() closes it (and so deletes it) and says finished once.
        if (self != nullptr) self->accept();
      },
      "add_adsk",
      {{OpenPGPEngine::kGNUPG, "2.2.0"}, {OpenPGPEngine::kRPGP, "0.1.0"}});
}
}  // namespace GpgFrontend::UI
