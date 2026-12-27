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

#include "GpgUtils.h"

#include <algorithm>
#include <mutex>
#include <optional>

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/gpg/GpgErrorCodes.h"
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgErrorMap.h"
#endif
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyDatabaseRuntime.h"
#include "core/function/openpgp/SmartCardEngine.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGenerateInfo.h"
#include "core/model/GpgKeyGroup.h"
#include "core/model/GpgSubKey.h"
#include "core/model/KeyDatabaseInfo.h"
#include "core/model/SettingsObject.h"
#include "core/module/ModuleManager.h"
#include "core/profile/ProfileAreaTraits.h"
#include "core/profile/ProfileSession.h"
#include "core/struct/settings_object/KeyDatabaseListSO.h"
#include "core/utils/BuildInfoUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/FilesystemUtils.h"
#include "plat/common/PlatformEnv.h"
#include "plat/common/PlatformFs.h"

namespace GpgFrontend {

inline auto Trim(QString& s) -> QString { return s.trimmed(); }

auto GnuPGErrorValueOf(const GFError& err) -> std::uint32_t {
#if GF_ENGINE_GNUPG
  return ToGpgError(err);
#else
  return GnuPGCodeOf(err.code);
#endif
}

namespace {

/// What a smart card error of ours means. In every build: GnuPG's texts for
/// the same numbers speak of its own daemon.
auto DescribeCardErrorCode(GFErrorCode code) -> QString {
  switch (code) {
    case GFErrorCode::kNO_CARD:
      return QCoreApplication::tr("No smart card found");
    case GFErrorCode::kCARD_REMOVED:
      return QCoreApplication::tr("The smart card was removed");
    case GFErrorCode::kWRONG_CARD:
      return QCoreApplication::tr("This smart card does not hold the key");
    case GFErrorCode::kCARD_BUSY:
      return QCoreApplication::tr("The smart card is used by another program");
    case GFErrorCode::kCARD_WRONG_PIN:
      return QCoreApplication::tr("Wrong smart card PIN");
    case GFErrorCode::kCARD_PIN_BLOCKED:
      return QCoreApplication::tr("The PIN of the smart card is blocked");
    case GFErrorCode::kCARD_DISABLED:
      return QCoreApplication::tr("Smart cards are used by the other engine");
    default:
      return QCoreApplication::tr("The smart card reported an error");
  }
}

}  // namespace

#if GF_ENGINE_GNUPG
auto DescribeGFError(const GFError& err) -> GpgErrorDesc {
  // GnuPG says so itself of its own card daemon; only a refusal of ours, as
  // the user gave the cards to the other engine, is in our words.
  if (err.origin == GFErrorOrigin::kGNUPG &&
      err.code == GFErrorCode::kCARD_DISABLED &&
      SmartCardEngine() != OpenPGPEngine::kGNUPG) {
    return {QStringLiteral("GpgFrontend"), DescribeCardErrorCode(err.code)};
  }
  if (IsCardError(err.code) && err.origin != GFErrorOrigin::kGNUPG) {
    return {QStringLiteral("rPGP"), DescribeCardErrorCode(err.code)};
  }
  return DescribeGpgErrCode(ToGpgError(err));
}
#else
namespace {

/// What a code means, in GpgFrontend's own words, for a build without
/// GnuPG's error texts.
auto DescribeGFErrorCode(GFErrorCode code) -> QString {
  switch (code) {
    case GFErrorCode::kOK:
      return QCoreApplication::tr("Success");
    case GFErrorCode::kCANCELED:
      return QCoreApplication::tr("Canceled");
    case GFErrorCode::kABORTED:
      return QCoreApplication::tr("Aborted");
    case GFErrorCode::kGENERAL:
      return QCoreApplication::tr("General error");
    case GFErrorCode::kNOT_SUPPORTED:
      return QCoreApplication::tr("Not supported");
    case GFErrorCode::kUNSUPPORTED_OPERATION:
      return QCoreApplication::tr("Unsupported operation");
    case GFErrorCode::kINVALID_ARGUMENT:
      return QCoreApplication::tr("Invalid argument");
    case GFErrorCode::kINVALID_VALUE:
      return QCoreApplication::tr("Invalid value");
    case GFErrorCode::kINVALID_DATA:
      return QCoreApplication::tr("Invalid data");
    case GFErrorCode::kBAD_DATA:
      return QCoreApplication::tr("Bad data");
    case GFErrorCode::kNO_DATA:
      return QCoreApplication::tr("No data");
    case GFErrorCode::kBAD_ARMOR:
      return QCoreApplication::tr("Bad ASCII armor");
    case GFErrorCode::kNO_PUBLIC_KEY:
      return QCoreApplication::tr("Public key not found");
    case GFErrorCode::kNO_SECRET_KEY:
      return QCoreApplication::tr("Secret key not found");
    case GFErrorCode::kNO_KEY:
      return QCoreApplication::tr("Key not found");
    case GFErrorCode::kKEY_EXPIRED:
      return QCoreApplication::tr("Key expired");
    case GFErrorCode::kKEY_REVOKED:
      return QCoreApplication::tr("Key revoked");
    case GFErrorCode::kUNUSABLE_PUBLIC_KEY:
      return QCoreApplication::tr("Public key cannot be used");
    case GFErrorCode::kUNUSABLE_SECRET_KEY:
      return QCoreApplication::tr("Secret key cannot be used");
    case GFErrorCode::kWRONG_KEY_USAGE:
      return QCoreApplication::tr("Key cannot be used for this");
    case GFErrorCode::kUNSUPPORTED_ALGORITHM:
      return QCoreApplication::tr("Unsupported algorithm");
    case GFErrorCode::kNO_PASSPHRASE:
      return QCoreApplication::tr("No passphrase given");
    case GFErrorCode::kBAD_PASSPHRASE:
      return QCoreApplication::tr("Wrong passphrase");
    case GFErrorCode::kINVALID_PASSPHRASE:
      return QCoreApplication::tr("Passphrase not acceptable");
    case GFErrorCode::kDECRYPT_FAILED:
      return QCoreApplication::tr("Decryption failed");
    case GFErrorCode::kBAD_SIGNATURE:
      return QCoreApplication::tr("Bad signature");
    case GFErrorCode::kSIGNATURE_EXPIRED:
      return QCoreApplication::tr("Signature expired");
    case GFErrorCode::kNOT_FOUND:
      return QCoreApplication::tr("Not found");
    case GFErrorCode::kNOT_OPERATIONAL:
      return QCoreApplication::tr("Not ready");
    case GFErrorCode::kTIMEOUT:
      return QCoreApplication::tr("Timed out");
    case GFErrorCode::kIO:
      return QCoreApplication::tr("Input or output error");
    case GFErrorCode::kINTERNAL:
      return QCoreApplication::tr("Internal error");
    case GFErrorCode::kNO_CARD:
    case GFErrorCode::kCARD_REMOVED:
    case GFErrorCode::kWRONG_CARD:
    case GFErrorCode::kCARD_BUSY:
    case GFErrorCode::kCARD_WRONG_PIN:
    case GFErrorCode::kCARD_PIN_BLOCKED:
    case GFErrorCode::kCARD_FAILED:
    case GFErrorCode::kCARD_DISABLED:
      return DescribeCardErrorCode(code);
    case GFErrorCode::kBUG:
      return QCoreApplication::tr("Unexpected engine failure");
  }
  return QCoreApplication::tr("General error");
}

}  // namespace

auto DescribeGFError(const GFError& err) -> GpgErrorDesc {
  const auto source = err.origin == GFErrorOrigin::kRPGP
                          ? QStringLiteral("rPGP")
                          : QStringLiteral("GpgFrontend");
  return {source, DescribeGFErrorCode(err.code)};
}
#endif

auto GF_CORE_EXPORT BuildGpgKeyDatabaseInfos(
    const QList<KeyDatabaseInfo>& reported) -> QList<KeyDatabaseInfo> {
  QList<KeyDatabaseInfo> infos;
  QSet<int> seen_channels;

  for (const auto& info : reported) {
    // An entry that names no channel names no context either. Keeping it would
    // put a KeyDatabaseInfo carrying channel -1 in a list every caller walks
    // asking OpenPGPContext::GetInstance() about, which lazily creates a
    // placeholder context for a channel that has none.
    if (info.channel < 0) {
      LOG_W() << "context reports no channel, skip. database name:"
              << info.name;
      continue;
    }

    // A channel is one context. Two entries claiming the same one is a
    // contradiction the list cannot express, so the first one wins rather than
    // the last silently replacing it.
    if (seen_channels.contains(info.channel)) {
      LOG_W() << "context reports an already claimed channel, skip:"
              << info.channel << "database name:" << info.name;
      continue;
    }

    seen_channels.insert(info.channel);
    infos.append(info);
  }

  std::sort(infos.begin(), infos.end(),
            [](const KeyDatabaseInfo& a, const KeyDatabaseInfo& b) -> bool {
              if (a.order != b.order) return a.order < b.order;
              return a.channel < b.channel;
            });

  return infos;
}

auto GF_CORE_EXPORT GetGpgKeyDatabaseInfos() -> QList<KeyDatabaseInfo> {
  // Asked of the channel handle registry, which knows which Runtime is current:
  // after a reload the previous one's databases are retired, and listing them
  // would hand out channels that refuse every operation. Only databases that
  // actually opened are listed, as the published register table entries only
  // ever were.
  QList<KeyDatabaseInfo> reported;
  for (const auto& handle : ListRuntimeChannels()) {
    if (handle.state != ChannelHandleState::kAVAILABLE) continue;

    KeyDatabaseInfo info;
    info.channel = handle.handle;
    info.id = handle.database_id;
    info.name = handle.name;
    info.path = handle.path;
    info.backend_type = handle.backend_type;
    info.order = handle.order;
    info.valid = true;
    reported.append(info);
  }

  // Ordered as the user ordered the list (by channel within a place) and
  // holding one entry per live context, rather than indexed by channel: a list
  // indexed by channel has a slot for every channel no context reported, and
  // those slots are key databases that do not exist.
  return BuildGpgKeyDatabaseInfos(reported);
}

namespace {

// Set of backend types whose engine is actually available in this build. The
// macOS app sandbox ships the rpgp-only "lite" variant, while Flathub carries
// both gnupg and rpgp.
auto SupportedKeyDatabaseBackends() -> QSet<QString> {
  QSet<QString> backends;
  if (GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG))
    backends.insert("gnupg");
  if (GetGSS().IsEngineSupported(OpenPGPEngine::kRPGP)) backends.insert("rpgp");
  return backends;
}

}  // namespace

