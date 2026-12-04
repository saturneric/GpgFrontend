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

#include "platform/common/PlatformTlsTrust.h"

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

}  // namespace

auto VerifyServerChainWithPlatform(const QList<QByteArray>& der_chain,
                                   const QString& host) -> PlatformTlsVerdict {
  // An empty reference identity would switch the host check off.
  if (der_chain.isEmpty() || host.isEmpty()) {
    return PlatformTlsVerdict::kNotTrusted;
  }

  ScopedCFRef<CFMutableArrayRef> certs(
      CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks));
  if (!certs) return PlatformTlsVerdict::kNotTrusted;

  // Leaf first; the rest are only hints for building the path.
  for (qsizetype i = 0; i < der_chain.size(); ++i) {
    const auto& der = der_chain[i];
    ScopedCFRef<CFDataRef> data(CFDataCreate(
        kCFAllocatorDefault, reinterpret_cast<const UInt8*>(der.constData()),
        static_cast<CFIndex>(der.size())));
    ScopedCFRef<SecCertificateRef> cert(
        data ? SecCertificateCreateWithData(kCFAllocatorDefault, data.Get())
             : nullptr);
    if (!cert) {
      if (i == 0) return PlatformTlsVerdict::kNotTrusted;
      continue;
    }
    CFArrayAppendValue(certs.Get(), cert.Get());
  }

  ScopedCFRef<CFStringRef> name(ToCFString(host));
  if (!name) return PlatformTlsVerdict::kNotTrusted;

  // The SSL server policy matches the name, or an IP literal, against the
  // certificate. No revocation policy is added: the system applies the
  // revocation data it already holds, and may fetch a missing intermediate,
  // as for any TLS client on this Mac.
  ScopedCFRef<SecPolicyRef> policy(SecPolicyCreateSSL(true, name.Get()));
  if (!policy) return PlatformTlsVerdict::kNotTrusted;

  SecTrustRef raw_trust = nullptr;
  if (SecTrustCreateWithCertificates(certs.Get(), policy.Get(), &raw_trust) !=
          errSecSuccess ||
      raw_trust == nullptr) {
    return PlatformTlsVerdict::kNotTrusted;
  }
  ScopedCFRef<SecTrustRef> trust(raw_trust);

  // Blocking, which is why it may only run off the main thread; the mail
  // transport calls it on its own worker thread.
  CFErrorRef raw_error = nullptr;
  if (SecTrustEvaluateWithError(trust.Get(), &raw_error)) {
    if (raw_error != nullptr) CFRelease(raw_error);
    return PlatformTlsVerdict::kTrusted;
  }
  ScopedCFRef<CFErrorRef> error(raw_error);

  // "Never Trust" set by the user or an administrator.
  SecTrustResultType result = kSecTrustResultInvalid;
  if (SecTrustGetTrustResult(trust.Get(), &result) == errSecSuccess &&
      result == kSecTrustResultDeny) {
    return PlatformTlsVerdict::kDistrusted;
  }

  switch (error ? CFErrorGetCode(error.Get()) : 0) {
    case errSecCertificateExpired:
      return PlatformTlsVerdict::kExpired;
    case errSecCertificateNotValidYet:
      return PlatformTlsVerdict::kNotYetValid;
    case errSecHostNameMismatch:
      return PlatformTlsVerdict::kNameMismatch;
    case errSecCertificateRevoked:
      return PlatformTlsVerdict::kDistrusted;
    default:
      return PlatformTlsVerdict::kNotTrusted;
  }
}

}  // namespace GpgFrontend

#endif
