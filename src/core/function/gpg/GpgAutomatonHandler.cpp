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

#include "GpgAutomatonHandler.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <string_view>
#include <thread>

#include "core/function/gpg/GpgContext.h"
#include "core/function/gpg/GpgData.h"
#include "core/function/gpg/GpgErrorMap.h"
#include "core/function/gpg/GpgModelConvert.h"
#include "core/model/GFEngineSupportIf.h"
#include "core/model/GpgKey.h"

namespace GpgFrontend {

namespace {
// If GnuPG re-issues the exact same prompt this many times in a row, our reply
// is not advancing the session (livelock); give up. Legitimate edit-key flows
// never repeat a single prompt anywhere near this often.
constexpr int kMaxConsecutiveSamePrompts = 16;

// Hard cap on the total number of prompts handled in one interaction, as a
// backstop against pathological loops that vary their prompts.
constexpr int kMaxTotalPrompts = 256;

// How often the watchdog polls the async operation for completion.
constexpr int kInteractPollIntervalMs = 20;

// After cancelling a timed-out operation, how long we keep draining gpgme to
// let the cancellation settle so the shared context stays reusable.
constexpr int kInteractCancelDrainMs = 1000;

// Lines gpg sends to say how it is getting on, not to ask anything: a
// passphrase or PIN being asked for (here or by the agent's pinentry), a card
// at work, the keys a card's "fetch" imported. They come in whatever state a
// dialogue is in, so no state table lists them, and handing them to one ended
// the dialogue: revoking a part of a protected key aborted at its passphrase.
constexpr std::array<std::string_view, 12> kProgressStatuses = {
    "USERID_HINT",         "NEED_PASSPHRASE", "NEED_PASSPHRASE_SYM",
    "NEED_PASSPHRASE_PIN", "INQUIRE_MAXLEN",  "PINENTRY_LAUNCHED",
    "GOOD_PASSPHRASE",     "PROGRESS",        "IMPORTED",
    "IMPORT_OK",           "IMPORT_RES",      "SC_OP_SUCCESS",
};

auto IsProgressStatus(const char* status) -> bool {
  if (status == nullptr) return false;
  return std::find(kProgressStatuses.begin(), kProgressStatuses.end(),
                   std::string_view(status)) != kProgressStatuses.end();
}

/// The error gpg names in "ERROR <where> <code>" or "FAILURE <where> <code>",
/// or a general one when it names none.
auto StatusLineError(const QString& args) -> gpgme_error_t {
  const auto tokens = args.split(' ', Qt::SkipEmptyParts);
  bool ok = false;
  const auto err = tokens.size() >= 2 ? tokens[1].toUInt(&ok) : 0U;
  if (!ok || gpg_err_code(err) == GPG_ERR_NO_ERROR) {
    return gpg_error(GPG_ERR_GENERAL);
  }
  return err;
}
}  // namespace

GpgAutomatonHandler::GpgAutomatonHandler(int channel)
    : SingletonFunctionObject<GpgAutomatonHandler>(channel) {}

auto GF_CORE_EXPORT InteratorCbFunc(void* handle, const char* status,
                                    const char* args, int fd) -> gpgme_error_t {
  auto* handel = static_cast<AutomatonHandelStruct*>(handle);
  const auto status_s = QString::fromUtf8(status);
  const auto args_s = QString::fromUtf8(args);

  LOG_D() << "gpg interation status: " << status_s << "args: " << args_s;
  handel->NoteStatus(status_s);

  if (status_s == "KEY_CONSIDERED") {
    auto tokens = QString(args).split(' ');

    // for multi key considered info, skip
    // for empty key considered info, also skip
    if (handel->KeyConsiderIdMatched() || handel->KeyFpr().isEmpty()) {
      return GPG_ERR_NO_ERROR;
    }

    if (tokens.empty() || tokens[0] != handel->KeyFpr()) {
      LOG_W() << "handle struct key fpr: " << handel->KeyFpr()
              << "mismatch token: " << tokens[0] << ", exit...";
      handel->SetSuccess(false);
      return -1;
    }

    handel->SetKeyConsiderIdMatched(true);
    return GPG_ERR_NO_ERROR;
  }

  if (status_s == "KEYEXPIRED") return GPG_ERR_NO_ERROR;

  if (status_s == "CARDCTRL") {
    auto tokens = QString(args).split(' ');

    if (handel->SerialNumber().isEmpty()) return GPG_ERR_NO_ERROR;

    // CARDCTRL format is "<what> [<serialno>]": the first token is a numeric
    // control code and the serial number, when present, is the second token
    // (e.g. "3 D276...", code 3 = card with serialno inserted). Only validate
    // when a serial actually accompanies the code.
    if (tokens.size() >= 2 && tokens[1] != handel->SerialNumber()) {
      LOG_W() << "handle struct serial number: " << handel->SerialNumber()
              << "mismatch token: " << tokens[1] << ", exit...";
      handel->SetSuccess(false);
      return -1;
    }

    return GPG_ERR_NO_ERROR;
  }

  if (status_s == "GOT_IT" || status_s.isEmpty()) {
    FLOG_D("gpg reply is GOT_IT, continue...");
    return GPG_ERR_NO_ERROR;
  }

  if (fd < 0 && IsProgressStatus(status)) return GPG_ERR_NO_ERROR;

  // gpg failed a step and says why: end with its reason (a wrong passphrase,
  // a cancelled prompt) rather than with none.
  if (status_s == "ERROR" || status_s == "FAILURE") {
    LOG_W() << "gpg reports a failure:" << status_s << args_s;
    handel->SetSuccess(false);
    return StatusLineError(args_s);
  }

  LOG_D() << "current state" << handel->CurrentStatus()
          << "gpg status: " << status_s << ", args: " << args_s;

  handel->SetPromptStatus(status_s, args_s);

  // Guard against a livelock: if our reply never satisfies GnuPG it keeps
  // re-prompting and gpgme_op_interact would never return. Abort cleanly so the
  // caller gets a failure instead of a hung process.
  if (handel->Stuck()) {
    LOG_W() << "gpg interaction appears stuck on prompt:" << status_s
            << ", args:" << args_s << "- aborting to avoid hang";
    handel->SetSuccess(false);
    return GPG_ERR_GENERAL;
  }

  AutomatonState next_state = handel->NextState(status_s, args_s);
  if (next_state == GpgAutomatonHandler::kAS_ERROR) {
    FLOG_D("handel next state caught error, abort...");
    handel->SetSuccess(false);
    return -1;
  }
  LOG_D() << "next state:" << next_state;

  // set state and preform action
  handel->SetStatus(next_state);
  GpgAutomatonHandler::Command cmd = handel->Action();

  LOG_D() << "next action, cmd:" << cmd;

  if (!cmd.isEmpty()) {
    auto btye_array = cmd.toUtf8();
    gpgme_io_write(fd, btye_array, btye_array.size());
    gpgme_io_write(fd, "\n", 1);
  } else if (status_s == "GET_LINE" &&
             (args_s == "keyedit.prompt" || args_s == "cardedit.prompt")) {
    // gpg is parked at the top-level edit menu and our state machine produced
    // no command. Returning GPG_ERR_FALSE would let gpgme inject a default
    // empty line, which just re-displays the menu and can livelock until
    // Stuck() trips. At this menu "quit" is always valid, so drive gpg out
    // cleanly instead -- it prevents the interaction from stalling here in the
    // first place.
    LOG_W() << "no command for" << args_s
            << "- sending quit to leave edit menu";
    gpgme_io_write(fd, "quit\n", 5);
  } else if (status_s.startsWith("GET_")) {
    // Some other prompt we have no answer for: fall back to gpgme's default
    // handling rather than guessing an (possibly invalid) response.
    return GPG_ERR_FALSE;
  }

  return GPG_ERR_NO_ERROR;
}

auto DoInteractImpl(OpenPGPContext& ctx_, const GpgKeyPtr& key, bool card_edit,
                    const QString& fpr,
                    AutomatonNextStateHandler next_state_handler,
                    AutomatonActionHandler action_handler, int flags,
                    int timeout_ms) -> std::tuple<GpgError, bool> {
  auto& g_ctx = GpgCtx(ctx_);
  gpgme_key_t p_key = key == nullptr ? nullptr : GpgmeKeyOf(*key);

  // Card edits may legitimately block for a long time (hardware / the user
  // touching the card), so we keep the original synchronous, unbounded call on
  // the shared default context.
  if (card_edit) {
    AutomatonHandelStruct handle(card_edit, fpr);
    handle.SetHandler(std::move(next_state_handler), std::move(action_handler));

    GpgData data_out;
    auto err =
        gpgme_op_interact(g_ctx.DefaultContext(), p_key, flags, InteratorCbFunc,
                          static_cast<void*>(&handle), data_out);
    return {err, handle.Success()};
  }

  // Key edits run on their OWN disposable context, never the shared default
  // one. The reason: a wedged gpgme_op_interact cannot always be cancelled.
  // Synchronous gpgme_cancel (see below) reaps the common case, but if even its
  // channel teardown fails to wake a sufficiently stuck gpg, we must abandon
  // the whole context. If that happened on the shared context, every later
  // operation on this channel would be poisoned. By isolating the interaction
  // we can discard the context on an un-cancellable timeout; the shared one
  // stays pristine.
  gpgme_ctx_t ctx = g_ctx.CreateDisposableContext();
  if (ctx == nullptr) return {GPG_ERR_GENERAL, false};

  // Run the interaction asynchronously and drive it ourselves so a gpgme
  // operation that blocks internally (the callback never re-fires) is still
  // bounded by a wall-clock deadline instead of hanging the caller.
  //
  // The handle and output buffer are heap-owned: on the unhappy path we abandon
  // (leak) them together with the context rather than free memory the gpgme
  // worker might still touch.
  auto handle = std::make_unique<AutomatonHandelStruct>(card_edit, fpr);
  handle->SetHandler(std::move(next_state_handler), std::move(action_handler));
  auto data_out = std::make_unique<GpgData>();

  auto err =
      gpgme_op_interact_start(ctx, p_key, flags, InteratorCbFunc,
                              static_cast<void*>(handle.get()), *data_out);
  if (err != GPG_ERR_NO_ERROR) {
    gpgme_release(ctx);
    return {err, false};
  }

  // Measure real wall-clock elapsed, not poll iterations: a single gpgme_wait
  // (or a callback it invokes) can take a while, so counting iterations would
  // undercount and let the deadline slip well past timeout_ms.
  //
  // While gpg waits for a passphrase the clock stands still: the user is
  // reading a prompt, in this process (inside the wait) or in the agent's
  // pinentry. A budget that ran on cancelled revocations whose prompt the user
  // took a while over. The backstop bounds even that.
  const auto start = std::chrono::steady_clock::now();
  const auto budget = std::chrono::milliseconds(timeout_ms);
  const auto backstop = start + budget +
                        std::chrono::milliseconds(
                            GpgAutomatonHandler::kPassphrasePromptTimeoutMs);
  auto deadline = start + budget;
  for (;;) {
    gpgme_error_t status = GPG_ERR_NO_ERROR;
    if (gpgme_wait(ctx, &status, 0) == ctx) {
      // Operation finished; status carries its result.
      gpgme_release(ctx);
      return {status, handle->Success()};
    }

    const auto now = std::chrono::steady_clock::now();
    if (handle->WaitingForPassphrase()) deadline = now + budget;
    if (now >= deadline || now >= backstop) break;

    std::this_thread::sleep_for(
        std::chrono::milliseconds(kInteractPollIntervalMs));
  }

  const auto waited_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                             std::chrono::steady_clock::now() - start)
                             .count();
  LOG_W() << "gpg key interaction timed out after" << waited_ms
          << "ms, cancelling...";

