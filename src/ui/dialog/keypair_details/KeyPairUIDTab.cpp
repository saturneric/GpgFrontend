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

#include "KeyPairUIDTab.h"

#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/UserIdOperation.h"
#include "core/function/openpgp/support/KeyManagementOpSupport.h"
#include "core/utils/GpgUtils.h"
#include "shell/present/KeyPresentation.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/RevocationOptionsDialog.h"
#include "ui/dialog/keypair_details/KeyNewUIDDialog.h"
#include "ui/dialog/keypair_details/KeyUIDSignDialog.h"
#include "ui/function/DateTimeText.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/KeyDatabaseRefresh.h"

namespace GpgFrontend::UI {

KeyPairUIDTab::KeyPairUIDTab(int channel, GpgKeyPtr key, QWidget* parent)
    : QWidget(parent),
      current_gpg_context_channel_(channel),
      m_key_(std::move(key)) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return current_gpg_context_channel_; },
      [this](int channel) { current_gpg_context_channel_ = channel; });

  assert(m_key_ != nullptr);

  create_uid_list();
  create_sign_list();
  create_uid_popup_menu();
  create_sign_popup_menu();

  auto* uid_buttons_layout = new QHBoxLayout();

  auto* add_uid_button = new QPushButton(tr("New UID"));

  if (!m_key_->IsHasMasterKey()) {
    add_uid_button->setDisabled(true);
  }
  uid_buttons_layout->addWidget(add_uid_button);

  auto* grid_layout = new QGridLayout();

  grid_layout->addWidget(uid_list_, 0, 0);
  grid_layout->addLayout(uid_buttons_layout, 1, 0);
  grid_layout->setContentsMargins(0, 10, 0, 0);

  auto* uid_group_box = new QGroupBox();
  uid_group_box->setLayout(grid_layout);
  uid_group_box->setTitle(tr("UIDs"));

  auto* sign_grid_layout = new QGridLayout();
  sign_grid_layout->addWidget(sig_list_, 0, 0);
  sign_grid_layout->setContentsMargins(0, 10, 0, 0);

  auto if_sign_key_supported =
      IsOpSupported<SignKeyOpTag>(current_gpg_context_channel_);

  auto* sign_group_box = new QGroupBox();
  sign_group_box->setLayout(sign_grid_layout);
  sign_group_box->setTitle(tr("Certifications of Selected User ID"));
  // Named for the manual's screenshots, which crop to this box.
  sign_group_box->setObjectName(u"uidSignatureBox"_s);

  auto* vbox_layout = new QVBoxLayout();
  vbox_layout->addWidget(uid_group_box);
  vbox_layout->addWidget(sign_group_box);
  // Hidden or left alone, never shown: it has no parent yet, and showing a
  // parentless widget opens it as a window of its own.
  if (!if_sign_key_supported) sign_group_box->hide();

  vbox_layout->setContentsMargins(0, 0, 0, 0);

  connect(add_uid_button, &QPushButton::clicked, this,
          &KeyPairUIDTab::slot_add_uid);
  connect(uid_list_, &QTableWidget::itemSelectionChanged, this,
          &KeyPairUIDTab::slot_refresh_sig_list);

  // Key Database Refresh
  connect(UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyDatabaseRefreshDone, this,
          &KeyPairUIDTab::slot_refresh_key);

  connect(this, &KeyPairUIDTab::SignalUpdateUIDInfo,
          UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyDatabaseRefresh);

  setLayout(vbox_layout);
  setAttribute(Qt::WA_DeleteOnClose, true);

  slot_refresh_uid_list();
}

void KeyPairUIDTab::create_uid_list() {
  uid_list_ = new QTableWidget(this);
  uid_list_->setColumnCount(4);
  uid_list_->horizontalHeader()->setSectionResizeMode(
      QHeaderView::ResizeToContents);
  uid_list_->verticalHeader()->hide();
  uid_list_->setShowGrid(false);
  uid_list_->setSelectionBehavior(QAbstractItemView::SelectRows);
  uid_list_->setSelectionMode(QAbstractItemView::SingleSelection);

  // tableitems not editable
  uid_list_->setEditTriggers(QAbstractItemView::NoEditTriggers);

  // no focus (rectangle around tableitems)
  // may be it should focus on whole row
  uid_list_->setFocusPolicy(Qt::NoFocus);
  uid_list_->setAlternatingRowColors(true);

  QStringList labels;
  labels << tr("Index") << tr("Name") << tr("Email") << tr("Comment");
  uid_list_->setHorizontalHeaderLabels(labels);
  uid_list_->horizontalHeader()->setStretchLastSection(true);
}

