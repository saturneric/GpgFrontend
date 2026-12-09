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

#include <future>

#include "core/typedef/CoreTypedef.h"
#include "core/typedef/GFError.h"

// models
#include "core/model/DataObject.h"
#include "core/model/GpgKey.h"

namespace GpgFrontend {

using KeyId = QString;
using SubkeyId = QString;
using KeyIdArgsList = QStringList;                            ///<
using UIDArgsList = QStringList;                              ///<
using SignIdArgsList = QList<QPair<QString, QString>>;        ///<
using KeyArgsList = QList<GpgKey>;                            ///<
using GpgKeyLinkList = QList<GpgKey>;                         ///<
using GpgKeyList = QList<GpgKey>;                             ///<
using GpgAbstractKeyPtr = QSharedPointer<GpgAbstractKey>;     ///<
using GpgAbstractKeyPtrList = QList<GpgAbstractKeyPtr>;       ///<
using GpgKeyPtr = QSharedPointer<GpgKey>;                     ///<
using GpgKeyPtrList = QList<GpgKeyPtr>;                       ///<
/// A key's third-party certifications, by the user ID they certify (as the
/// key spells it, GpgUID::GetUID()).
using KeyCertifications = QMap<QString, QList<GpgKeySignature>>;

/// How a signature is made, whichever engine makes it.
enum class GpgSignMode : std::uint8_t {
  kNORMAL,  ///< the signed data with the signature
  kDETACH,  ///< a detached signature only
  kCLEAR,   ///< a clear-text signature
};

using GpgOperaRunnable = std::function<GFError(DataObjectPtr)>;
using GFOperationCallback = std::function<void(GFError, DataObjectPtr)>;

enum GpgOperation : uint16_t {
  kNONE = 0,
  kENCRYPT = 1 << 0,
  kDECRYPT = 1 << 1,
  kSIGN = 1 << 2,
  kVERIFY = 1 << 3,
  kENCRYPT_SIGN = 1 << 4,
  kDECRYPT_VERIFY = 1 << 5,
  kAUTH = 1 << 6,
  kCERT = 1 << 7,
  kSYMMETRIC_ENCRYPT = 1 << 8,
  // 1 << 9 and 1 << 10 were the IM encrypt toolbar buttons, now the IM
  // module's; kept unused so a stored toolbar mask still means what it did.
};

enum class GpgComponentType : std::uint8_t {
  kGPG_AGENT,
  kDIRMNGR,
  kKEYBOXD,
  kGPG_AGENT_SSH
};

}  // namespace GpgFrontend