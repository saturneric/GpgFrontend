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

namespace GpgFrontend {

/**
 * @brief What the rPGP engine wants the user to do with a smart card.
 */
enum class CardPrompt : std::uint8_t {
  kNONE,        ///< nothing more: take the prompt away
  kINSERT,      ///< no card is there
  kWRONG_CARD,  ///< another card is there than the one needed
  kWORKING,     ///< the card is at work: leave it in place
  kTOUCH,       ///< the card waits for a touch
};

/**
 * @brief Asks the user for a smart card on behalf of an operation, and takes
 * their refusal back to it. The PIN is asked for by PassphraseService.
 *
 * One operation at a time uses a card, so there is one prompt at a time.
 */
class GF_CORE_EXPORT CardPromptService {
 public:
  /**
   * @brief Say that an interface shows the prompts it is sent
   * (CoreSignalStation::SignalCardPrompt). Without one, an operation that
   * finds no card ends at once instead of waiting for one.
   */
  static void SetAnswered(bool answered);

  /**
   * @brief Show @p prompt in place of the one before.
   *
   * @param channel the key database the operation works in
   * @param serial the card needed, as it is shown; empty for any card
   * @return false when nobody sees it
   */
  static auto Show(CardPrompt prompt, int channel, const QString& serial)
      -> bool;

  /// The user gave up: the operation waiting for a card is canceled, and the
  /// rest of the batch it is part of.
  static void Cancel();

  /// Whether the user gave up since the last Reset().
  static auto IsCanceled() -> bool;

  /// An operation begins to use a card: what was canceled before is over.
  static void Reset();

  /**
   * @brief Cancel the wait for a card and show no more prompts, at shutdown.
   * Part of PassphraseService::ClosePrompts().
   */
  static void Close();

  /// Undo Close(). Part of PassphraseService::ReopenPrompts().
  static void Reopen();
};

}  // namespace GpgFrontend

Q_DECLARE_METATYPE(GpgFrontend::CardPrompt)