void KeyPairUIDTab::create_sign_list() {
  sig_list_ = new QTableWidget(this);
  sig_list_->setColumnCount(5);
  sig_list_->horizontalHeader()->setSectionResizeMode(
      QHeaderView::ResizeToContents);
  sig_list_->verticalHeader()->hide();
  sig_list_->setShowGrid(false);
  sig_list_->setSelectionBehavior(QAbstractItemView::SelectRows);

  // table items not editable
  sig_list_->setEditTriggers(QAbstractItemView::NoEditTriggers);

  // no focus (rectangle around table items)
  // may be it should focus on whole row
  sig_list_->setFocusPolicy(Qt::NoFocus);
  sig_list_->setAlternatingRowColors(true);

  QStringList labels;
  labels << tr("Key ID") << tr("Name") << tr("Email") << tr("Create Date")
         << tr("Expired Date");
  sig_list_->setHorizontalHeaderLabels(labels);
  sig_list_->horizontalHeader()->setStretchLastSection(false);
}

void KeyPairUIDTab::slot_refresh_uid_list() {
  int row = 0;

  uid_list_->setSelectionMode(QAbstractItemView::SingleSelection);

  // Keep the user on the UID they were looking at, e.g. the one just signed,
  // instead of jumping back to the first.
  QString selected_uid;
  for (int i = 0; i < uid_list_->rowCount() && i < buffered_uids_.size(); i++) {
    if (uid_list_->item(i, 0) != nullptr &&
        uid_list_->item(i, 0)->isSelected()) {
      selected_uid = buffered_uids_[i].GetUID();
      break;
    }
  }

  this->buffered_uids_.clear();

  for (auto& uid : m_key_->UIDs()) {
    this->buffered_uids_.push_back(std::move(uid));
  }

  // Listed by the engine for the key as it is now: under rPGP they are
  // checked against the signers' keys here, not read from the key listing.
  certifications_ =
      IsOpSupported<ListCertificationsOpTag>(current_gpg_context_channel_)
          ? KeyManagementOperation::GetInstance(current_gpg_context_channel_)
                .ListCertifications(m_key_)
          : KeyCertifications{};

  const int rows = static_cast<int>(buffered_uids_.size());
  uid_list_->setRowCount(rows);

  for (const auto& uid : buffered_uids_) {
    auto* tmp0 = new QTableWidgetItem(uid.GetName());
    uid_list_->setItem(row, 1, tmp0);

    auto* tmp1 = new QTableWidgetItem(uid.GetEmail());
    uid_list_->setItem(row, 2, tmp1);

    auto* tmp2 = new QTableWidgetItem(uid.GetComment());
    uid_list_->setItem(row, 3, tmp2);

    auto* tmp3 = new QTableWidgetItem(QString::number(row + 1));
    tmp3->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    tmp3->setTextAlignment(Qt::AlignCenter);
    uid_list_->setItem(row, 0, tmp3);

    if (row == 0) {
      for (auto i = 0; i < uid_list_->columnCount(); i++) {
        auto font = uid_list_->item(row, i)->font();
        font.setBold(true);
        uid_list_->item(row, i)->setFont(font);
      }
    }

    if (uid.GetRevoked() || uid.GetInvalid()) {
      for (auto i = 0; i < uid_list_->columnCount(); i++) {
        auto font = uid_list_->item(row, i)->font();
        font.setStrikeOut(true);
        uid_list_->item(row, i)->setFont(font);
      }
    }

    row++;
  }

  if (uid_list_->rowCount() > 0) {
    int select_row = 0;
    for (int i = 0; i < buffered_uids_.size(); i++) {
      if (buffered_uids_[i].GetUID() == selected_uid) {
        select_row = i;
        break;
      }
    }
    uid_list_->selectRow(select_row);
  }

  slot_refresh_sig_list();
}

