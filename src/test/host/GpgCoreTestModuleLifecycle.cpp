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

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <atomic>
#include <functional>
#include <future>
#include <optional>
#include <stdexcept>

#include "GpgFrontendTest.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/Module.h"
#include "core/module/ModuleDispatchGate.h"
#include "core/module/ModuleManager.h"
#include "core/module/ModuleManifest.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/MemoryUtils.h"
#include "sdk/GFSDKBuildInfo.h"
#include "sdk/GFSDKHostApi.h"
#include "sdk/GFSDKHostCommands.hpp"
#include "sdk/GFSDKModuleApi.h"
#include "ui/command/CodecStage.h"
#include "ui/command/CommandRegistry.h"

/**
 * @file GpgCoreTestModuleLifecycle.cpp
 * @brief The module lifecycle, through the real manager, gates and grant.
 *
 * A module here is a table of C functions -- the same GFModuleApi a library
 * exports -- driven through ModuleManager exactly as a loaded package is. What
 * is pinned is what used to break: a failed activation left the module marked
 * active with its subscriptions live; a failed deactivation left it half
 * torn down; events went to modules that had gone; answers were accepted from
 * anyone, any number of times, and every event was kept for the life of the
 * process.
 *
 * Each test uses a module id of its own: the manager keeps every module it
 * ever registered.
 */

namespace GpgFrontend::Test {

namespace {

/// The event probe N subscribes to. One of the Host's generated family, and
/// one per probe: an event the bundled modules listen to would reach them,
/// and one shared by the probes would have them answering each other.
auto EventOf(int n) -> QString {
  return u"EDIT_TAB_TYPE_PROBE%1_OP_DECRYPT"_s.arg(n);
}

/// What one probe module saw, and what it is told to do.
struct Probe {
  std::atomic<int> activates{0};
  std::atomic<int> deactivates{0};
  std::atomic<int> executes{0};
  std::atomic<int> unregisters{0};

  std::atomic<int> activate_rc{0};
  std::atomic<int> deactivate_rc{0};
  std::atomic<bool> answer_events{true};
  std::atomic<bool> register_command{true};
  std::atomic<bool> register_decoder{false};  ///< also provide `<id>.decode`
  std::atomic<int> decodes{0};                ///< times the decoder was entered

  /// Throw out of the hook, as a module not built on the runtime could.
  std::atomic<bool> throw_on_activate{false};
  std::atomic<bool> throw_on_execute{false};
  std::atomic<bool> throw_on_deactivate{false};

  const GFHostApi* host = nullptr;
  QByteArray id;
  QByteArray event;
  QByteArray last_trigger;
  QMutex mutex;
};

void FreeEvent(GFModuleEvent* event) {
  if (event == nullptr) return;
  SMAFree(const_cast<char*>(event->id));
  SMAFree(const_cast<char*>(event->trigger_id));
  SMAFree(event);
}

void Answer(Probe& p, const QByteArray& trigger) {
  GFModuleEventAnswer answer{};
  answer.struct_size = sizeof(answer);
  answer.event_id = p.event.constData();
  answer.trigger_id = trigger.constData();
  answer.params = nullptr;
  p.host->event->answer(p.host->context, &answer);
}

void Handler(void*, uint64_t, GFBufferView, GFBufferRef, GFBufferRef*, size_t) {
}

/// The codec shape a decoder must declare.
struct DecoderShape {
  static constexpr gf::cmd::Meta kMeta{"", "", "",
                                       "", 0,  gf::cmd::kInputDecoder};
  using Args = gf::cmd::host::CodecArgs;
  using Result = gf::cmd::host::CodecResult;
};

/// A module of its own for each N: C function pointers cannot capture.
template <int N>
struct ProbeModule {
  static auto P() -> Probe& {
    static Probe probe;
    return probe;
  }

  static auto Id() -> QString {
    return u"com.example.lifecycle.probe%1"_s.arg(N);
  }

