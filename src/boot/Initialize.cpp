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

#include "boot/Initialize.h"

#include <sodium.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

#include "core/GFCoreInit.h"
#include "core/GFCoreLog.h"
#include "core/function/CoreSignalStation.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/PassphraseService.h"
#include "core/function/rpgp/PasswordFetcher.h"
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgAdvancedOperator.h"
#endif
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/ModuleInit.h"
#include "core/module/ModuleManager.h"
#include "core/profile/ProfileLoader.h"
#include "core/profile/ProfileSession.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/BuildInfoUtils.h"
#include "core/utils/CommonUtils.h"
#include "plat/common/PlatformCardTransport.h"
#include "plat/common/PlatformSecretStore.h"

// boot
#include "boot/BootLog.h"

namespace GpgFrontend {

auto PreInit(const BootCxtWPtr &p_ctx) -> bool {
  BootCxtSPtr ctx = p_ctx.lock();
  if (ctx == nullptr) return false;

  auto *app = qApp;

  const int resolved_capacity =
      app->property(kAppPropLogRingBufferCapacity).toInt();
  const int ring_capacity =
      resolved_capacity > 0 ? resolved_capacity
                            : SettingItems::kLogRingBufferCapacity.Default();

  GFLogManager::Instance().InitRingBuffer(ring_capacity);
  qInstallMessageHandler(GFMessageHandler);

  if (sodium_init() < 0) {
    qCritical() << "Failed to initialize libsodium.";

    ctx->fatal_error = QString(
        "Failed to initialize libsodium.\n"
        "Secure random generation and local encryption are not "
        "available.");
    return false;
  }

  // The resolved level, `--log-level` included. Through the same applier the
  // flag used, so the Qt filter rules, the C++ level and RUST_LOG cannot drift
  // apart depending on which layer the level happened to come from.
  ApplyLogLevel(app->property(kAppPropLogLevel).toInt());

#ifdef RELEASE
  qSetMessagePattern(
      "[%{time yyyyMMdd h:mm:ss.zzz}] [%{category}] "
      "[%{if-debug}D%{endif}%{if-info}I%{endif}%{if-warning}W%{endif}%{if-"
      "critical}C%{endif}%{if-fatal}F%{endif}] [%{threadid}] - "
      "%{message}");
#else
  qSetMessagePattern(
      "[%{time yyyyMMdd h:mm:ss.zzz}] [%{category}] "
      "[%{if-debug}D%{endif}%{if-info}I%{endif}%{if-warning}W%{endif}%{if-"
      "critical}C%{endif}%{if-fatal}F%{endif}] [%{threadid}] %{file}:%{line} - "
      "%{message}");
#endif

  return true;
}

auto OpenProfile(const BootCxtWPtr &p_ctx,
                 const QSharedPointer<Profile> &profile,
                 ProfileLoaderDelegate &delegate) -> bool {
  BootCxtSPtr ctx = p_ctx.lock();
  if (ctx == nullptr) return false;

  // Everything below this line is keyed by the profile: its settings, its log
  // directory, its key material. So the profile is mounted first (the lock
  // taken, a package extracted), and only then is anything read.
  ProfileLoader loader(profile, &delegate);
  if (!loader.Mount(GetAppProfileSchemaVersion())) return false;

  ctx->LoadEnvProperties();

  // do some early init, now that the log has somewhere to write and the
  // properties it reads have been resolved against the right profile
  if (!PreInit(ctx)) return false;

  // After PreInit(), whose handler is what puts it into the ring buffer and
  // from there into the file log.
  ctx->LogEnvProperties();

  // Installed before anything reports environment information, so that it can
  // name the credential store. Safe this early: on every platform this only
  // loads a library and registers, never probing the store, so it cannot raise
  // a keyring unlock prompt from a command that just prints to stdout.
  InstallPlatformSecretStore();
  // Registered only: no reader is looked at before a card is needed.
  InstallPlatformCardTransport();

  // The compatibility gate, the migrations and the key set. Everything that
  // needs a human goes through the delegate.
  const auto secure_level = SecureLevelFromApp();
  return loader.Open(GetAppProfileSchemaVersion(), secure_level >= 3);
}

void InitGlobalPathEnv() {
  // A deep restart starts the next instance with this process's environment.
  // What an earlier instance put there from its settings is taken back out
  // first, so a setting switched off since then is off in the successor too,
  // and the custom directory is not put in front of PATH once per restart.
  if (qEnvironmentVariableIsSet(kEnvPathPrepended)) {
    const auto prefix =
        qgetenv(kEnvPathPrepended) + QString(QDir::listSeparator()).toLatin1();
    const auto path_value = qgetenv("PATH");
    if (path_value.startsWith(prefix)) {
      qputenv("PATH", path_value.mid(prefix.size()));
    }
    qunsetenv(kEnvPathPrepended);
  }
  if (qEnvironmentVariableIsSet(kEnvGpgmeDebugFromSetting)) {
    qunsetenv("GPGME_DEBUG");
    qunsetenv(kEnvGpgmeDebugFromSetting);
  }

  // read settings
  bool use_custom_gnupg_install_path =
      SettingItems::kUseCustomGnuPGInstallPath.Read(GetSettings());

  auto custom_gnupg_install_path =
      SettingItems::kCustomGnuPGInstallPath.Read(GetSettings());

  // add custom gnupg install path into env $PATH
  if (use_custom_gnupg_install_path && !custom_gnupg_install_path.isEmpty()) {
    const auto path_value = qEnvironmentVariable("PATH");
    const auto entry = QDir::toNativeSeparators(
        QDir(custom_gnupg_install_path).absolutePath());
    const auto modified = entry + QDir::listSeparator() + path_value;

    // Written in the local 8-bit encoding the C library reads it in. A PATH
    // that cannot be said in it is left alone rather than written back
    // damaged, for this process and every program it starts.
    const auto encoded = modified.toLocal8Bit();
    if (QString::fromLocal8Bit(encoded) == modified) {
      qputenv("PATH", encoded);
      qputenv(kEnvPathPrepended, entry.toLocal8Bit());
    } else {
      qWarning() << "the custom gnupg path cannot be added to PATH in the "
                    "system encoding";
    }
  }

  // Asked for in the GnuPG settings. Written beside the application's own log
  // in the profile, never into whatever the working directory happens to be,
  // and started afresh once it has grown past 32 MiB (the previous one kept as
  // gpgme.log.1).
  if (SettingItems::kEnableGpgmeDebugLog.Read(GetSettings())) {
    const auto log_dir = GlobalSettingStation::GetInstance().GetAppLogPath();
    if (!log_dir.isEmpty() && QDir().mkpath(log_dir)) {
      const auto log_path = QDir(log_dir).filePath("gpgme.log");
      constexpr qint64 kGpgmeLogLimit = 32LL * 1024 * 1024;
      if (QFileInfo(log_path).size() > kGpgmeLogLimit) {
        QFile::remove(log_path + ".1");
        QFile::rename(log_path, log_path + ".1");
      }
      // GPGME splits "level<sep>file" at its path separator, ';' on Windows
      // (where a path holds ':') and ':' elsewhere: QDir::listSeparator().
      qputenv("GPGME_DEBUG", QByteArray::number(9) +
                                 QString(QDir::listSeparator()).toLatin1() +
                                 QFile::encodeName(log_path));
      qputenv(kEnvGpgmeDebugFromSetting, "1");
    }
  }
}

void InitGpgFrontendCoreAsync(CoreInitArgs core_init_args) {
  // initialize global register table of init state
  Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateGpgme, 0);
  Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateCtx, 0);
  Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateBasic, 0);
  Module::UpsertRTValue(Module::kGRTCoreNamespace, Module::kCoreStateAll, 0);

  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_Default)
      ->PostTask(new Thread::Task(
          [core_init_args](DataObjectPtr) -> int {
            // then load core
            if (InitGpgFrontendCore(core_init_args) != 0) {
              Module::UpsertRTValue(Module::kGRTCoreNamespace,
                                    Module::kCoreStateBasic, -1);
              QTextStream(stdout)
                  << "Fatal: InitGpgFrontendCore() Failed" << Qt::endl;
            };
            return 0;
          },
          "core_init_task"));
}

