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
#include "GFCoreInit.h"

#if GF_ENGINE_GNUPG
#include <gpgme.h>
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

#include "core/GFCoreRust.h"
#include "core/function/CacheManager.h"
#include "core/function/CoreInitProgress.h"
#include "core/function/CoreSignalStation.h"
#include "core/function/GFKeyDatabase.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GnuPGHome.h"
#include "core/function/gpg/GpgErrorMap.h"
#endif
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyDatabaseFolderLock.h"
#include "core/function/openpgp/KeyDatabaseRuntime.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/function/openpgp/PassphraseService.h"
#include "core/function/openpgp/helper/Async.h"
#include "core/function/openpgp/traits/CommonTraits.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "core/model/SettingsObject.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/ModuleManager.h"
#include "core/profile/ProfileSession.h"
#include "core/struct/settings_object/KeyDatabaseListSO.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/BuildInfoUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"
#include "core/utils/RustUtils.h"
#include "plat/common/PlatformEnv.h"

namespace GpgFrontend {

namespace {

std::atomic<bool> k_core_shutting_down = false;

/// One key database apply at a time; a second waits. Teardown takes it too,
/// so the process never ends in the middle of a folder move.
std::mutex g_key_db_apply_lock;

/// Take g_key_db_apply_lock, unless the core is shutting down: teardown holds
/// it until the end, and work that starts then is not going to be used.
///
/// @return the lock, owned unless shutdown has begun
auto LockKeyDatabaseApply() -> std::unique_lock<std::mutex> {
  std::unique_lock<std::mutex> lock(g_key_db_apply_lock, std::defer_lock);
  while (!lock.try_lock()) {
    if (k_core_shutting_down.load()) return lock;
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  return lock;
}

auto VerifyGpgconfPath(const QFileInfo& gnupg_install_fs_path) -> bool {
  return gnupg_install_fs_path.isAbsolute() && gnupg_install_fs_path.exists() &&
         gnupg_install_fs_path.isFile();
}

auto SearchGpgconfPath(const QStringList& candidate_paths) -> QString {
  for (const auto& path : candidate_paths) {
    if (VerifyGpgconfPath(QFileInfo(path))) {
      // return a unify path
      return QFileInfo(path).absoluteFilePath();
    }
  }
  return {};
}

auto GetDefaultKeyDatabasePath() -> QString {
  QString default_db_path;
  auto target_gpgconf_path = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gpgme.ctx.gpgconf_path", QString{});

  // A self-contained profile keeps its keys inside itself and never asks
  // gpgconf where the system keyring is. Portable installations reach this
  // through the same flag rather than through a mode of their own: the
  // location and the policy were always two separate things.
  if (GlobalSettingStation::GetInstance().IsSelfContainedProfile()) {
    default_db_path = SelfContainedDefaultKeyDatabasePath(
        GlobalSettingStation::GetInstance().GetAppDataPath(),
        GF_ENGINE_GNUPG != 0);
    LOG_D() << "default key db for a self-contained profile:"
            << default_db_path;
    goto out;
  }

  if (!target_gpgconf_path.isEmpty()) {
    QFileInfo info(target_gpgconf_path);
    if (info.exists() && info.isFile()) {
      QProcess p;
      p.setProgram(info.absoluteFilePath());
      p.setArguments({"--list-dirs", "homedir"});
      p.start();

      // A gpgconf that does not answer, fails, or prints nothing gives no
      // home; the fallback below is used rather than an empty path.
      const auto finished = p.waitForFinished(30000);
      const auto answer =
          QString::fromUtf8(p.readAllStandardOutput()).trimmed();
      if (finished && p.exitStatus() == QProcess::NormalExit &&
          p.exitCode() == 0 && !answer.isEmpty()) {
        default_db_path = answer;
        LOG_D() << "default key db path from gpgconf: " << default_db_path;
        goto out;
      }

      LOG_W() << "gpgconf did not name a home directory, exit code:"
              << p.exitCode() << "finished:" << finished;
    }
  }

  default_db_path =
      GlobalSettingStation::GetInstance().GetAppDataPath() + "/rpgp_db";
  LOG_D() << "default key db in fallback mode: " << default_db_path;

out:
  default_db_path = QFileInfo(default_db_path).absoluteFilePath();
  return default_db_path;
}

#if GF_ENGINE_GNUPG
auto RefreshGpgMEBackendEngine(const QString& gpgconf_path,
                               const QString& gnupg_path,
                               const QString& home_path) -> bool {
  if (!gpgconf_path.isEmpty()) {
    auto err = CheckGpgError(gpgme_set_engine_info(
        GPGME_PROTOCOL_GPGCONF, gpgconf_path.toUtf8(), nullptr));
    if (err != GPG_ERR_NO_ERROR) {
      LOG_W() << "cannot set gpgconf path of gpgme, fallback using default "
                 "gpgconf path, target gpgconf path:"
              << gpgconf_path;
    }
  }

  if (!gnupg_path.isEmpty()) {
    auto err = CheckGpgError(gpgme_set_engine_info(
        GPGME_PROTOCOL_OpenPGP, gnupg_path.toUtf8(), home_path.toUtf8()));
    if (err != GPG_ERR_NO_ERROR) {
      // GnuPG would run from a binary or home nobody chose: the caller falls
      // back to rPGP instead.
      LOG_W() << "cannot set gnupg path and home path of gpgme, target gnupg "
                 "path:"
              << gnupg_path << "target home path: " << home_path;
      return false;
    }
  }

  return true;
}
#endif

auto GetComponentPathsByGpgConf(const QString& gpgconf_install_fs_path)
    -> bool {
  auto* process = new QProcess();
  process->setProgram(gpgconf_install_fs_path);
  process->setArguments({"--check-programs"});
  process->start();
  process->waitForFinished(30000);

  auto output_buffer = process->readAllStandardOutput();
  process->deleteLater();

  if (output_buffer.isEmpty()) return false;

  auto line_split_list = QString(output_buffer).split("\n");
  for (const auto& line : line_split_list) {
    auto info_split_list = line.split(":");

    if (info_split_list.size() != 6) continue;

    auto component_name = info_split_list[0].trimmed().toLower();
    auto component_desc = info_split_list[1].trimmed();
    auto component_path = info_split_list[2].trimmed();
    auto exists = info_split_list[3].trimmed();
    auto runnable = info_split_list[4].trimmed();

    // Escaped on every platform: the drive colon of a Windows path, and any
    // ':', '%' or ',' in a name anywhere.
    component_path = DecodeGpgConfField(component_path);

    if (exists != "1" || runnable != "1") continue;

    QFileInfo file_info(component_path);
    if (!file_info.exists() || !file_info.isFile()) continue;

    Module::UpsertRTValue(
        "core", QString("gnupg.components.%1.checked").arg(component_name), 1);
    Module::UpsertRTValue(
        "core", QString("gnupg.components.%1.path").arg(component_name),
        file_info.absoluteFilePath());

    LOG_D() << "gpg components checked: " << component_name
            << "path: " << file_info.absoluteFilePath();
  }

  return true;
}

auto DecideGpgConfPath(const QString& default_gpgconf_path) -> QString {
  auto settings = GetSettings();
  auto use_custom_gnupg_install_path =
      SettingItems::kUseCustomGnuPGInstallPath.Read(settings);
  auto custom_gnupg_install_path =
      SettingItems::kCustomGnuPGInstallPath.Read(settings);

  QString gpgconf_install_fs_path;
  // user defined
  if (use_custom_gnupg_install_path && !custom_gnupg_install_path.isEmpty()) {
    // check gpgconf path
    gpgconf_install_fs_path =
        QDir(custom_gnupg_install_path)
            .filePath(Platform::ExecutableFileName(QStringLiteral("gpgconf")));

    if (!VerifyGpgconfPath(QFileInfo(gpgconf_install_fs_path))) {
      LOG_W() << "the gpgconf path by settings is illegal, path: "
              << gpgconf_install_fs_path;
      gpgconf_install_fs_path = "";
    }
  }

  if (gpgconf_install_fs_path.isEmpty() &&
      !default_gpgconf_path.trimmed().isEmpty()) {
    LOG_I() << "using default gpgconf path found by gpgme: "
            << default_gpgconf_path;
    return QFileInfo(default_gpgconf_path).absoluteFilePath();
  }

  // custom not found or not defined then fallback to default candidate path
  if (gpgconf_install_fs_path.isEmpty()) {
    gpgconf_install_fs_path =
        SearchGpgconfPath(Platform::GpgconfFallbackPaths());
  }

  if (!gpgconf_install_fs_path.isEmpty()) {
    return QFileInfo(gpgconf_install_fs_path).absoluteFilePath();
  }
  return "";
}

auto DecideGnuPGPath(const QString& default_gnupg_path) -> QString {
  QFileInfo info(default_gnupg_path);

  if (default_gnupg_path.isEmpty() || !info.exists() || !info.isFile()) {
    return Module::RetrieveRTValueTypedOrDefault<>(
        "core", "gnupg.components.gpg.path", QString{});
  }

  return default_gnupg_path;
}

}  // namespace

auto InitBasicPathWithGpgConf() -> bool {
  auto default_gpgconf_path = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gpgme.ctx.gpgconf_path", QString{});

  auto default_gnupg_path = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gpgme.ctx.app_path", QString{});

  LOG_I() << "default gpgconf path found by gpgme: " << default_gpgconf_path;
  LOG_I() << "default gnupg path found by gpgme: " << default_gnupg_path;

  if (default_gpgconf_path.isEmpty() || default_gnupg_path.isEmpty()) {
    LOG_W() << "cannot get gpgconf path or gnupg path from gpgme context";
    return false;
  }

  auto target_gpgconf_path = DecideGpgConfPath(default_gpgconf_path);

  // None of the failures below are fatal: rPGP is already registered as a
  // supported engine by the time this runs, so a broken or half-removed GnuPG
  // means "fall back", not "give up". Signalling a bad environment here used to
  // abort startup on machines that would have worked fine on rPGP.
  if (target_gpgconf_path.isEmpty()) {
    LOG_W() << "Cannot find gpgconf, falling back to the rPGP engine.";
    return false;
  }

  // Query the gpgconf we actually settled on. Using the gpgme-reported default
  // here meant a user-configured custom GnuPG install path was honoured for
  // everything except component discovery, which then failed against a stale
  // or removed installation.
  if (!GetComponentPathsByGpgConf(target_gpgconf_path)) {
    LOG_W() << "Cannot get components paths by gpgconf, falling back to the "
               "rPGP engine.";
    return false;
  }

  auto target_gnupg_path = default_gnupg_path;

  if (target_gpgconf_path != default_gpgconf_path) {
    target_gnupg_path = DecideGnuPGPath(target_gnupg_path);
  }

  LOG_I() << "gpgconf path used: " << target_gpgconf_path;
  LOG_I() << "gnupg path used: " << target_gnupg_path;

  if (target_gnupg_path.isEmpty()) {
    LOG_W() << "Cannot find GnuPG by gpgconf, falling back to the rPGP engine.";
    return false;
  }

  Module::UpsertRTValue("core", "gpgme.ctx.gpgconf_path",
                        QString(target_gpgconf_path));
  Module::UpsertRTValue("core", "gpgme.ctx.app_path",
                        QString(target_gnupg_path));

  return true;
}

auto InitBasicPath() -> bool {
  if (!InitBasicPathWithGpgConf()) {
    LOG_W()
        << "Init basic path with gpgconf failed, luckily, that's not critical";
  }

  auto default_home_path = GetDefaultKeyDatabasePath();
  LOG_I() << "default home path: " << default_home_path;
  if (default_home_path.isEmpty()) {
    LOG_E() << "no default home path could be decided";
    return false;
  }

  if (!QDir(default_home_path).exists()) QDir(default_home_path).mkpath(".");

  // set default home path to GRT for later use, such as setting up the default
  // key database path
  Module::UpsertRTValue("core", "gpgme.ctx.default_database_path",
                        QString(default_home_path));

  return true;
}

#if !GF_ENGINE_GNUPG
auto InitGpgME() -> bool {
  LOG_I() << "this build has no GnuPG engine";
  return false;
}
#else
auto InitGpgME() -> bool {
  const auto* ver = gpgme_check_version(nullptr);
  if (ver == nullptr) {
    LOG_E() << "gpgme_check_version() failed, abort...";
    return false;
    ;
  }
  Module::UpsertRTValue("core", "gpgme.version", QString(ver));

  // require gnupg version > 2.1.0
  if (gpgme_set_global_flag("require-gnupg", "2.1.0") != 0) {
    LOG_E() << "gpgme_set_global_flag() with argument 'require-gnupg' failed, "
               "abort...";
    return false;
  }

  // The GnuPG the package ships, where it ships one.
  if (const auto w32spawn_dir = Platform::BundledGnuPGDir(
          GlobalSettingStation::GetInstance().GetAppDir());
      !w32spawn_dir.isEmpty() &&
      gpgme_set_global_flag("w32-inst-dir",
                            w32spawn_dir.toUtf8().constData()) != 0) {
    LOG_E() << "gpgme_set_global_flag() with argument 'w32spawn_dir' failed, "
               "abort...";
    return false;
  }

  if (CheckGpgError(
          gpgme_set_locale(nullptr, LC_CTYPE, setlocale(LC_CTYPE, nullptr))) !=
      GPG_ERR_NO_ERROR) {
    LOG_E() << "gpgme_set_locale() with argument LC_CTYPE failed, abort...";
    return false;
  }

#ifdef LC_MESSAGES
  if (CheckGpgError(gpgme_set_locale(nullptr, LC_MESSAGES,
                                     setlocale(LC_MESSAGES, nullptr))) !=
      GPG_ERR_NO_ERROR) {
    LOG_E() << "gpgme_set_locale() with argument LC_MESSAGES failed, abort...";
    return false;
  }
#endif

  gpgme_ctx_t p_ctx;
  if (CheckGpgError(gpgme_new(&p_ctx)) != GPG_ERR_NO_ERROR) {
    LOG_E() << "gpgme_new() failed, abort...";
    return false;
  }

  // get engine info
  auto* engine_info = gpgme_ctx_get_engine_info(p_ctx);
  if (engine_info == nullptr) {
    LOG_E() << "gpgme_ctx_get_engine_info() failed, abort...";
    gpgme_release(p_ctx);
    return false;
  }

  // Check ENV before running
  bool has_gpgconf = false;
  bool has_openpgp = false;

  while (engine_info != nullptr) {
    // gpgme says "1.0.0" for an engine it could not ask; no version at all is
    // treated the same way.
    if (engine_info->version == nullptr ||
        strcmp(engine_info->version, "1.0.0") == 0) {
      engine_info = engine_info->next;
      continue;
    }

    switch (engine_info->protocol) {
      case GPGME_PROTOCOL_OpenPGP:
        has_openpgp = true;

        Module::UpsertRTValue("core", "gpgme.engine.openpgp", 1);
        Module::UpsertRTValue("core", "gpgme.ctx.app_path",
                              QString(engine_info->file_name));
        Module::UpsertRTValue("core", "gpgme.ctx.gnupg_version",
                              QString(engine_info->version));
        Module::UpsertRTValue(
            "core", "gpgme.ctx.default_database_path",
            QString(engine_info->home_dir == nullptr ? ""
                                                     : engine_info->home_dir));
        break;
      case GPGME_PROTOCOL_CMS:
        Module::UpsertRTValue("core", "gpgme.engine.cms", 1);
        Module::UpsertRTValue("core", "gpgme.ctx.cms_path",
                              QString(engine_info->file_name));

        break;
      case GPGME_PROTOCOL_GPGCONF:
        has_gpgconf = true;

        Module::UpsertRTValue("core", "gpgme.engine.gpgconf", 1);
        Module::UpsertRTValue("core", "gpgme.ctx.gpgconf_path",
                              QString(engine_info->file_name));
        break;
      case GPGME_PROTOCOL_ASSUAN:
      case GPGME_PROTOCOL_G13:
      case GPGME_PROTOCOL_UISERVER:
      case GPGME_PROTOCOL_SPAWN:
      case GPGME_PROTOCOL_DEFAULT:
      case GPGME_PROTOCOL_UNKNOWN:
        break;
    }
    engine_info = engine_info->next;
  }

  // release gpgme context
  gpgme_release(p_ctx);

  const auto gnupg_version = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gpgme.ctx.gnupg_version", QString{"0.0.0"});
  if (!has_gpgconf) {
    LOG_E() << "cannot get gpgconf backend engine, abort...";
    return false;
  }

  if (!has_openpgp) {
    LOG_E() << "cannot get openpgp backend engine, abort...";
    return false;
  }

  // ensure, and check twice: only support gpg > 2.1.0
  if (!(GFCompareSoftwareVersion(gnupg_version, "2.1.0") >= 0)) {
    FLOG_F("gpgme env check failed, abort");
    return false;
  }

  return true;
}
#endif

auto InitGnuPGEnv() -> bool {
  // initialize gpgme
  if (!InitGpgME()) {
    LOG_E() << "Oops, GpgME init failed!"
            << "But don't worry, GpgFrontend will use rPGP engine as fallback.";
    Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateGpgme,
                          -1);
    return false;
  }

  Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateGpgme, 1);

