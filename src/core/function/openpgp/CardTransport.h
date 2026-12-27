/*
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

#include <memory>

namespace GpgFrontend {

/**
 * @brief How a call to a smart card ended.
 */
enum class CardStatus : std::uint8_t {
  kOK,
  kNO_CARD,  ///< no such card; or, while waiting, nothing changed
  kREMOVED,  ///< the card was taken away
  kBUSY,     ///< another program uses the card
  kFAILED,   ///< the card or its reader does not answer as it should
};

/**
 * @brief A connection to one smart card, for this application alone.
 *
 * Destroying it resets the card, so that no other program finds a PIN still
 * verified.
 */
class GF_CORE_EXPORT CardConnection {
 public:
  CardConnection() = default;
  virtual ~CardConnection() = default;

  CardConnection(const CardConnection&) = delete;
  auto operator=(const CardConnection&) -> CardConnection& = delete;
  CardConnection(CardConnection&&) = delete;
  auto operator=(CardConnection&&) -> CardConnection& = delete;

  /// The longest command the connection carries, or 0 for no known limit.
  [[nodiscard]] virtual auto MaxCommandBytes() const -> quint32 { return 0; }

  /**
   * @brief Send one command and wait for the answer.
   *
   * Both may hold a secret: neither is logged, and a copy of either is wiped.
   *
   * @param command the command's bytes
   * @param command_len how many
   * @param answer where the answer goes, its two status bytes included
   * @param answer_len how much room there is; then how much was used
   */
  virtual auto Transmit(const quint8* command, size_t command_len,
                        quint8* answer, size_t* answer_len) -> CardStatus = 0;
};

/**
 * @brief How this device reaches smart cards: a reader, or a phone's antenna.
 *
 * It carries bytes and knows nothing of OpenPGP. Implementations live in
 * src/plat and register themselves at startup. The rPGP engine calls them from
 * the thread an operation runs on, for one operation at a time.
 */
class GF_CORE_EXPORT CardTransport {
 public:
  CardTransport() = default;
  virtual ~CardTransport() = default;

  CardTransport(const CardTransport&) = delete;
  auto operator=(const CardTransport&) -> CardTransport& = delete;
  CardTransport(CardTransport&&) = delete;
  auto operator=(CardTransport&&) -> CardTransport& = delete;

  /// A short name for logs, e.g. "PC/SC".
  [[nodiscard]] virtual auto Name() const -> QString = 0;

  /**
   * @brief Why no card can be reached at all, in the user's language: the
   * system's smart card service is missing. Empty when it is there.
   */
  [[nodiscard]] virtual auto Problem() -> QString { return {}; }

  /**
   * @brief Connect to the @p index-th card present. Index 0 looks at the
   * readers anew.
   *
   * @param[out] connection the connection, set only with kOK
   * @return kNO_CARD when there are no more than @p index cards
   */
  virtual auto Connect(quint32 index,
                       std::unique_ptr<CardConnection>* connection)
      -> CardStatus = 0;

  /**
   * @brief Wait until the cards present differ from what the last look at the
   * readers found.
   *
   * @return kOK when they do, kNO_CARD when @p timeout_ms passed without
   */
  virtual auto WaitForChange(int timeout_ms) -> CardStatus = 0;
};

/**
 * @brief Let the rPGP engine use smart cards through @p transport, or no
 * longer with a null pointer.
 *
 * Without one, a key on a card counts as one whose secret is not here.
 */
void GF_CORE_EXPORT
RegisterCardTransport(std::unique_ptr<CardTransport> transport);

/// CardTransport::Problem() of the registered transport; empty without one.
auto GF_CORE_EXPORT CardTransportProblem() -> QString;

}  // namespace GpgFrontend
