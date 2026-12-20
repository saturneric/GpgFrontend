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

#include <chrono>
#include <mutex>

#include "core/function/openpgp/OpenPGPContext.h"
#include "core/typedef/GpgErrorTypedef.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

class GF_CORE_EXPORT GpgAssuanHelper
    : public SingletonFunctionObject<GpgAssuanHelper> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  /**
   * @brief Whether a command failed because its cached connection can no
   * longer be used, so a fresh one is worth one more try: a broken pipe or,
   * on Windows, an I/O error from either the transport or the component, or
   * the transport finding the socket closed (end of file).
   *
   * @param err the transport error
   * @param op_err the component's own error for the command
   */
  static auto IsLostConnection(GpgError err, GpgError op_err) -> bool;

  struct AssuanCallbackContext;

  using DataCallback =
      std::function<gpg_error_t(QSharedPointer<AssuanCallbackContext>)>;
  using InqueryCallback =
      std::function<gpg_error_t(QSharedPointer<AssuanCallbackContext>)>;
  using StatusCallback =
      std::function<gpg_error_t(QSharedPointer<AssuanCallbackContext>)>;

  struct AssuanCallbackContext {
    GpgAssuanHelper* self;
    GpgComponentType component_type;
    gpgme_ctx_t ctx;

    QByteArray buffer;
    QString status;
    QString status_args;
    QString inquery_name;
    QString inquery_args;

    DataCallback data_cb;
    InqueryCallback inquery_cb;
    StatusCallback status_cb;
  };

  /**
   * @brief Construct a new Gpg Assuan Helper object
   *
   * @param channel
   */
  explicit GpgAssuanHelper(int channel);

  /**
   * @brief Destroy the Gpg Assuan Helper object
   *
   */
  ~GpgAssuanHelper();

  /**
   * @brief Connect to the Assuan socket of a GnuPG component, starting it if
   * needed.
   *
   * @return GPG_ERR_NO_ERROR (0) on success, otherwise the error
   */
  auto ConnectToSocket(GpgComponentType) -> GpgError;

  /**
   * @brief Send an Assuan command to a component, connecting first if needed.
   *
   * @param type the component (gpg-agent, dirmngr, ...)
   * @param command the command line
   * @param data_cb called for each data line
   * @param inquery_cb called for each inquiry
   * @param status_cb called for each status line
   * @return GPG_ERR_NO_ERROR (0) on success, otherwise the error
   */
  auto SendCommand(GpgComponentType type, const QString& command,
                   DataCallback data_cb, InqueryCallback inquery_cb,
                   StatusCallback status_cb) -> GpgError;

  /**
   * @brief Send a command and collect its status lines.
   *
   * @param type the component
   * @param command the command line
   * @return the error (0 on success) and the status lines
   */
  auto SendStatusCommand(GpgComponentType type, const QString& command)
      -> std::tuple<GpgError, QStringList>;

  /**
   * @brief Send a command and collect its data lines.
   *
   * @param type the component
   * @param command the command line
   * @return the error (0 on success) and the data lines
   */
  auto SendDataCommand(GpgComponentType type, const QString& command)
      -> std::tuple<GpgError, QStringList>;

  /**
   * @brief
   *
   */
  void ResetAllConnections();

 private:
  OpenPGPContext& ctx_ =
      OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel());

  /// Guards ctx_map_, connect_failures_ and every transaction on a cached
  /// connection: one helper serves the GUI thread and the task runners, and a
  /// gpgme context is not safe to use from two threads at once. Recursive
  /// because connecting sends the pinentry OPTION commands on the connection
  /// it has just made.
  std::recursive_mutex mutex_;

  QMap<GpgComponentType, QSharedPointer<struct gpgme_context>> ctx_map_;
  QString gpgconf_path_;

  /// Only successes were ever remembered, so a component that could not be
  /// reached was retried from scratch on every single call -- each retry
  /// spawning gpgconf and blocking the calling thread, which is the GUI thread
  /// for most callers. One unreachable agent turned into hundreds of stalls.
  /// These remember the failure instead, until the deadline passes.
  struct ConnectFailure {
    GpgError err = GPG_ERR_NO_ERROR;
    std::chrono::steady_clock::time_point retry_after;
    std::chrono::milliseconds backoff{0};
  };
  QMap<GpgComponentType, ConnectFailure> connect_failures_;

  /**
   * @brief
   *
   * @param type
   */
  void launch_component(GpgComponentType type);

  /**
   * @brief Remember that connecting failed, and when it may be tried again.
   *
   * The delay escalates so a genuinely transient restart still recovers
   * quickly while a permanently broken environment stops costing anything.
   *
   * @param type the component that could not be reached
   * @param err the error to replay until the deadline passes
   * @return @p err, so callers can return it directly
   */
  auto record_connect_failure(GpgComponentType type, GpgError err) -> GpgError;

  /**
   * @brief Send a command, bounding reconnection attempts.
   *
   * @param depth how many times this call has already reconnected
   */
  auto send_command(GpgComponentType type, const QString& command,
                    const DataCallback& data_cb,
                    const InqueryCallback& inquery_cb,
                    const StatusCallback& status_cb, int depth) -> GpgError;

  /**
   * @brief Forward the pinentry environment (tty, display, ...) to gpg-agent.
   *
   * gpg-agent launches pinentry using the tty/display of the connection that
   * asks for a passphrase. `gpg` sends these options before any passphrase-
   * driven command; a private Assuan connection must do the same, or pinentry
   * has nowhere to appear and fails with "Inappropriate ioctl for device".
   *
   * @param type target component (only kGPG_AGENT drives pinentry)
   */
  void update_pinentry_environment(GpgComponentType type);

  /**
   * @brief
   *
   * @param type
   * @return QString
   */
  static auto component_type_to_q_string(GpgComponentType type) -> QString;

  /**
   * @brief
   *
   * @param opaque
   * @param buffer
   * @param length
   * @return gpgme_error_t
   */
  static auto simple_data_callback(void* opaque, const void* buffer,
                                   size_t length) -> gpgme_error_t;

  /**
   * @brief
   *
   * @param opaque
   * @param buffer
   * @param length
   * @return gpgme_error_t
   */
  static auto default_data_callback(void* opaque, const void* buffer,
                                    size_t length) -> gpgme_error_t;

  /**
   * @brief
   *
   * @param opaque
   * @param status
   * @return gpgme_error_t
   */
  static auto default_status_callback(void* opaque, const char* status,
                                      const char* args) -> gpgme_error_t;

  /**
   * @brief
   *
   * @param opaque
   * @param inquery
   * @return gpgme_error_t
   */
  static auto default_inquery_callback(void* opaque, const char* name,
                                       const char* args, gpgme_data_t* r_data)
      -> gpgme_error_t;
};

};  // namespace GpgFrontend