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

#include "plat/common/PcscCard.h"

#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

#include "core/function/openpgp/CardPromptService.h"
#include "plat/common/PlatformCardTransport.h"

#if !defined(Q_OS_ANDROID)
#include <QLibrary>
#endif

namespace GpgFrontend {

namespace {

using namespace PcscAbi;  // NOLINT(google-build-using-namespace)

/// No answer of a card to one command is longer.
constexpr size_t kMaxAnswer = 65538;

auto StatusOf(Long result) -> CardStatus {
  switch (Code(result)) {
    case kSuccess:
      return CardStatus::kOK;
    case kSharingViolation:
      return CardStatus::kBUSY;
    case kNoSmartcard:
    case kRemovedCard:
    case kReaderUnavailable:
    case kUnknownReader:
    case kNoReaders:
    case kNoService:
    case kServiceStopped:
      return CardStatus::kREMOVED;
    // Another program reset the card, so the PIN it saw no longer counts.
    case kResetCard:
    default:
      return CardStatus::kFAILED;
  }
}

/// The longest command the reader behind @p card takes, or 0 if it does not
/// say (PC/SC part 10, sections 2.2 and 2.6.14).
auto MaxCommandBytesOf(const Api& api, Handle card) -> quint32 {
  if (api.control == nullptr) return 0;

  std::array<unsigned char, 264> features{};
  Dword length = 0;
  if (Code(api.control(card, kGetFeatures, nullptr, 0, features.data(),
                       features.size(), &length)) != kSuccess) {
    return 0;
  }
  // Entries of a tag, the length 4 and a control code in big-endian.
  Dword properties = 0;
  for (size_t i = 0; i + 6 <= std::min<size_t>(length, features.size());
       i += 6) {
    if (features.at(i) != kFeatureProperties || features.at(i + 1) != 4) {
      continue;
    }
    properties = qFromBigEndian<quint32>(features.data() + i + 2);
    break;
  }
  if (properties == 0) return 0;

  std::array<unsigned char, 264> values{};
  length = 0;
  if (Code(api.control(card, properties, nullptr, 0, values.data(),
                       values.size(), &length)) != kSuccess) {
    return 0;
  }
  // Entries of a tag, a length and a value in little-endian.
  const auto used = std::min<size_t>(length, values.size());
  for (size_t i = 0; i + 2 <= used; i += 2 + values.at(i + 1)) {
    const size_t value_len = values.at(i + 1);
    if (values.at(i) != kPropertyMaxApduSize || value_len > 4 ||
        i + 2 + value_len > used) {
      continue;
    }
    quint32 size = 0;
    for (size_t b = 0; b < value_len; ++b) {
      size |= static_cast<quint32>(values.at(i + 2 + b)) << (8 * b);
    }
    return size;
  }
  return 0;
}

/// A connected card, held by a transaction so that no other program's
/// commands come between ours.
class PcscConnection : public CardConnection {
 public:
  PcscConnection(Api api, Handle card, Dword protocol)
      : api_(api),
        card_(card),
        protocol_(protocol),
        max_command_bytes_(MaxCommandBytesOf(api_, card_)) {}

  ~PcscConnection() override {
    // Reset before the next program gets it, or it finds the PIN verified. Once
    // is enough: a card takes a while to come back from it.
    const auto reset = Code(api_.end(card_, kResetTheCard)) == kSuccess;
    api_.disconnect(card_, reset ? kLeaveCard : kResetTheCard);
  }

  PcscConnection(const PcscConnection&) = delete;
  auto operator=(const PcscConnection&) -> PcscConnection& = delete;
  PcscConnection(PcscConnection&&) = delete;
  auto operator=(PcscConnection&&) -> PcscConnection& = delete;

  [[nodiscard]] auto MaxCommandBytes() const -> quint32 override {
    return max_command_bytes_;
  }

  auto Transmit(const quint8* command, size_t command_len, quint8* answer,
                size_t* answer_len) -> CardStatus override {
    const IoRequest request{protocol_, sizeof(IoRequest)};
    auto length = static_cast<Dword>(std::min(*answer_len, kMaxAnswer));
    const auto result =
        api_.transmit(card_, &request, command, static_cast<Dword>(command_len),
                      nullptr, answer, &length);
    const auto status = StatusOf(result);
    if (status != CardStatus::kOK) {
      qWarning() << "PC/SC transmit failed:" << Qt::hex << Code(result);
      return status;
    }
    *answer_len = length;
    return CardStatus::kOK;
  }

