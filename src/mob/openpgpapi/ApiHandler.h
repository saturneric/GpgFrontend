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

#include <QCoreApplication>
#include <QHash>
#include <QSet>
#include <functional>
#include <mutex>
#include <optional>

#include "core/model/GFBuffer.h"
#include "openpgpapi/ApiApps.h"
#include "plat/common/PlatformOpenPgpApi.h"

/**
 * @file ApiHandler.h
 * @brief What GpgFrontend does for another application's call of the OpenPGP
 * API (PlatformOpenPgpApi.h): the operations mail applications ask for, on
 * the person's keys, with no prompt while it runs. What it needs of the
 * person -- allowing the application, choosing keys, a key's passphrase -- it
 * answers with an interaction, and the caller asks again after it.
 */

namespace GpgFrontend::Mobile {

/**
 * @brief Passphrases given for other applications' calls, by the fingerprint
 * the engine asked with: held a short while for the calls that follow, then
 * wiped. Thread-safe.
 */
class ApiPassphrases {
 public:
  /// How long one is held, in milliseconds.
  static constexpr qint64 kLifeMs = qint64{2} * 60 * 1000;

  /// Hold @p passphrase for @p fpr; @p saved: it came from the passphrase
  /// saved for biometric unlock, not typed.
  void Hold(const QString& fpr, const GFBuffer& passphrase, qint64 now_ms,
            bool saved = false);
  [[nodiscard]] auto Find(const QString& fpr, qint64 now_ms)
      -> std::optional<GFBuffer>;
  /// The one held for @p fpr was wrong: dropped, and the next prompt says so.
  void MarkWrong(const QString& fpr);
  [[nodiscard]] auto WasWrong(const QString& fpr) const -> bool;
  /// Whether the one marked wrong for @p fpr was the saved one; told once.
  auto TakeWrongSaved(const QString& fpr) -> bool;
  void Clear();
  /// Let go of every one held longer than kLifeMs at @p now_ms, so none
  /// stays in memory only because no call came to find it.
  void DropExpired(qint64 now_ms);
  /// How many are held, expired ones not yet dropped included.
  [[nodiscard]] auto Count() const -> int;

 private:
  struct Held {
    GFBuffer passphrase;
    qint64 at = 0;
    bool saved = false;
  };
  void drop_expired(qint64 now_ms);
  mutable std::mutex mutex_;
  QHash<QString, Held> held_;
  QSet<QString> wrong_;
  QSet<QString> wrong_saved_;
};

class OpenPgpApiHandler {
  Q_DECLARE_TR_FUNCTIONS(GpgFrontend::Mobile::OpenPgpApiHandler)

 public:
  struct Config {
    /// The key database channel to work on, asked at each call.
    std::function<int()> channel;
    /// Whether other applications may use GpgFrontend at all.
    std::function<bool()> enabled;
    /// Whether the calling application was allowed.
    std::function<ApiAppStatus(const QString& package, const QString& cert)>
        check_app;
    /// Milliseconds since the epoch.
    std::function<qint64()> now_ms;
    /// After each operation that may have unlocked a key; may be empty.
    std::function<void()> after_operation;
  };

  explicit OpenPgpApiHandler(Config config);

  /// Serve @p call, one at a time, on the calling thread (not the
  /// interface's).
  auto Execute(const OpenPgpApiCall& call) -> OpenPgpApiReply;

  [[nodiscard]] auto Passphrases() -> ApiPassphrases&;

 private:
  Config config_;
  std::mutex running_;
  ApiPassphrases passphrases_;

  struct Context;
  auto get_sign_key_id(Context& ctx) -> OpenPgpApiReply;
  auto get_key_ids(Context& ctx) -> OpenPgpApiReply;
  auto get_key(Context& ctx) -> OpenPgpApiReply;
  auto encrypt(Context& ctx, bool sign) -> OpenPgpApiReply;
  auto sign(Context& ctx, bool detached) -> OpenPgpApiReply;
  auto decrypt_verify(Context& ctx, bool metadata_only) -> OpenPgpApiReply;
  auto autocrypt_status(Context& ctx) -> OpenPgpApiReply;
  auto address_lookup(Context& ctx) -> OpenPgpApiReply;
};

}  // namespace GpgFrontend::Mobile