void InitGlobalBasicEnv(const BootCxtWPtr &p_ctx,
                        const std::function<void()> &before_core) {
  BootCxtSPtr ctx = p_ctx.lock();
  if (ctx == nullptr) return;

  // Start rotating file logging as early as possible. The settings station
  // constructs on first access and creates the log directory, so from here on
  // the whole startup sequence -- including failures that leave the app stuck
  // on the loading screen -- is persisted to disk for later diagnosis (the
  // ring buffer's earlier entries are flushed in by InitFileLogger). Skipped
  // under the unit-test runner to avoid writing into the log directory.
  if (!ctx->unit_test_mode) {
    GFLogManager::Instance().InitFileLogger(
        GlobalSettingStation::GetInstance().GetAppLogPath());
  }

  // change path to search for related
  InitGlobalPathEnv();

  // should load module system first
  Module::ModuleInitArgs module_init_args;
  Module::LoadGpgFrontendModules(module_init_args);

  // Published before anything can listen: fatal environment signals turn into a
  // modal dialog that ends the application, which under the test runner would
  // stop a test run in the middle. Written on both paths so the value is never
  // merely absent.
  Module::UpsertRTValue(Module::kGRTCoreNamespace,
                        Module::kCoreStateUnitTestMode,
                        ctx->unit_test_mode ? 1 : 0);

  // then whatever the program needs in place before the core starts, such as
  // the desktop's preloaded interface
  if (before_core) before_core();

  CoreInitArgs core_init_args;
  core_init_args.gather_external_gnupg_info = ctx->gather_external_gnupg_info;
  core_init_args.unit_test_mode = ctx->unit_test_mode;

  InitGpgFrontendCoreAsync(core_init_args);

  // monitor
  StartMonitorCoreInitializationStatus();
}