auto DefaultKeyDatabaseCandidate() -> KeyDatabaseItemSO {
  KeyDatabaseItemSO key_db;
  key_db.channel = 0;
  key_db.name = QLatin1StringView(kDefaultKeyDatabaseName);
  key_db.kind = KeyDatabaseKind::kDEFAULT;
  key_db.backend_type = GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG)
                            ? QString("gnupg")
                            : QString("rpgp");

  auto home_path = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gpgme.ctx.default_database_path", QString{});

  // Left empty rather than invented. This answers a question a caller is
  // allowed to hear "no" to -- the dialog offering to add the DEFAULT database
  // has to be able to say the engine does not name one -- which is the
  // difference between this and MakeDefaultKeyDatabaseItem() below.
  if (home_path.isEmpty()) return key_db;

  // A self-contained profile records its keyring as profile-relative, so the
  // whole profile can be moved, copied or packaged without the path going
  // stale.
  if (GetGSS().IsSelfContainedProfile()) {
    home_path =
        ToProfileRelativeKeyDatabasePath(home_path, GetGSS().GetAppDataPath());
  }

  key_db.path = home_path;
  return key_db;
}

// Sort entries by channel, then resolve duplicate channels by incrementing so
// every key database ends up with a unique, ascending channel.
void GF_CORE_EXPORT
NormalizeKeyDatabaseChannels(QList<KeyDatabaseItemSO>& key_dbs) {
  // Stable, because two entries may legitimately arrive holding the same
  // channel -- a list that has never been normalised, or one just given a
  // DEFAULT at channel 0 -- and an unstable sort would decide between them
  // differently from one run to the next. Which database is channel 0 would
  // then not be a fact about the profile at all.
  std::stable_sort(key_dbs.begin(), key_dbs.end(),
                   [](const auto& a, const auto& b) -> bool {
                     return a.channel < b.channel;
                   });

  for (auto it = key_dbs.begin(); it != key_dbs.end(); ++it) {
    auto next_it = std::next(it);
    while (next_it != key_dbs.end() && next_it->channel == it->channel) {
      next_it->channel = it->channel + 1;
      ++next_it;
    }
  }
}

namespace {

std::mutex g_pending_moves_lock;
QList<KeyDatabaseMove> g_pending_moves;

}  // namespace

void NotePendingKeyDatabaseMoves(const QList<KeyDatabaseMove>& moves) {
  std::lock_guard<std::mutex> lock(g_pending_moves_lock);
  for (const auto& move : moves) {
    auto it = std::find_if(g_pending_moves.begin(), g_pending_moves.end(),
                           [&](const KeyDatabaseMove& m) -> bool {
                             return m.database_id == move.database_id;
                           });
    if (it != g_pending_moves.end()) {
      *it = move;
    } else {
      g_pending_moves.append(move);
    }
  }
}

void ForgetPendingKeyDatabaseMove(const QString& database_id) {
  std::lock_guard<std::mutex> lock(g_pending_moves_lock);
  g_pending_moves.erase(
      std::remove_if(g_pending_moves.begin(), g_pending_moves.end(),
                     [&](const KeyDatabaseMove& m) -> bool {
                       return m.database_id == database_id;
                     }),
      g_pending_moves.end());
}

auto PendingKeyDatabaseMoves() -> QList<KeyDatabaseMove> {
  std::lock_guard<std::mutex> lock(g_pending_moves_lock);
  return g_pending_moves;
}

auto ApplyPendingMovesToScan(QList<KeyDatabaseItemSO> discovered,
                             const QList<KeyDatabaseMove>& moves)
    -> QList<KeyDatabaseItemSO> {
  for (auto& key_db : discovered) {
    const auto location = QDir::cleanPath(key_db.path);
    for (const auto& move : moves) {
      if (QDir::cleanPath(move.from) != location) continue;
      key_db.name = QFileInfo(move.to).fileName();
      key_db.path = QDir::cleanPath(move.to);
      break;
    }
  }
  return discovered;
}

namespace {

/// Where the built-in database goes when the engine names no home: what
/// MakeDefaultKeyDatabaseItem() stores, without what else it does.
auto FallbackBuiltInKeyDatabasePath() -> QString {
  auto home_path = GetGSS().GetAppDataPath() + "/rpgp_db";
  if (GetGSS().IsSelfContainedProfile()) {
    home_path =
        ToProfileRelativeKeyDatabasePath(home_path, GetGSS().GetAppDataPath());
  }
  return home_path;
}

// Build the channel-0 "DEFAULT" key database entry. Its path is derived from
// the gpgme context (or an app-data fallback), never from a fixed user dir.
//
// Unlike DefaultKeyDatabaseCandidate(), this one must always answer: it is what
// a profile falls back to when nothing else is usable, and returning nothing
// there means refusing to start.
auto MakeDefaultKeyDatabaseItem() -> KeyDatabaseItemSO {
  auto key_db = DefaultKeyDatabaseCandidate();
  if (!key_db.path.isEmpty()) return key_db;

  LOG_E() << "failed to get default key database path from gpgme context, "
             "fallback to default app data path";

  // since we cannot get default key database path from gpgme context, it's
  // likely that gpgme is not working properly, we should fallback to rpgp --
  // but only if this build actually has it. Claiming support unconditionally
  // would hand out an engine that does not exist.
  if (HasRustSupport()) {
    GetGSS().AddSupportedEngine(OpenPGPEngine::kRPGP);
  } else {
    LOG_E() << "gpgme is not usable and this build has no rPGP support";
  }

  // Re-picked after the fallback: registering rPGP above can change which
  // engines this build reports as supported.
  key_db.backend_type = GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG)
                            ? QString("gnupg")
                            : QString("rpgp");

  // this should not happen, but just in case, fallback to app data path
  key_db.path = FallbackBuiltInKeyDatabasePath();
  return key_db;
}

}  // namespace

auto BuiltInKeyDatabaseStoredPath() -> QString {
  const auto candidate = DefaultKeyDatabaseCandidate();
  return candidate.path.isEmpty() ? FallbackBuiltInKeyDatabasePath()
                                  : candidate.path;
}

