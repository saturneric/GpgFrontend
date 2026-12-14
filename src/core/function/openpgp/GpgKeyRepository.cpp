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

#include "GpgKeyRepository.h"

#include <algorithm>
#include <atomic>
#include <mutex>

#include "core/function/openpgp/OpenPGPContext.h"
#include "core/function/openpgp/helper/Async.h"
#include "core/function/openpgp/traits/KeyStorageTraits.h"

namespace GpgFrontend {

#ifdef GF_BUILD_TESTS
namespace {
std::mutex g_listing_read_hook_mutex;
std::function<void(int)> g_listing_read_hook;

void CallListingReadHook(int channel) {
  std::function<void(int)> hook;
  {
    const std::lock_guard<std::mutex> lock(g_listing_read_hook_mutex);
    hook = g_listing_read_hook;
  }
  if (hook) hook(channel);
}
}  // namespace

void SetKeyListingReadHookForTesting(std::function<void(int)> hook) {
  const std::lock_guard<std::mutex> lock(g_listing_read_hook_mutex);
  g_listing_read_hook = std::move(hook);
}
#endif

void IndexKeyForSearch(QMap<QString, GpgAbstractKeyPtr>& index,
                       const GpgKeyPtr& key) {
  index.insert(key->ID(), key);
  index.insert(key->Fingerprint(), key);

  for (const auto& s_key : key->SubKeys()) {
    if (s_key.ID() == key->ID()) continue;

    // don't add adsk key or it will cause bugs
    if (s_key.IsADSK()) continue;

    // subkeys should be weaker than primary key
    if (index.contains(s_key.ID())) continue;

    auto p_s_key = SecureCreateSharedObject<GpgSubKey>(s_key);
    index.insert(s_key.ID(), p_s_key);
    index.insert(s_key.Fingerprint(), p_s_key);
  }
}

auto IndexKeysSharedByKeyPairs(const GpgKeyPtrList& keys)
    -> QHash<QString, GpgKeyPtrList> {
  auto by_fpr = QHash<QString, GpgKeyPtrList>{};
  auto key_ids = QHash<QString, QString>{};
  for (const auto& key : keys) {
    if (key == nullptr) continue;
    // SubKeys() lists the primary first, so a primary claimed as another
    // key pair's subkey is found too.
    for (const auto& s_key : key->SubKeys()) {
      if (s_key.IsADSK() || s_key.Fingerprint().isEmpty()) continue;
      auto& owners = by_fpr[s_key.Fingerprint()];
      const auto listed = std::any_of(
          owners.cbegin(), owners.cend(), [&](const GpgKeyPtr& owner) {
            return owner->Fingerprint() == key->Fingerprint();
          });
      if (!listed) owners.append(key);
      key_ids.insert(s_key.Fingerprint(), s_key.ID());
    }
  }

  auto shared = QHash<QString, GpgKeyPtrList>{};
  for (auto it = by_fpr.begin(); it != by_fpr.end(); ++it) {
    if (it.value().size() < 2) continue;
    auto owners = it.value();
    std::sort(owners.begin(), owners.end(),
              [](const GpgKeyPtr& a, const GpgKeyPtr& b) {
                return a->Fingerprint() < b->Fingerprint();
              });
    shared.insert(it.key(), owners);
    shared.insert(key_ids.value(it.key()), owners);
  }
  return shared;
}

class GpgKeyRepository::Impl
    : public SingletonFunctionObject<GpgKeyRepository::Impl> {
 public:
  explicit Impl(int channel)
      : SingletonFunctionObject<GpgKeyRepository::Impl>(channel),
        keys_search_cache_(
            QSharedPointer<QMap<QString, GpgAbstractKeyPtr>>::create()),
        keys_cache_(QSharedPointer<GpgKeyPtrList>::create()) {}

  auto GetKeyPtr(const QString& key_id, bool cache) -> GpgKeyPtr {
    // find in cache first
    if (cache) {
      refresh_if_stale();
      if (auto key = get_gpg_key_in_cache(key_id); key != nullptr) return key;
      if (is_known_missing(key_id)) return nullptr;

      LOG_W() << "get gpg key" << key_id
              << "from cache failed, channel: " << GetChannel();
    }

    // Asked for the secret key, every engine answers with the public key
    // when that is all it holds (GetKeyPtrOpTag), so one call is enough.
    auto key_ptr = RunRegisteredForward<GetKeyPtrOpTag>(ctx_, key_id, true);
    if (key_ptr == nullptr && cache) remember_missing(key_id);
    return key_ptr;
  }

  auto GetKey(const QString& key_id, bool cache) -> GpgKey {
    auto key = GetKeyPtr(key_id, cache);

    if (key != nullptr) return *key;
    return {};
  }

  auto GetPubkey(const QString& key_id, bool cache) -> GpgKey {
    auto key = GetPubkeyPtr(key_id, cache);

    if (key != nullptr) return *key;
    return {};
  }

  auto GetPubkeyPtr(const QString& key_id, bool cache) -> GpgKeyPtr {
    // find in cache first
    if (cache) {
      refresh_if_stale();
      if (auto key = get_gpg_key_in_cache(key_id); key != nullptr) return key;
      if (is_known_missing(key_id)) return nullptr;

      LOG_W() << "get public gpg key" << key_id
              << "from cache failed, channel: " << GetChannel();
    }

    auto key_ptr = RunRegisteredForward<GetKeyPtrOpTag>(ctx_, key_id, false);
    if (key_ptr == nullptr && cache) remember_missing(key_id);
    return key_ptr;
  }

  auto FetchKey() -> GpgKeyPtrList {
    if (needs_listing()) FlushKeyCache();

    auto keys_list = GpgKeyPtrList{};
    {
      // get the lock
      std::lock_guard<std::mutex> lock(keys_cache_mutex_);
      for (const auto& key : *keys_cache_) {
        keys_list.push_back(key);
      }
    }
    return keys_list;
  }

  auto FlushKeyCache() -> bool {
    {
      std::lock_guard<std::mutex> lock(key_version_cache_mutex_);
      key_version_cache_.clear();
    }

    if (first_flush_.exchange(false)) {
      LOG_D() << "flush key cache for the first time, channel: "
              << GetChannel();
      RunRegisteredForward<FlushKeyDatabaseOpTag>(ctx_);
    }

    // Numbered before the listing starts: of two flushes running at once,
    // the one numbered later read the keyring later.
    std::uint64_t ticket = 0;
    {
      std::lock_guard<std::mutex> lock(keys_cache_mutex_);
      ticket = ++flushes_started_;
      // This listing reads every change made so far; one made from now on
      // marks the cache stale again.
      stale_ = false;
    }

    // Read into fresh containers and swapped in whole: a reader on another
    // thread -- a page resolving a fingerprint while a key is generated --
    // sees the old keyring or the new one, never one being cleared or filled.
    auto keys = QSharedPointer<GpgKeyPtrList>::create();
    auto search = QSharedPointer<QMap<QString, GpgAbstractKeyPtr>>::create();
    const auto flushed =
        RunRegisteredForward<FlushKeyCacheOpTag>(ctx_, keys, search);

#ifdef GF_BUILD_TESTS
    CallListingReadHook(GetChannel());
#endif

    std::lock_guard<std::mutex> lock(keys_cache_mutex_);
    // Tried once per flush, whatever came of it: an empty keyring is a
    // loaded one, and a failing engine is not asked again on every read.
    loaded_ = true;
    missing_.clear();

    // A listing that failed part way would hide every key it did not reach
    // until the next flush; the keyring read last time stays instead.
    if (!flushed) {
      LOG_W() << "key listing failed, keeping the previous key cache, channel:"
              << GetChannel();
      return false;
    }

    // A listing that started before the one already in place, but ended
    // after it, would bring back a key deleted in between.
    if (ticket < flush_applied_) {
      LOG_D() << "a newer key listing is already in place, channel:"
              << GetChannel();
      return true;
    }
    flush_applied_ = ticket;

    keys_cache_ = keys;
    keys_search_cache_ = search;
    shared_keys_ = QSharedPointer<QHash<QString, GpgKeyPtrList>>::create(
        IndexKeysSharedByKeyPairs(*keys));
    return true;
  }

  void MarkStale() {
    std::lock_guard<std::mutex> lock(keys_cache_mutex_);
    stale_ = true;
  }

  auto KeyPairsSharingKey(const QString& key_id) -> GpgKeyPtrList {
    if (needs_listing()) FlushKeyCache();

    std::lock_guard<std::mutex> lock(keys_cache_mutex_);
    return shared_keys_->value(key_id);
  }

  auto GetKeys(const KeyIdArgsList& ids) -> GpgKeyList {
    auto keys = GpgKeyList{};
    for (const auto& key_id : ids) keys.push_back(GetKey(key_id, true));
    return keys;
  }

  auto Fetch() -> QList<QSharedPointer<GpgKey>> {
    auto keys = FetchKey();

    auto ret = QList<QSharedPointer<GpgKey>>();
    for (const auto& key : keys) {
      ret.append(key);
    }
    return ret;
  }

  auto GetKeyORSubkeyPtr(const QString& key_id) -> GpgAbstractKeyPtr {
    refresh_if_stale();
    auto key = get_key_in_cache(key_id);
    if (key != nullptr) return key;
    if (is_known_missing(key_id)) return nullptr;

    // The same lookup GetKeyPtr() makes: a public key is found too.
    auto key_ptr = GetKeyPtr(key_id, true);
    if (key_ptr == nullptr) return nullptr;

    // Resolved as the cache does once the key is listed: a subkey's own ID or
    // fingerprint names that subkey, not the key pair carrying it.
    for (const auto& s_key : key_ptr->SubKeys()) {
      if (s_key.ID() == key_ptr->ID() || s_key.IsADSK()) continue;
      if (s_key.ID().compare(key_id, Qt::CaseInsensitive) == 0 ||
          s_key.Fingerprint().compare(key_id, Qt::CaseInsensitive) == 0) {
        return SecureCreateSharedObject<GpgSubKey>(s_key);
      }
    }
    return key_ptr;
  }

  auto GetKeyVersion(const QString& fpr) -> int {
    {
      std::lock_guard<std::mutex> lock(key_version_cache_mutex_);
      auto it = key_version_cache_.constFind(fpr);
      if (it != key_version_cache_.constEnd()) return it.value();
    }

    // run the op outside the lock: it re-enters this repository to look the
    // key up, and under GnuPG it may export the key first.
    auto version = RunRegisteredForward<GetKeyVersionOpTag>(ctx_, fpr);

    std::lock_guard<std::mutex> lock(key_version_cache_mutex_);
    key_version_cache_.insert(fpr, version);
    return version;
  }

 private:
  OpenPGPContext& ctx_ =
      OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel());
  std::atomic<bool> first_flush_ = true;
  QSharedPointer<QMap<QString, GpgAbstractKeyPtr>> keys_search_cache_;
  QSharedPointer<GpgKeyPtrList> keys_cache_;
  /// key ID and fingerprint -> the key pairs carrying that key, for the
  /// keys more than one key pair carries. Swapped with keys_cache_.
  QSharedPointer<QHash<QString, GpgKeyPtrList>> shared_keys_ =
      QSharedPointer<QHash<QString, GpgKeyPtrList>>::create();
  mutable std::mutex keys_cache_mutex_;
  /// Whether a flush has run. Under keys_cache_mutex_.
  bool loaded_ = false;
  /// Whether the keyring changed after the listing in place was read
  /// (MarkStale()). Under keys_cache_mutex_; cleared when a flush starts.
  bool stale_ = false;
  /// The number the last flush started was given, and the number of the
  /// one whose listing is in place. Under keys_cache_mutex_.
  std::uint64_t flushes_started_ = 0;
  std::uint64_t flush_applied_ = 0;
  /// Ids the engine did not know, with when it was asked, so a page asking
  /// for a deleted group member on every repaint costs one engine lookup per
  /// few seconds, not one per repaint. Short-lived on purpose: a key imported
  /// by a path that does not flush is found again soon. Under
  /// keys_cache_mutex_; cleared by every flush.
  QHash<QString, QDeadlineTimer> missing_;
  static constexpr int kMissingKeyMemoryMs = 3000;

