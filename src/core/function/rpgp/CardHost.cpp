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

#include "CardHost.h"

#include <map>
#include <mutex>
#include <vector>

#include "core/GFCoreRust.h"
#include "core/function/openpgp/CardPromptService.h"
#include "core/function/openpgp/CardTransport.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/rpgp/ResultHandler.h"
#include "core/function/rpgp/RustEngineCallback.h"
#include "core/model/GpgKey.h"
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgContext.h"
#endif

namespace GpgFrontend {

namespace {

/// The registered transport and the connections made through it. Shared, so
/// one that is replaced lives until the call using it has returned.
struct CardAccess {
  std::shared_ptr<CardTransport> transport;
  std::map<uint64_t, std::shared_ptr<CardConnection>> connections;
  uint64_t last_connection = 0;
  /// GnuPG was made to let go of the card for the operation running now.
  bool asked_gnupg = false;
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

/**
 * @brief Make GnuPG's card daemons let go of the card, once per operation.
 *
 * A daemon keeps the card for as long as it runs, and with its own USB driver
 * it even hides the reader from PC/SC. gpg-agent starts it again when needed.
 *
 * @return whether it is worth another look at the readers
 */
auto TakeCardFromGnuPG() -> bool {
#if GF_ENGINE_GNUPG
  {
    std::lock_guard<std::mutex> lock(g_access_lock);
    if (std::exchange(g_access.asked_gnupg, true)) return false;
  }
  bool released = false;
  for (const auto& info : ListRuntimeChannels()) {
    // Held, so a change of the key databases does not take it away meanwhile.
    const auto lease = TryAcquireEngineLease(info.handle);
    if (!lease.has_value()) continue;
    auto& ctx = OpenPGPContext::GetInstance(info.handle);
    if (ctx.Engine() != OpenPGPEngine::kGNUPG || !ctx.Good()) continue;
    released = GpgCtx(ctx).ReleaseSmartCard() || released;
  }
  return released;
#else
  return false;
#endif
}

auto Connect(uint32_t index, Rust::GfrCardConnection* out_connection)
    -> Rust::GfrStatus {
  const auto transport = CurrentTransport();
  if (transport == nullptr) return Rust::GfrStatus::ErrorNoCard;

  std::unique_ptr<CardConnection> connection;
  auto status = transport->Connect(index, &connection);
  // No card at a later place only ends the list.
  if ((status == CardStatus::kBUSY ||
       (status == CardStatus::kNO_CARD && index == 0)) &&
      !CardPromptService::IsCanceled() && TakeCardFromGnuPG()) {
    status = transport->Connect(index, &connection);
  }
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
    CardPromptService::Reset();
    std::lock_guard<std::mutex> lock(g_access_lock);
    g_access.asked_gnupg = false;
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

/// Every card present, read by the rPGP engine.
auto ReadCardsRpgp(OpenPGPContext& ctx)
    -> std::tuple<GFError, QList<GpgOpenPGPCard>> {
  char* text = nullptr;
  const auto status = Rust::gfr_card_read(ctx.GetChannel(), &text);
  if (status != Rust::GfrStatus::Success) {
    TakeEngineErrorDetail(status, "read smart cards");
    return {FromRpgpStatus(status), {}};
  }
  const auto lines =
      QString::fromUtf8(text).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
  Rust::gfr_crypto_free_string(text);

  QList<QStringList> cards;
  for (const auto& line : lines) {
    if (line.startsWith(u"SERIALNO "_s)) cards.append(QStringList{});
    if (!cards.isEmpty()) cards.last().append(line);
  }
  return {GFError{}, QList<GpgOpenPGPCard>(cards.begin(), cards.end())};
}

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

auto ListCardsRpgpImpl(OpenPGPContext& ctx)
    -> std::tuple<GFError, QStringList> {
  const auto [err, cards] = ReadCardsRpgp(ctx);
  QStringList serials;
  for (const auto& card : cards) serials.append(card.serial_number);
  return {err, serials};
}

auto ReadCardRpgpImpl(OpenPGPContext& ctx, const QString& serial)
    -> std::tuple<GFError, GpgOpenPGPCard> {
  const auto [err, cards] = ReadCardsRpgp(ctx);
  if (!err.Ok()) return {err, {}};
  for (const auto& card : cards) {
    if (CardIdent(card.serial_number) == CardIdent(serial)) return {err, card};
  }
  return {GFError::Application(GFErrorCode::kNO_CARD), {}};
}

auto SetCardAttributeRpgpImpl(OpenPGPContext& ctx, const QString& serial,
                              const QString& name, const QString& value)
    -> std::tuple<GFError, QString> {
  const auto status = Rust::gfr_card_set_attribute(
      ctx.GetChannel(), serial.toUtf8().constData(), name.toUtf8().constData(),
      value.toUtf8().constData(), FetchPasswordCallback);
  return {FromRpgpStatus(status),
          TakeEngineErrorDetail(status, "set smart card attribute")};
}

auto ChangeCardCodeRpgpImpl(OpenPGPContext& ctx, const QString& serial,
                            CardCode code) -> std::tuple<GFError, QString> {
  const auto status = Rust::gfr_card_change_code(
      ctx.GetChannel(), serial.toUtf8().constData(),
      static_cast<Rust::GfrCardCode>(code), FetchPasswordCallback);
  return {FromRpgpStatus(status),
          TakeEngineErrorDetail(status, "change smart card code")};
}

auto LinkCardRpgpImpl(OpenPGPContext& ctx, const GpgOpenPGPCard& card,
                      const GpgKeyPtr& key)
    -> std::tuple<GFError, SmartCardLinkResult> {
  const auto serial = card.serial_number.toUtf8();
  QByteArrayList held;
  for (const auto& on_card : card.card_keys_info) {
    held.append(on_card.fingerprint.toUtf8());
  }
  std::vector<const char*> fprs;
  fprs.reserve(held.size());
  for (const auto& fpr : held) fprs.push_back(fpr.constData());

  SmartCardLinkResult result;
  const auto err =
      EditKeyRpgp(ctx, key->Fingerprint(), "link smart card",
                  [&](const GFKeyMetadata& /*meta*/,
                      const Rust::GfrBuffer& block, char** out) {
                    size_t linked = 0;
                    size_t kept = 0;
                    const auto status = Rust::gfr_card_link_key(
                        block, serial.constData(), fprs.data(), fprs.size(),
                        out, &linked, &kept);
                    result = {static_cast<int>(linked), static_cast<int>(kept)};
                    return status;
                  });
  return {err, result};
}

auto UnlinkCardRpgpImpl(OpenPGPContext& ctx, const GpgOpenPGPCard& card,
                        const GpgKeyPtr& key) -> GFError {
  const auto serial = card.serial_number.toUtf8();
  return EditKeyRpgp(ctx, key->Fingerprint(), "unlink smart card",
                     [&serial](const GFKeyMetadata& /*meta*/,
                               const Rust::GfrBuffer& block, char** out) {
                       bool is_secret = false;
                       return Rust::gfr_card_unlink_key(
                           block, serial.constData(), out, &is_secret);
                     });
}

auto CardIdent(const QString& serial) -> QString {
  auto* ident = Rust::gfr_card_ident(serial.toUtf8().constData());
  if (ident == nullptr) return serial;
  auto text = QString::fromUtf8(ident);
  Rust::gfr_crypto_free_string(ident);
  return text;
}

}  // namespace GpgFrontend
