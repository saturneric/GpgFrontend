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

#include "SettingsNetwork.h"

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/module/ModuleManager.h"
#include "ui/GpgFrontendUIInit.h"
#include "ui/UIModuleManager.h"
#include "ui/thread/ProxyConnectionTestTask.h"
#include "ui_NetworkSettings.h"

GpgFrontend::UI::NetworkTab::NetworkTab(QWidget *parent)
    : QWidget(parent),
      ui_(GpgFrontend::SecureCreateSharedObject<Ui_NetworkSettings>()) {
  ui_->setupUi(this);

  // Ticking or unticking only changes the form: the proxy is applied with
  // the rest of the settings (or by the connection check), so Cancel and
  // revert never leave the session on an unsaved choice.
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
  connect(
      ui_->enableProxyCheckBox, &QCheckBox::checkStateChanged, this,
      [=](Qt::CheckState state) { switch_ui_enabled(state == Qt::Checked); });
#else
  connect(ui_->enableProxyCheckBox, &QCheckBox::stateChanged, this,
          [=](int state) { switch_ui_enabled(state == Qt::Checked); });
#endif

  connect(
      ui_->proxyTypeComboBox, &QComboBox::currentTextChanged, this,
      [=](const QString &current_text) { switch_ui_proxy_type(current_text); });

  connect(ui_->checkProxyConnectionButton, &QPushButton::clicked, this,
          &NetworkTab::slot_test_proxy_connection_result);

  ui_->proxyGroupBox->setTitle(tr("Proxy"));
  ui_->operationsGroupBox->setTitle(tr("Operations"));

  ui_->enableProxyCheckBox->setText(tr("Enable Proxy"));
  ui_->proxyServerPortLabel->setText(tr("Port"));

  ui_->proxyServerAddressLabel->setText(tr("Host Address"));
  ui_->proxyServerPortLabel->setText(tr("Port"));
  ui_->proxyTypeLabel->setText(tr("Proxy Type"));
  ui_->usernameLabel->setText(tr("Username"));
  ui_->passwordLabel->setText(tr("Password"));

  ui_->checkProxyConnectionButton->setText(
      tr("Apply Proxy Settings and Check Proxy Connection"));

  SetSettings();
}

void GpgFrontend::UI::NetworkTab::SetSettings() {
  auto settings = GetSettings();

  auto proxy_host = SettingItems::kProxyHost.Read(settings);
  ui_->proxyServerAddressEdit->setText(proxy_host);
  auto username = SettingItems::kProxyUsername.Read(settings);
  ui_->usernameEdit->setText(username);
  auto password = SettingItems::kProxyPassword.Read(settings);
  ui_->passwordEdit->setText(password);

  auto port = SettingItems::kProxyPort.Read(settings);
  ui_->portSpin->setValue(port);

  ui_->proxyTypeComboBox->setCurrentText("HTTP");

  auto proxy_type = SettingItems::kProxyType.Read(settings);
  ui_->proxyTypeComboBox->setCurrentText(proxy_type);

  auto proxy_enable = SettingItems::kProxyEnable.Read(settings);
  ui_->enableProxyCheckBox->setCheckState(proxy_enable ? Qt::Checked
                                                       : Qt::Unchecked);

  switch_ui_enabled(ui_->enableProxyCheckBox->isChecked());

  // A connection check may have put the unsaved form on the session: a
  // revert puts the stored choice back too.
  restore_stored_proxy();
}

GpgFrontend::UI::NetworkTab::~NetworkTab() { restore_stored_proxy(); }

void GpgFrontend::UI::NetworkTab::restore_stored_proxy() {
  if (!session_proxy_unsaved_) return;
  session_proxy_unsaved_ = false;

  auto settings = GetSettings();
  apply_proxy(ApplicationProxyFromSettings(
      SettingItems::kProxyEnable.Read(settings),
      SettingItems::kProxyType.Read(settings),
      SettingItems::kProxyHost.Read(settings),
      SettingItems::kProxyPort.Read(settings),
      SettingItems::kProxyUsername.Read(settings),
      SettingItems::kProxyPassword.Read(settings)));
}

void GpgFrontend::UI::NetworkTab::ApplySettings() {
  auto settings = GpgFrontend::GetSettings();

  SettingItems::kProxyHost.Write(settings, ui_->proxyServerAddressEdit->text());
  SettingItems::kProxyUsername.Write(settings, ui_->usernameEdit->text());
  SettingItems::kProxyPassword.Write(settings, ui_->passwordEdit->text());
  SettingItems::kProxyPort.Write(settings, ui_->portSpin->value());
  SettingItems::kProxyType.Write(settings,
                                 ui_->proxyTypeComboBox->currentText());
  SettingItems::kProxyEnable.Write(settings,
                                   ui_->enableProxyCheckBox->isChecked());

  apply_proxy_settings();
  session_proxy_unsaved_ = false;
}

