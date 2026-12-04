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

#pragma once

#include "GFSDKContext.h"

/**
 * @file GFSDKTls.h
 * @brief Asking the system whether a TLS server's certificate is trusted.
 *
 * Always granted: it reads the system's trust settings and touches no key,
 * file or screen. On Windows and macOS the system verifier answers, with
 * everything the system knows beyond a list of roots: roots it loads on
 * demand, user and administrator trust settings, the vendor's distrust of an
 * authority, and revocation data it already holds. While it builds the path
 * the system may download a missing intermediate or root certificate; it is
 * never asked to query a revocation server. On Linux and FreeBSD the Host
 * checks the chain against the system's root store, offline.
 *
 * Every verdict is final. GF_TLS_VERDICT_UNAVAILABLE (a Host with no
 * verifier) means "not trusted": a module's own check of the system roots
 * would bypass what the system knows.
 *
 * May be called from any thread, and blocks while the system decides.
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Verify a server's certificate chain for @p host.
 * @param chain the certificates the server presented, DER, leaf first; the
 *   rest are only hints for building the path
 * @param host UTF-8: the name the user typed, or an IP literal
 * @param out_verdict one of GF_TLS_VERDICT_*
 * @return 0 with a verdict, or -1 when an argument is unusable
 */
int GFTlsVerifyServerChain(GFSDKContext* ctx, const GFBufferView* chain,
                           size_t count, const char* host, int* out_verdict);

#ifdef __cplusplus
}
#endif
