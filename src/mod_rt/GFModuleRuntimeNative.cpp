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

#include "GFModuleRuntimeNative.h"

#include <QCborValue>
#include <QFont>
#include <QHash>
#include <QPointer>
#include <QScopeGuard>
#include <QWidget>
#include <list>

#include "GFModuleRuntimeBoot.h"
#include "include/GFModule.h"
#include "include/GFModuleNativeWidget.h"
#include "include/GFModuleWipe.h"

/**
 * @file GFModuleRuntimeNative.cpp
 * @brief The typed native widget interfaces, as C ops tables.
 *
 * A module writes a class with named virtual methods; this file is the C
 * table the Host calls, which finds the instance and calls the method. The
 * Host never learns the class, and the module never learns the container.
 */

namespace gf::ui {

struct NativeWidgetAccess {
  static void SetInstance(NativeWidgetBase* base, quint64 instance) {
    base->instance_ = instance;
  }
};

}  // namespace gf::ui

namespace {

using gf::ui::DialogWidget;
using gf::ui::DocumentWidget;
using gf::ui::NativeWidgetBase;
using gf::ui::PageWidget;
using gf::ui::SettingsWidget;

struct Registration {
  QByteArray name, title, keywords, suffix, filter, icon;
  gf::ui::detail::MakeFn make;
  GFNativeWidgetSpec spec{};
};

struct Live {
  QPointer<QWidget> widget;
  NativeWidgetBase* base = nullptr;
};

/// Stable addresses: the Host holds `user` pointers into this list.
auto Registrations() -> std::list<Registration>& {
  static std::list<Registration> r;
  return r;
}

auto Instances() -> QHash<quint64, Live>& {
  static QHash<quint64, Live> i;
  return i;
}

template <typename T>
auto As(uint64_t instance) -> T* {
  const auto it = Instances().constFind(instance);
  if (it == Instances().constEnd() || it->widget.isNull()) return nullptr;
  return dynamic_cast<T*>(it->base);
}

auto Buffer(const QByteArray& bytes) -> GFBufferRef {
  return GFBufferNewFromBytes(gf::runtime::SdkContext(), bytes.constData(),
                              static_cast<size_t>(bytes.size()));
}

// Every op below is reached from the Host through a C table, so whatever the
// module's view throws is stopped here with Contain(). What the Host is told
// then is chosen per op to fail closed: nothing is offered, taken, saved or
// closed on the word of a view that just failed. That is not always what a
// missing instance answers. For prepare_save, say, the Host writes the
// original bytes when the module is gone, but a view that threw cancels.

// --- lifecycle

auto Create(void* user, uint64_t instance, GFBufferView args) -> void* {
  // No widget: the Host mounts nothing for this instance.
  return gf::runtime::Contain(
      "native_widget.create", static_cast<void*>(nullptr), [&]() -> void* {
        auto* reg = static_cast<Registration*>(user);
        NativeWidgetBase* base = nullptr;
        auto* widget = reg->make(
            QCborValue::fromCbor(gf::runtime::ViewBytes(args)).toMap(), &base);
        if (widget == nullptr || base == nullptr) return nullptr;
        gf::ui::NativeWidgetAccess::SetInstance(base, instance);
        Instances().insert(instance, Live{widget, base});
        return widget;
      });
}

void Destroyed(void* /*user*/, uint64_t instance) {
  gf::runtime::Contain("native_widget.destroyed",
                       [&]() { Instances().remove(instance); });
}

// --- documents

void DocLoad(void*, uint64_t i, GFBufferView bytes) {
  gf::runtime::Contain("document.load", [&]() {
    if (auto* d = As<DocumentWidget>(i)) {
      d->Load(gf::runtime::ViewBytes(bytes));
    }
  });
}
auto DocSave(void*, uint64_t i) -> GFBufferRef {
  // NULL is all the table can say, and it reads as "unchanged": the Host
  // keeps the bytes it already has rather than anything half made.
  return gf::runtime::Contain(
      "document.save", GFBufferRef{nullptr}, [&]() -> GFBufferRef {
        auto* d = As<DocumentWidget>(i);
        if (d == nullptr) return nullptr;
        const auto saved = d->Save();
        return saved.has_value() ? Buffer(*saved) : nullptr;
      });
}
auto DocIsDirty(void*, uint64_t i) -> int {
  // Dirty: closing the tab then asks, rather than dropping edits unasked.
  return gf::runtime::Contain("document.is_dirty", 1, [&]() {
    auto* d = As<DocumentWidget>(i);
    return d != nullptr && d->IsDirty() ? 1 : 0;
  });
}
auto DocCryptoOps(void*, uint64_t i, uint32_t* out) -> int {
  if (out == nullptr) return -1;
  // A view that cannot say offers nothing. "No opinion" would offer every
  // operation on a document the view may be showing wrongly.
  *out = 0;
  return gf::runtime::Contain("document.crypto_ops", 0, [&]() {
    auto* d = As<DocumentWidget>(i);
    if (d == nullptr) return -1;
    const auto ops = d->CryptoOperations();
    if (!ops.has_value()) return -1;
    *out = *ops;
    return 0;
  });
}
auto DocSuggestedFileName(void*, uint64_t i) -> GFBufferRef {
  return gf::runtime::Contain("document.suggested_file_name",
                              GFBufferRef{nullptr}, [&]() -> GFBufferRef {
                                auto* d = As<DocumentWidget>(i);
                                if (d == nullptr) return nullptr;
                                const auto name = d->SuggestedFileName();
                                return name.isEmpty() ? nullptr
                                                      : Buffer(name.toUtf8());
                              });
}
void DocApplyVerification(void*, uint64_t i, GFBufferView json) {
  gf::runtime::Contain("document.apply_verification", [&]() {
    if (auto* d = As<DocumentWidget>(i)) {
      d->ApplyVerification(gf::runtime::ViewBytes(json));
    }
  });
}
auto DocAppendText(void*, uint64_t i, GFBufferView utf8) -> int {
  return gf::runtime::Contain("document.append_text", 0, [&]() {
    auto* d = As<DocumentWidget>(i);
    return d != nullptr && d->AppendText(
                               QString::fromUtf8(gf::runtime::ViewBytes(utf8)))
               ? 1
               : 0;
  });
}
auto DocAttachPublicKey(void*, uint64_t i, GFBufferView key, const char* name)
    -> int {
  return gf::runtime::Contain("document.attach_public_key", 0, [&]() {
    auto* d = As<DocumentWidget>(i);
    return d != nullptr && d->AttachPublicKey(gf::runtime::ViewBytes(key),
                                              QString::fromUtf8(name))
               ? 1
               : 0;
  });
}
void DocApplyFont(void*, uint64_t i, const char* family, int size) {
  gf::runtime::Contain("document.apply_font", [&]() {
    if (auto* d = As<DocumentWidget>(i)) {
      d->ApplyFont(QFont(QString::fromUtf8(family), size));
    }
  });
}
void DocWipe(void*, uint64_t i) {
  gf::runtime::Contain("document.wipe_content", [&]() {
    if (auto* d = As<DocumentWidget>(i)) d->WipeContent();
  });
}
auto DocPrepareSave(void*, uint64_t i, GFBufferView bytes, GFBufferRef* out)
    -> int {
  if (out != nullptr) *out = nullptr;
  // Cancelled: the Host writes nothing, rather than bytes the view did not
  // get to check.
  return gf::runtime::Contain("document.prepare_save", 1, [&]() {
    auto* d = As<DocumentWidget>(i);
    if (d == nullptr) return 0;
    const auto decision = d->PrepareSave(gf::runtime::ViewBytes(bytes));
    if (decision.cancelled) return 1;
    if (decision.bytes.has_value() && out != nullptr) {
      *out = Buffer(*decision.bytes);
    }
    return 0;
  });
}

auto DocSourcePolicy(void*, uint64_t i, GFBufferRef* reason) -> int {
  if (reason != nullptr) *reason = nullptr;
  // May not be edited, with no reason to show.
  return gf::runtime::Contain("document.source_policy", 0, [&]() {
    auto* d = As<DocumentWidget>(i);
    if (d == nullptr) return 1;
    const auto why = d->SourceLockReason();
    if (!why.has_value()) return 1;
    if (reason != nullptr) *reason = Buffer(why->toUtf8());
    return 0;
  });
}

auto DocOpenPath(void*, uint64_t i, const char* path) -> int {
  return gf::runtime::Contain("document.open_path", -1, [&]() {
    auto* d = As<DocumentWidget>(i);
    return d != nullptr && d->OpenPath(QString::fromUtf8(path)) ? 0 : -1;
  });
}
auto DocSaveRequested(void*, uint64_t i, int save_as) -> int {
  return gf::runtime::Contain("document.save_requested", -1, [&]() {
    auto* d = As<DocumentWidget>(i);
    return d != nullptr && d->SaveRequested(save_as != 0) ? 0 : -1;
  });
}
auto DocCloseRequested(void*, uint64_t i) -> int {
  // -1, the view failed: its edits are not dropped on its word. The Host
  // keeps the tab unless the user says otherwise; an older Host just keeps
  // it. Deactivating the module still closes it.
  return gf::runtime::Contain("document.close_requested", -1, [&]() {
    auto* d = As<DocumentWidget>(i);
    return d == nullptr || d->CloseRequested() ? 0 : 1;
  });
}
void DocFindRequested(void*, uint64_t i) {
  gf::runtime::Contain("document.find_requested", [&]() {
    if (auto* d = As<DocumentWidget>(i)) d->FindRequested();
  });
}
auto DocEncryptRequested(void*, uint64_t i) -> int {
  return gf::runtime::Contain("document.encrypt_requested", -1, [&]() {
    auto* d = As<DocumentWidget>(i);
    return d != nullptr && d->EncryptRequested() ? 0 : -1;
  });
}
auto DocDecryptRequested(void*, uint64_t i) -> int {
  return gf::runtime::Contain("document.decrypt_requested", -1, [&]() {
    auto* d = As<DocumentWidget>(i);
    return d != nullptr && d->DecryptRequested() ? 0 : -1;
  });
}
auto DocCryptoOpTip(void*, uint64_t i, uint32_t op, GFBufferRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  return gf::runtime::Contain("document.crypto_op_tip", -1, [&]() {
    auto* d = As<DocumentWidget>(i);
    if (d == nullptr || out == nullptr) return -1;
    const auto tip = d->CryptoOperationTip(op);
    if (!tip.has_value()) return -1;
    *out = Buffer(tip->toUtf8());
    return 0;
  });
}
auto DocSaveAllowed(void*, uint64_t i) -> int {
  return gf::runtime::Contain("document.save_allowed", 0, [&]() {
    auto* d = As<DocumentWidget>(i);
    return d == nullptr || d->SaveAllowed() ? 1 : 0;
  });
}
auto DocCloseDecided(void*, uint64_t i, int save) -> int {
  // -2, the view failed, as for close_requested: the save the user chose did
  // not happen. Not -1, which sends the Host to close_requested; an older
  // Host reads -2 that way too, and keeps the tab on what that answers.
  return gf::runtime::Contain("document.close_decided", -2, [&]() {
    auto* d = As<DocumentWidget>(i);
    if (d == nullptr) return 0;
    const auto may = d->CloseDecided(save != 0);
    if (!may.has_value()) return -1;
    return *may ? 0 : 1;
  });
}
auto DocPrepareRecovery(void*, uint64_t i) -> int {
  // Not ready: the user is asked, as for any close.
  return gf::runtime::Contain("document.prepare_recovery", 1, [&]() {
    auto* d = As<DocumentWidget>(i);
    return d != nullptr && d->PrepareRecovery() ? 0 : 1;
  });
}
auto DocPreferredSigner(void*, uint64_t i) -> GFBufferRef {
  return gf::runtime::Contain(
      "document.preferred_signer", GFBufferRef{nullptr}, [&]() -> GFBufferRef {
        auto* d = As<DocumentWidget>(i);
        if (d == nullptr) return nullptr;
        const auto fpr = d->PreferredSigner();
        return fpr.isEmpty() ? nullptr : Buffer(fpr.toUtf8());
      });
}
auto DocRecoveryState(void*, uint64_t i) -> GFBufferRef {
  return gf::runtime::Contain(
      "document.recovery_state", GFBufferRef{nullptr}, [&]() -> GFBufferRef {
        auto* d = As<DocumentWidget>(i);
        if (d == nullptr) return nullptr;
        const auto state = d->RecoveryState();
        return state.isEmpty() ? nullptr : Buffer(state);
      });
}
void DocRestoreRecoveryState(void*, uint64_t i, GFBufferView state) {
  gf::runtime::Contain("document.restore_recovery_state", [&]() {
    if (auto* d = As<DocumentWidget>(i)) {
      d->RestoreRecoveryState(gf::runtime::ViewBytes(state));
    }
  });
}

const GFDocumentWidgetOps kDocumentOps = {
    sizeof(GFDocumentWidgetOps),
    &DocLoad,
    &DocSave,
    &DocIsDirty,
    &DocCryptoOps,
    &DocSuggestedFileName,
    &DocApplyVerification,
    &DocAppendText,
    &DocAttachPublicKey,
    &DocApplyFont,
    &DocWipe,
    &DocPrepareSave,
    &DocSourcePolicy,
    &DocOpenPath,
    &DocSaveRequested,
    &DocCloseRequested,
    &DocFindRequested,
    &DocEncryptRequested,
    &DocDecryptRequested,
    &DocCryptoOpTip,
    &DocSaveAllowed,
    &DocCloseDecided,
    &DocPrepareRecovery,
    &DocPreferredSigner,
    &DocRecoveryState,
    &DocRestoreRecoveryState,
};

// --- settings

void SetLoad(void*, uint64_t i) {
  gf::runtime::Contain("settings.load", [&]() {
    if (auto* s = As<SettingsWidget>(i)) s->LoadSettings();
  });
}
auto SetApply(void*, uint64_t i) -> int {
  return gf::runtime::Contain("settings.apply", -1, [&]() {
    auto* s = As<SettingsWidget>(i);
    return s == nullptr || s->ApplySettings() ? 0 : -1;
  });
}

const GFSettingsWidgetOps kSettingsOps = {sizeof(GFSettingsWidgetOps), &SetLoad,
                                          &SetApply};

// --- dialogs

void DlgOpened(void*, uint64_t i, GFBufferView args) {
  gf::runtime::Contain("dialog.opened", [&]() {
    if (auto* d = As<DialogWidget>(i)) {
      d->Opened(QCborValue::fromCbor(gf::runtime::ViewBytes(args)).toMap());
    }
  });
}
auto DlgCloseRequested(void*, uint64_t i) -> int {
  // Allowed: a dialog holds no document, and one that cannot be closed
  // would keep its frame over the window.
  return gf::runtime::Contain("dialog.close_requested", 1, [&]() {
    auto* d = As<DialogWidget>(i);
    return d == nullptr || d->CloseRequested() ? 1 : 0;
  });
}

const GFDialogWidgetOps kDialogOps = {sizeof(GFDialogWidgetOps), &DlgOpened,
                                      &DlgCloseRequested};

// --- pages

void PageOpened(void*, uint64_t i, GFBufferView args) {
  gf::runtime::Contain("page.opened", [&]() {
    if (auto* p = As<PageWidget>(i)) {
      p->Opened(QCborValue::fromCbor(gf::runtime::ViewBytes(args)).toMap());
    }
  });
}
auto PageCloseRequested(void*, uint64_t i) -> int {
  // Allowed, as for a dialog: the Host saves nothing of a page.
  return gf::runtime::Contain("page.close_requested", 1, [&]() {
    auto* p = As<PageWidget>(i);
    return p == nullptr || p->CloseRequested() ? 1 : 0;
  });
}
void PageWipe(void*, uint64_t i) {
  gf::runtime::Contain("page.wipe_content", [&]() {
    if (auto* p = As<PageWidget>(i)) p->WipeContent();
  });
}
auto PageCryptoOps(void*, uint64_t i, uint32_t* out) -> int {
  // No subject, so nothing is offered.
  return gf::runtime::Contain("page.crypto_ops", -1, [&]() {
    auto* p = As<PageWidget>(i);
    if (p == nullptr || out == nullptr) return -1;
    const auto ops = p->CryptoOperations();
    if (!ops.has_value()) return -1;
    *out = *ops;
    return 0;
  });
}
auto PageCryptoSubject(void*, uint64_t i, uint64_t* token) -> GFBufferRef {
  return gf::runtime::Contain("page.crypto_subject", GFBufferRef{nullptr},
                              [&]() -> GFBufferRef {
                                auto* p = As<PageWidget>(i);
                                if (p == nullptr) return nullptr;
                                const auto subject = p->CryptoSubject();
                                if (!subject.has_value()) return nullptr;
                                if (token != nullptr) *token = subject->token;
                                return Buffer(subject->bytes);
                              });
}
void PageApplyOutput(void*, uint64_t i, uint64_t token, GFBufferView bytes) {
  gf::runtime::Contain("page.apply_output", [&]() {
    auto* p = As<PageWidget>(i);
    if (p == nullptr) return;
    // An operation's output, a decrypted message say: the copy made here
    // does not outlive the call, not even when the page throws.
    auto output = gf::runtime::ViewBytes(bytes);
    const auto wipe =
        qScopeGuard([&output]() { gf::sdk::WipeIfDetached(output); });
    p->ApplyOutput(token, output);
  });
}
void PageApplyVerification(void*, uint64_t i, uint64_t token,
                           GFBufferView json) {
  gf::runtime::Contain("page.apply_verification", [&]() {
    if (auto* p = As<PageWidget>(i)) {
      p->ApplyVerification(token, gf::runtime::ViewBytes(json));
    }
  });
}
auto PageCryptoOpTip(void*, uint64_t i, uint32_t op, GFBufferRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  return gf::runtime::Contain("page.crypto_op_tip", -1, [&]() {
    auto* p = As<PageWidget>(i);
    if (p == nullptr || out == nullptr) return -1;
    const auto tip = p->CryptoOperationTip(op);
    if (!tip.has_value()) return -1;
    *out = Buffer(tip->toUtf8());
    return 0;
  });
}

auto PageCryptoRequested(void*, uint64_t i, uint32_t op) -> int {
  // Taken, so the Host does nothing more: it does not run the operation on
  // the subject of a page that just failed.
  return gf::runtime::Contain("page.crypto_requested", 1, [&]() {
    auto* p = As<PageWidget>(i);
    return p != nullptr && p->CryptoRequested(op) ? 1 : 0;
  });
}

const GFPageWidgetOps kPageOps = {
    sizeof(GFPageWidgetOps), &PageOpened,
    &PageCloseRequested,     &PageWipe,
    &PageCryptoOps,          &PageCryptoSubject,
    &PageApplyOutput,        &PageApplyVerification,
    &PageCryptoOpTip,        &PageCryptoRequested,
};

}  // namespace

