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

#include <QByteArray>
#include <QCborValue>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <array>
#include <cstddef>
#include <optional>
#include <vector>

#include "GFSDKBuffer.h"
#include "GFSDKContext.h"
#include "GFSDKGpg.h"
#include "GFSDKGpgList.h"
#include "GFSDKProcess.h"
#include "GFSDKStorage.h"
#include "GFSDKUI.h"

/**
 * @file GFSDK.hpp
 * @brief C++ conveniences over the C SDK. Header-only, and still stateless.
 *
 * The C ABI reports absence, takes octets and hands back owned handles,
 * because those are the honest shapes for a boundary. None of that is
 * pleasant to write forty times in a module, so the pleasant forms live here:
 * they take and return QString, apply a fallback where a caller wants one,
 * and release what they borrowed.
 *
 * Every one of them takes the context explicitly, exactly like the C
 * functions they wrap. Nothing here holds state, and nothing looks a context
 * up: this is sugar over the ABI, not a second way of reaching the host.
 */

namespace gf::sdk {

/// Take a buffer's octets and release it. NULL yields an empty result.
inline auto TakeBytes(GFSDKContext* ctx, GFBufferRef buf) -> QByteArray {
  if (buf == nullptr) return {};
  const auto* data = static_cast<const char*>(GFBufferData(ctx, buf));
  const auto size = static_cast<qsizetype>(GFBufferSize(ctx, buf));
  QByteArray bytes(data == nullptr ? "" : data, size);
  GFBufferRelease(ctx, buf);
  return bytes;
}

/// The same, decoded as UTF-8.
inline auto TakeString(GFSDKContext* ctx, GFBufferRef buf) -> QString {
  return QString::fromUtf8(TakeBytes(ctx, buf));
}

/// A borrowed view over @p bytes, for passing into the C API.
///
/// The returned handle is OWNED and must be released; it is spelled as a
/// scope object so a caller cannot forget.
class Bytes {
 public:
  Bytes(GFSDKContext* ctx, const QByteArray& bytes)
      : ctx_(ctx),
        buf_(GFBufferNewFromBytes(ctx, bytes.constData(),
                                  static_cast<size_t>(bytes.size()))) {}
  ~Bytes() { GFBufferRelease(ctx_, buf_); }

  Bytes(const Bytes&) = delete;
  auto operator=(const Bytes&) -> Bytes& = delete;

  [[nodiscard]] auto view() const -> GFBufferView { return buf_; }
  operator GFBufferView() const { return buf_; }  // NOLINT(runtime/explicit)

