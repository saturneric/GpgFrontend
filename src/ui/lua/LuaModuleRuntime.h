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

#include <QCborMap>
#include <QObject>
#include <algorithm>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "sdk/GFSDKCommand.hpp"
#include "ui/lua/LuaAnchors.h"
#include "ui/lua/LuaState.h"
#include "ui/lua/LuaValue.h"

namespace GpgFrontend::UI::Lua {

/// The document a context describes. Never its content.
struct UiDocument {
  qint64 id = 0;
  QString type;
  bool modified = false;
  /// Asked only if the script asks; may read the document, so it is lazy.
  std::function<bool()> has_openpgp;
};

/// The file a context describes: one regular file the user pointed at in the
/// file browser. Never its content.
struct UiFile {
  QString path;  ///< absolute
  QString name;  ///< the last path component
  qint64 size = 0;
};

/// The situation one entry into Lua sees. Built by the Host, per entry.
struct UiContext {
  std::optional<UiDocument> document;
  bool has_selection = false;
  std::optional<gf::cmd::KeyRef> key;
  /// Every selected key, where an anchor has a selection; `key` is also set
  /// when exactly one is selected.
  std::vector<gf::cmd::KeyRef> keys;
  /// The keys acted on include a key group, which `keys` leaves out: an
  /// action that works key by key should not offer itself then.
  bool has_key_group = false;
  std::optional<UiFile> file;
};

/// The key a gf.Key handle names: id 0 is ctx.key, id n is ctx.keys[n - 1].
inline auto ContextKey(const UiContext& ctx, qint64 id)
    -> const gf::cmd::KeyRef* {
  if (id == 0) return ctx.key ? &*ctx.key : nullptr;
  if (id < 1 || id > static_cast<qint64>(ctx.keys.size())) return nullptr;
  return &ctx.keys[static_cast<size_t>(id - 1)];
}

/// What an action's update() said, checked.
struct ActionState {
  bool visible = false;
  bool enabled = false;
  bool checked = false;
  bool has_checked = false;
  bool attention = false;  ///< the command reports GF_CMD_STATE_ATTENTION
  QCborMap args;
  std::vector<gf::cmd::Blob> blobs;
  QString error;  ///< empty when update() ran and its result was valid
};

struct ActionInfo {
  QString id;  ///< "<module id>.<script id>"
  QString anchor;
  QString command;
  int order = 0;
  QString icon;
  QString shortcut;  ///< portable key sequence text; menu anchors only
  QString chunk;
  bool disabled = false;  ///< after an error that must not repeat
  QString last_error;
};

struct MountInfo {
  QString id;
  AnchorKind kind = AnchorKind::kDIALOG;
  QString widget;  ///< the native widget registration's id
  bool factory = false;
  QString section;
  QString document_type;
  QStringList extensions;
  /// The document view asks for a compact Status Panel while it is current.
  bool compact_status = false;
  /// The view reads and writes the document's file itself.
  bool module_persisted = false;
  /// A page's crypto subject is a document of this type: the Host's
  /// Operations menu runs that type's operations on it. Empty: none.
  QString crypto_type;
  int order = 0;
  QString chunk;
};

struct SubscriptionInfo {
  QString id;
  QString event;
  QString chunk;
  bool disabled = false;
  QString last_error;
};

/// Everything the Module Controller shows about one module's UI script.
struct LuaRuntimeSnapshot {
  QString module;
  size_t memory_used = 0;
  size_t memory_limit = 0;
  QStringList chunks;
  QList<ActionInfo> actions;
  QList<MountInfo> mounts;
  QList<SubscriptionInfo> subscriptions;
  QStringList native_widgets;
  int pending_calls = 0;
  int held_blobs = 0;  ///< result Blobs the script has not passed on yet
  QString last_error;
  bool torn_down = false;
};

/**
 * @brief One module's UI script: its sandboxed state and what it registered.
 *
 * Owned by the thread that created it -- the GUI thread in the application
 * -- and entered only from there. The Host calls Evaluate() before showing
 * an action, Trigger() when the user activates one, and Deliver() for the
 * closed set of UI events; the script never runs otherwise.
 *
 * Every handle the script holds is plain data resolved against this
 * runtime's tables. Tearing the runtime down therefore invalidates every
 * handle at once, and nothing in Lua can point into C++ that is gone.
 */
class GF_UI_EXPORT LuaModuleRuntime : public QObject {
  Q_OBJECT

 public:
  friend struct LuaApi;

  LuaModuleRuntime(QString module, uint32_t caps, LuaState::Limits limits = {});
  ~LuaModuleRuntime() override;

