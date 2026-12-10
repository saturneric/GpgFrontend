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

#include <QDir>
#include <QLockFile>
#include <QTemporaryDir>
#include <future>
#include <map>

#include "MobileTest.h"
#include "core/profile/ProfileLock.h"
#include "crypto/BiometricUnlock.h"
#include "shell/present/ProfileLoadErrorText.h"
#include "startup/InteractionBridge.h"
#include "startup/MobileProfileLoaderDelegate.h"

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::InteractionBridge;
using GpgFrontend::Mobile::MobileProfileLoaderDelegate;
using GpgFrontend::Mobile::PinEntryName;
using GpgFrontend::Mobile::SetUnlockPlatformForTest;
using GpgFrontend::Mobile::UnlockPlatform;

namespace {

auto HeldBy(const QString& root) -> ProfileLockResult {
  ProfileLockResult held;
  held.status = ProfileLockStatus::kHELD_ELSEWHERE;
  held.path = root + "/profile.lock";
  held.pid = 4242;
  held.host = "elsewhere";
  return held;
}

constexpr auto kKeyPath = "/profiles/phone/secure/app.key";

/// Biometrics as the test says: what the vault holds, what a check answers,
/// what was sealed and forgotten. Interface thread only.
struct PinVault {
  std::map<QString, QString> saved;
  BiometricStatus check = BiometricStatus::kOK;
  QStringList forgotten;
  int checks = 0;

  auto Platform() -> UnlockPlatform {
    auto platform = UnlockPlatform::System();
    platform.biometric_available = []() { return true; };
    platform.has_secret = [this](const QString& entry) {
      return saved.count(entry) > 0;
    };
    platform.forget_secret = [this](const QString& entry) {
      saved.erase(entry);
      forgotten << entry;
    };
    platform.seal = [this](const QString& entry, const GFBuffer& secret,
                           const BiometricTexts&, BiometricCallback done) {
      saved[entry] = secret.ConvertToQString();
      if (done) done({BiometricStatus::kOK, {}});
    };
    platform.open = [this](const QString& entry, const BiometricTexts&,
                           BiometricCallback done) {
      ++checks;
      done({check, check == BiometricStatus::kOK ? GFBuffer(saved[entry])
                                                 : GFBuffer()});
    };
    return platform;
  }
};

/// A PinVault in use for as long as it lives.
class VaultInUse {
 public:
  VaultInUse() {
    RunOnMainThread([this]() { SetUnlockPlatformForTest(vault_.Platform()); });
  }
  ~VaultInUse() {
    RunOnMainThread([]() { SetUnlockPlatformForTest(std::nullopt); });
  }
  VaultInUse(const VaultInUse&) = delete;
  auto operator=(const VaultInUse&) -> VaultInUse& = delete;

  /// Read or change the vault on its thread.
  template <typename T>
  auto With(const std::function<T(PinVault&)>& what) -> T {
    T value{};
    RunOnMainThread([this, &what, &value]() { value = what(vault_); });
    return value;
  }

 private:
  PinVault vault_;
};

}  // namespace

// A PIN saved for biometric unlock opens the profile with no question.
TEST(MobileProfileLoaderDelegateTest, ASavedPinOpensWithBiometrics) {
  VaultInUse vault;
  vault.With<bool>([](PinVault& v) {
    v.saved[PinEntryName(kKeyPath)] = "24682468";
    return true;
  });
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  const auto answer = std::async(std::launch::async, [&]() {
                        return delegate.AskAppKeyPin({.key_path = kKeyPath});
                      }).get();
  EXPECT_EQ(answer.action, AppKeyPinAnswer::Action::kUsePin);
  EXPECT_EQ(answer.pin.ConvertToQByteArray(), QByteArray("24682468"));
  EXPECT_TRUE(bridge.Current().isEmpty());

  // It was wrong (changed elsewhere): forgotten, and the PIN is typed.
  auto retried = std::async(std::launch::async, [&]() {
    return delegate.AskAppKeyPin({.failures = 1, .key_path = kKeyPath});
  });
  ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
  EXPECT_TRUE(vault.With<QStringList>([](PinVault& v) { return v.forgotten; })
                  .contains(PinEntryName(kKeyPath)));
  EXPECT_EQ(vault.With<int>([](PinVault& v) { return v.checks; }), 1);
  bridge.answer(bridge.Current().value("id").toInt(),
                QVariantMap{{"action", "pin"}, {"pin", "13571357"}});
  EXPECT_EQ(retried.get().pin.ConvertToQByteArray(), QByteArray("13571357"));
}

