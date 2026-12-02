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

#ifdef Q_OS_MACOS

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

#include "core/function/SystemSecretStore.h"
#include "plat/common/PlatformSecretStore.h"

namespace GpgFrontend {

namespace {

/// Owns a CoreFoundation reference and releases it on scope exit.
template <typename T>
class ScopedCFRef {
 public:
  explicit ScopedCFRef(T ref) : ref_(ref) {}
  ~ScopedCFRef() {
    if (ref_ != nullptr) CFRelease(ref_);
  }

  ScopedCFRef(const ScopedCFRef&) = delete;
  auto operator=(const ScopedCFRef&) -> ScopedCFRef& = delete;
  ScopedCFRef(ScopedCFRef&&) = delete;
  auto operator=(ScopedCFRef&&) -> ScopedCFRef& = delete;

  [[nodiscard]] auto Get() const -> T { return ref_; }
  explicit operator bool() const { return ref_ != nullptr; }

 private:
  T ref_ = nullptr;
};

auto ToCFString(const QString& value) -> CFStringRef {
  const auto utf8 = value.toUtf8();
  return CFStringCreateWithBytes(
      kCFAllocatorDefault, reinterpret_cast<const UInt8*>(utf8.constData()),
      static_cast<CFIndex>(utf8.size()), kCFStringEncodingUTF8, false);
}

/// Build the query identifying one generic-password item.
auto MakeQuery(const QString& account) -> CFMutableDictionaryRef {
  auto* query = CFDictionaryCreateMutable(kCFAllocatorDefault, 0,
                                          &kCFTypeDictionaryKeyCallBacks,
                                          &kCFTypeDictionaryValueCallBacks);
  if (query == nullptr) return nullptr;

  ScopedCFRef<CFStringRef> service(
      ToCFString(QString::fromUtf8(SystemSecretService())));
  ScopedCFRef<CFStringRef> account_ref(ToCFString(account));

  CFDictionarySetValue(query, kSecClass, kSecClassGenericPassword);
  CFDictionarySetValue(query, kSecAttrService, service.Get());
  CFDictionarySetValue(query, kSecAttrAccount, account_ref.Get());

  return query;
}

/**
 * @brief Keychain backend built on the Security framework.
 *
 * These calls target the legacy file-based keychain, not the data-protection
 * one: the Developer ID build carries no application-identifier entitlement, so
 * kSecUseDataProtectionKeychain would fail there with errSecMissingEntitlement.
 * The item therefore lives in the login keychain, guarded by an ACL bound to
 * this app's signature rather than by an access group.
 */
class MacSecretStore final : public SystemSecretStore {
 public:
  [[nodiscard]] auto Name() const -> QString override { return u"keychain"_s; }