  [[nodiscard]] auto Module() const -> const QString& { return module_; }
  [[nodiscard]] auto Caps() const -> uint32_t { return caps_; }

  /**
   * @brief Load and run one script chunk.
   *
   * When it fails, the actions, subscriptions and mounts the chunk registered
   * are dropped. Anything else it did before failing stays: values it wrote
   * with `state.set`, and handles and anchors it obtained.
   *
   * During another entry (a nested event loop) the load is queued to run
   * after that entry, and true means queued: a failure then is logged and
   * recorded as the module's last error.
   */
  auto Load(const QByteArray& source, const QString& chunk, QString* error)
      -> bool;

  [[nodiscard]] auto Actions(const QString& anchor = {}) const
      -> QList<ActionInfo>;
  [[nodiscard]] auto Mounts() const -> QList<MountInfo>;
  [[nodiscard]] auto Subscriptions() const -> QList<SubscriptionInfo>;

  /// Entries in the runtime's handle tables. Diagnostic: equal values share
  /// one, so this follows what a script named, not how often.
  [[nodiscard]] auto HandleCount() const -> qsizetype {
    return commands_.size() + anchors_.size() + natives_.size() +
           document_refs_.size() + key_refs_.size();
  }

  /// Run an action's update() against @p ctx. Pure: it may read, not act.
  auto Evaluate(const QString& action_id, const UiContext& ctx) -> ActionState;

  /**
   * @brief The user activated an action.
   *
   * update() runs again against a FRESH context, its result is checked
   * again, and the command is invoked only if the action is still visible
   * and enabled -- so what runs is what the user is looking at now, not what
   * was true when the menu opened.
   *
   * @return the registry's status for the invocation
   */
  auto Trigger(const QString& action_id, const UiContext& ctx) -> int;

  /// A UI event, to the subscriptions for it. Unknown events do nothing.
  void Deliver(const QString& event, const UiContext& ctx,
               qint64 document_id = 0);

  /// The events a script may subscribe to. Closed; not the event catalog.
  static auto Events() -> const QStringList&;

  /**
   * @brief Stop everything, in order. Idempotent.
   *
   *  1. no callback enters Lua from here on;
   *  2. outstanding command calls are cancelled, their continuations dropped;
   *  3. subscriptions and actions are removed;
   *  4. mounts are removed (their containers are closed by the Host);
   *  5. every handle is invalidated;
   *  6. the Lua state is closed.
   */
  void Teardown();

  /// Step 1 alone, safe from any thread: no callback enters Lua after this.
  void StopCallbacks() { stopping_.store(true); }

  /// Whether a call into the script is on the stack right now.
  [[nodiscard]] auto InEntry() const -> bool { return entry_depth_ > 0; }

  /**
   * @brief Hold @p self until the entry on the stack has returned.
   *
   * For whoever drops the last owner while InEntry(): deleting the runtime
   * then pulled the Lua state from under the call still running in it.
   */
  void KeepAliveUntilIdle(std::shared_ptr<LuaModuleRuntime> self);

  [[nodiscard]] auto Snapshot() const -> LuaRuntimeSnapshot;

  /// For tests: the teardown steps, in the order they ran.
  [[nodiscard]] auto TeardownLog() const -> const QStringList& {
    return teardown_log_;
  }

  /// For tests: the state, to reach its limits and fault injection.
  [[nodiscard]] auto State() -> LuaState* { return state_.get(); }

 signals:
  /// What the script registered changed; placements rebuild.
  void SignalChanged();

 private:
  enum class Phase { kIDLE, kLOAD, kPURE, kHANDLER };

  struct AnchorRef {
    const AnchorSpec* spec = nullptr;
    QString section;
    QString document_type;
    QStringList extensions;
    bool compact_status = false;
    bool module_persisted = false;
    QString crypto_type;
  };

  struct NativeRef {
    QString id;
    bool factory = false;
  };

  struct PendingCall {
    quint64 registry_call = 0;
    /// A Lua registry reference, or LUA_NOREF when none. Spelled as a number
    /// because this header does not include Lua's; the source checks it.
    static constexpr int kNoRef = -2;
    int continuation = kNoRef;
    QString command;
    QString source;
  };

  struct ActionEntry {
    ActionInfo info;
    int update = -2;  ///< registry ref, LUA_NOREF when none
  };

  struct SubscriptionEntry {
    SubscriptionInfo info;
    int handler = -2;
  };

  auto NextId() -> qint64 { return ++next_id_; }

  /// Most entries one handle table of a runtime holds. Equal values share an
  /// entry, so this bounds the distinct things a script named, not its calls.
  static constexpr qsizetype kMaxHandlesPerKind = 4096;