  // Use the SYNCHRONOUS gpgme_cancel here, not gpgme_cancel_async. Async cancel
  // only takes effect "the next time I/O occurs in the context" -- but a wedged
  // gpg is blocked at a prompt producing no I/O, so async cancel can never
  // fire. Synchronous cancel takes effect immediately by tearing down gpg's I/O
  // channels; closing the command/stdin pipe sends EOF to gpg, waking a process
  // blocked in read() so it exits and frees its keyring lock. We are not inside
  // gpgme_wait at this point (the poll loop above has exited), which the manual
  // requires for gpgme_cancel on the global event loop.
  gpgme_cancel(ctx);

  // Drain the cancellation so the disposable context can be released cleanly.
  // After a synchronous cancel this normally settles on the first poll.
  const auto drain_deadline = std::chrono::steady_clock::now() +
                              std::chrono::milliseconds(kInteractCancelDrainMs);
  for (;;) {
    gpgme_error_t status = GPG_ERR_NO_ERROR;
    if (gpgme_wait(ctx, &status, 0) == ctx) {
      // Cancellation settled; the context is idle again, free everything.
      gpgme_release(ctx);
      return {GPG_ERR_TIMEOUT, false};
    }

    if (std::chrono::steady_clock::now() >= drain_deadline) break;

    std::this_thread::sleep_for(
        std::chrono::milliseconds(kInteractPollIntervalMs));
  }

