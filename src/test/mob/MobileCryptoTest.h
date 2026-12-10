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

#include <future>

#include "MobileTest.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGenerationOperation.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "core/model/GpgKeyGenerateInfo.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/MemoryUtils.h"
#include "crypto/OperationQueue.h"
#include "crypto/PassphraseBroker.h"

/**
 * @file MobileCryptoTest.h
 * @brief Answering passphrase prompts and making keys, for the tests that
 * run real operations. The prompts reach the application's PassphraseBroker,
 * on the interface thread, exactly as they would reach the sheet.
 */

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::PassphraseBroker;

inline auto Broker() -> PassphraseBroker* {
  return PassphraseBroker::create(nullptr, nullptr);
}

/// The request the passphrase sheet would show, read on its thread.
inline auto CurrentRequest() -> QVariantMap {
  QVariantMap request;
  RunOnMainThread([&request]() { request = Broker()->Current(); });
  return request;
}

inline auto WaitForRequest(int timeout_ms = 20000) -> QVariantMap {
  QVariantMap request;
  PollUntil(
      [&request]() {
        request = CurrentRequest();
        return !request.isEmpty();
      },
      timeout_ms);
  return request;
}

inline void Answer(const QString& passphrase) {
  RunOnMainThread([&passphrase]() { Broker()->submit(passphrase); });
}

inline void Decline() {
  RunOnMainThread([]() { Broker()->cancel(); });
}

/// The newest record in the application's operation log that @p matches,
/// read on its thread; empty when none does.
inline auto FindRecord(const std::function<bool(const QVariantMap&)>& matches)
    -> QVariantMap {
  QVariantMap found;
  RunOnMainThread([&matches, &found]() {
    auto* log = GpgFrontend::Mobile::OperationQueue::Instance()->Log();
    for (int row = 0; row < log->rowCount(); ++row) {
      const auto id =
          log->data(log->index(row), GpgFrontend::Mobile::OperationLog::kIdRole)
              .toInt();
      const auto record = log->record(id);
      if (matches(record)) {
        found = record;
        return;
      }
    }
  });
  return found;
}

/// The newest record of an operation on the file @p file_id.
inline auto RecordOfFile(int file_id) -> QVariantMap {
  return FindRecord([file_id](const QVariantMap& record) {
    const auto targets = record.value("targets").toList();
    return !targets.isEmpty() &&
           targets.first().toMap().value("fileId").toInt() == file_id;
  });
}

/// A new ed25519 key with a cv25519 subkey to encrypt to; with @p passphrase,
/// protected by it, typed into the broker as a person would.
inline auto GenerateKey(const QString& name, const QString& passphrase) -> QString {
  auto info = SecureCreateSharedObject<KeyGenerateInfo>();
  info->SetName(name);
  // A valid address: key generation refuses a malformed one.
  info->SetEmail(name.toLower().replace(QLatin1Char(' '), QLatin1Char('.')) +
                 "@mobile.example.invalid");
  info->SetAlgo(std::get<1>(KeyGenerateInfo::SearchPrimaryKeyAlgo("ed25519")));
  info->SetNonPassPhrase(passphrase.isEmpty());
  info->SetNonExpired(true);
  info->SetKeyVersion(4);

  // The channel in use, not channel 0: a test before may have switched the
  // key database, retiring channel 0 and freeing it under a lookup there.
  const auto channel = UsableDefaultChannelHandle();
  auto subkey = SecureCreateSharedObject<KeyGenerateInfo>();
  subkey->SetIsSubKey(true);
  subkey->SetAlgo(std::get<1>(
      KeyGenerationOperation::SearchSubKeyAlgo("cv25519", channel)));
  subkey->SetNonPassPhrase(passphrase.isEmpty());
  subkey->SetNonExpired(true);
  auto generating = std::async(std::launch::async, [channel, info, subkey]() {
    return KeyGenerationOperation::GetInstance(channel)
        .GenerateKeyWithSubkeySync(info, subkey);
  });

  // The new key's passphrase, asked as often as the engine asks.
  while (!passphrase.isEmpty() &&
         generating.wait_for(std::chrono::milliseconds(20)) !=
             std::future_status::ready) {
    if (!CurrentRequest().isEmpty()) Answer(passphrase);
  }

  auto [err, data] = generating.get();
  if (!err.Ok() || data == nullptr) return {};
  GpgKeyRepository::GetInstance(channel).FlushKeyCache();
  return ExtractParams<GpgGenerateKeyResult>(data, 0).GetFingerprint();
}

}  // namespace GpgFrontend::Test::Mobile