  static auto Activate(const GFHostApi* host, void*) -> int {
    auto& p = P();
    ++p.activates;
    p.host = host;
    // What a real module does first: subscribe, then provide.
    host->event->subscribe(host->context, p.event.constData());
    if (p.register_command) {
      const auto command = (p.id + ".probe");
      const auto descriptor = QCborValue(QCborMap{}).toCbor();
      auto* buf =
          host->buffer->new_from_bytes(host->context, descriptor.constData(),
                                       static_cast<size_t>(descriptor.size()));
      GFCommandSpec spec{};
      spec.struct_size = sizeof(spec);
      spec.id = command.constData();
      spec.descriptor_cbor = buf;
      spec.handler = &Handler;
      host->command->register_command(host->context, &spec);
      host->buffer->release(host->context, buf);
    }
    if (p.register_decoder) {
      const auto command = (p.id + ".decode");
      const auto descriptor =
          QCborValue(gf::cmd::Describe<DecoderShape>()).toCbor();
      auto* buf =
          host->buffer->new_from_bytes(host->context, descriptor.constData(),
                                       static_cast<size_t>(descriptor.size()));
      GFCommandSpec spec{};
      spec.struct_size = sizeof(spec);
      spec.id = command.constData();
      spec.descriptor_cbor = buf;
      spec.handler = &Decode;
      host->command->register_command(host->context, &spec);
      host->buffer->release(host->context, buf);
    }
    if (p.throw_on_activate) throw std::runtime_error("activate threw");
    return p.activate_rc.load();
  }

  /// Counts the entry, then answers "not mine" at once.
  static void Decode(void*, uint64_t call_id, GFBufferView, GFBufferRef args,
                     GFBufferRef* blobs, size_t blob_count) {
    auto& p = P();
    ++p.decodes;
    p.host->buffer->release(p.host->context, args);
    for (size_t i = 0; i < blob_count; ++i) {
      p.host->buffer->release(p.host->context, blobs[i]);
    }
    gf::cmd::EncodeState st;
    const auto result =
        QCborValue(gf::cmd::EncodeMap(gf::cmd::host::CodecResult{}, st))
            .toCbor();
    auto* buf =
        p.host->buffer->new_from_bytes(p.host->context, result.constData(),
                                       static_cast<size_t>(result.size()));
    p.host->command->complete(p.host->context, call_id, GF_CMD_OK, buf, nullptr,
                              0, nullptr);
  }

  static auto Execute(GFModuleEvent* event) -> int {
    auto& p = P();
    ++p.executes;
    const QByteArray trigger(event->trigger_id);
    FreeEvent(event);
    {
      const QMutexLocker lock(&p.mutex);
      p.last_trigger = trigger;
    }
    if (p.throw_on_execute) throw std::runtime_error("execute threw");
    if (p.answer_events) Answer(p, trigger);
    return 0;
  }

  static auto Deactivate() -> int {
    ++P().deactivates;
    // Not even a std::exception.
    if (P().throw_on_deactivate) throw 42;  // NOLINT(hicpp-exception-baseclass)
    return P().deactivate_rc.load();
  }

  static void Unregister() { ++P().unregisters; }

  static auto Api() -> const GFModuleApi* {
    static const QByteArray kId = Id().toUtf8();
    static const GFModuleApi kApi = {
        sizeof(GFModuleApi), GF_SDK_ABI_VERSION, kId.constData(), "1.0.0",
        &Activate,           &Execute,           &Deactivate,     &Unregister,
    };
    return &kApi;
  }

  /// Register it with the manager, not auto-activated.
  static auto Register(const QStringList& capabilities = {})
      -> Module::ModulePtr {
    P().id = Id().toUtf8();
    P().event = EventOf(N).toUtf8();
    auto module = SecureCreateSharedObject<Module::Module>(Api(), QString());
    Module::ModuleManifest manifest;
    manifest.id = Id();
    manifest.version = "1.0.0";
    manifest.events = {EventOf(N)};
    manifest.commands = {Id() + ".probe", Id() + ".decode"};
    manifest.capabilities = capabilities;
    manifest.translation_context = "GTrC";
    module->SetModuleManifest(manifest);
    module->SetSourcePackagePath(
        u"/nonexistent/%1/module.gfmodule"_s.arg(Id()));
    Module::ModuleManager::GetInstance().RegisterLoadedModule(module, false);
    return module;
  }
};

/// Everything posted to the module runner so far has run.
void DrainModuleRunner() {
  auto done = std::make_shared<std::promise<void>>();
  auto finished = done->get_future();
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_Module)
      ->PostTask(new Thread::Task(
          [done](const DataObjectPtr&) -> int {
            done->set_value();
            return 0;
          },
          "test/drain"));
  ASSERT_EQ(finished.wait_for(std::chrono::seconds(10)),
            std::future_status::ready);
}

/// Run @p fn on the module runner, wait for it, and return what it returned.
/// False when it did not finish in time.
auto OnModuleRunner(const std::function<bool()>& fn) -> bool {
  auto done = std::make_shared<std::promise<bool>>();
  auto finished = done->get_future();
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_Module)
      ->PostTask(new Thread::Task(
          [done, fn](const DataObjectPtr&) -> int {
            done->set_value(fn());
            return 0;
          },
          "test/on-runner"));
  if (finished.wait_for(std::chrono::seconds(10)) !=
      std::future_status::ready) {
    return false;
  }
  return finished.get();
}

