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

#include "GpgFrontend.h"

#ifdef Q_OS_WINDOWS

#include <windows.h>
//
#include <wincred.h>

#include "core/function/SystemSecretStore.h"
#include "plat/common/PlatformSecretStore.h"

namespace GpgFrontend {

namespace {

/// Credential Manager keys entries by a single target name.
auto TargetName(const QString& account) -> QString {
  return u"%1/%2"_s.arg(QString::fromUtf8(SystemSecretService()), account);
}

auto AsWide(const QString& value) -> const wchar_t* {
  return reinterpret_cast<const wchar_t*>(value.utf16());
}

/**
 * @brief Credential Manager backend. Entries are protected by DPAPI.
 */
class WinSecretStore final : public SystemSecretStore {
 public:
  [[nodiscard]] auto Name() const -> QString override {
    return u"credential manager"_s;
  }

  [[nodiscard]] auto IsAvailable() -> bool override {
    // Always present on Windows, but probe anyway so all backends behave the
    // same and a locked-down policy still reads as unavailable. Kept only
    // while it can be trusted, like every other backend's.
    const auto probe = availability_.Check(*this);
    if (!probe.ok) last_error_ = probe.detail;
    return probe.ok;
  }

  [[nodiscard]] auto LastError() const -> QString override {
    return last_error_;
  }

  auto Read(const QString& account) -> GFBufferOrNone override {
    return ReadDetailed(account).secret;
  }

  /**
   * Only a missing credential is absent. A logon session with no credential
   * store loaded, or any other failure, leaves the entry where it was, and
   * reporting it as absent would put a reset in front of an intact key.
   */
  auto ReadDetailed(const QString& account) -> SecretReadResult override {
    const auto target = TargetName(account);

    PCREDENTIALW credential = nullptr;
    if (CredReadW(AsWide(target), CRED_TYPE_GENERIC, 0, &credential) == FALSE) {
      const auto code = GetLastError();
      last_error_ = Describe(code);
      return {code == ERROR_NOT_FOUND ? SecretReadStatus::kABSENT
                                      : SecretReadStatus::kUNAVAILABLE,
              std::nullopt, last_error_};
    }

    // Straight into a GFBuffer: a QByteArray in between would be one more copy
    // of the secret that nothing wipes.
    GFBuffer secret(reinterpret_cast<const char*>(credential->CredentialBlob),
                    static_cast<size_t>(credential->CredentialBlobSize));

    SecureZeroMemory(credential->CredentialBlob,
                     credential->CredentialBlobSize);
    CredFree(credential);

    last_error_.clear();
    return {SecretReadStatus::kOK, std::move(secret), {}};
  }

  auto Write(const QString& account, const GFBuffer& secret) -> bool override {
    if (secret.Size() > CRED_MAX_CREDENTIAL_BLOB_SIZE) {
      qWarning() << "secret too large for credential manager:" << secret.Size();
      return false;
    }

    const auto target = TargetName(account);

    CREDENTIALW credential = {};
    credential.Type = CRED_TYPE_GENERIC;
    credential.TargetName = const_cast<LPWSTR>(AsWide(target));
    credential.CredentialBlobSize = static_cast<DWORD>(secret.Size());
    credential.CredentialBlob =
        reinterpret_cast<LPBYTE>(const_cast<char*>(secret.Data()));
    credential.Persist = CRED_PERSIST_LOCAL_MACHINE;

    if (CredWriteW(&credential, 0) == FALSE) {
      last_error_ = Describe(GetLastError());
      qWarning() << "credential manager write failed:" << last_error_;
      return false;
    }

    last_error_.clear();
    return true;
  }

  auto Remove(const QString& account) -> bool override {
    const auto target = TargetName(account);

    if (CredDeleteW(AsWide(target), CRED_TYPE_GENERIC, 0) == FALSE) {
      // Nothing to delete is the state the caller wanted.
      const auto code = GetLastError();
      if (code == ERROR_NOT_FOUND) {
        last_error_.clear();
        return true;
      }
      last_error_ = Describe(code);
      return false;
    }

    last_error_.clear();
    return true;
  }

 private:
  /// Message from the most recent call, empty when it did not fail.
  QString last_error_;

  SecretStoreAvailability availability_;

  /// The system's own wording for @p code, untranslated.
  static auto Describe(DWORD code) -> QString {
    return u"%1 (error %2)"_s.arg(qt_error_string(static_cast<int>(code)),
                                  QString::number(code));
  }
};

}  // namespace

void InstallPlatformSecretStore() {
  RegisterSystemSecretStore(std::make_unique<WinSecretStore>());
}

}  // namespace GpgFrontend

#endif
