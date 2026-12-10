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

#include "openpgpapi/ApiHandler.h"

#include <algorithm>

#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgVerifyResult.h"
#include "core/typedef/GFTypedef.h"
#include "core/utils/GpgUtils.h"
#include "openpgpapi/ApiKeys.h"
#include "shell/result_analyse/GpgVerifyResultAnalyse.h"

namespace GpgFrontend::Mobile {

// ------------------------------------------------------------- passphrases

void ApiPassphrases::Hold(const QString& fpr, const GFBuffer& passphrase,
                          qint64 now_ms, bool saved) {
  const std::lock_guard<std::mutex> lock(mutex_);
  drop_expired(now_ms);
  held_.insert(fpr.toUpper(), {passphrase, now_ms, saved});
  wrong_.remove(fpr.toUpper());
  wrong_saved_.remove(fpr.toUpper());
}

auto ApiPassphrases::Find(const QString& fpr, qint64 now_ms)
    -> std::optional<GFBuffer> {
  const std::lock_guard<std::mutex> lock(mutex_);
  drop_expired(now_ms);
  const auto it = held_.find(fpr.toUpper());
  if (it == held_.end()) return std::nullopt;
  return it->passphrase;
}

void ApiPassphrases::MarkWrong(const QString& fpr) {
  const std::lock_guard<std::mutex> lock(mutex_);
  const auto it = held_.constFind(fpr.toUpper());
  if (it != held_.cend() && it->saved) wrong_saved_.insert(fpr.toUpper());
  held_.remove(fpr.toUpper());
  wrong_.insert(fpr.toUpper());
}

auto ApiPassphrases::WasWrong(const QString& fpr) const -> bool {
  const std::lock_guard<std::mutex> lock(mutex_);
  return wrong_.contains(fpr.toUpper());
}

auto ApiPassphrases::TakeWrongSaved(const QString& fpr) -> bool {
  const std::lock_guard<std::mutex> lock(mutex_);
  return wrong_saved_.remove(fpr.toUpper());
}

void ApiPassphrases::Clear() {
  const std::lock_guard<std::mutex> lock(mutex_);
  held_.clear();
  wrong_.clear();
  wrong_saved_.clear();
}

void ApiPassphrases::DropExpired(qint64 now_ms) {
  const std::lock_guard<std::mutex> lock(mutex_);
  drop_expired(now_ms);
}

auto ApiPassphrases::Count() const -> int {
  const std::lock_guard<std::mutex> lock(mutex_);
  return static_cast<int>(held_.size());
}

// A clock set back counts as expired too: the hold's age is unknown.
void ApiPassphrases::drop_expired(qint64 now_ms) {
  held_.removeIf([now_ms](const auto& it) {
    return now_ms < it.value().at || now_ms - it.value().at >= kLifeMs;
  });
}

// ------------------------------------------------------------------ helpers

namespace {

constexpr auto kActionPrefix = "org.openintents.openpgp.action.";

auto Reply(OpenPgpApiResultCode code) -> OpenPgpApiReply {
  OpenPgpApiReply reply;
  reply.code = code;
  return reply;
}

auto Success() -> OpenPgpApiReply {
  return Reply(OpenPgpApiResultCode::kSUCCESS);
}

auto Error(OpenPgpApiError error, const QString& message) -> OpenPgpApiReply {
  auto reply = Reply(OpenPgpApiResultCode::kERROR);
  reply.error = error;
  reply.error_message = message;
  return reply;
}

auto Ask(OpenPgpApiInteraction interaction, const QStringList& texts)
    -> OpenPgpApiReply {
  auto reply = Reply(OpenPgpApiResultCode::kINTERACTION);
  reply.interaction = interaction;
  reply.texts = texts;
  return reply;
}

auto Abstract(const GpgKeyPtrList& keys) -> GpgAbstractKeyPtrList {
  GpgAbstractKeyPtrList list;
  for (const auto& key : keys) list.append(key);
  return list;
}

/// The engine's error in words, for the calling application's log.
auto Describe(const GFError& err) -> QString {
  return DescribeGFError(err).second;
}

/// A signature's verdict cannot stop the decryption it came with.
auto IsVerifyError(GFErrorCode code) -> bool {
  switch (code) {
    case GFErrorCode::kNO_PUBLIC_KEY:
    case GFErrorCode::kBAD_SIGNATURE:
    case GFErrorCode::kSIGNATURE_EXPIRED:
    case GFErrorCode::kKEY_EXPIRED:
    case GFErrorCode::kKEY_REVOKED:
    case GFErrorCode::kWRONG_KEY_USAGE:
      return true;
    default:
      return false;
  }
}

/// "pgp-<hash>" as RFC 3156 names it: "SHA256" and "SHA2-256" both give
/// "pgp-sha256".
auto Micalg(const QString& hash) -> QString {
  auto name = hash.toLower().remove('-').remove('_').remove(' ');
  static const QStringList kSha2 = {
      QStringLiteral("224"), QStringLiteral("256"), QStringLiteral("384"),
      QStringLiteral("512")};
  if (name.startsWith(QStringLiteral("sha2")) && kSha2.contains(name.mid(4))) {
    name = QStringLiteral("sha") + name.mid(4);
  }
  return name.isEmpty() ? QString() : QStringLiteral("pgp-") + name;
}

auto IsAction(const QString& action, const char* name) -> bool {
  return action == QLatin1String(kActionPrefix) + QLatin1String(name);
}

/// How one call's passphrases went.
struct PassphraseOutcome {
  /// A key the engine asked a passphrase for, which nobody answered.
  QString unlock_fpr;
  bool caller_wrong = false;
  /// Asked for one no call can give (a new one, or a message's own).
  bool unanswerable = false;
  /// What was handed out: the key a held passphrase answered for, or the
  /// caller's own.
  QString held_fpr;
  bool caller_used = false;
};

}  // namespace

/// One call as it is served: what was asked, and the keys it may use.
struct OpenPgpApiHandler::Context {
  const OpenPgpApiCall& call;
  int channel;
  GpgKeyPtrList keys;
  PassphraseOutcome asked;
};

namespace {

/// What the engine asks for while one call's operation runs: the caller's
/// passphrase, or one held for the key; nothing else, and never a prompt.
///
/// Held by key, its primary fingerprint, whichever of its subkeys the engine
/// asks for: a key unlocked to decrypt is unlocked to sign as well.
class CallPassphrases {
 public:
  CallPassphrases(ApiPassphrases& held, std::function<qint64()> now,
                  const OpenPgpApiCall& call, const GpgKeyPtrList& keys,
                  PassphraseOutcome& outcome)
      : held_(held),
        now_(std::move(now)),
        call_(call),
        keys_(keys),
        outcome_(outcome) {}