void KeyPairUIDTab::slot_refresh_sig_list() {
  // Reset first: with no UID selected the loop below never reaches its own
  // reset, which left the previous UID's signatures on screen and in the
  // buffer get_sign_selected() reads.
  buffered_signatures_.clear();
  sig_list_->setRowCount(0);

  int uid_row = 0;
  int sig_row = 0;
  for (const auto& uid : buffered_uids_) {
    // Only Show Selected UID Signatures
    if (!uid_list_->item(uid_row++, 0)->isSelected()) {
      continue;
    }

    auto signatures = certifications_.value(uid.GetUID());
    for (auto& sig : signatures) {
      if (sig.IsInvalid() || sig.IsRevoked()) {
        continue;
      }
      buffered_signatures_.push_back(std::move(sig));
    }

    const int rows = static_cast<int>(buffered_signatures_.size());
    sig_list_->setRowCount(rows);

    for (const auto& sig : buffered_signatures_) {
      auto* tmp0 = new QTableWidgetItem(sig.GetKeyID());
      sig_list_->setItem(sig_row, 0, tmp0);

      if (sig.GetStatus().code == GFErrorCode::kNO_PUBLIC_KEY) {
        auto* tmp2 = new QTableWidgetItem("<Unknown>");
        sig_list_->setItem(sig_row, 1, tmp2);

        auto* tmp3 = new QTableWidgetItem("<Unknown>");
        sig_list_->setItem(sig_row, 2, tmp3);
      } else {
        auto* tmp2 = new QTableWidgetItem(sig.GetName());
        sig_list_->setItem(sig_row, 1, tmp2);

        auto* tmp3 = new QTableWidgetItem(sig.GetEmail());
        sig_list_->setItem(sig_row, 2, tmp3);
      }
      auto* tmp4 = new QTableWidgetItem(ShortDateTimeText(sig.GetCreateTime()));
      sig_list_->setItem(sig_row, 3, tmp4);

      const auto expires = Shell::ExpiryOrNull(sig.GetExpireTime());
      auto* tmp5 = new QTableWidgetItem(
          expires.isNull() ? tr("Never Expires") : ShortDateTimeText(expires));
      tmp5->setTextAlignment(Qt::AlignCenter);
      sig_list_->setItem(sig_row, 4, tmp5);

      sig_row++;
    }

    break;
  }
}

void KeyPairUIDTab::slot_add_uid() {
  // The dialog reports its own success/failure over the key-details window; no
  // result wiring is needed here.
  auto* key_new_uid_dialog =
      new KeyNewUIDDialog(current_gpg_context_channel_, m_key_, this);
  key_new_uid_dialog->show();
}

void KeyPairUIDTab::slot_del_uid() {
  const auto& target_uid = get_selected_uid();

  auto keynames = QString();

  keynames.append(target_uid.GetUID().toHtmlEscaped());
  keynames.append("<br/>");

  // GpgFrontend policy, not an OpenPGP rule: a version 4 key keeps its usage,
  // expiry and preferences in its UID self-signatures, so without any UID it
  // could no longer be used here. The engine refuses it as well.
  // The repository knows the version under both engines; the key's own
  // getter answers only for rPGP and read 0 under GnuPG, which let the last
  // UID of a v4 key go.
  const auto key_version =
      GpgKeyRepository::GetInstance(current_gpg_context_channel_)
          .GetKeyVersion(m_key_->Fingerprint());
  if (buffered_uids_.size() <= 1 && key_version > 0 && key_version < 6) {
    QMessageBox::information(
        this, tr("Invalid Operation"),
        tr("This is the only UID of a version 4 key. OpenPGP allows a key "
           "without UIDs, but a version 4 key keeps its usage, expiry and "
           "preferences in its UID self-signatures, so GpgFrontend could no "
           "longer use this key to sign or encrypt. Add another UID first if "
           "you want to replace this one."));
    return;
  }

  if (target_uid.GetUID() == buffered_uids_.front().GetUID()) {
    QMessageBox::information(this, tr("Invalid Operation"),
                             tr("Cannot delete the Primary UID."));
    return;
  }

  int ret = QMessageBox::warning(
      this, tr("Deleting UIDs"),
      "<b>" +
          QString(
              tr("Are you sure that you want to delete the following UID?")) +
          "</b><br/><br/>" + target_uid.GetUID().toHtmlEscaped() + +"<br/>" +
          tr("The action can not be undone."),
      QMessageBox::No | QMessageBox::Yes, QMessageBox::No);

  if (ret == QMessageBox::Yes) {
    const auto uid = target_uid.GetUID();
    auto f = [this, uid](const OperaWaitingHd& hd) {
      UserIdOperation::GetInstance(current_gpg_context_channel_)
          .DeleteUID(
              m_key_, uid,
              [this, alive = QPointer<QObject>(this), hd, uid](
                  GFError err, const DataObjectPtr&) {
                hd();
                // The wait is over either way; the dialog may not be.
                if (alive.isNull()) return;
                if (err.Canceled()) return;
                if (!err.Ok()) {
                  QMessageBox::critical(
                      this, tr("Operation Failed"),
                      tr("An error occurred during the delete %1 "
                         "operation.")
                              .arg(uid.toHtmlEscaped()) +
                          "\n\n" + DescribeGFError(err).second);
                  return;
                }
                QMessageBox::information(this, tr("Successful Operation"),
                                         tr("Successfully deleted the UID."));
                emit SignalUpdateUIDInfo();
              });
    };
    GpgOperaHelper::WaitForOpera(this, tr("Deleting UID"), f);
  }
}

