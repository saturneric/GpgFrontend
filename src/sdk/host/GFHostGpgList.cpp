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

#include <QByteArray>
#include <QList>
#include <QString>
#include <cstdint>
#include <new>

#include "GFHostImpl.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/model/GFBuffer.h"
#include "core/utils/MemoryUtils.h"
#include "core/utils/RustUtils.h"
#include "private/GFHostContext.h"
#include "private/GFHostTransfer.h"
#include "private/GFSDKGpgInternal.h"
#include "private/GFSDKHandleRegistry.h"
#include "private/GFSDKHandleSweep.h"
#include "private/GFSDKPrivate.h"

namespace {

constexpr uint32_t kGFListMagic = 0x47464C53U;  // 'GFLS'

using gf_host::KeyBriefRow;
using gf_host::RecipientRow;

}  // namespace

struct GFGpgKeyBriefListImpl {
  uint32_t magic = kGFListMagic;
  QList<KeyBriefRow> rows;
  /// The same rows as borrowed C structs, built once after @ref rows is
  /// complete. The host api hands a module one of these instead of eleven
  /// accessors; it points into @ref rows and dies with the list, which is the
  /// ownership rule the accessors already had.
  QList<GFGpgKeyBriefRow> views;
};

struct GFGpgRecipientListImpl {
  uint32_t magic = kGFListMagic;
  QList<RecipientRow> rows;
  QList<GFGpgRecipientRow> views;
};

struct GFStringListImpl {
  uint32_t magic = kGFListMagic;
  QList<QByteArray> rows;
};