/**
 * @brief setup the locale and load the translations
 *
 */
void InitLocale() {
  // get the instance of the GlobalSettingStation
  auto settings = GpgFrontend::GetSettings();

  // read from settings file
  auto lang = SettingItems::kLanguage.Read(settings);
  qInfo() << "current system default locale: " << QLocale().name();
  qInfo() << "locale settings from config: " << lang;

  auto target_locale =
      lang.trimmed().isEmpty() ? QLocale::system() : QLocale(lang);
  qInfo() << "application's target locale: " << target_locale.name();

  // Initialize the locale environment. Only LC_CTYPE is touched: the C library
  // needs a UTF-8 character classification for the paths that still go through
  // it, while everything the user sees is formatted by Qt from the default
  // QLocale set below. Asking for the target locale first and falling back to
  // plain UTF-8 keeps this working on systems where that locale was never
  // generated -- which is most of them.
  const auto c_locale = target_locale.name().replace('-', '_') + ".UTF-8";
  const auto *applied = setlocale(LC_CTYPE, c_locale.toUtf8().constData());
  if (applied == nullptr) applied = setlocale(LC_CTYPE, "C.UTF-8");
  if (applied == nullptr) applied = setlocale(LC_CTYPE, "");
  qDebug("locale info: %s", applied != nullptr ? applied : "<unset>");

  QLocale::setDefault(target_locale);
}

void InitGlobalBasicEnvSync(const BootCxtWPtr &p_ctx,
                            const std::function<void()> &before_core) {
  QEventLoop loop;
  QCoreApplication::connect(CoreSignalStation::GetInstance(),
                            &CoreSignalStation::SignalGoodGnupgEnv, &loop,
                            &QEventLoop::quit);
  // A core that cannot start says so instead, and is not waited for forever.
  QCoreApplication::connect(CoreSignalStation::GetInstance(),
                            &CoreSignalStation::SignalBadOpenPGPEnv, &loop,
                            &QEventLoop::quit);
  InitGlobalBasicEnv(p_ctx, before_core);

  auto env_state = Module::RetrieveRTValueTypedOrDefault<>(
      Module::kGRTCoreNamespace, Module::kCoreStateAll, 0);
  if (env_state == 1) {
    qDebug() << "global basic env initialized before the event loop start";
    return;
  }

  loop.exec();
}

