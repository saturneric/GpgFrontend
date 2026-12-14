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

#include "MessageCryptoOperation.h"

#include "core/function/openpgp/helper/Async.h"
#include "core/function/openpgp/helper/RecipientGuard.h"
#include "core/function/openpgp/traits/MessageCryptoTraits.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgVerifyResult.h"
#include "core/utils/CommonUtils.h"

namespace GpgFrontend {

namespace {

/// UsableRecipientsGuard() for an encryption, whose data object holds its
/// result and the output.
auto EncryptGuard(int channel, const GpgAbstractKeyPtrList& keys) -> OpGuard {
  return UsableRecipientsGuard(
      channel, keys,
      [](const DataObjectPtr& data_object, const GpgEncryptResult& result) {
        data_object->Swap({result, GFBuffer{}});
      });
}

/// UsableRecipientsGuard() for an encryption that also signs.
auto EncryptSignGuard(int channel, const GpgAbstractKeyPtrList& keys)
    -> OpGuard {
  return UsableRecipientsGuard(
      channel, keys,
      [](const DataObjectPtr& data_object, const GpgEncryptResult& result) {
        data_object->Swap({result, GpgSignResult(GFSignResult{}), GFBuffer{}});
      });
}

/**
 * @brief Refuses verifying a message that carries its signature when there is
 * text outside the signed block.
 *
 * The engines verify the armored block and skip anything around it, and the
 * verdict would then stand next to text nobody signed.
 */
auto SignedTextGuard(const GFBuffer& in_buffer, const GFBuffer& sig_buffer)
    -> OpGuard {
  return [in_buffer, sig_buffer](const DataObjectPtr& data_object) -> GFError {
    if (!sig_buffer.Empty() ||
        !HasTextOutsideSignedArmor(in_buffer.ConvertToQByteArray())) {
      return {};
    }
    LOG_W() << "refusing to verify: the input has text outside its signature";
    data_object->Swap({GpgVerifyResult(GFVerifyResult{}), GFBuffer{}});
    return GFError::Application(GFErrorCode::kBAD_DATA);
  };
}

}  // namespace

MessageCryptoOperation::MessageCryptoOperation(int channel)
    : SingletonFunctionObject<MessageCryptoOperation>(channel) {}

void MessageCryptoOperation::Encrypt(const GpgAbstractKeyPtrList& keys,
                                     const GFBuffer& in_buffer, bool ascii,
                                     const GFOperationCallback& cb) {
  RunGuardedAsync<EncryptOpTag>(ctx_, cb, EncryptGuard(GetChannel(), keys),
                                keys, in_buffer, ascii);
}

auto MessageCryptoOperation::EncryptSync(const GpgAbstractKeyPtrList& keys,
                                         const GFBuffer& in_buffer, bool ascii)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunGuardedSync<EncryptOpTag>(ctx_, EncryptGuard(GetChannel(), keys),
                                      keys, in_buffer, ascii);
}

void MessageCryptoOperation::EncryptSymmetric(const GFBuffer& in_buffer,
                                              bool ascii,
                                              const GFOperationCallback& cb) {
  RunRegisteredAsync<EncryptSymmetricOpTag>(ctx_, cb, in_buffer, ascii);
}

auto MessageCryptoOperation::EncryptSymmetricSync(const GFBuffer& in_buffer,
                                                  bool ascii)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunRegisteredSync<EncryptSymmetricOpTag>(ctx_, in_buffer, ascii);
}

void MessageCryptoOperation::Decrypt(const GFBuffer& in_buffer,
                                     const GFOperationCallback& cb) {
  RunRegisteredAsync<DecryptOpTag>(ctx_, cb, in_buffer);
}

auto MessageCryptoOperation::DecryptSync(const GFBuffer& in_buffer)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunRegisteredSync<DecryptOpTag>(ctx_, in_buffer);
}

auto MessageCryptoOperation::DecryptSymmetricSync(const GFBuffer& in_buffer,
                                                  const GFBuffer& passphrase)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunRegisteredSync<DecryptSymmetricOpTag>(ctx_, in_buffer, passphrase);
}

void MessageCryptoOperation::Verify(const GFBuffer& in_buffer,
                                    const GFBuffer& sig_buffer,
                                    const GFOperationCallback& cb) {
  RunGuardedAsync<VerifyOpTag>(ctx_, cb, SignedTextGuard(in_buffer, sig_buffer),
                               in_buffer, sig_buffer);
}

auto MessageCryptoOperation::VerifySync(const GFBuffer& in_buffer,
                                        const GFBuffer& sig_buffer)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunGuardedSync<VerifyOpTag>(
      ctx_, SignedTextGuard(in_buffer, sig_buffer), in_buffer, sig_buffer);
}

void MessageCryptoOperation::Sign(const GpgAbstractKeyPtrList& signers,
                                  const GFBuffer& in_buffer, GpgSignMode mode,
                                  bool ascii, const GFOperationCallback& cb) {
  RunRegisteredAsync<SignOpTag>(ctx_, cb, signers, in_buffer, mode, ascii);
}

auto MessageCryptoOperation::SignSync(const GpgAbstractKeyPtrList& signers,
                                      const GFBuffer& in_buffer,
                                      GpgSignMode mode, bool ascii)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunRegisteredSync<SignOpTag>(ctx_, signers, in_buffer, mode, ascii);
}

void MessageCryptoOperation::DecryptVerify(const GFBuffer& in_buffer,
                                           const GFOperationCallback& cb) {
  RunRegisteredAsync<DecryptVerifyOpTag>(ctx_, cb, in_buffer);
}

auto MessageCryptoOperation::DecryptVerifySync(const GFBuffer& in_buffer)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunRegisteredSync<DecryptVerifyOpTag>(ctx_, in_buffer);
}

void MessageCryptoOperation::EncryptSign(const GpgAbstractKeyPtrList& keys,
                                         const GpgAbstractKeyPtrList& signers,
                                         const GFBuffer& in_buffer, bool ascii,
                                         const GFOperationCallback& cb) {
  RunGuardedAsync<EncryptSignOpTag>(ctx_, cb,
                                    EncryptSignGuard(GetChannel(), keys), keys,
                                    signers, in_buffer, ascii);
}

auto MessageCryptoOperation::EncryptSignSync(
    const GpgAbstractKeyPtrList& keys, const GpgAbstractKeyPtrList& signers,
    const GFBuffer& in_buffer, bool ascii)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunGuardedSync<EncryptSignOpTag>(ctx_,
                                          EncryptSignGuard(GetChannel(), keys),
                                          keys, signers, in_buffer, ascii);
}

}  // namespace GpgFrontend