  auto default_gpgconf_path = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gpgme.ctx.gpgconf_path", QString{});
  auto default_gnupg_path = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gpgme.ctx.app_path", QString{});

  LOG_I() << "final gpgconf path: " << default_gpgconf_path;
  LOG_I() << "final gnupg path: " << default_gnupg_path;
  return true;
}

auto BuildOpenPGPContext(int channel, OpenPGPContextInitArgs args) -> bool {
  LOG_D() << "build context for channel: " << channel
          << "db name: " << args.db_name << "db path: " << args.db_path
          << "engine: "
          << (args.engine == OpenPGPEngine::kGNUPG ? "gnupg" : "rpgp")
          << "offline mode: " << args.offline_mode
          << "auto import missing key: " << args.auto_import_missing_key;
  return RunRegisteredRawForward<BuildOpenPGPContextOpTag>(args.engine, channel,
                                                           args);
}

namespace {

/// What every context is built with, from the stored settings: at startup
/// and on every live reload alike, so the two cannot open the same database
/// differently.
auto StoredKeyDatabaseRuntimeOptions() -> KeyDatabaseRuntimeOptions {
  auto settings = GetSettings();

  KeyDatabaseRuntimeOptions options;
  options.offline_mode =
      SettingItems::kForbidAllGnuPGConnection.Read(settings) ||
      qApp->property("GFGnuPGOfflineMode").toBool();
  options.auto_import_missing_key =
      SettingItems::kFetchMissingKeys.Read(settings);
  options.default_engine =
      SettingItems::kDefaultEngine.Read(settings).toUpper();
  options.gnupg_supported = GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG);
  options.rpgp_supported = GetGSS().IsEngineSupported(OpenPGPEngine::kRPGP);
  return options;
}

}  // namespace