// Reconcile the sandbox key database list against the filesystem scan. The
// stored list says which user databases exist; the scan (`discovered`) says
// where their folders are now, matched by name, and drops an entry whose
// folder is gone. A scanned folder no stored entry names is left unregistered:
// it is in the Recycle Bin. The channel-0 `default_db` is always kept and never
// sourced from the scan. Any backend type not present in `supported_backends`
// is dropped in favour of a supported default (gnupg when available, else
// rpgp) - this is what keeps the rpgp-only macOS lite build from honouring a
// stale "gnupg" type carried over in settings.
auto GF_CORE_EXPORT ReconcileSandboxKeyDatabaseList(
    KeyDatabaseItemSO default_db, QList<KeyDatabaseItemSO> discovered,
    const QList<KeyDatabaseItemSO>& stored,
    const QSet<QString>& supported_backends) -> QList<KeyDatabaseItemSO> {
  const auto pick_default_backend = [&]() -> QString {
    return supported_backends.contains("gnupg") ? "gnupg" : "rpgp";
  };
  const auto is_supported = [&](const QString& type) -> bool {
    return supported_backends.contains(type.toLower().trimmed());
  };

  // index stored entries by name to recover metadata for discovered databases
  QMap<QString, KeyDatabaseItemSO> stored_by_name;
  for (const auto& db : stored) {
    if (!db.name.isEmpty()) stored_by_name.insert(db.name, db);
  }

  QList<KeyDatabaseItemSO> key_dbs;

  // channel-0 DEFAULT database keeps its derived path; recover/validate backend
  if (const auto it = stored_by_name.constFind(default_db.name);
      it != stored_by_name.constEnd() && is_supported(it->backend_type)) {
    default_db.backend_type = it->backend_type;
  }
  if (!is_supported(default_db.backend_type)) {
    default_db.backend_type = pick_default_backend();
  }
  default_db.channel = 0;
  default_db.kind = KeyDatabaseKind::kDEFAULT;
  key_dbs.append(default_db);

  for (auto& key_db : discovered) {
    if (key_db.name.isEmpty()) continue;
    // Never let a scanned dir shadow the channel-0 DEFAULT database. Compared
    // by the reserved-name rule rather than by string equality, because the
    // directory this came from is on a filesystem where "Default" and "DEFAULT"
    // are the same folder.
    if (IsReservedKeyDatabaseName(key_db.name)) continue;

    // A folder no stored entry names is not a database of this profile: it
    // is one the user removed, or one left over from before, and it waits in
    // the Recycle Bin. Registering it here is what used to bring a removed
    // database back at every start.
    const auto it = stored_by_name.constFind(key_db.name);
    if (it == stored_by_name.constEnd()) {
      LOG_I() << "managed key database folder is not in the stored list, "
                 "leaving it unregistered:"
              << key_db.path;
      continue;
    }

    key_db.backend_type = is_supported(it->backend_type)
                              ? it->backend_type
                              : pick_default_backend();
    key_db.channel = it->channel;
    // Recovered by name like the rest. The settings dialog writes a renamed
    // database's new name together with its id, so a rename keeps it.
    key_db.id = it->id;
    key_dbs.append(key_db);
  }

  NormalizeKeyDatabaseChannels(key_dbs);
  return AssignKeyDatabaseIds(key_dbs);
}

// macOS app sandbox: user key databases live under a fixed directory
// (<app-data>/dbs/<name>). The absolute container path can drift from what was
// persisted, so the filesystem - not the stored settings paths - is the source
// of truth for which databases actually exist. We scan that fixed directory and
// only recover metadata (backend type, channel/order) from settings by name.
//
// NOTE: this is intentionally gated on the macOS-only app sandbox, not the
// broader IsRunningInSandBox(): the Flatpak data dir is a stable bind-mount, so
// stored paths stay valid there and a rescan would be both unnecessary and
// wrong (Flatpak databases are not constrained to the dbs/ layout).
auto ReanchorKeyDatabasePath(const QString& stored_path,
                             const QString& profile_root) -> QString {
  if (profile_root.isEmpty() || stored_path.isEmpty()) return stored_path;
  if (IsProfileRelativeKeyDatabasePath(stored_path)) return stored_path;

  // Inside this profile already, just spelled the long way. Tokenising it is
  // the hygiene an export used to do to the live list behind the user's back.
  const auto relative =
      ToProfileRelativeKeyDatabasePath(stored_path, profile_root);
  if (IsProfileRelativeKeyDatabasePath(relative)) return relative;

  if (QFileInfo(stored_path).isDir()) return stored_path;

  const auto tail = ForeignKeyDatabasePathTail(stored_path);
  if (tail.isEmpty()) return stored_path;

  const auto candidate = QDir::cleanPath(profile_root + "/" + tail);
  if (!QFileInfo(candidate).isDir()) return stored_path;

  LOG_I() << "re-anchoring a key database path written elsewhere:"
          << stored_path << "->" << candidate;
  return QString::fromLatin1(kProfilePathToken) + "/" + tail;
}

auto LoadKeyDatabaseList() -> QList<KeyDatabaseItemSO> {
  return KeyDatabaseListSO(SettingsObject(kKeyDatabaseListObject))
      .key_databases;
}

auto ReconcileKeyDatabaseList(const QList<KeyDatabaseItemSO>& stored,
                              const KeyDatabaseItemSO& local_default,
                              const KeyDatabaseItemSO& fallback,
                              const QString& profile_root,
                              const QString& app_data_path)
    -> QList<KeyDatabaseItemSO> {
  // Two things answering to one identity is not a state anything below can make
  // sense of, and a stored list is not only ever written by the dialog: it can
  // arrive in a package, be hand-edited, or come from a build older than the
  // rule.
  auto key_dbs = DropDuplicateDefaultKeyDatabases(stored);

  // And the one that remains names this computer's keyring, whatever the
  // settings say it named. That entry is derived rather than stored, so a
  // stored path for it only ever records where it was on whichever machine last
  // wrote the settings -- which, for a profile opened from a package, is
  // somewhere else entirely.
  key_dbs = AdoptLocalDefaultKeyDatabase(
      key_dbs, local_default.path, local_default.backend_type, profile_root);

  // What each database is, settled once here so nothing below has to guess it
  // from a path. An entry from a build before the field existed gets its kind
  // derived the way those builds inferred it.
  key_dbs = ResolveKeyDatabaseKinds(key_dbs, app_data_path);

  QList<KeyDatabaseItemSO> kept;
  for (auto key_db : key_dbs) {
    if (key_db.path.isEmpty() || key_db.name.isEmpty()) {
      LOG_W() << "invalid key db info, skip, name:" << key_db.name
              << "key db path:" << key_db.path;
      continue;
    }

    key_db.path = ReanchorKeyDatabasePath(key_db.path, profile_root);
    kept.push_back(key_db);
  }

  // Never hand back nothing. A profile with no usable database cannot open a
  // key list at all, and the honest recovery is this computer's own keyring
  // rather than a refusal to start.
  if (kept.empty()) kept.append(fallback);

  NormalizeKeyDatabaseChannels(kept);
  return AssignKeyDatabaseIds(kept);
}

void PersistKeyDatabaseList(const QList<KeyDatabaseItemSO>& key_dbs) {
  auto so = SettingsObject(kKeyDatabaseListObject);

  // Read first so the user's choice of default survives a rewrite that is only
  // about the list itself.
  auto list = KeyDatabaseListSO(so);
  list.key_databases = key_dbs;
  so.Store(list.ToJson());
}

namespace {

/// One reconciled write at a time, checked against the store inside it.
std::mutex g_key_db_list_persist_lock;

auto SameKeyDatabaseList(const QList<KeyDatabaseItemSO>& a,
                         const QList<KeyDatabaseItemSO>& b) -> bool {
  if (a.size() != b.size()) return false;
  for (qsizetype i = 0; i < a.size(); ++i) {
    if (a[i].ToJson() != b[i].ToJson()) return false;
  }
  return true;
}

}  // namespace

auto LockKeyDatabaseListWrites() -> std::unique_lock<std::mutex> {
  return std::unique_lock<std::mutex>(g_key_db_list_persist_lock);
}

void PersistReconciledKeyDatabaseList(
    const QList<KeyDatabaseItemSO>& loaded,
    const QList<KeyDatabaseItemSO>& reconciled) {
  // Nothing to record: reading the list is not a reason to write it.
  if (SameKeyDatabaseList(loaded, reconciled)) return;

  // This runs on whichever thread reads the list -- a key database apply on a
  // worker among them -- while the settings dialog writes it on the GUI
  // thread. Written over a list someone changed since it was loaded, the
  // reconciled one would undo that change; that change wins instead, and the
  // next read reconciles it.
  const auto lock = LockKeyDatabaseListWrites();
  if (!SameKeyDatabaseList(LoadKeyDatabaseList(), loaded)) {
    LOG_I() << "the key database list changed while it was reconciled; "
               "keeping the newer one";
    return;
  }
  PersistKeyDatabaseList(reconciled);
}

auto ResolveDefaultKeyDatabaseId(const QString& chosen,
                                 const QList<KeyDatabaseItemSO>& key_dbs)
    -> QString {
  if (key_dbs.isEmpty()) return {};

  if (!chosen.isEmpty()) {
    for (const auto& item : key_dbs) {
      if (item.id == chosen) return chosen;
    }
  }

  for (const auto& item : key_dbs) {
    if (item.kind == KeyDatabaseKind::kDEFAULT) return item.id;
  }
  return key_dbs.front().id;
}