 private:
  Api api_;
  Handle card_;
  Dword protocol_;
  quint32 max_command_bytes_;
};

/// A card on its way to be held by a transaction. PC/SC waits for the one of
/// another program without a limit, already when it connects, so a thread of
/// its own does that, and cleans up when it comes too late.
struct Holding {
  std::mutex lock;
  std::condition_variable changed;
  bool given_up = false;                ///< nobody waits for the card any more
  std::optional<std::uint32_t> result;  ///< once it is over
  Handle card = 0;                      ///< connected and held, on success
  Dword protocol = 0;
};

/// Connect to the card in @p reader and begin a transaction on it.
auto ConnectAndBegin(const Api& api, Context context, const QByteArray& reader,
                     Handle* card, Dword* protocol) -> std::uint32_t {
  // Shared, as others may have the card open without using it: the system
  // itself does on macOS. The transaction keeps them out while we use it. A
  // program that wants it alone, as GnuPG does, is a sharing violation.
  auto result = Code(api.connect(context, reader.constData(), kShareShared,
                                 kProtocolT0 | kProtocolT1, card, protocol));
  if (result != kSuccess) return result;

  result = Code(api.begin(*card));
  if (result == kResetCard) {
    // Reset by another program since: take note of it and go on.
    result = Code(api.reconnect(*card, kShareShared, kProtocolT0 | kProtocolT1,
                                kLeaveCard, protocol));
    if (result == kSuccess) result = Code(api.begin(*card));
  }
  if (result != kSuccess) api.disconnect(*card, kLeaveCard);
  return result;
}

void Hold(const Api& api, Context context, const QByteArray& reader,
          const std::shared_ptr<Holding>& holding) {
  Handle card = 0;
  Dword protocol = 0;
  const auto result = ConnectAndBegin(api, context, reader, &card, &protocol);

  std::unique_lock<std::mutex> lock(holding->lock);
  if (holding->given_up) {
    lock.unlock();
    if (result == kSuccess) {
      api.end(card, kLeaveCard);
      api.disconnect(card, kLeaveCard);
    }
    api.release(context);
    lock.lock();
  }
  holding->card = card;
  holding->protocol = protocol;
  holding->result = result;
  holding->changed.notify_all();
}

/// A reader and what was in it at the last look.
struct Reader {
  QByteArray name;
  bool present = false;
  /// What tells one card from the next put in: see kStateEventCount.
  Dword mark = 0;

  auto operator==(const Reader& other) const -> bool {
    return name == other.name && present == other.present && mark == other.mark;
  }
};

class PcscTransport : public CardTransport {
 public:
  PcscTransport(std::function<Api(QString*)> load,
                std::chrono::milliseconds hold_limit)
      : load_(std::move(load)), hold_limit_(hold_limit) {}

  ~PcscTransport() override {
    std::lock_guard<std::mutex> lock(lock_);
    drop_context();
  }

  PcscTransport(const PcscTransport&) = delete;
  auto operator=(const PcscTransport&) -> PcscTransport& = delete;
  PcscTransport(PcscTransport&&) = delete;
  auto operator=(PcscTransport&&) -> PcscTransport& = delete;

  [[nodiscard]] auto Name() const -> QString override { return u"PC/SC"_s; }

  [[nodiscard]] auto Problem() -> QString override {
    // Asked by the interface, which must not wait for a card at work; and a
    // service at work has no problem.
    const std::unique_lock<std::mutex> lock(lock_, std::try_to_lock);
    if (!lock.owns_lock() || ensure_context()) return {};
    if (!api_.Loaded()) {
      return QCoreApplication::translate(
          "GpgFrontend::SmartCard",
          "The smart card service of this system (PC/SC) was not found. It "
          "may have to be installed.");
    }
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    // The system runs the service only while a reader is there.
    return {};
#else
    return QCoreApplication::translate(
        "GpgFrontend::SmartCard",
        "The smart card service of this system (PC/SC) is not running.");
#endif
  }

  auto Connect(quint32 index, std::unique_ptr<CardConnection>* connection)
      -> CardStatus override {
    std::lock_guard<std::mutex> lock(lock_);
    if (index == 0) look();
    // Without a service there is no card either; Problem() says so.
    QByteArray reader;
    for (const auto& known : readers_) {
      if (!known.present) continue;
      if (index-- == 0) {
        reader = known.name;
        break;
      }
    }
    if (reader.isEmpty()) return CardStatus::kNO_CARD;
    return connect(reader, connection);
  }

