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

#include "KeyImportExportOperation.h"

#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/helper/Async.h"
#include "core/function/openpgp/traits/KeyImportExportTraits.h"
#include "core/model/GpgImportInformation.h"

namespace GpgFrontend {

KeyImportExportOperation::KeyImportExportOperation(int channel)
    : SingletonFunctionObject<KeyImportExportOperation>(channel),
      ctx_(OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel())) {
}

auto KeyImportExportOperation::ImportKey(const GFBuffer& in_buffer)
    -> QSharedPointer<GpgImportInformation> {
  auto info = RunRegisteredForward<ImportKeyOpTag>(ctx_, in_buffer);
  // The keyring changed under the cache, whichever engine changed it and
  // whoever asked: rPGP refreshed it itself, GnuPG did not, and a caller that
  // was not a window then read the keys as they were before.
  if (info != nullptr) {
    AbstractKeyRepository::GetInstance(GetChannel()).FlushCache();
  }
  return info;
}

auto KeyImportExportOperation::ImportRevCert(const GFBuffer& in_buffer)
    -> QSharedPointer<GpgImportInformation> {
  auto info = RunRegisteredForward<ImportRevCertOpTag>(ctx_, in_buffer);
  // See ImportKey().
  if (info != nullptr) {
    AbstractKeyRepository::GetInstance(GetChannel()).FlushCache();
  }
  return info;
}

auto KeyImportExportOperation::ExportKey(const GpgAbstractKeyPtr& key,
                                         bool secret, bool ascii,
                                         bool shortest) const
    -> std::tuple<GFError, GFBuffer> {
  return ExportKeys(GpgAbstractKeyPtrList{key}, secret, ascii, shortest);
}

auto KeyImportExportOperation::ExportKeys(const GpgAbstractKeyPtrList& keys,
                                          bool secret, bool ascii,
                                          bool shortest) const
    -> std::tuple<GFError, GFBuffer> {
  return RunRegisteredForward<ExportKeysOpTag>(ctx_, keys, secret, ascii,
                                               shortest);
}

void KeyImportExportOperation::ExportKeyAsOpenSSH(
    const GpgAbstractKeyPtr& key, const GFOperationCallback& cb) const {
  RunRegisteredAsync<ExportKeyAsOpenSSHFormatOpTag>(ctx_, cb, key);
}

void KeyImportExportOperation::ExportKeys(const GpgAbstractKeyPtrList& keys,
                                          bool secret, bool ascii,
                                          bool shortest,
                                          const GFOperationCallback& cb) const {
  RunRegisteredAsync<ExportKeysAsyncOpTag>(ctx_, cb, keys, secret, ascii,
                                           shortest);
}

void KeyImportExportOperation::ExportAllKeys(
    const GpgAbstractKeyPtrList& keys, bool secret, bool ascii,
    const GFOperationCallback& cb) const {
  RunRegisteredAsync<ExportAllKeysOpTag>(ctx_, cb, keys, secret, ascii);
}

auto KeyImportExportOperation::ExportSubkeys(const QStringList& subkey_fprs,
                                             bool ascii) const
    -> std::tuple<GFError, GFBuffer> {
  return RunRegisteredForward<ExportSubkeyOpTag>(ctx_, subkey_fprs, ascii);
}
}  // namespace GpgFrontend
