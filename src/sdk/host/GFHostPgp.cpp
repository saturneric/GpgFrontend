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

#include <core/utils/RustUtils.h>

#include "GFHostImpl.h"
#include "private/GFHostContext.h"
#include "private/GFHostTransfer.h"
#include "private/GFSDKPrivate.h"

namespace gf_host {

auto GFPgpInspectData(GFBufferView in) -> std::optional<QByteArray> {
  // An empty input is not an error here either: it inspects to an empty
  // document, which is what the dialog shows before anything is loaded. A
  // stale or foreign handle is, though: it used to inspect as empty too.
  std::optional<GpgFrontend::GFBuffer> bytes = GpgFrontend::GFBuffer{};
  if (in != nullptr) bytes = gf_sdk_internal::ReadBuffer(in, "pgp.inspect");
  if (!bytes.has_value()) return std::nullopt;

  auto json = GpgFrontend::InspectOpenPGPData(*bytes);
  if (json.isEmpty()) {
    LOG_E() << "openpgp inspection produced no document";
    return std::nullopt;
  }
  return json;
}

}  // namespace gf_host