namespace gf_host {

namespace {

template <typename T>
using Reg = GFHandleRegistry<T>;

void ReportStaleList(const void* handle, const char* what) {
  GFHandleRegistry<void>::ReportStale(handle, what);
}

template <typename T>
auto ResolveLive(T* l, const char* what) -> T* {
  auto* impl = Reg<T>::Instance().ResolveLive(l, what);
  Q_ASSERT(impl == nullptr || impl->magic == kGFListMagic);
  return impl;
}

template <typename T>
auto NewList(const char* origin) -> T* {
  auto* mem = GpgFrontend::SMAMalloc(sizeof(T));
  if (mem == nullptr) return nullptr;

  auto* impl = new (mem) T{};
  Reg<T>::Instance().Register(impl, gf_sdk_internal::CurrentModuleId(), origin);
  return impl;
}

/// Free one list handle. The single place that knows how, so release and the
/// unload sweep cannot diverge about what destruction means.
template <typename T>
void DestroyList(T* l) {
  l->magic = 0;
  l->~T();
  GpgFrontend::SMAFree(l);
}

template <typename T>
void ReleaseList(T* l, const char* what) {
  if (l == nullptr) return;
  const auto state = Reg<T>::Instance().Take(l, what);
  if (state != GFHandleState::kLive) {
    if (state == GFHandleState::kStale) ReportStaleList(l, what);
    return;
  }
  DestroyList(l);
}

/// Reclaim one list type's outstanding handles, appending what issued each.
template <typename T>
void SweepOneListType(const QString& module_id, QList<const char*>& origins) {
  for (const auto& entry : Reg<T>::Instance().TakeAllFor(module_id)) {
    origins.append(entry.second);
    DestroyList(entry.first);
  }
}

/// Bounds-checked row access. An out-of-range index is a caller bug, but it
/// yields an empty string rather than undefined behavior.
template <typename L>
auto RowAt(L* l, size_t i) -> decltype(&l->rows[0]) {
  if (l == nullptr) return nullptr;
  if (i >= static_cast<size_t>(l->rows.size())) return nullptr;
  return &l->rows[static_cast<qsizetype>(i)];
}

const char* const kEmpty = "";

}  // namespace

/* --- key briefs ---------------------------------------------------------- */

namespace {

/// Build the borrowed row views. Called once, AFTER rows is final: a later
/// append would reallocate the QList and leave every view pointing at a moved
/// element.
void BuildViews(GFGpgKeyBriefListImpl* impl) {
  impl->views.reserve(impl->rows.size());
  for (const auto& r : impl->rows) {
    GFGpgKeyBriefRow view{};
    view.struct_size = sizeof(GFGpgKeyBriefRow);
    view.fingerprint = r.fingerprint.constData();
    view.key_id = r.key_id.constData();
    view.uid = r.uid.constData();
    view.matched_email = r.matched_email.constData();
    view.expires_at = r.expires_at;
    view.usability = r.usability;
    view.can_encrypt = r.can_encrypt;
    view.can_sign = r.can_sign;
    view.matched_uid_is_primary = r.matched_uid_is_primary;
    view.matched_uid_revoked = r.matched_uid_revoked;
    view.has_secret = r.has_secret;
    view.sign_usable = r.sign_usable;
    impl->views.append(view);
  }
}

void BuildViews(GFGpgRecipientListImpl* impl) {
  impl->views.reserve(impl->rows.size());
  for (const auto& r : impl->rows) {
    GFGpgRecipientRow view{};
    view.struct_size = sizeof(GFGpgRecipientRow);
    view.key_id = r.key_id.constData();
    view.pub_algo = r.pub_algo.constData();
    view.fingerprint = r.fingerprint.constData();
    view.uid = r.uid.constData();
    view.key_found = r.key_found;
    view.has_secret = r.has_secret;
    view.hidden = r.hidden;
    view.primary_fingerprint = r.primary_fingerprint.constData();
    impl->views.append(view);
  }
}

}  // namespace

auto GFGpgFindKeys(int channel, const char* email, GFGpgKeyBriefListRef* out)
    -> int {
  if (out == nullptr) return -1;
  *out = nullptr;
  // A handle from another run of the context, or one never issued, names no
  // database. Refused here rather than handed to GetInstance(), which would
  // build a placeholder context for it. Held for the whole call, so the
  // database cannot be reclaimed while the call is still using it.
  const auto lease = GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
  if (!lease) return -1;
  if (email == nullptr) return -1;

  try {
    auto rows = FindKeyBriefRows(channel, QString::fromUtf8(email));
    if (!rows.has_value()) return -1;

    auto* impl = NewList<GFGpgKeyBriefListImpl>("GFGpgFindKeys");
    if (impl == nullptr) return -1;
    impl->rows = std::move(*rows);
    BuildViews(impl);
    *out = impl;
    return 0;
  } catch (...) {
    LOG_E() << "GFGpgFindKeys: unexpected exception";
    return -1;
  }
}

auto GFGpgKeyBriefOf(int channel, const char* spec, GFGpgKeyBriefListRef* out)
    -> int {
  if (out == nullptr) return -1;
  *out = nullptr;
  // Refused, as in GFGpgFindKeys, before a stale handle reaches GetInstance().
  const auto lease = GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
  if (!lease) return -1;
  if (spec == nullptr) return -1;

  try {
    auto rows = KeyBriefRowsOf(channel, QString::fromUtf8(spec));
    if (!rows.has_value()) return -1;

    auto* impl = NewList<GFGpgKeyBriefListImpl>("GFGpgKeyBriefOf");
    if (impl == nullptr) return -1;
    impl->rows = std::move(*rows);
    BuildViews(impl);
    *out = impl;
    return 0;
  } catch (...) {
    LOG_E() << "GFGpgKeyBriefOf: unexpected exception";
    return -1;
  }
}

auto GFGpgKeyBriefListCount(GFGpgKeyBriefListRef l) -> size_t {
  auto* impl = ResolveLive(l, "GFGpgKeyBriefListCount");
  return impl == nullptr ? 0 : static_cast<size_t>(impl->rows.size());
}

void GFGpgKeyBriefListRelease(GFGpgKeyBriefListRef l) {
  ReleaseList(l, "GFGpgKeyBriefListRelease");
}

/* --- recipients ---------------------------------------------------------- */

namespace {

/// One sniff of @p in into a recipient list. Reading the parties needs no
/// engine; looking them up does. Bytes that name none are answered on any
/// channel, and bytes that do are refused on a channel that names no open
/// database rather than reported as "no such key here".
auto SniffParties(int channel, GFBufferView in, GFGpgRecipientListRef* out,
                  const char* origin,
                  bool (*names_any)(const GpgFrontend::GFBuffer&),
                  QList<RecipientRow> (*rows_of)(int,
                                                 const GpgFrontend::GFBuffer&))
    -> int {
  if (out == nullptr) return -1;
  *out = nullptr;

  // Shares the handle's storage: the sniff only reads the headers.
  const auto buffer = gf_sdk_internal::ReadBuffer(in, origin);
  if (!buffer || buffer->Empty()) return -1;

  try {
    const auto lease =
        GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
    if (!lease && names_any(*buffer)) return -1;

    // The rows first, as GFGpgFindKeys does: a handle registered before a
    // row builder threw would be unreachable, and blamed on the module as a
    // leak at the sweep.
    auto rows = rows_of(channel, *buffer);
    auto* impl = NewList<GFGpgRecipientListImpl>(origin);
    if (impl == nullptr) return -1;
    impl->rows = std::move(rows);
    BuildViews(impl);
    *out = impl;
    return 0;
  } catch (...) {
    LOG_E() << origin << ": unexpected exception";
    return -1;
  }
}

}  // namespace

auto GFGpgSniffRecipients(int channel, GFBufferView in,
                          GFGpgRecipientListRef* out) -> int {
  return SniffParties(
      channel, in, out, "GFGpgSniffRecipients",
      [](const GpgFrontend::GFBuffer& b) {
        return !GpgFrontend::SniffRecipientKeyIds(b).isEmpty();
      },
      &SniffRecipientRows);
}

auto GFGpgSniffSigners(int channel, GFBufferView in, GFGpgRecipientListRef* out)
    -> int {
  return SniffParties(
      channel, in, out, "GFGpgSniffSigners",
      [](const GpgFrontend::GFBuffer& b) {
        return !GpgFrontend::SniffSignerIssuers(b).isEmpty();
      },
      &SniffSignerRows);
}

auto GFGpgRecipientListCount(GFGpgRecipientListRef l) -> size_t {
  auto* impl = ResolveLive(l, "GFGpgRecipientListCount");
  return impl == nullptr ? 0 : static_cast<size_t>(impl->rows.size());
}

void GFGpgRecipientListRelease(GFGpgRecipientListRef l) {
  ReleaseList(l, "GFGpgRecipientListRelease");
}

/* --- string lists --------------------------------------------------------- */

auto GFGpgListAddresses(int channel, int secret_only, GFStringListRef* out)
    -> int {
  if (out == nullptr) return -1;
  *out = nullptr;
  const auto lease = GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
  if (!lease) return -1;

  try {
    auto rows = ListKeyAddressRows(channel, secret_only != 0);
    auto* impl = NewList<GFStringListImpl>("GFGpgListAddresses");
    if (impl == nullptr) return -1;
    impl->rows = std::move(rows);
    *out = impl;
    return 0;
  } catch (...) {
    LOG_E() << "GFGpgListAddresses: unexpected exception";
    return -1;
  }
}

auto GFStringListCount(GFStringListRef l) -> size_t {
  auto* impl = ResolveLive(l, "GFStringListCount");
  return impl == nullptr ? 0 : static_cast<size_t>(impl->rows.size());
}

auto GFStringListAt(GFStringListRef l, size_t i) -> const char* {
  const auto* row = RowAt(ResolveLive(l, "GFStringListAt"), i);
  return row == nullptr ? kEmpty : row->constData();
}

void GFStringListRelease(GFStringListRef l) {
  ReleaseList(l, "GFStringListRelease");
}

}  // namespace gf_host

