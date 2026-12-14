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
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/**
 * @brief Index the keys that more than one key pair of @p keys carries.
 *
 * Each such key is listed under its fingerprint and its key ID, with every
 * key pair carrying it, sorted by primary fingerprint. A key pair's primary
 * counts too, so a primary claimed as another key pair's subkey is found.
 * Additional decryption subkeys (ADSK) are left out: they are another
 * holder's key by design.
 *
 * @param keys the key pairs of one key database
 * @return shared key ID or fingerprint -> the key pairs carrying it
 */
auto GF_CORE_EXPORT IndexKeysSharedByKeyPairs(const GpgKeyPtrList& keys)
    -> QHash<QString, GpgKeyPtrList>;

/**
 * @brief Add @p key to a key search index, the one rule every engine follows.
 *
 * The key pair goes in under its key ID and fingerprint, then each subkey
 * under its own: not the primary again, not an additional decryption subkey
 * (ADSK), and not over an ID already present, so a primary wins a collision.
 *
 * @param index key ID or fingerprint -> key, filled in place
 * @param key the key pair to add
 */
void GF_CORE_EXPORT IndexKeyForSearch(QMap<QString, GpgAbstractKeyPtr>& index,
                                      const GpgKeyPtr& key);

/**
 * @brief Singleton repository for GPG keys on a given channel.
 *
 * Provides cached lookups by key ID or fingerprint for primary keys, public
 * keys, and subkeys. The cache can be flushed to force a reload from the
 * underlying key database.
 */
class GF_CORE_EXPORT GpgKeyRepository
    : public SingletonFunctionObject<GpgKeyRepository> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  /**
   * @brief Construct the repository for the given singleton channel.
   *
   * @param channel singleton channel identifier
   */
  explicit GpgKeyRepository(int channel = kGpgFrontendDefaultChannel);

  ~GpgKeyRepository();

  /**
   * @brief Look up a GPG key by key ID or fingerprint.
   *
   * @param key_id key ID or fingerprint string
   * @param use_cache if true, serve from cache when available; if false, bypass
   * cache
   * @return GpgKey value, or an invalid GpgKey if not found
   */
  auto GetKey(const QString& key_id, bool use_cache = true) -> GpgKey;

  /**
   * @brief Look up a GPG key by key ID or fingerprint and return a shared
   * pointer.
   *
   * A subkey's ID or fingerprint names the key pair carrying it, warm cache
   * or cold. With the cache, an ID the engine did not know a moment ago is
   * not asked for again for a few seconds, and never past a FlushKeyCache().
   *
   * @param key_id key ID or fingerprint string
   * @param use_cache if true, serve from cache when available
   * @return shared pointer to the GpgKey, or nullptr if not found
   */
  auto GetKeyPtr(const QString& key_id, bool use_cache = true)
      -> QSharedPointer<GpgKey>;

  /**
   * @brief Look up a public key by key ID or fingerprint.
   *
   * Without the cache the engine is asked for the public key only. The cached
   * key is the same object GetKey() returns and still says whether a secret
   * part exists.
   * @param key_id key ID or fingerprint string
   * @param use_cache if true, serve from cache when available
   * @return GpgKey value representing the public key, or invalid if not found
   */
  auto GetPubkey(const QString& key_id, bool use_cache = true) -> GpgKey;

  /**
   * @brief Look up a public key by key ID or fingerprint and return a shared
   * pointer.
   *
   * @param key_id key ID or fingerprint string
   * @param use_cache if true, serve from cache when available
   * @return shared pointer to the public GpgKey, or nullptr if not found
   */
  auto GetPubkeyPtr(const QString& key_id, bool use_cache = true) -> GpgKeyPtr;

  /**
   * @brief Look up a key or subkey by key ID, returning an abstract key
   * pointer.
   *
   * Returns a GpgKey if the ID matches a primary key, or a GpgSubKey pointer
   * if it matches a subkey.
   *
   * @param key_id key ID or fingerprint string (primary or subkey)
   * @return abstract key pointer, or nullptr if not found
   */
  auto GetKeyORSubkeyPtr(const QString& key_id) -> GpgAbstractKeyPtr;

  /**
   * @brief Report the OpenPGP packet version of a key's primary key.
   *
   * Engines that parse key packets themselves (rPGP) answer from key
   * metadata; GPGME exposes no version field, so under GnuPG the answer is
   * derived from the fingerprint length and, when that is ambiguous, by
   * exporting the key and parsing it with rPGP. The result is memoised until
   * the next FlushKeyCache().
   *
   * @param fpr full fingerprint of the primary key
   * @return 4, 5 (LibrePGP) or 6; 0 if the version cannot be determined
   */
  auto GetKeyVersion(const QString& fpr) -> int;

  /**
   * @brief The key pairs that carry one key, when more than one does.
   *
   * A key database may hold two key pairs that both claim the same key,
   * as a subkey of each or as one's primary and the other's subkey. A lookup
   * by that key's ID then lands on one of them for no reason the user can
   * see, so anything that names "the" key pair of such a key must name
   * all of them instead. Additional decryption subkeys (ADSK) are left out:
   * they are another holder's key by design.
   *
   * @param key_id key ID or fingerprint of the shared key
   * @return every key pair carrying it, primary fingerprint order; empty
   * when at most one key pair does
   */
  auto KeyPairsSharingKey(const QString& key_id) -> GpgKeyPtrList;

  /**
   * @brief Return all GPG keys known to this channel.
   *
   * @return list of shared pointers to all GpgKey objects
   */
  auto Fetch() -> QList<QSharedPointer<GpgKey>>;

  /**
   * @brief Read the keyring into the cache again.
   *
   * The new listing replaces the cached one in a single step. When the engine
   * fails to list, the previous cache is kept as it was. An empty keyring
   * counts as read: Fetch() does not list it again until the next flush.
   *
   * @return true if the keyring was listed; false if the listing failed and
   * the previous cache was kept
   */
  auto FlushKeyCache() -> bool;

  /**
   * @brief Say that the keyring changed after the cache was read.
   *
   * The next lookup through the cache, or Fetch(), lists the keyring again
   * first. The operations that add, edit or make keys call this once the
   * engine is done with them, so the cache is refreshed the same way whatever
   * the engine. Cheap: nothing is listed until something reads.
   */
  void MarkStale();

  /**
   * @brief Look up multiple GPG keys by their key IDs.
   *
   * @param key_ids list of key ID strings to look up
   * @return list of GpgKey objects (invalid entries for missing keys)
   */
  auto GetKeys(const KeyIdArgsList& key_ids) -> GpgKeyList;

 private:
  class Impl;
  SecureUniquePtr<Impl> p_;
};

/**
 * @brief @p runnable, followed by GpgKeyRepository::MarkStale() on
 * @p channel: the runnable of an operation that adds, edits or makes keys.
 *
 * Marks whatever the operation answered, since an edit that failed part way
 * may still have changed the keyring. Runs where the operation runs, while
 * it holds its channel.
 */
auto GF_CORE_EXPORT MarkingKeysStale(int channel, GpgOperaRunnable runnable)
    -> GpgOperaRunnable;

#ifdef GF_BUILD_TESTS
/**
 * @brief Have every key cache flush call @p hook with its channel once its
 * listing is read, before it is put in place; nullptr for none.
 */
void GF_CORE_EXPORT
SetKeyListingReadHookForTesting(std::function<void(int)> hook);
#endif

}  // namespace GpgFrontend