  // The operation refused to cancel within the drain window: gpg is wedged and
  // still holding its keyring lock, which would block every later edit on this
  // channel (gpg serialises edit sessions at the process level, below gpgme).
  // Release the disposable context to tear down the engine and kill the stuck
  // gpg child, freeing that lock. This is safe precisely because the context is
  // disposable -- the shared default context is never touched.
  //
  // The handle/data buffers are leaked (ownership released, memory kept alive)
  // rather than freed, in case gpgme_release() drives the callback one last
  // time during teardown: a small one-off leak beats a use-after-free.
  LOG_E() << "gpg interaction did not cancel within" << kInteractCancelDrainMs
          << "ms; releasing disposable context to kill the stuck gpg child";
  [[maybe_unused]] auto* leaked_handle = handle.release();
  [[maybe_unused]] auto* leaked_data = data_out.release();
  gpgme_release(ctx);
  return {GPG_ERR_TIMEOUT, false};
}

auto GpgAutomatonHandler::DoInteract(
    const GpgKeyPtr& key, AutomatonNextStateHandler next_state_handler,
    AutomatonActionHandler action_handler, int flags, int timeout_ms)
    -> std::tuple<GpgError, bool> {
  if (!GPG_CTX_MIN_SUPPORT()) return {GPG_ERR_NOT_SUPPORTED, false};

  assert(key != nullptr);
  if (key == nullptr) return {GPG_ERR_USER_1, false};

  return DoInteractImpl(ctx_, key, false, key->Fingerprint(),
                        std::move(next_state_handler),
                        std::move(action_handler), flags, timeout_ms);
}