namespace gf::ui {

void DocumentWidget::NotifyModified() {
  GFNativeDocumentModified(gf::runtime::SdkContext(), Instance());
}
void DocumentWidget::ShowSource(bool source) {
  GFNativeDocumentShowSource(gf::runtime::SdkContext(), Instance(),
                             source ? 1 : 0);
}
void DocumentWidget::RequestCrypto(uint32_t op) {
  GFNativeDocumentRequestCrypto(gf::runtime::SdkContext(), Instance(), op);
}
void DocumentWidget::NotifyOpsChanged() {
  GFNativeDocumentOpsChanged(gf::runtime::SdkContext(), Instance());
}
void DocumentWidget::NotifySaved(const QString& path, const QString& title) {
  GFNativeDocumentSaved(gf::runtime::SdkContext(), Instance(),
                        path.toUtf8().constData(), title.toUtf8().constData());
}
void DocumentWidget::NotifyResult(const CryptoReport& report) {
  const auto capsule = report.capsule_id.toUtf8();
  const auto hash = report.input_hash.toUtf8();
  const auto reason = report.reason.toUtf8();
  GFDocumentCryptoResult r{};
  r.struct_size = sizeof(r);
  r.channel = report.channel;
  r.operation = report.operation;
  r.err = report.err;
  r.capsule_id = capsule.isEmpty() ? nullptr : capsule.constData();
  r.input_hash = hash.isEmpty() ? nullptr : hash.constData();
  r.output = report.output;
  r.reason = reason.isEmpty() ? nullptr : reason.constData();
  GFNativeDocumentResult(gf::runtime::SdkContext(), Instance(), &r);
}
void SettingsWidget::NotifyRestartNeeded(int level) {
  GFNativeSettingsRestartNeeded(gf::runtime::SdkContext(), Instance(), level);
}
void DialogWidget::CloseDialog() {
  GFNativeDialogClose(gf::runtime::SdkContext(), Instance());
}
void PageWidget::NotifyOpsChanged() {
  GFNativePageOpsChanged(gf::runtime::SdkContext(), Instance());
}
void PageWidget::NotifySubjectChanged() {
  GFNativePageSubjectChanged(gf::runtime::SdkContext(), Instance());
}
void PageWidget::ClosePage() {
  GFNativePageClose(gf::runtime::SdkContext(), Instance());
}
void PageWidget::SetTitleNote(const QString& note) {
  GFNativePageTitleNote(gf::runtime::SdkContext(), Instance(),
                        note.toUtf8().constData());
}

namespace detail {

auto RegisterNativeWidget(const char* name, int kind, bool multi,
                          const NativeWidgetMeta& meta, MakeFn make) -> bool {
  auto& reg = Registrations().emplace_back();
  reg.name = name;
  reg.title = meta.title;
  reg.keywords = meta.keywords;
  reg.suffix = meta.suffix;
  reg.filter = meta.filter;
  reg.icon = meta.icon;
  reg.make = std::move(make);

  auto& s = reg.spec;
  s.struct_size = sizeof(GFNativeWidgetSpec);
  s.name = reg.name.constData();
  s.kind = kind;
  s.multi_instance = multi ? 1 : 0;
  s.title = reg.title.constData();
  s.keywords = reg.keywords.constData();
  s.suffix = reg.suffix.constData();
  s.filter = reg.filter.constData();
  s.icon = reg.icon.constData();
  s.width = meta.width;
  s.height = meta.height;
  s.user = &reg;
  s.create = &Create;
  s.destroyed = &Destroyed;
  s.document = kind == GF_NATIVE_DOCUMENT ? &kDocumentOps : nullptr;
  s.settings = kind == GF_NATIVE_SETTINGS ? &kSettingsOps : nullptr;
  s.dialog = kind == GF_NATIVE_DIALOG ? &kDialogOps : nullptr;
  s.page = kind == GF_NATIVE_PAGE ? &kPageOps : nullptr;

  if (GFNativeWidgetRegister(gf::runtime::SdkContext(), &s) != 0) {
    LOG_ERROR(QString("the host refused native widget %1")
                  .arg(QString::fromUtf8(name)));
    Registrations().pop_back();
    return false;
  }
  return true;
}

}  // namespace detail

}  // namespace gf::ui

namespace gf::runtime {

void ForgetNativeWidgets() {
  // Nothing to withdraw from the Host: it withdrew every registration and
  // closed this module's gate before this runs, so nothing calls in. The
  // instance map belongs to the GUI thread, where every op touching it runs,
  // so it is cleared there -- this runs on the module runner.
  RunOnGuiThread([]() { Instances().clear(); });
}

void ResetNativeRegistrations() {
  // The Host dropped every `user` pointer into this list when the module was
  // last withdrawn; each activation registers afresh, and the list used to
  // grow by one set per activation.
  Registrations().clear();
}

}  // namespace gf::runtime
