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

// Deliberately not OpenPGPContext.h: asking the user for a passphrase says
// nothing about which engine will use it, and holding a reference to the
// channel's context here forced one into existence just to open a prompt.
#include <functional>
#include <optional>

#include "core/function/basic/GpgFunctionObject.h"
#include "core/typedef/GFTypedef.h"
#include "core/utils/MemoryUtils.h"

namespace GpgFrontend {

class GpgPassphraseContext;

/**
 * @brief Context passed to PassphraseService::RequestPassphrase describing the
 * request.
 */
struct PassphraseState {
  // Additional informational text to display in the passphrase dialog.
  QString info;

  // Fingerprint of the key the passphrase is needed for; empty if no existing
  // key.
  QString fpr;

  // True if this is a retry after a previously incorrect passphrase.
  bool retry = false;

  // True if the user should be prompted to enter a new passphrase rather than
  // unlock an existing key. Must be true when fpr and card_serial are empty.
  bool ask_for_new = false;

  // True if the user should be asked to confirm the passphrase (e.g. when
  // setting a new one).
  bool should_confirm = false;

  // Set when a smart card's PIN is asked for rather than a passphrase: the
  // card's serial number, as it is shown. Such a request goes to the user and
  // nowhere else, as a card blocks its PIN after a few wrong ones.
  QString card_serial;

  // Which of the card's codes that is.
  CardCode card_code = CardCode::kPIN;

  // How many wrong PINs the card still takes, or -1 when not known.
  int card_tries_left = -1;

  // True if the card wants its PIN for every signature: each is agreed to by
  // itself, so its prompt is never shared.
  bool card_pin_each_signature = false;

  ~PassphraseState() {
    // Clear sensitive data
    WipeString(info);
    WipeString(fpr);
    retry = false;
    ask_for_new = false;
    should_confirm = false;
  }
};

/**
 * @brief Outcome of a passphrase request, distinguishing a deliberate user
 * cancellation from other empty results (timeout, no responder).
 */
enum class PassphraseRequestStatus {
  kProvided,   ///< The user submitted a passphrase.
  kCancelled,  ///< The user explicitly cancelled (Cancel / closed the dialog).
  kFailed,     ///< No passphrase obtained for any other reason (e.g. timeout).
};

/**
 * @brief Singleton service that prompts the user for a passphrase.
 *
 * Asks the interface through CoreSignalStation::SignalNeedUserInputPassphrase
 * and waits for SignalUserInputPassphraseReady carrying the same context. Two
 * requests for the same unlock at once share one prompt; so do two for the
 * PIN of one smart card, whichever keys on it they are for. One instance per
 * channel.
 */
class GF_CORE_EXPORT PassphraseService
    : public SingletonFunctionObject<PassphraseService> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  /**
   * @brief Construct the service for the given singleton channel.
   *
   * @param channel singleton channel identifier
   */
  explicit PassphraseService(int channel);

  /**
   * @brief Prompt the user for a passphrase and return the entered value.
   *
   * Blocks until the user answers, the prompt times out, or ClosePrompts()
   * runs. On a task runner it waits on a condition; on the GUI thread it runs
   * a nested event loop so the prompt can be shown. A request that is not for
   * a new passphrase must name the key (fpr) or the smart card, or it is
   * refused at once.
   *
   * @param state request context (key fingerprint, retry flag, confirmation
   * flag, etc.)
   * @param out_status optional; receives why the request ended (provided,
   * cancelled, or failed) so callers can map a cancellation to the right error.
   * @return passphrase entered by the user, or empty on cancellation, timeout
   * or refusal
   */
  auto RequestPassphrase(const PassphraseState& state,
                         PassphraseRequestStatus* out_status = nullptr)
      -> GFBuffer;

  /**
   * @brief Refuse every passphrase request from now on, on every channel.
   *
   * For an interface that is going away: every request being waited on is
   * settled as cancelled at once, which frees the thread waiting for it; every
   * prompt on screen is told to close, which clears what was typed; and a later
   * request is refused before it asks. An answer arriving afterwards is
   * ignored. Without it, an operation waiting for an answer holds its thread
   * for the whole prompt timeout while the core is torn down around it.
   *
   * An operation waiting for a smart card is canceled with them.
   */
  static void ClosePrompts();

  /**
   * @brief Accept passphrase requests again, as the core does when it starts:
   * an application restarted in the same process asks as before.
   */
  static void ReopenPrompts();
};
/**
 * @brief Answer the passphrase request an interface showed.
 *
 * With @p passphrase, or, without one, as an explicit refusal, so the engine
 * reports a cancellation rather than a generic failure. Then the request is
 * settled (CoreSignalStation::SignalUserInputPassphraseReady).
 *
 * @param context the request
 * @param passphrase what was typed; nothing when declined
 */
void GF_CORE_EXPORT
AnswerPassphraseRequest(const QSharedPointer<GpgPassphraseContext>& context,
                        const std::optional<GFBuffer>& passphrase);

/**
 * @brief Forget every passphrase kept for unlocking keys, whichever engine
 * keeps it: the rPGP engine's cache, gpg-agent's on every open GnuPG key
 * database, and what each holder given to SetPassphraseHolder() keeps. The
 * next operation that needs one asks for it again.
 *
 * Blocks while gpg-agent is told; call it where a short wait is acceptable.
 *
 * @return false when a gpg-agent could not be told to forget; the rest is
 * forgotten all the same
 */
auto GF_CORE_EXPORT ForgetCachedPassphrases() -> bool;

/**
 * @brief Have ForgetCachedPassphrases() also call @p forget, under @p name,
 * for passphrases kept outside the engines (an interface's own short-lived
 * holds). An empty @p forget removes the holder.
 */
void GF_CORE_EXPORT SetPassphraseHolder(const QString& name,
                                        std::function<void()> forget);

}  // namespace GpgFrontend