  /// fingerprint -> OpenPGP key packet version, memoised because the GnuPG
  /// engine has to export and parse the key to answer. Its own mutex: the
  /// dispatched op re-enters this repository and would deadlock on
  /// keys_cache_mutex_.
  QMap<QString, int> key_version_cache_;
  mutable std::mutex key_version_cache_mutex_;

  /// Whether the keyring has to be listed before the cache is read: nothing
  /// was read into it yet, or the keyring changed since. Not the same as an
  /// empty cache: an empty keyring would be listed again on every read.
  auto needs_listing() const -> bool {
    std::lock_guard<std::mutex> lock(keys_cache_mutex_);
    return !loaded_ || stale_;
  }

  /// Lists the keyring again when it changed since the cache was read. A
  /// cache never read is left alone: a lookup then asks the engine for the
  /// one key, as it always did.
  void refresh_if_stale() {
    {
      std::lock_guard<std::mutex> lock(keys_cache_mutex_);
      if (!loaded_ || !stale_) return;
    }
    FlushKeyCache();
  }

  auto is_known_missing(const QString& key_id) const -> bool {
    std::lock_guard<std::mutex> lock(keys_cache_mutex_);
    auto it = missing_.constFind(key_id);
    return it != missing_.constEnd() && !it->hasExpired();
  }

