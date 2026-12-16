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

#include <QCborValue>
#include <QCoreApplication>
#include <QThread>
#include <QWidget>

#include "GFHostImpl.h"
#include "GFSDKHostApi.h"
#include "private/GFHostContext.h"
#include "private/GFHostEnter.h"
#include "private/GFHostGate.h"
#include "private/GFHostTransfer.h"
#include "private/GFHostVersioned.h"
#include "private/GFSDKPrivate.h"
#include "shell/present/InfoBoardReport.h"
#include "ui/lua/NativeInstances.h"
#include "ui/lua/NativeWidgetRegistry.h"

/**
 * @file GFHostNative.cpp
 * @brief Native widgets: the module's typed ops, adapted for the Host's
 *        containers, and the module's notifications, checked.
 *
 * Only one pointer ever crosses: the module's widget, from the module to the
 * Host, from `create`. Everything else is an instance number, and every
 * notification a module sends about one is refused unless the instance is
 * the module's own and of the kind the notification is for.
 */

namespace {

using gf_sdk_internal::EnterModule;
using GpgFrontend::GFBuffer;
using GpgFrontend::UI::NativeCloseAnswer;
using GpgFrontend::UI::NativeInstances;
using GpgFrontend::UI::NativeWidgetEntry;
using GpgFrontend::UI::NativeWidgetKind;
using GpgFrontend::UI::NativeWidgetRegistry;

/// Borrowed bytes, as a handle the module may read for one call.
struct Lent : gf_sdk_internal::LentBuffer {
  Lent(const QByteArray& bytes, const QString& module)
      : LentBuffer(GFBuffer(bytes), module, "native.lent") {}
};

/// A handle the module returned, taken over by the Host.
auto Take(GFBufferRef ref) -> std::optional<QByteArray> {
  if (ref == nullptr) return std::nullopt;
  const auto b = gf_sdk_internal::TakeBufferForTransfer(ref, "native.return");
  if (!b.has_value()) return std::nullopt;
  return b->ConvertToQByteArray();
}

/// The kinds' shared `crypto_ops`: the operations instance @c i offers, or
/// nothing when the module does not answer.
template <typename Fn>
auto CryptoOpsAdapter(Fn fn, void* user, const QByteArray& m) {
  return [=](quint64 i) -> std::optional<uint32_t> {
    std::optional<uint32_t> out;
    EnterModule(m, [&] {
      uint32_t bits = 0;
      if (fn(user, i, &bits) == 0) out = bits;
    });
    return out;
  };
}

/// The kinds' shared `crypto_op_tip`: the module's tip for one operation.
template <typename Fn>
auto CryptoOpTipAdapter(Fn fn, void* user, const QByteArray& m) {
  return [=](quint64 i, uint32_t op) -> std::optional<QString> {
    std::optional<QString> tip;
    EnterModule(m, [&] {
      GFBufferRef text = nullptr;
      const bool given = fn(user, i, op, &text) == 0;
      const auto b = Take(text);
      if (given && b.has_value()) tip = QString::fromUtf8(*b);
    });
    return tip;
  };
}

/// The kinds' shared `opened`: the arguments, lent as CBOR for the call.
template <typename Fn>
auto OpenedAdapter(Fn fn, void* user, const QByteArray& m,
                   const QString& module) {
  return [=](quint64 i, const QCborMap& args) {
    EnterModule(m, [&] {
      const Lent lent(QCborValue(args).toCbor(), module);
      fn(user, i, lent.ref);
    });
  };
}

auto Kind(int k) -> std::optional<NativeWidgetKind> {
  switch (k) {
    case GF_NATIVE_DOCUMENT:
      return NativeWidgetKind::kDOCUMENT;
    case GF_NATIVE_SETTINGS:
      return NativeWidgetKind::kSETTINGS;
    case GF_NATIVE_DIALOG:
      return NativeWidgetKind::kDIALOG;
    case GF_NATIVE_PAGE:
      return NativeWidgetKind::kPAGE;
    default:
      return std::nullopt;
  }
}

/// What close_requested and close_decided answer, but for close_decided's
/// "not supported": 0 it may, positive it stays, negative the view failed.
auto CloseAnswer(int r) -> NativeCloseAnswer {
  if (r == 0) return NativeCloseAnswer::kMAY;
  return r > 0 ? NativeCloseAnswer::kKEEP : NativeCloseAnswer::kFAILED;
}

void AdaptDocument(NativeWidgetEntry& e, const GFDocumentWidgetOps ops,
                   void* user, const QByteArray& m) {
  const auto module = QString::fromUtf8(m);
  auto& d = e.document;
  // Each member is optional in the table; an absent one is simply not asked.
  if (ops.load != nullptr) {
    d.load = [=](quint64 i, const QByteArray& bytes) {
      EnterModule(m, [&] {
        const Lent lent(bytes, module);
        ops.load(user, i, lent.ref);
      });
    };
  }
  if (ops.save != nullptr) {
    d.save = [=](quint64 i) -> std::optional<QByteArray> {
      std::optional<QByteArray> out;
      EnterModule(m, [&] { out = Take(ops.save(user, i)); });
      return out;
    };
  }
  if (ops.is_dirty != nullptr) {
    d.is_dirty = [=](quint64 i) {
      bool dirty = false;
      EnterModule(m, [&] { dirty = ops.is_dirty(user, i) != 0; });
      return dirty;
    };
  }
  if (ops.crypto_ops != nullptr) {
    d.crypto_ops = CryptoOpsAdapter(ops.crypto_ops, user, m);
  }
  if (ops.suggested_file_name != nullptr) {
    d.suggested_file_name = [=](quint64 i) {
      QString name;
      EnterModule(m, [&] {
        const auto b = Take(ops.suggested_file_name(user, i));
        if (b.has_value()) name = QString::fromUtf8(*b);
      });
      return name;
    };
  }
  if (ops.apply_verification != nullptr) {
    d.apply_verification = [=](quint64 i, const QByteArray& json) {
      EnterModule(m, [&] {
        const Lent lent(json, module);
        ops.apply_verification(user, i, lent.ref);
      });
    };
  }
  if (ops.append_text != nullptr) {
    d.append_text = [=](quint64 i, const QString& text) {
      bool taken = false;
      EnterModule(m, [&] {
        const Lent lent(text.toUtf8(), module);
        taken = ops.append_text(user, i, lent.ref) != 0;
      });
      return taken;
    };
  }
  if (ops.attach_public_key != nullptr) {
    d.attach_public_key = [=](quint64 i, const QByteArray& key,
                              const QString& name) {
      bool taken = false;
      EnterModule(m, [&] {
        const Lent lent(key, module);
        const auto n = name.toUtf8();
        taken = ops.attach_public_key(user, i, lent.ref, n.constData()) != 0;
      });
      return taken;
    };
  }
  if (ops.apply_font != nullptr) {
    d.apply_font = [=](quint64 i, const QString& family, int size) {
      EnterModule(m, [&] {
        const auto f = family.toUtf8();
        ops.apply_font(user, i, f.constData(), size);
      });
    };
  }
  if (ops.wipe_content != nullptr) {
    d.wipe_content = [=](quint64 i) {
      EnterModule(m, [&] { ops.wipe_content(user, i); });
    };
  }
  if (ops.prepare_save != nullptr) {
    d.prepare_save = [=](quint64 i, const QByteArray& bytes)
        -> std::optional<std::optional<QByteArray>> {
      std::optional<std::optional<QByteArray>> out;
      const bool entered = EnterModule(m, [&] {
        const Lent lent(bytes, module);
        GFBufferRef replaced = nullptr;
        if (ops.prepare_save(user, i, lent.ref, &replaced) != 0) {
          if (replaced != nullptr) Take(replaced);
          return;  // cancelled
        }
        out = Take(replaced);
      });
      if (!entered) return std::optional<QByteArray>{};  // module gone
      return out;
    };
  }
  if (ops.open_path != nullptr) {
    d.open_path = [=](quint64 i, const QString& path) {
      bool taken = false;
      EnterModule(m, [&] {
        const auto p = path.toUtf8();
        taken = ops.open_path(user, i, p.constData()) == 0;
      });
      return taken;
    };
  }
  if (ops.save_requested != nullptr) {
    d.save_requested = [=](quint64 i, bool save_as) {
      bool taken = false;
      EnterModule(m, [&] {
        taken = ops.save_requested(user, i, save_as ? 1 : 0) == 0;
      });
      return taken;
    };
  }
  if (ops.close_requested != nullptr) {
    d.close_requested = [=](quint64 i) {
      // A module that cannot be entered any more cannot object.
      auto answer = NativeCloseAnswer::kMAY;
      EnterModule(m,
                  [&] { answer = CloseAnswer(ops.close_requested(user, i)); });
      return answer;
    };
  }
  if (ops.find_requested != nullptr) {
    d.find_requested = [=](quint64 i) {
      EnterModule(m, [&] { ops.find_requested(user, i); });
    };
  }
  if (ops.encrypt_requested != nullptr) {
    d.encrypt_requested = [=](quint64 i) {
      bool taken = false;
      EnterModule(m, [&] { taken = ops.encrypt_requested(user, i) == 0; });
      return taken;
    };
  }
  if (ops.decrypt_requested != nullptr) {
    d.decrypt_requested = [=](quint64 i) {
      bool taken = false;
      EnterModule(m, [&] { taken = ops.decrypt_requested(user, i) == 0; });
      return taken;
    };
  }
  if (ops.crypto_op_tip != nullptr) {
    d.crypto_op_tip = CryptoOpTipAdapter(ops.crypto_op_tip, user, m);
  }
  if (ops.save_allowed != nullptr) {
    d.save_allowed = [=](quint64 i) {
      // A module that cannot be entered any more saves nothing either way.
      bool allowed = true;
      EnterModule(m, [&] { allowed = ops.save_allowed(user, i) != 0; });
      return allowed;
    };
  }
  if (ops.close_decided != nullptr) {
    d.close_decided = [=](quint64 i,
                          bool save) -> std::optional<NativeCloseAnswer> {
      // A module that cannot be entered any more cannot object.
      std::optional<NativeCloseAnswer> answer = NativeCloseAnswer::kMAY;
      EnterModule(m, [&] {
        const int r = ops.close_decided(user, i, save ? 1 : 0);
        // -1 alone is "not supported"; see the op's comment.
        answer = r == -1 ? std::nullopt : std::optional(CloseAnswer(r));
      });
      return answer;
    };
  }
  if (ops.preferred_signer != nullptr) {
    d.preferred_signer = [=](quint64 i) {
      QString fpr;
      EnterModule(m, [&] {
        const auto b = Take(ops.preferred_signer(user, i));
        if (b.has_value()) fpr = QString::fromUtf8(*b);
      });
      return fpr;
    };
  }
  if (ops.recovery_state != nullptr) {
    d.recovery_state = [=](quint64 i) {
      QByteArray state;
      EnterModule(m, [&] {
        auto b = Take(ops.recovery_state(user, i));
        if (b.has_value()) state = std::move(*b);
      });
      return state;
    };
  }
  if (ops.restore_recovery_state != nullptr) {
    d.restore_recovery_state = [=](quint64 i, const QByteArray& state) {
      EnterModule(m, [&] {
        const Lent lent(state, module);
        ops.restore_recovery_state(user, i, lent.ref);
      });
    };
  }
  if (ops.prepare_recovery != nullptr) {
    d.prepare_recovery = [=](quint64 i) {
      // A module that cannot be entered any more cannot hand anything over:
      // the user is asked, as for any close.
      bool ready = false;
      EnterModule(m, [&] { ready = ops.prepare_recovery(user, i) == 0; });
      return ready;
    };
  }
  if (ops.source_policy != nullptr) {
    d.source_lock = [=](quint64 i) -> std::optional<QString> {
      std::optional<QString> reason;
      EnterModule(m, [&] {
        GFBufferRef text = nullptr;
        if (ops.source_policy(user, i, &text) == 0) {
          const auto b = Take(text);
          reason = b.has_value() ? QString::fromUtf8(*b) : QString();
        } else if (text != nullptr) {
          Take(text);
        }
      });
      return reason;
    };
  }
}

void AdaptPage(NativeWidgetEntry& e, const GFPageWidgetOps ops, void* user,
               const QByteArray& m) {
  const auto module = QString::fromUtf8(m);
  auto& p = e.page;
  if (ops.opened != nullptr) {
    p.opened = OpenedAdapter(ops.opened, user, m, module);
  }
  if (ops.close_requested != nullptr) {
    p.close_requested = [=](quint64 i) {
      // A module that cannot be entered any more cannot object.
      bool allow = true;
      EnterModule(m, [&] { allow = ops.close_requested(user, i) != 0; });
      return allow;
    };
  }
  if (ops.wipe_content != nullptr) {
    p.wipe_content = [=](quint64 i) {
      EnterModule(m, [&] { ops.wipe_content(user, i); });
    };
  }
  if (ops.crypto_ops != nullptr) {
    p.crypto_ops = CryptoOpsAdapter(ops.crypto_ops, user, m);
  }
  if (ops.crypto_subject != nullptr) {
    p.crypto_subject =
        [=](quint64 i) -> std::optional<std::pair<QByteArray, quint64>> {
      std::optional<std::pair<QByteArray, quint64>> out;
      EnterModule(m, [&] {
        uint64_t token = 0;
        const auto bytes = Take(ops.crypto_subject(user, i, &token));
        if (bytes.has_value()) out = std::make_pair(*bytes, quint64{token});
      });
      return out;
    };
  }
  if (ops.apply_output != nullptr) {
    p.apply_output = [=](quint64 i, quint64 token, const QByteArray& bytes) {
      EnterModule(m, [&] {
        const Lent lent(bytes, module);
        ops.apply_output(user, i, token, lent.ref);
      });
    };
  }
  if (ops.apply_verification != nullptr) {
    p.apply_verification = [=](quint64 i, quint64 token,
                               const QByteArray& json) {
      EnterModule(m, [&] {
        const Lent lent(json, module);
        ops.apply_verification(user, i, token, lent.ref);
      });
    };
  }
  if (ops.crypto_op_tip != nullptr) {
    p.crypto_op_tip = CryptoOpTipAdapter(ops.crypto_op_tip, user, m);
  }
  if (ops.crypto_requested != nullptr) {
    p.crypto_requested = [=](quint64 i, uint32_t op) {
      bool taken = false;
      EnterModule(m, [&] { taken = ops.crypto_requested(user, i, op) == 1; });
      return taken;
    };
  }
}

// ------------------------------------------------------------------ thunks

auto RegisterWidget(GFHostContextRef ctx, const GFNativeWidgetSpec* spec)
    -> int {
  GATE(ctx, GF_HOST_CAP_UI | GF_HOST_CAP_UI_CUSTOM, "native.register_widget",
       -1);
  // The fields the spec first shipped with, not this build's sizeof; see
  // RegisterCommand in GFHostCommand.cpp.
  constexpr size_t kFirstShippedSize =
      offsetof(GFNativeWidgetSpec, dialog) + sizeof(void*);
  if (spec == nullptr || spec->struct_size < kFirstShippedSize) return -1;
  const auto versioned = gf_sdk_internal::CopyVersioned(*spec);
  spec = &versioned;
  if (spec->name == nullptr || spec->create == nullptr) return -1;
  const auto kind = Kind(spec->kind);
  if (!kind.has_value()) return -1;
  // Exactly the ops table the kind says.
  const bool fits =
      (*kind == NativeWidgetKind::kDOCUMENT) == (spec->document != nullptr) &&
      (*kind == NativeWidgetKind::kSETTINGS) == (spec->settings != nullptr) &&
      (*kind == NativeWidgetKind::kDIALOG) == (spec->dialog != nullptr) &&
      (*kind == NativeWidgetKind::kPAGE) == (spec->page != nullptr);
  if (!fits) {
    LOG_W() << "native widget" << spec->name
            << "does not carry exactly the ops its kind needs";
    return -1;
  }

  const auto module = gate.ModuleId();
  const auto m = module.toUtf8();
  NativeWidgetEntry e;
  e.owner = module;
  e.id = module + "." + GFStrView(spec->name);
  e.kind = *kind;
  e.multi_instance = spec->multi_instance != 0;
  e.title = GFStrView(spec->title);
  e.keywords = GFStrView(spec->keywords);
  e.suffix = GFStrView(spec->suffix);
  e.filter = GFStrView(spec->filter);
  e.icon = GFStrView(spec->icon);
  e.width = spec->width;
  e.height = spec->height;

  auto* const user = spec->user;
  const auto create = spec->create;
  const auto destroyed = spec->destroyed;
  e.create = [=](quint64 instance, const QCborMap& args) -> QWidget* {
    return gf_sdk_internal::AdoptModuleWidget(m, [&] {
      const Lent lent(QCborValue(args).toCbor(), module);
      return create(user, instance, lent.ref);
    });
  };
  if (destroyed != nullptr) {
    e.destroyed = [=](quint64 instance) {
      EnterModule(m, [&] { destroyed(user, instance); });
    };
  }

  if (spec->document != nullptr) {
    const auto ops = gf_sdk_internal::CopyVersioned(*spec->document);
    AdaptDocument(e, ops, user, m);
  }
  if (spec->settings != nullptr) {
    const auto ops = gf_sdk_internal::CopyVersioned(*spec->settings);
    if (ops.load != nullptr) {
      e.settings.load = [=](quint64 i) {
        EnterModule(m, [&] { ops.load(user, i); });
      };
    }
    if (ops.apply != nullptr) {
      e.settings.apply = [=](quint64 i) {
        bool ok = false;
        EnterModule(m, [&] { ok = ops.apply(user, i) == 0; });
        return ok;
      };
    }
  }
  if (spec->dialog != nullptr) {
    const auto ops = gf_sdk_internal::CopyVersioned(*spec->dialog);
    if (ops.opened != nullptr) {
      e.dialog.opened = OpenedAdapter(ops.opened, user, m, module);
    }
    if (ops.close_requested != nullptr) {
      e.dialog.close_requested = [=](quint64 i) {
        bool allow = true;
        EnterModule(m, [&] { allow = ops.close_requested(user, i) != 0; });
        return allow;
      };
    }
  }

  if (spec->page != nullptr) {
    AdaptPage(e, gf_sdk_internal::CopyVersioned(*spec->page), user, m);
  }

  return NativeWidgetRegistry::Instance().Register(std::move(e)) ? 0 : -1;
}

auto UnregisterWidget(GFHostContextRef ctx, const char* name) -> int {
  GATE(ctx, GF_HOST_CAP_UI | GF_HOST_CAP_UI_CUSTOM,
       "native.unregister_widget", -1);
  if (name == nullptr) return -1;
  const auto module = gate.ModuleId();
  return NativeWidgetRegistry::Instance().Unregister(
             module, module + "." + QString::fromUtf8(name))
             ? 0
             : -1;
}

/// Deliver a notification to the instance's container, on the GUI thread,
/// if -- and only if -- the instance is the caller's own and of @p kind.
template <typename Fn>
auto Notify(GFHostContextRef ctx, uint64_t instance, NativeWidgetKind kind,
            Fn fn) -> int {
  const auto module = gf_sdk_internal::ContextModuleId(ctx);
  auto deliver = [=]() -> int {
    auto* c = NativeInstances::Instance().ContainerFor(instance, module, kind);
    if (c == nullptr) return -1;
    fn(c);
    return 0;
  };
  auto* app = QCoreApplication::instance();
  if (app == nullptr || QThread::currentThread() == app->thread()) {
    return deliver();
  }
  // Queued, so 0 means only "accepted": the ownership check is made on
  // delivery, where a refusal can only be logged (see GFSDKUI.h).
  QMetaObject::invokeMethod(
      app,
      [deliver, module, instance]() {
        if (deliver() != 0) {
          LOG_W() << "a native notification from module" << module
                  << "for instance" << instance
                  << "was refused on delivery: not its own, or of another kind";
        }
      },
      Qt::QueuedConnection);
  return 0;
}

#define NATIVE_GATE(name)                                                   \
  GATE(ctx, GF_HOST_CAP_UI | GF_HOST_CAP_UI_CUSTOM, name, -1)

auto DocumentModified(GFHostContextRef ctx, uint64_t instance) -> int {
  NATIVE_GATE("native.document_modified");
  return Notify(ctx, instance, NativeWidgetKind::kDOCUMENT,
                [](auto* c) { c->OnModified(); });
}

auto DocumentShowSource(GFHostContextRef ctx, uint64_t instance, int source)
    -> int {
  NATIVE_GATE("native.document_show_source");
  return Notify(ctx, instance, NativeWidgetKind::kDOCUMENT,
                [source](auto* c) { c->OnShowSource(source != 0); });
}

auto DocumentRequestCrypto(GFHostContextRef ctx, uint64_t instance,
                           uint32_t op) -> int {
  NATIVE_GATE("native.document_request_crypto");
  return Notify(ctx, instance, NativeWidgetKind::kDOCUMENT,
                [op](auto* c) { c->OnRequestCrypto(op); });
}

auto DocumentOpsChanged(GFHostContextRef ctx, uint64_t instance) -> int {
  NATIVE_GATE("native.document_ops_changed");
  return Notify(ctx, instance, NativeWidgetKind::kDOCUMENT,
                [](auto* c) { c->OnOpsChanged(); });
}

auto DocumentSaved(GFHostContextRef ctx, uint64_t instance, const char* path,
                   const char* title) -> int {
  NATIVE_GATE("native.document_saved");
  return Notify(ctx, instance, NativeWidgetKind::kDOCUMENT,
                [p = GFStrView(path), t = GFStrView(title)](auto* c) {
                  c->OnSaved(p, t);
                });
}

auto DocumentResult(GFHostContextRef ctx, uint64_t instance,
                    const GFDocumentCryptoResult* in) -> int {
  NATIVE_GATE("native.document_result");
  if (in == nullptr || in->struct_size == 0) return -1;
  const auto r = gf_sdk_internal::CopyVersioned(*in);
  const auto module = gate.ModuleId();
  const auto reason = GFStrView(r.reason);
  // Analysed here, for the calling module, whose capsule it must be; which
  // view it is for is checked on delivery, as for every notification.
  auto info = gf_host::AnalyseDocumentResult(r.channel, r.operation, r.err,
                                             r.capsule_id, module, reason);
  if (!info.has_value()) return -1;

  GpgFrontend::GpgOperaResult result(*info);
  result.input_index = 0;
  result.op_info.inputHash = GFStrView(r.input_hash);

  // What became of the output, as the Host's own Encrypt and Decrypt record
  // it for the document they work on.
  GpgFrontend::InfoBoardBatchContext context;
  context.document_target = true;
  using GpgFrontend::OutputFate;
  switch (r.output) {
    case GF_DOCUMENT_OUTPUT_APPLIED:
      context.fates.insert(0, OutputFate::kAPPLIED);
      break;
    case GF_DOCUMENT_OUTPUT_APPLY_FAILED:
      context.fates.insert(0, OutputFate::kAPPLY_FAILED);
      context.output_errors[0].append(
          {GpgFrontend::OutputAction::kAPPLY_TO_DOCUMENT,
           {},
           std::nullopt,
           reason,
           GpgFrontend::OutputErrorOrigin::kAPPLICATION});
      break;
    default:
      context.fates.insert(0, OutputFate::kNOT_PRODUCED);
      break;
  }

  return Notify(ctx, instance, NativeWidgetKind::kDOCUMENT,
                [result, context](auto* c) { c->OnResult(result, context); });
}

auto SettingsRestartNeeded(GFHostContextRef ctx, uint64_t instance, int level)
    -> int {
  NATIVE_GATE("native.settings_restart_needed");
  return Notify(ctx, instance, NativeWidgetKind::kSETTINGS,
                [level](auto* c) { c->OnRestartNeeded(level); });
}

auto DialogClose(GFHostContextRef ctx, uint64_t instance) -> int {
  NATIVE_GATE("native.dialog_close");
  return Notify(ctx, instance, NativeWidgetKind::kDIALOG,
                [](auto* c) { c->OnClose(); });
}

auto PageOpsChanged(GFHostContextRef ctx, uint64_t instance) -> int {
  NATIVE_GATE("native.page_ops_changed");
  return Notify(ctx, instance, NativeWidgetKind::kPAGE,
                [](auto* c) { c->OnOpsChanged(); });
}

auto PageSubjectChanged(GFHostContextRef ctx, uint64_t instance) -> int {
  NATIVE_GATE("native.page_subject_changed");
  return Notify(ctx, instance, NativeWidgetKind::kPAGE,
                [](auto* c) { c->OnSubjectChanged(); });
}

auto PageClose(GFHostContextRef ctx, uint64_t instance) -> int {
  NATIVE_GATE("native.page_close");
  return Notify(ctx, instance, NativeWidgetKind::kPAGE,
                [](auto* c) { c->OnClose(); });
}

auto PageTitleNote(GFHostContextRef ctx, uint64_t instance, const char* note)
    -> int {
  NATIVE_GATE("native.page_title_note");
  // A note, not a second title: one short line.
  constexpr qsizetype kMaxNote = 32;
  auto text =
      note != nullptr ? QString::fromUtf8(note).simplified() : QString();
  if (text.size() > kMaxNote) text = text.left(kMaxNote);
  return Notify(ctx, instance, NativeWidgetKind::kPAGE,
                [text](auto* c) { c->OnTitleNote(text); });
}

}  // namespace

namespace gf_sdk_internal {

const GFHostNativeWidgetApi kNativeApi = {
    sizeof(GFHostNativeWidgetApi),
    &RegisterWidget,
    &UnregisterWidget,
    &DocumentModified,
    &DocumentShowSource,
    &DocumentRequestCrypto,
    &DocumentOpsChanged,
    &SettingsRestartNeeded,
    &DialogClose,
    &DocumentSaved,
    &DocumentResult,
    &PageOpsChanged,
    &PageSubjectChanged,
    &PageClose,
    &PageTitleNote,
};

}  // namespace gf_sdk_internal
