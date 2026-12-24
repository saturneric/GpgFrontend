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

#include "KeyManagementOperation.h"

#include <optional>

#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/function/openpgp/helper/Async.h"
#include "core/function/openpgp/traits/KeyManagementTraits.h"
#include "core/model/DataObject.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

namespace {

/**
 * @brief Whether @p reason_code is one a key or subkey revocation can give
 * (RFC 9580 §5.2.3.31): none, compromised, superseded or retired.
 *
 * One rule for every engine. rPGP turned any other code into "no reason"
 * without a word, and gpg asked for the reason again on every invalid answer,
 * which it then got again.
 */
auto IsKeyRevocationReason(int reason_code) -> bool {
  if (reason_code >= 0 && reason_code <= 3) return true;
  LOG_W() << "illegal reason code for a key revocation:" << reason_code;
  return false;
}

/**
 * @brief @p result, once the key cache of @p channel is marked stale: for the
 * synchronous calls that change keys (see MarkingKeysStale()).
 */
template <typename T>
auto KeysChanged(int channel, T result) -> T {
  GpgKeyRepository::GetInstance(channel).MarkStale();
  return result;
}

}  // namespace

KeyManagementOperation::KeyManagementOperation(int channel)
    : SingletonFunctionObject<KeyManagementOperation>(channel) {}

auto KeyManagementOperation::DeleteKeys(const GpgAbstractKeyPtrList& keys)
    -> bool {
  // Key groups belong to the repository, not to an engine: they are removed
  // here whatever the engine, and only the rest goes on to it.
  GpgAbstractKeyPtrList engine_keys;
  for (const auto& key : keys) {
    if (key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP) {
      KeyGroupRepository::GetInstance(GetChannel()).Remove(key->ID());
      continue;
    }
    engine_keys.append(key);
  }
  if (engine_keys.isEmpty()) return true;
  const auto deleted = RunRegisteredForward<DeleteKeysOpTag>(ctx_, engine_keys);
  // Also after a partial failure: the keys that did go are gone. Neither
  // engine refreshed the cache, and the deleted keys were still listed to
  // anyone who was not a window.
  auto& repository = AbstractKeyRepository::GetInstance(GetChannel());
  repository.FlushCache();

  // The user's note goes with the key, unless the key is still here.
  QStringList gone;
  for (const auto& key : engine_keys) {
    if (repository.GetKey(key->ID()) == nullptr) gone << key->Fingerprint();
  }
  KeyNoteRepository::GetInstance(GetChannel()).RemoveNotes(gone);
  return deleted;
}

auto KeyManagementOperation::SetExpire(const GpgKeyPtr& key,
                                       const SubkeyId& skey_fpr,
                                       const std::optional<QDateTime>& expires)
    -> GFError {
  // An expiry is set ahead. GnuPG refused one that has passed, while rPGP
  // set it, and the key was expired from that moment on.
  if (expires.has_value() &&
      expires->toSecsSinceEpoch() <=
          QDateTime::currentDateTimeUtc().toSecsSinceEpoch()) {
    LOG_W() << "refusing an expiry date that is not in the future:"
            << expires.value();
    return GFError::Application(GFErrorCode::kINVALID_VALUE);
  }
  return KeysChanged(GetChannel(), RunRegisteredForward<SetExpireOpTag>(
                                       ctx_, key, skey_fpr, expires));
}

auto KeyManagementOperation::GenerateRevokeCert(const GpgKeyPtr& key,
                                                const QString& output_path,
                                                int reason_code,
                                                const QString& reason_text)
    -> bool {
  if (!IsKeyRevocationReason(reason_code)) return false;
  return RunRegisteredForward<GenerateRevCertOpTag>(ctx_, key, output_path,
                                                    reason_code, reason_text);
}

void KeyManagementOperation::ModifyPassword(const GpgKeyPtr& key,
                                            const GFOperationCallback& cb) {
  RunKeyChangingAsync<ModifyKeyPassphraseOpTag>(ctx_, cb, OpGuard{}, key);
}

void KeyManagementOperation::ModifySubkeyPassword(
    const GpgKeyPtr& key, const SubkeyId& skey_fpr,
    const GFOperationCallback& cb) {
  RunKeyChangingAsync<ModifySubkeyPassphraseOpTag>(ctx_, cb, OpGuard{}, key,
                                                   skey_fpr);
}

