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

#include "CacheManager.h"

#include <algorithm>
#include <mutex>
#include <optional>
#include <set>
#include <shared_mutex>

#include "core/GFCoreInit.h"
#include "core/function/DataObjectOperator.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/MemoryUtils.h"

namespace GpgFrontend {

template <typename Key, typename Value>
class ThreadSafeMap {
 public:
  using MapType = std::map<Key, Value>;

  void insert(const Key& key, const Value& value) {
    std::unique_lock lock(mutex_);
    (*map_)[key] = value;
  }

  auto get(const Key& key) -> std::optional<Value> {
    std::shared_lock lock(mutex_);
    auto it = map_->find(key);
    if (it != map_->end()) {
      return it->second;
    }
    return std::nullopt;
  }

  auto exists(const Key& key) -> bool {
    std::shared_lock lock(mutex_);
    return map_->count(key) > 0;
  }

  /// Store @p value unless the key holds one already, and return what the key
  /// holds afterwards. A value loaded from disk goes in through here: a save
  /// that landed while it was being read is newer and wins.
  auto insert_if_absent(const Key& key, const Value& value) -> Value {
    std::unique_lock lock(mutex_);
    return map_->try_emplace(key, value).first->second;
  }

  auto remove(const QString& key) -> bool {
    std::unique_lock lock(mutex_);
    auto it = map_->find(key);
    if (it != map_->end()) {
      map_->erase(it);
      return true;
    }
    return false;
  }

 private:
  std::unique_ptr<MapType, SecureObjectDeleter<MapType>> map_ =
      std::move(SecureCreateUniqueObject<MapType>());
  mutable std::shared_mutex mutex_;
};

class CacheManager::Impl : public QObject {
  Q_OBJECT
 public:
  explicit Impl(int channel)
      : channel_(channel), flush_timer_(new QTimer(this)) {
    connect(flush_timer_, &QTimer::timeout, this,
            &Impl::slot_post_flush_cache_storage);

    // Made on whichever thread first asks for the cache -- often a task
    // runner's, which has stopped long before the core is destroyed on the
    // main thread. A timer of a thread that is gone cannot be stopped from
    // there: Qt only warns, and hands its cleanup to that thread's dead
    // dispatcher. So it lives where it dies.
    auto* app = QCoreApplication::instance();
    if (app != nullptr && thread() != app->thread()) {
      moveToThread(app->thread());
      // Started there; a timer is only ever started from its own thread.
      QMetaObject::invokeMethod(
          flush_timer_, [timer = flush_timer_]() { timer->start(15000); },
          Qt::QueuedConnection);
    } else {
      flush_timer_->start(15000);
    }

    // load data from storage
    load_all_cache_storage();
  }

  void SaveDurableCache(const QString& key, const QJsonDocument& value,
                        bool flush) {
    SaveSecDurableCache(key, GFBuffer{value.toJson()}, flush);
  }

  void SaveSecDurableCache(const QString& key, const GFBuffer& value,
                           bool flush) {
    bool new_key = false;
    {
      std::lock_guard<std::mutex> lock(key_storage_mutex_);
      new_key = !key_set_.contains(key);
    }

    // An empty value is never written to disk, so keeping it would leave the
    // old copy there to come back at the next start, and a new key in the
    // registry with nothing behind it. It is a removal.
    if (value.Empty()) {
      if (!new_key) ResetDurableCache(key);
      return;
    }

    // Don't touch disk when nothing actually changed. A save that repeats the
    // value we already hold (e.g. re-applying the same column filter to every
    // key-list tab at startup) is a no-op: the on-disk copy is already correct.
    if (!new_key) {
      auto existing = durable_cache_storage_.get(key);
      if (existing && *existing == value) return;
    }

    durable_cache_storage_.insert(key, value);
    if (new_key) {
      std::lock_guard<std::mutex> lock(key_storage_mutex_);
      // Checked again: another thread may have registered it meanwhile.
      if (!key_set_.contains(key)) {
        key_set_.insert(key);
        key_storage_.push_back(key);
      }
    }

    {
      std::lock_guard<std::mutex> lock(dirty_mutex_);
      dirty_keys_.insert(key);
      if (new_key) registry_dirty_ = true;
    }
    if (flush) slot_flush_cache_storage();
  }

