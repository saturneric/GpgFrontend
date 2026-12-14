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

#include "core/function/openpgp/OpenPGPContext.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/**
 * @brief Whether a new User ID may be made of @p name and @p comment: a name
 * is required, and neither may hold what would break the "Name (comment)
 * <email>" form. The rule for every engine, adding a User ID or generating a
 * key.
 *
 * @return OK, or kINVALID_VALUE
 */
auto GF_CORE_EXPORT CheckUserIdComponents(const QString& name,
                                          const QString& comment) -> GFError;

/**
 * @brief Singleton for user ID (UID) management operations on OpenPGP keys.
 *
 * Provides adding, deleting, revoking, and setting the primary UID on a key.
 */
class GF_CORE_EXPORT UserIdOperation
    : public SingletonFunctionObject<UserIdOperation> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  /**
   * @brief Construct the operation handler for the given singleton channel.
   *
   * @param channel singleton channel identifier
   */
  explicit UserIdOperation(
      int channel = SingletonFunctionObject::GetDefaultChannel());

  /**
   * @brief Add a new user ID to the given key using a pre-formatted UID string.
   *
   * @param key target key pair
   * @param uid user ID string in "Name (Comment) <email>" format
   * @return true on success
   */
  auto AddUID(const GpgKeyPtr& key, const QString& uid) -> bool;

  /**
   * @brief Add a new user ID to the given key from individual
   * name/comment/email components.
   *
   * @param key target key pair
   * @param name display name
   * @param comment optional comment string
   * @param email email address
   * @return true on success
   */
  auto AddUID(const GpgKeyPtr& key, const QString& name, const QString& comment,
              const QString& email) -> bool;

  /**
   * @brief Delete a user ID from the given key.
   *
   * @param key key to modify
   * @param uid user ID string identifying the UID to delete
   * @return true on success
   */
  auto DeleteUID(const GpgKeyPtr& key, const QString& uid) -> bool;

  /**
   * @brief Revoke a user ID on the given key.
   *
   * @param key key to modify
   * @param uid user ID string identifying the UID to revoke
   * @param reason_code revocation reason code
   * @param reason_text human-readable reason description
   * @return true on success
   */
  auto RevokeUID(const GpgKeyPtr& key, const QString& uid, int reason_code,
                 const QString& reason_text) -> bool;

  /**
   * @brief Set the given user ID as the primary UID of the key.
   *
   * @param key target key pair
   * @param uid user ID string to promote as primary
   * @return true on success
   */
  auto SetPrimaryUID(const GpgKeyPtr& key, const QString& uid) -> bool;

  /**
   * @brief AddUID() with the engine's own error: a wrong passphrase reads
   * as one (kBAD_PASSPHRASE), a cancelled prompt as cancelled, a malformed
   * name or comment as kINVALID_VALUE.
   */
  auto AddUIDSync(const GpgKeyPtr& key, const QString& uid) -> GFError;
  auto AddUIDSync(const GpgKeyPtr& key, const QString& name,
                  const QString& comment, const QString& email) -> GFError;

  /// DeleteUID() with the engine's own error.
  auto DeleteUIDSync(const GpgKeyPtr& key, const QString& uid) -> GFError;

  /// RevokeUID() with the engine's own error.
  auto RevokeUIDSync(const GpgKeyPtr& key, const QString& uid, int reason_code,
                     const QString& reason_text) -> GFError;

  /// SetPrimaryUID() with the engine's own error.
  auto SetPrimaryUIDSync(const GpgKeyPtr& key, const QString& uid) -> GFError;

  /**
   * @brief Asynchronously add a new user ID from individual components.
   *
   * Runs the operation on the GPG task runner so the caller's thread stays
   * responsive (e.g. to show a waiting dialog). The callback is delivered on
   * the calling thread with GPG_ERR_NO_ERROR on success.
   *
   * @param key target key pair
   * @param name display name
   * @param comment optional comment string
   * @param email email address
   * @param cb callback invoked on completion with (GFError, DataObjectPtr)
   */
  void AddUID(const GpgKeyPtr& key, const QString& name, const QString& comment,
              const QString& email, const GFOperationCallback& cb);

  /**
   * @brief Asynchronously delete a user ID from the given key.
   *
   * @param key key to modify
   * @param uid user ID string identifying the UID to delete
   * @param cb callback invoked on completion with (GFError, DataObjectPtr)
   */
  void DeleteUID(const GpgKeyPtr& key, const QString& uid,
                 const GFOperationCallback& cb);

  /**
   * @brief Asynchronously revoke a user ID on the given key.
   *
   * @param key key to modify
   * @param uid user ID string identifying the UID to revoke
   * @param reason_code revocation reason code
   * @param reason_text human-readable reason description
   * @param cb callback invoked on completion with (GFError, DataObjectPtr)
   */
  void RevokeUID(const GpgKeyPtr& key, const QString& uid, int reason_code,
                 const QString& reason_text, const GFOperationCallback& cb);

  /**
   * @brief Asynchronously set the given user ID as the primary UID.
   *
   * @param key target key pair
   * @param uid user ID string to promote as primary
   * @param cb callback invoked on completion with (GFError, DataObjectPtr)
   */
  void SetPrimaryUID(const GpgKeyPtr& key, const QString& uid,
                     const GFOperationCallback& cb);

 private:
  // OpenPGP context for this channel.
  OpenPGPContext& ctx_ =
      OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel());
};

}  // namespace GpgFrontend