void KeyPairUIDTab::slot_set_primary_uid() {
  const auto& target_uid = get_selected_uid();

  if (target_uid.GetUID() == buffered_uids_.front().GetUID()) {
    return;
  }
  if (target_uid.GetRevoked() || target_uid.GetInvalid()) return;

  QString keynames;

  keynames.append(target_uid.GetUID().toHtmlEscaped());
  keynames.append("<br/>");

  int ret = QMessageBox::warning(
      this, tr("Set Primary UID"),
      "<b>" + tr("Are you sure that you want to set the Primary UID to?") +
          "</b><br/><br/>" + keynames + +"<br/>" +
          tr("The action can not be undone."),
      QMessageBox::No | QMessageBox::Yes, QMessageBox::No);

  if (ret != QMessageBox::Yes) return;

  const auto uid = target_uid.GetUID();
  auto f = [this, uid](const OperaWaitingHd& hd) {
    UserIdOperation::GetInstance(current_gpg_context_channel_)
        .SetPrimaryUID(m_key_, uid,
                       [this, alive = QPointer<QObject>(this), hd](
                           GFError err, const DataObjectPtr&) {
                         hd();
                         // The wait is over either way; the dialog may not be.
                         if (alive.isNull()) return;
                         if (err.Canceled()) return;
                         if (!err.Ok()) {
                           QMessageBox::critical(
                               this, tr("Operation Failed"),
                               tr("An error occurred during the operation.") +
                                   "\n\n" + DescribeGFError(err).second);
                           return;
                         }
                         emit SignalUpdateUIDInfo();
                       });
  };
  GpgOperaHelper::WaitForOpera(this, tr("Setting Primary UID"), f);
}

auto KeyPairUIDTab::get_sign_selected() -> SignIdArgsList {
  auto signatures = SignIdArgsList{};
  if (uid_list_->selectedItems().isEmpty()) return signatures;

  // The signature's own GetUID() names the signer; revoking needs the user
  // ID on this key that the signature certifies.
  const auto target_uid = get_selected_uid().GetUID();
  for (int i = 0; i < sig_list_->rowCount() && i < buffered_signatures_.size();
       i++) {
    if (sig_list_->item(i, 0)->isSelected()) {
      signatures.push_back({buffered_signatures_[i].GetKeyID(), target_uid});
    }
  }
  return signatures;
}

void KeyPairUIDTab::create_uid_popup_menu() {
  uid_popup_menu_ = new QMenu(this);

  set_primary_uid_act_ = new QAction(tr("Set As Primary"), this);
  connect(set_primary_uid_act_, &QAction::triggered, this,
          &KeyPairUIDTab::slot_set_primary_uid);
  sign_uid_act_ = new QAction(tr("Certify User ID..."), this);
  connect(sign_uid_act_, &QAction::triggered, this,
          &KeyPairUIDTab::slot_add_sign_single);
  rev_uid_act_ = new QAction(tr("Revoke UID"), this);
  connect(rev_uid_act_, &QAction::triggered, this,
          &KeyPairUIDTab::slot_rev_uid);
  del_uid_act_ = new QAction(tr("Delete UID"), this);
  connect(del_uid_act_, &QAction::triggered, this,
          &KeyPairUIDTab::slot_del_uid);

  if (m_key_->IsHasMasterKey()) {
    uid_popup_menu_->addAction(set_primary_uid_act_);
    uid_popup_menu_->addAction(rev_uid_act_);
    uid_popup_menu_->addAction(del_uid_act_);
  }

  // Only offer "Sign UID" when the active engine actually implements key
  // signing; otherwise the operation would abort deeper down. The signature
  // list is hidden for the same reason (see the constructor).
  if (IsOpSupported<SignKeyOpTag>(current_gpg_context_channel_)) {
    uid_popup_menu_->addAction(sign_uid_act_);
  }
}