  auto LoadDurableCache(const QString& key) -> QJsonDocument {
    auto cache = LoadSecDurableCache(key);
    if (cache.Empty()) return {};

    QJsonParseError error{};
    auto doc = QJsonDocument::fromJson(cache.ConvertToQByteArray(), &error);
    if (error.error != QJsonParseError::NoError) {
      LOG_W() << "failed to parse cache object:" << key << error.errorString();
      return {};
    }
    return doc;
  }

  auto LoadDurableCache(const QString& key, QJsonDocument default_value)
      -> QJsonDocument {
    auto cache = LoadDurableCache(key);
    if (cache.isEmpty()) return default_value;
    return cache;
  }

  auto LoadSecDurableCache(const QString& key) -> GFBuffer {
    if (auto cache = durable_cache_storage_.get(key); cache) return *cache;

    // Read outside the map's lock, kept only if nothing was saved meanwhile.
    // A miss is kept too, as an empty value, so it is not read again.
    return durable_cache_storage_.insert_if_absent(key,
                                                   load_cache_storage(key, {}));
  }

  auto LoadSecDurableCache(const QString& key, const GFBuffer& default_value)
      -> GFBuffer {
    auto cache = LoadSecDurableCache(key);
    if (cache.Empty()) return default_value;
    return cache;
  }

  auto ResetDurableCache(const QString& key) -> bool {
    // Serialised with flushes: one already running could otherwise write the
    // value back after the object was removed from disk.
    std::lock_guard<std::mutex> flush_lock(flush_mutex_);
    auto removed = durable_cache_storage_.remove(key);

    // dropping the in-memory entry is not enough. load_all_cache_storage()
    // rebuilds the map from key_storage_ on the next start, so the key must
    // leave the registry and the encrypted object must leave the disk --
    // otherwise the reset silently reverts. slot_flush_cache_storage() cannot
    // do it for us either: it skips empty values, so an emptied entry can
    // never overwrite its own on-disk copy.
    {
      std::lock_guard<std::mutex> lock(key_storage_mutex_);
      if (key_set_.remove(key)) {
        for (auto it = key_storage_.begin(); it != key_storage_.end(); ++it) {
          if (it->toString() == key) {
            key_storage_.erase(it);
            break;
          }
        }
      }
    }

    opera_.RemoveDataObj(get_data_object_key(key));

    {
      std::lock_guard<std::mutex> lock(dirty_mutex_);
      dirty_keys_.erase(key);  // nothing left to write for this key
      registry_dirty_ = true;  // registry shrank
    }
    flush_locked();

    return removed;
  }

  void FlushCacheStorage() { this->slot_flush_cache_storage(); }

  void SaveCache(const QString& key, const QString& value, qint64 ttl) {
    SaveSecCache(key, GFBuffer{value}, ttl);
  }

  void SaveSecCache(const QString& key, const GFBuffer& value, qint64 ttl) {
    LOG_D() << "save cache, key: " << key << "ttl: " << ttl;
    // Modules read and write it from their own threads (GFModuleCacheGet and
    // friends), and QHash is not thread safe.
    std::lock_guard<std::mutex> lock(runtime_cache_mutex_);
    const auto now = QDateTime::currentSecsSinceEpoch();

    // Expired entries go when a new one comes in, so the store holds what is
    // still live and nothing else. A count limit would drop a live entry,
    // even one saved with no expiry.
    runtime_cache_storage_.removeIf(
        [now](std::pair<const QString&, CacheObject&> entry) {
          return IsExpired(entry.second, now);
        });
    runtime_cache_storage_.insert(key,
                                  CacheObject(value, ttl < 0 ? -1 : now + ttl));
  }

  auto LoadCache(const QString& key) -> QString {
    return LoadSecCache(key).ConvertToQString();
  }

  auto LoadSecCache(const QString& key) -> GFBuffer {
    std::lock_guard<std::mutex> lock(runtime_cache_mutex_);
    auto it = runtime_cache_storage_.find(key);
    if (it == runtime_cache_storage_.end()) return {};
    LOG_D() << "hit cache, key: " << key;

    // deal with expiration
    if (IsExpired(*it, QDateTime::currentSecsSinceEpoch())) {
      LOG_D() << "hit cache but expired, key: " << key
              << "expiration timestamp:" << it->ttl;
      runtime_cache_storage_.erase(it);
      return {};
    }

    return it->value;
  }

