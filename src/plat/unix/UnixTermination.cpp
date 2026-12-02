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

#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <QSocketNotifier>
#include <array>
#include <cerrno>
#include <csignal>

#include "plat/common/PlatformProcess.h"

namespace GpgFrontend::UI {

namespace {

constexpr std::array<int, 3> kTerminationSignals{SIGTERM, SIGINT, SIGHUP};

/// [0] written by the signal handler, [1] read on the context's thread.
std::array<int, 2> g_pipe{-1, -1};
std::array<struct sigaction, kTerminationSignals.size()> g_previous{};
std::array<bool, kTerminationSignals.size()> g_caught{};
QPointer<QSocketNotifier> g_notifier;
std::function<void()> g_on_request;

void OnTerminationSignal(int signo) {
  // Only what is async-signal-safe: one byte down the pipe.
  const auto saved = errno;
  const auto byte = static_cast<char>(signo);
  [[maybe_unused]] const auto written = write(g_pipe[0], &byte, 1);
  errno = saved;
}

void RestoreSignals() {
  for (size_t i = 0; i < kTerminationSignals.size(); ++i) {
    if (!g_caught.at(i)) continue;
    sigaction(kTerminationSignals.at(i), &g_previous.at(i), nullptr);
    g_caught.at(i) = false;
  }
}

void ClosePipe() {
  for (auto& fd : g_pipe) {
    if (fd >= 0) close(fd);
    fd = -1;
  }
}

}  // namespace

auto InstallTerminationRequestHandler(QObject* context,
                                      std::function<void()> on_request)
    -> bool {
  if (context == nullptr || g_pipe[0] >= 0) return false;

  if (socketpair(AF_UNIX, SOCK_STREAM, 0, g_pipe.data()) != 0) {
    g_pipe = {-1, -1};
    return false;
  }
  for (const auto fd : g_pipe) {
    fcntl(fd, F_SETFD, FD_CLOEXEC);
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
  }

  g_on_request = std::move(on_request);
  g_notifier = new QSocketNotifier(g_pipe[1], QSocketNotifier::Read, context);
  QObject::connect(g_notifier, &QSocketNotifier::activated, g_notifier, []() {
    std::array<char, 16> drained{};
    while (read(g_pipe[1], drained.data(), drained.size()) > 0) {
    }
    // A second request is not asked about again: it ends the process the
    // way it would have without this handler.
    RestoreSignals();
    if (g_on_request) g_on_request();
  });

  struct sigaction action{};
  action.sa_handler = OnTerminationSignal;
  sigemptyset(&action.sa_mask);
  action.sa_flags = SA_RESTART;

  for (size_t i = 0; i < kTerminationSignals.size(); ++i) {
    const auto signo = kTerminationSignals.at(i);
    struct sigaction previous{};
    if (sigaction(signo, nullptr, &previous) != 0) continue;
    // Ignored on purpose by whoever started us (nohup): left that way.
    if (previous.sa_handler == SIG_IGN) continue;
    if (sigaction(signo, &action, &g_previous.at(i)) == 0) {
      g_caught.at(i) = true;
    }
  }
  return true;
}

void RemoveTerminationRequestHandler() {
  RestoreSignals();
  delete g_notifier.data();
  g_notifier = nullptr;
  g_on_request = nullptr;
  ClosePipe();
}

}  // namespace GpgFrontend::UI