void KeyPairUIDTab::contextMenuEvent(QContextMenuEvent* event) {
  // Pick the menu by the table under the cursor, not by which table happens
  // to hold a selection: a selected signature used to suppress the UID menu,
  // and the signature menu was never shown at all.
  auto* child = childAt(event->pos());
  const auto in = [child](QWidget* table) {
    return child != nullptr && (child == table || table->isAncestorOf(child));
  };

  if (in(sig_list_)) {
    if (!sig_list_->selectedItems().isEmpty() && !sign_popup_menu_->isEmpty()) {
      sign_popup_menu_->exec(event->globalPos());
    }
    return;
  }

  if (!in(uid_list_) || uid_popup_menu_->isEmpty()) return;
  if (uid_list_->selectedItems().isEmpty()) return;

  const auto& uid = get_selected_uid();
  const auto is_primary_uid = uid.GetUID() == buffered_uids_.front().GetUID();
  // A revoked or invalid user ID is not made primary or revoked again (rPGP
  // would add a second revocation); it can still be deleted.
  const auto unusable_uid = uid.GetRevoked() || uid.GetInvalid();
  set_primary_uid_act_->setDisabled(is_primary_uid || unusable_uid);
  rev_uid_act_->setDisabled(is_primary_uid || unusable_uid);
  del_uid_act_->setDisabled(is_primary_uid);
  // gpg refuses to certify a revoked or invalid user ID.
  sign_uid_act_->setDisabled(uid.GetRevoked() || uid.GetInvalid());

  uid_popup_menu_->exec(event->globalPos());
}

void KeyPairUIDTab::slot_add_sign_single() {
  const auto& target_uid = get_selected_uid();

  auto* key_sign_dialog = new KeyUIDSignDialog(
      current_gpg_context_channel_, m_key_, target_uid.GetUID(), this);
  key_sign_dialog->show();
}

void KeyPairUIDTab::create_sign_popup_menu() {
  sign_popup_menu_ = new QMenu(this);

  // Not every engine can revoke a certification; without it there is no menu.
  if (!IsOpSupported<RevKeySignatureOpTag>(current_gpg_context_channel_)) {
    return;
  }

  auto* del_sign_act = new QAction(tr("Revoke Certification..."), this);
  connect(del_sign_act, &QAction::triggered, this,
          &KeyPairUIDTab::slot_del_sign);

  sign_popup_menu_->addAction(del_sign_act);
}

void KeyPairUIDTab::slot_del_sign() {
  auto selected_signs = get_sign_selected();
  if (selected_signs.empty()) {
    QMessageBox::information(
        this, tr("Invalid Operation"),
        tr("Please select a certification before doing this operation."));
    return;
  }

  // Revoking makes a new signature, so every signer's private key is needed.
  auto& key_getter =
      GpgKeyRepository::GetInstance(current_gpg_context_channel_);
  for (const auto& sign : selected_signs) {
    auto signer = key_getter.GetKey(sign.first);
    if (!signer.IsGood() || !signer.IsPrivateKey()) {
      QMessageBox::critical(
          this, tr("Invalid Operation"),
          tr("To revoke the certification made by %1, you need its private key "
             "in the local database.")
              .arg(sign.first));
      return;
    }
  }

  QString keynames;
  for (const auto& sign : selected_signs) {
    keynames.append(sign.first.toHtmlEscaped());
    keynames.append("<br/>");
  }

  int ret =
      QMessageBox::warning(this, tr("Revoke Certification"),
                           "<b>" +
                               tr("Are you sure that you want to revoke "
                                  "the following certification?") +
                               "</b><br/><br/>" + keynames + +"<br/>" +
                               tr("The action can not be undone."),
                           QMessageBox::No | QMessageBox::Yes, QMessageBox::No);

  if (ret != QMessageBox::Yes) return;

  auto f = [this, selected_signs](const OperaWaitingHd& hd) {
    KeyManagementOperation::GetInstance(current_gpg_context_channel_)
        .RevKeySignature(m_key_, selected_signs,
                         [this, alive = QPointer<QObject>(this), hd](
                             GFError err, const DataObjectPtr&) {
                           hd();
                           // The wait is over either way; the dialog may not
                           // be.
                           if (alive.isNull()) return;
                           if (err.Canceled()) return;
                           if (!err.Ok()) {
                             QMessageBox::critical(
                                 this, tr("Operation Failed"),
                                 tr("An error occurred during the "
                                    "operation.") +
                                     "\n\n" + DescribeGFError(err).second);
                             return;
                           }
                           QMessageBox::information(
                               this, tr("Successful Operation"),
                               tr("The certification has been revoked."));
                           emit SignalUpdateUIDInfo();
                         });
  };
  GpgOperaHelper::WaitForOpera(this, tr("Revoking Certification"), f);
}

