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

#include "GpgContext.h"

#include <gpg-error.h>
#include <gpgme.h>

#include <map>
#include <mutex>
#include <thread>
#include <utility>

#include "core/function/gpg/GnuPGHome.h"
#include "core/function/gpg/GpgErrorMap.h"
#include "core/module/ModuleManager.h"
#include "core/utils/GpgUtils.h"

namespace GpgFrontend {

namespace {

/// How many live contexts use each GnuPG home, keyed by its physical location.
/// The agent belongs to the home, not to any one context, so it is started by
/// the first and stopped by the last.
struct AgentSession {
  int contexts{0};
  /// The process handle of the agent started for this home. Held here rather
  /// than only by the context that started it: destroying a still-running
  /// QProcess kills its process, and an agent that did not detach (Windows)
  /// is that process, still serving every other context on the home.
  QSharedPointer<GpgAgentProcess> agent;
  /// The agent was already running when the first context on the home came
  /// up: somebody else's, typically the user's own on their default GnuPG
  /// home. Not killed to make room, and not stopped with the last context.
  bool preexisting{false};
};

std::mutex g_agent_sessions_lock;
std::map<QString, AgentSession> g_agent_sessions;

/// Held across a context's whole agent transition: counting itself out and
/// killing the agent, or counting itself in, killing a stale one and starting
/// its own. Without it the last context's kill, which runs after the count is
/// already zero, could land on the agent the next context has just started.
std::mutex g_agent_transition_lock;

/// Count a context in; true when it is the first on this home.
auto JoinAgentSession(const QString& home) -> bool {
  std::lock_guard<std::mutex> lock(g_agent_sessions_lock);
  return g_agent_sessions[home].contexts++ == 0;
}

/// Record the agent started for @p home.
void AdoptSessionAgent(const QString& home,
                       const QSharedPointer<GpgAgentProcess>& agent) {
  std::lock_guard<std::mutex> lock(g_agent_sessions_lock);
  auto it = g_agent_sessions.find(home);
  if (it != g_agent_sessions.end()) it->second.agent = agent;
}

/// Give up the agent handle recorded for @p home, once it has been killed.
auto TakeSessionAgent(const QString& home) -> QSharedPointer<GpgAgentProcess> {
  std::lock_guard<std::mutex> lock(g_agent_sessions_lock);
  auto it = g_agent_sessions.find(home);
  if (it == g_agent_sessions.end()) return nullptr;
  return std::exchange(it->second.agent, nullptr);
}

/// Record whether the agent serving @p home is one this application found
/// running rather than one it started.
void MarkSessionAgentPreexisting(const QString& home, bool preexisting) {
  std::lock_guard<std::mutex> lock(g_agent_sessions_lock);
  auto it = g_agent_sessions.find(home);
  if (it != g_agent_sessions.end()) it->second.preexisting = preexisting;
}

/// Count a context out; true when it was the last on this home. The last one
/// is handed the home's agent handle in @p agent, to drop after the kill, and
/// told in @p preexisting whether that agent was found running.
auto LeaveAgentSession(const QString& home,
                       QSharedPointer<GpgAgentProcess>& agent,
                       bool& preexisting) -> bool {
  std::lock_guard<std::mutex> lock(g_agent_sessions_lock);
  auto it = g_agent_sessions.find(home);
  if (it == g_agent_sessions.end()) return true;
  if (--it->second.contexts > 0) return false;
  agent = std::move(it->second.agent);
  preexisting = it->second.preexisting;
  g_agent_sessions.erase(it);
  return true;
}

}  // namespace

GpgContext::GpgContext(int channel) : OpenPGPContext(channel) {}

GpgContext::GpgContext(const OpenPGPContextInitArgs& args, int channel)
    : OpenPGPContext(args, channel) {}

GpgContext::~GpgContext() {
  // Kill the agent *before* releasing any context. On Windows in particular the
  // gpg-agent does not reliably exit with its parent (the --daemon flag is
  // effectively a no-op there), so a live agent can keep an assuan connection
  // open. gpgme_release() then blocks trying to tear that connection down,
  // which strands the whole process at shutdown (GUI gone, process lingering).
  // gpgconf --kill is the reliable way to stop it; doing it here also protects
  // teardown paths that don't go through ShutdownGlobalBasicEnv().
  //
  // Only kill when we still own an agent: KillGpgAgent() (used by the shutdown
  // path) already releases it, and killing again would run a second redundant
  // (and on Windows multi-second) `gpgconf --kill all` per context teardown.
  //
  // Only when this was the last context on its home: another one -- the same
  // database opened by a newer Runtime -- is still using that agent.
  //
  // Left under the key it joined with: the home may no longer resolve to the
  // same location now (a removed link), and a miss would strand the count.
  {
    std::lock_guard<std::mutex> transition(g_agent_transition_lock);
    QSharedPointer<GpgAgentProcess> session_agent;
    bool preexisting = false;
    const auto last =
        !agent_session_held_ ||
        LeaveAgentSession(agent_session_home_, session_agent, preexisting);
    // An agent that was running before this application came is left as it
    // was found: it is serving whoever started it.
    if (agent_ != nullptr && last && !preexisting) {
      kill_gpg_agent();
      agent_.reset();
    }
    session_agent.reset();
  }

  {
    std::lock_guard<std::mutex> lock(thread_ctx_lock_);
    for (const auto& [id, ctxs] : thread_ctxs_) {
      if (ctxs.armored != ctx_ref_) gpgme_release(ctxs.armored);
      if (ctxs.binary != binary_ctx_ref_) gpgme_release(ctxs.binary);
    }
    thread_ctxs_.clear();
  }

  if (ctx_ref_ != nullptr) {
    gpgme_release(ctx_ref_);
  }

  if (binary_ctx_ref_ != nullptr) {
    gpgme_release(binary_ctx_ref_);
  }

  if (cms_ctx_ref_ != nullptr) {
    gpgme_release(cms_ctx_ref_);
  }

  if (cms_binary_ctx_ref_ != nullptr) {
    gpgme_release(cms_binary_ctx_ref_);
  }
}

[[nodiscard]] auto GpgContext::BinaryContext() const -> gpgme_ctx_t {
  return thread_contexts().binary;
}

[[nodiscard]] auto GpgContext::DefaultContext() const -> gpgme_ctx_t {
  return thread_contexts().armored;
}

auto GpgContext::thread_contexts() const -> ThreadContexts {
  const auto id = std::this_thread::get_id();
  std::lock_guard<std::mutex> lock(thread_ctx_lock_);
  if (auto it = thread_ctxs_.find(id); it != thread_ctxs_.end()) {
    return it->second;
  }

  // Before init() there is nothing to copy the configuration of; the shared
  // contexts are what a caller got then too.
  const auto shared = ThreadContexts{ctx_ref_, binary_ctx_ref_};
  if (ctx_ref_ == nullptr || binary_ctx_ref_ == nullptr) return shared;

  // The first thread keeps the contexts init() made.
  if (thread_ctxs_.empty()) {
    thread_ctxs_.emplace(id, shared);
    return shared;
  }

  // Made as default_ctx_initialize() and binary_ctx_initialize() make
  // theirs; the configuration is read, not changed, so the cast is safe.
  auto* self = const_cast<GpgContext*>(this);
  auto make = [&](int armor) -> gpgme_ctx_t {
    gpgme_ctx_t ctx = nullptr;
    if (CheckGpgError(gpgme_new(&ctx)) != GPG_ERR_NO_ERROR) return nullptr;
    if (!self->common_ctx_initialize(ctx, init_args_)) {
      gpgme_release(ctx);
      return nullptr;
    }
    gpgme_set_armor(ctx, armor);
    if (passphrase_cb_ != nullptr)
      self->apply_passphrase_cb(ctx, passphrase_cb_);
    return ctx;
  };

  ThreadContexts own{make(1), make(0)};
  if (own.armored == nullptr || own.binary == nullptr) {
    LOG_W() << "could not make gpg contexts for a thread, channel:"
            << GetChannel() << "; it shares the first ones";
    if (own.armored != nullptr) gpgme_release(own.armored);
    if (own.binary != nullptr) gpgme_release(own.binary);
    return shared;
  }
  thread_ctxs_.emplace(id, own);
  return own;
}

auto GpgContext::HasOwnThreadContexts() const -> bool {
  // A thread whose contexts could not be made is the only one not listed:
  // the first thread's own are listed under it.
  (void)thread_contexts();
  std::lock_guard<std::mutex> lock(thread_ctx_lock_);
  return thread_ctxs_.count(std::this_thread::get_id()) != 0;
}

auto GpgContext::CreateDisposableContext() -> gpgme_ctx_t {
  gpgme_ctx_t p_ctx = nullptr;
  if (CheckGpgError(gpgme_new(&p_ctx)) != GPG_ERR_NO_ERROR) {
    LOG_W() << "failed to create disposable gpg context";
    return nullptr;
  }
  assert(p_ctx != nullptr);

  // Run the exact same initialisation as default_ctx_initialize() so the
  // disposable context is configured identically to DefaultContext(): same
  // gpgconf/OpenPGP engine info, key database (homedir), key-list mode, offline
  // flag, and armor. Only the ownership differs (the caller releases it).
  if (!common_ctx_initialize(p_ctx, init_args_)) {
    LOG_W() << "failed to initialise disposable gpg context";
    gpgme_release(p_ctx);
    return nullptr;
  }

  gpgme_set_armor(p_ctx, 1);

  // Answers passphrase prompts the way the shared contexts do; without it an
  // edit session on this context fell back to the agent's own pinentry.
  gpgme_passphrase_cb_t passphrase_cb = nullptr;
  {
    std::lock_guard<std::mutex> lock(thread_ctx_lock_);
    passphrase_cb = passphrase_cb_;
  }
  if (passphrase_cb != nullptr) apply_passphrase_cb(p_ctx, passphrase_cb);
  return p_ctx;
}

void GpgContext::CancelOperationOnThread(std::thread::id thread) {
  std::lock_guard<std::mutex> lock(thread_ctx_lock_);
  const auto it = thread_ctxs_.find(thread);
  if (it == thread_ctxs_.end()) return;
  if (it->second.armored != nullptr) gpgme_cancel_async(it->second.armored);
  if (it->second.binary != nullptr) gpgme_cancel_async(it->second.binary);
}

void GpgContext::CancelCurrentOperation() {
  // gpgme_cancel_async() is documented as thread-safe and meant to be called
  // while another thread is blocked in the synchronous operation. It returns an
  // error when no operation is pending; that case is benign and ignored.
  // Every thread's contexts: the operation may run on any of them.
  if (ctx_ref_ != nullptr) gpgme_cancel_async(ctx_ref_);
  if (binary_ctx_ref_ != nullptr) gpgme_cancel_async(binary_ctx_ref_);
  std::lock_guard<std::mutex> lock(thread_ctx_lock_);
  for (const auto& [id, ctxs] : thread_ctxs_) {
    if (ctxs.armored != ctx_ref_) gpgme_cancel_async(ctxs.armored);
    if (ctxs.binary != binary_ctx_ref_) gpgme_cancel_async(ctxs.binary);
  }
}

auto GpgContext::RestartGpgAgent() -> bool {
  // Always a new process: after KillGpgAgent() there was none to replace, and
  // the restart then started nothing at all.
  agent_ = SecureCreateSharedObject<GpgAgentProcess>(
      GetChannel(), gpg_agent_path_, EngineHomePath());
  if (init_args_.is_default) agent_->SetSmartCards(*init_args_.is_default);

  // ensure all gpg-agent are killed.
  kill_gpg_agent();

  const auto ok = launch_gpg_agent();
  if (agent_session_held_) {
    AdoptSessionAgent(agent_session_home_, agent_);
    // Asked for, so the agent running now is this application's.
    MarkSessionAgentPreexisting(agent_session_home_, false);
  }
  return ok;
}

auto GpgContext::KillGpgAgent() -> bool {
  // `gpgconf --kill all` is the authoritative kill and does not depend on the
  // child QProcess handle. Do NOT reassign agent_ to a fresh process first (as
  // RestartGpgAgent must): that destroys the running GpgAgentProcess and, on
  // Windows, burns a multi-second cross-thread QProcess wait in its destructor
  // before we even reach gpgconf -- the dominant cost wedging shutdown.
  auto ok = kill_gpg_agent();

  // Release our handle so a later ~GpgContext won't kill a second time, and
  // the home's, which names the agent just killed.
  agent_.reset();
  if (agent_session_held_) TakeSessionAgent(agent_session_home_).reset();
  return ok;
}

[[nodiscard]] auto GpgContext::ComponentDirectory(GpgComponentType type) const
    -> QString {
  return component_dirs_.value(ConvertComponentType2String(type), "");
}

auto GpgContext::SetPassphraseCb(const gpgme_ctx_t& ctx,
                                 gpgme_passphrase_cb_t cb) -> bool {
  if (!apply_passphrase_cb(ctx, cb)) return false;

  // Set on one of this object's contexts, it is meant for the operations of
  // this key database, which run on whichever thread asks: every thread's
  // contexts get it, and so do those made later.
  std::lock_guard<std::mutex> lock(thread_ctx_lock_);
  auto ours = ctx == ctx_ref_ || ctx == binary_ctx_ref_;
  for (const auto& [id, ctxs] : thread_ctxs_) {
    ours = ours || ctx == ctxs.armored || ctx == ctxs.binary;
  }
  if (!ours) return true;

  passphrase_cb_ = cb;
  for (const auto& [id, ctxs] : thread_ctxs_) {
    apply_passphrase_cb(ctxs.armored, cb);
    apply_passphrase_cb(ctxs.binary, cb);
  }
  return true;
}

auto GpgContext::apply_passphrase_cb(gpgme_ctx_t ctx, gpgme_passphrase_cb_t cb)
    -> bool {
  if (gpgme_get_pinentry_mode(ctx) != GPGME_PINENTRY_MODE_LOOPBACK) {
    if (CheckGpgError(gpgme_set_pinentry_mode(
            ctx, GPGME_PINENTRY_MODE_LOOPBACK)) != GPG_ERR_NO_ERROR) {
      return false;
    }
  }
  gpgme_set_passphrase_cb(ctx, cb, reinterpret_cast<void*>(this));
  return true;
}

auto GpgContext::FirstUnusableHomeReason() -> QString {
  for (auto channel : OpenPGPContext::GetAllChannelId()) {
    auto& ctx = OpenPGPContext::GetInstance(channel);
    if (ctx.Engine() != OpenPGPEngine::kGNUPG) continue;

    // Every kGNUPG context is a GpgContext; the cast is what lets this ask a
    // question the base class has no business answering.
    const auto* gpg_ctx = dynamic_cast<const GpgContext*>(&ctx);
    if (gpg_ctx == nullptr) continue;

    if (const auto reason = gpg_ctx->Home().unusable_reason;
        !reason.isEmpty()) {
      return reason;
    }
  }

  return {};
}

auto GpgContext::init(const OpenPGPContextInitArgs& args) -> bool {
  LOG_D() << "initializing gpg context, channel: " << GetChannel()
          << ", key db name: " << KeyDBName();

  assert(Engine() == OpenPGPEngine::kGNUPG);
  assert(KeyDBPath().isEmpty() == false);

  // Remember the init args so CreateDisposableContext() can build additional
  // contexts configured exactly like this one.
  init_args_ = args;

  // gpg-agent keeps its sockets inside the home directory, and a unix socket
  // address has a hard length cap. Past it the agent exits(2) outright and
  // every later operation fails with ENOTSOCK or "No agent running", while
  // nothing on screen explains why.
  //
  // Resolved here because this is the first point at which the home directory
  // this channel will really use is known -- and before the agent is spawned
  // against it a few lines below, and before gpgconf is ever asked where the
  // sockets are. All three have to agree on one home directory.
  home_ = GnuPGHomeResolver().Provision(KeyDBPath());
  if (!home_.IsUsable()) {
    // Nothing usable could be made of it. Carry on with the real path so the
    // failure stays where it has always been rather than moving somewhere new,
    // and let the recorded reason do the explaining.
    LOG_E() << "gnupg home path is unusable, channel:" << GetChannel()
            << home_.unusable_reason;
    home_.engine_path = KeyDBPath();
  } else if (home_.IsRedirected()) {
    LOG_I() << "channel:" << GetChannel()
            << "gnupg home path redirected through a shorter link:"
            << home_.engine_path;
  }

  Module::UpsertRTValue("core", "gnupg.homedir.socket_ok",
                        home_.IsUsable() ? 1 : 0);

  gpgconf_path_ = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gpgme.ctx.gpgconf_path", QString{});
  gpg_agent_path_ = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gnupg.components.gpg-agent.path", QString{});
  agent_ = SecureCreateSharedObject<GpgAgentProcess>(
      GetChannel(), gpg_agent_path_, EngineHomePath());
  if (args.is_default) agent_->SetSmartCards(*args.is_default);

  assert(!gpgconf_path_.isEmpty());

  // init
  get_gpg_conf_dirs();

  // A home already served by another live context keeps its agent: killing it
  // here would cut that context's operations off mid-flight.
  agent_session_held_ = true;
  agent_session_home_ = KeyDatabasePhysicalLocation(EngineHomePath());
  bool agent_ok = true;
  {
    std::lock_guard<std::mutex> transition(g_agent_transition_lock);
    const auto first = JoinAgentSession(agent_session_home_);
    if (first && agent_answers()) {
      // Somebody else's agent, most often the user's own on their default
      // GnuPG home, serving their other programs. Killing it to start ours
      // cut those off, and so did stopping it at exit.
      LOG_I() << "an agent is already running for this home, using it, "
                 "channel:"
              << GetChannel();
      MarkSessionAgentPreexisting(agent_session_home_, true);
    } else if (first) {
      kill_gpg_agent();
      agent_ok = launch_gpg_agent();
      AdoptSessionAgent(agent_session_home_, agent_);
    }
  }

  return agent_ok && default_ctx_initialize(args) &&
         binary_ctx_initialize(args) && cms_default_ctx_initialize(args) &&
         cms_binary_ctx_initialize(args);
}

auto GpgContext::set_ctx_key_list_mode(const gpgme_ctx_t& ctx) -> bool {
  assert(ctx != nullptr);

  const auto gpgme_version = Module::RetrieveRTValueTypedOrDefault<>(
      "core", "gpgme.version", QString{"0.0.0"});
  LOG_D() << "got gpgme version version from rt: " << gpgme_version;

  if (gpgme_get_keylist_mode(ctx) == 0) {
    FLOG_W("ctx is not a valid pointer, reported by gpgme_get_keylist_mode");
    return false;
  }

  // set keylist mode
  // WITH_KEYGRIP is needed to address a single subkey in gpg-agent, which is
  // the only way GnuPG can change one subkey's passphrase on its own.
  return CheckGpgError(gpgme_set_keylist_mode(
             ctx, GPGME_KEYLIST_MODE_LOCAL | GPGME_KEYLIST_MODE_WITH_SECRET |
                      GPGME_KEYLIST_MODE_SIGS |
                      GPGME_KEYLIST_MODE_SIG_NOTATIONS |
                      GPGME_KEYLIST_MODE_WITH_KEYGRIP)) == GPG_ERR_NO_ERROR;
}

auto GpgContext::set_ctx_openpgp_engine_info(gpgme_ctx_t ctx) -> bool {
  const auto app_path = Module::RetrieveRTValueTypedOrDefault<>(
      "core", QString("gpgme.ctx.app_path"), QString{});

  LOG_D() << "ctx set engine info, channel: " << GetChannel()
          << ", db name: " << KeyDBName() << ", db path: " << KeyDBPath()
          << ", app path: " << app_path;

  assert(!KeyDBName().isEmpty());
  assert(!KeyDBPath().isEmpty());

  auto database_path = EngineHomePath();

  auto app_path_buffer = app_path.toUtf8();
  auto database_path_buffer = database_path.toUtf8();

  auto err = gpgme_ctx_set_engine_info(
      ctx, gpgme_get_protocol(ctx),
      app_path.isEmpty() ? nullptr : app_path_buffer,
      database_path.isEmpty() ? nullptr : database_path_buffer);

  // Reported, not asserted: an engine that cannot be set up is an ordinary
  // failure of this context, which the caller already handles.
  return CheckGpgError(err) == GPG_ERR_NO_ERROR;
}

auto GpgContext::common_ctx_initialize(const gpgme_ctx_t& ctx,
                                       const OpenPGPContextInitArgs& args)
    -> bool {
  assert(ctx != nullptr);

  if (!gpgconf_path_.isEmpty()) {
    LOG_D() << "set gpgconf path: " << gpgconf_path_;
    auto err = gpgme_ctx_set_engine_info(ctx, GPGME_PROTOCOL_GPGCONF,
                                         gpgconf_path_.toUtf8(), nullptr);

    if (CheckGpgError(err) != GPG_ERR_NO_ERROR) {
      LOG_W() << "set gpg context engine info error: "
              << DescribeGpgErrCode(err).second;
      return false;
    }
  }

  // set context offline mode
  FLOG_D("gpg context: offline mode: %d", args.offline_mode);
  FLOG_D("gpg context: auto import missing key: %d",
         args.auto_import_missing_key);
  gpgme_set_offline(ctx, args.offline_mode ? 1 : 0);

  // set option auto import missing key
  if (!args.offline_mode && args.auto_import_missing_key) {
    if (CheckGpgError(gpgme_set_ctx_flag(ctx, "auto-key-retrieve", "1")) !=
        GPG_ERR_NO_ERROR) {
      return false;
    }
  }

  if (!set_ctx_key_list_mode(ctx)) {
    FLOG_D("set ctx key list mode failed");
    return false;
  }

  if (!set_ctx_openpgp_engine_info(ctx)) {
    FLOG_W("set gpgme context openpgp engine info failed");
    return false;
  }

  return true;
}

auto GpgContext::cms_default_ctx_initialize(const OpenPGPContextInitArgs& args)
    -> bool {
  gpgme_ctx_t p_ctx;
  if (auto err = CheckGpgError(gpgme_new(&p_ctx)); err != GPG_ERR_NO_ERROR) {
    LOG_W() << "get new gpg context error: " << DescribeGpgErrCode(err).second;
    return false;
  }

  assert(p_ctx != nullptr);
  cms_ctx_ref_ = p_ctx;

  if (auto err =
          CheckGpgError(gpgme_set_protocol(cms_ctx_ref_, GPGME_PROTOCOL_CMS));
      err != GPG_ERR_NO_ERROR) {
    LOG_W() << "get new gpg context error: " << DescribeGpgErrCode(err).second;
    return false;
  }

  if (!common_ctx_initialize(cms_ctx_ref_, args)) {
    FLOG_W("get new ctx failed, binary");
    return false;
  }

  gpgme_set_armor(cms_ctx_ref_, 1);
  return true;
}

auto GpgContext::cms_binary_ctx_initialize(const OpenPGPContextInitArgs& args)
    -> bool {
  gpgme_ctx_t p_ctx;
  if (auto err = CheckGpgError(gpgme_new(&p_ctx)); err != GPG_ERR_NO_ERROR) {
    LOG_W() << "get new gpg context error: " << DescribeGpgErrCode(err).second;
    return false;
  }

  assert(p_ctx != nullptr);
  cms_binary_ctx_ref_ = p_ctx;

  if (auto err = CheckGpgError(
          gpgme_set_protocol(cms_binary_ctx_ref_, GPGME_PROTOCOL_CMS));
      err != GPG_ERR_NO_ERROR) {
    LOG_W() << "get new gpg context error: " << DescribeGpgErrCode(err).second;
    return false;
  }

  if (!common_ctx_initialize(cms_binary_ctx_ref_, args)) {
    FLOG_W("get new ctx failed, binary");
    return false;
  }

  gpgme_set_armor(cms_binary_ctx_ref_, 0);
  return true;
}
auto GpgContext::binary_ctx_initialize(const OpenPGPContextInitArgs& args)
    -> bool {
  gpgme_ctx_t p_ctx;
  if (auto err = CheckGpgError(gpgme_new(&p_ctx)); err != GPG_ERR_NO_ERROR) {
    LOG_W() << "get new gpg context error: " << DescribeGpgErrCode(err).second;
    return false;
  }
  assert(p_ctx != nullptr);
  binary_ctx_ref_ = p_ctx;

  if (!common_ctx_initialize(binary_ctx_ref_, args)) {
    FLOG_W("get new ctx failed, binary");
    return false;
  }

  gpgme_set_armor(binary_ctx_ref_, 0);
  return true;
}

auto GpgContext::default_ctx_initialize(const OpenPGPContextInitArgs& args)
    -> bool {
  gpgme_ctx_t p_ctx;
  if (CheckGpgError(gpgme_new(&p_ctx)) != GPG_ERR_NO_ERROR) {
    FLOG_W("get new ctx failed, default");
    return false;
  }
  assert(p_ctx != nullptr);
  ctx_ref_ = p_ctx;

  if (!common_ctx_initialize(ctx_ref_, args)) {
    return false;
  }

  gpgme_set_armor(ctx_ref_, 1);
  return true;
}

void GpgContext::get_gpg_conf_dirs() {
  auto gpgconf_path = QFileInfo(this->gpgconf_path_).absoluteFilePath();
  LOG_D() << "context: " << GetChannel() << "gpgconf path: " << gpgconf_path;

  auto args = QStringList{};

  if (!EngineHomePath().isEmpty()) {
    args.append({"--homedir", QDir::toNativeSeparators(EngineHomePath())});
  }

  args.append("--list-dirs");

  QProcess process;
  process.setProgram(gpgconf_path);
  process.setArguments(args);
  process.start();

  if (!process.waitForFinished()) {
    LOG_W() << "failed to execute gpgconf --list-dirs";
    return;
  }

  const QString output = QString::fromUtf8(process.readAllStandardOutput());
  const QStringList lines = output.split('\n', Qt::SkipEmptyParts);

  for (const QString& line : lines) {
    auto info_split_list = line.split(":");
    if (info_split_list.size() != 2) continue;

    auto configuration_name = info_split_list[0].trimmed();
    auto configuration_value = info_split_list[1].trimmed();

    // gpgconf percent-escapes ':', '%' and ',' on every platform.
    configuration_value = DecodeGpgConfField(configuration_value);

    LOG_D() << "channel: " << GetChannel()
            << "component: " << configuration_name
            << "dir:" << configuration_value;

    component_dirs_[configuration_name] = configuration_value;
  }
}

auto GpgContext::kill_gpg_agent() -> bool {
  auto gpgconf_path = QFileInfo(this->gpgconf_path_).absoluteFilePath();

  if (gpgconf_path.trimmed().isEmpty()) {
    LOG_E() << "gpgconf path is empty!";
    return false;
  }

  LOG_D() << "get gpgconf path: " << gpgconf_path;

  auto args = QStringList{};

  if (!EngineHomePath().isEmpty()) {
    args.append({"--homedir", QDir::toNativeSeparators(EngineHomePath())});
  }

  // Kill *all* gnupg components (gpg-agent, scdaemon, dirmngr, keyboxd, ...),
  // not just gpg-agent: any of them can hold an assuan connection that blocks
  // gpgme_release() at shutdown.
  args.append({"--kill", "all"});

  LOG_D() << "gpgconf kill args: " << args << "channel:" << GetChannel();

  // gpgconf finds the components through the home it is given. When that is
  // a short link and the link is already gone (released at shutdown before
  // the contexts), it found nothing and the agent outlived the application.
  // The same link is put back for as long as the kill takes.
  const auto engine_home = EngineHomePath();
  const auto relinked = home_.IsRedirected() && !engine_home.isEmpty() &&
                        !QFileInfo(engine_home).isSymLink() &&
                        !QFileInfo::exists(engine_home) &&
                        QFile::link(home_.key_db_path, engine_home);
  const auto unlink = qScopeGuard([&]() {
    if (relinked) QFile::remove(engine_home);
  });

  QProcess process;
  process.setProgram(gpgconf_path);
  process.setArguments(args);
  process.setProcessChannelMode(QProcess::MergedChannels);
  process.start();
  if (!process.waitForFinished(3000)) {
    LOG_W() << "timeout executing gpgconf: " << gpgconf_path << "ags: " << args;
    return false;
  }

  LOG_D() << "try to kill all gnupg components: " << process.exitCode()
          << "output: " << process.readAll();
  return process.exitCode() == 0;
}

auto GpgContext::agent_answers() -> bool {
  const auto socket = component_dirs_.value("agent-socket");
  if (socket.isEmpty() || !QFileInfo::exists(socket)) return false;

  gpgme_ctx_t ctx = nullptr;
  if (gpgme_err_code(gpgme_new(&ctx)) != GPG_ERR_NO_ERROR) return false;
  const auto release = qScopeGuard([ctx]() { gpgme_release(ctx); });

  if (gpgme_err_code(gpgme_ctx_set_engine_info(ctx, GPGME_PROTOCOL_ASSUAN,
                                               socket.toUtf8(), "")) !=
          GPG_ERR_NO_ERROR ||
      gpgme_err_code(gpgme_set_protocol(ctx, GPGME_PROTOCOL_ASSUAN)) !=
          GPG_ERR_NO_ERROR) {
    return false;
  }

  // A socket file left by an agent that has gone refuses the connection, so
  // only a live agent gets past this.
  gpgme_error_t op_err = GPG_ERR_NO_ERROR;
  const auto err = gpgme_op_assuan_transact_ext(
      ctx, "GETINFO pid",
      [](void*, const void*, size_t) -> gpgme_error_t { return 0; }, nullptr,
      nullptr, nullptr, nullptr, nullptr, &op_err);
  return gpgme_err_code(err) == GPG_ERR_NO_ERROR &&
         gpgme_err_code(op_err) == GPG_ERR_NO_ERROR;
}

auto GpgContext::launch_gpg_agent() -> bool {
  if (agent_ == nullptr) return false;
  return agent_->Start();
}

auto GF_CORE_EXPORT GpgCtx(OpenPGPContext& parent) -> GpgContext& {
  try {
    return dynamic_cast<GpgContext&>(parent);
  } catch (const std::bad_cast&) {
    LOG_E() << "Failed to cast OpenPGPContext to GpgContext, channel: "
            << parent.GetChannel();
    throw std::runtime_error("Failed to cast OpenPGPContext to GpgContext");
  }
}
}  // namespace GpgFrontend