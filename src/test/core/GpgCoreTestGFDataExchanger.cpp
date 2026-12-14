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

#include <array>
#include <atomic>
#include <thread>

#include "GpgFrontendTest.h"
#include "core/model/GFDataExchanger.h"

namespace GpgFrontend::Test {

namespace {

auto WriteAll(const QSharedPointer<GFDataExchanger>& ex, const QByteArray& data)
    -> void {
  ex->Write(reinterpret_cast<const std::byte*>(data.constData()), data.size());
  ex->CloseWrite();
}

/// A queue this small fills after a few bytes, so a writer blocks on it.
constexpr ssize_t kSmallQueue = 16;

/// Only a guard against a hang: every case below ends on its own.
constexpr int kHangGuardMs = 60000;

auto Pattern(int size) -> QByteArray {
  QByteArray data(size, '\0');
  for (int i = 0; i < size; ++i) data[i] = static_cast<char>('a' + i % 26);
  return data;
}

}  // namespace

// The bug this exists to prevent: a stream whose length is not a whole multiple
// of the reader's buffer lost its tail, because hitting end-of-stream part-way
// through a read reported nothing read at all. Every archive this carries ends
// on a partial block, so it truncated all of them.
TEST(GFDataExchangerTest, APartialFinalReadIsNotThrownAway) {
  auto ex = CreateStandardGFDataExchanger();
  const QByteArray payload("0123456789");

  std::thread writer([&]() { WriteAll(ex, payload); });

  std::array<std::byte, 4096> buffer{};
  QByteArray received;
  while (true) {
    const auto read = ex->Read(buffer.data(), buffer.size());
    if (read <= 0) break;
    received.append(reinterpret_cast<const char*>(buffer.data()),
                    static_cast<int>(read));
  }
  writer.join();

  EXPECT_EQ(received, payload);
}

TEST(GFDataExchangerTest, ReadingAFullBufferReturnsItAll) {
  auto ex = CreateStandardGFDataExchanger();
  const QByteArray payload(64, 'x');

  std::thread writer([&]() { WriteAll(ex, payload); });

  std::array<std::byte, 64> buffer{};
  const auto read = ex->Read(buffer.data(), buffer.size());
  writer.join();

  EXPECT_EQ(read, 64);
}

TEST(GFDataExchangerTest, AClosedEmptyStreamIsEndOfFile) {
  auto ex = CreateStandardGFDataExchanger();
  ex->CloseWrite();

  std::array<std::byte, 16> buffer{};
  EXPECT_EQ(ex->Read(buffer.data(), buffer.size()), 0);
}

// A writer with more than the queue holds waits for the reader, and goes on
// when the reader takes some: it is the reader's pace that lets it finish.
TEST(GFDataExchangerTest, AWriterOnAFullQueueWaitsForTheReader) {
  auto ex = QSharedPointer<GFDataExchanger>::create(kSmallQueue);
  const auto payload = Pattern(64);

  const auto ran = RunWithin(
      [&]() {
        std::atomic<bool> write_returned{false};
        ssize_t written = 0;
        std::thread writer([&]() {
          written =
              ex->Write(reinterpret_cast<const std::byte*>(payload.constData()),
                        payload.size());
          write_returned = true;
        });

        // The first queue's worth. The writer cannot be done: at most twice
        // the queue has gone in so far, and it has four times that to write.
        std::array<std::byte, kSmallQueue> buffer{};
        QByteArray received;
        auto read = ex->Read(buffer.data(), buffer.size());
        EXPECT_EQ(read, kSmallQueue);
        received.append(reinterpret_cast<const char*>(buffer.data()),
                        static_cast<int>(read));
        EXPECT_FALSE(write_returned);

        while (received.size() < payload.size()) {
          read = ex->Read(buffer.data(), buffer.size());
          if (read <= 0) break;
          received.append(reinterpret_cast<const char*>(buffer.data()),
                          static_cast<int>(read));
        }
        writer.join();

        EXPECT_TRUE(write_returned);
        EXPECT_EQ(written, payload.size());
        EXPECT_EQ(received, payload);
        return true;
      },
      kHangGuardMs);
  EXPECT_EQ(ran, std::make_optional(true));
}

// The reader gives up (an archive it cannot read, a cancelled operation) and
// closes the stream: a writer waiting for room is let go with an error rather
// than left blocked on an IO thread for good.
TEST(GFDataExchangerTest, ClosingReleasesAWriterWaitingForRoom) {
  auto ex = QSharedPointer<GFDataExchanger>::create(kSmallQueue);
  const auto payload = Pattern(2 * kSmallQueue);

  const auto ran = RunWithin(
      [&]() {
        ssize_t written = 0;
        std::thread writer([&]() {
          written =
              ex->Write(reinterpret_cast<const std::byte*>(payload.constData()),
                        payload.size());
        });

        // A byte read means the writer is under way; it cannot get all of the
        // payload in while the queue stays (nearly) full.
        std::array<std::byte, 1> buffer{};
        EXPECT_EQ(ex->Read(buffer.data(), buffer.size()), 1);
        ex->CloseWrite();
        writer.join();

        EXPECT_EQ(written, -1);
        // And a closed stream takes no more.
        EXPECT_EQ(ex->Write(buffer.data(), buffer.size()), -1);
        return true;
      },
      kHangGuardMs);
  EXPECT_EQ(ran, std::make_optional(true));
}

// A reader asking for more than will ever come gets what there was once the
// writer closes, and end of stream after it.
TEST(GFDataExchangerTest, ClosingReleasesAReaderWithAPartialBuffer) {
  auto ex = QSharedPointer<GFDataExchanger>::create(kSmallQueue);
  const auto payload = Pattern(5);

  const auto ran = RunWithin(
      [&]() {
        ssize_t first = -2;
        ssize_t second = -2;
        std::array<std::byte, kSmallQueue> buffer{};
        std::thread reader([&]() {
          first = ex->Read(buffer.data(), buffer.size());
          second = ex->Read(buffer.data(), buffer.size());
        });

        WriteAll(ex, payload);
        reader.join();

        EXPECT_EQ(first, payload.size());
        EXPECT_EQ(QByteArray(reinterpret_cast<const char*>(buffer.data()),
                             payload.size()),
                  payload);
        EXPECT_EQ(second, 0);
        return true;
      },
      kHangGuardMs);
  EXPECT_EQ(ran, std::make_optional(true));
}

TEST(GFDataExchangerTest, ReadingNothingAsksForNothing) {
  auto ex = CreateStandardGFDataExchanger();
  std::array<std::byte, 1> buffer{};

  // would otherwise block forever on a stream nobody is writing to
  EXPECT_EQ(ex->Read(buffer.data(), 0), 0);
}

}  // namespace GpgFrontend::Test
