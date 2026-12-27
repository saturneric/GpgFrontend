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

#include <sodium.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <stdexcept>

#include "core/function/openpgp/CardPromptService.h"
#include "core/function/openpgp/CardTransport.h"

// A card that answers as an OpenPGP card does, behind the interface a reader
// stands behind. As it is it has no secrets: it says what it holds, and every
// PIN is a wrong one. HoldSecrets() makes it sign and decrypt with a key made
// for these tests, and lets it be changed. What a card may do wrong, and the
// other algorithms, are the business of the engine's own one
// (rust/src/card/soft.rs).

namespace GpgFrontend::Test {

inline const auto kOkAnswer = QByteArray::fromHex("9000");

/// The object @p tag around @p value, in BER.
inline auto Tlv(const char* tag, const QByteArray& value) -> QByteArray {
  auto out = QByteArray::fromHex(tag);
  if (value.size() > 0x7F) out.append(static_cast<char>(0x81));
  out.append(static_cast<char>(value.size()));
  return out + value;
}

/// What the test sets and reads of the card, whoever holds it.
struct SoftCard {
  static constexpr auto kSerial = "D2760001240103040006123456780000";

  std::atomic_bool present{true};
  std::atomic_bool busy{false};
  /// The user gives up while the card is waited for.
  std::atomic_bool given_up{false};
  /// Connecting throws, as when the system has no thread to give.
  std::atomic_bool throws{false};
  std::atomic_int tries{3};
  std::atomic_int admin_tries{3};
  /// How often a card was looked for.
  std::atomic_int looks{0};
  std::atomic_int pins_shown{0};
  std::atomic_int connections{0};
  std::atomic_int resets{0};
  std::array<QByteArray, 3> fingerprints;

  /// The key HoldSecrets() puts on the card, and its PIN. Its secrets are on
  /// no other card and protect nothing.
  static constexpr auto kPin = "123456";
  static constexpr auto kAdminPin = "12345678";
  static constexpr auto kEmail = "card@example.test";
  static constexpr auto kPublicKey = R"(-----BEGIN PGP PUBLIC KEY BLOCK-----

mDMEZZIAgBYJKwYBBAHaRw8BAQdA5tILNwAr6CeLbIO+eoQVVfWAwYCLdut0djoF
R3zNAR60HlNtYXJ0IENhcmQgPGNhcmRAZXhhbXBsZS50ZXN0PoiQBBMWCgA4FiEE
s/wenBisi69Cf98YtXa8AxkoTo8FAmWSAIACGwMFCwkIBwIGFQoJCAsCBBYCAwEC
HgECF4AACgkQtXa8AxkoTo9kogEAs/RibHOwMG1jpEZFaIsuPeMirOzvZBv60aMr
G2LuFvkBAPLlmY5MnDgZMWca0Ngi1yW5qLaUzVR4RY4vzsYSv+8BuDgEZZIAgBIK
KwYBBAGXVQEFAQEHQJCIGEpsqYTSLA1PF0SOzEX/QER0yEsZxfjx9nbXcPo6AwEI
B4h4BBgWCgAgFiEEs/wenBisi69Cf98YtXa8AxkoTo8FAmWSAIACGwwACgkQtXa8
AxkoTo/zfQEA23dqFYkhtM4Fw9GOHlnIzSYB/lnOEs7dhwfYfbB1nTMA/2U4xcwI
zbmob6dlTKE/3GkWZsHKqMRBjncHpIKuNkkB
=hN2D
-----END PGP PUBLIC KEY BLOCK-----
)";

  void HoldSecrets() {
    fingerprints = {
        QByteArray::fromHex("B3FC1E9C18AC8BAF427FDF18B576BC0319284E8F"),
        QByteArray::fromHex("E2345882B347766AADE79CE2112B9C485956C3D4"),
        QByteArray()};
    signing_seed_ = QByteArray::fromHex(
        "28f83fd762019e91ff47b9ba86380b5c85a912ef4f01a47774af08bb5d682a74");
    decryption_key_ = QByteArray::fromHex(
        "e0581ea4d0416a6f7f9bdb1231feeb0b944af6f16ad77e22daa91667e0cca27a");
  }

  /// Out of the reader's hands: no PIN counts any more.
  void Reset() {
    ++resets;
    may_sign_ = false;
    may_decrypt_ = false;
    may_change_ = false;
  }