namespace {

/// Hard deadline for the whole shutdown sequence. On a healthy machine teardown
/// is sub-second; if we are still alive after this, something is wedged (most
/// commonly gpgme_release() blocked on a stuck gpg-agent on Windows). Above
/// the bounded waits inside teardown added up -- the module lifecycle hooks
/// and quiescence (5 s each), the SDK idle wait, the core's drain (6 s) and
/// its wait for a key database apply (5 s) -- so each of those gets to report
/// and move on, and the caches still flush, before this ends the process.
constexpr int kShutdownWatchdogTimeoutMs = 30000;

/// Relaunch parameters captured up-front (on the main thread, while qApp is
/// still valid) so that a pending deep restart can be honoured even if teardown
/// wedges and the watchdog has to force-exit. Without this, a wedged shutdown
/// would std::_Exit() before the relaunch at the end of ShutdownGlobalBasicEnv,
/// so the app would simply vanish instead of restarting -- exactly the symptom
/// seen on Windows when several key databases each leave a slow-to-kill agent.
std::atomic<bool> g_relaunch_pending = false;
std::atomic<bool> g_relaunch_done = false;
QString g_relaunch_program;   // NOLINT(*-avoid-non-const-global-variables)
QStringList g_relaunch_args;  // NOLINT(*-avoid-non-const-global-variables)
RelaunchFunction g_relaunch;  // NOLINT(*-avoid-non-const-global-variables)

/**
 * @brief Relaunch the application for a pending deep restart, exactly once.
 *
 * Called both from the normal end-of-teardown path and from the watchdog when
 * teardown wedges; a compare-exchange guard guarantees only the first caller
 * spawns a new instance. Safe to call from the detached watchdog thread:
 * QProcess::startDetached() does not require an event loop.
 */
void PerformDeepRestartRelaunch() {
  if (!g_relaunch_pending.load()) return;

  bool expected = false;
  if (!g_relaunch_done.compare_exchange_strong(expected, true)) return;

  if (g_relaunch_program.isEmpty() || !g_relaunch) return;

  g_relaunch(g_relaunch_program, g_relaunch_args);
}

/**
 * @brief Give the profile back: its transient storage, then its lock.
 *
 * Idempotent, and deliberately in that order — releasing the lock is what tells
 * the next process the root is free, and it must not say so while a transient
 * tree is still being deleted underneath it. A deep restart makes that ordering
 * load-bearing rather than theoretical: the successor is started immediately
 * afterwards and re-opens the very same package.
 */
void ReleaseProfileSession(GpgFrontend::ProfileUnmountMode mode) {
  if (!GpgFrontend::ProfileSession::Loaded()) return;
  GpgFrontend::ProfileSession::Instance().Unload(mode);
}

/**
 * @brief Arm a detached watchdog that force-exits the process if shutdown
 * hangs.
 *
 * The GUI is already gone by the time we shut down the environment, so a wedged
 * gpg child must never be allowed to keep GpgFrontend alive as a headless
 * background process. If the deadline elapses we relaunch (when a deep restart
 * is pending) and then bypass the (possibly blocking) C++/Qt static destructors
 * and terminate immediately via std::_Exit().
 *
 * Uses no Qt/logging facilities from the timer thread since they may already be
 * torn down by the time it fires; plain stderr is safe.
 */
void ArmShutdownWatchdog(int timeout_ms, int exit_code) {
  std::thread([timeout_ms, exit_code]() -> void {
    std::this_thread::sleep_for(std::chrono::milliseconds(timeout_ms));
    std::fputs(
        "shutdown watchdog fired: teardown wedged, forcing process exit\n",
        stderr);
    std::fflush(stderr);
    AbandonProcess(exit_code);
  }).detach();
}

}  // namespace

void SetApplicationIdentity() {
  QCoreApplication::setApplicationName(GetAppProfileName());
  QCoreApplication::setOrganizationName(GetProjectOrganization());
  QCoreApplication::setApplicationVersion(GetProjectVersion());
}

void ReleaseProfile() {
  ReleaseProfileSession(GpgFrontend::ProfileUnmountMode::kNORMAL);
}

auto AsksForVersionOrHelp(const QStringList &arguments) -> bool {
  // As the desktop's parser spells them, the help options included that
  // QCommandLineParser::addHelpOption() adds.
  static const QStringList kOptions{
      u"-v"_s, u"--version"_s, u"-h"_s, u"--help"_s, u"-?"_s, u"--help-all"_s};
  return std::any_of(
      arguments.cbegin(), arguments.cend(),
      [](const QString &argument) { return kOptions.contains(argument); });
}

auto DeepRestartArguments(QStringList arguments, const QString &handed_package)
    -> QStringList {
  if (!handed_package.isEmpty() && !arguments.contains(handed_package)) {
    arguments << handed_package;
  }
  return arguments;
}

auto IsRelaunchRequested(int rtn) -> bool {
  return rtn == GpgFrontend::kDeepRestartCode;
}

void AbandonProcess(int exit_code) {
  // Honour a pending deep restart even though teardown wedged, otherwise the
  // process would just disappear instead of coming back.
  ReleaseProfileSession(GpgFrontend::ProfileUnmountMode::kFORCED);
  PerformDeepRestartRelaunch();
  std::_Exit(exit_code);
}

