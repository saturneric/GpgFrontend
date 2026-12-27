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

#include <map>
#include <mutex>

#include "core/GFCoreRust.h"
#include "core/function/openpgp/CardPromptService.h"
#include "core/function/openpgp/CardTransport.h"
#include "core/function/openpgp/SmartCardEngine.h"

namespace GpgFrontend {

namespace {

/// The registered transport and the connections made through it. Shared, so
/// one that is replaced lives until the call using it has returned.
struct CardAccess {
  std::shared_ptr<CardTransport> transport;
  std::map<uint64_t, std::shared_ptr<CardConnection>> connections;
  uint64_t last_connection = 0;
};

std::mutex g_access_lock;
CardAccess g_access;

auto CurrentTransport() -> std::shared_ptr<CardTransport> {
  std::lock_guard<std::mutex> lock(g_access_lock);
  return g_access.transport;
}

auto ConnectionOf(uint64_t session) -> std::shared_ptr<CardConnection> {
  std::lock_guard<std::mutex> lock(g_access_lock);
  const auto it = g_access.connections.find(session);
  return it != g_access.connections.end() ? it->second : nullptr;
}

auto ToRust(CardStatus status) -> Rust::GfrStatus {
  switch (status) {
    case CardStatus::kOK:
      return Rust::GfrStatus::Success;
    case CardStatus::kNO_CARD:
      return Rust::GfrStatus::ErrorNoCard;
    case CardStatus::kREMOVED:
      return Rust::GfrStatus::ErrorCardRemoved;
    case CardStatus::kBUSY:
      return Rust::GfrStatus::ErrorCardBusy;
    case CardStatus::kFAILED:
      break;
  }
  return Rust::GfrStatus::ErrorCardFailed;
}

auto FromRust(Rust::GfrCardPrompt prompt) -> CardPrompt {
  switch (prompt) {
    case Rust::GfrCardPrompt::Hide:
      return CardPrompt::kNONE;
    case Rust::GfrCardPrompt::Insert:
      return CardPrompt::kINSERT;
    case Rust::GfrCardPrompt::WrongCard:
      return CardPrompt::kWRONG_CARD;
    case Rust::GfrCardPrompt::Working:
      return CardPrompt::kWORKING;
    case Rust::GfrCardPrompt::Touch:
      return CardPrompt::kTOUCH;
  }
  return CardPrompt::kNONE;
}

/// @p work for the engine, into which no exception may unwind.
template <typename Work>
auto Guarded(const Work& work) noexcept -> Rust::GfrStatus {
  try {
    return work();
  } catch (...) {
    LOG_E() << "using a smart card for the rPGP engine threw";
    return Rust::GfrStatus::ErrorCardFailed;
  }
}

auto Connect(uint32_t index, Rust::GfrCardConnection* out_connection)
    -> Rust::GfrStatus {
  const auto transport = CurrentTransport();
  if (transport == nullptr) return Rust::GfrStatus::ErrorNoCard;

  std::unique_ptr<CardConnection> connection;
  const auto status = transport->Connect(index, &connection);
  if (status != CardStatus::kOK) {
    // Given up on, such as one that another program holds.
    if (CardPromptService::IsCanceled()) return Rust::GfrStatus::ErrorCanceled;
    return ToRust(status);
  }
  if (connection == nullptr) return Rust::GfrStatus::ErrorCardFailed;

  out_connection->max_command_bytes = connection->MaxCommandBytes();
  std::lock_guard<std::mutex> lock(g_access_lock);
  out_connection->session = ++g_access.last_connection;
  g_access.connections.emplace(out_connection->session, std::move(connection));
  return Rust::GfrStatus::Success;
}

auto Transmit(uint64_t session, const uint8_t* command, uintptr_t command_len,
              uint8_t* answer, uintptr_t* answer_len) -> Rust::GfrStatus {
  const auto connection = ConnectionOf(session);
  if (connection == nullptr) return Rust::GfrStatus::ErrorCardRemoved;

  size_t used = *answer_len;
  const auto status = connection->Transmit(command, command_len, answer, &used);
  *answer_len = status == CardStatus::kOK ? used : 0;
  return ToRust(status);
}

auto Disconnect(uint64_t session) -> Rust::GfrStatus {
  std::shared_ptr<CardConnection> connection;
  {
    std::lock_guard<std::mutex> lock(g_access_lock);
    const auto it = g_access.connections.find(session);
    if (it == g_access.connections.end()) return Rust::GfrStatus::Success;
    connection = std::move(it->second);
    g_access.connections.erase(it);
  }
  // Out of the lock: it resets the card, which takes a moment.
  connection.reset();
  return Rust::GfrStatus::Success;
}

auto Prompt(int32_t channel, Rust::GfrCardPrompt prompt, const char* serial)
    -> Rust::GfrStatus {
  const auto shown = CardPromptService::Show(
      FromRust(prompt), channel,
      serial != nullptr ? QString::fromUtf8(serial) : QString());
  return shown ? Rust::GfrStatus::Success : Rust::GfrStatus::ErrorNoCard;
}

auto Wait(uint32_t timeout_ms) -> Rust::GfrStatus {
  if (CardPromptService::IsCanceled()) return Rust::GfrStatus::ErrorCanceled;
  const auto transport = CurrentTransport();
  if (transport == nullptr) return Rust::GfrStatus::ErrorCanceled;

  const auto status = transport->WaitForChange(static_cast<int>(timeout_ms));
  if (CardPromptService::IsCanceled()) return Rust::GfrStatus::ErrorCanceled;
  // A look at the readers that fails is worth another one, not the end.
  return status == CardStatus::kOK ? Rust::GfrStatus::Success
                                   : Rust::GfrStatus::ErrorNoCard;
}

extern "C" {

auto GFCardBegin(int32_t /*channel*/, void* /*user_data*/) -> Rust::GfrStatus {
  return Guarded([]() {
    if (SmartCardEngine() != OpenPGPEngine::kRPGP) {
      return Rust::GfrStatus::ErrorCardDisabled;
    }
    CardPromptService::Reset();
    return Rust::GfrStatus::Success;
  });
}

auto GFCardConnect(uint32_t index, Rust::GfrCardConnection* out_connection,
                   void* /*user_data*/) -> Rust::GfrStatus {
  return Guarded([&]() { return Connect(index, out_connection); });
}

auto GFCardTransmit(uint64_t session, const uint8_t* command,
                    uintptr_t command_len, uint8_t* answer,
                    uintptr_t* answer_len, void* /*user_data*/)
    -> Rust::GfrStatus {
  return Guarded([&]() {
    return Transmit(session, command, command_len, answer, answer_len);
  });
}

void GFCardDisconnect(uint64_t session, void* /*user_data*/) {
  Guarded([&]() { return Disconnect(session); });
}

auto GFCardPrompt(int32_t channel, Rust::GfrCardPrompt prompt,
                  const char* serial, void* /*user_data*/) -> Rust::GfrStatus {
  return Guarded([&]() { return Prompt(channel, prompt, serial); });
}

auto GFCardWait(uint32_t timeout_ms, void* /*user_data*/) -> Rust::GfrStatus {
  return Guarded([&]() { return Wait(timeout_ms); });
}

}  // extern "C"

}  // namespace

void RegisterCardTransport(std::unique_ptr<CardTransport> transport) {
  if (transport != nullptr) {
    LOG_I() << "smart card transport registered:" << transport->Name();
  }

  const bool available = transport != nullptr;
  std::shared_ptr<CardTransport> previous = std::move(transport);
  {
    std::lock_guard<std::mutex> lock(g_access_lock);
    std::swap(g_access.transport, previous);
  }
  if (!available) {
    Rust::gfr_card_set_host(nullptr);
    return;
  }
  const Rust::GfrCardHost host{GFCardBegin,      GFCardConnect, GFCardTransmit,
                               GFCardDisconnect, GFCardPrompt,  GFCardWait,
                               nullptr};
  Rust::gfr_card_set_host(&host);
}

auto CardTransportProblem() -> QString {
  const auto transport = CurrentTransport();
  return transport != nullptr ? transport->Problem() : QString();
}

}  // namespace GpgFrontend