  auto WaitForChange(int timeout_ms) -> CardStatus override {
    std::unique_lock<std::mutex> lock(lock_);
    const auto before = readers_;
    if (look(); readers_ != before) return CardStatus::kOK;

    std::vector<ReaderState> states;
    states.reserve(readers_.size());
    for (qsizetype i = 0; i < readers_.size(); ++i) {
      ReaderState state{};
      state.reader = before.at(i).name.constData();
      state.current_state = states_.at(i) & ~kStateChanged;
      states.push_back(state);
    }
    const auto context = context_;
    const auto api = api_;
    lock.unlock();
    // Without a reader, or a service that could tell, there is nothing to wait
    // on: just look again later.
    auto result = kNoReaders;
    if (!states.empty() && context.has_value()) {
      result = Code(api.status_change(*context, static_cast<Dword>(timeout_ms),
                                      states.data(),
                                      static_cast<Dword>(states.size())));
    }
    if (result != kSuccess && result != kTimeout) {
      QThread::msleep(static_cast<unsigned long>(timeout_ms));  // NOLINT
    }
    lock.lock();
    look();
    return readers_ != before ? CardStatus::kOK : CardStatus::kNO_CARD;
  }

 private:
  std::function<Api(QString*)> load_;
  std::chrono::milliseconds hold_limit_;
  std::mutex lock_;
  Api api_;
  std::optional<Context> context_;
  QList<Reader> readers_;  ///< as the last look found them
  QList<Dword> states_;    ///< the same, in the library's words
  /// By reader, the cards another program did not let go of in time.
  QMap<QByteArray, std::shared_ptr<Holding>> given_up_;

  auto ensure_context() -> bool {
    if (context_.has_value()) return true;
    if (!api_.Loaded()) {
      QString why_not;
      api_ = load_(&why_not);
      if (!api_.Loaded()) {
        qWarning() << "PC/SC cannot be used:" << why_not;
        return false;
      }
    }
    Context context = 0;
    const auto result = api_.establish(kScopeUser, nullptr, nullptr, &context);
    if (Code(result) != kSuccess) {
      qDebug() << "no PC/SC service:" << Qt::hex << Code(result);
      return false;
    }
    context_ = context;
    return true;
  }

  void drop_context() {
    if (context_.has_value()) api_.release(*context_);
    context_.reset();
  }

  /// The service went away and took the context with it.
  static auto IsContextLost(Long result) -> bool {
    const auto code = Code(result);
    return code == kInvalidHandle || code == kNoService ||
           code == kServiceStopped;
  }

  auto reader_names() -> QByteArrayList {
    // The list may grow between the two calls.
    for (int attempt = 0; attempt < 3; ++attempt) {
      if (!ensure_context()) return {};
      Dword length = 0;
      auto result = api_.list_readers(*context_, nullptr, nullptr, &length);
      QByteArray names;
      if (Code(result) == kSuccess && length > 0) {
        names.resize(static_cast<qsizetype>(length));
        result = api_.list_readers(*context_, nullptr, names.data(), &length);
      }
      if (IsContextLost(result)) {
        drop_context();
        continue;
      }
      if (Code(result) == kNoReaders || length == 0) return {};
      if (Code(result) != kSuccess) continue;
      names.truncate(static_cast<qsizetype>(length));
      // Names one after the other, each ended by a null, and an empty one.
      auto list = names.split('\0');
      list.removeAll(QByteArray());
      return list;
    }
    return {};
  }

  void look() {
    const auto names = reader_names();
    readers_.clear();
    states_.clear();
    if (names.isEmpty() || !context_.has_value()) return;

    std::vector<ReaderState> states;
    states.reserve(names.size());
    for (const auto& name : names) {
      ReaderState state{};
      state.reader = name.constData();
      states.push_back(state);
    }
    const auto result = api_.status_change(*context_, 0, states.data(),
                                           static_cast<Dword>(states.size()));
    if (Code(result) != kSuccess && Code(result) != kTimeout) {
      qWarning() << "PC/SC readers cannot be asked:" << Qt::hex << Code(result);
      if (IsContextLost(result)) drop_context();
      return;
    }
    for (qsizetype i = 0; i < names.size(); ++i) {
      const auto state = states.at(i).event_state;
      const auto present =
          (state & kStatePresent) != 0 && (state & kStateMute) == 0;
      readers_.append(
          Reader{names.at(i), present,
                 state & (kStateEventCount | kStatePresent | kStateMute)});
      states_.append(state);
    }
  }