auto GpgAutomatonHandler::DoCardInteract(
    const QString& serial_number, AutomatonNextStateHandler next_state_handler,
    AutomatonActionHandler action_handler) -> std::tuple<GpgError, bool> {
  if (!GPG_CTX_MIN_SUPPORT()) return {GPG_ERR_NOT_SUPPORTED, false};

  // timeout_ms is ignored on the card path (card edits run unbounded); pass the
  // default just to satisfy the signature.
  return DoInteractImpl(ctx_, nullptr, true, serial_number,
                        std::move(next_state_handler),
                        std::move(action_handler), GPGME_INTERACT_CARD,
                        kDefaultInteractTimeoutMs);
}

namespace {

/// What an edit-key dialogue ended with: gpg's error, or a general one when
/// it ended without saying why.
auto KeyEditResult(GpgError err, bool succ) -> GFError {
  if (err != GPG_ERR_NO_ERROR) return FromGpgError(err);
  return succ ? GFError{} : FromGpgError(gpg_error(GPG_ERR_GENERAL));
}

}  // namespace

auto GpgAutomatonHandler::DoRemoveItem(const GpgKeyPtr& key,
                                       const QString& select,
                                       const QString& command,
                                       const QString& okay) -> GFError {
  AutomatonNextStateHandler next_state_handler =
      [okay](AutomatonState state, const QString& status,
             const QString& args) -> AutomatonState {
    switch (state) {
      case kAS_START:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_SELECT;
        }
        return kAS_ERROR;
      case kAS_SELECT:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_COMMAND;
        }
        return kAS_ERROR;
      case kAS_COMMAND:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_QUIT;
        } else if (status == "GET_BOOL" && args == okay) {
          return kAS_REALLY_ULTIMATE;
        }
        return kAS_ERROR;
      case kAS_REALLY_ULTIMATE:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_QUIT;
        }
        return kAS_ERROR;
      case kAS_QUIT:
        if (status == "GET_BOOL" && args == "keyedit.save.okay") {
          return kAS_SAVE;
        }
        return kAS_ERROR;
      case kAS_ERROR:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_QUIT;
        }
        return kAS_ERROR;
      default:
        return kAS_ERROR;
    };
  };

  AutomatonActionHandler action_handler = [select, command](
                                              AutomatonHandelStruct& handler,
                                              AutomatonState state) -> QString {
    switch (state) {
      case kAS_SELECT:
        return select;
      case kAS_COMMAND:
        return command;
      case kAS_REALLY_ULTIMATE:
        return QString("Y");
      case kAS_QUIT:
        return QString("quit");
      case kAS_SAVE:
        handler.SetSuccess(true);
        return QString("Y");
      case kAS_START:
      case kAS_ERROR:
      default:
        return QString("");
    }
  };

  auto [err, succ] = DoInteract(key, next_state_handler, action_handler);
  return KeyEditResult(err, succ);
}