  void ResetCache(const QString& key) {
    std::lock_guard<std::mutex> lock(runtime_cache_mutex_);
    runtime_cache_storage_.remove(key);
  }

 private slots:

  /**
   * @brief Write every changed entry, and the registry when it changed.
   *
   * One flush at a time: the timer's runs on the IO runner and a save asking
   * for one on its own thread would otherwise interleave their writes.
   */
  void slot_flush_cache_storage() {
    std::lock_guard<std::mutex> flush_lock(flush_mutex_);
    flush_locked();
  }

 private:
  /// slot_flush_cache_storage() for a caller holding flush_mutex_.
  void flush_locked() {
    std::set<QString> keys_to_flush;
    bool flush_registry = false;
    {
      std::lock_guard<std::mutex> lock(dirty_mutex_);
      if (dirty_keys_.empty() && !registry_dirty_) return;
      keys_to_flush.swap(dirty_keys_);
      flush_registry = registry_dirty_;
      registry_dirty_ = false;
    }

    LOG_D() << "flushing durable cache to disk..." << keys_to_flush.size()
            << "entries";

    std::set<QString> failed;
    for (const auto& key : keys_to_flush) {
      auto value = durable_cache_storage_.get(key);
      if (!value || value->Empty()) continue;
      if (opera_.StoreSecDataObj(get_data_object_key(key), *value).isEmpty()) {
        failed.insert(key);
      }
    }

    bool registry_failed = false;
    if (flush_registry) {
      QJsonArray registry;
      {
        std::lock_guard<std::mutex> lock(key_storage_mutex_);
        registry = key_storage_;
      }
      registry_failed =
          opera_.StoreDataObj(drk_key_, QJsonDocument(registry)).isEmpty();
    }

    // What could not be written stays dirty for the next flush; dropping it
    // lost the change for good.
    if (!failed.empty() || registry_failed) {
      LOG_W() << "durable cache flush failed for" << failed.size()
              << "entries, registry failed:" << registry_failed;
      std::lock_guard<std::mutex> lock(dirty_mutex_);
      dirty_keys_.insert(failed.begin(), failed.end());
      if (registry_failed) registry_dirty_ = true;
    }
  }

 private slots:

  /**
   * @brief Hand a periodic flush to the IO runner.
   *
   * The timer lives on the main thread, but a flush encrypts each entry and
   * commits it through QSaveFile, which syncs to disk: up to ~150 ms when
   * measured, too long for the interface. The dirty set is taken inside the
   * task, so a flush posted too late to run is still done by the final
   * synchronous one in DestroyGpgFrontendCore().
   */
  void slot_post_flush_cache_storage() {
    if (IsCoreShuttingDown()) return;

    Thread::TaskRunnerGetter::GetInstance()
        .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
        ->PostTask("cache_flush",
                   [this](const DataObjectPtr&) -> int {
                     slot_flush_cache_storage();
                     return 0;
                   },
                   Thread::Task::TaskCallback{}, {});
  }

 private:
  /**
   * @brief Get the data object key object
   *
   * @param key
   * @return QString
   */
  static auto get_data_object_key(const QString& key) -> QString {
    return QString("__cache_data_%1").arg(key);
  }

  /**
   * @brief
   *
   * @param key
   * @param default_value
   * @return QJsonObject
   */
  auto load_cache_storage(const QString& key, const GFBuffer& default_value)
      -> GFBuffer {
    auto data_object_key = get_data_object_key(key);
    auto stored_data = opera_.GetSecDataObject(data_object_key);

    if (stored_data) return *stored_data;
    return default_value;
  }

  /**
   * @brief
   *
   */
  void load_all_cache_storage() {
    FLOG_D("start to load all cache from file system");
    auto stored_data = opera_.GetDataObject(drk_key_);

    // get cache data list from file system
    QJsonArray registered_key_list;
    if (stored_data.has_value() && stored_data->isArray()) {
      registered_key_list = stored_data->array();
    } else if (!opera_.HasDataObj(drk_key_)) {
      // Only a registry that is not there yet is created. One that is there
      // but cannot be read now (another key, a damaged file) is left alone:
      // writing an empty one over it would forget every entry it lists.
      opera_.StoreDataObj(drk_key_, QJsonDocument(QJsonArray()));
    } else {
      LOG_W() << "durable cache registry exists but cannot be read; "
                 "leaving it as it is";
    }

    QSet<QString> keys;
    for (const auto& key : registered_key_list) {
      const auto key_str = key.toString();
      keys.insert(key_str);
      durable_cache_storage_.insert(key_str, load_cache_storage(key_str, {}));
    }

    std::lock_guard<std::mutex> lock(key_storage_mutex_);
    key_storage_ = registered_key_list;
    key_set_ = keys;
  }