 private:
  GFSDKContext* ctx_;
  GFBufferRef buf_;
};

/* --- the register table ---------------------------------------------------
 *
 * The C calls report absence, which is what makes "is it set" answerable at
 * all. These apply a fallback, which is what most callers actually want.
 */

inline auto StateText(GFSDKContext* ctx, const QString& ns, const QString& key,
                      const QString& fallback = {}) -> QString {
  GFBufferRef out = nullptr;
  if (GFStorageStateGetText(ctx, ns.toUtf8().constData(),
                            key.toUtf8().constData(), &out) != 0) {
    return fallback;
  }
  return TakeString(ctx, out);
}

inline void SetStateText(GFSDKContext* ctx, const QString& ns,
                         const QString& key, const QString& value) {
  const Bytes bytes(ctx, value.toUtf8());
  GFStorageStateSetText(ctx, ns.toUtf8().constData(), key.toUtf8().constData(),
                        bytes.view());
}

/**
 * @brief A setting, by key, in the module's own group or a shared Host one.
 *
 * Values are whatever a QVariant carries through CBOR: numbers, booleans,
 * strings, lists and maps of those. Never a secret -- settings are plain
 * files; secrets go in the GF_STORE_SECURE_DURABLE cache.
 */
inline auto Setting(GFSDKContext* ctx, int scope, const QString& key,
                    const QVariant& fallback = {}) -> QVariant {
  GFBufferRef out = nullptr;
  if (GFStorageSettingGet(ctx, scope, key.toUtf8().constData(), &out) != 0) {
    return fallback;
  }
  const auto* data = static_cast<const char*>(GFBufferData(ctx, out));
  const auto size = GFBufferSize(ctx, out);
  const auto value =
      QCborValue::fromCbor(QByteArray(data, static_cast<int>(size))).toVariant();
  GFBufferRelease(ctx, out);
  return value;
}

inline auto SetSetting(GFSDKContext* ctx, int scope, const QString& key,
                       const QVariant& value) -> bool {
  const Bytes bytes(ctx, QCborValue::fromVariant(value).toCbor());
  return GFStorageSettingSet(ctx, scope, key.toUtf8().constData(),
                             bytes.view()) == 0;
}

inline auto RemoveSetting(GFSDKContext* ctx, int scope, const QString& key)
    -> bool {
  return GFStorageSettingRemove(ctx, scope, key.toUtf8().constData()) == 0;
}

inline auto StateBool(GFSDKContext* ctx, const QString& ns, const QString& key,
                      bool fallback = false) -> bool {
  int value = 0;
  if (GFStorageStateGetBool(ctx, ns.toUtf8().constData(),
                            key.toUtf8().constData(), &value) != 0) {
    return fallback;
  }
  return value != 0;
}

inline void SetStateBool(GFSDKContext* ctx, const QString& ns,
                         const QString& key, bool value) {
  GFStorageStateSetBool(ctx, ns.toUtf8().constData(), key.toUtf8().constData(),
                        value ? 1 : 0);
}

inline auto StateInt(GFSDKContext* ctx, const QString& ns, const QString& key,
                     qint64 fallback = 0) -> qint64 {
  int64_t value = 0;
  if (GFStorageStateGetInt(ctx, ns.toUtf8().constData(),
                           key.toUtf8().constData(), &value) != 0) {
    return fallback;
  }
  return value;
}

inline auto StateChildren(GFSDKContext* ctx, const QString& ns,
                          const QString& key) -> QStringList {
  GFStringListRef list = nullptr;
  if (GFStorageStateListChildren(ctx, ns.toUtf8().constData(),
                                 key.toUtf8().constData(), &list) != 0) {
    return {};
  }

  QStringList children;
  const auto count = GFStringListCount(ctx, list);
  children.reserve(static_cast<qsizetype>(count));
  for (size_t i = 0; i < count; ++i) {
    children.append(QString::fromUtf8(GFStringListAt(ctx, list, i)));
  }
  GFStringListRelease(ctx, list);
  return children;
}

/* --- caches --------------------------------------------------------------- */

/// @return the stored value, or an empty string when the key is absent
inline auto CacheText(GFSDKContext* ctx, int store, const QString& key)
    -> QString {
  GFBufferRef out = nullptr;
  if (GFStorageCacheGet(ctx, store, key.toUtf8().constData(), &out) != 0) {
    return {};
  }
  return TakeString(ctx, out);
}

inline void SetCacheText(GFSDKContext* ctx, int store, const QString& key,
                         const QString& value, qint64 ttl_seconds = 0) {
  const Bytes bytes(ctx, value.toUtf8());
  GFStorageCacheSet(ctx, store, key.toUtf8().constData(), bytes.view(),
                    ttl_seconds);
}

inline void RemoveCache(GFSDKContext* ctx, int store, const QString& key) {
  GFStorageCacheRemove(ctx, store, key.toUtf8().constData());
}

/* --- keys ------------------------------------------------------------------
 *
 * The C forms take and return buffer handles, which is right for a boundary
 * and tedious in a module. These are the same calls with the handle work
 * done.
 */

inline auto ImportKeys(GFSDKContext* ctx, int channel, const QByteArray& data)
    -> int {
  const Bytes bytes(ctx, data);
  return GFGpgImportKeys(ctx, channel, bytes.view());
}

/// ImportKeys(), keeping only the certificates named in @p wanted; see
/// GFGpgImportKeysMatching.
inline auto ImportKeysMatching(GFSDKContext* ctx, int channel,
                               const QByteArray& data,
                               const QStringList& wanted,
                               int* dropped = nullptr) -> int {
  const Bytes bytes(ctx, data);
  const auto ids = wanted.join('\n').toUtf8();
  return GFGpgImportKeysMatching(ctx, channel, bytes.view(), ids.constData(),
                                 dropped);
}

inline auto ExportKey(GFSDKContext* ctx, int channel, const QString& key_id,
                      bool ascii) -> QByteArray {
  GFBufferRef out = nullptr;
  if (GFGpgExportKey(ctx, channel, key_id.toUtf8().constData(), ascii ? 1 : 0,
                     &out) != 0) {
    return {};
  }
  return TakeBytes(ctx, out);
}

inline auto PublicKey(GFSDKContext* ctx, int channel, const QString& key_id,
                      bool ascii) -> QByteArray {
  return TakeBytes(
      ctx,
      GFGpgPublicKey(ctx, channel, key_id.toUtf8().constData(), ascii ? 1 : 0));
}

/// A key's primary UID, as GFGpgKeyPrimaryUid() gives it.
struct KeyUid {
  QString name;
  QString email;