auto Manager() -> Module::ModuleManager& {
  return Module::ModuleManager::GetInstance();
}

auto HasCommand(const QString& id) -> bool {
  return UI::CommandRegistry::Instance().Contains(id);
}

/// What an event's callback heard, from which listener.
struct Heard {
  QMutex mutex;
  QList<QPair<QString, Module::Event::Params>> answers;

  auto Count() -> int {
    const QMutexLocker lock(&mutex);
    return static_cast<int>(answers.size());
  }
};

auto Trigger(int n, const std::shared_ptr<Heard>& heard)
    -> Module::EventReference {
  auto event = Module::MakeEvent(
      EventOf(n), {},
      [heard](const Module::EventIdentifier&,
              const Module::Event::ListenerIdentifier& listener,
              const Module::Event::Params& params) {
        const QMutexLocker lock(&heard->mutex);
        heard->answers.append({listener, params});
      });
  Manager().TriggerEvent(event);
  return event;
}

}  // namespace

TEST(ModuleLifecycleTest, AnActivatedModuleIsActiveSubscribedAndProviding) {
  using M = ProbeModule<1>;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();

  EXPECT_EQ(M::P().activates, 1);
  EXPECT_TRUE(Manager().IsModuleActivated(M::Id()));
  EXPECT_TRUE(Manager().GetModuleListening(M::Id()).contains(EventOf(1)));
  EXPECT_TRUE(HasCommand(M::Id() + ".probe"));
  EXPECT_FALSE(Module::ModuleEntryGate(M::Id()).IsClosed());
}

TEST(ModuleLifecycleTest, AFailedActivationLeavesNothingBehind) {
  using M = ProbeModule<2>;
  M::P().activate_rc = -1;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();

  EXPECT_EQ(M::P().activates, 1);
  // It subscribed and registered before it failed. None of that survives.
  EXPECT_FALSE(Manager().IsModuleActivated(M::Id()));
  EXPECT_TRUE(Manager().GetModuleListening(M::Id()).isEmpty());
  EXPECT_FALSE(HasCommand(M::Id() + ".probe"));
  EXPECT_TRUE(Module::ModuleEntryGate(M::Id()).IsClosed());

  // And the grant it was handed is dead: a thread it left behind is refused.
  auto* buf = M::P().host->buffer->new_from_bytes(M::P().host->context, "x", 1);
  EXPECT_EQ(buf, nullptr);

  // Never activated, so never deactivated.
  EXPECT_EQ(M::P().deactivates, 0);
}

TEST(ModuleLifecycleTest, AFailedDeactivationStillDeactivates) {
  using M = ProbeModule<3>;
  M::P().deactivate_rc = -1;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  ASSERT_TRUE(Manager().IsModuleActivated(M::Id()));

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();

  EXPECT_EQ(M::P().deactivates, 1);
  EXPECT_FALSE(Manager().IsModuleActivated(M::Id()));
  EXPECT_TRUE(Manager().GetModuleListening(M::Id()).isEmpty());
  EXPECT_FALSE(HasCommand(M::Id() + ".probe"));
  EXPECT_TRUE(Module::ModuleEntryGate(M::Id()).IsClosed());
}

TEST(ModuleLifecycleTest, RepeatedCyclesEndWhereTheyShould) {
  using M = ProbeModule<4>;
  M::Register();
  for (int i = 0; i < 5; ++i) {
    Manager().ActiveModule(M::Id());
    DrainModuleRunner();
    ASSERT_TRUE(Manager().IsModuleActivated(M::Id())) << i;
    ASSERT_TRUE(HasCommand(M::Id() + ".probe")) << i;

    Manager().DeactivateModule(M::Id());
    DrainModuleRunner();
    ASSERT_FALSE(Manager().IsModuleActivated(M::Id())) << i;
    ASSERT_FALSE(HasCommand(M::Id() + ".probe")) << i;
  }
  EXPECT_EQ(M::P().activates, 5);
  EXPECT_EQ(M::P().deactivates, 5);

  // A second deactivation of an inactive module is a no-op, not a hook call.
  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
  EXPECT_EQ(M::P().deactivates, 5);
}

TEST(ModuleLifecycleTest, ADeactivatedModuleCannotReachTheHostOrBeReached) {
  using M = ProbeModule<5>;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  const auto* host = M::P().host;

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();

  // Its grant is revoked: a worker it left running is refused.
  EXPECT_EQ(host->buffer->new_from_bytes(host->context, "x", 1), nullptr);
  // And the host will not call into it: its gate is closed.
  EXPECT_FALSE(Module::ModuleEntryGate(M::Id()).TryEnter());
}

