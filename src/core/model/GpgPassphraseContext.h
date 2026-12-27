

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

#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

class GF_CORE_EXPORT GpgPassphraseContext : public QObject {
  Q_OBJECT
 public:
  GpgPassphraseContext(int channel, GpgAbstractKeyPtr key);

  GpgPassphraseContext();

  ~GpgPassphraseContext();

  void SetPassphrase(const GFBuffer& passphrase);

  [[nodiscard]] auto GetChannel() const -> int;

  void SetChannel(int channel);

  [[nodiscard]] auto GetPassphrase() const -> GFBuffer;

  [[nodiscard]] auto GetKey() const -> GpgAbstractKeyPtr;

  [[nodiscard]] auto GetPassphraseInfo() const -> QString;

  void SetPassphraseInfo(const QString& info);

  [[nodiscard]] auto IsPreWasBad() const -> bool;

  void SetPrevWasBad(bool was_bad);

  [[nodiscard]] auto IsAskForNew() const -> bool;

  void SetAskForNew(bool ask_for_new);

  [[nodiscard]] auto ShouldConfirm() const -> bool;

  void SetShouldConfirm(bool should_confirm);

  /**
   * @brief Whether the user explicitly declined to provide a passphrase
   * (Cancel button or closing the dialog), as opposed to a timeout or an
   * empty/failed request. Lets the engine surface GPG_ERR_CANCELED.
   */
  [[nodiscard]] auto IsCancelled() const -> bool;

  void SetCancelled(bool cancelled);

  /**
   * @brief How long the prompt may stay on screen before it aborts itself, in
   * seconds; 0 means it waits indefinitely.
   *
   * PassphraseService stamps this from the user's setting so the dialog's
   * countdown and the requester's deadline are the same number. Two independent
   * timeouts used to disagree, which left a prompt on screen that no longer had
   * anyone waiting on it.
   */
  [[nodiscard]] auto GetTimeoutSeconds() const -> int;

  void SetTimeoutSeconds(int seconds);

  /**
   * @brief Whether a code of a smart card is asked for instead of a
   * passphrase. It is never saved, and a wrong one costs one of the few tries
   * the card gives.
   */
  [[nodiscard]] auto IsCardPin() const -> bool;

  /**
   * @brief Ask for @p code of the card @p serial, which still takes
   * @p tries_left wrong ones (-1 when not known).
   */
  void SetCardPin(const QString& serial, int tries_left,
                  CardCode code = CardCode::kPIN);

  /// Which code of that card is asked for.
  [[nodiscard]] auto GetCardCode() const -> CardCode;

  /// The serial number of the card whose PIN is asked for, as it is shown.
  [[nodiscard]] auto GetCardSerial() const -> QString;

  /// How many wrong PINs that card still takes, or -1 when not known.
  [[nodiscard]] auto GetCardTriesLeft() const -> int;

 private:
  // Initialised here: the object comes from the secure allocator, whose
  // memory is recycled.
  int channel_ = -1;
  QString passphrase_info_;
  GpgAbstractKeyPtr key_;
  GFBuffer passphrase_;
  bool prev_was_bad_ = false;
  bool ask_for_new_ = false;
  bool should_confirm_ = false;
  bool cancelled_ = false;
  int timeout_seconds_ = 0;
  QString card_serial_;
  int card_tries_left_ = -1;
  CardCode card_code_ = CardCode::kPIN;
};

}  // namespace GpgFrontend