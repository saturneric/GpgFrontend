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
#include <QCborValue>
#include <QMutex>
#include <QSet>
#include <QString>
#include <cstring>
#include <limits>

#include "GFHostImpl.h"
#include "GFSDKBuildInfo.h"
#include "GFSDKHostApi.h"
#include "GFSDKModuleApi.h"
#include "core/function/GlobalSettingStation.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/ModuleManager.h"
#include "core/module/ModuleSettingsPolicy.h"
#include "private/GFHostContext.h"
#include "private/GFHostGate.h"
#include "private/GFHostTransfer.h"
#include "private/GFSDKGpgInternal.h"
#include "private/GFSDKPrivate.h"
#include "ui/UIModuleManager.h"

/**
 * @file GFHostApiTables.cpp
 * @brief The host's side of the module ABI: the capability groups.
 *
 * Every function here is a thunk. It does three things and no more:
 *
 *   1. checks the caller's context against the capability the group needs,
 *      and counts the call as running until it returns,
 *   2. attributes this thread to that module, so handles it creates are
 *      recorded against it wherever it created them,
 *   3. forwards to the real implementation.
 *
 * The forwarding is deliberately dumb. "What a module may call" and "what the
 * SDK implements" are then the same list read two ways, and a new entry point
 * that is not wired here is simply unreachable from a module -- a visible
 * omission rather than a silent inconsistency.
 *
 * What is NOT here is as important. There are no convenience entry points, no
 * "or a default" variants, no formatting and no per-field accessors: those are
 * implemented module-side, in gf_sdk (src/sdk/api), over these primitives. That
 * is what lets the public SDK grow without this file changing.
 */

// Every primitive below forwards to one of these. They are the host's own
// operations, and this file is the only thing that may call them: the gate
// happens here, once, and nothing downstream re-checks it.
using namespace gf_host;  // NOLINT(build/namespaces)