  [[nodiscard]] auto IsAvailable() -> bool override {
    // A locked or missing login keychain fails every call, and the round trip
    // is what surfaces that. Kept only while it can be trusted: a keychain the
    // user declined to unlock this once is not unavailable for good.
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
   * Only a missing item is absent. A keychain that is locked, an unlock panel
   * that was dismissed, or one that may not be shown at all leave the item
   * where it was, and reporting any of them as absent would put a reset in
   * front of a key that unlocking the keychain opens.
   */
  auto ReadDetailed(const QString& account) -> SecretReadResult override {
    ScopedCFRef<CFMutableDictionaryRef> query(MakeQuery(account));
    if (!query) {
      last_error_ = u"the keychain query could not be built"_s;
      return {SecretReadStatus::kUNAVAILABLE, std::nullopt, last_error_};
    }

    CFDictionarySetValue(query.Get(), kSecReturnData, kCFBooleanTrue);
    CFDictionarySetValue(query.Get(), kSecMatchLimit, kSecMatchLimitOne);

    CFTypeRef result = nullptr;
    const auto status = SecItemCopyMatching(query.Get(), &result);
    if (status != errSecSuccess || result == nullptr) {
      if (result != nullptr) CFRelease(result);
      last_error_ = Describe(status);
      return {StatusFor(status), std::nullopt, last_error_};
    }

    ScopedCFRef<CFDataRef> data(static_cast<CFDataRef>(result));
    last_error_.clear();

    // Straight into a GFBuffer: a QByteArray in between would be one more copy
    // of the secret that nothing wipes.
    return {
        SecretReadStatus::kOK,
        GFBuffer(reinterpret_cast<const char*>(CFDataGetBytePtr(data.Get())),
                 static_cast<size_t>(CFDataGetLength(data.Get()))),
        {}};
  }

  auto Write(const QString& account, const GFBuffer& secret) -> bool override {
    ScopedCFRef<CFMutableDictionaryRef> query(MakeQuery(account));
    if (!query) return false;

    ScopedCFRef<CFDataRef> data(CFDataCreate(
        kCFAllocatorDefault, reinterpret_cast<const UInt8*>(secret.Data()),
        static_cast<CFIndex>(secret.Size())));
    if (!data) return false;

    // No kSecAttrAccessible here: the legacy keychain ignores it, so the item
    // simply follows the login keychain's lock state.
    CFDictionarySetValue(query.Get(), kSecValueData, data.Get());

    auto status = SecItemAdd(query.Get(), nullptr);

    if (status == errSecDuplicateItem) {
      // SecItemAdd refuses to replace, so update the existing item's value.
      ScopedCFRef<CFMutableDictionaryRef> match(MakeQuery(account));
      if (!match) return false;

      ScopedCFRef<CFMutableDictionaryRef> attrs(CFDictionaryCreateMutable(
          kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks,
          &kCFTypeDictionaryValueCallBacks));
      if (!attrs) return false;

      CFDictionarySetValue(attrs.Get(), kSecValueData, data.Get());
      status = SecItemUpdate(match.Get(), attrs.Get());
    }

    if (status != errSecSuccess) {
      last_error_ = Describe(status);
      qWarning() << "keychain write failed, status:" << status << last_error_;
      return false;
    }

    last_error_.clear();
    return true;
  }

  auto Remove(const QString& account) -> bool override {
    ScopedCFRef<CFMutableDictionaryRef> query(MakeQuery(account));
    if (!query) return false;

    const auto status = SecItemDelete(query.Get());
    const bool gone = status == errSecSuccess || status == errSecItemNotFound;
    if (gone) {
      last_error_.clear();
    } else {
      last_error_ = Describe(status);
    }
    return gone;
  }

 private:
  /// Message from the most recent call, empty when it did not fail.
  QString last_error_;

  SecretStoreAvailability availability_;

  /// What a failed keychain call means for the entry it was about.
  static auto StatusFor(OSStatus status) -> SecretReadStatus {
    switch (status) {
      case errSecItemNotFound:
        return SecretReadStatus::kABSENT;
      case errSecDecode:
        return SecretReadStatus::kCORRUPT;
      // Locked, or the unlock panel was dismissed or may not be shown: the
      // user can end each of these by unlocking the keychain.
      case errSecInteractionNotAllowed:
      case errSecUserCanceled:
      case errSecAuthFailed:
        return SecretReadStatus::kLOCKED;
      default:
        // Anything else must not read as gone: that would offer a reset.
        return SecretReadStatus::kUNAVAILABLE;
    }
  }

  /// The Security framework's own wording for @p status, untranslated.
  static auto Describe(OSStatus status) -> QString {
    ScopedCFRef<CFStringRef> message(
        SecCopyErrorMessageString(status, nullptr));
    const auto text =
        message ? QString::fromCFString(message.Get()) : QString{};
    return u"%1 (OSStatus %2)"_s.arg(
        text.isEmpty() ? u"keychain error"_s : text, QString::number(status));
  }
};

}  // namespace

void InstallPlatformSecretStore() {
  RegisterSystemSecretStore(std::make_unique<MacSecretStore>());
}

}  // namespace GpgFrontend

#endif
