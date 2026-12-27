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

#include <functional>
#include <optional>

#include "core/function/openpgp/PassphraseService.h"
#include "core/model/GFBuffer.h"

namespace GpgFrontend {

using PasswordFetcher = std::function<GFBuffer(const PassphraseState&)>;

/**
 * @brief Register a custom password fetcher for a specific channel.
 *
 * When set, the RPGP engine's FetchPasswordCallback will call this fetcher
 * directly for the given channel, bypassing the UI-based PassphraseService.
 * Pass an empty function to clear and restore the default UI behaviour.
 * It is never asked for the PIN of a smart card: a wrong one costs the user
 * one of the card's few tries.
 *
 * @param channel the channel to register the fetcher for
 * @param fetcher callback that returns a passphrase given a PassphraseState
 */
GF_CORE_EXPORT void SetChannelPasswordFetcher(int channel,
                                              PasswordFetcher fetcher);

/**
 * @brief Drop every passphrase cached by the RPGP engine, for every channel and
 * key.
 *
 * Needed when the keyring underneath the cache is replaced wholesale: an entry
 * cached for a fingerprint would otherwise keep serving a passphrase that no
 * longer unlocks the key now carrying that fingerprint.
 */
GF_CORE_EXPORT void ClearRpgpPasswordCache();

/**
 * @brief The passphrase cache scope of the rPGP key database at @p db_path:
 * "rpgp:<physical location>", or empty when the location cannot be resolved.
 *
 * Resolved while the folder is still there.
 */
GF_CORE_EXPORT auto RpgpPasswordCacheScope(const QString& db_path)
    -> QByteArray;

/**
 * @brief Drop every passphrase the rPGP engine cached for @p scope (from
 * RpgpPasswordCacheScope()): its key database was deleted.
 */
GF_CORE_EXPORT void ForgetRpgpPasswordCacheScope(const QByteArray& scope);

/**
 * @brief Answers the RPGP engine's request for a new symmetric password on the
 * calling thread from a passphrase given up front, for as long as it lives.
 *
 * The engine asks for the password synchronously on the thread that called
 * into it, so holding this around one symmetric encryption or decryption call
 * hands it the passphrase without a prompt (the engine asks for a message's
 * password as for a new one). Only a request for a new password with no key
 * behind it is answered: the passphrase never unlocks a key. It is consulted
 * before the channel's PasswordFetcher and the interactive prompt.
 *
 * The passphrase is referenced, not copied; it must outlive the scope.
 */
class GF_CORE_EXPORT ScopedSymmetricPassphrase {
 public:
  explicit ScopedSymmetricPassphrase(const GFBuffer& passphrase);
  ~ScopedSymmetricPassphrase();

  ScopedSymmetricPassphrase(const ScopedSymmetricPassphrase&) = delete;
  auto operator=(const ScopedSymmetricPassphrase&)
      -> ScopedSymmetricPassphrase& = delete;

 private:
  const GFBuffer* previous_;
};

/// What a ScopedPassphraseSource answers a request with: the passphrase, or
/// nothing, and the request then fails without asking anyone: as declined,
/// which ends the operation, or, for an empty passphrase, as having none for
/// this key, so a decryption goes on to another of its keys.
using PassphraseSource =
    std::function<std::optional<GFBuffer>(const PassphraseState&)>;

/**
 * @brief Answers every passphrase request the RPGP engine makes on the calling
 * thread from @p source, for as long as it lives, and never prompts.
 *
 * For an operation run on behalf of another application, where nobody is in
 * front of GpgFrontend to answer a prompt: what the source cannot answer fails
 * at once, as cancelled or as unavailable (see PassphraseSource), and the
 * source has seen which key it was for.
 * The PIN of a smart card is not asked of the source, which only knows
 * passphrases: the card counts as having none.
 * Consulted after ScopedSymmetricPassphrase and before the channel's
 * PasswordFetcher. Scopes nest; the innermost answers.
 */
class GF_CORE_EXPORT ScopedPassphraseSource {
 public:
  explicit ScopedPassphraseSource(PassphraseSource source);
  ~ScopedPassphraseSource();

  ScopedPassphraseSource(const ScopedPassphraseSource&) = delete;
  auto operator=(const ScopedPassphraseSource&)
      -> ScopedPassphraseSource& = delete;

 private:
  PassphraseSource source_;
  const PassphraseSource* previous_;
};

}  // namespace GpgFrontend