void GpgFrontend::UI::NetworkTab::slot_test_proxy_connection_result() {
  apply_proxy_settings();
  session_proxy_unsaved_ = true;

  bool ok;
  auto url = QInputDialog::getText(this, tr("Test Server Url Accessibility"),
                                   tr("Server Url"), QLineEdit::Normal,
                                   "https://", &ok);
  if (ok && !url.isEmpty()) {
    // 800 ms made a timeout the usual answer through any real proxy.
    auto *task = new ProxyConnectionTestTask(url, 10000);
    connect(task,
            &GpgFrontend::UI::ProxyConnectionTestTask::
                SignalProxyConnectionTestDone,
            this, [=](bool reachable) {
              if (reachable) {
                QMessageBox::information(
                    this, tr("Success"),
                    tr("Successfully connect to the target "
                       "server through the proxy server."));
              } else {
                QMessageBox::critical(
                    this, tr("Failed"),
                    tr("Unable to connect to the target server through the "
                       "proxy server. Proxy settings may be invalid."));
              }
            });

    // Waiting Dialog
    auto *waiting_dialog = new QProgressDialog(this);
    waiting_dialog->setAttribute(Qt::WA_DeleteOnClose);
    waiting_dialog->setWindowModality(Qt::WindowModal);
    waiting_dialog->setMaximum(0);
    waiting_dialog->setMinimum(0);
    auto *waiting_dialog_label = new QLabel(
        tr("Test Proxy Server Connection...") + "<br /><br />" +
        tr("Is using your proxy settings to access the url. Note that this "
           "test "
           "operation will apply your proxy settings to the entire software."));
    waiting_dialog_label->setWordWrap(true);
    waiting_dialog->setLabel(waiting_dialog_label);
    waiting_dialog->resize(420, 120);
    // The dialog as context: it may be gone (cancelled) by the time the task
    // ends, and closing it then was a call on a deleted object.
    connect(task, &Thread::Task::SignalTaskEnd, waiting_dialog,
            &QProgressDialog::close);
    connect(waiting_dialog, &QProgressDialog::canceled, waiting_dialog,
            &QProgressDialog::close);

    // Show Waiting Dialog
    waiting_dialog->show();
    waiting_dialog->setFocus();

    // No nested event loop: the modal dialog keeps the settings out of
    // reach, and the answer arrives through the connections above.
    Thread::TaskRunnerGetter::GetInstance()
        .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_Network)
        ->PostTask(task);
  }
}

void GpgFrontend::UI::NetworkTab::apply_proxy_settings() {
  // The form is read as it stands every time: a type remembered from an
  // earlier untick made a re-ticked proxy apply as "no proxy".
  apply_proxy(ApplicationProxyFromSettings(
      ui_->enableProxyCheckBox->isChecked(),
      ui_->proxyTypeComboBox->currentText(),
      ui_->proxyServerAddressEdit->text(), ui_->portSpin->value(),
      ui_->usernameEdit->text(), ui_->passwordEdit->text()));
}

void GpgFrontend::UI::NetworkTab::apply_proxy(
    const std::optional<QNetworkProxy> &proxy) {
  // As at startup: "System Default" is the system configuration, not an
  // application proxy of type DefaultProxy (which means none at all).
  QNetworkProxyFactory::setUseSystemConfiguration(!proxy.has_value());
  if (proxy) QNetworkProxy::setApplicationProxy(*proxy);
}

void GpgFrontend::UI::NetworkTab::switch_ui_enabled(bool enabled) {
  ui_->proxyServerAddressEdit->setDisabled(!enabled);
  ui_->portSpin->setDisabled(!enabled);
  ui_->proxyTypeComboBox->setDisabled(!enabled);
  ui_->usernameEdit->setDisabled(!enabled);
  ui_->passwordEdit->setDisabled(!enabled);
  ui_->checkProxyConnectionButton->setDisabled(!enabled);
  // The type's own rule (no host for "System Default") still holds.
  if (enabled) switch_ui_proxy_type(ui_->proxyTypeComboBox->currentText());
}

void GpgFrontend::UI::NetworkTab::switch_ui_proxy_type(
    const QString &type_text) {
  if (type_text == "HTTP") {
    ui_->proxyServerAddressEdit->setDisabled(false);
    ui_->portSpin->setDisabled(false);
    ui_->usernameEdit->setDisabled(false);
    ui_->passwordEdit->setDisabled(false);
  } else if (type_text == "Socks5") {
    ui_->proxyServerAddressEdit->setDisabled(false);
    ui_->portSpin->setDisabled(false);
    ui_->usernameEdit->setDisabled(false);
    ui_->passwordEdit->setDisabled(false);
  } else {
    ui_->proxyServerAddressEdit->setDisabled(true);
    ui_->portSpin->setDisabled(true);
    ui_->usernameEdit->setDisabled(true);
    ui_->passwordEdit->setDisabled(true);
  }
}