auto GpgAutomatonHandler::DoRevokeItem(const GpgKeyPtr& key,
                                       const QString& select,
                                       const QString& command,
                                       const QString& okay, int reason_code,
                                       const QString& reason_text) -> GFError {
  auto reason_text_lines = SecureCreateSharedObject<QStringList>(
      reason_text.split('\n', Qt::SkipEmptyParts));

  AutomatonNextStateHandler next_state_handler =
      [okay](AutomatonState state, const QString& status,
             const QString& args) -> AutomatonState {
    switch (state) {
      case kAS_START:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_SELECT;
        }
        return kAS_ERROR;
      case kAS_SELECT:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_COMMAND;
        }
        return kAS_ERROR;
      case kAS_COMMAND:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_QUIT;
        } else if (status == "GET_BOOL" && args == okay) {
          return kAS_REALLY_ULTIMATE;
        }
        return kAS_ERROR;
      case kAS_REASON_CODE:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_QUIT;
        } else if (status == "GET_LINE" &&
                   args == "ask_revocation_reason.text") {
          return kAS_REASON_TEXT;
        }
        return kAS_ERROR;
      case kAS_REASON_TEXT:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_QUIT;
        } else if (status == "GET_LINE" &&
                   args == "ask_revocation_reason.text") {
          return kAS_REASON_TEXT;
        } else if (status == "GET_BOOL" &&
                   args == "ask_revocation_reason.okay") {
          return kAS_REALLY_ULTIMATE;
        }
        return kAS_ERROR;
      case kAS_REALLY_ULTIMATE:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_QUIT;
        } else if (status == "GET_LINE" &&
                   args == "ask_revocation_reason.code") {
          return kAS_REASON_CODE;
        }
        return kAS_ERROR;
      case kAS_QUIT:
        if (status == "GET_BOOL" && args == "keyedit.save.okay") {
          return kAS_SAVE;
        }
        return kAS_ERROR;
      case kAS_ERROR:
        if (status == "GET_LINE" && args == "keyedit.prompt") {
          return kAS_QUIT;
        }
        return kAS_ERROR;
      default:
        return kAS_ERROR;
    };
  };

  AutomatonActionHandler action_handler =
      [select, command, reason_code, reason_text_lines](
          AutomatonHandelStruct& handler, AutomatonState state) -> QString {
    switch (state) {
      case kAS_SELECT:
        return select;
      case kAS_COMMAND:
        return command;
      case kAS_REASON_CODE:
        return QString::number(reason_code);
      case kAS_REASON_TEXT:
        return reason_text_lines->isEmpty()
                   ? QString("")
                   : QString(reason_text_lines->takeFirst().toUtf8());
      case kAS_REALLY_ULTIMATE:
        return QString("Y");
      case kAS_QUIT:
        return QString("quit");
      case kAS_SAVE:
        handler.SetSuccess(true);
        return QString("Y");
      case kAS_START:
      case kAS_ERROR:
      default:
        return QString("");
    }
  };

  auto [err, succ] = DoInteract(key, next_state_handler, action_handler);
  return KeyEditResult(err, succ);
}