TEST(ModuleLifecycleTest, AnEventIsAnsweredOnceAndThenForgotten) {
  using M = ProbeModule<6>;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();

  const auto pending_before = Manager().PendingTriggerCount();
  auto heard = std::make_shared<Heard>();
  Trigger(6, heard);
  DrainModuleRunner();
  ASSERT_TRUE(WaitFor([&] { return heard->Count() >= 1; }));

  EXPECT_GE(M::P().executes, 1);
  // The event, its parameters and its callback are gone once answered.
  EXPECT_EQ(Manager().PendingTriggerCount(), pending_before);

  // A second answer to the same trigger is refused and heard by nobody.
  QByteArray trigger;
  {
    const QMutexLocker lock(&M::P().mutex);
    trigger = M::P().last_trigger;
  }
  EXPECT_FALSE(Manager().AnswerEvent(QString::fromUtf8(trigger), M::Id(), {}));
}

TEST(ModuleLifecycleTest, OnlyAListenerThatWasAskedMayAnswer) {
  using M = ProbeModule<7>;
  M::P().answer_events = false;  // it will defer, and never answer
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();

  auto heard = std::make_shared<Heard>();
  auto event = Trigger(7, heard);
  DrainModuleRunner();
  const auto trigger = event->GetTriggerIdentifier();

  // Another module presenting the trigger id is refused.
  EXPECT_FALSE(
      Manager().AnswerEvent(trigger, "com.example.lifecycle.intruder", {}));
  // The listener that was asked may, once.
  EXPECT_TRUE(Manager().AnswerEvent(trigger, M::Id(), {}));
  EXPECT_FALSE(Manager().AnswerEvent(trigger, M::Id(), {}));
  ASSERT_TRUE(WaitFor([&] { return heard->Count() == 1; }));
}

TEST(ModuleLifecycleTest, AnAnswerOwedByADeactivatedModuleIsAFailure) {
  using M = ProbeModule<8>;
  M::P().answer_events = false;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();

  auto heard = std::make_shared<Heard>();
  Trigger(8, heard);
  DrainModuleRunner();
  ASSERT_EQ(heard->Count(), 0);

  // Whoever waits on the callback -- a modal waiting dialog -- is told.
  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
  ASSERT_TRUE(WaitFor([&] { return heard->Count() == 1; }));
  const QMutexLocker lock(&heard->mutex);
  EXPECT_EQ(heard->answers[0].first, M::Id());
  EXPECT_EQ(heard->answers[0].second.value("ret"), GFBuffer(QString("-1")));
}

TEST(ModuleLifecycleTest, AnEventNobodyIsListeningToIsStillAnswered) {
  auto heard = std::make_shared<Heard>();
  // No active module subscribes to this one in a test process.
  auto event = Module::MakeEvent(
      "EDIT_TAB_TYPE_NOBODY_OP_DECRYPT", {},
      [heard](const Module::EventIdentifier&,
              const Module::Event::ListenerIdentifier& listener,
              const Module::Event::Params& params) {
        const QMutexLocker lock(&heard->mutex);
        heard->answers.append({listener, params});
      });
  EXPECT_FALSE(Manager().IsEventListening("EDIT_TAB_TYPE_NOBODY_OP_DECRYPT"));
  Manager().TriggerEvent(event);
  ASSERT_TRUE(WaitFor([&] { return heard->Count() == 1; }));
  const QMutexLocker lock(&heard->mutex);
  EXPECT_EQ(heard->answers[0].second.value("ret"), GFBuffer(QString("-1")));
}

TEST(ModuleLifecycleTest, ListeningMeansAnActiveListener) {
  using M = ProbeModule<9>;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  ASSERT_TRUE(Manager().GetModuleListening(M::Id()).contains(EventOf(9)));

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
  EXPECT_TRUE(Manager().GetModuleListening(M::Id()).isEmpty());
}

TEST(ModuleLifecycleTest,
     AnEventQueuedBeforeDeactivationDoesNotReachTheModule) {
  using M = ProbeModule<10>;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();

  // Close the module's gate the way deactivation's first step does, with an
  // event already dispatched to it but not yet delivered.
  auto heard = std::make_shared<Heard>();
  Module::ModuleEntryGate(M::Id()).Close();
  Trigger(10, heard);
  DrainModuleRunner();

  EXPECT_EQ(M::P().executes, 0);
  ASSERT_TRUE(WaitFor([&] { return heard->Count() == 1; }));
  {
    const QMutexLocker lock(&heard->mutex);
    EXPECT_EQ(heard->answers[0].second.value("ret"), GFBuffer(QString("-1")));
  }
  Module::ModuleEntryGate(M::Id()).Open();
}