namespace {

/// The GF_HOST_CAP_* values and ModuleCapability must agree; they are written
/// down in two places because gf_core must not include the SDK's headers.
static_assert(GF_HOST_CAP_GPG == 1U << 0, "capability bits moved");
static_assert(GF_HOST_CAP_PGP == 1U << 1, "capability bits moved");
static_assert(GF_HOST_CAP_UI == 1U << 2, "capability bits moved");
static_assert(GF_HOST_CAP_EDITOR == 1U << 3, "capability bits moved");
static_assert(GF_HOST_CAP_STORAGE == 1U << 4, "capability bits moved");
static_assert(GF_HOST_CAP_PROCESS == 1U << 5, "capability bits moved");
static_assert(GF_HOST_CAP_UI_CUSTOM == 1U << 6, "capability bits moved");
static_assert(GF_HOST_CAP_HTML_VIEW == 1U << 7, "capability bits moved");
static_assert(GF_HOST_CAP_HTML_PROVIDER == 1U << 8, "capability bits moved");
static_assert(GF_HOST_CAP_WEB_EDITOR == 1U << 9, "capability bits moved");
static_assert(GF_HOST_CAP_WEB_EDITOR_PROVIDER == 1U << 10,
              "capability bits moved");

/* --- buffer -------------------------------------------------------------- */

auto BufNewFromBytes(GFHostContextRef ctx, const void* data, size_t size)
    -> GFBufferRef {
  GATE(ctx, 0, "buffer.new_from_bytes", nullptr);
  return GFBufferNewFromBytes(data, size);
}

auto BufData(GFHostContextRef ctx, GFBufferView buf) -> const void* {
  GATE(ctx, 0, "buffer.data", nullptr);
  return GFBufferData(buf);
}

auto BufSize(GFHostContextRef ctx, GFBufferView buf) -> size_t {
  GATE(ctx, 0, "buffer.size", 0);
  return GFBufferSize(buf);
}

void BufZeroize(GFHostContextRef ctx, GFBufferRef buf) {
  GATE_VOID(ctx, 0, "buffer.zeroize");
  GFBufferZeroize(buf);
}

void BufRelease(GFHostContextRef ctx, GFBufferRef buf) {
  GATE_VOID(ctx, 0, "buffer.release");
  GFBufferRelease(buf);
}

auto BufOutstanding(GFHostContextRef ctx) -> size_t {
  GATE(ctx, 0, "buffer.outstanding_count", 0);
  return GFBufferOutstandingCount(gate.ModuleUtf8());
}

/// Whether @p arena is one the SDK defines. Anything else used to be served
/// from the normal arena, so a secret asked for with a mistyped arena landed
/// in memory nothing wipes -- and freeing through the wrong allocator aborts.
auto KnownArena(int arena, const char* what) -> bool {
  if (arena == GF_ARENA_NORMAL || arena == GF_ARENA_SECURE) return true;
  LOG_W() << what << ": unknown arena" << arena;
  return false;
}

auto MemAlloc(GFHostContextRef ctx, int arena, uint32_t size) -> void* {
  GATE(ctx, 0, "buffer.mem_alloc", nullptr);
  if (!KnownArena(arena, "buffer.mem_alloc")) return nullptr;
  return arena == GF_ARENA_SECURE ? GFSecAllocateMemory(size)
                                  : GFAllocateMemory(size);
}

auto MemRealloc(GFHostContextRef ctx, int arena, void* p, uint32_t size)
    -> void* {
  GATE(ctx, 0, "buffer.mem_realloc", nullptr);
  if (!KnownArena(arena, "buffer.mem_realloc")) return nullptr;
  return arena == GF_ARENA_SECURE ? GFSecReallocateMemory(p, size)
                                  : GFReallocateMemory(p, size);
}

void MemFree(GFHostContextRef ctx, int arena, void* p) {
  GATE_VOID(ctx, 0, "buffer.mem_free");
  // Leaked rather than freed through a guess: the wrong allocator aborts.
  if (!KnownArena(arena, "buffer.mem_free")) return;
  if (arena == GF_ARENA_SECURE) {
    GFSecFreeMemory(p);
  } else {
    GFFreeMemory(p);
  }
}

auto MemStrDup(GFHostContextRef ctx, int arena, const char* s) -> char* {
  GATE(ctx, 0, "buffer.mem_strdup", nullptr);
  if (!KnownArena(arena, "buffer.mem_strdup")) return nullptr;
  return arena == GF_ARENA_SECURE ? GFModuleSecStrDup(s) : GFModuleStrDup(s);
}

const GFHostBufferApi kBufferApi = {
    sizeof(GFHostBufferApi),
    &BufNewFromBytes,
    &BufData,
    &BufSize,
    &BufZeroize,
    &BufRelease,
    &BufOutstanding,
    &MemAlloc,
    &MemRealloc,
    &MemFree,
    &MemStrDup,
};

/* --- log ----------------------------------------------------------------- */

void LogWrite(GFHostContextRef ctx, int severity, const char* file, int line,
              const char* function, const char* msg) {
  GATE_VOID(ctx, 0, "log.write");
  GFModuleLogAt(gate.ModuleUtf8(), severity, file, line, function, msg);
}

auto LogEnabled(GFHostContextRef ctx, int severity) -> int {
  GATE(ctx, 0, "log.enabled", 0);
  return GFModuleLogEnabled(gate.ModuleUtf8(), severity);
}

const GFHostLogApi kLogApi = {sizeof(GFHostLogApi), &LogWrite, &LogEnabled};

/* --- app ----------------------------------------------------------------- */

auto AppVersion(GFHostContextRef ctx) -> const char* {
  GATE(ctx, 0, "app.version", nullptr);
  return GFProjectVersion();
}

auto AppGitCommitHash(GFHostContextRef ctx) -> const char* {
  GATE(ctx, 0, "app.git_commit_hash", nullptr);
  return GFProjectGitCommitHash();
}

auto AppQtEnvVersion(GFHostContextRef ctx) -> const char* {
  GATE(ctx, 0, "app.qt_env_version", nullptr);
  return GFQtEnvVersion();
}

auto AppUserAgent(GFHostContextRef ctx) -> const char* {
  GATE(ctx, 0, "app.http_user_agent", nullptr);
  return GFHttpRequestUserAgent();
}

auto AppActiveLocale(GFHostContextRef ctx) -> char* {
  GATE(ctx, 0, "app.active_locale", nullptr);
  return GFAppActiveLocale();
}

auto AppIsFlatpak(GFHostContextRef ctx) -> int {
  GATE(ctx, 0, "app.is_flatpak", 0);
  return GFIsFlatpakENV();
}

auto AppKeyProtectionLevel(GFHostContextRef ctx) -> int {
  GATE(ctx, 0, "app.key_protection_level", -1);
  return GFAppKeyProtectionLevel();
}

auto AppInstallKind(GFHostContextRef ctx) -> const char* {
  GATE(ctx, 0, "app.install_kind", nullptr);
  return GFAppInstallKindImpl();
}

auto AppIsNightlyIdentity(GFHostContextRef ctx) -> int {
  GATE(ctx, 0, "app.is_nightly_identity", -1);
  return GFAppIsNightlyIdentityImpl();
}

auto AppRestart(GFHostContextRef ctx) -> int {
  // Ending the session is something the user sees: a module with an interface
  // may ask for it, from a button the user pressed, and nothing else may.
  GATE(ctx, GF_HOST_CAP_UI, "app.restart", -1);
  return GFAppRestartImpl();
}

const GFHostAppApi kAppApi = {
    sizeof(GFHostAppApi), &AppVersion,
    &AppGitCommitHash,    &AppQtEnvVersion,
    &AppUserAgent,        &AppActiveLocale,
    &AppIsFlatpak,        &AppKeyProtectionLevel,
    &AppInstallKind,      &AppIsNightlyIdentity,
    &AppRestart,
};

/* --- event --------------------------------------------------------------- */

auto EventSubscribe(GFHostContextRef ctx, const char* event_id) -> int {
  GATE(ctx, 0, "event.subscribe", -1);
  if (event_id == nullptr) return -1;
  // The module id comes from the context, not from the caller: a module
  // subscribing on another module's behalf is not a thing that should be
  // expressible. The result is the manager's: a refused subscription says so.
  return GpgFrontend::Module::ModuleManager::GetInstance().ListenEvent(
             gate.ModuleId(), QString::fromUtf8(event_id))
             ? 0
             : -1;
}

auto EventAnswer(GFHostContextRef ctx, const GFModuleEventAnswer* answer)
    -> int {
  // The parameter list is transferred whatever happens next, so it is taken
  // over first -- before the gate, too: a refused answer must not leak it.
  // It is plain process-allocator memory, not a handle, so taking it needs
  // no attribution.
  const auto params = answer == nullptr
                          ? QMap<QString, GpgFrontend::GFBuffer>{}
                          : ConvertEventParamsToMap(answer->params);
  GATE(ctx, 0, "event.answer", -1);
  if (answer == nullptr || answer->trigger_id == nullptr) return -1;

  return GpgFrontend::Module::ModuleManager::GetInstance().AnswerEvent(
             QString::fromUtf8(answer->trigger_id), gate.ModuleId(), params)
             ? 0
             : -1;
}

const GFHostEventApi kEventApi = {sizeof(GFHostEventApi), &EventSubscribe,
                                  &EventAnswer};

/* --- bootstrap ----------------------------------------------------------- */

auto BootRegisterTranslatorReader(GFHostContextRef ctx, const char* id,
                                  GFTranslatorDataReader reader) -> int {
  GATE(ctx, 0, "bootstrap.register_translator_reader", -1);
  // The module id comes from the context, as in EventSubscribe: a module must
  // not be able to replace another module's translations. @p id stays in the
  // signature for the ABI and is only checked.
  const QByteArray module_id(gate.ModuleUtf8());
  if (module_id.isEmpty() || reader == nullptr) return -1;
  if (id != nullptr && module_id != QByteArray(id)) {
    LOG_W() << "bootstrap.register_translator_reader: module" << module_id
            << "tried to register translations for" << id;
    return -1;
  }
  return GFAppRegisterTranslatorReader(module_id.constData(), reader);
}

const GFHostBootstrapApi kBootstrapApi = {sizeof(GFHostBootstrapApi),
                                          &BootRegisterTranslatorReader};

/* --- gpg ----------------------------------------------------------------- */

auto GpgCurrentChannel(GFHostContextRef ctx) -> int {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.current_channel", -1);
  return GFGpgCurrentGpgContextChannel();
}

auto GpgSign(GFHostContextRef ctx, int channel, const char* const* key_ids,
             size_t key_ids_size, GFBufferView in, int sign_mode, int ascii,
             GFGpgResultRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.sign", -1);
  return GFGpgSign(channel, key_ids, key_ids_size, in, sign_mode, ascii, out);
}

auto GpgEncrypt(GFHostContextRef ctx, int channel, const char* const* key_ids,
                size_t key_ids_size, GFBufferView in, int ascii,
                GFGpgResultRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.encrypt", -1);
  return GFGpgEncrypt(channel, key_ids, key_ids_size, in, ascii, out);
}

auto GpgDecrypt(GFHostContextRef ctx, int channel, GFBufferView in,
                GFGpgResultRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.decrypt", -1);
  return GFGpgDecrypt(channel, in, out);
}

auto GpgDecryptVerify(GFHostContextRef ctx, int channel, GFBufferView in,
                      GFGpgResultRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.decrypt_verify", -1);
  return GFGpgDecryptVerify(channel, in, out);
}

auto GpgVerify(GFHostContextRef ctx, int channel, GFBufferView in,
               GFBufferView signature, GFGpgResultRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.verify", -1);
  return GFGpgVerify(channel, in, signature, out);
}

auto GpgResultStatus(GFHostContextRef ctx, GFGpgResultRef r) -> int {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.result_status", GF_GPG_BAD_REQUEST);
  return GFGpgResultStatusOf(r);
}

auto GpgResultError(GFHostContextRef ctx, GFGpgResultRef r) -> uint32_t {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.result_error", 0U);
  return GFGpgResultError(r);
}

auto GpgResultData(GFHostContextRef ctx, GFGpgResultRef r) -> GFBufferView {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.result_data", nullptr);
  return GFGpgResultData(r);
}

auto GpgResultText(GFHostContextRef ctx, GFGpgResultRef r, int field) -> const
    char* {
  // "" rather than NULL on every failure path: the header promises a string.
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.result_text", "");
  switch (field) {
    case GF_GPG_RESULT_TEXT_CAPSULE_ID:
      return GFGpgResultCapsuleId(r);
    case GF_GPG_RESULT_TEXT_ERROR_STRING:
      return GFGpgResultErrorString(r);
    case GF_GPG_RESULT_TEXT_HASH_ALGO:
      return GFGpgResultHashAlgo(r);
    case GF_GPG_RESULT_TEXT_VERIFY_CAPSULE_ID:
      return GFGpgResultVerifyCapsuleId(r);
    default:
      LOG_W() << "gpg.result_text: unknown field" << field;
      return "";
  }
}

auto GpgResultTakeData(GFHostContextRef ctx, GFGpgResultRef r) -> GFBufferRef {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.result_take_data", nullptr);
  return GFGpgResultTakeData(r);
}

void GpgResultRelease(GFHostContextRef ctx, GFGpgResultRef r) {
  GATE_VOID(ctx, GF_HOST_CAP_GPG, "gpg.result_release");
  GFGpgResultRelease(r);
}

auto GpgResultOutstanding(GFHostContextRef ctx) -> size_t {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.result_outstanding_count", 0);
  return GFGpgResultOutstandingCount(gate.ModuleUtf8());
}

auto GpgAnalyseResult(GFHostContextRef ctx, int channel, int operation,
                      uint32_t err, const char* capsule_id, uint32_t want,
                      GFGpgAnalysis* out) -> int {
  // Written only within the caller's own struct_size: a struct grows by
  // appending, and one from an older SDK has no room for what came later.
  // Every part reads NULL on every refusal, the gate's included.
  const auto caller_size =
      out == nullptr || out->struct_size < sizeof(size_t)
          ? size_t{0}
          : std::min(out->struct_size, sizeof(GFGpgAnalysis));
  const auto deliver = [out, caller_size](const GFGpgAnalysis& value) {
    if (caller_size == 0) return;
    std::memcpy(out, &value, caller_size);
    out->struct_size = caller_size;
  };
  deliver(GFGpgAnalysis{sizeof(GFGpgAnalysis), nullptr, nullptr, nullptr});
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.analyse_result", -1);
  if (caller_size == 0) return -1;

  const char* report = nullptr;
  const char* cards = nullptr;
  const char* info_json = nullptr;

  // A null out-parameter is how the underlying calls are told to skip
  // producing something, so `want` becomes three conditional addresses rather
  // than a branch per combination.
  const char** report_slot =
      (want & GF_GPG_ANALYSE_WANT_REPORT) != 0 ? &report : nullptr;
  const char** cards_slot =
      (want & GF_GPG_ANALYSE_WANT_CARDS) != 0 ? &cards : nullptr;
  const char** info_slot =
      (want & GF_GPG_ANALYSE_WANT_INFO_JSON) != 0 ? &info_json : nullptr;

  // The report is the one output the underlying calls always produce, so ask
  // for it even when the caller did not and discard it below. Passing null
  // there is not part of their contract.
  const char* discard = nullptr;
  if (report_slot == nullptr) report_slot = &discard;

  int status = -1;
  switch (operation) {
    case GF_GPG_ANALYSE_ENCRYPT:
      status = GFAnalyseEncryptResultInfoByCapsule(
          channel, err, capsule_id, report_slot, cards_slot, info_slot);
      break;
    case GF_GPG_ANALYSE_SIGN:
      status = GFAnalyseSignResultInfoByCapsule(
          channel, err, capsule_id, report_slot, cards_slot, info_slot);
      break;
    case GF_GPG_ANALYSE_DECRYPT:
      status = GFAnalyseDecryptResultInfoByCapsule(
          channel, err, capsule_id, report_slot, cards_slot, info_slot);
      break;
    case GF_GPG_ANALYSE_VERIFY:
      status = GFAnalyseVerifyResultInfoByCapsule(
          channel, err, capsule_id, report_slot, cards_slot, info_slot);
      break;
    default:
      LOG_W() << "gpg.analyse_result: unknown operation" << operation;
      return -1;
  }

  if (discard != nullptr) GFFreeMemory(const_cast<char*>(discard));

  // A part the caller's struct has no room for would be lost, not leaked.
  const auto fits = [caller_size](size_t offset) {
    return caller_size >= offset + sizeof(char*);
  };
  if (!fits(offsetof(GFGpgAnalysis, cards)) && cards != nullptr) {
    GFFreeMemory(const_cast<char*>(cards));
    cards = nullptr;
  }
  if (!fits(offsetof(GFGpgAnalysis, info_json)) && info_json != nullptr) {
    GFFreeMemory(const_cast<char*>(info_json));
    info_json = nullptr;
  }
  if (!fits(offsetof(GFGpgAnalysis, report)) && report != nullptr) {
    GFFreeMemory(const_cast<char*>(report));
    report = nullptr;
  }
  deliver(GFGpgAnalysis{sizeof(GFGpgAnalysis), const_cast<char*>(report),
                        const_cast<char*>(cards),
                        const_cast<char*>(info_json)});
  return status;
}

auto GpgPublicKey(GFHostContextRef ctx, int channel, const char* key_id,
                  int ascii) -> GFBufferRef {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.public_key", nullptr);
  // Handed over as a buffer, like every other owned payload in this ABI: one
  // release, counted in the ledger, wiped when it dies.
  return GFGpgPublicKey(channel, key_id, ascii);
}

auto GpgKeyPrimaryUid(GFHostContextRef ctx, int channel, const char* key_id,
                      GFBufferRef* name, GFBufferRef* email,
                      GFBufferRef* comment) -> int {
  // NULL on every failure, the gate's included: a caller that releases what
  // it was given must never be handed its own uninitialised stack.
  for (auto* out : {name, email, comment}) {
    if (out != nullptr) *out = nullptr;
  }
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.key_primary_uid", -1);

  const auto parts = GFGpgKeyPrimaryUidParts(channel, key_id);
  if (!parts) return -1;

  // A part that could not be handed over fails the call: reporting success
  // with a NULL part would read as "this UID has no such part". A caller that
  // wants only the address asks for only the address.
  auto ok = true;
  const auto adopt = [&ok](const QString& text, GFBufferRef* out) {
    if (out == nullptr) return;
    const auto bytes = text.toUtf8();
    *out = GFBufferNewFromBytes(bytes.constData(),
                                static_cast<size_t>(bytes.size()));
    if (*out == nullptr) ok = false;
  };
  adopt((*parts)[0], name);
  adopt((*parts)[1], email);
  adopt((*parts)[2], comment);
  if (ok) return 0;
  for (auto* out : {name, email, comment}) {
    if (out != nullptr && *out != nullptr) {
      GFBufferRelease(*out);
      *out = nullptr;
    }
  }
  return -1;
}

auto GpgExportKey(GFHostContextRef ctx, int channel, const char* key_id,
                  int ascii, GFBufferRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.export_key", -1);
  return GFGpgExportKey(channel, key_id, ascii, out);
}

auto GpgImportKeys(GFHostContextRef ctx, int channel, void* parent,
                   GFBufferView data) -> int {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.import_keys", -1);
  // The parent is ignored: the Host parents its own import dialog, and a
  // pointer from a module is never taken for a widget.
  (void)parent;
  // A stale or foreign handle is a refusal, not an empty import. The bytes
  // are shared, as for GpgImportKeysMatching, so no size is narrowed on the
  // way and there is no 2 GiB ceiling for it to need.
  const auto bytes = gf_sdk_internal::ReadBuffer(data, "gpg.import_keys");
  if (!bytes) return -1;
  return GFGpgImportKeys(channel, *bytes);
}

auto GpgImportKeysMatching(GFHostContextRef ctx, int channel, GFBufferView data,
                           const char* wanted, int* dropped) -> int {
  if (dropped != nullptr) *dropped = 0;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.import_keys_matching", -1);
  if (wanted == nullptr) return -1;
  const auto bytes =
      gf_sdk_internal::ReadBuffer(data, "gpg.import_keys_matching");
  if (!bytes) return -1;
  return GFGpgImportKeysMatching(
      channel, *bytes,
      QString::fromUtf8(wanted).split('\n', Qt::SkipEmptyParts), dropped);
}

auto GpgFindKeys(GFHostContextRef ctx, int channel, const char* email,
                 GFGpgKeyBriefListRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.find_keys", -1);
  return GFGpgFindKeys(channel, email, out);
}

auto GpgKeyBriefOf(GFHostContextRef ctx, int channel, const char* spec,
                   GFGpgKeyBriefListRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.key_brief_of", -1);
  return GFGpgKeyBriefOf(channel, spec, out);
}

auto GpgKeyBriefCount(GFHostContextRef ctx, GFGpgKeyBriefListRef l) -> size_t {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.key_brief_count", 0);
  return GFGpgKeyBriefListCount(l);
}

auto GpgKeyBriefAt(GFHostContextRef ctx, GFGpgKeyBriefListRef l, size_t i)
    -> const GFGpgKeyBriefRow* {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.key_brief_at", nullptr);
  return gf_sdk_internal::KeyBriefRowAt(l, i);
}

void GpgKeyBriefRelease(GFHostContextRef ctx, GFGpgKeyBriefListRef l) {
  GATE_VOID(ctx, GF_HOST_CAP_GPG, "gpg.key_brief_release");
  GFGpgKeyBriefListRelease(l);
}

auto GpgSniffRecipients(GFHostContextRef ctx, int channel, GFBufferView in,
                        GFGpgRecipientListRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.sniff_recipients", -1);
  return GFGpgSniffRecipients(channel, in, out);
}

auto GpgRecipientCount(GFHostContextRef ctx, GFGpgRecipientListRef l)
    -> size_t {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.recipient_count", 0);
  return GFGpgRecipientListCount(l);
}

auto GpgRecipientAt(GFHostContextRef ctx, GFGpgRecipientListRef l, size_t i)
    -> const GFGpgRecipientRow* {
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.recipient_at", nullptr);
  return gf_sdk_internal::RecipientRowAt(l, i);
}

void GpgRecipientRelease(GFHostContextRef ctx, GFGpgRecipientListRef l) {
  GATE_VOID(ctx, GF_HOST_CAP_GPG, "gpg.recipient_release");
  GFGpgRecipientListRelease(l);
}

auto GpgListAddresses(GFHostContextRef ctx, int channel, int secret_only,
                      GFStringListRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.list_addresses", -1);
  return GFGpgListAddresses(channel, secret_only, out);
}

auto GpgEncryptSymmetric(GFHostContextRef ctx, int channel, GFBufferView in,
                         int ascii, GFGpgResultRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.encrypt_symmetric", -1);
  return GFGpgEncryptSymmetric(channel, in, ascii, out);
}

auto GpgSniffSigners(GFHostContextRef ctx, int channel, GFBufferView in,
                     GFGpgRecipientListRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_GPG, "gpg.sniff_signers", -1);
  return GFGpgSniffSigners(channel, in, out);
}