auto GetDefaultKeyDatabaseId() -> QString {
  const auto chosen = KeyDatabaseListSO(SettingsObject(kKeyDatabaseListObject))
                          .default_database_id;
  return ResolveDefaultKeyDatabaseId(chosen, GetKeyDatabasesBySettings());
}

auto GetKeyDatabasesBySettings() -> QList<KeyDatabaseItemSO> {
  const auto stored = LoadKeyDatabaseList();

  // In the macOS app sandbox the stored settings paths may not match the
  // databases that actually exist under the fixed dbs/ path, so which list is
  // authoritative differs -- but the shape does not: load, reconcile against
  // this computer, persist what came back.
  const auto reconciled =
      IsRunningInAppSandbox()
          // A folder still waiting to be moved is read under the name it
          // moves to: the stored list already has it so, and reading it under
          // its old one would drop that entry and give the folder a new id.
          ? ReconcileSandboxKeyDatabaseList(
                MakeDefaultKeyDatabaseItem(),
                ApplyPendingMovesToScan(
                    ScanManagedKeyDatabaseDir(GetGSS().GetAppDataPath()),
                    PendingKeyDatabaseMoves()),
                stored, SupportedKeyDatabaseBackends())
          : ReconcileKeyDatabaseList(stored, DefaultKeyDatabaseCandidate(),
                                     MakeDefaultKeyDatabaseItem(),
                                     ProfileSession::Instance().Root(),
                                     GetGSS().GetAppDataPath());

  PersistReconciledKeyDatabaseList(stored, reconciled);

  for (const auto& key_db : reconciled) {
    LOG_I() << "got key database from settings:" << key_db.name
            << ", path:" << key_db.path;
  }

  return reconciled;
}

auto VerifyKeyDatabasePath(const QFileInfo& key_database_fs_path) -> bool {
  return key_database_fs_path.isAbsolute() && key_database_fs_path.exists() &&
         key_database_fs_path.isDir();
}

auto SearchKeyDatabasePath(const QStringList& candidate_paths) -> QString {
  for (const auto& path : candidate_paths) {
    if (VerifyKeyDatabasePath(QFileInfo(path))) {
      // return a unify path
      return QFileInfo(path).absoluteFilePath();
    }
  }
  return {};
}

auto DecideKeyDatabasePathAction(bool exists_as_dir, bool exists_as_file,
                                 bool parent_exists, bool inside_app_data)
    -> KeyDatabasePathAction {
  if (exists_as_dir) return KeyDatabasePathAction::kUSE_AS_IS;

  // Something is there and it is not a directory. Never touch it.
  if (exists_as_file) return KeyDatabasePathAction::kREJECT;

  if (parent_exists) return KeyDatabasePathAction::kCREATE_LEAF;

  return inside_app_data ? KeyDatabasePathAction::kCREATE_FULL
                         : KeyDatabasePathAction::kREJECT;
}

auto IsProfileRelativeKeyDatabasePath(const QString& stored_path) -> bool {
  return stored_path == QLatin1StringView(kProfilePathToken) ||
         stored_path.startsWith(QLatin1StringView(kProfilePathToken) + '/');
}

auto ToProfileRelativeKeyDatabasePath(const QString& absolute_path,
                                      const QString& profile_root) -> QString {
  const auto root = QDir::cleanPath(profile_root);
  const auto target = QDir::cleanPath(absolute_path);

  if (target == root) return QString::fromLatin1(kProfilePathToken);
  if (!target.startsWith(root + "/")) return absolute_path;

  return QString::fromLatin1(kProfilePathToken) + "/" +
         target.mid(root.size() + 1);
}

auto FromProfileRelativeKeyDatabasePath(const QString& stored_path,
                                        const QString& profile_root)
    -> QString {
  if (stored_path == QLatin1StringView(kProfilePathToken)) {
    return QDir::cleanPath(profile_root);
  }
  if (!stored_path.startsWith(QLatin1StringView(kProfilePathToken) + "/")) {
    return stored_path;
  }

  const auto root = QDir::cleanPath(profile_root);
  const auto suffix = stored_path.mid(qstrlen(kProfilePathToken) + 1);
  const auto resolved = QDir::cleanPath(root + "/" + suffix);

  // A stored value is not necessarily one we wrote: a package can carry
  // "@profile/../../elsewhere", and resolving it would put a key database
  // outside the profile that is supposed to contain it.
  if (resolved != root && !resolved.startsWith(root + "/")) {
    LOG_W() << "refusing profile-relative path that escapes the profile:"
            << stored_path;
    return {};
  }
  return resolved;
}

auto ForeignKeyDatabasePathTail(const QString& stored_path) -> QString {
  if (stored_path.isEmpty()) return {};
  if (IsProfileRelativeKeyDatabasePath(stored_path)) return {};

  // Both separators, because a Windows path is not absolute to a POSIX build
  // and QDir::cleanPath() therefore leaves its backslashes alone.
  static const QRegularExpression kSeparator(R"([/\\])");
  const auto components = stored_path.split(kSeparator, Qt::SkipEmptyParts);
  if (components.contains("..")) return {};

  const auto managed = ManagedKeyDatabaseDirs();

  // The last match, not the first: a profile lives under a folder that may
  // itself be called anything, and only the innermost one can be the key
  // database directory the profile actually owns.
  //
  // The final component counts too. "db" and "rpgp_db" are key databases in
  // their own right -- the DEFAULT one is exactly that -- and only "dbs" is a
  // container that needs a name after it. Not special-cased, because the
  // caller will not act on a tail the local profile does not actually have.
  for (int i = components.size() - 1; i >= 0; --i) {
    if (!managed.contains(components.at(i))) continue;
    return components.mid(i).join('/');
  }
  return {};
}

namespace {

/// The token expanded and a relative path anchored; nothing else.
auto AnchorKeyDatabasePath(const QDir& app_path, const QString& path)
    -> QString {
  auto target_path = path;

  // Resolved before anything else looks at the string: the token is the only
  // spelling that survives a profile being moved or packaged, and it must not
  // fall through to the relative-to-the-executable branch below, whose anchor
  // is exactly the thing a relocatable profile cannot rely on.
  if (IsProfileRelativeKeyDatabasePath(target_path)) {
    target_path = FromProfileRelativeKeyDatabasePath(
        target_path, GlobalSettingStation::GetInstance().GetAppDataPath());
    if (target_path.isEmpty()) return {};
  }

  if (!QDir::isAbsolutePath(target_path)) {
    target_path = app_path.absoluteFilePath(target_path);
  }
  return target_path;
}

}  // namespace

auto ExpandKeyDatabasePath(const QDir& app_path, const QString& path)
    -> QString {
  if (path.isEmpty()) return {};
  const auto anchored = AnchorKeyDatabasePath(app_path, path);
  if (anchored.isEmpty()) return {};

  // The spelling a context records once it opens the directory.
  const QFileInfo info(anchored);
  if (info.isDir()) return info.canonicalFilePath();
  return QDir::cleanPath(info.absoluteFilePath());
}

auto GetCanonicalKeyDatabasePath(const QDir& app_path, const QString& path)
    -> QString {
  const auto target_path = AnchorKeyDatabasePath(app_path, path);
  if (target_path.isEmpty()) return {};

  QFileInfo info(target_path);

  const auto app_data_path =
      GlobalSettingStation::GetInstance().GetAppDataPath();
  const auto action = DecideKeyDatabasePathAction(
      info.exists() && info.isDir(), info.exists() && !info.isDir(),
      QFileInfo(info.absolutePath()).isDir(),
      IsPathInsideDirectory(info.absoluteFilePath(), app_data_path));

  switch (action) {
    case KeyDatabasePathAction::kUSE_AS_IS:
      break;

    case KeyDatabasePathAction::kCREATE_LEAF:
    case KeyDatabasePathAction::kCREATE_FULL:
      LOG_W() << "key database dir does not exist:" << info.absoluteFilePath()
              << ", creating...";
      if (!QDir().mkpath(info.absoluteFilePath())) {
        LOG_E() << "failed to create key database dir:"
                << info.absoluteFilePath();
      }
      // QFileInfo caches its stat on first use, so the checks below would
      // still see the directory as missing without this.
      info.refresh();
      break;

    case KeyDatabasePathAction::kREJECT:
      LOG_W() << "refusing to create key database dir:"
              << info.absoluteFilePath()
              << "- its parent is missing or a file is in the way";
      break;
  }

  if (VerifyKeyDatabasePath(info)) {
    auto key_database_fs_path = info.canonicalFilePath();
    LOG_D() << "load gpg key database:" << key_database_fs_path;

    return key_database_fs_path;
  }

  LOG_W() << "gpg key database path is invalid: " << path;
  return {};
}