// A load admitted before shutdown posts its register task to the runner, and
// that task used to run after the shutdown task had deactivated and
// unregistered everything: it registered and activated a module nothing would
// ever tear down. The process gate is reopened at the end -- it is closed
// once, at shutdown, in the application, and every later test needs it.
TEST(ModuleLifecycleTest, NothingRegistersOrActivatesOnceShutdownBegan) {
  using Late = ProbeModule<14>;
  using Registered = ProbeModule<15>;
  Registered::Register();
  DrainModuleRunner();
  ASSERT_NE(Manager().SearchModule(Registered::Id()), nullptr);

  auto& gate = Module::GlobalModuleDispatchGate();
  gate.Close();
  Late::Register();
  Manager().ActiveModule(Registered::Id());
  DrainModuleRunner();
  gate.Open();

  EXPECT_EQ(Manager().SearchModule(Late::Id()), nullptr)
      << "a register task that ran after the gate closed registered anyway";
  EXPECT_EQ(Late::P().activates, 0);
  EXPECT_EQ(Registered::P().activates, 0);
  EXPECT_FALSE(Manager().IsModuleActivated(Registered::Id()));
}

// A deactivation that timed out waiting for a call inside the module skips
// its hook. Activating it again used to open the gate beside that call.
TEST(ModuleLifecycleTest, AModuleWithACallStillInsideIsNotReactivated) {
  using M = ProbeModule<16>;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  ASSERT_TRUE(Manager().IsModuleActivated(M::Id()));

  // A call into the module that does not return in time.
  auto& own = Module::ModuleEntryGate(M::Id());
  ASSERT_TRUE(own.TryEnter());
  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();  // waits out the drain timeout
  EXPECT_FALSE(Manager().IsModuleActivated(M::Id()));
  EXPECT_EQ(M::P().deactivates, 0) << "the hook is skipped, as documented";

  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  EXPECT_FALSE(Manager().IsModuleActivated(M::Id()))
      << "activated beside a call from its previous activation";
  EXPECT_EQ(M::P().activates, 1);

  own.Leave();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  EXPECT_TRUE(Manager().IsModuleActivated(M::Id()));
  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
}

// What a module published used to outlive it, and read as current to the next
// module claiming the id.
TEST(ModuleLifecycleTest, ADeactivatedModulesRegisterTableValuesGo) {
  using M = ProbeModule<17>;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  ASSERT_TRUE(Manager().IsModuleActivated(M::Id()));

  const auto ns = Module::GRTSegment(M::Id());
  ASSERT_TRUE(Module::UpsertRTValue(ns, u"state.probe"_s, true));
  ASSERT_TRUE(Manager().RetrieveRTValue(ns, u"state.probe"_s).has_value());

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
  EXPECT_FALSE(Manager().RetrieveRTValue(ns, u"state.probe"_s).has_value());
}

auto SnapshotOf(const QString& id)
    -> std::optional<Module::ModuleLifecycleSnapshot> {
  for (const auto& m : Manager().LifecycleSnapshot()) {
    if (m.id == id) return m;
  }
  return std::nullopt;
}

TEST(ModuleLifecycleTest, TheSnapshotNamesEachModulesState) {
  using Good = ProbeModule<11>;
  using Bad = ProbeModule<12>;
  Bad::P().activate_rc = -1;
  Good::Register();
  Bad::Register();
  Manager().ActiveModule(Good::Id());
  Manager().ActiveModule(Bad::Id());
  DrainModuleRunner();

  const auto good = SnapshotOf(Good::Id());
  ASSERT_TRUE(good.has_value());
  EXPECT_EQ(good->state, Module::ModuleLifecycleState::kACTIVE);
  EXPECT_FALSE(good->integrated);
  EXPECT_TRUE(good->listening.contains(EventOf(11)));

  const auto bad = SnapshotOf(Bad::Id());
  ASSERT_TRUE(bad.has_value());
  EXPECT_EQ(bad->state, Module::ModuleLifecycleState::kFAILED);
  EXPECT_TRUE(bad->listening.isEmpty());

  Manager().DeactivateModule(Good::Id());
  DrainModuleRunner();
  EXPECT_EQ(SnapshotOf(Good::Id())->state,
            Module::ModuleLifecycleState::kINACTIVE);
  EXPECT_EQ(
      Module::ModuleLifecycleStateName(Module::ModuleLifecycleState::kINACTIVE),
      "Inactive");
}

