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

#include "GpgFrontendTest.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/thread/TaskRunnerGetter.h"
#include "ui/function/GpgOperaHelper.h"

namespace GpgFrontend::Test {

TEST(WaitForOperaTest, TheQueuedStartOfAnOperationNeverHasANullReceiver) {
  // Callers pass qApp->activeWindow(), which is null whenever no window of
  // this application is active — on X11 that includes the moment just after a
  // modal dialog closes, which is when a deep restart asks to write a packaged
  // profile back. A queued call to a null receiver is dropped without a word,
  // so the operation never started and the waiting dialog spun on it forever.
  EXPECT_EQ(UI::OperaStartContext(nullptr), qApp);
  EXPECT_NE(UI::OperaStartContext(nullptr), nullptr);
}

// The wait runs on the main thread: it makes a waiting dialog. Its state is
// shared, so an operation that reported after a wait that ended too early
// writes into something still alive.
TEST(WaitForOperaTest, TheWaitOutlivesAParentThatDiesWhileTheOperationRuns) {
  auto reported = std::make_shared<bool>(false);
  auto returned_after_report = std::make_shared<bool>(false);

  RunOnMainThread([=]() {
    QPointer<QWidget> parent = new QWidget();
    UI::GpgOperaHelper::WaitForOpera(
        parent, u"WaitForOperaTest"_s, [=](const UI::OperaWaitingHd& hd) {
          // The window goes first, as a key's details do when a refresh
          // closes them, and its waiting dialog with it; the operation
          // reports only after that.
          QTimer::singleShot(0, qApp, [parent]() { delete parent.data(); });
          QTimer::singleShot(50, qApp, [reported, hd]() {
            *reported = true;
            hd();
          });
        });
    *returned_after_report = *reported;
    delete parent.data();
  });

  EXPECT_TRUE(*returned_after_report)
      << "the wait ended before the operation reported";
}

// A start queued to a parent that is gone never runs, and nothing would ever
// report: the wait must end anyway.
TEST(WaitForOperaTest, AnOperationWhoseParentDiedBeforeItStartedEndsTheWait) {
  auto started = std::make_shared<bool>(false);

  RunOnMainThread([=]() {
    auto* parent = new QWidget();
    // Queued ahead of the start, which goes to the parent.
    QMetaObject::invokeMethod(
        qApp, [parent]() { delete parent; }, Qt::QueuedConnection);
    UI::GpgOperaHelper::WaitForOpera(parent, u"WaitForOperaTest"_s,
                                     [=](const UI::OperaWaitingHd& hd) {
                                       *started = true;
                                       hd();
                                     });
  });

  EXPECT_FALSE(*started);
}

// --- RunOffGuiThreadTest ----------------------------------------------------
//
// What the key export runs through: the work holds an operation lease on its
// key database, so a reload cannot reclaim the context under it, and a
// database already replaced is refused before anything runs.

namespace {

/// A generation no Runtime is ever current in, so the handle below never
/// shows up among the databases a run has.
constexpr int kNoRuntimeGeneration = 0x7fff0000;

}  // namespace

TEST(RunOffGuiThreadTest, ARetiredKeyDatabaseIsRefusedAndTheWorkNeverRuns) {
  // Nothing is built on the handle, so there is nothing to reclaim.
  const auto previous = SetRetiredChannelReclaimer([](int) {});
  // Above every handle a run issues, as the core tests take theirs.
  const auto handle = AllocateChannelHandle() + 0x100000;
  ASSERT_TRUE(RegisterChannelHandle(handle, u"retired-for-test"_s, true,
                                    kNoRuntimeGeneration));
  ASSERT_TRUE(RetireChannelHandle(handle));
  SetRetiredChannelReclaimer(previous);

  auto ran = std::make_shared<std::atomic_bool>(false);
  GFError err;
  RunOnMainThread([&]() {
    err = UI::GpgOperaHelper::RunOffGuiThread(nullptr, u"RunOffGuiThreadTest"_s,
                                              handle, [ran]() -> GFError {
                                                *ran = true;
                                                return {};
                                              });
  });

  EXPECT_FALSE(*ran);
  EXPECT_EQ(err.code, GFErrorCode::kNOT_OPERATIONAL);
}

TEST(RunOffGuiThreadTest, TheWorkHoldsAnOperationLeaseOnItsKeyDatabase) {
  const auto channel = kGpgFrontendDefaultChannel;
  if (!IsLiveChannelHandle(channel)) {
    GTEST_SKIP() << "no live default channel in this profile";
  }

  auto operations = std::make_shared<std::atomic_int>(-1);
  GFError err;
  RunOnMainThread([&]() {
    err = UI::GpgOperaHelper::RunOffGuiThread(
        nullptr, u"RunOffGuiThreadTest"_s, channel,
        [operations, channel]() -> GFError {
          *operations = LookupChannelHandle(channel).operations;
          return {};
        });
  });

  EXPECT_TRUE(err.Ok());
  EXPECT_GE(operations->load(), 1);
}

// --- GpgOperaContextHolderTest -------------------------------------------
//
// GpgOperaContextBasement owns a reference cycle: the operas it holds capture a
// GpgOperaContext that points strongly back at it. Nothing below constructs a
// widget, so these are safe on the worker thread the tests run on.

namespace {

// Builds the real cycle: a context from the basement, captured by an opera
// stored back inside that same basement.
void MakeOperaCycle(const QSharedPointer<UI::GpgOperaContextBasement>& base) {
  base->GetContextBuffer(UI::kFILE_CATEGORY)
      .append(GFBuffer(QString("plaintext")));

  auto context = UI::GetGpgOperaContextFromBasement(base, UI::kFILE_CATEGORY);
  ASSERT_NE(context, nullptr);

  base->operas.push_back(
      [context](const UI::OperaWaitingHd& /*hd*/) { (void)context; });
}

}  // namespace

TEST(GpgOperaContextHolderTest,
     TheBasementIsReleasedEvenWhenTheOperasNeverRan) {
  QWeakPointer<UI::GpgOperaContextBasement> weak;

  {
    UI::GpgOperaContextHolder holder;
    weak = holder.Base();
    MakeOperaCycle(holder.Base());
    ASSERT_FALSE(weak.isNull());
  }

  // Leaving the scope broke the cycle, so the keys and buffers are gone even
  // though nobody cleared operas by hand.
  EXPECT_TRUE(weak.isNull());
}

TEST(GpgOperaContextHolderTest, WithoutTheHolderTheSameCycleHoldsTheBasement) {
  QWeakPointer<UI::GpgOperaContextBasement> weak;

  {
    auto base = SecureCreateSharedObject<UI::GpgOperaContextBasement>();
    weak = base;
    MakeOperaCycle(base);
  }

  // This is the bug the holder exists to prevent: the last external reference
  // is gone and the basement is still alive.
  ASSERT_FALSE(weak.isNull());

  // Clearing by hand is what every exec helper has to remember to do.
  weak.toStrongRef()->operas.clear();
  EXPECT_TRUE(weak.isNull());
}

TEST(GpgOperaContextHolderTest, AnOperaStillInFlightKeepsTheBasementAlive) {
  QWeakPointer<UI::GpgOperaContextBasement> weak;
  UI::OperaWaitingCb queued;

  {
    UI::GpgOperaContextHolder holder;
    weak = holder.Base();
    MakeOperaCycle(holder.Base());

    // What WaitForMultipleOperas does when it queues a start: it captures by
    // value, so the queued copy owns its own strong reference.
    queued = holder->operas.front();
  }

  // The holder is gone, but the in-flight copy must still be able to write its
  // result. This is why clearing the container is safe mid-operation, and it
  // would fail loudly if context->base were ever weakened.
  EXPECT_FALSE(weak.isNull());

  queued = nullptr;
  EXPECT_TRUE(weak.isNull());
}

TEST(GpgOperaContextHolderTest,
     TheHolderToleratesOperasThatWereAlreadyCleared) {
  QWeakPointer<UI::GpgOperaContextBasement> weak;

  {
    UI::GpgOperaContextHolder holder;
    weak = holder.Base();
    MakeOperaCycle(holder.Base());

    // The exec helpers still clear explicitly, to release the buffers when the
    // work is done rather than when the slot happens to return. The holder's
    // backstop must not mind.
    holder->operas.clear();
    EXPECT_TRUE(holder->operas.isEmpty());
  }

  EXPECT_TRUE(weak.isNull());
}

TEST(GpgOperaContextHolderTest, ArrowAccessReachesTheOwnedBasement) {
  UI::GpgOperaContextHolder holder;

  holder->ascii = true;
  EXPECT_TRUE(holder.Base()->ascii);
  EXPECT_EQ(holder.operator->(), holder.Base().data());
}

// Symmetric file encryption asks for one password up front only when it
// covers more than one item; with recipients there is no password to ask.
TEST(GpgOperaContextTest, SharedSymmetricPassphraseOnlyForSeveralItems) {
  using UI::WantsSharedSymmetricPassphrase;

  UI::GpgOperaContextBasement none;
  EXPECT_FALSE(WantsSharedSymmetricPassphrase(none));

  UI::GpgOperaContextBasement one_file;
  one_file.GetContextPath(UI::kFILE_CATEGORY).append("/tmp/a.txt");
  EXPECT_FALSE(WantsSharedSymmetricPassphrase(one_file));

  UI::GpgOperaContextBasement one_folder;
  one_folder.GetContextPath(UI::kARCHIVE_CATEGORY).append("/tmp/dir");
  EXPECT_FALSE(WantsSharedSymmetricPassphrase(one_folder));

  UI::GpgOperaContextBasement two_files;
  two_files.GetContextPath(UI::kFILE_CATEGORY) << "/tmp/a.txt" << "/tmp/b.txt";
  EXPECT_TRUE(WantsSharedSymmetricPassphrase(two_files));

  UI::GpgOperaContextBasement file_and_folder;
  file_and_folder.GetContextPath(UI::kFILE_CATEGORY).append("/tmp/a.txt");
  file_and_folder.GetContextPath(UI::kARCHIVE_CATEGORY).append("/tmp/dir");
  EXPECT_TRUE(WantsSharedSymmetricPassphrase(file_and_folder));

  UI::GpgOperaContextBasement with_keys;
  with_keys.GetContextPath(UI::kFILE_CATEGORY) << "/tmp/a.txt" << "/tmp/b.txt";
  with_keys.keys.append(GpgAbstractKeyPtr{});
  EXPECT_FALSE(WantsSharedSymmetricPassphrase(with_keys));
}

// Building the operations of a category only reads the basement.
TEST(GpgOperaContextTest, AMissingCategoryIsNotAdded) {
  auto base = QSharedPointer<UI::GpgOperaContextBasement>::create();
  EXPECT_TRUE(
      UI::GetGpgOperaContextFromBasement(base, UI::kARCHIVE_CATEGORY).isNull());
  EXPECT_TRUE(base->categories.isEmpty());
}

// A batch runs its archive operations one at a time on the GPG runner itself:
// their other half (packing or unpacking) runs on the single IO thread.
TEST(GpgOperaContextTest, ArchiveOperationsAreMarkedToRunOneAtATime) {
  UI::GpgOperaContextHolder holder;
  holder->GetContextPath(UI::kFILE_CATEGORY) << "/tmp/a.txt" << "/tmp/b.txt";
  holder->GetContextOutPath(UI::kFILE_CATEGORY)
      << "/tmp/a.txt.gpg" << "/tmp/b.txt.gpg";
  holder->GetContextPath(UI::kARCHIVE_CATEGORY) << "/tmp/dir";
  holder->GetContextOutPath(UI::kARCHIVE_CATEGORY) << "/tmp/dir.tar.gpg";

  const auto factory = [](QSharedPointer<UI::GpgOperaContext>&, int,
                          int) -> UI::OperaWaitingCb {
    return [](const UI::OperaWaitingHd& hd) { hd(); };
  };
  UI::GpgOperaHelper::BuildOperas(holder.Base(), UI::kFILE_CATEGORY, 0,
                                  factory);
  UI::GpgOperaHelper::BuildOperas(holder.Base(), UI::kARCHIVE_CATEGORY, 0,
                                  factory);

  ASSERT_EQ(holder->operas.size(), 3);
  EXPECT_EQ(holder->opera_exclusive, (QList<bool>{false, false, true}));

  const auto plan =
      UI::GpgOperaHelper::PlanOf(*holder.Base(), OpenPGPEngine::kRPGP);
  EXPECT_EQ(plan.exclusive, holder->opera_exclusive);
  EXPECT_EQ(plan.lanes, UI::GpgOperaHelper::BatchLanes());
  EXPECT_FALSE(plan.prime);
}

// Operations that may ask for a passphrase run the first one alone; how many
// run at once never drops below one.
TEST(GpgOperaContextTest, ABatchThatMayAskForAPassphraseIsPrimed) {
  UI::GpgOperaContextBasement base;
  base.may_ask_passphrase = true;
  EXPECT_TRUE(UI::GpgOperaHelper::PlanOf(base, OpenPGPEngine::kRPGP).prime);

  // A chosen number is used as it is, up to the lanes there are; 0 is Auto.
  // GnuPG decrypts and signs one at a time whatever is chosen: gpg-agent does
  // one key operation at a time. It encrypts and verifies on as many lanes.
  using UI::GpgOperaHelper;
  constexpr auto kRPGP = OpenPGPEngine::kRPGP;
  constexpr auto kGNUPG = OpenPGPEngine::kGNUPG;
  UI::GpgOperaContextBasement encrypting;
  auto settings = GetSettings();
  const auto saved = SettingItems::kParallelFileOperations.Read(settings);
  SettingItems::kParallelFileOperations.Write(settings, 3);
  EXPECT_EQ(GpgOperaHelper::BatchLanes(), 3);
  EXPECT_EQ(GpgOperaHelper::PlanOf(base, kRPGP).lanes, 3);
  EXPECT_EQ(GpgOperaHelper::PlanOf(base, kGNUPG).lanes, 1);
  EXPECT_TRUE(GpgOperaHelper::PlanOf(base, kGNUPG).prime);
  EXPECT_EQ(GpgOperaHelper::PlanOf(encrypting, kGNUPG).lanes, 3);
  EXPECT_EQ(GpgOperaHelper::PlanOf(encrypting, kRPGP).lanes, 3);
  SettingItems::kParallelFileOperations.Write(settings, 1);
  EXPECT_EQ(GpgOperaHelper::BatchLanes(), 1);
  SettingItems::kParallelFileOperations.Write(settings, 1000);
  EXPECT_EQ(GpgOperaHelper::BatchLanes(),
            int{Thread::TaskRunnerGetter::kMaxGpgLanes});
  SettingItems::kParallelFileOperations.Write(settings, 0);
  EXPECT_GE(GpgOperaHelper::BatchLanes(), 1);
  EXPECT_LE(GpgOperaHelper::BatchLanes(), 8);
  EXPECT_EQ(GpgOperaHelper::PlanOf(base, kGNUPG).lanes, 1);
  SettingItems::kParallelFileOperations.Write(settings, saved);

  // The default plan is the plain one-at-a-time batch.
  const UI::BatchPlan plain;
  EXPECT_EQ(plain.lanes, 1);
  EXPECT_FALSE(plain.prime);
}

}  // namespace GpgFrontend::Test
