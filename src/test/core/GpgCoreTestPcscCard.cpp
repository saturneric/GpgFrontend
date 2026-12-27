/*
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

#include <QScopeGuard>
#include <atomic>

#include "GpgFrontendTest.h"
#include "plat/common/PcscCard.h"

// Cards through PC/SC, with a library that answers from a script instead of the
// system's: what this machine has in its readers must not matter.

namespace GpgFrontend::Test {

namespace {

using namespace PcscAbi;  // NOLINT(google-build-using-namespace)

/// The system's side: its service, its readers and what was asked of them.
struct FakeService {
  bool running = true;
  QList<QByteArray> readers;
  QMap<QByteArray, Dword> states;  ///< of each reader, in the library's words
  std::uint32_t connect_result = kSuccess;
  std::uint32_t begin_result = kSuccess;  ///< of the first try only
  std::uint32_t transmit_result = kSuccess;
  QByteArray properties;  ///< what the reader says about itself
  Context context = 0;
  QStringList calls;
  QByteArray connected;
  std::uint32_t end_result = kSuccess;
  int resets = 0;
};

/// Whether another program holds a transaction on the card, and how many
/// contexts were given back. Read by the thread that waits for the card.
std::atomic_bool g_held_elsewhere{false};
std::atomic_int g_released{0};
/// Where PC/SC waits for the other program: pcscd already when it connects,
/// the others when a transaction begins.
bool g_waits_in_connect = false;

/// As PC/SC: for as long as it takes.
void WaitForTheOther() {
  while (g_held_elsewhere) QThread::msleep(1);
}

FakeService g_service;

auto Result(std::uint32_t code) -> Long { return static_cast<Long>(code); }

Long GF_PCSC_CALL Establish(Dword, const void*, const void*, Context* context) {
  if (!g_service.running) return Result(kNoService);
  *context = ++g_service.context;
  g_service.calls << u"establish"_s;
  return 0;
}

Long GF_PCSC_CALL Release(Context) {
  g_service.calls << u"release"_s;
  ++g_released;
  return 0;
}

Long GF_PCSC_CALL ListReaders(Context context, const char*, char* names,
                              Dword* length) {
  if (!g_service.running || context != g_service.context) {
    return Result(kServiceStopped);
  }
  if (g_service.readers.isEmpty()) return Result(kNoReaders);
  QByteArray list;
  for (const auto& reader : g_service.readers) list += reader + '\0';
  list += '\0';
  if (names != nullptr) std::copy(list.begin(), list.end(), names);
  *length = static_cast<Dword>(list.size());
  return 0;
}

Long GF_PCSC_CALL StatusChange(Context, Dword timeout, ReaderState* states,
                               Dword count) {
  bool changed = false;
  for (Dword i = 0; i < count; ++i) {
    const auto now = g_service.states.value(states[i].reader);
    changed = changed || states[i].current_state != now;
    states[i].event_state = now | kStateChanged;
  }
  return changed || timeout == 0 ? 0 : Result(kTimeout);
}

Long GF_PCSC_CALL Connect(Context, const char* reader, Dword share, Dword,
                          Handle* card, Dword* protocol) {
  EXPECT_EQ(share, kShareShared);
  if (g_waits_in_connect) WaitForTheOther();
  if (g_service.connect_result != kSuccess) {
    return Result(g_service.connect_result);
  }
  g_service.connected = reader;
  *card = 7;
  *protocol = kProtocolT1;
  g_service.calls << u"connect"_s;
  return 0;
}

Long GF_PCSC_CALL Reconnect(Handle, Dword, Dword, Dword initialization,
                            Dword*) {
  EXPECT_EQ(initialization, kLeaveCard);
  g_service.calls << u"reconnect"_s;
  return 0;
}

Long GF_PCSC_CALL Disconnect(Handle, Dword disposition) {
  g_service.calls << u"disconnect"_s;
  if (disposition == kResetTheCard) ++g_service.resets;
  return 0;
}

Long GF_PCSC_CALL Begin(Handle) {
  WaitForTheOther();
  g_service.calls << u"begin"_s;
  return Result(std::exchange(g_service.begin_result, kSuccess));
}

Long GF_PCSC_CALL End(Handle, Dword disposition) {
  g_service.calls << u"end"_s;
  if (g_service.end_result != kSuccess) return Result(g_service.end_result);
  if (disposition == kResetTheCard) ++g_service.resets;
  return 0;
}

Long GF_PCSC_CALL Transmit(Handle, const IoRequest* request,
                           const unsigned char* command, Dword command_len,
                           IoRequest*, unsigned char* answer,
                           Dword* answer_len) {
  EXPECT_EQ(request->protocol, kProtocolT1);
  if (g_service.transmit_result != kSuccess) {
    return Result(g_service.transmit_result);
  }
  // The command back, and that all is well.
  std::copy(command, command + command_len, answer);
  answer[command_len] = 0x90;
  answer[command_len + 1] = 0x00;
  *answer_len = command_len + 2;
  return 0;
}

Long GF_PCSC_CALL Control(Handle, Dword code, const void*, Dword, void* output,
                          Dword, Dword* returned) {
  const auto answer =
      code == kGetFeatures ? QByteArray::fromHex("0604000000011204AABBCCDD")
      : code == static_cast<Dword>(0xAABBCCDD) ? g_service.properties
                                               : QByteArray();
  if (answer.isEmpty()) return Result(0x80100016);
  std::copy(answer.begin(), answer.end(), static_cast<char*>(output));
  *returned = static_cast<Dword>(answer.size());
  return 0;
}

auto FakeApi() -> Api {
  Api api;
  api.establish = Establish;
  api.release = Release;
  api.list_readers = ListReaders;
  api.status_change = StatusChange;
  api.connect = Connect;
  api.reconnect = Reconnect;
  api.disconnect = Disconnect;
  api.begin = Begin;
  api.end = End;
  api.transmit = Transmit;
  api.control = Control;
  return api;
}

class PcscCardTest : public ::testing::Test {
 protected:
  void SetUp() override {
    g_service = {};
    g_service.readers = {"Empty", "Yubico YubiKey"};
    g_service.states = {{"Empty", 0x10},
                        {"Yubico YubiKey", 0x10000 | kStatePresent}};
    transport_ = MakePcscTransport([](QString*) { return FakeApi(); },
                                   std::chrono::milliseconds(50));
  }

  auto Connect(quint32 index) -> CardStatus {
    connection_.reset();
    return transport_->Connect(index, &connection_);
  }

  void HeldByAnother();

  std::unique_ptr<CardTransport> transport_;
  std::unique_ptr<CardConnection> connection_;
};

TEST_F(PcscCardTest, OnlyReadersWithACardAreCounted) {
  EXPECT_EQ(Connect(0), CardStatus::kOK);
  EXPECT_EQ(g_service.connected, "Yubico YubiKey");
  EXPECT_EQ(Connect(1), CardStatus::kNO_CARD);

  g_service.states["Empty"] = kStatePresent;
  EXPECT_EQ(Connect(0), CardStatus::kOK);
  EXPECT_EQ(g_service.connected, "Empty");
  EXPECT_EQ(Connect(1), CardStatus::kOK);
  EXPECT_EQ(g_service.connected, "Yubico YubiKey");
  EXPECT_EQ(Connect(2), CardStatus::kNO_CARD);

  // One that does not answer at all is no card to use.
  g_service.states["Empty"] = kStatePresent | kStateMute;
  EXPECT_EQ(Connect(0), CardStatus::kOK);
  EXPECT_EQ(g_service.connected, "Yubico YubiKey");
}

// Another program must neither get in between nor find the PIN verified.
TEST_F(PcscCardTest, ACardIsHeldWhileInUseAndResetAfterwards) {
  g_service.calls.clear();
  ASSERT_EQ(Connect(0), CardStatus::kOK);
  EXPECT_EQ(g_service.calls,
            (QStringList{u"establish"_s, u"connect"_s, u"begin"_s}));

  std::array<quint8, 16> answer{};
  size_t length = answer.size();
  const std::array<quint8, 4> command = {0x00, 0xA4, 0x04, 0x00};
  EXPECT_EQ(connection_->Transmit(command.data(), command.size(), answer.data(),
                                  &length),
            CardStatus::kOK);
  ASSERT_EQ(length, 6U);
  EXPECT_EQ(answer.at(1), 0xA4);
  EXPECT_EQ(answer.at(4), 0x90);

  g_service.calls.clear();
  connection_.reset();
  EXPECT_EQ(g_service.calls, (QStringList{u"end"_s, u"disconnect"_s}));
  EXPECT_EQ(g_service.resets, 1);

  // Refused the first time, it is reset by the second.
  ASSERT_EQ(Connect(0), CardStatus::kOK);
  g_service.end_result = kReaderUnavailable;
  connection_.reset();
  EXPECT_EQ(g_service.resets, 2);
}

TEST_F(PcscCardTest, FailuresSayWhatHappened) {
  g_service.connect_result = kSharingViolation;
  EXPECT_EQ(Connect(0), CardStatus::kBUSY);
  g_service.connect_result = kNoSmartcard;
  EXPECT_EQ(Connect(0), CardStatus::kREMOVED);
  g_service.connect_result = 0x80100066;  // the card does not answer
  EXPECT_EQ(Connect(0), CardStatus::kFAILED);
  EXPECT_EQ(connection_, nullptr);

  g_service.connect_result = kSuccess;
  ASSERT_EQ(Connect(0), CardStatus::kOK);
  std::array<quint8, 16> bytes{};
  size_t length = bytes.size();
  g_service.transmit_result = kRemovedCard;
  EXPECT_EQ(connection_->Transmit(bytes.data(), 4, bytes.data(), &length),
            CardStatus::kREMOVED);
}

TEST_F(PcscCardTest, ACardResetByAnotherProgramIsTakenUpAgain) {
  g_service.begin_result = kResetCard;
  EXPECT_EQ(Connect(0), CardStatus::kOK);
  EXPECT_EQ(g_service.calls.count(u"reconnect"_s), 1);
  EXPECT_EQ(g_service.calls.count(u"begin"_s), 2);

  // Any other failure lets go of it.
  connection_.reset();
  g_service.calls.clear();
  g_service.begin_result = kSharingViolation;
  EXPECT_EQ(Connect(0), CardStatus::kBUSY);
  EXPECT_EQ(g_service.calls.last(), u"disconnect"_s);
}

/// The card in the reader is held by another program, which lets go in the end.
void PcscCardTest::HeldByAnother() {
  g_held_elsewhere = true;
  const auto let_go = qScopeGuard([] { g_held_elsewhere = false; });
  EXPECT_EQ(Connect(0), CardStatus::kBUSY);
  EXPECT_EQ(connection_, nullptr);
  // Not a second wait behind the first.
  QElapsedTimer timer;
  timer.start();
  EXPECT_EQ(Connect(0), CardStatus::kBUSY);
  EXPECT_LT(timer.elapsed(), 50);

  // It comes too late: what waited for it lets go of it, without a reset, as
  // nothing was done with it.
  g_held_elsewhere = false;
  timer.start();
  while (g_released == 0 && timer.elapsed() < 5000) QThread::msleep(1);
  ASSERT_EQ(g_released, 1);
  while (Connect(0) == CardStatus::kBUSY && timer.elapsed() < 5000) {
    QThread::msleep(1);
  }
  EXPECT_NE(connection_, nullptr);
  EXPECT_EQ(g_service.resets, 0);
}

}  // namespace

// Another program may never let go of the card, and PC/SC would wait for it.
TEST_F(PcscCardTest, ACardHeldByAnotherProgramIsWaitedForOnlySoLong) {
  for (const bool in_connect : {false, true}) {
    SCOPED_TRACE(in_connect);
    connection_.reset();
    SetUp();
    g_released = 0;
    g_waits_in_connect = in_connect;
    HeldByAnother();
  }
  g_waits_in_connect = false;
}

TEST_F(PcscCardTest, WaitingEndsWhenTheCardsChange) {
  g_service.states["Yubico YubiKey"] = 0x10;
  ASSERT_EQ(Connect(0), CardStatus::kNO_CARD);
  EXPECT_EQ(transport_->WaitForChange(1), CardStatus::kNO_CARD);

  g_service.states["Yubico YubiKey"] = 0x20000 | kStatePresent;
  EXPECT_EQ(transport_->WaitForChange(1), CardStatus::kOK);
  EXPECT_EQ(transport_->WaitForChange(1), CardStatus::kNO_CARD);

  // Another card put in between two looks.
  g_service.states["Yubico YubiKey"] = 0x40000 | kStatePresent;
  EXPECT_EQ(transport_->WaitForChange(1), CardStatus::kOK);
  // In use by some program or not: still the same card.
  g_service.states["Yubico YubiKey"] = 0x40000 | kStatePresent | 0x100;
  EXPECT_EQ(transport_->WaitForChange(1), CardStatus::kNO_CARD);

  // A key plugged in brings its own reader.
  g_service.readers.append("Nitrokey");
  g_service.states["Nitrokey"] = kStatePresent;
  EXPECT_EQ(transport_->WaitForChange(1), CardStatus::kOK);
}

// Windows runs the service only while there is a reader, and it may be
// restarted anywhere.
TEST_F(PcscCardTest, AServiceThatComesBackIsFoundAgain) {
  g_service.running = false;
  EXPECT_EQ(Connect(0), CardStatus::kNO_CARD);
  EXPECT_EQ(transport_->WaitForChange(1), CardStatus::kNO_CARD);

  g_service.running = true;
  EXPECT_EQ(transport_->WaitForChange(1), CardStatus::kOK);
  EXPECT_EQ(Connect(0), CardStatus::kOK);
  connection_.reset();

  // Restarted: what it handed out before is worth nothing now.
  ++g_service.context;
  EXPECT_EQ(Connect(0), CardStatus::kOK);
}

TEST_F(PcscCardTest, AMissingServiceIsSaid) {
  EXPECT_TRUE(transport_->Problem().isEmpty());

  int asked = 0;
  auto missing = MakePcscTransport([&asked](QString* why_not) {
    ++asked;
    *why_not = u"no such library"_s;
    return Api{};
  });
  EXPECT_EQ(asked, 0) << "nothing is loaded before it is needed";
  EXPECT_FALSE(missing->Problem().isEmpty());
  std::unique_ptr<CardConnection> connection;
  EXPECT_EQ(missing->Connect(0, &connection), CardStatus::kNO_CARD);
  EXPECT_GT(asked, 1) << "it may be installed while the application runs";
}

TEST_F(PcscCardTest, TheReaderSaysHowLongACommandMayBe) {
  ASSERT_EQ(Connect(0), CardStatus::kOK);
  EXPECT_EQ(connection_->MaxCommandBytes(), 0U) << "it does not say";

  g_service.properties = QByteArray::fromHex("0102AAAA0A0400000100");
  ASSERT_EQ(Connect(0), CardStatus::kOK);
  EXPECT_EQ(connection_->MaxCommandBytes(), 0x10000U);

  g_service.properties = QByteArray::fromHex("0A0405010000");
  ASSERT_EQ(Connect(0), CardStatus::kOK);
  EXPECT_EQ(connection_->MaxCommandBytes(), 261U);

  // Cut off, or not a size at all.
  for (const auto* hex : {"0A04", "0A", "0A0801020304050607"}) {
    g_service.properties = QByteArray::fromHex(hex);
    ASSERT_EQ(Connect(0), CardStatus::kOK);
    EXPECT_EQ(connection_->MaxCommandBytes(), 0U) << hex;
  }
}

}  // namespace GpgFrontend::Test
