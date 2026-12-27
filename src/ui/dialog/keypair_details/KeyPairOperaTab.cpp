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

#include "KeyPairOperaTab.h"

#include <utility>

#include "KeySetExpireDateDialog.h"
#include "core/function/GFBufferFactory.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/support/KeyManagementOpSupport.h"
#include "core/model/GpgKey.h"
#include "core/module/ModuleManager.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/typedef/GpgTypedef.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"
#include "core/utils/RustUtils.h"
#include "shell/present/KeyPresentation.h"
#include "ui/UIModuleManager.h"
#include "ui/UISignalStation.h"
#include "ui/function/ExportKey.h"
#include "ui/function/GenerateRevocationCert.h"
#include "ui/function/GpgErrorMessageBox.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/ImportKey.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/SetOwnerTrustLevel.h"
#include "ui/function/UIStyle.h"
#include "ui/lua/LuaPlacements.h"

namespace GpgFrontend::UI {

KeyPairOperaTab::KeyPairOperaTab(int channel, GpgKeyPtr key, QWidget* parent)
    : QWidget(parent),
      current_gpg_context_channel_(channel),
      m_key_(std::move(key)) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return current_gpg_context_channel_; },
      [this](int channel) { current_gpg_context_channel_ = channel; });

  assert(m_key_ != nullptr);

  // Set Menu
  CreateOperaMenu();
  auto* m_vbox = new QVBoxLayout(this);

  auto* opera_key_box = new QGroupBox(tr("General Operations"));
  auto* vbox_p_k = new QVBoxLayout();

  auto* export_h_box_layout = new QHBoxLayout();
  vbox_p_k->addLayout(export_h_box_layout);

  auto* export_public_button = new QPushButton(tr("Export Public Key"));
  // Named for the manual's screenshots, which point at the export buttons.
  export_public_button->setObjectName(u"exportPublicKeyButton"_s);
  export_h_box_layout->addWidget(export_public_button);
  connect(export_public_button, &QPushButton::clicked, this,
          &KeyPairOperaTab::slot_export_public_key);

  const auto engine =
      OpenPGPContext::GetInstance(current_gpg_context_channel_).Engine();
  if (Shell::CanExportSecret(m_key_.get(), engine)) {
    auto* export_private_button = new QPushButton(tr("Export Private Key"));
    export_private_button->setObjectName(u"exportPrivateKeyButton"_s);
    export_private_button->setStyleSheet("text-align:center;");
    export_private_button->setMenu(secret_key_export_opera_menu_);
    export_h_box_layout->addWidget(export_private_button);
  }

  // The changes the key offers here, decided as the phone decides them: an
  // own key with its primary secret, and the engine supporting the change.
  const auto caps = Shell::KeyEditCapabilitiesOf(m_key_.get(), channel);

  if (caps.set_expiration) {
    auto* edit_expires_button =
        new QPushButton(tr("Modify Expiration Datetime (Primary Key)"));
    connect(edit_expires_button, &QPushButton::clicked, this,
            &KeyPairOperaTab::slot_modify_edit_datetime);

    vbox_p_k->addWidget(edit_expires_button);
  }

  if (caps.change_passphrase) {
    auto* edit_password_button = new QPushButton(tr("Modify Password"));
    connect(edit_password_button, &QPushButton::clicked, this,
            &KeyPairOperaTab::slot_modify_password);
    vbox_p_k->addWidget(edit_password_button);
  }

  if (caps.save_revocation) {
    auto* revoke_cert_opera_button =
        new QPushButton(tr("Revoke Certificate Operation"));
    // Named for the manual's screenshots, which point at it.
    revoke_cert_opera_button->setObjectName(u"revokeCertificateButton"_s);
    revoke_cert_opera_button->setStyleSheet("text-align:center;");
    revoke_cert_opera_button->setMenu(rev_cert_opera_menu_);
    vbox_p_k->addWidget(revoke_cert_opera_button);
  }

  auto if_owner_trust_level_supported =
      IsOpSupported<SetOwnerTrustLevelOpTag>(channel);

  opera_key_box->setLayout(vbox_p_k);
  m_vbox->addWidget(opera_key_box);
  // modify owner trust of public key; made only when shown, so it is never
  // left without a parent
  if (!m_key_->IsPrivateKey() && if_owner_trust_level_supported) {
    auto* set_owner_trust_level_button =
        new QPushButton(tr("Set Owner Trust Level"));
    connect(set_owner_trust_level_button, &QPushButton::clicked, this,
            &KeyPairOperaTab::slot_set_owner_trust_level);
    vbox_p_k->addWidget(set_owner_trust_level_button);
  }
  // Module actions for this key, in the anchor scripts name.
  const gf::cmd::KeyRef key_ref{current_gpg_context_channel_, m_key_->ID(),
                                m_key_->Fingerprint(),
                                m_key_->IsPrivateKey()};
  Lua::LuaPlacements::BuildButtons("key.details.actions", vbox_p_k,
                                   [key_ref]() {
                                     Lua::UiContext ctx;
                                     ctx.key = key_ref;
                                     return ctx;
                                   });

  m_vbox->addStretch(0);

  setLayout(m_vbox);


  // set up signal
  connect(this, &KeyPairOperaTab::SignalKeyDatabaseRefresh,
          UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyDatabaseRefresh);

  // The key as it is now: a changed expiry was otherwise prefilled stale the
  // next time, and exports took the old copy.
  connect(UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyDatabaseRefreshDone, this, [this]() {
            auto refreshed =
                GpgKeyRepository::GetInstance(current_gpg_context_channel_)
                    .GetKeyPtr(m_key_->ID());
            // Deleted while open: keep the last state.
            if (refreshed == nullptr || !refreshed->IsGood()) return;
            m_key_ = std::move(refreshed);
          });
}

