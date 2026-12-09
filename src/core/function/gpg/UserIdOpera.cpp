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

#include "UserIdOpera.h"

#include "core/function/gpg/GpgAutomatonHandler.h"
#include "core/function/gpg/GpgContext.h"
#include "core/function/gpg/GpgErrorMap.h"
#include "core/function/gpg/GpgModelConvert.h"
#include "core/utils/GpgUtils.h"

namespace GpgFrontend {

namespace {

/**
 * @brief What to answer the edit-key menu's "uid" command with to select
 * @p uid, or an empty string when it may not be selected.
 *
 * The user ID's name hash, not its position. The menu numbers photo IDs along
 * with the user IDs, and gpgme leaves photo IDs out of the key's list, so on a
 * key with a photo the position picked the wrong user ID or the photo itself.
 * The hash names exactly one user ID whatever comes before it.
 *
 * The first user ID is refused, as it always was here.
 */
auto EditMenuUidSelector(const GpgKeyPtr& key, const QString& uid) -> QString {
  const auto uids = key->UIDs();
  qsizetype position = -1;
  for (qsizetype i = 0; i < uids.size(); ++i) {
    if (uids[i].GetUID() == uid) {
      position = i;
      break;
    }
  }
  if (position < 1) {
    LOG_W() << "refusing to select user id at position:" << position;
    return {};
  }

  auto* g_key = GpgmeKeyOf(*key);
  for (auto* u = g_key != nullptr ? g_key->uids : nullptr; u != nullptr;
       u = u->next) {
    if (u->uid == nullptr || QString::fromUtf8(u->uid) != uid) continue;

    const auto hash = QString::fromLatin1(u->uidhash);
    // The menu reads a 40-digit argument as a hash and anything else as a
    // number; a malformed one must not be taken for a position.
    static const QRegularExpression kNameHash("^[0-9A-Fa-f]{40}$");
    if (u->uidhash == nullptr || !kNameHash.match(hash).hasMatch()) break;
    return hash;
  }

  LOG_W() << "no name hash for the user id, refusing to select it";
  return {};
}

}  // namespace

auto AddUIDGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                     const QString& uid) -> GFError {
  auto& g_ctx = GpgCtx(ctx);
  auto err = gpgme_op_adduid(g_ctx.DefaultContext(), GpgmeKeyOf(*key),
                             uid.toUtf8(), 0);
  return FromGpgError(CheckGpgError(err));
}

auto DeleteUIDGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                        const QString& uid) -> GFError {
  auto& g_ctx = GpgCtx(ctx);
  auto& auto_hdlr = GpgAutomatonHandler::GetInstance(g_ctx.GetChannel());

  const auto uid_selector = EditMenuUidSelector(key, uid);
  if (uid_selector.isEmpty()) {
    return GFError::Application(GFErrorCode::kINVALID_VALUE);
  }

  return auto_hdlr.DoRemoveItem(key, QString("uid %1").arg(uid_selector),
                                "deluid", "keyedit.remove.uid.okay");
}

auto RevokeUIDGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                        const QString& uid, int reason_code,
                        const QString& reason_text) -> GFError {
  auto& auto_hdlr = GpgAutomatonHandler::GetInstance(ctx.GetChannel());

  const auto uid_selector = EditMenuUidSelector(key, uid);
  if (uid_selector.isEmpty()) {
    return GFError::Application(GFErrorCode::kINVALID_VALUE);
  }

  if (reason_code != 0 && reason_code != 4) {
    LOG_W() << "illegal reason code: " << reason_code;
    return GFError::Application(GFErrorCode::kINVALID_VALUE);
  }

  return auto_hdlr.DoRevokeItem(key, QString("uid %1").arg(uid_selector),
                                "revuid", "keyedit.revoke.uid.okay",
                                reason_code, reason_text);
}

auto SetPrimaryUIDGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                            const QString& uid) -> GFError {
  auto& g_ctx = GpgCtx(ctx);
  auto err = CheckGpgError(gpgme_op_set_uid_flag(g_ctx.DefaultContext(),
                                                 GpgmeKeyOf(*key), uid.toUtf8(),
                                                 "primary", nullptr));
  return FromGpgError(CheckGpgError(err));
}

}  // namespace GpgFrontend
