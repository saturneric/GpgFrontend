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

#include <any>
#include <functional>
#include <optional>

#include "core/typedef/CoreTypedef.h"
#include "core/utils/MemoryUtils.h"

namespace GpgFrontend::Module {

using Namespace = QString;
using Key = QString;
using LPCallback = std::function<void(Namespace, Key, int, std::any)>;

/**
 * @brief Hierarchical runtime key-value registry for inter-module
 * communication.
 *
 * Values are stored in a tree indexed by (Namespace, Key) pairs. Modules can
 * publish typed values, retrieve them, subscribe to change notifications, and
 * enumerate child keys. Each publish increments a per-node version counter
 * and emits SignalPublish.
 */
class GlobalRegisterTable : public QObject {
  Q_OBJECT
 public:
  friend class GlobalRegisterTableTreeModel;

  /**
   * @brief Construct an empty register table.
   */
  GlobalRegisterTable();

  ~GlobalRegisterTable() override;

  /**
   * @brief Publish a value under the given namespace and key.
   *
   * Creates intermediate tree nodes as needed. Increments the node version
   * and emits SignalPublish.
   *
   * @param ns namespace string
   * @param key key string within the namespace; empty names the namespace
   * itself, as for every method here
   * @param value typed value to store
   * @return true on success
   */
  auto PublishKV(Namespace ns, Key key, std::any value) -> bool;

  /**
   * @brief Remove the value under the given namespace and key, together with
   * everything published beneath it.
   *
   * Namespaces left empty by the removal are pruned as well. Emits
   * SignalRemove.
   *
   * @param ns namespace string
   * @param key key string; empty removes the whole namespace
   * @return true if something was removed, false if nothing was there
   */
  auto RemoveKV(Namespace ns, Key key) -> bool;

  /**
   * @brief Add @p delta to the counter under the given namespace and key.
   *
   * The read and the write happen under one lock, so concurrent increments
   * are never lost. A missing (or non-integer) value counts from zero; the
   * result is stored as qint64. Emits SignalPublish.
   *
   * @param ns namespace string
   * @param key key string
   * @param delta amount to add
   * @return the counter after the increment
   */
  auto IncrementKV(Namespace ns, Key key, qint64 delta = 1) -> qint64;

  /**
   * @brief Retrieve the value stored under the given namespace and key.
   *
   * @param ns namespace string
   * @param key key string
   * @return the stored value if present, or empty if not found
   */
  auto LookupKV(Namespace ns, Key key) -> std::optional<std::any>;

  /**
   * @brief Subscribe to change notifications for a namespace/key pair.
   *
   * @p callback is invoked (via Qt signal) each time the value is published.
   * The subscription is automatically removed when @p obj is destroyed.
   *
   * @param obj QObject whose lifetime bounds the subscription
   * @param ns namespace string
   * @param key key string
   * @param callback function called with (namespace, key, version, value) on
   * each publish
   * @return true if the subscription was registered successfully
   */
  auto ListenPublish(QObject* obj, Namespace ns, Key key, LPCallback callback)
      -> bool;

  /**
   * @brief List all direct child keys under the given namespace/key node.
   *
   * @param n namespace string
   * @param k parent key string; empty lists the namespace's own keys
   * @return list of child key strings
   */
  auto ListChildKeys(Namespace n, Key k) -> QList<Key>;

 signals:
  /**
   * @brief Emitted whenever a value is published via PublishKV.
   *
   * @param ns namespace of the published value
   * @param key key of the published value
   * @param version new version number of the node
   * @param value the published value
   */
  void SignalPublish(Namespace ns, Key key, int version, std::any value);

  /**
   * @brief Emitted whenever a value (and its subtree) is removed via RemoveKV.
   *
   * @param ns namespace of the removed value
   * @param key key of the removed value
   */
  void SignalRemove(Namespace ns, Key key);

 private:
  class Impl;
  SecureUniquePtr<Impl> p_;
};

}  // namespace GpgFrontend::Module
