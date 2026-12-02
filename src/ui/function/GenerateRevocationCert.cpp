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

#include "GenerateRevocationCert.h"

#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/model/GpgKey.h"
#include "shell/rules/KeyExportRules.h"
#include "ui/dialog/RevocationOptionsDialog.h"
#include "ui/function/GpgOperaHelper.h"

namespace GpgFrontend::UI {

auto ChosenSavePath(int result, const QStringList& selected) -> QString {
  // exec() answers Accepted or Rejected; anything but Accepted, Cancel
  // included, writes nothing.
  if (result != QDialog::Accepted || selected.isEmpty()) return {};
  return selected.front();
}

GenerateRevocationCert::GenerateRevocationCert(QWidget* parent)
    : QWidget(parent) {}

void GenerateRevocationCert::Exec(int channel, const GpgKeyPtr& key) {
  if (key == nullptr) {
    deleteLater();
    return;
  }

  auto* revocation_options_dialog = new RevocationOptionsDialog(
      Shell::RevocationTarget::kKey, qobject_cast<QWidget*>(parent()));

  // Nothing more happens once the reason is not given.
  connect(revocation_options_dialog, &QDialog::rejected, this,
          &QObject::deleteLater);

  // Queued: the reason is sent before its dialog closes, and the save dialog
  // and the wait below should not run nested inside it.
  connect(
      revocation_options_dialog,
      &RevocationOptionsDialog::SignalRevokeOptionAccepted, this,
      [this, channel, key](int code, const QString& text) {
        auto literal = QString("%1 (*.rev)").arg(tr("Revocation Certificates"));
        auto* parent_widget = qobject_cast<QWidget*>(parent());

        QFileDialog dialog(
            parent_widget, tr("Generate revocation certificate"),
            Shell::RevocationCertFileName(key->Name(), key->Email(), key->ID()),
            literal);
        dialog.setDefaultSuffix(".rev");
        dialog.setAcceptMode(QFileDialog::AcceptSave);

        const auto result = dialog.exec();
        const auto output_file_name =
            ChosenSavePath(result, dialog.selectedFiles());
        if (output_file_name.isEmpty()) {
          deleteLater();
          return;
        }

        // On the GPG runner: under GnuPG this drives gpg --edit-key and used
        // to freeze the window while it ran.
        const QPointer<GenerateRevocationCert> self(this);
        const auto err = GpgOperaHelper::RunOffGuiThread(
            parent_widget, tr("Generate revocation certificate"), channel,
            [=]() -> GFError {
              return KeyManagementOperation::GetInstance(channel)
                             .GenerateRevokeCert(key, output_file_name, code,
                                                 text)
                         ? GFError{}
                         : GFError::Application(GFErrorCode::kGENERAL);
            });
        if (self == nullptr) return;

        if (!err.Ok()) {
          // Cancelling the passphrase prompt ends here too, and used to end
          // in silence, as if the certificate had been written.
          QMessageBox::critical(
              parent_widget, tr("Generate revocation certificate"),
              tr("The revocation certificate could not be generated."));
        }

        deleteLater();
      },
      Qt::QueuedConnection);

  revocation_options_dialog->show();
}

}  // namespace GpgFrontend::UI