const GFHostGpgApi kGpgApi = {
    sizeof(GFHostGpgApi),
    &GpgCurrentChannel,
    &GpgSign,
    &GpgEncrypt,
    &GpgDecrypt,
    &GpgVerify,
    &GpgResultStatus,
    &GpgResultError,
    &GpgResultData,
    &GpgResultText,
    &GpgResultTakeData,
    &GpgResultRelease,
    &GpgResultOutstanding,
    &GpgAnalyseResult,
    &GpgPublicKey,
    &GpgKeyPrimaryUid,
    &GpgExportKey,
    &GpgImportKeys,
    &GpgFindKeys,
    &GpgKeyBriefCount,
    &GpgKeyBriefAt,
    &GpgKeyBriefRelease,
    &GpgSniffRecipients,
    &GpgRecipientCount,
    &GpgRecipientAt,
    &GpgRecipientRelease,
    &GpgListAddresses,
    &GpgEncryptSymmetric,
    &GpgImportKeysMatching,
    &GpgSniffSigners,
    &GpgDecryptVerify,
    &GpgKeyBriefOf,
};

/* --- list ---------------------------------------------------------------- */

auto ListStringCount(GFHostContextRef ctx, GFStringListRef l) -> size_t {
  GATE(ctx, 0, "list.string_count", 0);
  return GFStringListCount(l);
}