  [[nodiscard]] auto PinStatus() const -> QByteArray {
    auto status = QByteArray::fromHex("017F7F7F000003");
    status[4] = static_cast<char>(tries.load());
    status[6] = static_cast<char>(admin_tries.load());
    return status;
  }

  /// Everything the application says about itself (GET DATA 6E).
  [[nodiscard]] auto ApplicationData() const -> QByteArray {
    const auto p384 = QByteArray::fromHex("2B81040022");
    const auto sign = signing_seed_.isEmpty()
                          ? QByteArray::fromHex("13") + p384
                          : QByteArray::fromHex("162B06010401DA470F01");
    const auto decrypt = decryption_key_.isEmpty()
                             ? QByteArray::fromHex("12") + p384
                             : QByteArray::fromHex("122B060104019755010501");
    QByteArray fprs;
    for (const auto& fpr : fingerprints) {
      fprs += fpr.isEmpty() ? QByteArray(20, '\0') : fpr;
    }
    const auto inner =
        Tlv("C0", QByteArray::fromHex("7C000BFE080000FF0000")) +
        Tlv("C1", sign) + Tlv("C2", decrypt) +
        Tlv("C3", QByteArray::fromHex("13") + p384) + Tlv("C4", PinStatus()) +
        Tlv("C5", fprs) + Tlv("C6", QByteArray(60, '\0')) +
        Tlv("CD", QByteArray::fromHex("5F0000005F00000000000000"));
    return Tlv("4F", QByteArray::fromHex(kSerial)) +
           Tlv("5F52", QByteArray::fromHex("0073C001E0059000")) +
           Tlv("7F66", QByteArray::fromHex("0202080002020800")) +
           Tlv("73", inner);
  }

  auto Answer(const QByteArray& command) -> QByteArray {
    const auto ins = static_cast<quint8>(command.at(1));
    const auto p1p2 = command.mid(2, 2).toHex();
    if (ins == 0xA4) return kOkAnswer;
    if (ins == 0xCA) {
      if (p1p2 == "006e") return ApplicationData() + kOkAnswer;
      if (p1p2 == "00c4") return PinStatus() + kOkAnswer;
      if (p1p2 == "0065") {
        return Tlv("5B", holder_) + Tlv("5F2D", "en") + Tlv("5F35", "9") +
               kOkAnswer;
      }
      if (p1p2 == "007a") {
        return Tlv("93", QByteArray::fromHex("000007")) + kOkAnswer;
      }
      if (p1p2 == "5f50") return "https://example.test/k.asc" + kOkAnswer;
      return QByteArray::fromHex("6A88");
    }
    if (ins == 0x20) {
      const auto status = Check(p1p2 == "0083", DataOf(command));
      if (status == kOkAnswer) {
        (p1p2 == "0081"   ? may_sign_
         : p1p2 == "0083" ? may_change_
                          : may_decrypt_) = true;
      }
      return status;
    }
    // The code it has, and right after it the new one.
    if (ins == 0x24) {
      const bool admin = p1p2 == "0083";
      auto& code = admin ? admin_pin_ : pin_;
      const auto both = DataOf(command);
      const auto status = Check(admin, both.left(code.size()));
      if (status == kOkAnswer) code = both.mid(code.size());
      return status;
    }
    if (ins == 0xDA) {
      if (!may_change_) return QByteArray::fromHex("6982");
      if (p1p2 == "005b") holder_ = DataOf(command);
      return kOkAnswer;
    }
    if (ins == 0x2A && p1p2 == "9e9a" && may_sign_) return Sign(command);
    if (ins == 0x2A && p1p2 == "8086" && may_decrypt_) return Agree(command);
    return QByteArray::fromHex("6D00");
  }

 private:
  QByteArray signing_seed_;
  QByteArray decryption_key_;
  QByteArray pin_ = kPin;
  QByteArray admin_pin_ = kAdminPin;
  QByteArray holder_ = "Doe<<Jane";
  std::atomic_bool may_sign_{false};
  std::atomic_bool may_decrypt_{false};
  std::atomic_bool may_change_{false};

  /// Compare @p code with the PIN, or the Admin PIN. A wrong one costs a try.
  auto Check(bool admin, const QByteArray& code) -> QByteArray {
    ++pins_shown;
    auto& left = admin ? admin_tries : tries;
    if (left > 0 && !signing_seed_.isEmpty() &&
        code == (admin ? admin_pin_ : pin_)) {
      left = 3;
      return kOkAnswer;
    }
    if (left > 0) --left;
    return QByteArray(1, 0x63) + static_cast<char>(0xC0 | left.load());
  }