  /// "Name <email>", or just the name when there is no e-mail.
  [[nodiscard]] auto Address() const -> QString {
    return email.isEmpty() ? name : QString("%1 <%2>").arg(name, email);
  }
};

/// @return nullopt when the key is unknown or has no UID
inline auto PrimaryUid(GFSDKContext* ctx, int channel, const QString& key_id)
    -> std::optional<KeyUid> {
  if (key_id.isEmpty()) return std::nullopt;
  GFBufferRef name = nullptr;
  GFBufferRef email = nullptr;
  if (GFGpgKeyPrimaryUid(ctx, channel, key_id.toUtf8().constData(), &name,
                         &email, nullptr) != 0) {
    return std::nullopt;
  }
  return KeyUid{TakeString(ctx, name), TakeString(ctx, email)};
}

/* --- key lists -------------------------------------------------------------
 *
 * The C lists hand out borrowed rows that die with the list. These copy each
 * row into Qt types and release the list, so no row outlives it and no
 * release is forgotten. A row the host does not give (NULL, as when the
 * module's grant is revoked between the count and the row) is skipped, and a
 * field appended after what the host's row covers reads as empty. A refusal
 * reads as an empty list: every caller so far treats "none" and "could not
 * ask" alike.
 */

/// One key, as GFGpgFindKeys() or GFGpgKeyBriefOf() gives it.
struct KeyBrief {
  QString fingerprint;
  QString key_id;
  QString uid;                    ///< primary UID, "Name (Comment) <email>"
  QString matched_email;          ///< the UID e-mail that matched the query
  qint64 expires_at = 0;          ///< seconds since the epoch; 0 means never
  int usability = GF_KEY_USABLE;  ///< GF_KEY_USABLE ... GF_KEY_DISABLED
  bool can_encrypt = false;
  bool can_sign = false;
  bool matched_uid_is_primary = false;
  bool matched_uid_revoked = false;
  bool has_secret = false;   ///< the secret half is held
  bool sign_usable = false;  ///< the key, or the subkey named, can sign here
};

namespace detail {

/// Copies every row of @p list and releases it, whatever happened.
inline auto TakeKeyBriefs(GFSDKContext* ctx, GFGpgKeyBriefListRef list)
    -> QList<KeyBrief> {
  QList<KeyBrief> out;
  const auto count = GFGpgKeyBriefCount(ctx, list);
  out.reserve(static_cast<qsizetype>(count));
  for (size_t i = 0; i < count; ++i) {
    const auto* row = GFGpgKeyBriefAt(ctx, list, i);
    if (row == nullptr) continue;
    KeyBrief k;
    k.fingerprint = QString::fromUtf8(row->fingerprint);
    k.key_id = QString::fromUtf8(row->key_id);
    k.uid = QString::fromUtf8(row->uid);
    k.matched_email = QString::fromUtf8(row->matched_email);
    k.expires_at = row->expires_at;
    k.usability = row->usability;
    k.can_encrypt = row->can_encrypt != 0;
    k.can_sign = row->can_sign != 0;
    k.matched_uid_is_primary = row->matched_uid_is_primary != 0;
    k.matched_uid_revoked = row->matched_uid_revoked != 0;
    if (row->struct_size >=
        offsetof(GFGpgKeyBriefRow, sign_usable) + sizeof(row->sign_usable)) {
      k.has_secret = row->has_secret != 0;
      k.sign_usable = row->sign_usable != 0;
    }
    out.append(k);
  }
  GFGpgKeyBriefRelease(ctx, list);
  return out;
}

}  // namespace detail

/// @return the keys whose UID e-mail is @p email; empty when none or refused
inline auto FindKeys(GFSDKContext* ctx, int channel, const QString& email)
    -> QList<KeyBrief> {
  GFGpgKeyBriefListRef list = nullptr;
  if (GFGpgFindKeys(ctx, channel, email.toUtf8().constData(), &list) != 0) {
    GFGpgKeyBriefRelease(ctx, list);
    return {};
  }
  return detail::TakeKeyBriefs(ctx, list);
}

/// @return the key @p spec names (a key ID, a fingerprint or `SUBFPR!`);
///         nullopt when it is not in this key database or the call is refused
inline auto KeyBriefOf(GFSDKContext* ctx, int channel, const QString& spec)
    -> std::optional<KeyBrief> {
  GFGpgKeyBriefListRef list = nullptr;
  if (GFGpgKeyBriefOf(ctx, channel, spec.toUtf8().constData(), &list) != 0) {
    GFGpgKeyBriefRelease(ctx, list);
    return std::nullopt;
  }
  const auto rows = detail::TakeKeyBriefs(ctx, list);
  if (rows.isEmpty()) return std::nullopt;
  return rows.front();
}

/// A key a message names, as GFGpgSniffRecipients() and GFGpgSniffSigners()
/// give it.
struct Recipient {
  QString key_id;  ///< as the message names it: key id, or v6 fingerprint
  QString pub_algo;
  QString fingerprint;  ///< of the key it resolved to; empty if none
  QString uid;          ///< primary UID of that key; empty if none
  /// Of the certificate owning that key; empty if none, or from a host older
  /// than the field.
  QString primary_fingerprint;
  bool key_found = false;
  bool has_secret = false;  ///< the only field answering "can this be opened"
  bool hidden = false;      ///< the sender withheld the key id
};

namespace detail {

using SniffFn = int (*)(GFSDKContext*, int, GFBufferView,
                        GFGpgRecipientListRef*);

inline auto Sniff(GFSDKContext* ctx, SniffFn sniff, int channel,
                  const QByteArray& bytes) -> QList<Recipient> {
  QList<Recipient> out;
  const Bytes in(ctx, bytes);
  GFGpgRecipientListRef list = nullptr;
  if (sniff(ctx, channel, in.view(), &list) == 0) {
    const auto count = GFGpgRecipientCount(ctx, list);
    out.reserve(static_cast<qsizetype>(count));
    for (size_t i = 0; i < count; ++i) {
      const auto* row = GFGpgRecipientAt(ctx, list, i);
      if (row == nullptr) continue;
      Recipient r;
      r.key_id = QString::fromUtf8(row->key_id);
      r.pub_algo = QString::fromUtf8(row->pub_algo);
      r.fingerprint = QString::fromUtf8(row->fingerprint);
      r.uid = QString::fromUtf8(row->uid);
      r.key_found = row->key_found != 0;
      r.has_secret = row->has_secret != 0;
      r.hidden = row->hidden != 0;
      if (row->struct_size >= offsetof(GFGpgRecipientRow, primary_fingerprint) +
                                  sizeof(row->primary_fingerprint)) {
        r.primary_fingerprint = QString::fromUtf8(row->primary_fingerprint);
      }
      out.append(r);
    }
  }
  GFGpgRecipientRelease(ctx, list);
  return out;
}

}  // namespace detail

/// Who @p message was encrypted to, without decrypting it; see
/// GFGpgSniffRecipients().
inline auto SniffRecipients(GFSDKContext* ctx, int channel,
                            const QByteArray& message) -> QList<Recipient> {
  return detail::Sniff(ctx, &GFGpgSniffRecipients, channel, message);
}

/// Who signed @p signature, without verifying it; see GFGpgSniffSigners().
inline auto SniffSigners(GFSDKContext* ctx, int channel,
                         const QByteArray& signature) -> QList<Recipient> {
  return detail::Sniff(ctx, &GFGpgSniffSigners, channel, signature);
}

/// Every e-mail address in the keyring, or only those of keys whose secret
/// half is held; empty when refused. See GFGpgListAddresses().
inline auto ListAddresses(GFSDKContext* ctx, int channel, bool secret_only)
    -> QStringList {
  QStringList out;
  GFStringListRef list = nullptr;
  if (GFGpgListAddresses(ctx, channel, secret_only ? 1 : 0, &list) == 0) {
    const auto count = GFStringListCount(ctx, list);
    out.reserve(static_cast<qsizetype>(count));
    for (size_t i = 0; i < count; ++i) {
      const auto* address = GFStringListAt(ctx, list, i);
      if (address != nullptr) out.append(QString::fromUtf8(address));
    }
  }
  GFStringListRelease(ctx, list);
  return out;
}

/**
 * @brief Everything the host can say about one finished operation.
 *
 * The C call fills in a struct of three owned `char*`; this releases them and
 * hands back QStrings. Nine entry points used to exist for this, differing
 * only in the operation they named and in whether they produced the JSON.
 *
 * The capsule is CONSUMED by the call, so ask for everything in one go.
 */
struct Analysis {
  int status = -1;
  QString report;
  QString cards;
  QString info_json;
};

inline auto AnalyseResult(GFSDKContext* ctx, int channel, int operation,
                          uint32_t err, const QString& capsule_id,
                          uint32_t want = GF_GPG_ANALYSE_WANT_REPORT |
                                          GF_GPG_ANALYSE_WANT_CARDS |
                                          GF_GPG_ANALYSE_WANT_INFO_JSON)
    -> Analysis {
  GFGpgAnalysis raw{};
  raw.struct_size = sizeof(GFGpgAnalysis);

  Analysis out;
  out.status = GFGpgAnalyseResult(ctx, channel, operation, err,
                                  capsule_id.toUtf8().constData(), want, &raw);

  const auto take = [ctx](char* text) -> QString {
    if (text == nullptr) return {};
    auto value = QString::fromUtf8(text);
    GFMemFree(ctx, GF_ARENA_NORMAL, text);
    return value;
  };
  out.report = take(raw.report);
  out.cards = take(raw.cards);
  out.info_json = take(raw.info_json);
  return out;
}

/**
 * @brief The long key ID within a fingerprint, as the Host shows it.
 *
 * Where it sits depends on the key version: a v4 fingerprint (SHA-1, 40 hex
 * digits) ends with it, a v6 one (SHA-256, 64 hex digits) starts with it
 * (RFC 9580 5.5.4.3). Taking the last 16 digits of every fingerprint turns a
 * v6 one into an ID that appears nowhere else. Whitespace is dropped first;
 * anything that is neither length, a key ID included, comes back as it is.
 */
inline auto KeyIdOfFingerprint(const QString& fingerprint) -> QString {
  QString digits;
  digits.reserve(fingerprint.size());
  for (const auto c : fingerprint) {
    if (!c.isSpace()) digits.append(c);
  }
  if (digits.size() == 40) return digits.right(16);
  if (digits.size() == 64) return digits.left(16);
  return digits;
}

/* --- user interface --------------------------------------------------------
 *
 * The spec structs exist so the ABI can grow a field without a new entry
 * point. A caller that wants today's fields should not have to fill one in by
 * hand, so these do it.
 */

/// The directory a file dialog for user files should open in.
inline auto UserFilePath(GFSDKContext* ctx) -> QString {
  return TakeString(ctx, GFUIDefaultUserFilePath(ctx));
}

/// A size written the way the rest of the application writes it.
///
/// Pure, like GFUIHumanSize: it formats into a local buffer and needs no
/// context.
inline auto HumanSize(qint64 bytes) -> QString {
  std::array<char, 64> text{};
  const auto written = GFUIHumanSize(bytes, text.data(), text.size());
  return written < 0 ? QString() : QString::fromUtf8(text.data(), written);
}

/* --- external programs ---------------------------------------------------- */

/** One command for @ref RunCommands. */
struct Command {
  QString program;
  QStringList arguments;
  /// Called with the command's result. May be left null when nobody needs
  /// it: the command still runs. (The C contract skips a context whose
  /// callback is NULL, so @ref RunCommands supplies one that ignores it.)
  GFCommandExecuteCallback callback = nullptr;
  void* data = nullptr; /**< passed to @ref callback; the caller frees it */
};

/**
 * @brief Run several commands concurrently and wait for all of them.
 *
 * The contexts, argument arrays and strings are built here and live until the
 * call returns, which is all the host needs: process.execute borrows
 * everything it is given, so nothing is allocated through the SDK arenas.
 */
inline auto RunCommands(GFSDKContext* ctx, const QList<Command>& commands)
    -> int {
  if (commands.isEmpty()) return -1;

  // Every byte array is created before any pointer into one is taken, so no
  // later append can move storage that an argv entry already points at.
  std::vector<std::vector<QByteArray>> keep(commands.size());
  for (qsizetype i = 0; i < commands.size(); ++i) {
    keep[i].reserve(commands[i].arguments.size() + 1);
    keep[i].push_back(commands[i].program.toUtf8());
    for (const auto& argument : commands[i].arguments) {
      keep[i].push_back(argument.toUtf8());
    }
  }

  std::vector<std::vector<char*>> argv(commands.size());
  std::vector<GFCommandExecuteContext> contexts(commands.size());
  std::vector<GFCommandExecuteContext*> batch(commands.size());
  for (qsizetype i = 0; i < commands.size(); ++i) {
    for (size_t j = 1; j < keep[i].size(); ++j) {
      argv[i].push_back(keep[i][j].data());
    }
    contexts[i].cmd = keep[i].front().data();
    contexts[i].argc = static_cast<int32_t>(argv[i].size());
    contexts[i].argv = argv[i].data();
    // process.execute skips a context with no callback, so a command given
    // none would silently never run while the batch still reported success.
    contexts[i].cb = commands[i].callback != nullptr
                         ? commands[i].callback
                         : [](void*, int, const char*, const char*) {};
    contexts[i].data = commands[i].data;
    batch[i] = &contexts[i];
  }

  return GFProcessExecute(ctx, batch.data(), batch.size());
}

/**
 * @brief Run one command and wait for it.
 *
 * A batch of one: see @ref RunCommands.
 */
inline auto RunCommand(GFSDKContext* ctx, const QString& command,
                       const QStringList& arguments,
                       GFCommandExecuteCallback callback, void* data) -> int {
  return RunCommands(ctx, {Command{command, arguments, callback, data}});
}

}  // namespace gf::sdk
