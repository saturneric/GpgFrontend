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

// gfpipe's terminal prompt on Linux, FreeBSD and macOS. It asks on
// /dev/tty, not on standard input and output: under git both are pipes, and
// /dev/tty is still the user's terminal.

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <csignal>
#include <string>

#include "plat/common/PipeHost.h"

namespace GpgFrontend {

namespace {

// What a signal handler needs to give the terminal its echo back: an
// interrupted secret prompt must not leave the shell typing blind.
volatile sig_atomic_t g_tty_fd = -1;
termios g_saved_mode{};

void RestoreTerminalAndRaise(int sig) {
  if (g_tty_fd >= 0) tcsetattr(g_tty_fd, TCSAFLUSH, &g_saved_mode);
  signal(sig, SIG_DFL);
  raise(sig);
}

constexpr std::array<int, 4> kSignals = {SIGINT, SIGTERM, SIGHUP, SIGQUIT};

/// Echo off while it lives, and back on when it ends or a signal ends the
/// process.
class NoEcho {
 public:
  explicit NoEcho(int fd) {
    if (tcgetattr(fd, &g_saved_mode) != 0) return;
    termios quiet = g_saved_mode;
    quiet.c_lflag &= ~static_cast<tcflag_t>(ECHO);
    quiet.c_lflag |= ECHONL;
    g_tty_fd = fd;
    struct sigaction action{};
    action.sa_handler = RestoreTerminalAndRaise;
    sigemptyset(&action.sa_mask);
    for (std::size_t i = 0; i < kSignals.size(); ++i) {
      sigaction(kSignals[i], &action, &previous_[i]);
    }
    active_ = tcsetattr(fd, TCSAFLUSH, &quiet) == 0;
  }

  ~NoEcho() {
    if (g_tty_fd < 0) return;
    if (active_) tcsetattr(g_tty_fd, TCSAFLUSH, &g_saved_mode);
    for (std::size_t i = 0; i < kSignals.size(); ++i) {
      sigaction(kSignals[i], &previous_[i], nullptr);
    }
    g_tty_fd = -1;
  }

  NoEcho(const NoEcho&) = delete;
  auto operator=(const NoEcho&) -> NoEcho& = delete;

 private:
  bool active_ = false;
  std::array<struct sigaction, kSignals.size()> previous_{};
};

}  // namespace

auto PipeAskTerminal(void* /*user_data*/, const char* prompt, int32_t secret,
                     uint8_t* out, std::size_t cap, std::size_t* out_len)
    -> Rust::GfrPipeAsk {
  const int fd = open("/dev/tty", O_RDWR | O_NOCTTY | O_CLOEXEC);
  if (fd < 0) return Rust::GfrPipeAsk::Unavailable;

  const std::string_view text = prompt != nullptr ? prompt : "";
  if (write(fd, text.data(), text.size()) < 0) {
    close(fd);
    return Rust::GfrPipeAsk::Unavailable;
  }

  // Room for the answer and a carriage return, reserved up front: grown as it
  // is typed, every larger buffer would leave the start of the secret behind
  // in the one it replaced. A longer line is read to its end but not kept.
  const std::size_t room = cap + 1;
  std::string line;
  line.reserve(room);
  bool ended = false;
  bool too_long = false;
  {
    NoEcho no_echo_while(secret != 0 ? fd : -1);
    char c = 0;
    for (;;) {
      const auto n = read(fd, &c, 1);
      if (n < 0 && errno == EINTR) continue;
      if (n <= 0) break;
      if (c == '\n') {
        ended = true;
        break;
      }
      if (line.size() < room) {
        line.push_back(c);
      } else {
        too_long = true;
      }
    }
    PipeWipe(&c, sizeof(c));
  }
  close(fd);

  if (!line.empty() && line.back() == '\r') line.pop_back();
  // Ctrl-D on an empty line: the user gave up.
  const bool given = ended || !line.empty();
  const bool fits = given && !too_long &&
                    PipeCopySecret(out, cap, out_len, line.data(), line.size());
  PipeWipe(line.data(), line.size());
  if (!given) return Rust::GfrPipeAsk::Cancelled;
  return fits ? Rust::GfrPipeAsk::Ok : Rust::GfrPipeAsk::Unavailable;
}

}  // namespace GpgFrontend
