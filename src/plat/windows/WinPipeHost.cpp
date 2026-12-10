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

// gfpipe's key store and prompts on Windows: Credential Manager, the
// system's credential dialog (CredUI), and the console.

#ifdef _WIN32

#include <windows.h>
//
#include <wincred.h>
//
#include <algorithm>
#include <array>
#include <string>
#include <vector>

#include "plat/common/PipeHost.h"

namespace GpgFrontend {

namespace {

using Rust::GfrPipeAsk;
using Rust::GfrPipeStore;

auto ToWide(const char* text) -> std::wstring {
  if (text == nullptr || *text == '\0') return {};
  const int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
  if (n <= 1) return {};
  std::wstring out(static_cast<std::size_t>(n - 1), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text, -1, out.data(), n);
  return out;
}

/// `len` wide characters as UTF-8, into gfpipe's buffer; false when they do
/// not fit.
auto CopyWideSecret(const wchar_t* text, int len, uint8_t* out, std::size_t cap,
                    std::size_t* out_len) -> bool {
  if (len == 0) return PipeCopySecret(out, cap, out_len, "", 0);
  const int n =
      WideCharToMultiByte(CP_UTF8, 0, text, len, nullptr, 0, nullptr, nullptr);
  if (n <= 0) return false;
  std::vector<char> utf8(static_cast<std::size_t>(n));
  WideCharToMultiByte(CP_UTF8, 0, text, len, utf8.data(), n, nullptr, nullptr);
  const bool fits = PipeCopySecret(out, cap, out_len, utf8.data(), utf8.size());
  SecureZeroMemory(utf8.data(), utf8.size());
  return fits;
}

/// What Windows says about `code`, as UTF-8: gfpipe reads it as such, and
/// the ANSI code page would garble it in most languages.
auto Reason(DWORD code) -> std::string {
  std::array<wchar_t, 512> buffer{};
  auto n = FormatMessageW(
      FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, code,
      0, buffer.data(), static_cast<DWORD>(buffer.size()), nullptr);
  while (n > 0 && (buffer[n - 1] == L'\n' || buffer[n - 1] == L'\r')) --n;
  const auto len = static_cast<int>(n);
  const int size = len == 0
                       ? 0
                       : WideCharToMultiByte(CP_UTF8, 0, buffer.data(), len,
                                             nullptr, 0, nullptr, nullptr);
  if (size <= 0) return "error " + std::to_string(code);
  std::string text(static_cast<std::size_t>(size), '\0');
  WideCharToMultiByte(CP_UTF8, 0, buffer.data(), len, text.data(), size,
                      nullptr, nullptr);
  return text;
}

/// Credential Manager keys an entry by one target name.
auto Target(const char* account) -> std::wstring {
  return ToWide(kPipeStoreService) + L"/" + ToWide(account);
}

auto StoreRead(void* /*user_data*/, const char* account, uint8_t* out,
               std::size_t cap, std::size_t* out_len, char* reason,
               std::size_t reason_cap) -> GfrPipeStore {
  const auto target = Target(account);
  PCREDENTIALW credential = nullptr;
  if (CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential) == FALSE) {
    const auto code = GetLastError();
    if (code == ERROR_NOT_FOUND) return GfrPipeStore::Absent;
    PipeCopyText(reason, reason_cap, Reason(code));
    return GfrPipeStore::Unavailable;
  }
  const bool fits =
      PipeCopySecret(out, cap, out_len, credential->CredentialBlob,
                     credential->CredentialBlobSize);
  SecureZeroMemory(credential->CredentialBlob, credential->CredentialBlobSize);
  CredFree(credential);
  if (fits) return GfrPipeStore::Ok;
  PipeCopyText(reason, reason_cap, "the saved entry is too long");
  return GfrPipeStore::Unavailable;
}

auto StoreWrite(void* /*user_data*/, const char* account, const char* label,
                const uint8_t* secret, std::size_t secret_len, char* reason,
                std::size_t reason_cap) -> GfrPipeStore {
  if (secret_len > CRED_MAX_CREDENTIAL_BLOB_SIZE) {
    PipeCopyText(reason, reason_cap, "the passphrase is too long to save");
    return GfrPipeStore::Unavailable;
  }
  auto target = Target(account);
  auto comment = ToWide(label);
  auto user = ToWide(account);
  CREDENTIALW credential = {};
  credential.Type = CRED_TYPE_GENERIC;
  credential.TargetName = target.data();
  credential.Comment = comment.data();
  credential.UserName = user.data();
  credential.CredentialBlobSize = static_cast<DWORD>(secret_len);
  credential.CredentialBlob = const_cast<LPBYTE>(secret);
  credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
  if (CredWriteW(&credential, 0) != FALSE) return GfrPipeStore::Ok;
  PipeCopyText(reason, reason_cap, Reason(GetLastError()));
  return GfrPipeStore::Unavailable;
}

auto StoreRemove(void* /*user_data*/, const char* account, char* reason,
                 std::size_t reason_cap) -> GfrPipeStore {
  const auto target = Target(account);
  if (CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0) != FALSE) {
    return GfrPipeStore::Ok;
  }
  const auto code = GetLastError();
  if (code == ERROR_NOT_FOUND) return GfrPipeStore::Absent;
  PipeCopyText(reason, reason_cap, Reason(code));
  return GfrPipeStore::Unavailable;
}

