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

// gfpipe's key store and system prompt on macOS: a generic password in the
// login keychain, and the system's own alert, CFUserNotification, which a
// plain command line tool can show without an application bundle.

#ifdef __APPLE__

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

#include <array>
#include <cstdlib>
#include <string>
#include <vector>

#include "plat/common/PipeHost.h"

namespace GpgFrontend {

namespace {

using Rust::GfrPipeAsk;
using Rust::GfrPipeStore;

/// Owns a CoreFoundation reference and releases it on scope exit.
template <typename T>
class ScopedCF {
 public:
  explicit ScopedCF(T ref) : ref_(ref) {}
  ~ScopedCF() {
    if (ref_ != nullptr) CFRelease(ref_);
  }
  ScopedCF(const ScopedCF&) = delete;
  auto operator=(const ScopedCF&) -> ScopedCF& = delete;

  [[nodiscard]] auto Get() const -> T { return ref_; }
  explicit operator bool() const { return ref_ != nullptr; }

 private:
  T ref_ = nullptr;
};

auto ToCF(const char* text) -> CFStringRef {
  return CFStringCreateWithCString(
      kCFAllocatorDefault, text != nullptr ? text : "", kCFStringEncodingUTF8);
}

/// What the Security framework says about `status`.
auto Reason(OSStatus status) -> std::string {
  ScopedCF<CFStringRef> text(SecCopyErrorMessageString(status, nullptr));
  std::array<char, 256> buffer{};
  if (text && CFStringGetCString(text.Get(), buffer.data(),
                                 static_cast<CFIndex>(buffer.size()),
                                 kCFStringEncodingUTF8)) {
    return buffer.data();
  }
  return "OSStatus " + std::to_string(status);
}

/// The status a failed keychain call stands for: the user said no, or the
/// keychain is locked and may not ask, or it cannot be used at all.
auto StoreStatus(OSStatus status) -> GfrPipeStore {
  switch (status) {
    case errSecUserCanceled:
    case errSecAuthFailed:
    case errSecInteractionNotAllowed:
      return GfrPipeStore::Locked;
    default:
      return GfrPipeStore::Unavailable;
  }
}

/// The query naming gfpipe's item for `account`. The item lives in the
/// login keychain, guarded by an ACL bound to gfpipe's signature: gfpipe has
/// no application identifier for the data-protection keychain.
auto Query(const char* account) -> CFMutableDictionaryRef {
  auto* query = CFDictionaryCreateMutable(kCFAllocatorDefault, 0,
                                          &kCFTypeDictionaryKeyCallBacks,
                                          &kCFTypeDictionaryValueCallBacks);
  if (query == nullptr) return nullptr;
  ScopedCF<CFStringRef> service(ToCF(kPipeStoreService));
  ScopedCF<CFStringRef> name(ToCF(account));
  CFDictionarySetValue(query, kSecClass, kSecClassGenericPassword);
  CFDictionarySetValue(query, kSecAttrService, service.Get());
  CFDictionarySetValue(query, kSecAttrAccount, name.Get());
  return query;
}

auto StoreRead(void* /*user_data*/, const char* account, uint8_t* out,
               std::size_t cap, std::size_t* out_len, char* reason,
               std::size_t reason_cap) -> GfrPipeStore {
  ScopedCF<CFMutableDictionaryRef> query(Query(account));
  if (!query) return GfrPipeStore::Unavailable;
  CFDictionarySetValue(query.Get(), kSecReturnData, kCFBooleanTrue);
  CFDictionarySetValue(query.Get(), kSecMatchLimit, kSecMatchLimitOne);

  CFTypeRef result = nullptr;
  const auto status = SecItemCopyMatching(query.Get(), &result);
  if (status == errSecItemNotFound) return GfrPipeStore::Absent;
  if (status != errSecSuccess || result == nullptr) {
    PipeCopyText(reason, reason_cap, Reason(status));
    return StoreStatus(status);
  }
  ScopedCF<CFDataRef> data(static_cast<CFDataRef>(result));
  if (!PipeCopySecret(out, cap, out_len, CFDataGetBytePtr(data.Get()),
                      static_cast<std::size_t>(CFDataGetLength(data.Get())))) {
    PipeCopyText(reason, reason_cap, "the saved entry is too long");
    return GfrPipeStore::Unavailable;
  }
  return GfrPipeStore::Ok;
}

auto StoreWrite(void* /*user_data*/, const char* account, const char* label,
                const uint8_t* secret, std::size_t secret_len, char* reason,
                std::size_t reason_cap) -> GfrPipeStore {
  ScopedCF<CFMutableDictionaryRef> query(Query(account));
  ScopedCF<CFDataRef> data(CFDataCreate(kCFAllocatorDefault, secret,
                                        static_cast<CFIndex>(secret_len)));
  ScopedCF<CFStringRef> label_ref(ToCF(label));
  if (!query || !data || !label_ref) return GfrPipeStore::Unavailable;

  ScopedCF<CFMutableDictionaryRef> item(
      CFDictionaryCreateMutableCopy(kCFAllocatorDefault, 0, query.Get()));
  if (!item) return GfrPipeStore::Unavailable;
  CFDictionarySetValue(item.Get(), kSecValueData, data.Get());
  CFDictionarySetValue(item.Get(), kSecAttrLabel, label_ref.Get());

  auto status = SecItemAdd(item.Get(), nullptr);
  if (status == errSecDuplicateItem) {
    ScopedCF<CFMutableDictionaryRef> update(CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks,
        &kCFTypeDictionaryValueCallBacks));
    if (!update) return GfrPipeStore::Unavailable;
    CFDictionarySetValue(update.Get(), kSecValueData, data.Get());
    CFDictionarySetValue(update.Get(), kSecAttrLabel, label_ref.Get());
    status = SecItemUpdate(query.Get(), update.Get());
  }
  if (status == errSecSuccess) return GfrPipeStore::Ok;
  PipeCopyText(reason, reason_cap, Reason(status));
  return StoreStatus(status);
}

auto StoreRemove(void* /*user_data*/, const char* account, char* reason,
                 std::size_t reason_cap) -> GfrPipeStore {
  ScopedCF<CFMutableDictionaryRef> query(Query(account));
  if (!query) return GfrPipeStore::Unavailable;
  const auto status = SecItemDelete(query.Get());
  if (status == errSecSuccess) return GfrPipeStore::Ok;
  if (status == errSecItemNotFound) return GfrPipeStore::Absent;
  PipeCopyText(reason, reason_cap, Reason(status));
  return StoreStatus(status);
}

/// Asks with a system alert: one secure text field, and a checkbox to save.
auto AskGui(void* /*user_data*/, const char* title, const char* description,
            const char* /*name*/, const char* error_text,
            const char* save_label, uint8_t* out, std::size_t cap,
            std::size_t* out_len, int32_t* save) -> GfrPipeAsk {
  std::string message = description != nullptr ? description : "";
  if (error_text != nullptr)
    message = std::string(error_text) + "\n\n" + message;

  ScopedCF<CFStringRef> header(ToCF(title));
  ScopedCF<CFStringRef> text(ToCF(message.c_str()));
  ScopedCF<CFStringRef> field(ToCF("Passphrase"));
  ScopedCF<CFStringRef> ok(ToCF("Unlock"));
  ScopedCF<CFStringRef> cancel(ToCF("Cancel"));
  ScopedCF<CFStringRef> check(ToCF(save_label));
  ScopedCF<CFMutableDictionaryRef> dict(CFDictionaryCreateMutable(
      kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks,
      &kCFTypeDictionaryValueCallBacks));
  if (!dict || !header || !text || !field || !ok || !cancel || !check) {
    return GfrPipeAsk::Unavailable;
  }
  CFDictionarySetValue(dict.Get(), kCFUserNotificationAlertHeaderKey,
                       header.Get());
  CFDictionarySetValue(dict.Get(), kCFUserNotificationAlertMessageKey,
                       text.Get());
  CFDictionarySetValue(dict.Get(), kCFUserNotificationTextFieldTitlesKey,
                       field.Get());
  CFDictionarySetValue(dict.Get(), kCFUserNotificationDefaultButtonTitleKey,
                       ok.Get());
  CFDictionarySetValue(dict.Get(), kCFUserNotificationAlternateButtonTitleKey,
                       cancel.Get());
  if (save_label != nullptr) {
    CFDictionarySetValue(dict.Get(), kCFUserNotificationCheckBoxTitlesKey,
                         check.Get());
  }

  SInt32 error = 0;
  const CFOptionFlags flags =
      kCFUserNotificationPlainAlertLevel | CFUserNotificationSecureTextField(0);
  ScopedCF<CFUserNotificationRef> alert(CFUserNotificationCreate(
      kCFAllocatorDefault, 0, flags, &error, dict.Get()));
  if (!alert || error != 0) return GfrPipeAsk::Unavailable;

  CFOptionFlags response = 0;
  if (CFUserNotificationReceiveResponse(alert.Get(), 0, &response) != 0) {
    return GfrPipeAsk::Unavailable;
  }
  if ((response & 0x3) != kCFUserNotificationDefaultResponse) {
    return GfrPipeAsk::Cancelled;
  }

  // Owned by the notification. CoreFoundation cannot wipe it; the copy
  // made here is the only one gfpipe keeps, in its own wiped buffer.
  const auto entered = CFUserNotificationGetResponseValue(
      alert.Get(), kCFUserNotificationTextFieldValuesKey, 0);
  if (entered == nullptr) return GfrPipeAsk::Unavailable;
  const auto length = CFStringGetLength(entered);
  const auto size =
      CFStringGetMaximumSizeForEncoding(length, kCFStringEncodingUTF8) + 1;
  std::vector<char> buffer(static_cast<std::size_t>(size));
  auto result = GfrPipeAsk::Unavailable;
  if (CFStringGetCString(entered, buffer.data(), size, kCFStringEncodingUTF8) &&
      PipeCopySecret(out, cap, out_len, buffer.data(),
                     std::strlen(buffer.data()))) {
    result = GfrPipeAsk::Ok;
    if (save != nullptr) {
      *save = (response & CFUserNotificationCheckBoxChecked(0)) != 0 ? 1 : 0;
    }
  }
  PipeWipe(buffer.data(), buffer.size());
  return result;
}

}  // namespace

auto MakePipeHost() -> Rust::GfrPipeHost {
  Rust::GfrPipeHost host{};
  host.store_read = StoreRead;
  host.store_write = StoreWrite;
  host.store_remove = StoreRemove;
  host.ask_gui = AskGui;
  host.ask_terminal = PipeAskTerminal;
  // Over SSH there is nobody at the screen to answer an alert.
  host.gui_session = std::getenv("SSH_CONNECTION") == nullptr;
  return host;
}

}  // namespace GpgFrontend

#endif