auto ListStringAt(GFHostContextRef ctx, GFStringListRef l, size_t i) -> const
    char* {
  GATE(ctx, 0, "list.string_at", nullptr);
  return GFStringListAt(l, i);
}

void ListStringRelease(GFHostContextRef ctx, GFStringListRef l) {
  GATE_VOID(ctx, 0, "list.string_release");
  GFStringListRelease(l);
}

auto ListOutstanding(GFHostContextRef ctx) -> size_t {
  GATE(ctx, 0, "list.outstanding_count", 0);
  return GFGpgListOutstandingCount(gate.ModuleUtf8());
}

const GFHostListApi kListApi = {sizeof(GFHostListApi), &ListStringCount,
                                &ListStringAt, &ListStringRelease,
                                &ListOutstanding};

/* --- pgp ----------------------------------------------------------------- */

auto PgpInspect(GFHostContextRef ctx, GFBufferView in, GFBufferRef* out)
    -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_PGP, "pgp.inspect", -1);
  if (out == nullptr) return -1;

  // The reference case for the whole arrangement: the public SDK function is
  // module-side and calls this; this is the only code that may name
  // GpgFrontend::InspectOpenPGPData, and it does so one layer down.
  const auto json = GFPgpInspectData(in);
  if (!json) return -1;

  *out = GFBufferNewFromBytes(json->constData(),
                              static_cast<size_t>(json->size()));
  return *out == nullptr ? -1 : 0;
}