/// Asks with the system's credential dialog. The user name is the key's ID,
/// shown and not editable; the dialog saves nothing itself, gfpipe does once
/// the passphrase opened the key.
auto AskGui(void* /*user_data*/, const char* title, const char* description,
            const char* name, const char* error_text, const char* save_label,
            uint8_t* out, std::size_t cap, std::size_t* out_len, int32_t* save)
    -> GfrPipeAsk {
  auto caption = ToWide(title);
  auto message = ToWide(description);
  if (error_text != nullptr) message = ToWide(error_text) + L"\n\n" + message;

  CREDUI_INFOW info = {};
  info.cbSize = sizeof(info);
  info.pszCaptionText = caption.c_str();
  info.pszMessageText = message.c_str();

  std::array<wchar_t, CREDUI_MAX_USERNAME_LENGTH + 1> user{};
  const auto key = ToWide(name);
  key.copy(user.data(), (std::min)(key.size(), user.size() - 1));
  std::array<wchar_t, CREDUI_MAX_PASSWORD_LENGTH + 1> password{};
  BOOL checked = FALSE;

  DWORD flags = CREDUI_FLAGS_GENERIC_CREDENTIALS | CREDUI_FLAGS_KEEP_USERNAME |
                CREDUI_FLAGS_DO_NOT_PERSIST | CREDUI_FLAGS_ALWAYS_SHOW_UI;
  if (save_label != nullptr) flags |= CREDUI_FLAGS_SHOW_SAVE_CHECK_BOX;
  if (error_text != nullptr) flags |= CREDUI_FLAGS_INCORRECT_PASSWORD;

  const auto target = ToWide(kPipeStoreService);
  const DWORD result = CredUIPromptForCredentialsW(
      &info, target.c_str(), nullptr, 0, user.data(),
      static_cast<ULONG>(user.size()), password.data(),
      static_cast<ULONG>(password.size()), &checked, flags);

  auto answer = GfrPipeAsk::Unavailable;
  if (result == NO_ERROR) {
    if (CopyWideSecret(
            password.data(),
            static_cast<int>(wcsnlen(password.data(), password.size())), out,
            cap, out_len)) {
      answer = GfrPipeAsk::Ok;
      if (save != nullptr) *save = checked != FALSE ? 1 : 0;
    }
  } else if (result == ERROR_CANCELLED) {
    answer = GfrPipeAsk::Cancelled;
  }
  SecureZeroMemory(password.data(), password.size() * sizeof(wchar_t));
  return answer;
}

// The console's input mode, for a handler to restore when Ctrl+C ends the
// process in the middle of a secret prompt.
HANDLE g_console_in = INVALID_HANDLE_VALUE;
DWORD g_saved_mode = 0;

auto WINAPI RestoreConsole(DWORD /*event*/) -> BOOL {
  if (g_console_in != INVALID_HANDLE_VALUE) {
    SetConsoleMode(g_console_in, g_saved_mode);
  }
  return FALSE;  // and on to the default handler, which ends the process
}

