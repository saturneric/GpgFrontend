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

/**
 * @file GFHostTls.cpp
 * @brief The tls group: a module asks the system's own certificate verifier
 * about a server's chain, rather than deciding from a copy of the roots.
 */

#include "GFHostImpl.h"
#include "GFSDKHostApi.h"
#include "core/model/GFBuffer.h"
#include "platform/common/PlatformTlsTrust.h"
#include "private/GFHostGate.h"
#include "private/GFHostTransfer.h"

namespace gf_sdk_internal {

namespace {

/// Far beyond any real chain or certificate, and a bound on what one call
/// can make the system parse.
constexpr size_t kMaxChainLength = 16;
constexpr qsizetype kMaxCertificateBytes = 64 * 1024;
/// A DNS name is at most 253 octets; an IP literal is shorter.
constexpr size_t kMaxHostBytes = 255;

auto ToSdkVerdict(GpgFrontend::PlatformTlsVerdict verdict) -> int {
  using GpgFrontend::PlatformTlsVerdict;
  switch (verdict) {
    case PlatformTlsVerdict::kUnavailable:
      return GF_TLS_VERDICT_UNAVAILABLE;
    case PlatformTlsVerdict::kTrusted:
      return GF_TLS_VERDICT_TRUSTED;
    case PlatformTlsVerdict::kExpired:
      return GF_TLS_VERDICT_EXPIRED;
    case PlatformTlsVerdict::kNotYetValid:
      return GF_TLS_VERDICT_NOT_YET_VALID;
    case PlatformTlsVerdict::kNameMismatch:
      return GF_TLS_VERDICT_NAME_MISMATCH;
    case PlatformTlsVerdict::kDistrusted:
      return GF_TLS_VERDICT_DISTRUSTED;
    case PlatformTlsVerdict::kNotTrusted:
      break;
  }
  return GF_TLS_VERDICT_NOT_TRUSTED;
}

auto VerifyServerChain(GFHostContextRef ctx, const GFBufferView* chain,
                       size_t count, const char* host, int* out_verdict)
    -> int {
  if (out_verdict != nullptr) *out_verdict = GF_TLS_VERDICT_UNAVAILABLE;
  GATE(ctx, 0, "tls.verify_server_chain", -1);
  if (out_verdict == nullptr || chain == nullptr || count == 0 ||
      count > kMaxChainLength || host == nullptr) {
    return -1;
  }

  const auto host_bytes = qstrnlen(host, kMaxHostBytes + 1);
  if (host_bytes == 0 || host_bytes > kMaxHostBytes) return -1;

  QList<QByteArray> der_chain;
  der_chain.reserve(static_cast<qsizetype>(count));
  for (size_t i = 0; i < count; ++i) {
    // A stale or foreign handle is a refusal, never a shorter chain.
    auto bytes = ReadBuffer(chain[i], "tls.verify_server_chain");
    if (!bytes.has_value()) return -1;
    auto der = bytes->ConvertToQByteArray();
    if (der.isEmpty() || der.size() > kMaxCertificateBytes) return -1;
    der_chain.append(std::move(der));
  }

  *out_verdict = ToSdkVerdict(GpgFrontend::VerifyServerChainWithPlatform(
      der_chain, QString::fromUtf8(host, static_cast<qsizetype>(host_bytes))));
  return 0;
}

}  // namespace

const GFHostTlsApi kTlsApi = {
    sizeof(GFHostTlsApi),
    &VerifyServerChain,
};

}  // namespace gf_sdk_internal