namespace {

// The channel-0 DEFAULT database, resolved the same way a configured one is.
// Derived fresh rather than read from settings, because it is needed precisely
// when what is in settings turned out to be unusable.
auto MakeDefaultKeyDatabaseInfo() -> KeyDatabaseInfo {
  const auto item = MakeDefaultKeyDatabaseItem();
  const auto app_path = QDir(GlobalSettingStation::GetInstance().GetAppDir());
  const auto fs_path = GetCanonicalKeyDatabasePath(app_path, item.path);

  KeyDatabaseInfo info;
  info.name = item.name;
  info.backend_type = item.backend_type;
  info.path = fs_path;
  info.origin_path = item.path;
  info.channel = 0;
  info.valid = !fs_path.isEmpty();
  info.kind = KeyDatabaseKind::kDEFAULT;
  info.id = QLatin1StringView(kDefaultKeyDatabaseId);
  return info;
}

}  // namespace

auto GetAllKeyDatabaseInfoBySettings() -> QList<KeyDatabaseInfo> {
  auto key_dbs = GetKeyDatabasesBySettings();

  QList<KeyDatabaseInfo> key_db_infos;

  const auto app_path = QDir(GlobalSettingStation::GetInstance().GetAppDir());

  // try to use user defined key database
  for (const auto& key_database : key_dbs) {
    if (key_database.path.isEmpty()) continue;

    LOG_D() << "got key database:" << key_database.name
            << "path:" << key_database.path;

    auto key_database_fs_path =
        GetCanonicalKeyDatabasePath(app_path, key_database.path);

    KeyDatabaseInfo key_db_info;
    // Carried over rather than left unset: the stored entry is where the
    // channel of a configured database comes from, and an info that does not
    // know its channel is one no caller can ask a context about.
    key_db_info.channel = key_database.channel;
    key_db_info.id = key_database.id;
    key_db_info.name = key_database.name;
    key_db_info.backend_type = key_database.backend_type;
    key_db_info.path = key_database_fs_path;
    key_db_info.origin_path = key_database.path;
    key_db_info.valid = !key_database_fs_path.isEmpty();
    key_db_info.kind = key_database.kind.value_or(KeyDatabaseKind::kEXTERNAL);
    key_db_infos.append(key_db_info);

    LOG_D() << "plan to load gpg key database at:" << key_database_fs_path;
  }

  return key_db_infos;
}

auto SelectUsableKeyDatabases(const QList<KeyDatabaseInfo>& all,
                              const KeyDatabaseInfo& fallback)
    -> QList<KeyDatabaseInfo> {
  QList<KeyDatabaseInfo> usable;

  for (const auto& key_db_info : all) {
    if (key_db_info.valid) usable.append(key_db_info);
  }

  if (!usable.isEmpty()) return usable;

  // Nothing configured resolved to a real directory. Coming up on a freshly
  // derived DEFAULT beats refusing to start: an empty keyring is visible and
  // recoverable, a dead application is neither.
  if (fallback.valid) {
    LOG_W() << "no configured key database is usable, falling back to the "
               "default database at:"
            << fallback.path;
    usable.append(fallback);
    return usable;
  }

  LOG_E() << "no configured key database is usable and the default database "
             "could not be derived either";
  return usable;
}

auto KeyDatabasePhysicalLocation(const QString& path) -> QString {
  if (path.isEmpty()) return {};

  const QFileInfo info(path);
  auto location = info.canonicalFilePath();
  if (location.isEmpty()) location = QDir::cleanPath(info.absoluteFilePath());

  return Platform::CaseFoldedPath(location);
}

auto ResolveKeyDatabaseResourceId(const QString& backend_type,
                                  const QString& path)
    -> KeyDatabaseResourceId {
  KeyDatabaseResourceId id;
  id.location = KeyDatabasePhysicalLocation(path);
  if (id.location.isEmpty()) return {};

  const auto backend = backend_type.trimmed().toLower();
  id.backend = backend.isEmpty() ? u"gnupg"_s : backend;
  return id;
}

auto IsSameKeyDatabaseLocation(const QString& a, const QString& b) -> bool {
  const auto la = KeyDatabasePhysicalLocation(a);
  return !la.isEmpty() && la == KeyDatabasePhysicalLocation(b);
}

auto KeyDatabaseLocationsOverlap(const QString& a, const QString& b) -> bool {
  const auto la = KeyDatabasePhysicalLocation(a);
  const auto lb = KeyDatabasePhysicalLocation(b);
  if (la.isEmpty() || lb.isEmpty()) return false;
  return IsPathInsideDirectory(la, lb) || IsPathInsideDirectory(lb, la);
}

auto DropDuplicateKeyDatabaseLocations(const QList<KeyDatabaseInfo>& infos)
    -> QList<KeyDatabaseInfo> {
  QList<KeyDatabaseInfo> out;
  out.reserve(infos.size());

  QSet<QString> seen;
  for (const auto& info : infos) {
    const auto location = KeyDatabasePhysicalLocation(info.path);
    if (!location.isEmpty() && seen.contains(location)) {
      LOG_W() << "a second key database names the same directory, not opening "
                 "it:"
              << info.name << "at" << info.path;
      continue;
    }
    if (!location.isEmpty()) seen.insert(location);
    out.push_back(info);
  }
  return out;
}

auto GetKeyDatabaseInfoBySettings() -> QList<KeyDatabaseInfo> {
  auto fallback = MakeDefaultKeyDatabaseInfo();
  auto key_db_infos = DropDuplicateKeyDatabaseLocations(
      SelectUsableKeyDatabases(GetAllKeyDatabaseInfoBySettings(), fallback));

  LOG_I() << "valid key database count: " << key_db_infos.size();
  return key_db_infos;
}

auto GF_CORE_EXPORT ConvertKey2GpgKeyIdList(int channel,
                                            const GpgAbstractKeyPtrList& keys)
    -> KeyIdArgsList {
  KeyIdArgsList ret;
  for (const auto& key : ConvertKey2GpgKeyList(channel, keys)) {
    ret.push_back(key->ID());
  }
  return ret;
}

namespace {

/// The keys @p keys name, groups expanded, each key and group visited once
/// across the whole walk (@p seen): a group reached along several paths --
/// nested groups sharing members -- is expanded once, not once per path,
/// which made a layered group exponential.
void CollectGpgKeys(int channel, const GpgAbstractKeyPtrList& keys,
                    QSet<QString>& seen, GpgKeyPtrList& out) {
  for (const auto& key : keys) {
    if (key == nullptr || key->IsDisabled() || seen.contains(key->ID())) {
      continue;
    }
    seen.insert(key->ID());

    if (key->KeyType() == GpgAbstractKeyType::kGPG_KEY) {
      if (auto gpg_key = qSharedPointerDynamicCast<GpgKey>(key)) {
        out.push_back(gpg_key);
      }
    } else if (key->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY) {
      // A subkey's id (a group member stored by one, say) stands for the key
      // pair carrying it, and the engine picks which of its subkeys to use.
      // Leaving it out encrypted to, or signed as, fewer keys than asked.
      auto s_key = qSharedPointerDynamicCast<GpgSubKey>(key);
      auto owner = s_key != nullptr ? s_key->Convert2GpgKey() : nullptr;
      if (owner == nullptr || owner->IsDisabled() ||
          seen.contains(owner->ID())) {
        continue;
      }
      seen.insert(owner->ID());
      out.push_back(owner);
    } else if (key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP) {
      auto group = qSharedPointerDynamicCast<GpgKeyGroup>(key);
      if (group == nullptr) continue;
      CollectGpgKeys(
          channel,
          AbstractKeyRepository::GetInstance(channel).GetKeys(group->KeyIds()),
          seen, out);
    }
  }
}

/// UnusableKeyIds() for @p keys, each group looked into once (@p seen_groups).
void CollectUnusableKeyIds(int channel, const GpgAbstractKeyPtrList& keys,
                           QSet<QString>& seen_groups, QStringList& unusable) {
  for (const auto& key : keys) {
    if (key == nullptr) {
      unusable.append(QString());
      continue;
    }
    // A group is looked into even when it is disabled: what to name is the
    // member that made it so.
    const auto is_group = key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP;
    if (!is_group) {
      if (key->IsDisabled()) unusable.append(key->ID());
      continue;
    }
    if (seen_groups.contains(key->ID())) continue;
    seen_groups.insert(key->ID());

    const auto named_before = unusable.size();
    auto group = qSharedPointerDynamicCast<GpgKeyGroup>(key);
    if (group == nullptr) {
      if (key->IsDisabled()) unusable.append(key->ID());
      continue;
    }

    // A member missing from the repository is as unusable as a disabled one.
    const auto key_ids = group->KeyIds();
    const auto members =
        AbstractKeyRepository::GetInstance(channel).GetKeys(key_ids);
    for (const auto& id : key_ids) {
      const auto found = std::any_of(
          members.begin(), members.end(),
          [&id](const auto& m) { return m != nullptr && m->ID() == id; });
      if (!found) unusable.append(id);
    }
    CollectUnusableKeyIds(channel, members, seen_groups, unusable);

    // Disabled for a reason no member shows (one that cannot encrypt): the
    // group itself is named.
    if (unusable.size() == named_before && key->IsDisabled()) {
      unusable.append(key->ID());
    }
  }
}

}  // namespace