  void remember_missing(const QString& key_id) {
    std::lock_guard<std::mutex> lock(keys_cache_mutex_);
    // Only once something was listed: before that a miss proves nothing.
    if (!loaded_) return;
    if (missing_.size() > 1024) {
      missing_.removeIf([](const auto& it) { return it.value().hasExpired(); });
    }
    missing_.insert(key_id, QDeadlineTimer(kMissingKeyMemoryMs));
  }

  /// The key pair a cached id belongs to. A subkey's id or fingerprint is
  /// cached as the subkey, so it is resolved to the key pair carrying it,
  /// as the engine lookup does on a cold cache.
  auto get_gpg_key_in_cache(const QString& key_id) -> GpgKeyPtr {
    auto hit = get_key_in_cache(key_id);
    if (hit == nullptr) return nullptr;
    if (auto key = qSharedPointerDynamicCast<GpgKey>(hit); key != nullptr) {
      return key;
    }

    auto s_key = qSharedPointerDynamicCast<GpgSubKey>(hit);
    if (s_key == nullptr) return nullptr;
    auto owner = s_key->Convert2GpgKey();
    if (owner == nullptr) return nullptr;

    // The cached object of that key pair, not a copy made from the subkey.
    if (auto cached = qSharedPointerDynamicCast<GpgKey>(
            get_key_in_cache(owner->Fingerprint()));
        cached != nullptr) {
      return cached;
    }
    return owner;
  }