  static auto Bytes(const QByteArray& data) -> const unsigned char* {
    return reinterpret_cast<const unsigned char*>(data.constData());
  }

  /// What a command carries: a length, and that many bytes. The length is one
  /// byte, or a null and two of them.
  static auto DataOf(const QByteArray& command) -> QByteArray {
    const auto byte = [&command](int at) {
      return static_cast<int>(static_cast<quint8>(command.at(at)));
    };
    if (byte(4) != 0 || command.size() < 7) return command.mid(5, byte(4));
    return command.mid(7, (byte(5) << 8) | byte(6));
  }

  [[nodiscard]] auto Sign(const QByteArray& command) const -> QByteArray {
    std::array<unsigned char, crypto_sign_PUBLICKEYBYTES> pk{};
    std::array<unsigned char, crypto_sign_SECRETKEYBYTES> sk{};
    crypto_sign_seed_keypair(pk.data(), sk.data(), Bytes(signing_seed_));
    const auto digest = DataOf(command);
    std::array<unsigned char, crypto_sign_BYTES> signature{};
    crypto_sign_detached(signature.data(), nullptr, Bytes(digest),
                         static_cast<unsigned long long>(digest.size()),
                         sk.data());
    return QByteArray(reinterpret_cast<const char*>(signature.data()),
                      static_cast<qsizetype>(signature.size())) +
           kOkAnswer;
  }

  /// The secret shared with the point that ends the command's data.
  [[nodiscard]] auto Agree(const QByteArray& command) const -> QByteArray {
    const auto point = DataOf(command).right(crypto_scalarmult_BYTES);
    std::array<unsigned char, crypto_scalarmult_BYTES> shared{};
    if (point.size() != crypto_scalarmult_BYTES ||
        crypto_scalarmult(shared.data(), Bytes(decryption_key_),
                          Bytes(point)) != 0) {
      return QByteArray::fromHex("6A80");
    }
    return QByteArray(reinterpret_cast<const char*>(shared.data()),
                      static_cast<qsizetype>(shared.size())) +
           kOkAnswer;
  }
};

class SoftConnection : public CardConnection {
 public:
  explicit SoftConnection(std::shared_ptr<SoftCard> card)
      : card_(std::move(card)) {
    ++card_->connections;
  }
  ~SoftConnection() override { card_->Reset(); }
  SoftConnection(const SoftConnection&) = delete;
  auto operator=(const SoftConnection&) -> SoftConnection& = delete;
  SoftConnection(SoftConnection&&) = delete;
  auto operator=(SoftConnection&&) -> SoftConnection& = delete;

  auto Transmit(const quint8* command, size_t command_len, quint8* answer,
                size_t* answer_len) -> CardStatus override {
    if (!card_->present) return CardStatus::kREMOVED;
    const auto out =
        card_->Answer(QByteArray(reinterpret_cast<const char*>(command),
                                 static_cast<qsizetype>(command_len)));
    if (*answer_len < static_cast<size_t>(out.size())) {
      return CardStatus::kFAILED;
    }
    std::copy(out.begin(), out.end(), answer);
    *answer_len = static_cast<size_t>(out.size());
    return CardStatus::kOK;
  }

 private:
  std::shared_ptr<SoftCard> card_;
};

/// A reader with the card in it, or not.
class SoftTransport : public CardTransport {
 public:
  explicit SoftTransport(std::shared_ptr<SoftCard> card)
      : card_(std::move(card)) {}

  [[nodiscard]] auto Name() const -> QString override { return u"soft"_s; }

  auto Connect(quint32 index, std::unique_ptr<CardConnection>* connection)
      -> CardStatus override {
    if (index == 0) {
      ++card_->looks;
      seen_ = card_->present;
    }
    if (index > 0 || !card_->present) return CardStatus::kNO_CARD;
    if (card_->throws) throw std::runtime_error("no thread");
    if (card_->given_up) CardPromptService::Cancel();
    if (card_->busy) return CardStatus::kBUSY;
    *connection = std::make_unique<SoftConnection>(card_);
    return CardStatus::kOK;
  }

  auto WaitForChange(int timeout_ms) -> CardStatus override {
    QThread::msleep(std::min(timeout_ms, 10));
    return seen_ != card_->present ? CardStatus::kOK : CardStatus::kNO_CARD;
  }

 private:
  std::shared_ptr<SoftCard> card_;
  bool seen_ = false;
};

}  // namespace GpgFrontend::Test