TEST(ModuleLifecycleTest, TheSnapshotCountsTheAnswersAModuleOwes) {
  using M = ProbeModule<13>;
  M::P().answer_events = false;  // defers
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  EXPECT_EQ(Manager().ListenersOf(EventOf(13)), QStringList{M::Id()});

  auto heard = std::make_shared<Heard>();
  auto event = Trigger(13, heard);
  DrainModuleRunner();
  EXPECT_EQ(SnapshotOf(M::Id())->owed_answers, 1);

  ASSERT_TRUE(
      Manager().AnswerEvent(event->GetTriggerIdentifier(), M::Id(), {}));
  EXPECT_EQ(SnapshotOf(M::Id())->owed_answers, 0);

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
  EXPECT_TRUE(Manager().ListenersOf(EventOf(13)).isEmpty());
}

TEST(ModuleLifecycleTest, TheRegisterTableFollowsEachModulesState) {
  using M = ProbeModule<21>;
  const auto published = [](const char* field) -> std::optional<std::any> {
    return Manager().RetrieveRTValue(Module::kGRTCoreNamespace,
                                     Module::GRTModuleKey(M::Id(), field));
  };
  const auto state = [&]() {
    const auto v = published("state");
    return v.has_value() ? std::any_cast<QString>(*v) : QString();
  };

  M::Register();
  DrainModuleRunner();
  EXPECT_EQ(state(), QString("registered"));

  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  EXPECT_EQ(state(), QString("active"));
  ASSERT_TRUE(published("integrated").has_value());
  EXPECT_FALSE(std::any_cast<bool>(*published("integrated")));
  // it subscribed while activating, and the count moved with it
  ASSERT_TRUE(published("listening").has_value());
  EXPECT_EQ(std::any_cast<int>(*published("listening")), 1);

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
  EXPECT_EQ(state(), QString("inactive"));
  EXPECT_EQ(std::any_cast<int>(*published("listening")), 0);
}

TEST(ModuleLifecycleTest, EventsAreCountedFiredAndUnheard) {
  using M = ProbeModule<22>;
  const auto counted = [](const QString& event, const char* field) {
    return Module::RetrieveRTValueTypedOrDefault<qint64>(
        Module::kGRTCoreNamespace, Module::GRTEventStatKey(event, field), 0);
  };
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();

  auto heard = std::make_shared<Heard>();
  Trigger(22, heard);
  ASSERT_TRUE(WaitFor([&] { return heard->Count() == 1; }));
  EXPECT_EQ(counted(EventOf(22), "fired"), 1);
  EXPECT_EQ(counted(EventOf(22), "unheard"), 0);

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
  Trigger(22, heard);
  ASSERT_TRUE(WaitFor([&] { return heard->Count() == 2; }));
  EXPECT_EQ(counted(EventOf(22), "fired"), 2);
  EXPECT_EQ(counted(EventOf(22), "unheard"), 1);
}

TEST(ModuleLifecycleTest, AModuleWithoutASignedManifestIsNotActivated) {
  static const QByteArray kId = "com.example.lifecycle.unsigned";
  static std::atomic<int> activates{0};
  static const GFModuleApi kApi = {
      sizeof(GFModuleApi),
      GF_SDK_ABI_VERSION,
      kId.constData(),
      "1.0.0",
      [](const GFHostApi*, void*) -> int { return ++activates, 0; },
      [](GFModuleEvent* e) -> int { return FreeEvent(e), 0; },
      []() -> int { return 0; },
      []() {},
  };
  auto module = SecureCreateSharedObject<Module::Module>(&kApi, QString());
  ASSERT_TRUE(module->IsGood());
  Manager().RegisterLoadedModule(module, false);
  Manager().ActiveModule(QString::fromUtf8(kId));
  DrainModuleRunner();

  EXPECT_EQ(activates, 0);
  EXPECT_FALSE(Manager().IsModuleActivated(QString::fromUtf8(kId)));
}

TEST(ModuleLifecycleTest, AModuleIdMustHaveTheOneIdentityShape) {
  static const GFModuleApi kApi = {
      sizeof(GFModuleApi),
      GF_SDK_ABI_VERSION,
      "com.Example.MixedCase",
      "1.0.0",
      [](const GFHostApi*, void*) -> int { return 0; },
      [](GFModuleEvent*) -> int { return 0; },
      []() -> int { return 0; },
      []() {},
  };
  EXPECT_FALSE(Module::Module(&kApi, QString()).IsGood());
}