  /// A decryption: a key whose passphrase is not held does not stop it, and
  /// it goes on to the message's other keys (one unprotected, or held).
  void TryOtherKeys() { try_other_keys_ = true; }

  auto Source() -> PassphraseSource {
    return [this](const PassphraseState& state) -> std::optional<GFBuffer> {
      // A new passphrase, or one for no key (a message encrypted to a
      // passphrase): nothing an application's call can be asked for here.
      if (state.ask_for_new || state.fpr.isEmpty()) {
        outcome_.unanswerable = true;
        return std::nullopt;
      }
      const auto fpr = KeyFprOf(state.fpr);
      if (state.retry) {
        WrongFor(fpr);
        return std::nullopt;
      }
      if (Given()) {
        outcome_.caller_used = true;
        return *call_.passphrase;
      }
      if (auto passphrase = held_.Find(fpr, now_()); passphrase) {
        outcome_.held_fpr = fpr;
        return passphrase;
      }
      if (!try_other_keys_) {
        outcome_.unlock_fpr = fpr;
        return std::nullopt;
      }
      // The first asked for is the one to unlock, should no key open it.
      if (outcome_.unlock_fpr.isEmpty()) outcome_.unlock_fpr = fpr;
      return GFBuffer();
    };
  }

  /// The operation failed on a bad passphrase. The engine may not ask again
  /// with retry set, so what was handed out is taken back here.
  void Rejected(GFErrorCode code) {
    if (code != GFErrorCode::kBAD_PASSPHRASE) return;
    if (outcome_.caller_used) {
      outcome_.caller_wrong = true;
    } else if (!outcome_.held_fpr.isEmpty()) {
      WrongFor(outcome_.held_fpr);
    }
  }

 private:
  /// The fingerprint of the key @p fpr (a subkey's, maybe) belongs to.
  [[nodiscard]] auto KeyFprOf(const QString& fpr) const -> QString {
    const auto key = KeyOfFingerprint(keys_, fpr);
    return key != nullptr ? key->Fingerprint().toUpper() : fpr;
  }

  [[nodiscard]] auto Given() const -> bool {
    return call_.passphrase.has_value() && !call_.passphrase->Empty();
  }

  void WrongFor(const QString& fpr) {
    if (Given()) {
      outcome_.caller_wrong = true;
      return;
    }
    held_.MarkWrong(fpr);
    outcome_.unlock_fpr = fpr;
  }