auto GF_CORE_EXPORT ConvertKey2GpgKeyList(int channel,
                                          const GpgAbstractKeyPtrList& keys)
    -> GpgKeyPtrList {
  GpgKeyPtrList recipients;
  QSet<QString> seen;
  CollectGpgKeys(channel, keys, seen, recipients);
  return recipients;
}

auto GF_CORE_EXPORT UnusableKeyIds(int channel,
                                   const GpgAbstractKeyPtrList& keys)
    -> QStringList {
  QStringList unusable;
  QSet<QString> seen_groups;
  CollectUnusableKeyIds(channel, keys, seen_groups, unusable);
  return unusable;
}

auto GF_CORE_EXPORT HasUnusableKey(int channel,
                                   const GpgAbstractKeyPtrList& keys) -> bool {
  return !UnusableKeyIds(channel, keys).isEmpty();
}

auto GF_CORE_EXPORT UnusableRecipientsResult(int channel,
                                             const GpgAbstractKeyPtrList& keys)
    -> GFEncryptResult {
  GFEncryptResult result;
  for (const auto& id : UnusableKeyIds(channel, keys)) {
    result.invalid_recipients.push_back(
        {id, GFError::Application(GFErrorCode::kUNUSABLE_PUBLIC_KEY)});
  }
  return result;
}

auto GF_CORE_EXPORT Convert2GpgKeyList(int channel,
                                       const GpgAbstractKeyPtrList& keys)
    -> QList<GpgKey> {
  QList<GpgKey> recipients;

  for (const auto& key : ConvertKey2GpgKeyList(channel, keys)) {
    recipients.push_back(*key);
  }

  return recipients;
}

auto GF_CORE_EXPORT IsKeyGroupID(const KeyId& id) -> bool {
  return id.startsWith("#&");
}

auto GF_CORE_EXPORT DecidePinentry() -> QString {
  const auto search = Platform::PinentrySearchOrder();
  const auto& preferred_list = search.names;
  const auto& search_paths = search.directories;

  if (!search.packaged.isEmpty()) {
    LOG_D() << "set the packaged pinentry to" << search.packaged;
    return search.packaged;
  }

  for (const QString& name : preferred_list) {
    auto path = QStandardPaths::findExecutable(name);
    if (!path.isEmpty()) {
      LOG_D() << "find pinentry path: " << path;
      return path;
    }
  }

  if (search_paths.isEmpty()) return {};

  for (const QString& name : preferred_list) {
    auto path = QStandardPaths::findExecutable(name, search_paths);
    if (!path.isEmpty()) {
      LOG_D() << "find pinentry path by search path: " << path;
      return path;
    }
  }

  return {};
}

auto DecodeGpgConfField(const QString& field) -> QString {
  return QString::fromUtf8(QByteArray::fromPercentEncoding(field.toUtf8()));
}

const QRegularExpression kRegexUserId(
    R"(^(.*?)(?:\s*\((.*?)\))?(?:\s*<(.*?)>)?$)");

auto ParseUserId(const QString& raw_id) -> GFUserId {
  GFUserId uid;
  uid.is_primary = false;

  // Standard PGP UID Regex format

  QRegularExpressionMatch match = kRegexUserId.match(raw_id);

  if (match.hasMatch()) {
    uid.name = match.captured(1).trimmed();
    uid.comment = match.captured(2).trimmed();
    uid.email = match.captured(3).trimmed();
  } else {
    // Fallback if it's just a raw string without standard formatting
    uid.name = raw_id;
  }

  return uid;
}

auto AssembleUserId(const QString& name, const QString& comment,
                    const QString& email) -> QString {
  const auto trimmed_name = name.trimmed();
  const auto trimmed_comment = comment.trimmed();
  const auto trimmed_email = email.trimmed();

  QString uid = trimmed_name;
  if (!trimmed_comment.isEmpty()) {
    if (!uid.isEmpty()) uid += ' ';
    uid += QString("(%1)").arg(trimmed_comment);
  }
  if (!trimmed_email.isEmpty()) {
    if (!uid.isEmpty()) uid += ' ';
    uid += QString("<%1>").arg(trimmed_email);
  }
  return uid;
}

auto IsValidUserIdComponent(const QString& component) -> bool {
  static const QRegularExpression kForbidden(R"([()<>\x00-\x1F\x7F])");
  return !component.contains(kForbidden);
}

auto ConvertOpenPGPEngine2String(OpenPGPEngine type) -> QString {
  switch (type) {
    case OpenPGPEngine::kGNUPG:
      return "GnuPG";
    case OpenPGPEngine::kRPGP:
      return "rPGP";
    default:
      return "Unknown";
  }
}

auto ChooseOpenPGPEngine(const QString& preferred, bool gnupg_supported,
                         bool rpgp_supported) -> EngineChoice {
  const auto token = preferred.trimmed().toLower();

  if (token == "gnupg" && gnupg_supported) {
    return {true, OpenPGPEngine::kGNUPG};
  }
  if (token == "rpgp" && rpgp_supported) {
    return {true, OpenPGPEngine::kRPGP};
  }

  // Preference unusable or unstated: take whatever this build actually has,
  // GnuPG first to preserve the historical default.
  if (gnupg_supported) return {true, OpenPGPEngine::kGNUPG};
  if (rpgp_supported) return {true, OpenPGPEngine::kRPGP};

  return {};
}

auto MissingKeyDatabaseEngine(const QString& backend_type, bool gnupg_supported,
                              bool rpgp_supported) -> QString {
  const auto token = backend_type.trimmed().toLower();
  if (token == "gnupg" && !gnupg_supported) {
    return ConvertOpenPGPEngine2String(OpenPGPEngine::kGNUPG);
  }
  if (token == "rpgp" && !rpgp_supported) {
    return ConvertOpenPGPEngine2String(OpenPGPEngine::kRPGP);
  }
  return {};
}

auto ChooseKeyDatabaseEngine(const QString& backend_type,
                             const QString& fallback_engine,
                             bool gnupg_supported, bool rpgp_supported)
    -> EngineChoice {
  // A database that names an engine this build lacks is that engine's
  // keyring: the other one would find nothing in it and write a keyring of its
  // own beside it. It is left alone, as stored, for a build that has it.
  if (!MissingKeyDatabaseEngine(backend_type, gnupg_supported, rpgp_supported)
           .isEmpty()) {
    return {};
  }
  return ChooseOpenPGPEngine(
      backend_type.trimmed().isEmpty() ? fallback_engine : backend_type,
      gnupg_supported, rpgp_supported);
}

auto DropDuplicateDefaultKeyDatabases(const QList<KeyDatabaseItemSO>& databases)
    -> QList<KeyDatabaseItemSO> {
  QList<KeyDatabaseItemSO> out;
  out.reserve(databases.size());

  auto seen_default = false;
  for (const auto& item : databases) {
    if (!IsReservedKeyDatabaseName(item.name)) {
      out.push_back(item);
      continue;
    }
    if (seen_default) {
      LOG_W() << "a second key database is named for the default one, "
                 "dropping the entry (its folder is untouched):"
              << item.path;
      continue;
    }
    seen_default = true;
    out.push_back(item);
  }
  return out;
}

namespace {

/// A keyring that travels with the profile rather than living on one machine.
auto IsProfileCarriedPath(const QString& stored_path) -> bool {
  return IsProfileRelativeKeyDatabasePath(stored_path);
}

/// @p base, or "base (2)", "base (3)"... whichever no entry is called yet.
auto UnusedKeyDatabaseName(const QList<KeyDatabaseItemSO>& databases,
                           const QString& base) -> QString {
  const auto taken = [&databases](const QString& name) {
    return std::any_of(databases.cbegin(), databases.cend(),
                       [&name](const KeyDatabaseItemSO& item) {
                         return item.name.compare(name, Qt::CaseInsensitive) ==
                                0;
                       });
  };
  auto name = base;
  for (int n = 2; taken(name); ++n) name = u"%1 (%2)"_s.arg(base).arg(n);
  return name;
}

}  // namespace