auto InitGpgFrontendCore(CoreInitArgs args) -> int {
  InstallKeyDatabaseRuntimeReclaimer();

  // A profile an rPGP-only build has just created says so, for whichever
  // build opens it next.
  if (ProfileSession::Loaded()) {
    auto settings = GetSettings();
    if (RecordDefaultEngineOfNewProfile(
            settings, ProfileSession::Instance().CreatedThisRun(),
            GF_ENGINE_GNUPG != 0)) {
      LOG_I() << "recorded the default engine in the new profile: RPGP";
    }
  }

  // A restart in the same process follows a shutdown that closed them.
  PassphraseService::ReopenPrompts();

  auto& progress = CoreInitProgress::GetInstance();
  progress.Report(CoreInitStage::kCORE, 0.0, CoreInitStep::kSTARTING_UP);

  // check gpgme env
  progress.Report(CoreInitStage::kCORE, 0.3, CoreInitStep::kCHECKING_GNUPG_ENV);
  if (InitGnuPGEnv()) {
    GetGSS().AddSupportedEngine(OpenPGPEngine::kGNUPG);
    Module::UpsertRTValue(Module::kGRTCoreNamespace,
                          Module::GRTEngineKey("gnupg", "version"),
                          Module::RetrieveRTValueTypedOrDefault<>(
                              "core", "gpgme.ctx.gnupg_version", QString{}));
  }

  // check rpgp env, actually rpgp is always integrated and supported, but
  // just in case
  progress.Report(CoreInitStage::kCORE, 0.6,
                  CoreInitStep::kCHECKING_RUST_ENGINE);
  if (HasRustSupport()) {
    // The logger first: the greeting is logged.
    GpgFrontend::Rust::gfr_init_logger();
    GpgFrontend::Rust::gfr_rust_hello();
    LOG_I() << "Rust support detected, rPGP engine is available.";
    LOG_I() << "rPGP engine version: " << RustEngineVersion();

    // Configure the rPGP passphrase cache timeouts (seconds). Defaults mirror
    // gpg-agent: a 10-minute sliding idle window capped by a 2-hour absolute
    // maximum. A ttl of 0 leaves the engine's built-in defaults untouched.
    auto settings = GetSettings();
    ApplyRpgpPasswordCacheSettings(settings);

    // RFC 9106 section 4 parameter choice for the Argon2id S2K used when
    // encrypting with a passphrase. The first recommendation (2 GiB) is the
    // default; memory-constrained machines can select the second (64 MiB).
    auto argon2_profile = SettingItems::kArgon2S2kProfile.Read(settings);
    SetRpgpArgon2S2kParams(RpgpArgon2ParamsOfProfile(argon2_profile));

    GetGSS().AddSupportedEngine(OpenPGPEngine::kRPGP);
    Module::UpsertRTValue(Module::kGRTCoreNamespace,
                          Module::GRTEngineKey("rpgp", "version"),
                          RustEngineVersion());
  }

  // decide gpgconf, gnupg and default home path
  progress.Report(CoreInitStage::kCORE, 0.8, CoreInitStep::kRESOLVING_PATHS);
  if (!InitBasicPath()) {
    LOG_E() << "Oops, Basic Path init failed!"
            << "GpgFrontend cannot start under this situation!";
    Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateCtx, -1);
    CoreSignalStation::GetInstance()->SignalBadOpenPGPEnv(
        BadOpenPGPEnvReason::kBASIC_PATH_INIT_FAILED,
        QCoreApplication::tr("Basic Path Initiation Failed"));
    return -1;
  }

  progress.MarkStageDone(CoreInitStage::kCORE, CoreInitStep::kRESOLVING_PATHS);

  // refresh gpgme backend engine, if gnupg is supported
  progress.Report(CoreInitStage::kENGINE, 0.3,
                  CoreInitStep::kREFRESHING_BACKEND_ENGINE);
#if GF_ENGINE_GNUPG
  if (GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG)) {
    auto gpgconf_path = Module::RetrieveRTValueTypedOrDefault<>(
        "core", "gpgme.ctx.gpgconf_path", QString{});
    auto gnupg_path = Module::RetrieveRTValueTypedOrDefault<>(
        "core", "gpgme.ctx.app_path", QString{});
    auto home_path = Module::RetrieveRTValueTypedOrDefault<>(
        "core", "gpgme.ctx.default_database_path", QString{});

    if (!RefreshGpgMEBackendEngine(gpgconf_path, gnupg_path, home_path)) {
      LOG_E()
          << "Oops, Refresh GpgME Backend Engine failed!"
          << "But don't worry, GpgFrontend will use rPGP engine as fallback.";
      GetGSS().RemoveSupportedEngine(OpenPGPEngine::kGNUPG);
    }
  }