  auto connect(const QByteArray& reader,
               std::unique_ptr<CardConnection>* connection) -> CardStatus {
    // One thread waiting for it is enough.
    if (const auto before = given_up_.value(reader); before != nullptr) {
      std::lock_guard<std::mutex> holding_lock(before->lock);
      if (!before->result.has_value()) return CardStatus::kBUSY;
      given_up_.remove(reader);
    }
    if (!ensure_context()) return CardStatus::kNO_CARD;

    auto holding = std::make_shared<Holding>();
    std::thread(Hold, api_, *context_, reader, holding).detach();
    if (!wait_for(*holding)) {
      qWarning() << "PC/SC: another program holds the card in" << reader;
      // The thread keeps the context, which the library locks while it waits;
      // the next look takes a new one.
      given_up_.insert(reader, holding);
      context_.reset();
      return CardStatus::kBUSY;
    }
    if (holding->result != kSuccess) {
      qInfo() << "PC/SC cannot connect to the card in" << reader << Qt::hex
              << *holding->result;
      return StatusOf(static_cast<Long>(*holding->result));
    }
    *connection = std::make_unique<PcscConnection>(api_, holding->card,
                                                   holding->protocol);
    return CardStatus::kOK;
  }

  /// Wait until @p holding is over; false when it is given up instead: after
  /// the limit, or as the user gave up or the application closes.
  auto wait_for(Holding& holding) const -> bool {
    constexpr std::chrono::milliseconds kLook(100);
    const auto end = std::chrono::steady_clock::now() + hold_limit_;
    std::unique_lock<std::mutex> lock(holding.lock);
    while (!holding.changed.wait_for(
        lock, std::min(kLook, hold_limit_),
        [&holding]() { return holding.result.has_value(); })) {
      if (std::chrono::steady_clock::now() >= end ||
          CardPromptService::IsCanceled()) {
        holding.given_up = true;
        return false;
      }
    }
    return true;
  }
};

#if !defined(Q_OS_ANDROID)

auto LoadSystemPcsc(QString* why_not) -> Api {
#if defined(Q_OS_WIN)
  // By its full path: a DLL of that name beside the application is not it.
  const auto path = QDir(qEnvironmentVariable("SystemRoot", u"C:\\Windows"_s))
                        .filePath(u"System32/winscard.dll"_s);
#elif defined(Q_OS_MACOS)
  const auto path = u"/System/Library/Frameworks/PCSC.framework/PCSC"_s;
#else
  // The version is part of the name: without it only a development package
  // has the file.
  const auto path = u"libpcsclite.so.1"_s;
#endif
  // Never unloaded: QLibrary leaves the library in place when it goes.
  QLibrary library(path);
  if (!library.load()) {
    *why_not = library.errorString();
    return {};
  }
  Api api;
  const auto take = [&library](auto& slot, const char* name) {
    slot = reinterpret_cast<std::remove_reference_t<decltype(slot)>>(
        library.resolve(name));
  };
  take(api.establish, "SCardEstablishContext");
  take(api.release, "SCardReleaseContext");
#if defined(Q_OS_WIN)
  take(api.list_readers, "SCardListReadersA");
  take(api.status_change, "SCardGetStatusChangeA");
  take(api.connect, "SCardConnectA");
#else
  take(api.list_readers, "SCardListReaders");
  take(api.status_change, "SCardGetStatusChange");
  take(api.connect, "SCardConnect");
#endif
  take(api.reconnect, "SCardReconnect");
  take(api.disconnect, "SCardDisconnect");
  take(api.begin, "SCardBeginTransaction");
  take(api.end, "SCardEndTransaction");
  take(api.transmit, "SCardTransmit");
#if defined(Q_OS_MACOS)
  // The one without the number has another signature there.
  take(api.control, "SCardControl132");
#else
  take(api.control, "SCardControl");
#endif
  if (!api.Loaded()) {
    *why_not = u"%1 lacks functions of PC/SC"_s.arg(library.fileName());
  }
  return api;
}

#endif

}  // namespace

auto MakePcscTransport(std::function<PcscAbi::Api(QString*)> load,
                       std::chrono::milliseconds hold_limit)
    -> std::unique_ptr<CardTransport> {
  return std::make_unique<PcscTransport>(std::move(load), hold_limit);
}

// Android has no PC/SC: a phone reaches cards through NFC and USB itself.
#if !defined(Q_OS_ANDROID)
void InstallPlatformCardTransport() {
  RegisterCardTransport(MakePcscTransport(LoadSystemPcsc));
}
#else
void InstallPlatformCardTransport() {}
#endif

}  // namespace GpgFrontend