auto AdoptLocalDefaultKeyDatabase(const QList<KeyDatabaseItemSO>& databases,
                                  const QString& local_path,
                                  const QString& local_backend,
                                  const QString& profile_root)
    -> QList<KeyDatabaseItemSO> {
  if (local_path.isEmpty()) return databases;

  QList<KeyDatabaseItemSO> out;
  out.reserve(databases.size() + 1);
  std::optional<KeyDatabaseItemSO> carried;

  for (auto item : databases) {
    if (IsReservedKeyDatabaseName(item.name) && item.path != local_path) {
      // An rPGP keyring kept inside the profile -- what an rPGP-only build,
      // the phone among them, records as its default -- holds keys, unlike a
      // path to another machine's keyring. When DEFAULT moves to this
      // computer's keyring, whichever engine opens that, the profile's keyring
      // stays an rPGP database of its own rather than being dropped or handed
      // to another engine. Once only: an rPGP entry already at that place is
      // the one kept last time.
      // The phone's own default, `@profile/rpgp_db`, comes back from the
      // engine spelled out, and maybe spelled another way (/data/user/0 is
      // /data/data on Android): the same keyring, nothing to keep.
      const bool same_place =
          !profile_root.isEmpty() &&
          IsSameKeyDatabaseLocation(
              FromProfileRelativeKeyDatabasePath(item.path, profile_root),
              local_path);
      if (item.backend_type == QStringLiteral("rpgp") &&
          IsProfileCarriedPath(item.path) && !same_place) {
        const auto clean = QDir::cleanPath(item.path);
        const bool kept_already =
            std::any_of(databases.cbegin(), databases.cend(),
                        [&clean](const KeyDatabaseItemSO& other) {
                          return !IsReservedKeyDatabaseName(other.name) &&
                                 other.backend_type == QStringLiteral("rpgp") &&
                                 QDir::cleanPath(other.path) == clean;
                        });
        if (!kept_already) {
          KeyDatabaseItemSO keep;
          keep.name = UnusedKeyDatabaseName(databases, QStringLiteral("rPGP"));
          keep.backend_type = QStringLiteral("rpgp");
          keep.path = item.path;
          carried = keep;
        }
      }

      LOG_I() << "pointing the default key database at this computer's own:"
              << item.path << "->" << local_path;
      item.path = local_path;
      if (!local_backend.isEmpty()) item.backend_type = local_backend;
    }
    out.push_back(item);
  }

  if (carried) {
    int channel = 0;
    for (const auto& item : out) channel = std::max(channel, item.channel + 1);
    carried->channel = channel;
    LOG_I() << "keeping the profile's rPGP keyring as its own database:"
            << carried->path << "as" << carried->name;
    out.push_back(*carried);
  }
  return out;
}

auto IsReservedKeyDatabaseName(const QString& name) -> bool {
  return name.trimmed().compare(QLatin1StringView(kDefaultKeyDatabaseName),
                                Qt::CaseInsensitive) == 0;
}

auto IsBuiltInKeyDatabase(const QString& database_id,
                          const QString& stored_name) -> bool {
  if (!database_id.isEmpty()) return database_id == kDefaultKeyDatabaseId;
  return IsReservedKeyDatabaseName(stored_name);
}

auto KeyDatabaseDisplayName(const QString& database_id,
                            const QString& stored_name) -> QString {
  if (IsBuiltInKeyDatabase(database_id, stored_name)) {
    return QCoreApplication::tr("Built-in");
  }
  return stored_name;
}

auto RecordDefaultEngineOfNewProfile(QSettings& settings, bool created_this_run,
                                     bool gnupg_built) -> bool {
  if (!created_this_run || gnupg_built) return false;
  if (settings.contains(SettingItems::kDefaultEngine.Key())) return false;
  SettingItems::kDefaultEngine.Write(settings, QStringLiteral("RPGP"));
  return true;
}

auto ChooseChannelZeroEngine(const QString& db_name,
                             const QString& backend_type,
                             const QString& default_engine,
                             bool gnupg_supported, bool rpgp_supported)
    -> EngineChoice {
  // The reserved-name rule, not string equality: every other site that asks
  // "is this the default one" trims and ignores case, and a channel-0 entry
  // spelled "default" would otherwise be handed the wrong engine.
  //
  // DEFAULT is this machine's own place, not a keyring carried in from
  // elsewhere: where the preferred engine is missing, it opens with the one the
  // build has.
  if (IsReservedKeyDatabaseName(db_name)) {
    return ChooseOpenPGPEngine(default_engine, gnupg_supported, rpgp_supported);
  }
  return ChooseKeyDatabaseEngine(backend_type, default_engine, gnupg_supported,
                                 rpgp_supported);
}

auto ChooseDefaultKeyDatabaseIndex(const QList<KeyDatabaseInfo>& key_dbs,
                                   const QString& default_id,
                                   const QString& default_engine,
                                   bool gnupg_supported, bool rpgp_supported)
    -> int {
  const auto opens = [&](const KeyDatabaseInfo& key_db) -> bool {
    return ChooseChannelZeroEngine(key_db.name, key_db.backend_type,
                                   default_engine, gnupg_supported,
                                   rpgp_supported)
        .ok;
  };

  // An id that names none of them falls to the first, as it always has.
  int chosen = key_dbs.isEmpty() ? -1 : 0;
  for (int i = 0; i < key_dbs.size(); i++) {
    if (key_dbs[i].id == default_id) {
      chosen = i;
      break;
    }
  }

  int reserved = -1;
  int first_usable = -1;
  for (int i = 0; i < key_dbs.size(); i++) {
    if (!opens(key_dbs[i])) continue;
    if (reserved < 0 && IsReservedKeyDatabaseName(key_dbs[i].name)) {
      reserved = i;
    }
    if (first_usable < 0) first_usable = i;
  }

  // The chosen default when it can open; else, while it waits for a build
  // that has its engine, the built-in database, then the first that can.
  if (chosen >= 0 && opens(key_dbs[chosen])) return chosen;
  if (chosen >= 0) {
    LOG_W() << "the chosen default key database cannot be opened by this "
               "build, using another for this run:"
            << key_dbs[chosen].name;
  }
  if (reserved >= 0) return reserved;
  if (first_usable >= 0) return first_usable;
  return 0;
}

auto ChooseSmartCardKeyDatabaseIndex(const QList<KeyDatabaseInfo>& key_dbs,
                                     int default_index,
                                     const QString& default_engine,
                                     bool gnupg_supported, bool rpgp_supported)
    -> int {
  int first = -1;
  for (int i = 0; i < key_dbs.size(); i++) {
    const auto& key_db = key_dbs[i];
    const auto choice =
        i == default_index
            ? ChooseChannelZeroEngine(key_db.name, key_db.backend_type,
                                      default_engine, gnupg_supported,
                                      rpgp_supported)
            : ChooseKeyDatabaseEngine(key_db.backend_type, default_engine,
                                      gnupg_supported, rpgp_supported);
    if (!choice.ok || choice.engine != OpenPGPEngine::kGNUPG) continue;
    if (i == default_index) return i;
    if (first < 0) first = i;
  }
  return first;
}

auto ClassifyKeyDatabase(const QString& name, const QString& stored_path,
                         const QString& profile_root) -> KeyDatabaseKind {
  // The name settles it on its own. The DEFAULT database is an identity rather
  // than a location, and its stored path is replaced on every read, so asking
  // where it sits would be asking about a value nothing depends on.
  if (IsReservedKeyDatabaseName(name)) return KeyDatabaseKind::kDEFAULT;

  if (stored_path.isEmpty() || profile_root.isEmpty()) {
    return KeyDatabaseKind::kEXTERNAL;
  }

  // Tokenised first so the long spelling and the `@profile` one are recognised
  // as the same directory; which of them is in the settings file is an accident
  // of which build wrote it.
  const auto relative =
      ToProfileRelativeKeyDatabasePath(stored_path, profile_root);
  if (!relative.startsWith(QLatin1StringView(kProfilePathToken) + "/")) {
    return KeyDatabaseKind::kEXTERNAL;
  }

  const auto tail =
      relative.mid(static_cast<int>(qstrlen(kProfilePathToken)) + 1);
  return IsManagedKeyDatabasePath(tail) ? KeyDatabaseKind::kMANAGED
                                        : KeyDatabaseKind::kEXTERNAL;
}