// The pre-decrypt decoder, through the real gates. Once its module starts to
// deactivate, a decoder is never entered again -- and the Host's decrypt goes
// on as if it had never been there.
TEST(ModuleLifecycleTest, ADeactivatedDecoderIsNeverEnteredAndDecryptGoesOn) {
  using M = ProbeModule<20>;
  M::P().register_decoder = true;
  M::Register({"editor"});
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  ASSERT_TRUE(Manager().IsModuleActivated(M::Id()));
  ASSERT_TRUE(UI::CommandRegistry::Instance()
                  .ProvidersWithFlag(gf::cmd::kInputDecoder)
                  .contains(M::Id() + ".decode"));

  const auto run = []() {
    auto done = std::make_shared<std::atomic<int>>(0);
    auto kind = std::make_shared<UI::CodecStageResult::Kind>();
    UI::CodecStage::RunDecoders(GFBuffer(QByteArray("plain words, no token")),
                                [done, kind](UI::CodecStageResult r) {
                                  *kind = r.kind;
                                  ++*done;
                                });
    WaitFor([&] { return done->load() != 0; }, 10000);
    EXPECT_EQ(done->load(), 1);
    return *kind;
  };

  EXPECT_EQ(run(), UI::CodecStageResult::Kind::kNotHandled);
  EXPECT_EQ(M::P().decodes.load(), 1) << "an active decoder is asked";

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
  EXPECT_TRUE(Module::ModuleEntryGate(M::Id()).IsClosed());

  EXPECT_EQ(run(), UI::CodecStageResult::Kind::kNotHandled);
  EXPECT_EQ(M::P().decodes.load(), 1) << "a deactivated decoder is not";
}

// The module ABI is C. An exception a module lets out of activate() is a
// refusal: it used to leave the module stuck in Activating, with its gate open
// and its grant minted, and every later activation or deactivation refused.
TEST(ModuleLifecycleTest, AnExceptionOutOfActivateIsAFailedActivation) {
  using M = ProbeModule<23>;
  M::P().throw_on_activate = true;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();

  EXPECT_EQ(M::P().activates, 1);
  const auto snapshot = SnapshotOf(M::Id());
  ASSERT_TRUE(snapshot.has_value());
  EXPECT_EQ(snapshot->state, Module::ModuleLifecycleState::kFAILED);
  EXPECT_TRUE(Manager().GetModuleListening(M::Id()).isEmpty());
  EXPECT_FALSE(HasCommand(M::Id() + ".probe"));
  EXPECT_TRUE(Module::ModuleEntryGate(M::Id()).IsClosed());
  EXPECT_EQ(M::P().host->buffer->new_from_bytes(M::P().host->context, "x", 1),
            nullptr)
      << "the grant went with the attempt";

  // Not stuck: it can be activated again once it stops throwing.
  M::P().throw_on_activate = false;
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  EXPECT_TRUE(Manager().IsModuleActivated(M::Id()));
  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
}

// A handler that throws still owes the trigger its answer: whoever waits on
// the callback is told it failed rather than waiting forever.
TEST(ModuleLifecycleTest, AnExceptionOutOfExecuteIsAnsweredAsAFailure) {
  using M = ProbeModule<24>;
  M::P().throw_on_execute = true;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  ASSERT_TRUE(Manager().IsModuleActivated(M::Id()));

  auto heard = std::make_shared<Heard>();
  Trigger(24, heard);
  DrainModuleRunner();
  ASSERT_TRUE(WaitFor([&] { return heard->Count() == 1; }));
  {
    const QMutexLocker lock(&heard->mutex);
    EXPECT_EQ(heard->answers[0].first, M::Id());
    EXPECT_EQ(heard->answers[0].second.value("ret"), GFBuffer(QString("-1")));
  }
  EXPECT_TRUE(Manager().IsModuleActivated(M::Id()));

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
}

TEST(ModuleLifecycleTest, AnExceptionOutOfDeactivateStillDeactivates) {
  using M = ProbeModule<25>;
  M::P().throw_on_deactivate = true;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  ASSERT_TRUE(Manager().IsModuleActivated(M::Id()));

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();

  EXPECT_EQ(M::P().deactivates, 1);
  EXPECT_FALSE(Manager().IsModuleActivated(M::Id()));
  EXPECT_FALSE(HasCommand(M::Id() + ".probe"));
  EXPECT_TRUE(Module::ModuleEntryGate(M::Id()).IsClosed());
}