void GpgAutomatonHandler::AutomatonHandelStruct::NoteStatus(
    const QString& status) {
  // gpg announces a passphrase request, and the agent putting up its prompt,
  // before it blocks on the answer; the next status line comes after it.
  waiting_for_passphrase_ =
      status == "NEED_PASSPHRASE" || status == "NEED_PASSPHRASE_SYM" ||
      status == "NEED_PASSPHRASE_PIN" || status == "PINENTRY_LAUNCHED";
}

auto GpgAutomatonHandler::AutomatonHandelStruct::WaitingForPassphrase() const
    -> bool {
  return waiting_for_passphrase_;
}

auto GpgAutomatonHandler::AutomatonHandelStruct::NextState(QString gpg_status,
                                                           QString args)
    -> AutomatonState {
  return next_state_handler_(current_state_, std::move(gpg_status),
                             std::move(args));
}

void GpgAutomatonHandler::AutomatonHandelStruct::SetHandler(
    AutomatonNextStateHandler next_state_handler,
    AutomatonActionHandler action_handler) {
  next_state_handler_ = std::move(next_state_handler);
  action_handler_ = std::move(action_handler);
}

auto GpgAutomatonHandler::AutomatonHandelStruct::CurrentStatus() const
    -> AutomatonState {
  return current_state_;
}

void GpgAutomatonHandler::AutomatonHandelStruct::SetStatus(
    AutomatonState next_state) {
  current_state_ = next_state;
}

auto GpgAutomatonHandler::AutomatonHandelStruct::Action() -> Command {
  return action_handler_(*this, current_state_);
}

void GpgAutomatonHandler::AutomatonHandelStruct::SetSuccess(bool success) {
  success_ = success;
}

auto GpgAutomatonHandler::AutomatonHandelStruct::Success() const -> bool {
  return success_;
}
auto GpgAutomatonHandler::AutomatonHandelStruct::KeyFpr() const -> QString {
  return card_edit_ ? "" : id_;
}

GpgAutomatonHandler::AutomatonHandelStruct::AutomatonHandelStruct(
    bool card_edit, QString id)
    : card_edit_(card_edit), id_(std::move(id)) {}

auto GpgAutomatonHandler::AutomatonHandelStruct::PromptStatus() const
    -> std::tuple<QString, QString> {
  return {prompt_status_, prompt_args_};
}

void GpgAutomatonHandler::AutomatonHandelStruct::SetPromptStatus(QString status,
                                                                 QString args) {
  if (status == prompt_status_ && args == prompt_args_) {
    ++prompt_repeat_count_;
  } else {
    prompt_repeat_count_ = 0;
  }
  ++prompt_total_count_;

  prompt_status_ = std::move(status);
  prompt_args_ = std::move(args);
}

auto GpgAutomatonHandler::AutomatonHandelStruct::Stuck() const -> bool {
  return prompt_repeat_count_ >= kMaxConsecutiveSamePrompts ||
         prompt_total_count_ >= kMaxTotalPrompts;
}

auto GpgAutomatonHandler::AutomatonHandelStruct::SerialNumber() const
    -> QString {
  return card_edit_ ? id_ : "";
}

void GpgAutomatonHandler::AutomatonHandelStruct::SetKeyConsiderIdMatched(
    bool matched) {
  key_consider_id_matched_ = matched;
}

auto GpgAutomatonHandler::AutomatonHandelStruct::KeyConsiderIdMatched() const
    -> bool {
  return key_consider_id_matched_;
}
}  // namespace GpgFrontend