// The file-local helpers above are inside gf_host; these definitions are
// not, because their declarations are at global scope.
using namespace gf_host;  // NOLINT(build/namespaces)

namespace gf_sdk_internal {

auto SweepListHandles(const QString& module_id) -> QList<const char*> {
  QList<const char*> origins;
  SweepOneListType<GFGpgKeyBriefListImpl>(module_id, origins);
  SweepOneListType<GFGpgRecipientListImpl>(module_id, origins);
  SweepOneListType<GFStringListImpl>(module_id, origins);
  return origins;
}

}  // namespace gf_sdk_internal

namespace gf_host {

auto GFGpgListOutstandingCount(const char* module_id) -> size_t {
  const auto id =
      module_id == nullptr ? QString() : QString::fromUtf8(module_id);
  return Reg<GFGpgKeyBriefListImpl>::Instance().Count(id) +
         Reg<GFGpgRecipientListImpl>::Instance().Count(id) +
         Reg<GFStringListImpl>::Instance().Count(id);
}

}  // namespace gf_host

namespace gf_sdk_internal {

auto NewStringList(const QList<QString>& values, GFStringListRef* out) -> int {
  if (out == nullptr) return -1;
  try {
    QList<QByteArray> rows;
    rows.reserve(values.size());
    for (const auto& v : values) rows.append(v.toUtf8());
    auto* impl = NewList<GFStringListImpl>("NewStringList");
    if (impl == nullptr) return -1;
    impl->rows = std::move(rows);
    *out = impl;
    return 0;
  } catch (...) {
    LOG_E() << "NewStringList: unexpected exception";
    return -1;
  }
}

auto KeyBriefRowAt(GFGpgKeyBriefListRef l, size_t i)
    -> const GFGpgKeyBriefRow* {
  auto* impl = ResolveLive(l, "KeyBriefRowAt");
  if (impl == nullptr) return nullptr;
  if (i >= static_cast<size_t>(impl->views.size())) return nullptr;
  return &impl->views[static_cast<qsizetype>(i)];
}

auto RecipientRowAt(GFGpgRecipientListRef l, size_t i)
    -> const GFGpgRecipientRow* {
  auto* impl = ResolveLive(l, "RecipientRowAt");
  if (impl == nullptr) return nullptr;
  if (i >= static_cast<size_t>(impl->views.size())) return nullptr;
  return &impl->views[static_cast<qsizetype>(i)];
}

}  // namespace gf_sdk_internal