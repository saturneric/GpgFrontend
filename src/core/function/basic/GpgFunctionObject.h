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

#include <mutex>
#include <vector>

#include "core/function/basic/ChannelObject.h"
#include "core/function/basic/SingletonStorage.h"
#include "core/function/basic/SingletonStorageCollection.h"
#include "core/typedef/CoreTypedef.h"
#include "core/utils/MemoryUtils.h"

namespace GpgFrontend {

/**
 * @brief Look up an existing singleton instance for the given type and channel.
 *
 * Acquires the per-channel lock before querying SingletonStorageCollection.
 *
 * @param type type_info of the singleton type
 * @param channel channel ID to look up
 * @return pointer to the existing ChannelObject, or nullptr if not found
 */
auto GF_CORE_EXPORT GetChannelObjectInstance(const std::type_info& type,
                                             int channel) -> ChannelObject*;

/**
 * @brief Store a new singleton instance for the given type and channel.
 *
 * Acquires the per-channel lock before inserting into
 * SingletonStorageCollection.
 *
 * @param type type_info of the singleton type
 * @param channel channel ID to assign
 * @param channel_object owning pointer to the new instance
 * @return raw pointer to the stored instance
 */
auto GF_CORE_EXPORT CreateChannelObjectInstance(
    const std::type_info& type, int channel,
    SecureUniquePtr<ChannelObject> channel_object) -> ChannelObject*;

/**
 * @brief Return the per-type mutex used to guard GetInstance create-or-get.
 *
 * Each type has its own mutex so that concurrent GetInstance() calls for
 * different types do not block each other.
 *
 * @param type type_info of the singleton type
 * @return reference to the per-type mutex
 */
auto GF_CORE_EXPORT GetGlobalFunctionObjectTypeLock(const std::type_info& type)
    -> std::mutex&;

/**
 * @brief Remove the instance of @p type on @p channel from storage, if any,
 * and hand it over. Called with the type lock held.
 *
 * @param type type_info of the singleton type
 * @param channel channel ID
 * @return the instance, or null
 */
auto GF_CORE_EXPORT TakeChannelObjectInstance(const std::type_info& type,
                                              int channel) -> ChannelObjectPtr;

/**
 * @brief Keep an instance CreateInstance() replaced alive for good.
 *
 * Whoever looked it up may still be using it; a leak beats freeing it under
 * them, and it only happens when a channel is looked up mid-build.
 */
void GF_CORE_EXPORT KeepSupersededObject(ChannelObjectPtr object);

/**
 * @brief Whether any engine-scoped object lives on @p channel.
 */
auto GF_CORE_EXPORT HasEngineScopedObjects(int channel) -> bool;

/**
 * @brief Note that an engine-scoped object of @p type now lives on @p channel.
 *
 * Kept in creation order per channel. An object's dependencies are always
 * created before it -- they are reached from its member initialisers -- so the
 * reverse of this order releases dependents first.
 */
void GF_CORE_EXPORT RecordEngineScopedObject(const std::type_info& type,
                                             int channel);

/**
 * @brief Destroy every engine-scoped object on @p channel, newest first.
 *
 * Only for a channel handle nothing can reach any more: a retired one whose
 * last lease is gone. Process-wide singletons are not engine-scoped and are
 * never touched, whatever channel they live on.
 *
 * @param channel the channel to clear
 * @return how many objects were destroyed
 */
auto GF_CORE_EXPORT ReleaseEngineScopedChannel(int channel) -> int;

/**
 * @brief Take every engine-scoped object off @p channel, without destroying
 * them.
 *
 * What ReleaseEngineScopedChannel() does, split in two: once this returns no
 * lookup reaches the objects, and whoever holds the list destroys them --
 * front to back, which is newest first -- on a thread of its choosing.
 *
 * @param channel the channel to clear
 * @return the objects, newest first
 */
auto GF_CORE_EXPORT TakeEngineScopedChannel(int channel)
    -> std::vector<ChannelObjectPtr>;

/**
 * @brief Called after an engine-scoped object was created on @p channel.
 *
 * A channel whose objects were already reclaimed is never reclaimed again on
 * its own, so whatever a stale caller rebuilds there would live for the rest
 * of the run. Said loudly, and the channel is put up for reclamation again.
 * Must be called with no function-object lock held: the reclaimer may run
 * inline.
 *
 * @param type the type just created
 * @param channel the channel it was created on
 */
void GF_CORE_EXPORT NoteEngineScopedObjectCreated(const std::type_info& type,
                                                  int channel);

/**
 * @brief Whether @p T belongs to one key database's engine context.
 *
 * Opted into with `static constexpr bool kEngineScoped = true;`. Anything that
 * does not say so is process-wide and is never released per channel.
 */
template <typename T, typename = void>
struct IsEngineScoped : std::false_type {};

template <typename T>
struct IsEngineScoped<T, std::void_t<decltype(T::kEngineScoped)>>
    : std::bool_constant<T::kEngineScoped> {};

/**
 * @brief CRTP base that provides per-channel singleton lifecycle management.
 *
 * Derive from SingletonFunctionObject<T> to gain GetInstance(),
 * CreateInstance(), ReleaseChannel(), and related helpers. Instances are
 * created on first access, stored in SingletonStorage, and retrieved by channel
 * ID. Copy and move are deleted; construction is protected.
 *
 * @tparam T the concrete derived type (CRTP)
 */
template <typename T>
class SingletonFunctionObject : public ChannelObject {
 public:
  SingletonFunctionObject(const SingletonFunctionObject<T>&) = delete;
  auto operator=(const SingletonFunctionObject<T>&)
      -> SingletonFunctionObject& = delete;
  SingletonFunctionObject(T&&) = delete;
  SingletonFunctionObject(const T&) = delete;
  void operator=(const T&) = delete;

