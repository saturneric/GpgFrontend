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

#include <cstring>

#include "GFHostImpl.h"
#include "core/GFConstants.h"
#include "core/function/CacheManager.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SecureMemoryAllocator.h"
#include "core/function/gpg/GpgCommandExecutor.h"
#include "core/model/GFBuffer.h"
#include "core/profile/ProfileSecureKeyManager.h"
#include "core/utils/BuildInfoUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/MemoryUtils.h"
#include "private/GFHostContext.h"
#include "private/GFHostEnter.h"
#include "private/GFSDKPrivate.h"
#include "ui/UIModuleManager.h"
#include "ui/UISignalStation.h"
#include "ui/function/ApplicationRestart.h"

namespace gf_host {

auto GFAllocateMemory(uint32_t size) -> void* {
  return GpgFrontend::SMAMalloc(size);
}

auto GFReallocateMemory(void* ptr, uint32_t size) -> void* {
  return GpgFrontend::SMARealloc(ptr, size);
}

void GFFreeMemory(void* ptr) { return GpgFrontend::SMAFree(ptr); }

auto GFProjectVersion() -> const char* {
  // Borrowed statics, see the note in GFHttpRequestUserAgent: a caller-owned
  // const char* is implicitly convertible to QString, so every call site that
  // assigned one straight into a QString leaked silently.
  static const QByteArray kVersion = GpgFrontend::GetProjectVersion().toUtf8();
  return kVersion.constData();
}

auto GFQtEnvVersion() -> const char* { return QT_VERSION_STR; }

void GFExecuteCommandBatchSync(const QByteArray& module,
                               GFCommandExecuteContext** contexts,
                               int32_t contexts_size) {
  // Everything here is borrowed: the module built the array, the contexts and
  // their strings, and it releases them after this returns. Copy what is
  // needed and free nothing -- gf::sdk::RunCommand passes stack memory.
  QList<GpgFrontend::GpgCommandExecutor::ExecuteContext> core_contexts;
  if (contexts == nullptr || contexts_size <= 0) return;

  for (int32_t i = 0; i < contexts_size; ++i) {
    const auto* sdk_context = contexts[i];
    if (sdk_context == nullptr || sdk_context->cb == nullptr) continue;

    QStringList args;
    for (int32_t j = 0; sdk_context->argv != nullptr && j < sdk_context->argc;
         ++j) {
      if (sdk_context->argv[j] != nullptr) {
        args.append(GFStrView(sdk_context->argv[j]));
      }
    }

    core_contexts.append(
        {GFStrView(sdk_context->cmd), args,
         [module, data = sdk_context->data, cb = sdk_context->cb](
             int exit_code, const QByteArray& out, const QByteArray& err) {
           // The callback is module code, run on the process runner: entered
           // through the gates and attributed, like every other callback.
           // The bytes as the program wrote them: a detour through QString
           // turned every byte that is not UTF-8 into U+FFFD.
           gf_sdk_internal::EnterModule(module, [&]() {
             cb(data, exit_code, out.constData(), err.constData());
           });
         }});
  }

  GpgFrontend::GpgCommandExecutor::ExecuteConcurrentlySync(core_contexts);
}

namespace {

auto StrlenSafe(const char* str, size_t max_len) -> size_t {
  const char* end = static_cast<const char*>(memchr(str, '\0', max_len));
  if (end == nullptr) return max_len;
  return end - str;
}

/// One scan limit past the maximum, so a string that is exactly too long is
/// refused instead of silently truncated to the limit.
auto StrDupWith(const char* src, void* (*alloc)(uint32_t)) -> char* {
  if (src == nullptr) return nullptr;

  const auto limit = static_cast<size_t>(kGfStrlenMax);
  const auto len = StrlenSafe(src, limit + 1);
  if (len > limit) return nullptr;

  auto* dst = static_cast<char*>(alloc(static_cast<uint32_t>(len + 1)));
  if (dst == nullptr) return nullptr;
  memcpy(dst, src, len);
  dst[len] = '\0';
  return dst;
}

}  // namespace

auto GFModuleStrDup(const char* src) -> char* {
  return StrDupWith(src, &GFAllocateMemory);
}

auto GFModuleSecStrDup(const char* src) -> char* {
  return StrDupWith(src, &GFSecAllocateMemory);
}

auto GFAppActiveLocale() -> char* { return SdkStrDup(QLocale().name()); }

auto GFAppRegisterTranslatorReader(const char* id,
                                   GFTranslatorDataReader reader) -> int {
  return GpgFrontend::UI::UIModuleManager::GetInstance()
                 .RegisterTranslatorDataReader(GFStrView(id), reader)
             ? 0
             : -1;
}

auto GFProjectGitCommitHash() -> const char* {
  static const QByteArray kHash =
      GpgFrontend::GetProjectBuildGitCommitHash().toUtf8();
  return kHash.constData();
}

auto GFIsFlatpakENV() -> int { return GpgFrontend::IsFlatpakENV() ? 1 : 0; }

auto GFAppInstallKindImpl() -> const char* {
  static const QByteArray kKind = GpgFrontend::GetInstallKind().toUtf8();
  return kKind.constData();
}

auto GFAppIsNightlyIdentityImpl() -> int {
  return GpgFrontend::IsStableBuild() ? 0 : 1;
}

auto GFAppRestartImpl() -> int {
  // A deep restart: a new process on the same profile, after every question
  // a restart asks (a temporary profile, a package session) has its answer.
  // Inside an AppImage the new process is the .AppImage file itself, so an
  // image replaced on disk starts as the new version.
  //
  // Unsaved documents are asked about first, on the GUI thread, as the main
  // window asks before its own restart; a user who cancels keeps the session.
  QMetaObject::invokeMethod(QCoreApplication::instance(), [] {
    if (!GpgFrontend::UI::MaybeSaveOpenDocuments()) return;
    emit GpgFrontend::UI::UISignalStation::GetInstance()
        -> SignalRestartApplication(GpgFrontend::kDeepRestartCode);
  });
  return 0;
}

auto GFSecAllocateMemory(uint32_t size) -> void* {
  return GpgFrontend::SMASecMalloc(size);
}

auto GFSecReallocateMemory(void* ptr, uint32_t size) -> void* {
  return GpgFrontend::SMASecRealloc(ptr, size);
}

void GFSecFreeMemory(void* ptr) { GpgFrontend::SMASecFree(ptr); }

namespace {

/// Where a module's value lives. The module id comes from the caller's
/// context, never from the caller, so one module cannot name another's keys;
/// the store is part of the key, so the durable and secure stores cannot
/// read each other's entries.
///
/// The encoding is injective: the id is percent-encoded, so it holds no '/',
/// the store is a number, and the key is whatever follows the third '/'. No
/// choice of key can make one module's name spell another's.
auto ModuleCacheKey(const QString& module_id, int store, const QString& key)
    -> QString {
  return u"__module_v2/%1/%2/%3"_s
      .arg(QString::fromLatin1(QUrl::toPercentEncoding(module_id)))
      .arg(store)
      .arg(key);
}

/// The key 2.2 used, `__module_<id>_<store>_<key>`. It is ambiguous: ids and
/// keys may both contain '_' and digits, so module `a.b` with key `3_c` in
/// store 2 and module `a.b_2` with key `c` in store 3 wrote the same name.
auto V1ModuleCacheKey(const QString& module_id, int store, const QString& key)
    -> QString {
  return u"__module_%1_%2_%3"_s.arg(module_id).arg(store).arg(key);
}

/**
 * @brief Whether the 2.2 key of (@p module_id, any store, @p key) can only be
 *        read back as that one triple.
 *
 * Another split of the same name needs a run of digits between two '_' that
 * is not the store: in the id (`_<digits>_` or a trailing `_<digits>`), or in
 * the key (a leading `<digits>_` or an inner `_<digits>_`). Without one the
 * name has exactly one owner, and only then may it move to the new key; an
 * ambiguous name is left where it is rather than handed to the wrong module.
 */
auto V1KeyIsUnambiguous(const QString& module_id, const QString& key) -> bool {
  static const QRegularExpression kIdDigits(uR"(_[0-9]+(_|$))"_s);
  static const QRegularExpression kKeyDigits(uR"((^|_)[0-9]+_)"_s);
  return !kIdDigits.match(module_id).hasMatch() &&
         !kKeyDigits.match(key).hasMatch();
}

/**
 * @brief Where an earlier version kept a module's value under a name that
 *        recorded no owner; empty for anything else.
 *
 * A fixed list, never a rule: the old unscoped `__module_<key>` name could be
 * claimed by any module that asked for the right key -- including a key that
 * spelled another module's scoped name -- so only the entries named here,
 * each for the one module and store it belonged to, are ever read. Read once,
 * on the module's first miss, and moved to the module's scoped key. Remove an
 * entry once no supported version can still hold the old key.
 *
 * The unscoped names of 2.1 are not listed: they held only the update check's
 * state, under keys the module no longer reads.
 */
auto LegacyHostSecretKey(const QString& module_id, int store,
                         const QString& key) -> QString {
  static const QMap<QString, QString> kKeys = {
      // The instant-messaging book phrase the Host itself kept, before the
      // feature became a module; its value format is unchanged.
      {u"com.bktus.gpgfrontend.module.im/%1/book_phrase"_s.arg(
           GF_STORE_SECURE_DURABLE),
       u"im/password_book_phrase"_s},
  };
  return kKeys.value(u"%1/%2/%3"_s.arg(module_id).arg(store).arg(key));
}

/**
 * @brief The book phrase an even older Host left in the plaintext settings
 *        file, in the secure cache's value format; empty when there is none.
 *        Removed from the settings file as it is read.
 */
auto TakeLegacyPlaintextSecret(const QString& host_key) -> GpgFrontend::GFBuffer {
  auto settings = GpgFrontend::GetSettings();
  if (!settings.contains(host_key)) return {};
  auto stored = settings.value(host_key).toString();
  settings.remove(host_key);
  settings.sync();

  // Straight into secure memory; the plain copies on the way are wiped.
  auto phrase = stored.trimmed();
  auto utf8 = phrase.toUtf8();
  GpgFrontend::WipeString(phrase);
  GpgFrontend::WipeString(stored);
  if (utf8.isEmpty()) return {};
  GpgFrontend::GFBuffer blob(static_cast<size_t>(utf8.size()) + 1);
  blob.Data()[0] = '\x01';  // the phrase value's version prefix
  std::memcpy(blob.Data() + 1, utf8.constData(),
              static_cast<size_t>(utf8.size()));
  GpgFrontend::WipeByteArray(utf8);
  return blob;
}

auto IsDurable(int store) -> bool {
  return store == GF_STORE_DURABLE || store == GF_STORE_SECURE_DURABLE;
}

}  // namespace

auto GFModuleCacheGet(const QString& module_id, int store, const QString& key,
                      GpgFrontend::GFBuffer* out) -> bool {
  if (module_id.isEmpty() || key.isEmpty() || out == nullptr) return false;
  auto& cache = GpgFrontend::CacheManager::GetInstance();
  const auto scoped = ModuleCacheKey(module_id, store, key);

  if (store == GF_STORE_SESSION) {
    *out = cache.LoadSecCache(scoped);
    return !out->Empty();
  }
  if (!IsDurable(store)) return false;

  *out = cache.LoadSecDurableCache(scoped);
  if (!out->Empty()) return true;

  // The same value under the ambiguous 2.2 name, when that name has only
  // this owner.
  if (V1KeyIsUnambiguous(module_id, key)) {
    const auto v1 = V1ModuleCacheKey(module_id, store, key);
    auto value = cache.LoadSecDurableCache(v1);
    if (!value.Empty()) {
      cache.SaveSecDurableCache(scoped, value, true);
      cache.ResetDurableCache(v1);
      *out = value;
      return true;
    }
  }

  // A secret the Host kept for this feature before it became a module.
  if (const auto host_key = LegacyHostSecretKey(module_id, store, key);
      !host_key.isEmpty()) {
    auto value = cache.LoadSecDurableCache(host_key);
    if (value.Empty()) value = TakeLegacyPlaintextSecret(host_key);
    if (!value.Empty()) {
      cache.SaveSecDurableCache(scoped, value, true);
      cache.ResetDurableCache(host_key);
      *out = value;
      return true;
    }
  }

  return false;
}

auto GFModuleCacheSet(const QString& module_id, int store, const QString& key,
                      const GpgFrontend::GFBuffer& value, int64_t ttl_seconds)
    -> bool {
  if (module_id.isEmpty() || key.isEmpty()) return false;

  // An empty value is not stored: the durable cache never writes one to disk,
  // so storing it would be undone on the next start. Treat it as a removal.
  if (value.Empty()) return GFModuleCacheRemove(module_id, store, key);

  auto& cache = GpgFrontend::CacheManager::GetInstance();
  const auto scoped = ModuleCacheKey(module_id, store, key);
  switch (store) {
    case GF_STORE_SESSION:
      cache.SaveSecCache(scoped, value, ttl_seconds > 0 ? ttl_seconds : -1);
      return true;
    case GF_STORE_DURABLE:
      cache.SaveSecDurableCache(scoped, value, false);
      return true;
    case GF_STORE_SECURE_DURABLE:
      // flush=true: a credential the user just typed has to survive a crash
      // that happens before the periodic flush would have run.
      cache.SaveSecDurableCache(scoped, value, true);
      return true;
    default:
      return false;
  }
}

auto GFModuleCacheRemove(const QString& module_id, int store,
                         const QString& key) -> bool {
  if (module_id.isEmpty() || key.isEmpty()) return false;
  auto& cache = GpgFrontend::CacheManager::GetInstance();
  const auto scoped = ModuleCacheKey(module_id, store, key);

  if (store == GF_STORE_SESSION) {
    cache.ResetCache(scoped);
    return true;
  }
  if (!IsDurable(store)) return false;

  cache.ResetDurableCache(scoped);
  // A value that was never migrated must not come back on the next read. Only
  // the names a read would have migrated: an ambiguous 2.2 name may be
  // another module's.
  if (V1KeyIsUnambiguous(module_id, key)) {
    const auto v1 = V1ModuleCacheKey(module_id, store, key);
    if (!cache.LoadSecDurableCache(v1).Empty()) cache.ResetDurableCache(v1);
  }
  if (const auto host_key = LegacyHostSecretKey(module_id, store, key);
      !host_key.isEmpty() && !cache.LoadSecDurableCache(host_key).Empty()) {
    cache.ResetDurableCache(host_key);
  }
  return true;
}

auto GFAppKeyProtectionLevel() -> int {
  // The live value is published on the application object rather than read back
  // from the key manager: the manager answers about a key it is holding, and
  // this has to be answerable at any time, including before one is loaded.
  if (qApp == nullptr) return -1;

  const auto property = qApp->property(GpgFrontend::kAppPropAppKeyProtection);
  if (!property.isValid()) return -1;

  switch (GpgFrontend::AppKeyProtectionFromString(property.toString())) {
    case GpgFrontend::AppKeyProtection::kNONE:
      return 0;
    case GpgFrontend::AppKeyProtection::kKEYCHAIN:
      return 1;
    case GpgFrontend::AppKeyProtection::kPIN:
      return 2;
  }
  return -1;
}

}  // namespace gf_host