const GFHostPgpApi kPgpApi = {sizeof(GFHostPgpApi), &PgpInspect};

/* --- ui ------------------------------------------------------------------ */

/**
 * @brief A legacy entry point that handed out, or took, Host Qt objects.
 *
 * Each keeps its slot -- the ABI stays at 4, and an older module finds the
 * table the shape it expects -- and refuses, saying once per module and
 * entry point what replaced it. A module never receives a Host object, and
 * never parents anything to one, whatever it was built against.
 */
void Removed(GFHostContextRef ctx, const char* entry, const char* instead) {
  static QMutex mutex;
  static QSet<QString> said;
  const auto module = gf_sdk_internal::ContextModuleId(ctx);
  {
    QMutexLocker locker(&mutex);
    const auto key = module + "/" + entry;
    if (said.contains(key)) return;
    said.insert(key);
  }
  LOG_W() << entry << "no longer hands Host objects to modules; module"
          << module << "should use" << instead;
}

auto UiCreateObject(GFHostContextRef ctx, QObjectFactory, void*) -> void* {
  GATE(ctx, GF_HOST_CAP_UI, "ui.create_object", nullptr);
  Removed(ctx, "ui.create_object", "a native widget (GFModuleNativeWidget.h)");
  return nullptr;
}

auto UiGetObject(GFHostContextRef ctx, const char*) -> void* {
  GATE(ctx, GF_HOST_CAP_UI, "ui.get_object", nullptr);
  Removed(ctx, "ui.get_object",
          "an anchor in its UI script, a command, or a query");
  return nullptr;
}

auto UiShowDialog(GFHostContextRef ctx, void*, void*) -> int {
  GATE(ctx, GF_HOST_CAP_UI, "ui.show_dialog", -1);
  Removed(ctx, "ui.show_dialog",
          "a dialog mount and org.gpgfrontend.view.open");
  return -1;
}

auto UiThemeColor(GFHostContextRef ctx, int, void*) -> uint32_t {
  GATE(ctx, GF_HOST_CAP_UI, "ui.theme_color", 0U);
  Removed(ctx, "ui.theme_color", "GFUIThemeColorForRole");
  return 0U;
}

auto UiThemeColorRole(GFHostContextRef ctx, int role) -> uint32_t {
  GATE(ctx, GF_HOST_CAP_UI, "ui.theme_color_role", 0U);
  return GFUIPaletteColor(role);
}

auto UiCopySensitiveText(GFHostContextRef ctx, GFBufferView text,
                         int64_t expiry_seconds) -> int {
  GATE(ctx, GF_HOST_CAP_UI, "ui.copy_sensitive_text", -1);
  return GFUICopySensitiveText(text, expiry_seconds);
}