// Turned down, the check gives way to the PIN sheet.
TEST(MobileProfileLoaderDelegateTest, ATurnedDownCheckAsksForThePin) {
  VaultInUse vault;
  vault.With<bool>([](PinVault& v) {
    v.saved[PinEntryName(kKeyPath)] = "24682468";
    v.check = BiometricStatus::kUSE_FALLBACK;
    return true;
  });
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  auto answered = std::async(std::launch::async, [&]() {
    return delegate.AskAppKeyPin({.key_path = kKeyPath});
  });
  ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
  EXPECT_TRUE(bridge.Current().value("biometric").toBool());
  bridge.decline(bridge.Current().value("id").toInt());
  EXPECT_EQ(answered.get().action, AppKeyPinAnswer::Action::kQuit);
}

// Saved only once the profile has opened with it: a wrong PIN never is.
TEST(MobileProfileLoaderDelegateTest, ARememberedPinIsSavedOnceItOpened) {
  VaultInUse vault;
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);
  const auto entry = PinEntryName(kKeyPath);

  const auto ask = [&](int failures, const QString& pin) {
    auto answered = std::async(std::launch::async, [&]() {
      return delegate.AskAppKeyPin(
          {.failures = failures, .key_path = kKeyPath});
    });
    EXPECT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
    EXPECT_TRUE(bridge.Current().value("biometric").toBool());
    bridge.answer(
        bridge.Current().value("id").toInt(),
        QVariantMap{{"action", "pin"}, {"pin", pin}, {"remember", true}});
    return answered.get();
  };

  ask(0, "wrong one");
  ask(1, "24682468");
  EXPECT_FALSE(vault.With<bool>(
      [&entry](PinVault& v) { return v.saved.count(entry) > 0; }));

  delegate.ProfileOpened();
  ASSERT_TRUE(PollUntil([&vault, &entry]() {
    return vault.With<bool>(
        [&entry](PinVault& v) { return v.saved.count(entry) > 0; });
  }));
  EXPECT_EQ(
      vault.With<QString>([&entry](PinVault& v) { return v.saved[entry]; }),
      QString("24682468"));
}

TEST(MobileProfileLoaderDelegateTest, ForcingIsAlwaysAsked) {
  // A "yes" is a force; a holder that has gone is the loader's to find, by
  // trying once more, never the delegate's to assume.
  QTemporaryDir root;
  ASSERT_TRUE(root.isValid());
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  auto decided = std::async(std::launch::async, [&]() {
    return delegate.ConfirmForceUnlock(HeldBy(root.path()));
  });
  ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
  bridge.CancelAll();
  EXPECT_FALSE(decided.get());
}

TEST(MobileProfileLoaderDelegateTest, ALiveLockIsOnlyForcedByAPerson) {
  QTemporaryDir root;
  ASSERT_TRUE(root.isValid());
  QLockFile live(root.path() + "/profile.lock");
  ASSERT_TRUE(live.tryLock(0));

  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  for (const bool choice : {false, true}) {
    auto decided = std::async(std::launch::async, [&]() {
      return delegate.ConfirmForceUnlock(HeldBy(root.path()));
    });
    ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
    const auto question = bridge.Current();
    EXPECT_EQ(question.value("kind").toString(), "confirm_force_unlock");
    EXPECT_EQ(question.value("host").toString(), "elsewhere");
    // In the desktop's words, from the shell.
    const auto texts = BuildProfileLockConflictTexts(HeldBy(root.path()));
    EXPECT_EQ(question.value("text").toString(), texts.subtitle);
    EXPECT_EQ(question.value("note").toString(), texts.note);
    EXPECT_EQ(question.value("rows").toList().size(), texts.rows.size());
    bridge.answer(question.value("id").toInt(), choice);
    EXPECT_EQ(decided.get(), choice);
  }

  // Declined, or cancelled by a shutdown: never forced.
  auto declined = std::async(std::launch::async, [&]() {
    return delegate.ConfirmForceUnlock(HeldBy(root.path()));
  });
  ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
  bridge.CancelAll();
  EXPECT_FALSE(declined.get());
}