  /**
   * @brief Get the Key object
   *
   * @param id
   * @return GpgKey
   */
  auto get_key_in_cache(const QString& key_id) -> GpgAbstractKeyPtr {
    std::lock_guard<std::mutex> lock(keys_cache_mutex_);

    if (keys_search_cache_->contains(key_id)) {
      // return a copy of the key in cache
      return keys_search_cache_->value(key_id);
    }

    // return a bad key
    return {};
  }
};

GpgKeyRepository::GpgKeyRepository(int channel)
    : SingletonFunctionObject<GpgKeyRepository>(channel),
      p_(SecureCreateUniqueObject<Impl>(channel)) {}

GpgKeyRepository::~GpgKeyRepository() = default;

auto GpgKeyRepository::GetKey(const QString& key_id, bool use_cache) -> GpgKey {
  return p_->GetKey(key_id, use_cache);
}

auto GpgKeyRepository::GetKeyPtr(const QString& key_id, bool use_cache)
    -> QSharedPointer<GpgKey> {
  return p_->GetKeyPtr(key_id, use_cache);
}

auto GpgKeyRepository::GetPubkey(const QString& key_id, bool use_cache)
    -> GpgKey {
  return p_->GetPubkey(key_id, use_cache);
}

auto GpgKeyRepository::GetPubkeyPtr(const QString& key_id, bool use_cache)
    -> GpgKeyPtr {
  return p_->GetPubkeyPtr(key_id, use_cache);
}

auto GpgKeyRepository::FlushKeyCache() -> bool { return p_->FlushKeyCache(); }

void GpgKeyRepository::MarkStale() { p_->MarkStale(); }

auto MarkingKeysStale(int channel, GpgOperaRunnable runnable)
    -> GpgOperaRunnable {
  return [channel, runnable = std::move(runnable)](
             const DataObjectPtr& data_object) -> GFError {
    auto err = runnable(data_object);
    GpgKeyRepository::GetInstance(channel).MarkStale();
    return err;
  };
}

auto GpgKeyRepository::GetKeys(const KeyIdArgsList& ids) -> GpgKeyList {
  return p_->GetKeys(ids);
}

auto GpgKeyRepository::Fetch() -> GpgKeyPtrList { return p_->Fetch(); }

auto GpgKeyRepository::KeyPairsSharingKey(const QString& key_id)
    -> GpgKeyPtrList {
  return p_->KeyPairsSharingKey(key_id);
}

auto GpgKeyRepository::GetKeyORSubkeyPtr(const QString& key_id)
    -> GpgAbstractKeyPtr {
  return p_->GetKeyORSubkeyPtr(key_id);
}

auto GpgKeyRepository::GetKeyVersion(const QString& fpr) -> int {
  return p_->GetKeyVersion(fpr);
}
}  // namespace GpgFrontend
