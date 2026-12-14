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

#include <optional>
#include <utility>

#include "core/function/GlobalSettingStation.h"
#include "core/function/basic/GpgFunctionObject.h"
#include "core/model/GFBuffer.h"
#include "core/profile/ProfileSession.h"

namespace GpgFrontend {

/**
 * @brief Singleton operator for storing and retrieving encrypted data objects.
 *
 * Provides key-by-name and reference-based access to data objects persisted on
 * disk. JSON and raw binary variants are both supported. All objects are
 * encrypted with a per-object key derived from the application's secure key
 * material via libsodium (XChaCha20-Poly1305).
 */
class GF_CORE_EXPORT DataObjectOperator
    : public SingletonFunctionObject<DataObjectOperator> {
 public:
  /**
   * @brief Construct and initialise the operator, loading key material from
   * GlobalSettingStation.
   *
   * @param channel singleton channel identifier
   */
  explicit DataObjectOperator(
      int channel = SingletonFunctionObject::GetDefaultChannel());

  /**
   * @brief Encrypt and store a JSON document on disk under the given key.
   *
   * @param key logical name used to derive the storage reference
   * @param value JSON document to encrypt and store
   * @return hex-encoded reference string to the stored object, or empty on
   * failure
   */
  auto StoreDataObj(const QString &key, const QJsonDocument &value) -> QString;

  /**
   * @brief Decrypt and retrieve a JSON data object by logical key name.
   *
   * @param key logical name identifying the stored object
   * @return decrypted JSON document, or empty if not found, decryption fails
   * or the content is not valid JSON
   */
  auto GetDataObject(const QString &key) -> std::optional<QJsonDocument>;

  /**
   * @brief Decrypt and retrieve a JSON data object by its hex-encoded
   * reference.
   *
   * @param ref hex-encoded 64-character reference string
   * @return decrypted JSON document, or empty if not found or decryption fails
   */
  auto GetDataObjectByRef(const QString &ref) -> std::optional<QJsonDocument>;

  /**
   * @brief Encrypt and store raw binary data on disk under the given key.
   *
   * @param key logical name used to derive the storage reference
   * @param value binary data to encrypt and store
   * @return hex-encoded reference string to the stored object, or empty on
   * failure
   */
  auto StoreSecDataObj(const QString &key, const GFBuffer &value) -> QString;

  /**
   * @brief Decrypt and retrieve a raw binary data object by logical key name.
   *
   * @param key logical name identifying the stored object
   * @return decrypted data buffer, or empty if not found or decryption fails
   */
  auto GetSecDataObject(const QString &key) -> GFBufferOrNone;

  /**
   * @brief Decrypt and retrieve a raw binary data object by its hex-encoded
   * reference.
   *
   * @param ref hex-encoded 64-character reference string
   * @return decrypted data buffer, or empty if not found or decryption fails
   */
  auto GetSecDataObjectByRef(const QString &ref) -> GFBufferOrNone;

  /**
   * @brief Delete the stored data object backing the given logical key name.
   *
   * Removing the in-memory value alone is not enough: callers that clear a
   * cached secret must also drop it from disk, otherwise it is reloaded on the
   * next start.
   *
   * @param key logical name identifying the stored object
   * @return true if the object was deleted or did not exist; false on an I/O
   * error, for an empty @p key, or when this session holds no key to name
   * objects with
   */
  auto RemoveDataObj(const QString &key) -> bool;

  /**
   * @brief Report whether a stored object backs the given logical key name.
   *
   * Existence is deliberately separate from readability. A failed load answers
   * two very different questions with the same empty result: "there are no
   * settings yet" (first start) and "the settings are there but this session's
   * key cannot open them". Callers that are about to overwrite need to tell
   * those apart, because only the second case would destroy user data.
   *
   * @param key logical name identifying the stored object
   * @return true if an object file exists for @p key, regardless of whether it
   * can be decrypted. False also for an empty @p key and when this session
   * holds no key: object names are derived from the profile's root key, so
   * with another root key the same name points at a different file and an
   * object made under the old key is not found.
   */
  auto HasDataObj(const QString &key) -> bool;

  /**
   * @brief The storage name and sealed bytes a data object would have, without
   * writing it.
   *
   * For the one caller that needs an object it is not storing: a profile
   * package carries a rewritten copy of a data object -- key database paths in
   * the portable `@profile/` form rather than this machine's absolute ones --
   * while the sender's own copy stays exactly as it is. Regenerating what
   * travels is the same thing the package already does for `config.ini`, and
   * it is the only way to do it without briefly writing somebody else's
   * version of their own settings over theirs.
   *
   * The name is HMAC-SHA256 of @p key under the profile's own key, and that
   * key travels inside the package, so the recipient derives the identical
   * file name and reads the object back as its own.
   *
   * @param key logical name the object would be stored under
   * @param value JSON document to seal
   * @return the hex reference and the bytes that belong at
   * `data_objs/<reference>`, or nothing if the key material is unavailable or
   * the sealing failed
   */
  auto SealDataObjForPackage(const QString &key, const QJsonDocument &value)
      -> std::optional<std::pair<QString, GFBuffer>>;

 private:
  ProfileAccessor &store_ =
      ProfileSession::Instance().Accessor();  ///< Where objects are kept
  ProfileSecureKeyManager &key_mgr_ =
      ProfileSession::Instance().Keys();  ///< Owner of all key material
  GFBuffer l_key_;                        ///< The profile's own key
  GFBuffer key_;                          ///< Active key
  GFBuffer key_id_;                       ///< Active key Id

  /**
   * @brief Derive the binary storage reference for the given object name.
   *
   * Computes HMAC-SHA256 of @p obj_name under the profile's root key (l_key_).
   * If @p obj_name is empty, a cryptographically random reference is
   * generated instead, or none when no random data can be had.
   *
   * @param obj_name logical object name, or empty to generate a random
   * reference
   * @return binary reference (HMAC-SHA256 digest)
   */
  auto get_object_ref(const QString &obj_name) -> GFBuffer;

  /**
   * @brief Read and decrypt a binary data object from disk using its reference.
   *
   * @param ref binary reference identifying the stored object
   * @return decrypted data buffer, or empty on failure
   */
  auto read_decr_object(const GFBuffer &ref) -> GFBufferOrNone;

  /**
   * @brief Encrypt a value and write it to disk at the path derived from the
   * reference.
   *
   * @param ref binary reference identifying the storage location
   * @param value binary data to encrypt and store
   * @return hex-encoded reference string, or empty on failure
   */
  auto write_encr_object(const GFBuffer &ref, const GFBuffer &value) -> QString;

  /**
   * @brief Encrypt a value into the exact bytes a stored object is made of.
   *
   * Split out of write_encr_object() so that what a package carries and what
   * lands on disk cannot drift apart: both go through here.
   *
   * @param ref binary reference the object key is derived from
   * @param value binary data to encrypt
   * @return the on-disk representation (key id followed by ciphertext), or
   * empty on failure
   */
  auto seal_object(const GFBuffer &ref, const GFBuffer &value)
      -> GFBufferOrNone;

  /**
   * @brief Read, decrypt, and parse a JSON data object from disk using its
   * reference.
   *
   * @param ref binary reference identifying the stored object
   * @return parsed JSON document, or empty on failure
   */
  auto read_decr_json_object(const GFBuffer &ref)
      -> std::optional<QJsonDocument>;
};

/**
 * @brief Whether missing-key objects look like a broken application key rather
 * than a set of orphans.
 *
 * A single healthy object from an earlier session proves the key set still
 * opens what was written before, so anything else that cannot find its key
 * really is an orphan and may be collected. Zero such objects alongside
 * missing-key ones means the key set changed underneath us -- the objects are
 * fine and it is the key that is wrong. Collecting then deletes a working
 * profile. Objects the running session wrote do not count: the application
 * writes some on every start, under whatever key is active.
 *
 * The asymmetry decides the tie: refusing to collect leaks a few kilobytes,
 * collecting wrongly destroys every setting the user has. A lone orphan on an
 * otherwise empty profile is therefore kept, deliberately.
 *
 * @param ok objects from earlier sessions that decrypted successfully
 * @param missing_key objects referencing a key id we do not hold
 */
auto GF_CORE_EXPORT IsWholesaleKeyFailure(int ok, int missing_key) -> bool;

/**
 * @brief What one run of the data object collector found and did.
 */
struct DataObjectGCReport {
  int total = 0;
  int ok = 0;
  int ok_from_earlier_sessions = 0;  ///< healthy and older than this session
  int invalid_name = 0;
  int missing_key = 0;
  int decrypt_failed = 0;
  int file_too_small = 0;
  int read_failed = 0;
  int invalid_json = 0;
  int quarantined = 0;
  int deleted = 0;
  bool key_set_suspect = false;  ///< collection of missing-key objects held
};

#ifdef GF_BUILD_TESTS
/**
 * @brief Run the data object collector over @p objects_dir.
 *
 * Its quarantine folder and state file sit beside @p objects_dir, as they do
 * beside the profile's own. Keys are looked up in the open profile session.
 *
 * @param objects_dir the folder holding the objects
 * @param high_security the stricter policy of secure level 2 and above
 * @param session_start objects written since then do not vouch for the keys
 * @param now the time grace periods are measured against
 */
auto GF_CORE_EXPORT RunDataObjectGCForTesting(const QString &objects_dir,
                                              bool high_security,
                                              const QDateTime &session_start,
                                              const QDateTime &now)
    -> DataObjectGCReport;
#endif

/**
 * @brief Whether a file in the data object directory is a save still under way.
 *
 * Objects are written atomically: QSaveFile writes "<ref>.<random>" beside the
 * object and renames it over "<ref>" on commit. A collector that takes such a
 * file for a badly named object moves it away under the writer, whose commit
 * then fails -- seen on a slow phone emulator, possible anywhere. A fresh one
 * is left alone; one older than @p window_secs is what a crash left behind,
 * and stays the collector's to clean up.
 *
 * @param name the file's name
 * @param modified when it was last written
 * @param now the time to measure against
 * @param window_secs how long a save may take, at most
 */
auto GF_CORE_EXPORT IsDataObjectSaveInFlight(const QString &name,
                                             const QDateTime &modified,
                                             const QDateTime &now,
                                             qint64 window_secs = 3600) -> bool;

}  // namespace GpgFrontend