  /// Most result Blobs held for the script at once. A Blob handle frees
  /// nothing when the script drops it, and what it holds -- a document,
  /// decrypted text -- lies outside the script's memory limit; past this the
  /// oldest is let go.
  static constexpr qsizetype kMaxHeldBlobs = 64;

  /**
   * @brief The id already issued for a value equal to @p v, or a new one.
   *
   * Repeating a call (commands.get in every update, a ref to the same document
   * on every event) used to add an entry each time, for the life of the
   * module. When @p map is full the oldest entry makes room if @p evict, and
   * 0 (never an id) is returned otherwise.
   */
  template <typename V, typename Eq>
  auto IssueId(QHash<qint64, V>& map, const V& v, Eq eq, bool evict) -> qint64 {
    for (auto it = map.cbegin(); it != map.cend(); ++it) {
      if (eq(it.value(), v)) return it.key();
    }
    if (map.size() >= kMaxHandlesPerKind) {
      if (!evict) return 0;
      map.remove(*std::min_element(map.keyBegin(), map.keyEnd()));
    }
    const auto id = NextId();
    map.insert(id, v);
    return id;
  }

  static auto SameDocumentRef(const gf::cmd::DocumentRef& a,
                              const gf::cmd::DocumentRef& b) -> bool {
    return a.id == b.id && a.generation == b.generation && a.type == b.type;
  }
  static auto SameAnchorRef(const AnchorRef& a, const AnchorRef& b) -> bool {
    return a.spec == b.spec && a.section == b.section &&
           a.document_type == b.document_type && a.extensions == b.extensions &&
           a.compact_status == b.compact_status &&
           a.module_persisted == b.module_persisted &&
           a.crypto_type == b.crypto_type;
  }
  static auto SameKeyRef(const gf::cmd::KeyRef& a, const gf::cmd::KeyRef& b)
      -> bool {
    return a.channel == b.channel && a.key_id == b.key_id &&
           a.fingerprint == b.fingerprint && a.has_secret == b.has_secret;
  }
  void EndEntry();

  /// Around every call into the script. A handler that runs a nested event
  /// loop (a synchronous GUI command does) lets results, events and a
  /// teardown arrive while it is still on the stack; leaving the outermost
  /// entry is when they are let in.
  void enter_entry() { ++entry_depth_; }
  void leave_entry();
  auto CommandContextFor(const UiContext& ctx) const -> gf::cmd::CommandContext;
  auto Resolve(const Handle& h, std::vector<gf::cmd::Blob>* blobs,
               QString* error) -> std::optional<QCborValue>;
  auto CheckUpdateResult(const ActionEntry& action, const LuaTree& tree)
      -> ActionState;
  void Complete(qint64 call_handle, gf::cmd::RawResult result);
  void RecordError(const QString& where, const QString& what);

  QString module_;
  uint32_t caps_;
  std::unique_ptr<LuaState> state_;
  quint64 state_tag_;

  Phase phase_ = Phase::kIDLE;
  QString chunk_;                   ///< the chunk being loaded
  quint64 epoch_ = 1;               ///< bumped when every entry returns
  const UiContext* ctx_ = nullptr;  ///< valid during an entry only
  QString source_;                  ///< who the current entry acts as

  qint64 next_id_ = 0;
  QHash<qint64, QString> commands_;
  QHash<qint64, AnchorRef> anchors_;
  QHash<qint64, NativeRef> natives_;
  QHash<qint64, MountInfo> mount_handles_;
  QHash<qint64, PendingCall> calls_;
  QHash<qint64, gf::cmd::Blob> blobs_;
  QHash<qint64, gf::cmd::DocumentRef> document_refs_;
  QHash<qint64, gf::cmd::KeyRef> key_refs_;

  QList<ActionEntry> actions_;
  QList<MountInfo> mounts_;
  QList<SubscriptionEntry> subscriptions_;
  QStringList chunks_;

  std::atomic<bool> stopping_{false};
  bool torn_down_ = false;

  int entry_depth_ = 0;
  bool teardown_pending_ = false;
  QList<std::function<void()>> deferred_;  ///< arrived during an entry
  std::shared_ptr<LuaModuleRuntime> keep_alive_;
  QString last_error_;

  /// Where a command result is posted, from whatever thread the provider
  /// completes on. Shared with every pending callback, so it outlives the
  /// runtime for as long as one could still post: a check of a QPointer to
  /// the runtime, followed by a post to it, races its destruction. Released
  /// with deleteLater, on its own thread.
  std::shared_ptr<QObject> mailbox_{new QObject(),
                                    [](QObject* o) { o->deleteLater(); }};
  QStringList teardown_log_;
};

}  // namespace GpgFrontend::UI::Lua
