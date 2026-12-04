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
#include <wincrypt.h>

#include <array>
#include <memory>
#include <string>
#include <type_traits>

#include "platform/common/PlatformTlsTrust.h"

namespace GpgFrontend {

namespace {

struct CertContextDeleter {
  void operator()(PCCERT_CONTEXT context) const {
    CertFreeCertificateContext(context);
  }
};
struct CertStoreDeleter {
  void operator()(HCERTSTORE store) const { CertCloseStore(store, 0); }
};
struct CertChainDeleter {
  void operator()(PCCERT_CHAIN_CONTEXT chain) const {
    CertFreeCertificateChain(chain);
  }
};

using CertContextPtr =
    std::unique_ptr<std::remove_pointer_t<PCCERT_CONTEXT>, CertContextDeleter>;
using CertStorePtr =
    std::unique_ptr<std::remove_pointer_t<HCERTSTORE>, CertStoreDeleter>;
using CertChainPtr =
    std::unique_ptr<std::remove_pointer_t<PCCERT_CHAIN_CONTEXT>,
                    CertChainDeleter>;

constexpr DWORD kEncoding = X509_ASN_ENCODING | PKCS_7_ASN_ENCODING;

/// Whether @p leaf's validity period has not started yet. CryptoAPI reports
/// "not yet valid" and "expired" as the same error.
auto NotYetValid(PCCERT_CONTEXT leaf) -> bool {
  if (leaf == nullptr || leaf->pCertInfo == nullptr) return false;
  FILETIME now{};
  GetSystemTimeAsFileTime(&now);
  return CompareFileTime(&now, &leaf->pCertInfo->NotBefore) < 0;
}

/// Revoked, or in the Disallowed store or a vendor distrust list: the chain
/// engine says so in the status bits, whatever the SSL policy reports first.
auto IsDistrusted(PCCERT_CHAIN_CONTEXT chain) -> bool {
  DWORD bits = CERT_TRUST_IS_REVOKED;
#ifdef CERT_TRUST_IS_EXPLICIT_DISTRUST
  bits |= CERT_TRUST_IS_EXPLICIT_DISTRUST;
#endif
  return (chain->TrustStatus.dwErrorStatus & bits) != 0;
}

}  // namespace

auto VerifyServerChainWithPlatform(const QList<QByteArray>& der_chain,
                                   const QString& host) -> PlatformTlsVerdict {
  // An empty reference identity would switch the host check off.
  if (der_chain.isEmpty() || host.isEmpty()) {
    return PlatformTlsVerdict::kNotTrusted;
  }

  // Everything the server sent goes into a store of its own, offered to the
  // chain engine as hints only: nothing in it is trusted for being there.
  CertStorePtr store(CertOpenStore(CERT_STORE_PROV_MEMORY, 0, 0,
                                   CERT_STORE_CREATE_NEW_FLAG, nullptr));
  if (!store) return PlatformTlsVerdict::kNotTrusted;

  CertContextPtr leaf;
  for (qsizetype i = 0; i < der_chain.size(); ++i) {
    const auto& der = der_chain[i];
    PCCERT_CONTEXT added = nullptr;
    const BOOL ok = CertAddEncodedCertificateToStore(
        store.get(), kEncoding, reinterpret_cast<const BYTE*>(der.constData()),
        static_cast<DWORD>(der.size()), CERT_STORE_ADD_USE_EXISTING,
        i == 0 ? &added : nullptr);
    if (i == 0) {
      if (ok == FALSE || added == nullptr) {
        return PlatformTlsVerdict::kNotTrusted;
      }
      leaf.reset(added);
    }
  }

  // A TLS server certificate, nothing else.
  std::array<LPSTR, 1> usages = {const_cast<LPSTR>(szOID_PKIX_KP_SERVER_AUTH)};
  CERT_CHAIN_PARA para{};
  para.cbSize = sizeof(para);
  para.RequestedUsage.dwType = USAGE_MATCH_TYPE_AND;
  para.RequestedUsage.Usage.cUsageIdentifier =
      static_cast<DWORD>(usages.size());
  para.RequestedUsage.Usage.rgpszUsageIdentifier = usages.data();

  // Building the path may fetch a missing intermediate or root, as it does
  // for every TLS client on the system; that is what makes the lazily filled
  // root store work. Revocation is read from the cache only: no request to
  // an authority's revocation server is ever made for us.
  PCCERT_CHAIN_CONTEXT raw_chain = nullptr;
  if (CertGetCertificateChain(nullptr, leaf.get(), nullptr, store.get(), &para,
                              CERT_CHAIN_REVOCATION_CHECK_CHAIN_EXCLUDE_ROOT |
                                  CERT_CHAIN_REVOCATION_CHECK_CACHE_ONLY,
                              nullptr, &raw_chain) == FALSE ||
      raw_chain == nullptr) {
    return PlatformTlsVerdict::kNotTrusted;
  }
  const CertChainPtr chain(raw_chain);

  if (IsDistrusted(chain.get())) return PlatformTlsVerdict::kDistrusted;

  auto server_name = host.toStdWString();
  SSL_EXTRA_CERT_CHAIN_POLICY_PARA ssl{};
  ssl.cbStruct = sizeof(ssl);
  ssl.dwAuthType = AUTHTYPE_SERVER;
  ssl.pwszServerName = server_name.data();

  CERT_CHAIN_POLICY_PARA policy{};
  policy.cbSize = sizeof(policy);
  // With revocation read from the cache only, "status unknown" is the normal
  // answer for most chains and says nothing against them. A cached
  // "revoked" is still an error.
  policy.dwFlags = CERT_CHAIN_POLICY_IGNORE_ALL_REV_UNKNOWN_FLAGS;
  policy.pvExtraPolicyPara = &ssl;

  CERT_CHAIN_POLICY_STATUS status{};
  status.cbSize = sizeof(status);
  if (CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_SSL, chain.get(),
                                       &policy, &status) == FALSE) {
    return PlatformTlsVerdict::kNotTrusted;
  }

  switch (static_cast<HRESULT>(status.dwError)) {
    case S_OK:
      return PlatformTlsVerdict::kTrusted;
    case CERT_E_EXPIRED:
      return NotYetValid(leaf.get()) ? PlatformTlsVerdict::kNotYetValid
                                     : PlatformTlsVerdict::kExpired;
    case CERT_E_CN_NO_MATCH:
      return PlatformTlsVerdict::kNameMismatch;
    case CERT_E_REVOKED:
    case CRYPT_E_REVOKED:
    case TRUST_E_EXPLICIT_DISTRUST:
      return PlatformTlsVerdict::kDistrusted;
    default:
      return PlatformTlsVerdict::kNotTrusted;
  }
}

}  // namespace GpgFrontend

#endif