// A lost key is explained before it is reset, in the desktop's words.
TEST(MobileProfileLoaderDelegateTest, AResetIsExplainedInTheDesktopsWords) {
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  auto decided = std::async(std::launch::async, [&]() {
    return delegate.ConfirmKeyReset(ProfileKeyResetReason::kKEY_FILE_MISSING);
  });
  ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
  const auto question = bridge.Current();
  const auto words =
      DescribeProfileKeyReset(ProfileKeyResetReason::kKEY_FILE_MISSING);
  ASSERT_TRUE(words.has_value());
  EXPECT_EQ(question.value("reason").toString(), "key_file_missing");
  EXPECT_EQ(question.value("text").toString(), words->text);
  EXPECT_EQ(question.value("informative").toString(), words->informative);
  EXPECT_EQ(question.value("detail").toString(), words->detail);
  bridge.answer(question.value("id").toInt(), false);
  EXPECT_FALSE(decided.get());
}

// The key is reset only when the person says yes twice, as on the desktop:
// a single tap on the reset never destroys the profile key.
TEST(MobileProfileLoaderDelegateTest, AResetIsConfirmedTwice) {
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  for (const bool confirm : {false, true}) {
    auto decided = std::async(std::launch::async, [&]() {
      return delegate.ConfirmKeyReset(
          ProfileKeyResetReason::kKEYCHAIN_SECRET_LOST);
    });
    ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
    const auto first = bridge.Current();
    EXPECT_FALSE(first.value("again").toBool());
    bridge.answer(first.value("id").toInt(), true);

    ASSERT_TRUE(PollUntil([&bridge, &first]() {
      return bridge.Current().value("id") != first.value("id") &&
             !bridge.Current().isEmpty();
    }));
    const auto second = bridge.Current();
    EXPECT_EQ(second.value("kind").toString(), "confirm_key_reset");
    EXPECT_EQ(second.value("reason").toString(), "keychain_secret_lost");
    EXPECT_TRUE(second.value("again").toBool());
    EXPECT_TRUE(second.value("text").toString().contains("permanently"));
    bridge.answer(second.value("id").toInt(), confirm);
    EXPECT_EQ(decided.get(), confirm);
  }

  // Turned down the first time: not asked again.
  auto declined = std::async(std::launch::async, [&]() {
    return delegate.ConfirmKeyReset(ProfileKeyResetReason::kKEY_FILE_MISSING);
  });
  ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
  bridge.decline(bridge.Current().value("id").toInt());
  EXPECT_FALSE(declined.get());
  EXPECT_TRUE(bridge.Current().isEmpty());
}

TEST(MobileProfileLoaderDelegateTest, ThePinIsWhatThePersonTyped) {
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  auto answered = std::async(std::launch::async, [&]() {
    return delegate.AskAppKeyPin({.creating = false, .failures = 1});
  });
  ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
  const auto question = bridge.Current();
  EXPECT_EQ(question.value("kind").toString(), "app_key_pin");
  EXPECT_EQ(question.value("failures").toInt(), 1);
  bridge.answer(question.value("id").toInt(),
                QVariantMap{{"action", "pin"}, {"pin", "2468"}});

  const auto answer = answered.get();
  EXPECT_EQ(answer.action, AppKeyPinAnswer::Action::kUsePin);
  EXPECT_EQ(answer.pin.ConvertToQByteArray(), QByteArray("2468"));
}

TEST(MobileProfileLoaderDelegateTest, ADeclinedPinQuits) {
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  auto answered = std::async(std::launch::async,
                             [&]() { return delegate.AskAppKeyPin({}); });
  ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
  bridge.decline(bridge.Current().value("id").toInt());
  EXPECT_EQ(answered.get().action, AppKeyPinAnswer::Action::kQuit);
}