#endif

  // rarely happens, but just in case
  if (!GetGSS().HasSupportedEngine()) {
    LOG_E()
        << "No supported OpenPGP engine detected, GpgFrontend cannot start!";
    Module::UpsertRTValue(Module::kGRTCoreNamespace,
                          Module::kCoreStateOpenPGPEngine, -1);
    CoreSignalStation::GetInstance()->SignalBadOpenPGPEnv(
        BadOpenPGPEnvReason::kNO_SUPPORTED_ENGINE,
        QCoreApplication::tr("No Supported OpenPGP Engine Detected"));
    return -1;
  }

  // Read as a live reload reads them (StoredKeyDatabaseRuntimeOptions()).
  // The user can also explicitly set the default engine to rpgp, even when
  // gnupg is supported.
  const auto options = StoredKeyDatabaseRuntimeOptions();
  const auto forbid_all_gnupg_connection = options.offline_mode;
  const auto auto_import_missing_key = options.auto_import_missing_key;
  const auto& default_engine = options.default_engine;

  LOG_D() << "forbid all gnupg network connection:"
          << forbid_all_gnupg_connection;
  Module::UpsertRTValue(Module::kGRTCoreNamespace,
                        Module::GRTDefaultEngineKey(),
                        default_engine.toLower());

  // unit test mode
  if (args.unit_test_mode) {
    progress.MarkAllDone();
    Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateBasic,
                          1);
    Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateKeyDbs,
                          1);
    CoreSignalStation::GetInstance()->SignalGoodGnupgEnv();
    LOG_I() << "Basic ENV Checking Finished";
    return 0;
  }

  // An empty list is reported below as a bad environment, not asserted on.
  auto key_dbs = GetKeyDatabaseInfoBySettings();

  if (key_dbs.isEmpty()) {
    LOG_E() << "Cannot find any valid key database!"
            << "GpgFrontend cannot start under this situation!";
    Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateCtx, -1);
    CoreSignalStation::GetInstance()->SignalBadOpenPGPEnv(
        BadOpenPGPEnvReason::kNO_VALID_KEY_DATABASE,
        QCoreApplication::tr("No valid Key Database"));
    return -1;
  }

  const auto gnupg_supported = options.gnupg_supported;
  const auto rpgp_supported = options.rpgp_supported;

  // The default database is a choice stored with the list, not whichever one
  // comes first, and it is opened on the handle its place in the list gives
  // it. Recorded before anything is built: the agent decides whether to run
  // scdaemon by asking which handle is the default.
  const auto chosen_index = ChooseDefaultKeyDatabaseIndex(
      key_dbs, GetDefaultKeyDatabaseId(), default_engine, gnupg_supported,
      rpgp_supported);

  // `basic/default_engine` is a statement about the DEFAULT database -- the one
  // every profile derives rather than stores, and the one that setting exists
  // to let a user open with rPGP even where GnuPG is available. It was being
  // applied to whichever database came first instead, which is the same thing
  // only while DEFAULT is usable. The moment it is not -- and
  // SelectUsableKeyDatabases() drops it, which is exactly what an imported
  // profile does while its DEFAULT still names a path on the machine it came
  // from -- the next database moves up into channel 0 and was opened with
  // GnuPG because the setting said so, whatever backend that database was
  // actually written with. An rPGP keyring handed to GnuPG.
  const auto engine_of = [&](int index) {
    return ChooseChannelZeroEngine(key_dbs[index].name,
                                   key_dbs[index].backend_type, default_engine,
                                   gnupg_supported, rpgp_supported);
  };

  // The database whose agent gets the smart cards, with @p index the default.
  const auto smart_cards_index = [=](int index) {
    return ChooseSmartCardKeyDatabaseIndex(key_dbs, index, default_engine,
                                           gnupg_supported, rpgp_supported);
  };

  // Build the default context on @p index; false when it did not open.
  const auto open_as_default = [&](int index, OpenPGPEngine engine) -> bool {
    const auto& key_db = key_dbs[index];
    const auto handle = kGpgFrontendDefaultChannel + index;
    SetDefaultChannelHandle(handle);

    OpenPGPContextInitArgs ctx_args;
    ctx_args.db_id = key_db.id;
    ctx_args.order = index;
    ctx_args.db_name = key_db.name;
    ctx_args.db_path = key_db.path;
    ctx_args.engine = engine;
    ctx_args.smart_cards = smart_cards_index(index) == index;

    ctx_args.offline_mode = forbid_all_gnupg_connection;
    ctx_args.auto_import_missing_key = auto_import_missing_key;

    LOG_I() << "gpgme default context at channel" << handle
            << ", key db name:" << ctx_args.db_name
            << "key db path:" << ctx_args.db_path;

    progress.Report(CoreInitStage::kKEY_DATABASE, 0.0,
                    CoreInitStep::kLOADING_KEY_DATABASE, key_db.name);

    if (!RunRegisteredRawForward<BuildOpenPGPContextOpTag>(engine, handle,
                                                           ctx_args)) {
      LOG_E() << "default key database did not open:" << key_db.name;
      return false;
    }
    if (!GpgKeyRepository::GetInstance(handle).FlushKeyCache()) {
      LOG_E() << "default key database could not list its keys:" << key_db.name;
      return false;
    }
    return true;
  };

  // Left registered as unavailable, as a database that fails after startup
  // is, so the window can say which one did not open.
  const auto give_up_on = [&](int index) {
    const auto& key_db = key_dbs[index];
    const auto handle = kGpgFrontendDefaultChannel + index;
    RegisterChannelHandle(handle, key_db.id, false);
    DescribeChannelHandle(handle, key_db.name, key_db.path, key_db.backend_type,
                          index);
    Module::RemoveRTValue("core", Module::GRTKeyDatabaseListKey(handle));
  };

  const auto chosen_choice = engine_of(chosen_index);
  if (!chosen_choice.ok) {
    LOG_E() << "no usable OpenPGP engine for the default key database!"
            << "GpgFrontend cannot start under this situation!";
    Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateCtx, -1);
    CoreSignalStation::GetInstance()->SignalBadOpenPGPEnv(
        BadOpenPGPEnvReason::kNO_SUPPORTED_ENGINE,
        QCoreApplication::tr("No Supported OpenPGP Engine Detected"));
    return -1;
  }

  LOG_I() << "default openpgp engine:"
          << ConvertOpenPGPEngine2String(chosen_choice.engine);

  progress.Report(CoreInitStage::kENGINE, 0.7,
                  CoreInitStep::kBUILDING_DEFAULT_CONTEXT);

  auto default_index = chosen_index;
  if (!open_as_default(chosen_index, chosen_choice.engine)) {
    // A default that no longer opens -- a folder gone, a database a newer
    // release wrote -- must not keep the application from starting at all,
    // or the settings that could change it are out of reach. Another
    // database stands in for this run; the stored choice is not changed.
    give_up_on(chosen_index);
    default_index = -1;
    for (const auto index : KeyDatabaseFallbackOrder(key_dbs, chosen_index)) {
      const auto choice = engine_of(index);
      if (!choice.ok || key_dbs[index].path.isEmpty() ||
          key_dbs[index].name.isEmpty()) {
        continue;
      }
      if (open_as_default(index, choice.engine)) {
        LOG_W() << "the default key database" << key_dbs[chosen_index].name
                << "did not open; using" << key_dbs[index].name
                << "for this run";
        default_index = index;
        break;
      }
      give_up_on(index);
    }
  }

  if (default_index < 0) {
    LOG_E() << "Init GpgME Default Context failed!"
            << "GpgFrontend cannot start under this situation!";
    Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateCtx, -1);
    // Only rPGP opens the SQLite database, so only it can fail on one a newer
    // release wrote; say so rather than blame permissions or another program.
    const auto& chosen = key_dbs[chosen_index];
    if (chosen_choice.engine == OpenPGPEngine::kRPGP &&
        GFKeyDatabase::IsFromNewerRelease(chosen.path)) {
      CoreSignalStation::GetInstance()->SignalBadOpenPGPEnv(
          BadOpenPGPEnvReason::kKEY_DATABASE_TOO_NEW,
          QDir::toNativeSeparators(chosen.path));
      return -1;
    }
    CoreSignalStation::GetInstance()->SignalBadOpenPGPEnv(
        BadOpenPGPEnvReason::kDEFAULT_CONTEXT_INIT_FAILED,
        QCoreApplication::tr("GpgME Default Context Initiation Failed"));
    return -1;
  }

  const auto& default_key_db_info = key_dbs[default_index];

  Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateCtx, 1);
  progress.MarkStageDone(CoreInitStage::kENGINE,
                         CoreInitStep::kBUILDING_DEFAULT_CONTEXT);

  // Every database counts for the same share of the key-database track, and
  // the default one is simply the first of them. Held in a local because the
  // second task below needs the same denominator.
  const auto key_db_count = static_cast<double>(key_dbs.size());

  progress.Report(CoreInitStage::kKEY_DATABASE, 1.0 / key_db_count,
                  CoreInitStep::kLOADING_KEY_DATABASE,
                  default_key_db_info.name);

  Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateBasic, 1);
  CoreSignalStation::GetInstance()->SignalGoodGnupgEnv();
  LOG_I() << "Basic ENV Checking Finished";

  auto* task = new Thread::Task(
      [=](const DataObjectPtr&) -> int {
        for (int i = 0; i < key_dbs.size(); i++) {
          // The default, and a chosen default that did not open and was
          // passed over: both are settled already.
          if (i == default_index || i == chosen_index) continue;
          const auto& key_db = key_dbs[i];

          // The handle is the database's place in the list, whether or not it
          // opens. Advancing only on success moved every database after a
          // failed one onto the channel the failed one should have had, so
          // the same number meant a different database from one run to the
          // next.
          const auto channel_index = kGpgFrontendDefaultChannel + i;
          const auto give_up = [&]() {
            RegisterChannelHandle(channel_index, key_db.id, false);
            DescribeChannelHandle(channel_index, key_db.name, key_db.path,
                                  key_db.backend_type, i);
            Module::RemoveRTValue("core",
                                  Module::GRTKeyDatabaseListKey(channel_index));
          };

          // Same check for both engines: guarding only GnuPG here meant a
          // database stored as "rpgp" was handed to an engine that might not
          // exist in this build. The same rule as channel 0, so that where a
          // database lands can never change which engine opens it.
          const auto choice =
              ChooseKeyDatabaseEngine(key_db.backend_type, default_engine,
                                      gnupg_supported, rpgp_supported);
          if (!choice.ok) {
            LOG_W() << "no usable engine for key db, left as it is:"
                    << key_db.name
                    << "requested backend:" << key_db.backend_type;
            give_up();
            continue;
          }

          auto key_db_engine = choice.engine;

          if (key_db.path.isEmpty() || key_db.name.isEmpty()) {
            LOG_W() << "invalid key db info, skip, name:" << key_db.name
                    << key_db.path;
            give_up();
            continue;
          }

          CoreInitProgress::GetInstance().Report(
              CoreInitStage::kKEY_DATABASE, i / key_db_count,
              CoreInitStep::kLOADING_KEY_DATABASE, key_db.name);

          auto succ = [=]() -> auto {
            GpgFrontend::OpenPGPContextInitArgs args;

            args.db_id = key_db.id;
            args.order = i;
            args.db_name = key_db.name;
            args.db_path = key_db.path;
            args.engine = key_db_engine;
            args.smart_cards = smart_cards_index(default_index) == i;
            args.offline_mode = forbid_all_gnupg_connection;
            args.auto_import_missing_key = auto_import_missing_key;

            LOG_D() << "new gpgme context, channel" << channel_index
                    << ", key db name" << args.db_name << "key db path"
                    << args.db_path << "";

            return RunRegisteredRawForward<BuildOpenPGPContextOpTag>(
                args.engine, channel_index, args);
          };

          if (!succ()) {
            LOG_E() << "gpgme context init failed, index:" << channel_index;
            give_up();
            continue;
          }

          if (!GpgKeyRepository::GetInstance(channel_index).FlushKeyCache()) {
            LOG_E() << "gpgme context init key cache failed, index:"
                    << channel_index;
            give_up();
            continue;
          }
        }

        Module::UpsertRTValue(Module::kGRTCoreNamespace,
                              Module::kCoreStateKeyDbs, 1);
        CoreInitProgress::GetInstance().MarkStageDone(
            CoreInitStage::kKEY_DATABASE, CoreInitStep::kLOADING_KEY_DATABASE);

        return 0;
      },
      "core_key_dbs_init_task");

  QObject::connect(task, &Thread::Task::SignalTaskEnd, []() {
    LOG_I() << "All Key Database(s) Initialize Finished";
  });

  // start the thread to check ctx and gnupg state
  // it may take a few seconds or minutes
  GpgFrontend::Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_Default)
      ->PostTask(task);

  return 0;
}