void KeyPairUIDTab::slot_refresh_key() {
  // refresh the key
  auto refreshed_key =
      GpgKeyRepository::GetInstance(current_gpg_context_channel_)
          .GetKeyPtr(m_key_->ID());
  // The key may have been deleted while its details are open; keep showing
  // the last state rather than dereferencing nothing.
  if (refreshed_key == nullptr || !refreshed_key->IsGood()) return;

  std::swap(this->m_key_, refreshed_key);

  // Refreshes the signature list too.
  this->slot_refresh_uid_list();
}

void KeyPairUIDTab::slot_rev_uid() {
  const auto& target_uid = get_selected_uid();

  if (target_uid.GetUID() == buffered_uids_.front().GetUID()) {
    QMessageBox::information(this, tr("Invalid Operation"),
                             tr("Cannot revoke the Primary UID."));
    return;
  }
  if (target_uid.GetRevoked() || target_uid.GetInvalid()) return;

  QString message = tr("<h3>Revoke UID Confirmation</h3><br />"
                       "<b>UID:</b> %1<br /><br />"
                       "Revoking a UID will make it permanently unusable. "
                       "This action is <b>irreversible</b>.<br />"
                       "Are you sure you want to revoke this UID?")
                        .arg(target_uid.GetUID().toHtmlEscaped());

  int ret = QMessageBox::warning(this, tr("Revoke UID"), message,
                                 QMessageBox::Cancel | QMessageBox::Yes,
                                 QMessageBox::Cancel);

  if (ret != QMessageBox::Yes) return;

  auto* revocation_options_dialog =
      new RevocationOptionsDialog(Shell::RevocationTarget::kUserId, this);

  connect(revocation_options_dialog,
          &RevocationOptionsDialog::SignalRevokeOptionAccepted, this,
          [key = m_key_, channel = current_gpg_context_channel_, this,
           uid = target_uid.GetUID()](int code, const QString& text) {
            auto f = [this, key, channel, uid, code,
                      text](const OperaWaitingHd& hd) {
              UserIdOperation::GetInstance(channel).RevokeUID(
                  key, uid, code, text,
                  [this, alive = QPointer<QObject>(this), hd](
                      GFError err, const DataObjectPtr&) {
                    hd();
                    // The wait is over either way; the dialog may not be.
                    if (alive.isNull()) return;
                    if (err.Canceled()) return;
                    if (!err.Ok()) {
                      QMessageBox::critical(
                          this, tr("Revocation Failed"),
                          tr("Failed to revoke the UID. Please try again.") +
                              "\n\n" + DescribeGFError(err).second);
                      return;
                    }
                    QMessageBox::information(
                        this, tr("Revocation Successful"),
                        tr("The UID has been successfully revoked."));
                    emit SignalUpdateUIDInfo();
                  });
            };
            GpgOperaHelper::WaitForOpera(this, tr("Revoking UID"), f);
          });

  revocation_options_dialog->show();
}

auto KeyPairUIDTab::get_selected_uid() -> const GpgUID& {
  int row = 0;

  for (int i = 0; i < uid_list_->rowCount(); i++) {
    if (uid_list_->item(row, 0)->isSelected()) break;
    row++;
  }

  return buffered_uids_[row];
}
}  // namespace GpgFrontend::UI
