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

#pragma once

#include <array>
#include <cstdint>

/**
 * The parts of the PC/SC interface that are used, restated: the library is
 * loaded at run time, so neither the build nor a package depends on it. Linux
 * and FreeBSD have pcsc-lite, macOS a relative of it with other integer sizes
 * and packed structures, and Windows the original.
 */
namespace GpgFrontend::PcscAbi {

#if defined(_WIN32)
using Dword = std::uint32_t;
using Long = std::int32_t;
using Context = std::uintptr_t;
using Handle = std::uintptr_t;
constexpr std::size_t kAtrSize = 36;
#define GF_PCSC_CALL __stdcall
#elif defined(__APPLE__)
using Dword = std::uint32_t;
using Long = std::int32_t;
using Context = std::int32_t;
using Handle = std::int32_t;
constexpr std::size_t kAtrSize = 33;
#define GF_PCSC_CALL
#else
using Dword = unsigned long;  // NOLINT(google-runtime-int): as declared there
using Long = long;            // NOLINT(google-runtime-int)
using Context = long;         // NOLINT(google-runtime-int)
using Handle = long;          // NOLINT(google-runtime-int)
constexpr std::size_t kAtrSize = 33;
#define GF_PCSC_CALL
#endif

#if defined(__APPLE__)
#pragma pack(push, 1)
#endif
struct ReaderState {
  const char* reader;
  void* user_data;
  Dword current_state;
  Dword event_state;
  Dword atr_len;
  std::array<unsigned char, kAtrSize> atr;
};

struct IoRequest {
  Dword protocol;
  Dword length;
};
#if defined(__APPLE__)
#pragma pack(pop)
#endif

// Return codes. A `Long` holds them with or without the sign: compare them as
// 32-bit numbers (Code()).
constexpr std::uint32_t kSuccess = 0;
constexpr std::uint32_t kInvalidHandle = 0x80100003;
constexpr std::uint32_t kUnknownReader = 0x80100009;
constexpr std::uint32_t kTimeout = 0x8010000A;
constexpr std::uint32_t kSharingViolation = 0x8010000B;
constexpr std::uint32_t kNoSmartcard = 0x8010000C;
constexpr std::uint32_t kReaderUnavailable = 0x80100017;
constexpr std::uint32_t kNoService = 0x8010001D;
constexpr std::uint32_t kServiceStopped = 0x8010001E;
constexpr std::uint32_t kNoReaders = 0x8010002E;
constexpr std::uint32_t kResetCard = 0x80100068;
constexpr std::uint32_t kRemovedCard = 0x80100069;

constexpr auto Code(Long result) -> std::uint32_t {
  return static_cast<std::uint32_t>(result);
}

constexpr Dword kScopeUser = 0;
constexpr Dword kShareShared = 2;
constexpr Dword kProtocolT0 = 1;
constexpr Dword kProtocolT1 = 2;
constexpr Dword kLeaveCard = 0;
constexpr Dword kResetTheCard = 1;

constexpr Dword kStateChanged = 0x0002;
constexpr Dword kStatePresent = 0x0020;
constexpr Dword kStateMute = 0x0200;
/// Counts how often a card came or went, where the library keeps count.
constexpr Dword kStateEventCount = 0xFFFF0000;

// PC/SC part 10: what a reader says about itself.
#if defined(_WIN32)
constexpr auto ControlCode(Dword code) -> Dword {
  return (0x31U << 16) | (code << 2);
}
#else
constexpr auto ControlCode(Dword code) -> Dword { return 0x42000000 + code; }
#endif
constexpr Dword kGetFeatures = ControlCode(3400);
constexpr unsigned char kFeatureProperties = 0x12;
constexpr unsigned char kPropertyMaxApduSize = 0x0A;

/// The functions of the library, null where it lacks one.
struct Api {
  Long(GF_PCSC_CALL* establish)(Dword scope, const void* reserved1,
                                const void* reserved2,
                                Context* context) = nullptr;
  Long(GF_PCSC_CALL* release)(Context context) = nullptr;
  Long(GF_PCSC_CALL* list_readers)(Context context, const char* groups,
                                   char* readers, Dword* length) = nullptr;
  Long(GF_PCSC_CALL* status_change)(Context context, Dword timeout,
                                    ReaderState* states, Dword count) = nullptr;
  Long(GF_PCSC_CALL* connect)(Context context, const char* reader, Dword share,
                              Dword protocols, Handle* card,
                              Dword* protocol) = nullptr;
  Long(GF_PCSC_CALL* reconnect)(Handle card, Dword share, Dword protocols,
                                Dword initialization,
                                Dword* protocol) = nullptr;
  Long(GF_PCSC_CALL* disconnect)(Handle card, Dword disposition) = nullptr;
  Long(GF_PCSC_CALL* begin)(Handle card) = nullptr;
  Long(GF_PCSC_CALL* end)(Handle card, Dword disposition) = nullptr;
  Long(GF_PCSC_CALL* transmit)(Handle card, const IoRequest* send_pci,
                               const unsigned char* command, Dword command_len,
                               IoRequest* receive_pci, unsigned char* answer,
                               Dword* answer_len) = nullptr;
  /// Optional: only tells how long a command the reader takes.
  Long(GF_PCSC_CALL* control)(Handle card, Dword code, const void* input,
                              Dword input_len, void* output, Dword output_len,
                              Dword* returned) = nullptr;

  [[nodiscard]] auto Loaded() const -> bool {
    return establish != nullptr && release != nullptr &&
           list_readers != nullptr && status_change != nullptr &&
           connect != nullptr && reconnect != nullptr &&
           disconnect != nullptr && begin != nullptr && end != nullptr &&
           transmit != nullptr;
  }
};

}  // namespace GpgFrontend::PcscAbi