namespace {

/// One look at how far the core has got; true once it is fully initialized
/// (or will never be), false while it is still on its way.
auto CheckCoreInitializationOnce() -> bool {
  if (IsCoreShuttingDown()) return true;

  // Said once per stage, not on every look: the looks come every few
  // milliseconds and filled the log while startup waited.
  static std::atomic<int> reported_stage{-1};
  auto waiting_for = [](int stage, const char* what) {
    if (reported_stage.exchange(stage) != stage) {
      LOG_D() << "monitor: waiting for" << what;
    }
    return false;
  };

  int core_init_state = Module::RetrieveRTValueTypedOrDefault<>(
      Module::kGRTCoreNamespace, Module::kCoreStateBasic, 0);
  if (core_init_state < 0) return true;
  if (core_init_state == 0) return waiting_for(0, "the core environment");

  if (!Module::ModuleManager::GetInstance().IsAllModulesRegistered()) {
    return waiting_for(1, "the modules to register");
  }

  int key_db_init_state = Module::RetrieveRTValueTypedOrDefault<>(
      Module::kGRTCoreNamespace, Module::kCoreStateKeyDbs, 0);
  if (key_db_init_state == 0) return waiting_for(2, "the key databases");

  LOG_D() << "monitor: core is fully initialized, sending signal to ui...";
  // Before the RT value, which is what the startup dialog re-reads to close
  // the edge-triggered gap around its own show(). By then the bar must already
  // say 100, or it is left showing a fraction forever.
  CoreInitProgress::GetInstance().MarkAllDone();
  Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateAll, 1);
  CoreSignalStation::GetInstance()->SignalCoreFullyLoaded();
  return true;
}

/// Look once, and look again later by posting a new task rather than by
/// waiting inside this one.
///
/// It used to spin in one task until the core was ready. That task held the
/// external process runner the whole time, and every command posted there --
/// a module running gpgconf, a test running a shell -- waited behind it; were
/// the core never to finish (a module that never registers), they waited
/// forever. Each look is now a short task of its own, so whatever is queued
/// runs in between, and teardown never has a long-running task to join.
///
/// Between looks the runner is free: the next one is a timer on the runner's
/// own loop, not a sleep inside the task, which held up everything posted
/// there by up to the whole delay. The delay grows while startup takes long,
/// so a core that never finishes does not keep the runner waking 66 times a
/// second.
void PostCoreInitializationCheck(int delay_ms) {
  static constexpr int kFirstDelayMs = 15;
  static constexpr int kLongestDelayMs = 250;
  auto* task = new Thread::Task(
      [delay_ms](const DataObjectPtr&) -> int {
        if (CheckCoreInitializationOnce()) return 0;
        const int next =
            std::clamp(delay_ms * 2, kFirstDelayMs, kLongestDelayMs);
        QTimer::singleShot(next,
                           [next]() { PostCoreInitializationCheck(next); });
        return 0;
      },
      "waiting_core_init_task");

  GpgFrontend::Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_External_Process)
      ->PostTask(task);
}

}  // namespace

void StartMonitorCoreInitializationStatus() { PostCoreInitializationCheck(0); }

auto IsCoreShuttingDown() -> bool { return k_core_shutting_down.load(); }

namespace {

/// Where reclaimed channels' engine objects are destroyed. One thread, so they
/// go in the order they were reclaimed, each channel's newest first.
auto ReclaimPool() -> QThreadPool& {
  static QThreadPool pool;
  static std::once_flag once;
  std::call_once(once, []() { pool.setMaxThreadCount(1); });
  return pool;
}

/// How long teardown waits for the task runners and then the reclamations
/// already handed to the pool, together. Below the shutdown watchdog, so a
/// wedged runner is reported here rather than ended by a forced exit.
constexpr int kTeardownDrainTimeoutMs = 6000;

/// How long teardown waits for a key database apply to finish its folder
/// moves. A move stops waiting for its folder once shutdown begins, so what
/// is left is a rename and the stored list being written.
constexpr int kTeardownApplyWaitMs = 5000;

}  // namespace