auto ResolveKeyDatabaseKinds(const QList<KeyDatabaseItemSO>& databases,
                             const QString& profile_root)
    -> QList<KeyDatabaseItemSO> {
  QList<KeyDatabaseItemSO> out;
  out.reserve(databases.size());

  for (auto item : databases) {
    // The name wins over anything recorded. Every other rule about the default
    // database goes by the name, and a kind that disagreed with it would put
    // this one check out of step with all of them.
    if (IsReservedKeyDatabaseName(item.name)) {
      item.kind = KeyDatabaseKind::kDEFAULT;
      out.push_back(item);
      continue;
    }

    if (!item.kind) {
      item.kind = ClassifyKeyDatabase(item.name, item.path, profile_root);
      LOG_D() << "settled the kind of an untyped key database:" << item.name
              << "->" << ConvertKeyDatabaseKind2String(*item.kind);
    } else if (*item.kind == KeyDatabaseKind::kDEFAULT) {
      // Recorded as the default one while not wearing the reserved name. It
      // cannot be: the name is the identity, and only one thing holds it.
      item.kind = ClassifyKeyDatabase(item.name, item.path, profile_root);
    }

    out.push_back(item);
  }
  return out;
}

auto NewKeyDatabaseId() -> QString {
  return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

auto AssignKeyDatabaseIds(const QList<KeyDatabaseItemSO>& databases)
    -> QList<KeyDatabaseItemSO> {
  QList<KeyDatabaseItemSO> out;
  out.reserve(databases.size());

  QSet<QString> claimed;
  for (auto item : databases) {
    if (item.kind == KeyDatabaseKind::kDEFAULT) {
      item.id = QLatin1StringView(kDefaultKeyDatabaseId);
      out.push_back(item);
      continue;
    }

    const auto id = item.id.trimmed();
    if (id.isEmpty() || id == QLatin1StringView(kDefaultKeyDatabaseId) ||
        claimed.contains(id)) {
      item.id = NewKeyDatabaseId();
      LOG_D() << "gave a key database a new identity:" << item.name << "->"
              << item.id;
    } else {
      item.id = id;
    }

    claimed.insert(item.id);
    out.push_back(item);
  }
  return out;
}

auto ManagedKeyDatabasePath(const QString& app_data_path, const QString& name)
    -> QString {
  const auto trimmed = name.trimmed();
  if (app_data_path.isEmpty() || trimmed.isEmpty()) return {};

  // One plain folder name, never a path: "..", a separator or a control
  // character would put the folder somewhere else (or nowhere), and a Windows
  // device name is no folder at all.
  const auto plain =
      std::none_of(trimmed.cbegin(), trimmed.cend(), [](QChar c) {
        return c == QLatin1Char('/') || c == QLatin1Char('\\') ||
               c.category() == QChar::Other_Control;
      });
  if (!plain || trimmed == QLatin1String(".") ||
      trimmed == QLatin1String("..") || IsOSReservedFileName(trimmed)) {
    LOG_W() << "not a key database folder name:" << trimmed;
    return {};
  }

  return QDir::cleanPath(app_data_path + "/dbs/" + trimmed);
}

auto ScanManagedKeyDatabaseDir(const QString& app_data_path)
    -> QList<KeyDatabaseItemSO> {
  QList<KeyDatabaseItemSO> discovered;
  if (app_data_path.isEmpty()) return discovered;

  const auto dbs_root = QDir::cleanPath(app_data_path + "/dbs");
  QDir dbs_dir(dbs_root);
  if (!dbs_dir.exists()) {
    LOG_D() << "managed key database dir does not exist, skip scan:"
            << dbs_root;
    return discovered;
  }

  const auto entries = dbs_dir.entryInfoList(
      QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot, QDir::Name);
  for (const auto& entry : entries) {
    // A link here points somewhere else, and that somewhere is not ours to
    // list, open or delete.
    if (entry.isSymLink() || entry.isJunction()) {
      LOG_W() << "skipping a link in the managed key database dir:"
              << entry.absoluteFilePath();
      continue;
    }

    KeyDatabaseItemSO key_db;
    key_db.name = entry.fileName();
    key_db.path = entry.absoluteFilePath();
    // Out of the profile's own dbs/ directory, so managed by construction.
    key_db.kind = KeyDatabaseKind::kMANAGED;
    discovered.append(key_db);
  }
  return discovered;
}

auto SelectRecycledKeyDatabaseFolders(
    const QList<KeyDatabaseItemSO>& discovered,
    const QStringList& referenced_paths) -> QList<KeyDatabaseItemSO> {
  QList<KeyDatabaseItemSO> recycled;
  for (const auto& folder : discovered) {
    if (folder.name.isEmpty() || IsReservedKeyDatabaseName(folder.name)) {
      continue;
    }
    const auto referenced =
        std::any_of(referenced_paths.begin(), referenced_paths.end(),
                    [&](const QString& path) -> bool {
                      return !path.isEmpty() &&
                             KeyDatabaseLocationsOverlap(path, folder.path);
                    });
    if (!referenced) recycled.append(folder);
  }
  return recycled;
}

auto GuessKeyDatabaseBackend(const QString& path) -> QString {
  const QDir dir(path);
  // GnuPG's own files first: older releases opened the database file for
  // every engine, so a GnuPG folder may have one too.
  for (const auto* marker :
       {"pubring.kbx", "pubring.gpg", "private-keys-v1.d", "trustdb.gpg"}) {
    if (QFileInfo::exists(dir.filePath(QLatin1StringView(marker)))) {
      return "gnupg";
    }
  }
  if (QFileInfo::exists(dir.filePath("gf_keydb.sqlite"))) return "rpgp";
  return {};
}

auto SelfContainedDefaultKeyDatabasePath(const QString& app_data_path,
                                         bool gnupg_built) -> QString {
  const auto db = app_data_path + "/db";
  if (!gnupg_built && GuessKeyDatabaseBackend(db) == QStringLiteral("gnupg")) {
    return app_data_path + "/rpgp_db";
  }
  return db;
}

auto CreateManagedKeyDatabaseFolderExclusively(const QString& app_data_path,
                                               const QString& name)
    -> ManagedFolderCreation {
  const auto path = ManagedKeyDatabasePath(app_data_path, name);
  if (path.isEmpty()) return ManagedFolderCreation::kFAILED;

  // Anything there at all, a dangling link included, is somebody's folder.
  const QFileInfo info(path);
  if (info.exists() || info.isSymLink() || info.isJunction()) {
    return ManagedFolderCreation::kEXISTED;
  }

  const auto parent = QFileInfo(path).absolutePath();
  if (!QDir().mkpath(parent)) return ManagedFolderCreation::kFAILED;

  // mkdir() and not mkpath(): it fails when the leaf is already there, so
  // a folder that appeared since the check above is still never adopted.
  if (QDir().mkdir(path)) return ManagedFolderCreation::kCREATED;

  const QFileInfo after(path);
  return after.exists() || after.isSymLink() ? ManagedFolderCreation::kEXISTED
                                             : ManagedFolderCreation::kFAILED;
}

auto ComposeKeyDatabaseList(const std::optional<KeyDatabaseItemSO>& default_db,
                            const QList<KeyDatabaseItemSO>& managed,
                            const QList<KeyDatabaseItemSO>& external)
    -> QList<KeyDatabaseItemSO> {
  QList<KeyDatabaseItemSO> out;
  out.reserve((default_db ? 1 : 0) + managed.size() + external.size());

  if (default_db) out.push_back(*default_db);
  for (const auto& item : managed) out.push_back(item);
  for (const auto& item : external) out.push_back(item);

  // Numbered here rather than left to NormalizeKeyDatabaseChannels(): the order
  // is the whole point of this function, and handing the normaliser a list of
  // entries carrying stale channels would let it reorder what was just
  // arranged.
  for (int i = 0; i < out.size(); ++i) out[i].channel = i;

  return out;
}

auto DecideManagedRename(bool old_exists, bool new_exists)
    -> ManagedRenameAction {
  if (new_exists) return ManagedRenameAction::kTARGET_TAKEN;
  return old_exists ? ManagedRenameAction::kRENAME
                    : ManagedRenameAction::kNOTHING_TO_MOVE;
}

auto ConvertComponentType2String(GpgComponentType type) -> QString {
  switch (type) {
    case GpgComponentType::kGPG_AGENT:
      return "agent-socket";
    case GpgComponentType::kGPG_AGENT_SSH:
      return "agent-ssh-socket";
    case GpgComponentType::kDIRMNGR:
      return "dirmngr-socket";
    case GpgComponentType::kKEYBOXD:
      return "keyboxd-socket";
    default:
      return "";
  }
}

}  // namespace GpgFrontend