TEST(MobileProfileLoaderDelegateTest, AForgottenPinIsResetOnlyWhenConfirmed) {
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  for (const bool confirm : {false, true}) {
    auto answered = std::async(std::launch::async, [&]() {
      return delegate.AskAppKeyPin({.creating = false, .failures = 3});
    });
    ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
    bridge.answer(bridge.Current().value("id").toInt(),
                  QVariantMap{{"action", "reset"}});

    // The loader takes a reset as decided, so it is asked here.
    ASSERT_TRUE(PollUntil([&bridge]() {
      return bridge.Current().value("kind").toString() == "confirm_key_reset";
    }));
    EXPECT_EQ(bridge.Current().value("reason").toString(), "pin_forgotten");
    // Asked for, so not explained: the sheet says only what it costs.
    EXPECT_FALSE(bridge.Current().contains("text"));
    const auto first = bridge.Current().value("id").toInt();
    bridge.answer(first, confirm);
    if (confirm) {
      // And confirmed once more.
      ASSERT_TRUE(PollUntil([&bridge, first]() {
        return bridge.Current().value("id").toInt() != first &&
               bridge.Current().value("again").toBool();
      }));
      bridge.answer(bridge.Current().value("id").toInt(), true);
    }

    // Declined: the PIN is asked again. Never as an empty PIN, which the
    // loader once took as a key file needing no secret at all.
    const auto answer = answered.get();
    EXPECT_EQ(answer.action, confirm ? AppKeyPinAnswer::Action::kResetKey
                                     : AppKeyPinAnswer::Action::kRetry);
    EXPECT_TRUE(answer.pin.Empty());
  }
}

/**
 * The PIN leaves the reply rather than being copied out of it, so the one
 * copy left on this side is the one that is wiped.
 */
TEST(MobileProfileLoaderDelegateTest, ThePinIsTakenOutOfTheReply) {
  QVariantMap reply{{"action", "pin"}, {"pin", QString("13572468")}};

  const auto pin = MobileProfileLoaderDelegate::TakePin(reply);

  EXPECT_EQ(pin.ConvertToQByteArray(), QByteArray("13572468"));
  EXPECT_FALSE(reply.contains("pin"));
  EXPECT_EQ(reply.value("action").toString(), "pin");
}

/**
 * What the store said is passed on, so the sheet can show more than "locked".
 */
TEST(MobileProfileLoaderDelegateTest, ALockedStoreSaysWhy) {
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  auto answered = std::async(std::launch::async, [&]() {
    return delegate.AskRetryLockedStore(
        {.device_locked = false, .attempts = 0, .detail = "keystore busy"});
  });
  ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
  EXPECT_EQ(bridge.Current().value("detail").toString(), "keystore busy");
  bridge.answer(bridge.Current().value("id").toInt(), false);
  EXPECT_FALSE(answered.get());
}

/**
 * A locked device holds the key back only until it is unlocked, so the one
 * question is whether to try again. It is never a reset: nothing in it may
 * reach the question that destroys the profile.
 */
TEST(MobileProfileLoaderDelegateTest, ALockedStoreIsRetriedNeverReset) {
  InteractionBridge bridge(nullptr);
  MobileProfileLoaderDelegate delegate(&bridge);

  for (const bool retry : {true, false}) {
    auto answered = std::async(std::launch::async, [&]() {
      return delegate.AskRetryLockedStore(
          {.device_locked = true, .attempts = 2, .detail = "locked"});
    });
    ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
    const auto question = bridge.Current();
    EXPECT_EQ(question.value("kind").toString(), "store_locked");
    EXPECT_TRUE(question.value("device_locked").toBool());
    EXPECT_EQ(question.value("attempts").toInt(), 2);
    if (retry) {
      bridge.answer(question.value("id").toInt(), true);
    } else {
      bridge.decline(question.value("id").toInt());
    }
    EXPECT_EQ(answered.get(), retry);
  }

  // Cancelled by a shutdown: stop, which costs nothing.
  auto cancelled = std::async(
      std::launch::async, [&]() { return delegate.AskRetryLockedStore({}); });
  ASSERT_TRUE(PollUntil([&bridge]() { return !bridge.Current().isEmpty(); }));
  EXPECT_NE(bridge.Current().value("kind").toString(), "confirm_key_reset");
  bridge.CancelAll();
  EXPECT_FALSE(cancelled.get());
}

}  // namespace GpgFrontend::Test::Mobile