void KeyPairOperaTab::CreateOperaMenu() {
  secret_key_export_opera_menu_ = new QMenu(this);

  auto* export_full_secret_key =
      new QAction(tr("Export Full Secret Key"), this);
  connect(export_full_secret_key, &QAction::triggered, this,
          &KeyPairOperaTab::slot_export_private_key);
  if (!m_key_->IsPrivateKey()) export_full_secret_key->setDisabled(true);

  secret_key_export_opera_menu_->addAction(export_full_secret_key);

  auto* export_shortest_secret_key =
      new QAction(tr("Export Shortest Secret Key"), this);
  connect(export_shortest_secret_key, &QAction::triggered, this,
          &KeyPairOperaTab::slot_export_short_private_key);
  secret_key_export_opera_menu_->addAction(export_shortest_secret_key);

  rev_cert_opera_menu_ = new QMenu(this);

  auto* rev_cert_gen_action =
      new QAction(tr("Generate Revoke Certificate"), this);
  connect(rev_cert_gen_action, &QAction::triggered, this,
          &KeyPairOperaTab::slot_gen_revoke_cert);

  auto* revoke_cert_import_action =
      new QAction(tr("Import Revoke Certificate"), this);
  connect(revoke_cert_import_action, &QAction::triggered, this,
          &KeyPairOperaTab::slot_import_revoke_cert);

  rev_cert_opera_menu_->addAction(revoke_cert_import_action);
  rev_cert_opera_menu_->addAction(rev_cert_gen_action);
}

// The three export entries here and the ones in the key list are the same
// operation, so they go through the same function object rather than through
// two copies of the confirmation text and the save dialog. It deletes itself
// once its task is done — see the warning on the class.

void KeyPairOperaTab::slot_export_public_key() {
  (new ExportKey(this))->ExecPublic(current_gpg_context_channel_, m_key_);
}

void KeyPairOperaTab::slot_export_short_private_key() {
  (new ExportKey(this))->ExecShortPrivate(current_gpg_context_channel_, m_key_);
}

void KeyPairOperaTab::slot_export_private_key() {
  (new ExportKey(this))->ExecPrivate(current_gpg_context_channel_, m_key_);
}

void KeyPairOperaTab::slot_modify_edit_datetime() {
  auto* dialog =
      new KeySetExpireDateDialog(current_gpg_context_channel_, m_key_, this);
  dialog->show();
}

void KeyPairOperaTab::slot_gen_revoke_cert() {
  auto* function = new GenerateRevocationCert(this);
  function->Exec(current_gpg_context_channel_, m_key_);
}

void KeyPairOperaTab::slot_modify_password() {
  // The window stays open while gpg's pinentry waits, and can be closed; the
  // answer must not land on a deleted tab.
  QPointer<KeyPairOperaTab> self = this;
  KeyManagementOperation::GetInstance(current_gpg_context_channel_)
      .ModifyPassword(m_key_, [self](GFError err, const DataObjectPtr&) {
        if (self.isNull()) return;
        RaiseMessageBox(self, err);
      });
}

