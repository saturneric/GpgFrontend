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

#include "core/function/basic/GpgFunctionObject.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/typedef/GFError.h"
#include "core/typedef/GpgErrorTypedef.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

class GF_CORE_EXPORT GpgAutomatonHandler
    : public SingletonFunctionObject<GpgAutomatonHandler> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  using Command = QString;
  using AutomatonState = enum {
    kAS_START,
    kAS_SELECT,
    kAS_COMMAND,
    kAS_VALUE,
    kAS_ADMIN,
    kAS_REASON_CODE,
    kAS_REASON_TEXT,
    kAS_REALLY_ULTIMATE,
    kAS_SAVE,
    kAS_INFO,
    kAS_ERROR,
    kAS_QUIT,
  };

  struct AutomatonHandelStruct;

  using AutomatonActionHandler =
      std::function<Command(AutomatonHandelStruct&, AutomatonState)>;
  using AutomatonNextStateHandler =
      std::function<AutomatonState(AutomatonState, QString, QString)>;

  // Exported on its own: the class's export reaches a nested struct with ELF
  // visibility, but not with a Windows DLL export.
  struct GF_CORE_EXPORT AutomatonHandelStruct {
    explicit AutomatonHandelStruct(bool card_edit, QString id);

    auto NextState(QString gpg_status, QString args) -> AutomatonState;
    auto Action() -> Command;

    void SetStatus(AutomatonState next_state);
    void SetSuccess(bool success);
    void SetKeyConsiderIdMatched(bool matched);
    void SetPromptStatus(QString status, QString args);
    void SetHandler(AutomatonNextStateHandler next_state_handler,
                    AutomatonActionHandler action_handler);

    [[nodiscard]] auto CurrentStatus() const -> AutomatonState;
    [[nodiscard]] auto Success() const -> bool;
    [[nodiscard]] auto KeyConsiderIdMatched() const -> bool;
    [[nodiscard]] auto KeyFpr() const -> QString;
    [[nodiscard]] auto SerialNumber() const -> QString;
    [[nodiscard]] auto PromptStatus() const -> std::tuple<QString, QString>;

    /**
     * @brief Whether the interaction looks stuck and should be aborted.
     *
     * Returns true when GnuPG keeps re-issuing the same prompt because our
     * reply never satisfies it (e.g. an out-of-range value that gpg rejects
     * and re-asks), or when the total number of prompts exceeds a sane cap.
     * Without this, gpgme_op_interact would spin/block forever.
     */
    [[nodiscard]] auto Stuck() const -> bool;

    /**
     * @brief Note gpg's latest status line, @p status being its keyword.
     */
    void NoteStatus(const QString& status);

    /// Whether gpg's latest word was that it needs a passphrase: the user is
    /// answering a prompt, in this process or in the agent's pinentry, and
    /// gpg is waiting for them rather than stuck.
    [[nodiscard]] auto WaitingForPassphrase() const -> bool;

   private:
    AutomatonState current_state_ = kAS_START;
    AutomatonNextStateHandler next_state_handler_;
    AutomatonActionHandler action_handler_;
    /// Set by a table once gpg took the change (it saved, or a card answered
    /// the command): gpg ends a dialogue whose command it refused, or that
    /// changed nothing, without an error of its own.
    bool success_ = false;
    bool card_edit_;
    bool key_consider_id_matched_ = false;
    QString id_;
    QString prompt_status_;
    QString prompt_args_;
    int prompt_repeat_count_ = 0;
    int prompt_total_count_ = 0;
    bool waiting_for_passphrase_ = false;
  };

  /**
   * @brief Construct a new Gpg Key Manager object
   *
   * @param channel
   */
  explicit GpgAutomatonHandler(
      int channel = SingletonFunctionObject::GetDefaultChannel());

  // Default wall-clock budget (ms) for a non-card key-edit interaction before
  // the watchdog cancels it. Time the user spends on a passphrase prompt is not
  // counted. Generous on purpose; exposed so callers (and tests) can override
  // it with a tighter bound.
  static constexpr int kDefaultInteractTimeoutMs = 30000;

  // How long passphrase prompts may hold an interaction up in all. The user is
  // reading and typing, which takes far longer than gpg ever needs to answer.
  static constexpr int kPassphrasePromptTimeoutMs = 10 * 60 * 1000;

  /**
   * @brief
   *
   * @param key
   * @param next_state_handler
   * @param action_handler
   * @param flags
   * @param timeout_ms wall-clock budget before the watchdog cancels the
   *        interaction; ignored for card edits (see DoCardInteract).
   * @return true
   * @return false
   */
  auto DoInteract(const GpgKeyPtr& key,
                  AutomatonNextStateHandler next_state_handler,
                  AutomatonActionHandler action_handler, int flags = 0,
                  int timeout_ms = kDefaultInteractTimeoutMs)
      -> std::tuple<GpgError, bool>;

  /**
   * @brief
   *
   * @param next_state_handler
   * @param action_handler
   * @return true
   * @return false
   */
  auto DoCardInteract(const QString& serial_number,
                      AutomatonNextStateHandler next_state_handler,
                      AutomatonActionHandler action_handler)
      -> std::tuple<GpgError, bool>;

  /**
   * @brief Remove one part of a key through gpg's edit menu, and save.
   *
   * The dialogue is: @p select, @p command, "Y" to the @p okay question,
   * then quit and save. Deleting a subkey and deleting a user ID differ only
   * in these three words.
   *
   * @param key the key being edited
   * @param select the menu line choosing the part, e.g. "key 1" or "uid 2"
   * @param command the edit command, e.g. "delkey" or "deluid"
   * @param okay the GET_BOOL question gpg confirms the command with
   */
  auto DoRemoveItem(const GpgKeyPtr& key, const QString& select,
                    const QString& command, const QString& okay) -> GFError;

  /**
   * @brief Revoke one part of a key through gpg's edit menu, and save.
   *
   * The dialogue is: @p select, @p command, "Y" to the @p okay question,
   * then the revocation reason (its code, the lines of its text, "Y"), quit
   * and save. Revoking a subkey and revoking a user ID differ only in the
   * first three words.
   *
   * @param key the key being edited
   * @param select the menu line choosing the part, e.g. "key 1" or "uid 2"
   * @param command the edit command, e.g. "revkey" or "revuid"
   * @param okay the GET_BOOL question gpg confirms the command with
   * @param reason_code the revocation reason code gpg asks for
   * @param reason_text the reason's text, one answer per non-empty line
   */
  auto DoRevokeItem(const GpgKeyPtr& key, const QString& select,
                    const QString& command, const QString& okay,
                    int reason_code, const QString& reason_text) -> GFError;

 private:
  OpenPGPContext& ctx_ =
      OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel());  ///<
};

using AutomatonNextStateHandler =
    GpgAutomatonHandler::AutomatonNextStateHandler;
using AutomatonState = GpgAutomatonHandler::AutomatonState;
using AutomatonActionHandler = GpgAutomatonHandler::AutomatonActionHandler;
using AutomatonHandelStruct = GpgAutomatonHandler::AutomatonHandelStruct;

/**
 * @brief gpgme's interact callback for the edit dialogues: one status line
 * from gpg, answered through @p fd when it is a prompt. Exported for the
 * tests, which feed it recorded lines.
 *
 * @param handle the dialogue's AutomatonHandelStruct
 */
auto GF_CORE_EXPORT InteratorCbFunc(void* handle, const char* status,
                                    const char* args, int fd) -> gpgme_error_t;

}  // namespace GpgFrontend