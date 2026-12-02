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

  AutomatonNextStateHandler next_state_handler = [](AutomatonState state,
                                                    const QString& status,
                                                    const QString& args) {
    auto tokens = args.split(' ');

    switch (state) {
      case GpgAutomatonHandler::kAS_START:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_SELECT;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_SELECT:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_COMMAND;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_COMMAND:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_QUIT;
        } else if (status == "GET_BOOL" && args == "keyedit.remove.uid.okay") {
          return GpgAutomatonHandler::kAS_REALLY_ULTIMATE;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_REALLY_ULTIMATE:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_QUIT;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_QUIT:
        if (status == "GET_BOOL" && args == "keyedit.save.okay") {
          return GpgAutomatonHandler::kAS_SAVE;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_ERROR:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_QUIT;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      default:
        return GpgAutomatonHandler::kAS_ERROR;
    };
  };

  AutomatonActionHandler action_handler =
      [uid_selector](AutomatonHandelStruct& handler, AutomatonState state) {
        switch (state) {
          case GpgAutomatonHandler::kAS_SELECT:
            return QString("uid %1").arg(uid_selector);
          case GpgAutomatonHandler::kAS_COMMAND:
            return QString("deluid");
          case GpgAutomatonHandler::kAS_REALLY_ULTIMATE:
            handler.SetSuccess(true);
            return QString("Y");
          case GpgAutomatonHandler::kAS_QUIT:
            return QString("quit");
          case GpgAutomatonHandler::kAS_SAVE:
            handler.SetSuccess(true);
            return QString("Y");
          case GpgAutomatonHandler::kAS_START:
          case GpgAutomatonHandler::kAS_ERROR:
          default:
            return QString("");
        }
        return QString("");
      };

  auto [err, succ] =
      auto_hdlr.DoInteract(key, next_state_handler, action_handler);
  if (err != GPG_ERR_NO_ERROR) return FromGpgError(err);
  // The interaction ended without saying why: no code of its own.
  return succ ? GFError{} : FromGpgError(gpg_error(GPG_ERR_GENERAL));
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

  // dealing with reason text
  auto reason_text_lines = GpgFrontend::SecureCreateSharedObject<QStringList>(
      reason_text.split('\n', Qt::SkipEmptyParts));

  AutomatonNextStateHandler next_state_handler = [](AutomatonState state,
                                                    const QString& status,
                                                    const QString& args) {
    auto tokens = args.split(' ');

    switch (state) {
      case GpgAutomatonHandler::kAS_START:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_SELECT;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_SELECT:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_COMMAND;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_COMMAND:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_QUIT;
        } else if (status == "GET_BOOL" && args == "keyedit.revoke.uid.okay") {
          return GpgAutomatonHandler::kAS_REALLY_ULTIMATE;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_REASON_CODE:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_QUIT;
        } else if (status == "GET_LINE" &&
                   args == "ask_revocation_reason.text") {
          return GpgAutomatonHandler::kAS_REASON_TEXT;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_REASON_TEXT:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_QUIT;
        } else if (status == "GET_LINE" &&
                   args == "ask_revocation_reason.text") {
          return GpgAutomatonHandler::kAS_REASON_TEXT;
        } else if (status == "GET_BOOL" &&
                   args == "ask_revocation_reason.okay") {
          return GpgAutomatonHandler::kAS_REALLY_ULTIMATE;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_REALLY_ULTIMATE:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_QUIT;
        } else if (status == "GET_LINE" &&
                   args == "ask_revocation_reason.code") {
          return GpgAutomatonHandler::kAS_REASON_CODE;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_QUIT:
        if (status == "GET_BOOL" && args == "keyedit.save.okay") {
          return GpgAutomatonHandler::kAS_SAVE;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      case GpgAutomatonHandler::kAS_ERROR:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return GpgAutomatonHandler::kAS_QUIT;
        }
        return GpgAutomatonHandler::kAS_ERROR;
      default:
        return GpgAutomatonHandler::kAS_ERROR;
    };
  };

  AutomatonActionHandler action_handler =
      [uid_selector, reason_code, reason_text_lines](
          AutomatonHandelStruct& handler, AutomatonState state) {
        switch (state) {
          case GpgAutomatonHandler::kAS_SELECT:
            return QString("uid %1").arg(uid_selector);
          case GpgAutomatonHandler::kAS_COMMAND:
            return QString("revuid");
          case GpgAutomatonHandler::kAS_REASON_CODE:
            return QString::number(reason_code);
          case GpgAutomatonHandler::kAS_REASON_TEXT:
            return reason_text_lines->isEmpty()
                       ? QString("")
                       : QString(reason_text_lines->takeFirst().toUtf8());
          case GpgAutomatonHandler::kAS_REALLY_ULTIMATE:
            return QString("Y");
          case GpgAutomatonHandler::kAS_QUIT:
            return QString("quit");
          case GpgAutomatonHandler::kAS_SAVE:
            handler.SetSuccess(true);
            return QString("Y");
          case GpgAutomatonHandler::kAS_START:
          case GpgAutomatonHandler::kAS_ERROR:
          default:
            return QString("");
        }
        return QString("");
      };

  auto [err, succ] =
      auto_hdlr.DoInteract(key, next_state_handler, action_handler);
  if (err != GPG_ERR_NO_ERROR) return FromGpgError(err);
  // The interaction ended without saying why: no code of its own.
  return succ ? GFError{} : FromGpgError(gpg_error(GPG_ERR_GENERAL));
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
