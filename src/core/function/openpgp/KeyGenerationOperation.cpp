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

#include "KeyGenerationOperation.h"

#include <algorithm>

#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/UserIdOperation.h"
#include "core/function/openpgp/helper/Async.h"
#include "core/function/openpgp/traits/KeyGenerationTraits.h"
#include "core/model/DataObject.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "core/model/GpgKeyGenerateInfo.h"
#include "core/typedef/GpgTypedef.h"
#include "core/utils/CommonUtils.h"

namespace GpgFrontend {

namespace {

/**
 * @brief Refuses generating a key whose User ID would not read back as the
 * name, comment and email it is made of: the rule for adding a User ID, and an
 * email that is not an address.
 *
 * @param results how many generation results the operation's data object
 *        holds: one for the primary key, and one more for a subkey
 */
auto UserIdGuard(const QSharedPointer<KeyGenerateInfo>& params, int results)
    -> OpGuard {
  return [params, results](const DataObjectPtr& data_object) -> GFError {
    if (params == nullptr) return {};

    auto err = CheckUserIdComponents(params->GetName(), params->GetComment());
    const auto email = params->GetEmail().trimmed();
    if (err.Ok() && !email.isEmpty() && !IsEmailAddress(email)) {
      LOG_E() << "refusing a UID with a malformed email component";
      err = GFError::Application(GFErrorCode::kINVALID_VALUE);
    }
    if (err.Ok()) return {};

    DataObject refusal;
    for (int i = 0; i < results; ++i) {
      refusal.AppendObject(GpgGenerateKeyResult{});
    }
    data_object->Swap(refusal);
    return err;
  };
}

}  // namespace

KeyGenerationOperation::KeyGenerationOperation(int channel)
    : SingletonFunctionObject<KeyGenerationOperation>(channel) {}

void KeyGenerationOperation::GenerateKey(
    const QSharedPointer<KeyGenerateInfo>& params,
    const GFOperationCallback& cb) {
  RunKeyChangingAsync<GenerateKeyTag>(ctx_, cb, UserIdGuard(params, 1), params);
}

auto KeyGenerationOperation::GenerateKeySync(
    const QSharedPointer<KeyGenerateInfo>& params)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunKeyChangingSync<GenerateKeyTag>(ctx_, UserIdGuard(params, 1),
                                            params);
}

void KeyGenerationOperation::GenerateSubkey(
    const GpgKeyPtr& key, const QSharedPointer<KeyGenerateInfo>& params,
    const GFOperationCallback& cb) {
  RunKeyChangingAsync<GenerateSubKeyTag>(ctx_, cb, OpGuard{}, key, params);
}

auto KeyGenerationOperation::GenerateSubkeySync(
    const GpgKeyPtr& key, const QSharedPointer<KeyGenerateInfo>& params)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunKeyChangingSync<GenerateSubKeyTag>(ctx_, OpGuard{}, key, params);
}

void KeyGenerationOperation::GenerateKeyWithSubkey(
    const QSharedPointer<KeyGenerateInfo>& p_params,
    const QSharedPointer<KeyGenerateInfo>& s_params,
    const GFOperationCallback& cb) {
  RunKeyChangingAsync<GenerateKeyWithSubKeyTag>(
      ctx_, cb, UserIdGuard(p_params, 2), p_params, s_params);
}

auto KeyGenerationOperation::GenerateKeyWithSubkeySync(
    const QSharedPointer<KeyGenerateInfo>& p_params,
    const QSharedPointer<KeyGenerateInfo>& s_params)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunKeyChangingSync<GenerateKeyWithSubKeyTag>(
      ctx_, UserIdGuard(p_params, 2), p_params, s_params);
}

auto KeyGenerationOperation::GetSupportedSubkeyAlgo(int channel,
                                                    const GpgKey& key)
    -> QList<KeyAlgo> {
  auto algos = KeyGenerateInfo::GetSupportedSubkeyAlgo(channel);
  auto& ctx = OpenPGPContext::GetInstance(channel);
  return RunRegisteredForward<FilterKeyAlgoByKeyTag>(ctx, key, algos);
}

auto KeyGenerationOperation::SearchSubKeyAlgo(const QString& algo_id,
                                              int channel, const QString& type)
    -> std::tuple<bool, KeyAlgo> {
  // Held while the engine is asked: a channel retired meanwhile by a key
  // database switch is reclaimed only once the lookup lets go. One already
  // retired offers nothing, as it may be reclaimed under the lookup; one that
  // never was live (a test fixture's, a database that failed to open) is
  // never reclaimed and is read as it is.
  auto why = EngineAccessError::kUNKNOWN;
  const auto lease = TryAcquireEngineLease(channel, &why);
  if (!lease && why == EngineAccessError::kRETIRED) return {false, KeyAlgo{}};

  const auto algos = KeyGenerateInfo::GetSupportedSubkeyAlgo(channel);
  const auto it =
      std::find_if(algos.cbegin(), algos.cend(), [&](const KeyAlgo& algo) {
        return algo.Id() == algo_id && (type.isEmpty() || algo.Type() == type);
      });
  if (it == algos.cend()) return {false, KeyAlgo{}};
  return {true, *it};
}

}  // namespace GpgFrontend