void DestroyGpgFrontendCore() {
  // Mark teardown as in progress before touching anything. Background
  // subsystems check this so they do not spawn new work (e.g. the
  // DataObjectOperator GC task) that could outlive the singleton storage we
  // are about to destroy.
  k_core_shutting_down.store(true);

  // A key database apply still moving a folder finishes first: ending now
  // would leave the stored list naming a folder that is not there yet, and a
  // successor started right after this one would open it mid-move. The apply
  // stops waiting for work on a folder once shutdown has begun, and it may be
  // asking this thread to put an entry back, which is why the calls posted
  // here are run while waiting.
  std::unique_lock<std::mutex> apply_lock(g_key_db_apply_lock, std::defer_lock);
  {
    const QDeadlineTimer apply_deadline(kTeardownApplyWaitMs);
    auto* app = QCoreApplication::instance();
    const bool on_app_thread =
        app != nullptr && QThread::currentThread() == app->thread();
    while (!apply_lock.try_lock()) {
      if (apply_deadline.hasExpired()) {
        LOG_W() << "a key database apply is still running at exit";
        break;
      }
      if (on_app_thread) {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
      }
      QThread::msleep(10);
    }
  }

  // An operation still running would hold its runner past the stop below:
  // asked to end now, on every channel that exists.
  for (const auto channel : OpenPGPContext::GetAllChannelId()) {
    RequestCancelGpgOperation(channel);
  }

  // stop all task runner
  qDebug() << "Stopping all task runner...";
  const QDeadlineTimer drain(kTeardownDrainTimeoutMs);
  const bool runners_stopped =
      Thread::TaskRunnerGetter::GetInstance().StopAllTaskRunner(
          static_cast<int>(drain.remainingTime()));

  // Reclamations already handed off finish before the storages they came out
  // of go; no new ones start once shutting down.
  qDebug() << "Waiting for reclaimed key database channels...";
  const bool reclaimed =
      ReclaimPool().waitForDone(static_cast<int>(drain.remainingTime()));

  qDebug() << "Flushing all cache storage...";

  CacheManager::GetInstance().FlushCacheStorage();

  // Remove the short links handed to gnupg before the store that owns them
  // goes. Explicit rather than destructor-driven: teardown ordering here is
  // already delicate, and a link outliving the run it belongs to is litter.
#if GF_ENGINE_GNUPG
  qDebug() << "Releasing gnupg home links...";
  GnuPGHomeLinkStore::GetInstance().ReleaseAll();
#endif

  // A runner or a reclamation still working would go on using the
  // singletons: left to process exit rather than freed under it.
  if (!runners_stopped || !reclaimed) {
    LOG_W() << "work is still running at exit; singletons are left to the "
               "operating system instead of being destroyed under it";
    // Released, not merely skipped: the collection is owned by a static whose
    // destructor would otherwise free it at exit, under the very threads
    // this is waiting out.
    SingletonStorageCollection::Abandon();
    return;
  }

  // destroy all singleton objects
  qDebug() << "Destroying all singleton objects...";
  SingletonStorageCollection::Destroy();
}

// -----------------------------------------------------------------------------
// Applying the key database configuration without a restart.
// -----------------------------------------------------------------------------

namespace {

/// How long a folder move waits for the work on it to finish.
constexpr int kKeyDatabaseMoveWaitMs = 15000;

/// What the stored configuration is right now, as far as a Runtime cares: the
/// list, and the settings every context is built with. Compared before
/// publishing, so a candidate built from a configuration that has since
/// changed is never put in use.
auto StoredKeyDatabaseConfigurationDigest() -> QByteArray {
  QCryptographicHash hash(QCryptographicHash::Sha256);
  hash.addData(
      QJsonDocument(
          KeyDatabaseListSO(SettingsObject(kKeyDatabaseListObject)).ToJson())
          .toJson(QJsonDocument::Compact));

  auto settings = GetSettings();
  hash.addData(QByteArray::number(
      SettingItems::kForbidAllGnuPGConnection.Read(settings) ? 1 : 0));
  hash.addData(QByteArray::number(
      SettingItems::kFetchMissingKeys.Read(settings) ? 1 : 0));
  hash.addData(SettingItems::kDefaultEngine.Read(settings).toUpper().toUtf8());
  return hash.result();
}

/// Put a moved database's stored entry back the way it was, when its folder
/// could not be moved. Leaves the list alone if the entry has meanwhile been
/// changed by someone else.
void RevertKeyDatabaseMoveHere(const KeyDatabaseMove& move);

void RevertKeyDatabaseMove(const KeyDatabaseMove& move) {
  // On the GUI thread, where the list is otherwise read and written: a
  // SettingsObject writes when it is destroyed, so a read-modify-write here
  // and one there would each overwrite the other's change.
  auto* app = QCoreApplication::instance();
  if (app != nullptr && QThread::currentThread() != app->thread() &&
      !IsCoreShuttingDown()) {
    QMetaObject::invokeMethod(
        app, [move]() { RevertKeyDatabaseMoveHere(move); },
        Qt::BlockingQueuedConnection);
    return;
  }
  RevertKeyDatabaseMoveHere(move);
}

void RevertKeyDatabaseMoveHere(const KeyDatabaseMove& move) {
  auto so = SettingsObject(kKeyDatabaseListObject);
  if (so.LoadFailed()) return;

  auto list = KeyDatabaseListSO(so);
  for (auto& item : list.key_databases) {
    if (item.id != move.database_id) continue;
    LOG_W() << "restoring key database" << item.name << "to"
            << move.old_stored_path;
    item.name = move.old_name;
    item.path = move.old_stored_path;
    const auto lock = LockKeyDatabaseListWrites();
    if (so.Store(list.ToJson())) so.Commit();
    return;
  }
}

/// Carry out one folder move once nothing has the folder open.
void PerformKeyDatabaseMove(const KeyDatabaseMove& move,
                            KeyDatabaseApplyResult& result,
                            QSet<QString>& closed_in_use) {
  LOG_I() << "moving key database folder:" << move.from << "->" << move.to;

  // No new work resolves onto the folder from here on, whichever Runtime it
  // asks through. Work already holding it runs on and is waited for below.
  const auto in_use = CurrentRuntimeGeneration();
  const auto retired = RetireChannelsAtLocation(move.from);
  for (const auto handle : retired) {
    const auto info = LookupChannelHandle(handle);
    if (info.generation == in_use && !info.database_id.isEmpty()) {
      closed_in_use.insert(info.database_id);
    }
  }
  if (!retired.isEmpty()) {
    emit CoreSignalStation::GetInstance() -> SignalKeyDatabaseChannelsRetired();
  }

  QElapsedTimer timer;
  timer.start();
  while (IsKeyDatabaseLocationInUse(move.from)) {
    // Teardown waits for this apply; it does not wait out the whole bound.
    if (timer.elapsed() > kKeyDatabaseMoveWaitMs || IsCoreShuttingDown()) {
      LOG_W() << "key database folder still in use, not moving it:"
              << move.from;
      result.errors.append(
          QCoreApplication::tr(
              "The key database \"%1\" was still in use, so its folder was not "
              "renamed. It keeps its previous name.")
              .arg(move.old_name));
      RevertKeyDatabaseMove(move);
      return;
    }
    QThread::msleep(20);
  }

  // An empty folder at the target can only have been made by resolving the
  // new path before the move; it holds nothing and is in the way.
  if (QFileInfo(move.to).isDir()) QDir().rmdir(move.to);

  if (!QDir().rename(move.from, move.to)) {
    LOG_W() << "failed to move key database folder:" << move.from << "->"
            << move.to;
    result.errors.append(
        QCoreApplication::tr("The folder of the key database \"%1\" could not "
                             "be renamed. It keeps its previous name.")
            .arg(move.old_name));
    RevertKeyDatabaseMove(move);
  }
}

/// Build a Runtime from the stored configuration.
auto BuildCandidateRuntime(KeyDatabaseApplyResult& result)
    -> KeyDatabaseRuntimeCandidate {
  const auto options = StoredKeyDatabaseRuntimeOptions();
  const auto key_dbs = GetKeyDatabaseInfoBySettings();
  const auto default_id = GetDefaultKeyDatabaseId();

  // As at startup.
  const auto default_index = ChooseDefaultKeyDatabaseIndex(
      key_dbs, default_id, options.default_engine, options.gnupg_supported,
      options.rpgp_supported);

  return PrepareKeyDatabaseRuntime(key_dbs, default_index, options, result);
}

/// Open @p key_db on a fresh handle of @p generation.
///
/// @return the handle, or -1 when it did not open; the handle is then
/// registered as unavailable, so the databases after it keep their places
auto OpenKeyDatabaseOnFreshHandle(const KeyDatabaseInfo& key_db, int order,
                                  bool is_default, bool smart_cards,
                                  int generation,
                                  const KeyDatabaseRuntimeOptions& options)
    -> int {
  const auto handle = AllocateChannelHandle();
  const auto choice =
      is_default ? ChooseChannelZeroEngine(
                       key_db.name, key_db.backend_type, options.default_engine,
                       options.gnupg_supported, options.rpgp_supported)
                 : ChooseKeyDatabaseEngine(
                       key_db.backend_type, options.default_engine,
                       options.gnupg_supported, options.rpgp_supported);

  if (choice.ok && !key_db.path.isEmpty() && !key_db.name.isEmpty()) {
    OpenPGPContextInitArgs args;
    args.db_id = key_db.id;
    args.db_name = key_db.name;
    args.db_path = key_db.path;
    args.engine = choice.engine;
    args.generation = generation;
    args.order = order;
    args.smart_cards = smart_cards;
    args.offline_mode = options.offline_mode;
    args.auto_import_missing_key = options.auto_import_missing_key;

    if (RunRegisteredRawForward<BuildOpenPGPContextOpTag>(args.engine, handle,
                                                          args) &&
        GpgKeyRepository::GetInstance(handle).FlushKeyCache()) {
      return handle;
    }
  }

  LOG_W() << "key database did not open:" << key_db.name
          << "generation:" << generation;
  RegisterChannelHandle(handle, key_db.id, false, generation);
  DescribeChannelHandle(handle, key_db.name, key_db.path, key_db.backend_type,
                        order);
  return -1;
}

/// Open again, in the Runtime in use, the databases a folder move closed in it
/// when no new Runtime is coming to take them up: from where the stored list
/// now says they are, which is the new folder after a move and the old one
/// after a move that was undone.
void ReopenKeyDatabasesInUse(const QSet<QString>& ids,
                             KeyDatabaseApplyResult& result) {
  if (ids.isEmpty()) return;

  const auto generation = CurrentRuntimeGeneration();
  const auto options = StoredKeyDatabaseRuntimeOptions();
  const auto default_id =
      LookupChannelHandle(DefaultChannelHandle()).database_id;
  const auto key_dbs = GetKeyDatabaseInfoBySettings();

  const auto default_at =
      std::find_if(key_dbs.begin(), key_dbs.end(),
                   [&](const auto& key_db) { return key_db.id == default_id; });
  const auto smart_cards_index = ChooseSmartCardKeyDatabaseIndex(
      key_dbs, static_cast<int>(default_at - key_dbs.begin()),
      options.default_engine, options.gnupg_supported, options.rpgp_supported);

  int default_handle = -1;
  bool reopened = false;
  for (int i = 0; i < key_dbs.size(); i++) {
    const auto& key_db = key_dbs[i];
    if (!ids.contains(key_db.id)) continue;

    const auto is_default = key_db.id == default_id;
    const auto handle = OpenKeyDatabaseOnFreshHandle(
        key_db, i, is_default, i == smart_cards_index, generation, options);
    if (handle < 0) {
      result.unavailable.append(KeyDatabaseDisplayName(key_db.id, key_db.name));
      continue;
    }
    if (is_default) default_handle = handle;
    reopened = true;
  }
  if (!reopened) return;

  // Same generation: nothing else is retired, only the default may move.
  if (default_handle >= 0) {
    PublishRuntimeGeneration(generation, default_handle);
  }
  PublishRuntimeToRegisterTable();
  LOG_I() << "reopened key databases closed by a move, generation:"
          << generation;
  emit CoreSignalStation::GetInstance()
      -> SignalKeyDatabaseRuntimePublished(generation, generation);
}

}  // namespace