auto KeyManagementOperation::ModifyPasswordSync(const GpgKeyPtr& key)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunKeyChangingSync<ModifyKeyPassphraseOpTag>(ctx_, OpGuard{}, key);
}

auto KeyManagementOperation::ModifySubkeyPasswordSync(const GpgKeyPtr& key,
                                                      const SubkeyId& skey_fpr)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunKeyChangingSync<ModifySubkeyPassphraseOpTag>(ctx_, OpGuard{}, key,
                                                         skey_fpr);
}

auto KeyManagementOperation::DeleteKey(const GpgAbstractKeyPtr& key) -> bool {
  return DeleteKeys({key});
}

auto KeyManagementOperation::AddADSKSync(const GpgKeyPtr& key,
                                         const GpgSubKey& adsk)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunKeyChangingSync<AddADSKOpTag>(ctx_, OpGuard{}, key, adsk);
}

void KeyManagementOperation::SignKey(const GpgKeyPtr& key,
                                     const GpgAbstractKeyPtrList& keys,
                                     const QString& uid,
                                     const std::optional<QDateTime>& expires,
                                     const GFOperationCallback& cb) {
  RunKeyChangingAsync<SignKeyOpTag>(ctx_, cb, OpGuard{}, key, keys, uid,
                                    expires);
}

auto KeyManagementOperation::SignKeySync(
    const GpgKeyPtr& key, const GpgAbstractKeyPtrList& keys, const QString& uid,
    const std::optional<QDateTime>& expires)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunKeyChangingSync<SignKeyOpTag>(ctx_, OpGuard{}, key, keys, uid,
                                          expires);
}

auto KeyManagementOperation::ListCertifications(const GpgKeyPtr& key)
    -> KeyCertifications {
  return RunRegisteredForward<ListCertificationsOpTag>(ctx_, key);
}

void KeyManagementOperation::RevKeySignature(const GpgKeyPtr& key,
                                             const SignIdArgsList& signature_id,
                                             const GFOperationCallback& cb) {
  RunKeyChangingAsync<RevKeySignatureOpTag>(ctx_, cb, OpGuard{}, key,
                                            signature_id);
}

auto KeyManagementOperation::RevKeySignatureSync(
    const GpgKeyPtr& key, const SignIdArgsList& signature_id)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunKeyChangingSync<RevKeySignatureOpTag>(ctx_, OpGuard{}, key,
                                                  signature_id);
}

auto KeyManagementOperation::SetOwnerTrustLevel(const GpgAbstractKeyPtr& key,
                                                int trust_level) -> bool {
  return KeysChanged(
      GetChannel(),
      RunRegisteredForward<SetOwnerTrustLevelOpTag>(ctx_, key, trust_level));
}

auto KeyManagementOperation::DeleteSubkeySync(const GpgKeyPtr& key,
                                              int skey_idx) -> GFError {
  return KeysChanged(GetChannel(), RunRegisteredForward<DeleteSubKeyOpTag>(
                                       ctx_, key, skey_idx));
}

auto KeyManagementOperation::RevokeSubkeySync(const GpgKeyPtr& key,
                                              int skey_idx, int reason_code,
                                              const QString& reason_text)
    -> GFError {
  if (!IsKeyRevocationReason(reason_code)) {
    return GFError::Application(GFErrorCode::kINVALID_VALUE);
  }
  return KeysChanged(GetChannel(),
                     RunRegisteredForward<RevokeSubKeyOpTag>(
                         ctx_, key, skey_idx, reason_code, reason_text));
}

auto KeyManagementOperation::DeleteSubkey(const GpgKeyPtr& key, int skey_idx)
    -> bool {
  return DeleteSubkeySync(key, skey_idx).Ok();
}

auto KeyManagementOperation::RevokeSubkey(const GpgKeyPtr& key, int skey_idx,
                                          int reason_code,
                                          const QString& reason_text) -> bool {
  return RevokeSubkeySync(key, skey_idx, reason_code, reason_text).Ok();
}
}  // namespace GpgFrontend