  ApiPassphrases& held_;
  std::function<qint64()> now_;
  const OpenPgpApiCall& call_;
  const GpgKeyPtrList& keys_;
  PassphraseOutcome& outcome_;
  bool try_other_keys_ = false;
};

}  // namespace

// ------------------------------------------------------------------ handler

OpenPgpApiHandler::OpenPgpApiHandler(Config config)
    : config_(std::move(config)) {}

auto OpenPgpApiHandler::Passphrases() -> ApiPassphrases& {
  return passphrases_;
}

auto OpenPgpApiHandler::Execute(const OpenPgpApiCall& call) -> OpenPgpApiReply {
  const std::lock_guard<std::mutex> lock(running_);

  if (config_.enabled && !config_.enabled()) {
    return Error(OpenPgpApiError::kGENERIC,
                 tr("GpgFrontend does not let other apps use your keys. "
                    "Turn it on in GpgFrontend's settings."));
  }

  const bool lookup = call.action == QLatin1String(kOpenPgpApiAddressLookup);
  const auto status = config_.check_app
                          ? config_.check_app(call.caller, call.caller_cert)
                          : ApiAppStatus::kUNKNOWN;
  if (status != ApiAppStatus::kALLOWED) {
    // A lookup cannot ask anything: it is just refused.
    if (lookup) return Error(OpenPgpApiError::kGENERIC, QString());
    const auto name =
        call.caller_label.isEmpty() ? call.caller : call.caller_label;
    // The label is the app's own choice: any app can call itself
    // "Thunderbird". What is allowed is the package (and its signer), so the
    // message names it beside the label.
    const auto who = name == call.caller
                         ? name
                         : name + QStringLiteral(" (") + call.caller + ')';
    return Ask(OpenPgpApiInteraction::kALLOW,
               {tr("Allow %1 to use your keys?").arg(name),
                status == ApiAppStatus::kREPLACED
                    ? tr("%1 was allowed before, but it is now signed by "
                         "someone else. It could be another app under the "
                         "same name. Allow it only if you installed this "
                         "version yourself.")
                          .arg(who)
                    : tr("%1 will be able to encrypt, decrypt and sign with "
                         "your keys. You are asked for a key's passphrase "
                         "before it is used.")
                          .arg(who),
                tr("Allow"), tr("Don't allow")});
  }

  const auto& action = call.action;
  if (IsAction(action, "CHECK_PERMISSION") ||
      IsAction(action, "UPDATE_AUTOCRYPT_PEER")) {
    // Peer keys from Autocrypt headers are not taken into the keyring:
    // nothing enters it unless the person puts it there.
    return Success();
  }

  Context ctx{call, config_.channel ? config_.channel() : 0, {}};
  for (const auto& key : GpgKeyRepository::GetInstance(ctx.channel).Fetch()) {
    ctx.keys.append(key);
  }

  OpenPgpApiReply reply;
  if (IsAction(action, "GET_SIGN_KEY_ID") ||
      IsAction(action, "GET_SIGN_KEY_ID_LEGACY")) {
    reply = get_sign_key_id(ctx);
  } else if (IsAction(action, "GET_KEY_IDS")) {
    reply = get_key_ids(ctx);
  } else if (IsAction(action, "GET_KEY")) {
    reply = get_key(ctx);
  } else if (IsAction(action, "QUERY_AUTOCRYPT_STATUS")) {
    reply = autocrypt_status(ctx);
  } else if (lookup) {
    reply = address_lookup(ctx);
  } else if (IsAction(action, "ENCRYPT") ||
             IsAction(action, "SIGN_AND_ENCRYPT")) {
    reply = encrypt(ctx, IsAction(action, "SIGN_AND_ENCRYPT"));
  } else if (IsAction(action, "DETACHED_SIGN") ||
             IsAction(action, "CLEARTEXT_SIGN")) {
    reply = sign(ctx, IsAction(action, "DETACHED_SIGN"));
  } else if (IsAction(action, "DECRYPT_VERIFY") ||
             IsAction(action, "DECRYPT_METADATA")) {
    reply = decrypt_verify(ctx, IsAction(action, "DECRYPT_METADATA"));
  } else {
    return Error(OpenPgpApiError::kGENERIC,
                 tr("GpgFrontend does not offer this: %1").arg(action));
  }

  if (config_.after_operation) config_.after_operation();

  // A key's passphrase nobody gave: the person is asked, and the caller
  // tries again.
  if (ctx.asked.caller_wrong) {
    return Error(OpenPgpApiError::kNO_OR_WRONG_PASSPHRASE,
                 tr("The passphrase given was wrong."));
  }
  if (!ctx.asked.unlock_fpr.isEmpty()) {
    const auto key = KeyOfFingerprint(ctx.keys, ctx.asked.unlock_fpr);
    auto ask = Ask(OpenPgpApiInteraction::kUNLOCK,
                   {tr("Unlock the key"),
                    key != nullptr ? KeyLabel(*key) : ctx.asked.unlock_fpr,
                    tr("Unlock"), tr("Cancel")});
    ask.unlock_fpr = ctx.asked.unlock_fpr;
    return ask;
  }
  if (ctx.asked.unanswerable && reply.code == OpenPgpApiResultCode::kERROR) {
    return Error(OpenPgpApiError::kNO_OR_WRONG_PASSPHRASE,
                 tr("This needs a passphrase GpgFrontend cannot ask for "
                    "here. Open the message in GpgFrontend."));
  }
  return reply;
}

// ------------------------------------------------------------------ keys

auto OpenPgpApiHandler::get_sign_key_id(Context& ctx) -> OpenPgpApiReply {
  GpgKeyPtrList own;
  for (const auto& key : ctx.keys) {
    if (CanSignWith(*key)) own.append(key);
  }

  // Chosen: asked again with the choice made.
  if (ctx.call.sign_key_id.has_value()) {
    const auto key = KeyOfApiId(own, *ctx.call.sign_key_id);
    if (key == nullptr) {
      return Error(OpenPgpApiError::kGENERIC,
                   tr("The key chosen cannot sign: it is not yours, or it "
                      "expired or was revoked."));
    }
    auto reply = Success();
    reply.sign_key_id = ApiKeyId(*key);
    const auto ids = UserIdsOf(*key);
    reply.primary_user_id = ids.isEmpty() ? QString() : ids.first();
    reply.key_creation_ms = key->CreationTime().toMSecsSinceEpoch();
    return reply;
  }

  if (own.isEmpty()) {
    return Error(OpenPgpApiError::kGENERIC,
                 tr("You have no key to sign with. Make one in GpgFrontend "
                    "first."));
  }

  // The key asked for first, then one with the account's address, then the
  // newest.
  qsizetype chosen = -1;
  if (ctx.call.preselect_key_id.has_value()) {
    const auto key = KeyOfApiId(own, *ctx.call.preselect_key_id);
    chosen = key != nullptr ? own.indexOf(key) : -1;
  }
  if (chosen < 0 && !ctx.call.user_id.isEmpty()) {
    const auto matching = KeysOfAddress(own, ctx.call.user_id, CanSignWith);
    if (!matching.isEmpty()) chosen = own.indexOf(matching.first());
  }
  const auto preselected = chosen >= 0 ? own.value(chosen) : GpgKeyPtr();
  std::stable_sort(own.begin(), own.end(),
                   [](const GpgKeyPtr& a, const GpgKeyPtr& b) {
                     return a->CreationTime() > b->CreationTime();
                   });

  auto reply =
      Ask(OpenPgpApiInteraction::kCHOOSE_SIGN_KEY,
          {tr("Choose your key"), QString(), tr("Use this key"), tr("Cancel")});
  for (const auto& key : own) {
    reply.choice_ids.append(ApiKeyId(*key));
    reply.choice_labels.append(KeyLabel(*key));
    reply.choice_checked.append(preselected != nullptr ? key == preselected
                                                       : key == own.first());
  }
  return reply;
}

namespace {

/// The recipients a call names, by key id and by address.
struct Recipients {
  GpgKeyPtrList keys;
  QStringList missing;  ///< addresses, and key ids, with no usable key
  /// Addresses with more than one usable key, and those keys.
  QList<QPair<QString, GpgKeyPtrList>> ambiguous;
};

auto ResolveRecipients(const GpgKeyPtrList& all, const OpenPgpApiCall& call)
    -> Recipients {
  Recipients found;
  auto add = [&found](const GpgKeyPtr& key) {
    if (!found.keys.contains(key)) found.keys.append(key);
  };

  for (const auto id : call.key_ids) {
    const auto key = KeyOfApiId(all, id);
    if (key != nullptr && CanEncryptTo(*key)) {
      add(key);
    } else {
      found.missing.append(
          KeyIdOfFingerprint(QString::number(static_cast<quint64>(id), 16)
                                 .rightJustified(16, '0')));
    }
  }

  const auto selected = call.key_ids_selected.value_or(QList<qint64>{});
  for (const auto id : selected) {
    const auto key = KeyOfApiId(all, id);
    if (key != nullptr && CanEncryptTo(*key)) add(key);
  }

  for (const auto& user_id : call.user_ids) {
    const auto candidates = KeysOfAddress(all, user_id, CanEncryptTo);
    if (candidates.isEmpty()) {
      found.missing.append(user_id);
      continue;
    }
    if (candidates.size() == 1) {
      add(candidates.first());
      continue;
    }
    // Chosen before, among these: what was chosen stands.
    if (std::any_of(candidates.begin(), candidates.end(),
                    [&found, &selected](const GpgKeyPtr& key) {
                      return selected.contains(ApiKeyId(*key)) &&
                             found.keys.contains(key);
                    })) {
      continue;
    }
    found.ambiguous.append({user_id, candidates});
  }
  return found;
}

}  // namespace

namespace {

auto ChooseKeys(const QList<QPair<QString, GpgKeyPtrList>>& ambiguous,
                const QStringList& texts) -> OpenPgpApiReply {
  auto reply = Ask(OpenPgpApiInteraction::kCHOOSE_KEYS, texts);
  for (const auto& [address, keys] : ambiguous) {
    for (const auto& key : keys) {
      if (reply.choice_ids.contains(ApiKeyId(*key))) continue;
      reply.choice_ids.append(ApiKeyId(*key));
      reply.choice_labels.append(KeyLabel(*key));
      // The newest of each address's keys.
      reply.choice_checked.append(key == keys.first());
    }
  }
  return reply;
}

}  // namespace

auto OpenPgpApiHandler::get_key_ids(Context& ctx) -> OpenPgpApiReply {
  const auto found = ResolveRecipients(ctx.keys, ctx.call);
  if (!found.ambiguous.isEmpty()) {
    return ChooseKeys(found.ambiguous, {tr("Choose the keys to use"), QString(),
                                        tr("Use"), tr("Cancel")});
  }
  auto reply = Success();
  QList<qint64> ids;
  for (const auto& key : found.keys) ids.append(ApiKeyId(*key));
  reply.key_ids = ids;
  return reply;
}

auto OpenPgpApiHandler::get_key(Context& ctx) -> OpenPgpApiReply {
  GpgKeyPtr key;
  if (ctx.call.key_id.has_value()) {
    key = KeyOfApiId(ctx.keys, *ctx.call.key_id);
  } else if (!ctx.call.user_id.isEmpty()) {
    const auto matching = KeysOfAddress(
        ctx.keys, ctx.call.user_id, [](const GpgKey& k) { return k.IsGood(); });
    if (!matching.isEmpty()) key = matching.first();
  }
  if (key == nullptr) {
    return Error(OpenPgpApiError::kGENERIC, tr("There is no such key."));
  }

  auto reply = Success();
  if (!ctx.call.has_output) return reply;
  auto [err, exported] =
      KeyImportExportOperation::GetInstance(ctx.channel)
          .ExportKey(key, false, ctx.call.armor.value_or(false),
                     ctx.call.minimize);
  if (!err.Ok()) {
    return Error(OpenPgpApiError::kGENERIC,
                 tr("The key was not exported: %1").arg(Describe(err)));
  }
  reply.output = exported;
  return reply;
}

auto OpenPgpApiHandler::autocrypt_status(Context& ctx) -> OpenPgpApiReply {
  if (ctx.call.user_ids.isEmpty() && ctx.call.key_ids.isEmpty()) {
    return Error(OpenPgpApiError::kNO_USER_IDS, tr("No recipients given."));
  }
  const auto found = ResolveRecipients(ctx.keys, ctx.call);
  auto reply = Success();
  // 0: unavailable, 2: available. GpgFrontend keeps no Autocrypt state, so
  // never "mutual" or "discourage".
  reply.autocrypt_status = found.missing.isEmpty() ? 2 : 0;
  bool confirmed = found.missing.isEmpty() && found.ambiguous.isEmpty();
  for (const auto& key : found.keys) {
    confirmed = confirmed && key->IsPrivateKey();
  }
  reply.keys_confirmed = confirmed;
  return reply;
}

namespace {

/// An address's status in a lookup: 0 no key, 1 another's, 2 one's own.
auto AddressStatus(const GpgKeyPtrList& keys) -> int {
  if (keys.isEmpty()) return 0;
  return std::any_of(keys.begin(), keys.end(),
                     [](const GpgKeyPtr& key) { return key->IsPrivateKey(); })
             ? 2
             : 1;
}

}  // namespace

auto OpenPgpApiHandler::address_lookup(Context& ctx) -> OpenPgpApiReply {
  auto reply = Success();
  const auto& asked = ctx.call.user_ids;

  // One pattern with '%', as SQL's LIKE spells it: the addresses of the
  // keys that may be encrypted to, whose user ID has the rest in it.
  if (asked.size() == 1 && asked.first().contains(u'%')) {
    auto needle = asked.first();
    needle.remove(u'%');
    QSet<QString> seen;
    for (const auto& key : ctx.keys) {
      if (!CanEncryptTo(*key)) continue;
      for (const auto& user_id : UserIdsOf(*key)) {
        const auto address = AddressOf(user_id);
        if (address.isEmpty() || seen.contains(address) ||
            !user_id.contains(needle, Qt::CaseInsensitive)) {
          continue;
        }
        seen.insert(address);
        reply.addresses.append(
            {address, user_id,
             AddressStatus(KeysOfAddress(ctx.keys, address, CanEncryptTo))});
      }
    }
    return reply;
  }

  for (const auto& address : asked) {
    const auto keys = KeysOfAddress(ctx.keys, address, CanEncryptTo);
    QString user_id;
    if (!keys.isEmpty()) {
      const auto ids = UserIdsOf(*keys.first());
      const auto named =
          std::find_if(ids.begin(), ids.end(), [&address](const QString& id) {
            return AddressOf(id) == AddressOf(address);
          });
      user_id = named != ids.end() ? *named : ids.value(0);
    }
    reply.addresses.append({address, user_id, AddressStatus(keys)});
  }
  return reply;
}

// ---------------------------------------------------------------- crypto

auto OpenPgpApiHandler::encrypt(Context& ctx, bool sign) -> OpenPgpApiReply {
  if (ctx.call.user_ids.isEmpty() && ctx.call.key_ids.isEmpty() &&
      !ctx.call.key_ids_selected.has_value()) {
    return Error(OpenPgpApiError::kNO_USER_IDS, tr("No recipients given."));
  }
  const auto found = ResolveRecipients(ctx.keys, ctx.call);
  if (!found.ambiguous.isEmpty()) {
    return ChooseKeys(found.ambiguous,
                      {tr("Choose the keys to encrypt to"), QString(),
                       tr("Encrypt"), tr("Cancel")});
  }
  if (!found.missing.isEmpty()) {
    const auto message = tr("No usable key for: %1")
                             .arg(found.missing.join(QStringLiteral(", ")));
    return Error(ctx.call.opportunistic
                     ? OpenPgpApiError::kOPPORTUNISTIC_MISSING_KEYS
                     : OpenPgpApiError::kGENERIC,
                 message);
  }
  if (found.keys.isEmpty()) {
    return Error(OpenPgpApiError::kNO_USER_IDS, tr("No recipients given."));
  }

  GpgKeyPtr signer;
  if (sign) {
    if (ctx.call.sign_key_id.has_value()) {
      signer = KeyOfApiId(ctx.keys, *ctx.call.sign_key_id);
    }
    if (signer == nullptr || !CanSignWith(*signer)) {
      return Error(OpenPgpApiError::kGENERIC, tr("No signing key given."));
    }
  }
  if (!ctx.call.input.has_value()) {
    return Error(OpenPgpApiError::kGENERIC, tr("Nothing to encrypt."));
  }

  const bool armor = ctx.call.armor.value_or(false);
  CallPassphrases asking(passphrases_, config_.now_ms, ctx.call, ctx.keys,
                         ctx.asked);
  const ScopedPassphraseSource source(asking.Source());
  auto& opera = MessageCryptoOperation::GetInstance(ctx.channel);
  auto [err, data] =
      sign ? opera.EncryptSignSync(Abstract(found.keys), Abstract({signer}),
                                   *ctx.call.input, armor)
           : opera.EncryptSync(Abstract(found.keys), *ctx.call.input, armor);
  asking.Rejected(err.code);
  if (!err.Ok()) {
    return Error(OpenPgpApiError::kGENERIC,
                 tr("Not encrypted: %1").arg(Describe(err)));
  }

  auto reply = Success();
  reply.output = ExtractParams<GFBuffer>(data, sign ? 2 : 1);
  return reply;
}

auto OpenPgpApiHandler::sign(Context& ctx, bool detached) -> OpenPgpApiReply {
  GpgKeyPtr signer;
  if (ctx.call.sign_key_id.has_value()) {
    signer = KeyOfApiId(ctx.keys, *ctx.call.sign_key_id);
  }
  if (signer == nullptr || !CanSignWith(*signer)) {
    return Error(OpenPgpApiError::kGENERIC, tr("No signing key given."));
  }
  if (!ctx.call.input.has_value()) {
    return Error(OpenPgpApiError::kGENERIC, tr("Nothing to sign."));
  }

  CallPassphrases asking(passphrases_, config_.now_ms, ctx.call, ctx.keys,
                         ctx.asked);
  const ScopedPassphraseSource source(asking.Source());
  auto [err, data] =
      MessageCryptoOperation::GetInstance(ctx.channel)
          .SignSync(Abstract({signer}), *ctx.call.input,
                    detached ? GpgSignMode::kDETACH : GpgSignMode::kCLEAR,
                    detached ? ctx.call.armor.value_or(false) : true);
  asking.Rejected(err.code);
  if (!err.Ok()) {
    return Error(OpenPgpApiError::kGENERIC,
                 tr("Not signed: %1").arg(Describe(err)));
  }

  auto reply = Success();
  const auto signature = ExtractParams<GFBuffer>(data, 1);
  if (detached) {
    reply.detached_signature = signature;
    reply.micalg = Micalg(ExtractParams<GpgSignResult>(data, 0).HashAlgo());
  } else {
    reply.output = signature;
  }
  return reply;
}

namespace {

auto SignatureResult(int channel, const GpgKeyPtrList& keys, const GFError& err,
                     const GpgVerifyResult& result, const QString& sender)
    -> OpenPgpApiSignatureResult {
  OpenPgpApiSignatureResult out;
  const auto signatures = result.GetSignature();
  if (signatures.isEmpty()) return out;

  // The first good signature speaks for the message; else the first.
  qsizetype chosen = 0;
  for (qsizetype i = 0; i < signatures.size(); ++i) {
    if (signatures.at(i).GetStatus().Ok()) {
      chosen = i;
      break;
    }
  }
  const auto& signature = signatures.at(chosen);

  const auto key = KeyOfFingerprint(keys, signature.GetFingerprint());
  out.key_id = key != nullptr
                   ? ApiKeyId(*key)
                   : ApiKeyIdOf(KeyIdOfFingerprint(signature.GetFingerprint()));
  out.time_ms = signature.GetCreateTime().isValid()
                    ? signature.GetCreateTime().toMSecsSinceEpoch()
                    : 0;
  if (key != nullptr) {
    out.user_ids = UserIdsOf(*key);
    out.primary_user_id = out.user_ids.value(0);
  }

  const bool own = key != nullptr && key->IsPrivateKey();
  switch (signature.GetStatus().code) {
    case GFErrorCode::kOK: {
      // Read as the result sheet reads it: what the analysis finds of the
      // key behind it is said here too.
      GpgVerifyResultAnalyse analyse(channel, err, result);
      analyse.Analyse();
      const auto analysed = analyse.GetOpInfo().signatures;
      out.result = chosen < analysed.size()
                       ? GoodSignatureResult(analysed.at(chosen), own)
                       : OpenPgpApiSignature::kINVALID_SIGNATURE;
      break;
    }
    case GFErrorCode::kNO_PUBLIC_KEY:
      out.result = OpenPgpApiSignature::kKEY_MISSING;
      break;
    case GFErrorCode::kKEY_REVOKED:
      out.result = OpenPgpApiSignature::kINVALID_KEY_REVOKED;
      break;
    case GFErrorCode::kKEY_EXPIRED:
      out.result = OpenPgpApiSignature::kINVALID_KEY_EXPIRED;
      break;
    case GFErrorCode::kUNSUPPORTED_ALGORITHM:
      out.result = OpenPgpApiSignature::kINVALID_KEY_INSECURE;
      break;
    default:
      out.result = OpenPgpApiSignature::kINVALID_SIGNATURE;
      break;
  }
  const bool valid = out.result == OpenPgpApiSignature::kVALID_KEY_CONFIRMED ||
                     out.result == OpenPgpApiSignature::kVALID_KEY_UNCONFIRMED;
  if (out.result == OpenPgpApiSignature::kVALID_KEY_CONFIRMED) {
    out.confirmed_user_ids = out.user_ids;
  }

  if (sender.isEmpty() || !valid) {
    out.sender_status = OpenPgpApiSenderStatus::kUNKNOWN;
  } else {
    const auto address = AddressOf(sender);
    const bool named = std::any_of(
        out.user_ids.begin(), out.user_ids.end(),
        [&address](const QString& id) { return AddressOf(id) == address; });
    if (!named) {
      out.sender_status = OpenPgpApiSenderStatus::kUSER_ID_MISSING;
    } else if (out.result == OpenPgpApiSignature::kVALID_KEY_CONFIRMED) {
      out.sender_status = OpenPgpApiSenderStatus::kUSER_ID_CONFIRMED;
    } else {
      out.sender_status = OpenPgpApiSenderStatus::kUSER_ID_UNCONFIRMED;
    }
  }
  return out;
}

}  // namespace

auto GoodSignatureResult(const GpgVerifySigInfo& analysed, bool own)
    -> OpenPgpApiSignature {
  if (analysed.rejected) return OpenPgpApiSignature::kINVALID_SIGNATURE;
  switch (analysed.validity) {
    case GpgSigValidity::kFULLY_VALID:
      // Confirmed: the key is one's own, or GnuPG's trust model vouches for
      // it. The rPGP engine has none, so another's key is unconfirmed, as
      // an uncertified key is to OpenKeychain.
      return own || analysed.trustModel
                 ? OpenPgpApiSignature::kVALID_KEY_CONFIRMED
                 : OpenPgpApiSignature::kVALID_KEY_UNCONFIRMED;
    case GpgSigValidity::kVALID_NOT_FULLY_TRUSTED:
      return own ? OpenPgpApiSignature::kVALID_KEY_CONFIRMED
                 : OpenPgpApiSignature::kVALID_KEY_UNCONFIRMED;
    case GpgSigValidity::kVALID_WITH_ISSUES:
      // Valid, but not to be credited to one identity: not even one's own.
      return OpenPgpApiSignature::kVALID_KEY_UNCONFIRMED;
    default:
      return OpenPgpApiSignature::kINVALID_SIGNATURE;
  }
}

namespace {

auto IsClearSigned(const GFBuffer& input) -> bool {
  return input.ConvertToQByteArray().trimmed().startsWith(
      "-----BEGIN PGP SIGNED MESSAGE-----");
}

}  // namespace

auto OpenPgpApiHandler::decrypt_verify(Context& ctx, bool metadata_only)
    -> OpenPgpApiReply {
  if (!ctx.call.input.has_value()) {
    return Error(OpenPgpApiError::kGENERIC, tr("Nothing to decrypt."));
  }
  const auto& input = *ctx.call.input;
  auto& opera = MessageCryptoOperation::GetInstance(ctx.channel);

  // Only verified: a detached signature, or a message that is signed and
  // not encrypted.
  auto verified = [&](const GFBuffer& signature) -> OpenPgpApiReply {
    auto [err, data] = opera.VerifySync(input, signature);
    if (!data->Check<GpgVerifyResult, GFBuffer>()) {
      return Error(OpenPgpApiError::kGENERIC,
                   tr("Not verified: %1").arg(Describe(err)));
    }
    const auto result = ExtractParams<GpgVerifyResult>(data, 0);
    if (!err.Ok() && result.GetSignature().isEmpty()) {
      return Error(OpenPgpApiError::kGENERIC,
                   tr("Not verified: %1").arg(Describe(err)));
    }
    auto reply = Success();
    reply.signature = SignatureResult(ctx.channel, ctx.keys, err, result,
                                      ctx.call.sender_address);
    reply.decryption = OpenPgpApiDecryption::kNOT_ENCRYPTED;
    const auto content = ExtractParams<GFBuffer>(data, 1);
    if (!metadata_only && signature.Empty()) reply.output = content;
    reply.metadata = OpenPgpApiMetadata{
        {},
        QStringLiteral("text/plain"),
        0,
        static_cast<qint64>(signature.Empty() ? content.Size() : input.Size())};
    return reply;
  };

  if (ctx.call.detached_signature.has_value() &&
      !ctx.call.detached_signature->Empty()) {
    return verified(*ctx.call.detached_signature);
  }
  if (IsClearSigned(input)) return verified(GFBuffer());

  GFError err;
  DataObjectPtr data;
  {
    CallPassphrases asking(passphrases_, config_.now_ms, ctx.call, ctx.keys,
                           ctx.asked);
    asking.TryOtherKeys();
    const ScopedPassphraseSource source(asking.Source());
    std::tie(err, data) = opera.DecryptVerifySync(input);
    asking.Rejected(err.code);
  }

  const bool held = data != nullptr &&
                    data->Check<GpgDecryptResult, GpgVerifyResult, GFBuffer>();
  const bool decrypted = held && (err.Ok() || IsVerifyError(err.code));
  // Opened with another key: the one whose passphrase is not held is not
  // asked for.
  if (decrypted) ctx.asked.unlock_fpr.clear();
  if (!ctx.asked.unlock_fpr.isEmpty() || ctx.asked.caller_wrong) {
    return Error(OpenPgpApiError::kNO_OR_WRONG_PASSPHRASE, {});
  }
  if (!decrypted) {
    // Not encrypted at all: an inline signed message.
    if (!ctx.asked.unanswerable) {
      auto [v_err, v_data] = opera.VerifySync(input, GFBuffer());
      if (v_data->Check<GpgVerifyResult, GFBuffer>() &&
          !ExtractParams<GpgVerifyResult>(v_data, 0).GetSignature().isEmpty()) {
        return verified(GFBuffer());
      }
    }
    if (err.code == GFErrorCode::kNO_SECRET_KEY) {
      return Error(OpenPgpApiError::kGENERIC,
                   tr("None of your keys can decrypt this message."));
    }
    if (err.code == GFErrorCode::kBAD_PASSPHRASE) {
      return Error(OpenPgpApiError::kNO_OR_WRONG_PASSPHRASE,
                   tr("The passphrase was wrong."));
    }
    return Error(OpenPgpApiError::kGENERIC,
                 tr("Not decrypted: %1").arg(Describe(err)));
  }

  const auto decrypt_result = ExtractParams<GpgDecryptResult>(data, 0);
  const auto verify_result = ExtractParams<GpgVerifyResult>(data, 1);
  const auto plain = ExtractParams<GFBuffer>(data, 2);

  auto reply = Success();
  if (!metadata_only) reply.output = plain;
  reply.decryption = decrypt_result.MessageIntegrityProtected()
                         ? OpenPgpApiDecryption::kENCRYPTED
                         : OpenPgpApiDecryption::kINSECURE;
  reply.signature = SignatureResult(ctx.channel, ctx.keys, err, verify_result,
                                    ctx.call.sender_address);
  reply.metadata = OpenPgpApiMetadata{
      decrypt_result.Filename(), QStringLiteral("application/octet-stream"), 0,
      static_cast<qint64>(plain.Size())};
  return reply;
}

}  // namespace GpgFrontend::Mobile