auto UiUserFilePath(GFHostContextRef ctx) -> GFBufferRef {
  GATE(ctx, GF_HOST_CAP_UI, "ui.user_file_path", nullptr);
  const auto path = GFUIDefaultUserFilePath().toUtf8();
  return GFBufferNewFromBytes(path.constData(),
                              static_cast<size_t>(path.size()));
}

auto UiRegisterSettingsPage(GFHostContextRef ctx, const GFUISettingsPageSpec*)
    -> int {
  GATE(ctx, GF_HOST_CAP_UI, "ui.register_settings_page", -1);
  Removed(ctx, "ui.register_settings_page",
          "a SettingsWidget, mounted by its UI script");
  return -1;
}

auto UiUnregisterSettingsPage(GFHostContextRef ctx, const char*) -> int {
  GATE(ctx, GF_HOST_CAP_UI, "ui.unregister_settings_page", -1);
  return -1;
}

auto UiRegisterTabView(GFHostContextRef ctx, const GFUITabViewSpec*) -> int {
  GATE(ctx, GF_HOST_CAP_UI, "ui.register_tab_view", -1);
  Removed(ctx, "ui.register_tab_view",
          "a DocumentWidget, mounted by its UI script on an editor anchor");
  return -1;
}

auto UiUnregisterTabView(GFHostContextRef ctx, const char*) -> int {
  GATE(ctx, GF_HOST_CAP_UI, "ui.unregister_tab_view", -1);
  return -1;
}

auto UiRegisterFileExtension(GFHostContextRef ctx, const char*, const char*)
    -> int {
  GATE(ctx, GF_HOST_CAP_UI, "ui.register_file_extension", -1);
  Removed(ctx, "ui.register_file_extension",
          "`extensions` on an editor anchor");
  return -1;
}

const GFHostUiApi kUiApi = {
    sizeof(GFHostUiApi),
    &UiCreateObject,
    &UiGetObject,
    &UiShowDialog,
    &UiThemeColor,
    &UiUserFilePath,
    &UiRegisterSettingsPage,
    &UiUnregisterSettingsPage,
    &UiRegisterTabView,
    &UiUnregisterTabView,
    &UiRegisterFileExtension,
    &UiThemeColorRole,
    &UiCopySensitiveText,
};

/* --- editor -------------------------------------------------------------- */

auto EditorTakeCurrentContent(GFHostContextRef ctx) -> GFBufferRef {
  GATE(ctx, GF_HOST_CAP_EDITOR, "editor.take_current_content", nullptr);
  return GFUITakeCurrentEditorContent();
}

auto EditorCurrentDocument(GFHostContextRef ctx, GFBufferRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_EDITOR, "editor.current_document", -1);
  if (out == nullptr) return -1;
  const auto info = GpgFrontend::UI::CurrentDocumentInfo();
  if (!info.has_value()) return -1;
  const auto bytes = QCborValue(*info).toCbor();
  *out = GFBufferNewFromBytes(bytes.constData(),
                              static_cast<size_t>(bytes.size()));
  return *out == nullptr ? -1 : 0;
}

const GFHostEditorApi kEditorApi = {
    sizeof(GFHostEditorApi), &EditorTakeCurrentContent, &EditorCurrentDocument};

/* --- storage ------------------------------------------------------------- */

auto StorageSettingsRoot(GFHostContextRef ctx) -> void* {
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.settings_root", nullptr);
  Removed(ctx, "storage.settings_root",
          "GFStorageSettingGet/Set: the module's own group, or a shared key");
  return nullptr;
}

auto StorageCacheGet(GFHostContextRef ctx, int store, const char* key,
                     GFBufferRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.cache_get", -1);
  if (out == nullptr || key == nullptr) return -1;

  // Octets in, octets out: the value never passes through a C string or a
  // QString, so an embedded NUL or invalid UTF-8 survives, and a secret goes
  // from one wiping buffer to another without an ordinary copy in between.
  GpgFrontend::GFBuffer value;
  if (!GFModuleCacheGet(gate.ModuleId(), store, QString::fromUtf8(key),
                        &value)) {
    return -1;
  }

  *out = GFBufferNewFromBytes(value.Data(), value.Size());
  return *out == nullptr ? -1 : 0;
}

auto StorageCacheSet(GFHostContextRef ctx, int store, const char* key,
                     GFBufferView value, int64_t ttl_seconds) -> int {
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.cache_set", -1);
  if (key == nullptr) return -1;

  // A stale or foreign handle reads as no bytes at all, and an empty value
  // means "remove", so it used to delete what was stored and report success.
  // Only a live handle of the caller's own is a value; an empty one still
  // removes.
  const auto resolved = gf_sdk_internal::ReadBuffer(value, "storage.cache_set");
  if (!resolved) return -1;
  GpgFrontend::GFBuffer bytes(resolved->Size());
  if (resolved->Size() > 0) {
    memcpy(bytes.Data(), resolved->Data(), resolved->Size());
  }

  if (store != GF_STORE_SESSION && store != GF_STORE_DURABLE &&
      store != GF_STORE_SECURE_DURABLE) {
    LOG_W() << "storage.cache_set: unknown store" << store;
    return -1;
  }
  return GFModuleCacheSet(gate.ModuleId(), store, QString::fromUtf8(key), bytes,
                          ttl_seconds)
             ? 0
             : -1;
}

auto StorageCacheRemove(GFHostContextRef ctx, int store, const char* key)
    -> int {
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.cache_remove", -1);
  if (key == nullptr) return -1;
  return GFModuleCacheRemove(gate.ModuleId(), store, QString::fromUtf8(key))
             ? 0
             : -1;
}

/**
 * @brief The register-table address a module may use, or false.
 *
 * ONE rule, for reading and writing alike. Namespaces and keys are
 * lower-case -- a mixed-case read used to miss a value the write had
 * lower-cased. A module WRITES only its own namespace, named by the context
 * rather than by the caller: the table also carries the host's `core` values,
 * which startup reads back, and those are not a module's to change. Reading
 * is not restricted -- nothing secret is kept here.
 *
 * The namespace is folded into ONE table segment (GRTSegment, '.' -> '/'):
 * the table splits a path on dots, so the unfolded namespace of module `a.b`
 * plus key `c.x` used to land in module `a.b.c`'s namespace, and module
 * `core.env` wrote straight into the host's `core.env.*` values. Folded, every
 * module's namespace is one segment no other id, and not `core`, can reach.
 */