  struct CacheObject {
    GFBuffer value;
    qint64 ttl = -1;  ///< expiry in seconds since the epoch, -1 for none

    CacheObject() = default;
    CacheObject(const GFBuffer& value, qint64 ttl) : value(value), ttl(ttl) {}
  };

  static auto IsExpired(const CacheObject& object, qint64 now) -> bool {
    return object.ttl >= 0 && now > object.ttl;
  }

  int channel_;
  GpgFrontend::DataObjectOperator& opera_ =
      GpgFrontend::DataObjectOperator::GetInstance(channel_);

  /// No count limit: expired entries are pruned on every save instead.
  QHash<QString, CacheObject> runtime_cache_storage_;
  std::mutex runtime_cache_mutex_;  ///< guards runtime_cache_storage_
  ThreadSafeMap<QString, GFBuffer> durable_cache_storage_;
  QJsonArray key_storage_;
  /// Guards key_storage_: durable entries are saved and reset from the GUI
  /// thread and from task runners alike (key groups and categories of
  /// several key database channels).
  std::mutex key_storage_mutex_;
  /// The keys in key_storage_, for lookups. Under key_storage_mutex_.
  QSet<QString> key_set_;
  /// Held for a whole flush, and by ResetDurableCache() for its removal.
  std::mutex flush_mutex_;
  QTimer* flush_timer_;
  const QString drk_key_ = "__cache_manage_data_register_key_list";
  std::set<QString>
      dirty_keys_;              // entries whose value changed since last flush
  bool registry_dirty_{false};  // key_storage_ (drk_key_) needs rewriting
  std::mutex dirty_mutex_;
};

CacheManager::CacheManager(int channel)
    : SingletonFunctionObject<CacheManager>(channel),
      p_(SecureCreateUniqueObject<Impl>(GetChannel())) {}

CacheManager::~CacheManager() = default;

void CacheManager::SaveDurableCache(const QString& key,
                                    const QJsonDocument& value, bool flush) {
  p_->SaveDurableCache(key, value, flush);
}

auto CacheManager::LoadDurableCache(const QString& key) -> QJsonDocument {
  return p_->LoadDurableCache(key);
}

auto CacheManager::LoadDurableCache(const QString& key,
                                    QJsonDocument default_value)
    -> QJsonDocument {
  return p_->LoadDurableCache(key, std::move(default_value));
}

auto CacheManager::ResetDurableCache(const QString& key) -> bool {
  return p_->ResetDurableCache(key);
}

void CacheManager::SaveCache(const QString& key, QString value, qint64 ttl) {
  p_->SaveCache(key, std::move(value), ttl);
}

auto CacheManager::LoadCache(const QString& key) -> QString {
  return p_->LoadCache(key);
}

void CacheManager::ResetCache(const QString& key) { p_->ResetCache(key); }

auto CacheManager::LoadSecDurableCache(const QString& key) -> GFBuffer {
  return p_->LoadSecDurableCache(key);
}

auto CacheManager::LoadSecDurableCache(const QString& key,
                                       const GFBuffer& default_value)
    -> GFBuffer {
  return p_->LoadSecDurableCache(key, default_value);
}

void CacheManager::SaveSecDurableCache(const QString& key,
                                       const GFBuffer& value, bool flush) {
  p_->SaveSecDurableCache(key, value, flush);
}

void CacheManager::SaveSecCache(const QString& key, const GFBuffer& value,
                                qint64 ttl) {
  p_->SaveSecCache(key, value, ttl);
}

auto CacheManager::LoadSecCache(const QString& key) -> GFBuffer {
  return p_->LoadSecCache(key);
}

void CacheManager::FlushCacheStorage() { p_->FlushCacheStorage(); }
}  // namespace GpgFrontend

#include "CacheManager.moc"