auto PrepareKeyDatabaseRuntime(const QList<KeyDatabaseInfo>& key_dbs,
                               int default_index,
                               const KeyDatabaseRuntimeOptions& options,
                               KeyDatabaseApplyResult& result)
    -> KeyDatabaseRuntimeCandidate {
  KeyDatabaseRuntimeCandidate candidate;
  candidate.generation = AllocateRuntimeGeneration();
  const auto smart_cards_index = ChooseSmartCardKeyDatabaseIndex(
      key_dbs, default_index, options.default_engine, options.gnupg_supported,
      options.rpgp_supported);

  for (int i = 0; i < key_dbs.size(); i++) {
    const auto& key_db = key_dbs[i];
    const auto is_default = i == default_index;

    const auto handle = OpenKeyDatabaseOnFreshHandle(
        key_db, i, is_default, i == smart_cards_index, candidate.generation,
        options);
    if (handle >= 0) {
      if (is_default) candidate.default_handle = handle;
      continue;
    }

    // Shown to the user, under the name the user knows it by.
    const auto shown = KeyDatabaseDisplayName(key_db.id, key_db.name);
    result.unavailable.append(shown);
    const auto missing = MissingKeyDatabaseEngine(
        key_db.backend_type, options.gnupg_supported, options.rpgp_supported);
    if (!missing.isEmpty() && !is_default) {
      result.errors.append(
          QCoreApplication::tr("\"%1\" uses %2, which is not available. It "
                               "was left as it is.")
              .arg(shown, missing));
    }
    if (is_default) {
      result.errors.append(
          QCoreApplication::tr("The default key database \"%1\" could not be "
                               "opened.")
              .arg(shown));
      return candidate;
    }
  }

  candidate.ok = candidate.default_handle >= 0;
  if (!candidate.ok) {
    result.errors.append(
        QCoreApplication::tr("No key database could be opened."));
  }
  return candidate;
}

void InstallKeyDatabaseRuntimeReclaimer() {
  SetRetiredChannelReclaimer([](int handle) {
    auto reclaim = [handle]() {
      // Taken off the channel here, on the GUI thread every widget reads
      // engine objects from, so no such read is in the middle of one. Destroyed
      // elsewhere: closing a database and stopping its agent takes seconds.
      auto objects = std::make_shared<std::vector<ChannelObjectPtr>>(
          TakeEngineScopedChannel(handle));
#ifdef HAS_RUST_SUPPORT
      Rust::gfr_set_channel_cache_scope(handle, nullptr);
      SetChannelPasswordFetcher(handle, {});
#endif
      ReclaimPool().start([handle, objects]() {
        const auto released = objects->size();
        // Newest first: a dependent goes before what it uses.
        for (auto& object : *objects) object.reset();
        MarkChannelReclaimed(handle);
        LOG_D() << "reclaimed retired channel" << handle
                << "objects:" << released;
        if (!IsCoreShuttingDown()) {
          emit CoreSignalStation::GetInstance()
              -> SignalKeyDatabaseChannelReleased(handle);
        }
        // Looked up again between the taking and now: built afresh, and
        // missed by the reclamation already under way.
        if (HasEngineScopedObjects(handle)) {
          ReclaimChannelAgainIfReclaimed(handle);
        }
      });
    };

    //
    // Never during teardown: the last lease may drop on a worker thread that
    // outlived its runner's stop, while the GUI thread is destroying the very
    // storages a reclamation would reach into. Destroy() frees them anyway.
    if (IsCoreShuttingDown()) return;
    if (auto* app = QCoreApplication::instance(); app != nullptr) {
      QMetaObject::invokeMethod(app, reclaim, Qt::QueuedConnection);
    } else {
      reclaim();
    }
  });
}