// A deactivation run by a thread that is itself inside the module -- the
// module runner spinning a nested event loop in the module's own code, which
// runs the deactivation queued behind it -- counted as drained, because the
// wait does not wait for the waiting thread. The hook then ran under a live
// frame of the module, and that frame resumed in what the hook had freed.
TEST(ModuleLifecycleTest, ADeactivationUnderTheModulesOwnFrameSkipsItsHook) {
  using M = ProbeModule<26>;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  ASSERT_TRUE(Manager().IsModuleActivated(M::Id()));

  // The runner enters the module and stays inside, as it does while the
  // module's code spins a loop.
  auto& own = Module::ModuleEntryGate(M::Id());
  ASSERT_TRUE(OnModuleRunner([&own]() { return own.TryEnter(); }));

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
  EXPECT_FALSE(Manager().IsModuleActivated(M::Id()));
  EXPECT_EQ(M::P().deactivates, 0)
      << "the hook ran under a live frame of the module";

  // Nor is it activated under that frame.
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  EXPECT_FALSE(Manager().IsModuleActivated(M::Id()));
  EXPECT_EQ(M::P().activates, 1);

  ASSERT_TRUE(OnModuleRunner([&own]() {
    own.Leave();
    return true;
  }));
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  EXPECT_TRUE(Manager().IsModuleActivated(M::Id()));
  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
  EXPECT_EQ(M::P().deactivates, 1);
}

// Shutdown gave each module a drain deadline of its own, inside a caller that
// waits a fixed 5 s for all of them: two modules with a call stuck inside
// outlasted it, and teardown went on beside a runner still inside a module.
// It also ran the unregister hook of a module whose deactivate hook had been
// skipped for exactly that call, freeing what the call was using.
TEST(ModuleLifecycleTest, ShutdownSharesOneDrainAndSparesAModuleStillInUse) {
  using A = ProbeModule<27>;
  using B = ProbeModule<28>;
  using Idle = ProbeModule<29>;
  A::Register();
  B::Register();
  Idle::Register();
  Manager().ActiveModule(A::Id());
  Manager().ActiveModule(B::Id());
  Manager().ActiveModule(Idle::Id());
  DrainModuleRunner();
  ASSERT_TRUE(Manager().IsModuleActivated(A::Id()));
  ASSERT_TRUE(Manager().IsModuleActivated(B::Id()));
  ASSERT_TRUE(Manager().IsModuleActivated(Idle::Id()));

  // A call into each of two modules that does not return.
  auto& a = Module::ModuleEntryGate(A::Id());
  auto& b = Module::ModuleEntryGate(B::Id());
  ASSERT_TRUE(a.TryEnter());
  ASSERT_TRUE(b.TryEnter());

  QElapsedTimer elapsed;
  elapsed.start();
  ASSERT_TRUE(OnModuleRunner([]() {
    Manager().DeactivateAndUnregisterForShutdown(
        {A::Id(), B::Id(), Idle::Id()});
    return true;
  }));
  EXPECT_LT(elapsed.elapsed(), 2 * Module::kModuleEntryDrainTimeoutMs)
      << "each stuck module waited a drain of its own";

  EXPECT_EQ(A::P().deactivates, 0);
  EXPECT_EQ(B::P().deactivates, 0);
  EXPECT_EQ(A::P().unregisters, 0)
      << "unregistered beside a call still inside it";
  EXPECT_EQ(B::P().unregisters, 0);
  EXPECT_EQ(Idle::P().deactivates, 1);
  EXPECT_EQ(Idle::P().unregisters, 1);

  a.Leave();
  b.Leave();
}

// A deactivation answers what the module still owes, as a failure. An event
// already queued to it used to be delivered all the same once a reactivation
// had reopened its gate, and the module acted on an event its caller had
// seen fail.
TEST(ModuleLifecycleTest, AnEventFailedByADeactivationIsNotDeliveredAfterIt) {
  using M = ProbeModule<30>;
  M::Register();
  Manager().ActiveModule(M::Id());
  DrainModuleRunner();
  ASSERT_TRUE(Manager().IsModuleActivated(M::Id()));

  // Hold the runner, so the tasks below run in the order they are queued:
  // deactivate, activate, then the event's delivery.
  std::promise<void> release;
  const auto held = release.get_future().share();
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_Module)
      ->PostTask(new Thread::Task(
          [held](const DataObjectPtr&) -> int {
            held.wait();
            return 0;
          },
          "test/hold"));
  Manager().DeactivateModule(M::Id());
  Manager().ActiveModule(M::Id());
  auto heard = std::make_shared<Heard>();
  Trigger(30, heard);  // still active here, so it is asked
  release.set_value();
  DrainModuleRunner();

  ASSERT_TRUE(WaitFor([&] { return heard->Count() == 1; }));
  {
    const QMutexLocker lock(&heard->mutex);
    EXPECT_EQ(heard->answers[0].second.value("ret"), GFBuffer(QString("-1")));
  }
  EXPECT_TRUE(Manager().IsModuleActivated(M::Id()));
  EXPECT_EQ(M::P().executes, 0)
      << "the module handled an event its caller was told had failed";

  Manager().DeactivateModule(M::Id());
  DrainModuleRunner();
}

}  // namespace GpgFrontend::Test