/// Reads a line from the console, not echoed when `secret`.
auto AskTerminal(void* /*user_data*/, const char* prompt, int32_t secret,
                 uint8_t* out, std::size_t cap, std::size_t* out_len)
    -> GfrPipeAsk {
  HANDLE in = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE,
                          FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                          OPEN_EXISTING, 0, nullptr);
  if (in == INVALID_HANDLE_VALUE) return GfrPipeAsk::Unavailable;
  HANDLE con = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, 0, nullptr);
  DWORD mode = 0;
  if (con == INVALID_HANDLE_VALUE || GetConsoleMode(in, &mode) == FALSE) {
    if (con != INVALID_HANDLE_VALUE) CloseHandle(con);
    CloseHandle(in);
    return GfrPipeAsk::Unavailable;
  }

  const auto text = ToWide(prompt);
  DWORD written = 0;
  WriteConsoleW(con, text.c_str(), static_cast<DWORD>(text.size()), &written,
                nullptr);

  if (secret != 0) {
    g_console_in = in;
    g_saved_mode = mode;
    SetConsoleCtrlHandler(RestoreConsole, TRUE);
    SetConsoleMode(in, (mode & ~static_cast<DWORD>(ENABLE_ECHO_INPUT)) |
                           ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT);
  }
  // Reserved up front: grown as it is typed, every larger buffer would leave
  // the start of the passphrase behind in the one it replaced. The answer is
  // at most cap UTF-8 bytes, so as many UTF-16 units, plus the line end and
  // one more chunk. A longer line is read to its end but not kept.
  std::array<wchar_t, 64> chunk{};
  const std::size_t room = cap + 2 + chunk.size();
  std::wstring line;
  line.reserve(room);
  bool ended = false;
  bool too_long = false;
  for (;;) {
    DWORD n = 0;
    if (ReadConsoleW(in, chunk.data(), static_cast<DWORD>(chunk.size()), &n,
                     nullptr) == FALSE ||
        n == 0) {
      break;
    }
    if (!too_long && line.size() + n <= room) {
      line.append(chunk.data(), n);
    } else {
      too_long = true;
    }
    if (std::find(chunk.begin(), chunk.begin() + n, L'\n') !=
        chunk.begin() + n) {
      ended = true;
      break;
    }
  }
  SecureZeroMemory(chunk.data(), chunk.size() * sizeof(wchar_t));
  if (secret != 0) {
    SetConsoleMode(in, mode);
    SetConsoleCtrlHandler(RestoreConsole, FALSE);
    g_console_in = INVALID_HANDLE_VALUE;
    WriteConsoleW(con, L"\r\n", 2, &written, nullptr);
  }
  CloseHandle(con);
  CloseHandle(in);

  const auto end = line.find_first_of(L"\r\n");
  const auto len = end == std::wstring::npos ? line.size() : end;
  // Ctrl+Z, then Enter: the user gave up. ReadConsoleW hands over the ^Z
  // itself; only ReadFile turns it into the end of the input. An input that
  // closed gives no line at all.
  const bool gave_up = !line.empty() && line.front() == L'\x1a';
  const bool given = (ended || len > 0) && !gave_up;
  const bool fits =
      given && !too_long &&
      CopyWideSecret(line.data(), static_cast<int>(len), out, cap, out_len);
  SecureZeroMemory(line.data(), line.size() * sizeof(wchar_t));
  if (!given) return GfrPipeAsk::Cancelled;
  return fits ? GfrPipeAsk::Ok : GfrPipeAsk::Unavailable;
}

/// Whether this process may show a window the user sees: not a service, not
/// session 0.
auto InteractiveSession() -> bool {
  HWINSTA station = GetProcessWindowStation();
  if (station == nullptr) return false;
  USEROBJECTFLAGS flags = {};
  if (GetUserObjectInformationW(station, UOI_FLAGS, &flags, sizeof(flags),
                                nullptr) == FALSE) {
    return false;
  }
  return (flags.dwFlags & WSF_VISIBLE) != 0;
}

}  // namespace

auto MakePipeHost() -> Rust::GfrPipeHost {
  Rust::GfrPipeHost host{};
  host.store_read = StoreRead;
  host.store_write = StoreWrite;
  host.store_remove = StoreRemove;
  host.ask_gui = AskGui;
  host.ask_terminal = AskTerminal;
  host.gui_session = InteractiveSession();
  return host;
}

}  // namespace GpgFrontend

#endif