auto DeleteRecycledKeyDatabase(const QString& app_data_path,
                               const QString& path,
                               const QStringList& extra_referenced)
    -> KeyDatabaseDeleteResult {
  // No Runtime is built while this runs, so nothing can come to name the
  // folder between the checks below and the removal.
  const auto lock = LockKeyDatabaseApply();

  KeyDatabaseDeleteResult result;
  const auto refuse = [&](const QString& reason) -> KeyDatabaseDeleteResult {
    LOG_W() << "refusing to delete key database folder:" << path << reason;
    result.error = reason;
    return result;
  };

  if (!lock.owns_lock()) {
    return refuse(
        QCoreApplication::tr("GpgFrontend is closing. Try again later."));
  }

  const QFileInfo target(path);
  if (target.isSymLink() || target.isJunction()) {
    return refuse(QCoreApplication::tr(
        "This is a link to a folder elsewhere, not a key database folder."));
  }
  if (!target.isDir()) {
    return refuse(QCoreApplication::tr("The folder is no longer there."));
  }

  const auto dbs_root =
      QFileInfo(QDir::cleanPath(app_data_path + "/dbs")).canonicalFilePath();
  const auto canonical = target.canonicalFilePath();
  if (app_data_path.isEmpty() || dbs_root.isEmpty() || canonical.isEmpty() ||
      canonical == dbs_root ||
      QFileInfo(canonical).absolutePath() != dbs_root ||
      IsReservedKeyDatabaseName(QFileInfo(canonical).fileName())) {
    return refuse(QCoreApplication::tr(
        "Only a folder directly inside the profile's key database folder can "
        "be deleted here."));
  }

  QStringList referenced = extra_referenced;
  const QDir app_dir(GlobalSettingStation::GetInstance().GetAppDir());
  for (const auto& item : LoadKeyDatabaseList()) {
    referenced.append(ExpandKeyDatabasePath(app_dir, item.path));
  }
  for (const auto& move : PendingKeyDatabaseMoves()) {
    referenced.append(move.from);
    referenced.append(move.to);
  }
  // Inside it, or holding it, counts too: the removal takes either along.
  for (const auto& other : referenced) {
    if (!other.isEmpty() && KeyDatabaseLocationsOverlap(other, canonical)) {
      return refuse(QCoreApplication::tr(
          "The current configuration still refers to this folder."));
    }
  }

  const auto reservation = ReserveKeyDatabaseLocationForDeletion(canonical);
  if (reservation == nullptr) {
    return refuse(QCoreApplication::tr(
        "The folder is still in use, here or in another GpgFrontend window. "
        "Close it there and try again."));
  }
  // The same question for every other GpgFrontend process: a profile may
  // refer to this folder from outside. Held until the folder is gone, so no
  // other process starts to open it halfway through.
  const auto elsewhere = KeyDatabaseFolderLock::HoldForDeletion(
      KeyDatabasePhysicalLocation(canonical));
  if (elsewhere.status == KeyDatabaseFolderLockStatus::kBUSY) {
    return refuse(QCoreApplication::tr(
        "The folder is still in use, here or in another GpgFrontend window. "
        "Close it there and try again."));
  }

  LOG_I() << "deleting key database folder permanently:" << canonical;
#ifdef HAS_RUST_SUPPORT
  // Named while the folder is still there to be resolved. Forgotten whether
  // or not every file goes: what is left is no key database to unlock.
  const auto cache_scope = RpgpPasswordCacheScope(canonical);
  const auto forget_passphrases = qScopeGuard(
      [&cache_scope]() { ForgetRpgpPasswordCacheScope(cache_scope); });
#endif
  const auto failed = RemoveTreeWithoutFollowingLinks(canonical);
  if (failed.isEmpty()) {
    result.deleted = true;
    return result;
  }

  for (const auto& entry : failed) {
    LOG_W() << "could not remove from deleted key database folder:" << entry;
  }
  result.partial = true;
  result.error =
      QCoreApplication::tr(
          "Some files in the folder could not be deleted, so it is still "
          "there with part of its contents. What is left may no longer be "
          "usable as a key database.") +
      "\n\n" + QDir::toNativeSeparators(failed.first());
  return result;
}

auto ApplyKeyDatabaseRuntime(const QList<KeyDatabaseMove>& moves)
    -> KeyDatabaseApplyResult {
  const auto lock = LockKeyDatabaseApply();

  KeyDatabaseApplyResult result;
  result.from_generation = CurrentRuntimeGeneration();
  if (!lock.owns_lock()) return result;

  // The databases the moves closed in the Runtime in use, for when no new
  // Runtime comes to take them up.
  QSet<QString> closed_in_use;
  for (const auto& move : moves) {
    PerformKeyDatabaseMove(move, result, closed_in_use);
    ForgetPendingKeyDatabaseMove(move.database_id);
  }

  // Teardown is waiting for this apply: the stored list already names where
  // every folder now is, and the next start builds from it.
  if (IsCoreShuttingDown()) {
    LOG_I() << "core is shutting down, not building a new key database "
               "runtime";
    return result;
  }

  // What the moves reported stays; what a discarded candidate reported goes
  // with it.
  const auto move_errors = result.errors.size();

  // Settings saved again while a candidate was being built make it obsolete.
  // Built again from the newer configuration a bounded number of times rather
  // than chasing a configuration that keeps changing.
  for (int attempt = 0; attempt < 3; ++attempt) {
    // Taken before building: the configuration the candidate is built from is
    // the one it is checked against once it is ready.
    const auto digest = StoredKeyDatabaseConfigurationDigest();
    auto candidate = BuildCandidateRuntime(result);

    if (!candidate.ok) {
      RetireRuntimeGeneration(candidate.generation);
      // A folder moved for this apply had its channels retired; with no new
      // Runtime to take it up, it is opened again in the one in use.
      ReopenKeyDatabasesInUse(closed_in_use, result);
      return result;
    }

    if (attempt < 2 && digest != StoredKeyDatabaseConfigurationDigest()) {
      LOG_I() << "key database configuration changed while building, "
                 "building again";
      RetireRuntimeGeneration(candidate.generation);
      result.unavailable.clear();
      result.errors.resize(move_errors);
      continue;
    }

    PublishRuntimeGeneration(candidate.generation, candidate.default_handle);
    PublishRuntimeToRegisterTable();
    Module::UpsertRTValue(
        Module::kGRTCoreNamespace, Module::GRTDefaultEngineKey(),
        SettingItems::kDefaultEngine.Read(GetSettings()).toLower());

    result.published = true;
    result.to_generation = candidate.generation;

    LOG_I() << "key database runtime published, generation:"
            << result.from_generation << "->" << result.to_generation;

    emit CoreSignalStation::GetInstance() -> SignalKeyDatabaseRuntimePublished(
        result.from_generation, result.to_generation);
    Module::TriggerEvent(
        "KEY_DATABASES_RELOADED",
        {{"from_generation", GFBuffer{QString::number(result.from_generation)}},
         {"to_generation", GFBuffer{QString::number(result.to_generation)}}});
    return result;
  }

  return result;
}

auto KeyDatabaseFallbackOrder(const QList<KeyDatabaseInfo>& key_dbs,
                              int failed_index) -> QList<int> {
  QList<int> order;
  // The built-in database first: it is the one every profile has.
  for (int i = 0; i < key_dbs.size(); i++) {
    if (i != failed_index &&
        key_dbs[i].id == QLatin1StringView(kDefaultKeyDatabaseId)) {
      order.append(i);
    }
  }
  for (int i = 0; i < key_dbs.size(); i++) {
    if (i != failed_index && !order.contains(i)) order.append(i);
  }
  return order;
}

auto CaptureKeyDatabaseConfiguration() -> KeyDatabaseConfiguration {
  KeyDatabaseConfiguration configuration;
  auto so = SettingsObject(kKeyDatabaseListObject);
  if (so.LoadFailed()) return configuration;

  configuration.list = KeyDatabaseListSO(so).ToJson();
  configuration.default_engine =
      SettingItems::kDefaultEngine.Read(GetSettings());
  configuration.valid = true;
  return configuration;
}

auto RestoreKeyDatabaseConfiguration(
    const KeyDatabaseConfiguration& configuration,
    const QList<KeyDatabaseMove>& moves) -> bool {
  if (!configuration.valid) return false;

  auto so = SettingsObject(kKeyDatabaseListObject);
  if (so.LoadFailed()) return false;

  auto restored = KeyDatabaseListSO(configuration.list);

  // A folder moved for the failed apply stays where it went: the entry keeps
  // the name and path the stored list gave it after the move, which is the
  // old one again when the move was given up.
  const auto now = KeyDatabaseListSO(so);
  for (const auto& move : moves) {
    for (const auto& current : now.key_databases) {
      if (current.id != move.database_id) continue;
      for (auto& item : restored.key_databases) {
        if (item.id != move.database_id) continue;
        item.name = current.name;
        item.path = current.path;
      }
    }
  }

  LOG_W() << "putting the key database configuration back as it was";
  {
    const auto lock = LockKeyDatabaseListWrites();
    if (!so.Store(restored.ToJson()) || !so.Commit()) return false;
  }

  auto settings = GetSettings();
  if (SettingItems::kDefaultEngine.Read(settings) !=
      configuration.default_engine) {
    SettingItems::kDefaultEngine.Write(settings, configuration.default_engine);
  }
  return true;
}

}  // namespace GpgFrontend