  /**
   * @brief Return the T singleton for the given channel, creating it if needed.
   *
   * Thread-safe. T is looked up and, when absent, constructed while the
   * per-type lock is held (the storage takes its own per-channel lock inside
   * that). So T's constructor, and its member initialisers, must never call
   * T::GetInstance() for any channel: the type lock is not recursive and that
   * call deadlocks. Other types' GetInstance() is fine there, as long as no
   * cycle leads back to T. For a context that is slow to build, use
   * CreateInstance(), which builds outside the lock.
   *
   * @param channel channel ID to retrieve (defaults to
   * kGpgFrontendDefaultChannel)
   * @return reference to the T singleton on that channel
   */
  static auto GetInstance(int channel = GpgFrontend::kGpgFrontendDefaultChannel)
      -> T& {
    static_assert(std::is_base_of_v<SingletonFunctionObject<T>, T>,
                  "T not derived from SingletonFunctionObject<T>");

    const auto& type = typeid(T);
    ChannelObject* channel_object = nullptr;
    bool created = false;
    {
      std::lock_guard<std::mutex> guard(GetGlobalFunctionObjectTypeLock(type));
      channel_object = GetChannelObjectInstance(type, channel);
      if (channel_object == nullptr) {
        channel_object = CreateChannelObjectInstance(
            type, channel,
            ConvertToChannelObjectPtr(SecureCreateUniqueObject<T>(channel)));
        if constexpr (IsEngineScoped<T>::value) {
          RecordEngineScopedObject(type, channel);
          created = true;
        }
      }
    }
    if (created) NoteEngineScopedObjectCreated(type, channel);
    return *static_cast<T*>(channel_object);
  }

  /**
   * @brief Create or replace the T singleton for the given channel using a
   * custom factory.
   *
   * The factory must return a ChannelObjectPtr owning a T instance.
   *
   * @param channel channel ID to assign
   * @param factory callable returning a ChannelObjectPtr
   * @return reference to the newly stored T instance
   */
  static auto CreateInstance(
      int channel, const std::function<ChannelObjectPtr(void)>& factory) -> T& {
    static_assert(std::is_base_of_v<SingletonFunctionObject<T>, T>,
                  "T not derived from SingletonFunctionObject<T>");

    const auto& type = typeid(T);

    // Built outside the type lock: building a context opens its database and
    // starts its agent, seconds during which every GetInstance() of this type,
    // on any channel, would otherwise wait -- the GUI among them.
    auto object = factory();

    ChannelObjectPtr superseded;
    ChannelObject* channel_object = nullptr;
    {
      std::lock_guard<std::mutex> guard(GetGlobalFunctionObjectTypeLock(type));
      // Something looked the channel up while it was being built and got an
      // empty stand-in, which it may still be using: kept alive, not freed.
      superseded = TakeChannelObjectInstance(type, channel);
      channel_object =
          CreateChannelObjectInstance(type, channel, std::move(object));
      if constexpr (IsEngineScoped<T>::value) {
        RecordEngineScopedObject(type, channel);
      }
    }
    if (superseded != nullptr) KeepSupersededObject(std::move(superseded));
    return *static_cast<T*>(channel_object);
  }

  /**
   * @brief Destroy and remove the T singleton for the given channel.
   *
   * @param channel channel ID whose instance should be released
   */
  static void ReleaseChannel(int channel) {
    SingletonStorageCollection::GetInstance()
        ->GetSingletonStorage(typeid(T))
        ->ReleaseChannel(channel);
  }

  /**
   * @brief Return the default channel identifier (kGpgFrontendDefaultChannel).
   *
   * @return default channel ID
   */
  static auto GetDefaultChannel() -> int {
    return ChannelObject::GetDefaultChannel();
  }

  /**
   * @brief Return the channel ID this instance is associated with.
   *
   * @return channel ID
   */
  [[nodiscard]] auto GetChannel() const -> int {
    return ChannelObject::GetChannel();
  }

  /**
   * @brief Return all channel IDs that currently have a live T instance.
   *
   * @return list of active channel IDs for type T
   */
  static auto GetAllChannelId() -> QList<int> {
    return SingletonStorageCollection::GetInstance()
        ->GetSingletonStorage(typeid(T))
        ->GetAllChannelId();
  }

 protected:
  /**
   * @brief Construct on the default channel.
   */
  SingletonFunctionObject() = default;

  /**
   * @brief Construct on the given channel.
   *
   * @param channel channel ID for this instance
   */
  explicit SingletonFunctionObject(int channel)
      : ChannelObject(channel, typeid(T).name()) {}

  /**
   * @brief Virtual destructor to allow correct cleanup of derived types.
   */
  virtual ~SingletonFunctionObject() = default;
};
}  // namespace GpgFrontend