void KeyPairOperaTab::slot_set_owner_trust_level() {
  auto* function = new SetOwnerTrustLevel(this);
  function->Exec(current_gpg_context_channel_, m_key_);
  function->deleteLater();
}

void KeyPairOperaTab::slot_import_revoke_cert() {
  // Show a information box with explanation about private key
  int ret = QMessageBox::information(
      this, tr("Import Key Revocation Certificate"),
      "<h3>" +
          tr("You are about to import a %1!")
              .arg(QString("<span style=\"color:%1\">%2</span>")
                       .arg(DangerColor(palette()).name(),
                            tr("REVOCATION CERTIFICATE"))) +
          "</h3>\n" +
          tr("A successful import will result in the key being irreversibly "
             "revoked.") +
          "<br />" + tr("Do you REALLY want to execute this operation?"),
      QMessageBox::Cancel | QMessageBox::Ok, QMessageBox::Cancel);

  // export key, if ok was clicked
  if (ret != QMessageBox::Ok) return;

  auto rev_file_name = QFileDialog::getOpenFileName(
      this, tr("Import Key Revocation Certificate"), {},
      tr("Revocation Certificates") + " (*.rev)");

  if (rev_file_name.isEmpty()) return;

  QFileInfo rev_file_info(rev_file_name);

  if (!rev_file_info.isFile() || !rev_file_info.isReadable()) {
    QMessageBox::critical(
        this, tr("Error"),
        tr("Cannot open this file. Please make sure that this "
           "is a regular file and it's readable."));
    return;
  }

  // max file size is 1 mb
  if (rev_file_info.size() > static_cast<qint64>(1024 * 1024)) {
    QMessageBox::critical(
        this, tr("Error"),
        tr("The target file is too large for a key revocation certificate."));
    return;
  }

  auto [succ, buffer] = ReadFileGFBuffer(rev_file_info.absoluteFilePath());
  if (!succ) {
    QMessageBox::critical(
        this, tr("Error"),
        tr("Cannot open this file. Please make sure that this "
           "is a regular file and it's readable."));
    return;
  }

  // Only a certificate for the key on screen. The import revokes whatever
  // key the certificate names, which the user picked from this key's window
  // and never saw.
  const auto target = RevocationCertificateTarget(buffer);
  const auto fpr = m_key_->Fingerprint().toUpper();
  const auto matches =
      !target.isEmpty() &&
      (target == fpr || (target.size() == 16 && fpr.endsWith(target)));
  if (!matches) {
    QMessageBox::critical(
        this, tr("Error"),
        target.isEmpty()
            ? tr("This file is not a key revocation certificate.")
            : tr("This certificate revokes a different key (%1), not the "
                 "one shown here.")
                  .arg(target));
    return;
  }

  // On the GPG runner, as every other key change here: under GnuPG the import
  // waits on the keyring lock and the trust database.
  const auto channel = current_gpg_context_channel_;
  using Info =
      decltype(KeyImportExportOperation::GetInstance(channel).ImportRevCert(
          buffer));
  auto imported = std::make_shared<Info>();
  // The window can be closed while the wait's loop runs.
  const QPointer<KeyPairOperaTab> self(this);
  GpgOperaHelper::RunOffGuiThread(
      this, QCoreApplication::translate("GpgFrontend::UI", "Importing"),
      channel, [=]() -> GFError {
        *imported =
            KeyImportExportOperation::GetInstance(channel).ImportRevCert(
                buffer);
        return {};
      });
  if (self == nullptr) return;

  const auto& info = *imported;
  if (info == nullptr || (info->new_revocations == 0 && info->imported == 0)) {
    QMessageBox::critical(
        this, tr("Error"),
        tr("The revocation certificate could not be imported, so the key "
           "has not been revoked."));
    return;
  }

  // Only now: this closes the window, and it used to fire before the import
  // and whatever its outcome.
  QMessageBox::information(this, tr("Key Revoked"),
                           tr("The key has been revoked."));
  emit UISignalStation::GetInstance() -> SignalKeyRevoked(m_key_->ID());
  emit UISignalStation::GetInstance() -> SignalKeyDatabaseRefresh();
}

}  // namespace GpgFrontend::UI
