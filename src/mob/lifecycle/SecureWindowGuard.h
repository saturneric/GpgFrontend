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

#pragma once

#include <QtQml/qqmlregistration.h>

#include <QObject>
#include <memory>

namespace GpgFrontend {
class SecureWindowScope;
}  // namespace GpgFrontend

namespace GpgFrontend::Mobile {

/**
 * @brief Keeps the application's window out of screenshots and the
 * recent-apps preview while @c active: for a sheet where a secret is typed
 * (a profile package's passphrase), and for the Text page while it is shown
 * and Settings asks for it, as PassphraseBroker does for an engine's prompt
 * and TextCryptoController for decrypted text (SecureWindowScope, counted,
 * so none of them undoes another).
 */
class SecureWindowGuard : public QObject {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(bool active READ Active WRITE SetActive NOTIFY SignalActiveChanged)

 public:
  explicit SecureWindowGuard(QObject* parent = nullptr);
  ~SecureWindowGuard() override;

  [[nodiscard]] auto Active() const -> bool;
  void SetActive(bool active);

 signals:
  void SignalActiveChanged();

 private:
  std::unique_ptr<SecureWindowScope> scope_;
};

}  // namespace GpgFrontend::Mobile