auto StateAddress(const gf_sdk_internal::Gate& gate, const char* ns,
                  const char* key, bool write, QString& out_ns,
                  QString& out_key) -> bool {
  if (ns == nullptr || key == nullptr) return false;
  out_ns = GpgFrontend::Module::GRTSegment(QString::fromUtf8(ns));
  out_key = QString::fromUtf8(key).toLower();
  if (out_ns.isEmpty()) return false;
  if (!write) return true;
  const auto own = gate.ModuleId();
  if (!own.isEmpty() && out_ns == GpgFrontend::Module::GRTSegment(own)) {
    return true;
  }
  LOG_W() << "module" << own << "may not write the register table namespace"
          << out_ns << "; a module writes only its own";
  return false;
}

auto StorageStateGetText(GFHostContextRef ctx, const char* ns, const char* key,
                         GFBufferRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.state_get_text", -1);
  if (out == nullptr) return -1;
  QString n;
  QString k;
  if (!StateAddress(gate, ns, key, false, n, k)) return -1;

  // std::optional, not "or a default": the register table really can be asked
  // for something it does not hold, and collapsing that into the caller's
  // fallback is what made the old entry points unable to say "absent".
  const auto value = GpgFrontend::Module::RetrieveRTValueTyped<QString>(n, k);
  if (!value.has_value()) return -1;

  const auto utf8 = value->toUtf8();
  *out =
      GFBufferNewFromBytes(utf8.constData(), static_cast<size_t>(utf8.size()));
  return *out == nullptr ? -1 : 0;
}

auto StorageStateSetText(GFHostContextRef ctx, const char* ns, const char* key,
                         GFBufferView value) -> int {
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.state_set_text", -1);
  QString n;
  QString k;
  if (!StateAddress(gate, ns, key, true, n, k)) return -1;

  // A stale or foreign handle is a refusal: it used to read as no bytes and
  // overwrite the value with "".
  const auto bytes =
      gf_sdk_internal::ReadBuffer(value, "storage.state_set_text");
  if (!bytes) return -1;
  const auto text = QString::fromUtf8(static_cast<const char*>(bytes->Data()),
                                      static_cast<qsizetype>(bytes->Size()));
  return GpgFrontend::Module::UpsertRTValue(n, k, text) ? 0 : -1;
}

auto StorageStateGetBool(GFHostContextRef ctx, const char* ns, const char* key,
                         int* out) -> int {
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.state_get_bool", -1);
  if (out == nullptr) return -1;
  QString n;
  QString k;
  if (!StateAddress(gate, ns, key, false, n, k)) return -1;

  const auto value = GpgFrontend::Module::RetrieveRTValueTyped<bool>(n, k);
  if (!value.has_value()) return -1;
  *out = *value ? 1 : 0;
  return 0;
}

auto StorageStateSetBool(GFHostContextRef ctx, const char* ns, const char* key,
                         int value) -> int {
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.state_set_bool", -1);
  QString n;
  QString k;
  if (!StateAddress(gate, ns, key, true, n, k)) return -1;
  return GpgFrontend::Module::UpsertRTValue(n, k, value != 0) ? 0 : -1;
}

auto StorageStateGetInt(GFHostContextRef ctx, const char* ns, const char* key,
                        int64_t* out) -> int {
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.state_get_int", -1);
  if (out == nullptr) return -1;
  QString n;
  QString k;
  if (!StateAddress(gate, ns, key, false, n, k)) return -1;

  // Every integer width the host publishes is one answer here; anything else
  // -- text that happens to hold digits included -- is a miss, as for the
  // other typed reads.
  const auto value =
      GpgFrontend::Module::ModuleManager::GetInstance().RetrieveRTValue(n, k);
  if (!value.has_value() || !value->has_value()) return -1;
  const auto& held = *value;
  if (held.type() == typeid(int)) {
    *out = std::any_cast<int>(held);
  } else if (held.type() == typeid(qint64)) {
    *out = std::any_cast<qint64>(held);
  } else if (held.type() == typeid(uint)) {
    *out = std::any_cast<uint>(held);
  } else if (held.type() == typeid(quint64)) {
    const auto wide = std::any_cast<quint64>(held);
    if (wide > static_cast<quint64>(std::numeric_limits<int64_t>::max())) {
      return -1;
    }
    *out = static_cast<int64_t>(wide);
  } else {
    return -1;
  }
  return 0;
}

auto StorageStateListChildren(GFHostContextRef ctx, const char* ns,
                              const char* key, GFStringListRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.state_list_children", -1);
  if (out == nullptr) return -1;
  QString n;
  QString k;
  if (!StateAddress(gate, ns, key, false, n, k)) return -1;
  return gf_sdk_internal::NewStringList(
      GpgFrontend::Module::ListRTChildKeys(n, k), out);
}

/// The full settings key a module may use, or empty -- which is a refusal,
/// logged once here so the policy's answer is visible where it bites.
auto SettingKey(const gf_sdk_internal::Gate& gate, int scope, const char* key,
                bool write) -> QString {
  if (key == nullptr) return {};
  if (scope != GF_SETTING_MODULE && scope != GF_SETTING_HOST) return {};
  const auto module = gate.ModuleId();
  const auto full = GpgFrontend::Module::ResolveModuleSettingKey(
      module, static_cast<GpgFrontend::Module::ModuleSettingScope>(scope),
      QString::fromUtf8(key), write);
  if (full.isEmpty()) {
    LOG_W() << "module" << module << "may not" << (write ? "write" : "read")
            << "setting" << key << "in scope" << scope;
  }
  return full;
}

/// A setting as the settings file is to keep it. A module's own values are
/// stored typed, as CBOR: the file keeps a boolean or a number only as text,
/// so after a restart false read back as the string "false" and 5 as "5".
/// The Host's shared settings stay plain, for the Host's own readers.
auto StoredSetting(int scope, const QCborValue& value) -> QVariant {
  if (scope != GF_SETTING_MODULE) return value.toVariant();
  return QVariant::fromValue(value);
}

