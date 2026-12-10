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

#pragma once

#include <gtest/gtest.h>

#include <QLoggingCategory>

// std
#include <optional>
#include <thread>
#include <vector>

// private declare area of test
#ifdef GF_TEST_PRIVATE

// declare logging category
Q_DECLARE_LOGGING_CATEGORY(test)
#define LOG_D() qCDebug(test)
#define LOG_I() qCInfo(test)
#define LOG_W() qCWarning(test)
#define LOG_E() qCCritical(test)
#define LOG_F(...) qCFatal(test)

#define FLOG_D(...) qCDebug(test, __VA_ARGS__)
#define FLOG_I(...) qCInfo(test, __VA_ARGS__)
#define FLOG_W(...) qCWarning(test, __VA_ARGS__)
#define FLOG_E(...) qCCritical(test, __VA_ARGS__)
#define FLOG_F(...) qCFatal(test, __VA_ARGS__)

#endif

#define WAIT_FOR_TRUE(expr, timeout_ms)                                       \
  {                                                                           \
    ::GpgFrontend::Test::PollUntil([&]() { return static_cast<bool>(expr); }, \
                                   (timeout_ms));                             \
    EXPECT_TRUE(expr);                                                        \
  }

namespace GpgFrontend::Test {

struct GpgFrontendContext {
  int argc;
  char** argv;
};

auto GF_TEST_EXPORT ExecuteAllTestCase(GpgFrontendContext args) -> int;

/**
 * @brief Run every test on a task runner, while this thread's loop keeps
 * turning.
 *
 * Test bodies wait on work the main thread does, so they cannot run on it.
 *
 * @return what GoogleTest returned
 */
auto GF_TEST_EXPORT ExecuteAllTestCaseOffMainThread(GpgFrontendContext args)
    -> int;

auto WaitFor(std::function<bool()> cond, int timeout_ms = 5000) -> bool;

/**
 * @brief Poll @p cond on this thread, sleeping between checks, until it holds
 * or @p timeout_ms of real time has passed.
 *
 * Unlike WaitFor() it runs no event loop, so it is for waiting off the GUI
 * thread on work other threads do.
 *
 * @return whether @p cond held
 */
auto PollUntil(const std::function<bool()>& cond, int timeout_ms) -> bool;

#define ASSERT_WITHIN(cond, ms) \
  ASSERT_TRUE(WaitFor([&]() { return (cond); }, ms))

/**
 * @brief Run a blocking, bool-returning operation on a worker thread and wait
 * up to timeout_ms for it to finish.
 *
 * Unlike WaitFor(), which evaluates the predicate synchronously on the calling
 * thread, this runs the operation off-thread so a hung blocking call (e.g. a
 * stuck gpgme_op_interact) is bounded by the timeout instead of hanging the
 * whole test process. Returns false when the operation returns false. On a
 * timeout the operation is still running with whatever it captured, so the
 * test program aborts (see RunWithin()).
 */
auto RunWithTimeout(std::function<bool()> op, int timeout_ms) -> bool;

/**
 * @brief Run @p op on a worker thread and wait up to timeout_ms for its result.
 *
 * A timeout aborts the test program rather than returning: the abandoned
 * operation is still running and may hold references into the caller's frame
 * (every ASSERT_OP_*_WITHIN captures by reference), which the caller would
 * otherwise unwind under it. The runner reports the abort as a crash. So a
 * value is only ever the operation's own result; std::nullopt is not returned.
 */
auto RunWithin(std::function<bool()> op, int timeout_ms) -> std::optional<bool>;

/**
 * @brief Run an operation on the main (GUI) thread and wait for it to finish.
 *
 * The suite itself runs on a worker task while the main thread pumps events
 * (see RunTest() in Command.cpp), so anything that is main-thread-only --
 * installing a QTranslator, parenting a QObject to qApp, touching a widget --
 * has to be handed over. Blocks until the operation returns.
 */
void RunOnMainThread(const std::function<void()>& op);

#define ASSERT_OP_WITHIN(op, ms) \
  ASSERT_TRUE(RunWithTimeout([&]() { return (op); }, ms))

// Asserts the op completes within ms (did not hang) and returns false.
#define ASSERT_OP_FALSE_WITHIN(op, ms)                 \
  ASSERT_EQ((RunWithin([&]() { return (op); }, (ms))), \
            std::make_optional(false))

/// @brief In CI (CI or GF_REQUIRE_ALL_ENGINES set) every engine must run: an
/// engine that is missing there is a broken runner, not a reason to skip, or
/// the suite would silently test rPGP alone.
auto AllEnginesRequired() -> bool;

const int kGpgChannelForUnitTest = 0;
const int kRpgpChannelForUnitTest = 1;

/// @brief Dedicated channels for the engine-independent test suite, kept
/// separate from the single-engine fixtures so each suite owns its own context.
const int kEngineTestGnupgChannel = 16;
const int kEngineTestRpgpChannel = 17;

/// @brief The key database id the engine suite builds a channel's context
/// with: one per channel, so the two engines do not share the state keyed by
/// it.
inline auto EngineTestDatabaseId(int channel) -> QString {
  return QString("test-engine-db-%1").arg(channel);
}

/**
 * @brief
 *
 * @param length
 * @return QString
 */
auto GenerateRandomString(size_t length) -> QString;

/**
 * @brief Return a fresh path in the system temp directory, for a test's
 * output.
 *
 * Nothing is created there, so another user sharing the directory could
 * create it first: fine for a test's own output, never for real data.
 *
 * @return absolute path to a temporary file (not yet created)
 */
auto GetTempFilePath() -> QString;

/**
 * @brief A new, empty directory under the temporary path for a fixture's key
 * database.
 *
 * Removed with everything in it when the process exits, after the contexts
 * that use it are shut down.
 *
 * @return its canonical path; empty when it could not be made
 */
auto MakeFixtureKeyringDir() -> QString;

/**
 * @brief Import every key file in @p resource_dir into @p channel's key
 * database, and refresh its key cache.
 *
 * @return the fingerprints of the keys imported, unchanged ones included; or
 * nothing when the directory holds no key file or a file could not be read or
 * imported, so a fixture missing its keys fails its setup instead of running
 * without them
 */
auto ImportFixtureKeys(const QString& resource_dir, int channel)
    -> std::optional<QStringList>;
}  // namespace GpgFrontend::Test