void ShutdownGlobalBasicEnv(const BootCxtWPtr &p_ctx,
                            const RelaunchFunction &relaunch) {
  BootCxtSPtr ctx = p_ctx.lock();
  if (ctx == nullptr) {
    return;
  }

  // Before the watchdog can start: it relaunches through this too.
  g_relaunch = relaunch;

  // Capture relaunch parameters now, on the main thread and while qApp is still
  // valid, so a pending deep restart can be honoured even if teardown wedges
  // and the watchdog has to force-exit (see PerformDeepRestartRelaunch).
  if (IsRelaunchRequested(ctx->rtn)) {
    QStringList args = qApp->arguments();
    if (!args.isEmpty()) {
      // The .AppImage file inside an AppImage, not its temporary mount.
      g_relaunch_program = RelaunchProgram(args.takeFirst());
      // The successor inherits this process's argv, profile selection
      // included, and a package handed over outside it, so a deep restart
      // always comes back on the same profile.
      g_relaunch_args = DeepRestartArguments(args, ctx->handed_profile_package);
      g_relaunch_pending.store(true);
    }
  }

  // Backstop: never linger headless if teardown wedges. Not armed under the
  // unit-test runner, which has its own timeout and must fail loudly instead of
  // being force-exited with a success code.
  if (!ctx->unit_test_mode) {
    ArmShutdownWatchdog(kShutdownWatchdogTimeoutMs, ctx->watchdog_exit_code);
  }

  // Nobody will answer a passphrase prompt from here on: release every
  // operation waiting for one, close the prompts, refuse new requests.
  PassphraseService::ClosePrompts();
  // The rPGP engine's cache is a static that is never destroyed: emptied
  // here, its passphrases are wiped rather than left in the process's memory
  // to its end.
  ClearRpgpPasswordCache();

#if GF_ENGINE_GNUPG
  // Kill the gnupg daemons *before* destroying the contexts. This applies on
  // Windows too: the gpg-agent there does not exit with its parent (--daemon is
  // effectively a no-op), so a live agent would otherwise keep an assuan
  // connection open and block gpgme_release() during DestroyGpgFrontendCore().
  auto clear_gpg_password_cache =
      SettingItems::kClearGpgPasswordCache.Read(GetSettings());

  auto kill_all_gnupg_daemon_at_close =
      SettingItems::kKillAllGnuPGDaemonAtClose.Read(GetSettings());

  if (ctx->unit_test_mode || kill_all_gnupg_daemon_at_close) {
    for (const auto &channel : OpenPGPContext::GetAllChannelId()) {
      auto &ctx = OpenPGPContext::GetInstance(channel);
      if (ctx.Engine() != OpenPGPEngine::kGNUPG) continue;

      GpgAdvancedOperator::GetInstance(channel).KillAllGpgComponents();
    }
  } else if (clear_gpg_password_cache) {
    for (const auto &channel : OpenPGPContext::GetAllChannelId()) {
      auto &ctx = OpenPGPContext::GetInstance(channel);
      if (ctx.Engine() != OpenPGPEngine::kGNUPG) continue;

      GpgAdvancedOperator::GetInstance(channel).ClearGpgPasswordCache();
    }
  }
#endif

  qDebug() << "GpgFrontend is shutting down...";

  // first should shutdown the module system
  GpgFrontend::Module::ShutdownGpgFrontendModules();

  qDebug() << "GpgFrontend modules shutdown completed.";

  // then shutdown the core
  GpgFrontend::DestroyGpgFrontendCore();

  qInfo() << "GpgFrontend exited normally.";

  // Only here is the handover safe: the successor cannot open the profile while
  // we still hold it, and letting it in before we are genuinely finished
  // writing would make the lock stop meaning anything at exactly the moment two
  // processes overlap -- the one case it exists for. By now the task runners
  // have stopped, the caches have flushed, the databases are closed and
  // IsCoreShuttingDown() is refusing further writes.
  //
  // Deep restart relaunches via the same helper the watchdog uses, so a normal
  // teardown and a wedged one share one code path and never both spawn.
  if (g_relaunch_pending.load()) {
    ReleaseProfileSession(GpgFrontend::ProfileUnmountMode::kNORMAL);

    qInfo() << "relaunching application with deep restart mode, code: "
            << ctx->rtn;
    PerformDeepRestartRelaunch();
    return;
  }

  ReleaseProfileSession(GpgFrontend::ProfileUnmountMode::kNORMAL);
}

}  // namespace GpgFrontend