/// What StoredSetting() kept: typed CBOR, or a plain value -- a Host setting,
/// or one written before module settings were stored typed -- which reads as
/// it always did.
auto SettingValue(const QVariant& stored) -> QCborValue {
  if (stored.metaType().id() == QMetaType::QCborValue) {
    return stored.value<QCborValue>();
  }
  return QCborValue::fromVariant(stored);
}

auto StorageSettingGet(GFHostContextRef ctx, int scope, const char* key,
                       GFBufferRef* out) -> int {
  if (out != nullptr) *out = nullptr;
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.setting_get", -1);
  if (out == nullptr) return -1;
  const auto full = SettingKey(gate, scope, key, false);
  if (full.isEmpty()) return -1;

  const auto settings = GpgFrontend::GetSettings();
  if (!settings.contains(full)) return -1;
  const auto bytes = SettingValue(settings.value(full)).toCbor();
  *out = GFBufferNewFromBytes(bytes.constData(),
                              static_cast<size_t>(bytes.size()));
  return *out == nullptr ? -1 : 0;
}

auto StorageSettingSet(GFHostContextRef ctx, int scope, const char* key,
                       GFBufferView cbor) -> int {
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.setting_set", -1);
  const auto full = SettingKey(gate, scope, key, true);
  if (full.isEmpty()) return -1;

  const auto bytes = gf_sdk_internal::ReadBuffer(cbor, "storage.setting_set");
  if (!bytes || bytes->Empty()) return -1;
  QCborParserError error{};
  const auto value = QCborValue::fromCbor(
      QByteArray::fromRawData(bytes->Data(),
                              static_cast<qsizetype>(bytes->Size())),
      &error);
  if (error.error != QCborError::NoError) return -1;

  // A fresh QSettings per call: the object is not thread-safe, and a module
  // calls from its own threads. It writes on destruction, which is here.
  auto settings = GpgFrontend::GetSettings();
  settings.setValue(full, StoredSetting(scope, value));
  return 0;
}

auto StorageSettingRemove(GFHostContextRef ctx, int scope, const char* key)
    -> int {
  GATE(ctx, GF_HOST_CAP_STORAGE, "storage.setting_remove", -1);
  const auto full = SettingKey(gate, scope, key, true);
  if (full.isEmpty()) return -1;
  auto settings = GpgFrontend::GetSettings();
  settings.remove(full);
  return 0;
}

const GFHostStorageApi kStorageApi = {
    sizeof(GFHostStorageApi),  &StorageSettingsRoot, &StorageCacheGet,
    &StorageCacheSet,          &StorageCacheRemove,  &StorageStateGetText,
    &StorageStateSetText,      &StorageStateGetBool, &StorageStateSetBool,
    &StorageStateListChildren, &StorageSettingGet,   &StorageSettingSet,
    &StorageSettingRemove,     &StorageStateGetInt,
};

/* --- process ------------------------------------------------------------- */

auto ProcessExecute(GFHostContextRef ctx, GFCommandExecuteContext** contexts,
                    size_t count) -> int {
  GATE(ctx, GF_HOST_CAP_PROCESS, "process.execute", -1);
  // Refused rather than narrowed: a count past int32 used to wrap.
  if (contexts == nullptr || count == 0 ||
      count > static_cast<size_t>(std::numeric_limits<int32_t>::max())) {
    return -1;
  }
  GFExecuteCommandBatchSync(QByteArray(gate.ModuleUtf8()), contexts,
                            static_cast<int32_t>(count));
  return 0;
}

const GFHostProcessApi kProcessApi = {sizeof(GFHostProcessApi),
                                      &ProcessExecute};

}  // namespace

namespace gf_sdk_internal {

void FillHostApiGroups(GFHostApi& table, uint32_t granted) {
  // Always granted. Withholding any of these would not restrict a module, it
  // would stop it being one.
  table.buffer = &kBufferApi;
  table.log = &kLogApi;
  table.app = &kAppApi;
  table.event = &kEventApi;
  table.bootstrap = &kBootstrapApi;
  table.list = &kListApi;
  table.archive = &kArchiveApi;
  table.tls = &kTlsApi;

  table.gpg = (granted & GF_HOST_CAP_GPG) != 0 ? &kGpgApi : nullptr;
  table.pgp = (granted & GF_HOST_CAP_PGP) != 0 ? &kPgpApi : nullptr;
  table.ui = (granted & GF_HOST_CAP_UI) != 0 ? &kUiApi : nullptr;
  table.editor = (granted & GF_HOST_CAP_EDITOR) != 0 ? &kEditorApi : nullptr;
  table.storage = (granted & GF_HOST_CAP_STORAGE) != 0 ? &kStorageApi : nullptr;
  table.process = (granted & GF_HOST_CAP_PROCESS) != 0 ? &kProcessApi : nullptr;

  // Always present: every command states the capabilities its CALLER needs,
  // and the registry checks them per call.
  table.command = &kCommandApi;
  // The groups that need more than one capability get them all or nothing.
  const auto has = [granted](uint32_t needs) {
    return (granted & needs) == needs;
  };
  table.script = has(GF_HOST_GROUP_NEEDS_SCRIPT) ? &kScriptApi : nullptr;
  table.native = has(GF_HOST_GROUP_NEEDS_NATIVE) ? &kNativeApi : nullptr;
  table.html_view =
      has(GF_HOST_GROUP_NEEDS_HTML_VIEW) ? &kHtmlViewApi : nullptr;
  table.html_provider =
      has(GF_HOST_GROUP_NEEDS_HTML_PROVIDER) ? &kHtmlProviderApi : nullptr;
  table.web_editor =
      has(GF_HOST_GROUP_NEEDS_WEB_EDITOR) ? &kWebEditorApi : nullptr;
  table.web_editor_provider = has(GF_HOST_GROUP_NEEDS_WEB_EDITOR_PROVIDER)
                                  ? &kWebEditorProviderApi
                                  : nullptr;
}

}  // namespace gf_sdk_internal
