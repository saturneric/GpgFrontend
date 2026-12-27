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

#include "RustEngineCallback.h"

#include <algorithm>
#include <cstring>
#include <mutex>
#include <unordered_map>

#include "core/function/GFKeyDatabase.h"
#include "core/function/openpgp/PassphraseService.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/GpgUtils.h"

namespace GpgFrontend {

namespace {
std::mutex g_fetcher_mutex;
std::unordered_map<int, PasswordFetcher> g_channel_fetchers;

/// Set by ScopedSymmetricPassphrase for the calling thread.
thread_local const GFBuffer* t_symmetric_passphrase = nullptr;

/// Set by ScopedPassphraseSource for the calling thread.
thread_local const PassphraseSource* t_passphrase_source = nullptr;

/**
 * @brief Copy a password into secure memory for the engine.
 *
 * Length-delimited buffer: Rust reads exactly Size() bytes and frees it via
 * gfc_secure_free_buffer(ptr, len); no NUL terminator is needed or implied.
 */
auto HandOutPassword(const GFBuffer& password, uint8_t** out_pwd,
                     Rust::GfrPasswordFetchStatus* out_status) -> int {
  auto* c_pwd = reinterpret_cast<uint8_t*>(SMASecMalloc(password.Size()));
  if (c_pwd == nullptr) {
    *out_pwd = nullptr;
    return 0;  // out_status stays Failed
  }
  std::memcpy(c_pwd, password.Data(), password.Size());
  *out_pwd = c_pwd;
  if (out_status != nullptr) {
    *out_status = Rust::GfrPasswordFetchStatus::Provided;
  }
  return static_cast<int>(password.Size());
}
}  // namespace

ScopedSymmetricPassphrase::ScopedSymmetricPassphrase(const GFBuffer& passphrase)
    : previous_(t_symmetric_passphrase) {
  t_symmetric_passphrase = &passphrase;
}

ScopedSymmetricPassphrase::~ScopedSymmetricPassphrase() {
  t_symmetric_passphrase = previous_;
}

ScopedPassphraseSource::ScopedPassphraseSource(PassphraseSource source)
    : source_(std::move(source)), previous_(t_passphrase_source) {
  t_passphrase_source = &source_;
}

ScopedPassphraseSource::~ScopedPassphraseSource() {
  t_passphrase_source = previous_;
}

void SetChannelPasswordFetcher(int channel, PasswordFetcher fetcher) {
  std::lock_guard<std::mutex> lock(g_fetcher_mutex);
  if (fetcher) {
    g_channel_fetchers[channel] = std::move(fetcher);
  } else {
    g_channel_fetchers.erase(channel);
  }
}

void ClearRpgpPasswordCache() { Rust::gfr_clear_password_cache(); }

auto RpgpPasswordCacheScope(const QString& db_path) -> QByteArray {
  // The same name the channel was given when it opened the database.
  const auto resource = ResolveKeyDatabaseResourceId(u"rpgp"_s, db_path);
  if (resource.IsEmpty()) return {};
  return QString("%1:%2").arg(resource.backend, resource.location).toUtf8();
}

void ForgetRpgpPasswordCacheScope(const QByteArray& scope) {
  if (scope.isEmpty()) return;
  Rust::gfr_clear_password_cache_scope(scope.constData());
}

namespace {
auto PublicKeyBlockFor(const char* fpr, void* user_data) -> char* {
  if ((fpr == nullptr) || (user_data == nullptr)) return nullptr;

  auto* key_db = static_cast<GFKeyDatabase*>(user_data);
  QString fingerprint = QString::fromUtf8(fpr);

  LOG_D() << "Rust FFI requested public key for issuer: " << fingerprint;

  auto key_block = key_db->GetKeyBlocks(fingerprint);
  if (key_block && !key_block->public_key.Empty()) {
    // Secure memory the engine owns from here: it wipes and frees the string
    // through gfc_secure_free_cstr. Public, but from the same tier as the
    // secret blocks, so that one free fits every string handed over.
    char* c_str = reinterpret_cast<char*>(SMASecMalloc(
        key_block->public_key.Size() + 1));  // +1 for null terminator
    if (c_str == nullptr) return nullptr;
    std::memcpy(c_str, key_block->public_key.Data(),
                key_block->public_key.Size());
    c_str[key_block->public_key.Size()] = '\0';
    return c_str;
  }
  return nullptr;
}

/// Every secret key that may decrypt, as one armored block, for a message to
/// a hidden recipient: such a message names no key, and the engine tries
/// each key it is given, as gpg tries every secret key. Expired and revoked
/// keys count, as they still open what was encrypted to them. A key with no
/// encryption key of its own is left out, so it is never asked a passphrase.
auto AllDecryptionSecretKeys(GFKeyDatabase& key_db) -> char* {
  std::vector<GFBuffer> blocks;
  for (const auto& meta : key_db.GetMetadataList()) {
    if (!meta.has_secret) continue;
    const bool decrypts =
        std::any_of(meta.subkeys.begin(), meta.subkeys.end(),
                    [](const GFSubKeyMetadata& sub) {
                      return sub.has_secret && sub.can_encrypt;
                    });
    if (!decrypts) continue;
    auto key_block = key_db.GetKeyBlocks(meta.fpr);
    if (!key_block || key_block->secret_key.Empty()) continue;
    GFBuffer terminated(key_block->secret_key);
    terminated.Append("\0", 1);
    blocks.push_back(std::move(terminated));
  }
  if (blocks.empty()) return nullptr;

  std::vector<const char*> ptrs;
  ptrs.reserve(blocks.size());
  for (auto& block : blocks) ptrs.push_back(block.Data());

  uint8_t* out_data = nullptr;
  size_t out_len = 0;
  if (Rust::gfr_export_merged_keys_as(ptrs.data(), ptrs.size(), true, true,
                                      false, &out_data,
                                      &out_len) != Rust::GfrStatus::Success) {
    return nullptr;
  }
  auto* c_str = reinterpret_cast<char*>(SMASecMalloc(out_len + 1));
  if (c_str != nullptr) {
    std::memcpy(c_str, out_data, out_len);
    c_str[out_len] = '\0';
  }
  Rust::gfr_crypto_free_buffer(out_data, out_len);
  return c_str;
}

auto SecretKeyBlockFor(const char* fpr, void* user_data) -> char* {
  if ((fpr == nullptr) || (user_data == nullptr)) return nullptr;

  auto* key_db = static_cast<GFKeyDatabase*>(user_data);
  QString fingerprint = QString::fromUtf8(fpr);

  LOG_D() << "Rust FFI requested secret key for issuer: " << fingerprint;

  // The wildcard key ID a hidden recipient is listed by.
  if (fingerprint == QString(16, QChar('0'))) {
    return AllDecryptionSecretKeys(*key_db);
  }

  auto key_block = key_db->GetKeyBlocks(fingerprint);
  if (key_block && !key_block->secret_key.Empty()) {
    // Secure memory the engine owns from here: it wipes and frees the string
    // through gfc_secure_free_cstr.
    char* c_str = reinterpret_cast<char*>(SMASecMalloc(
        key_block->secret_key.Size() + 1));  // +1 for null terminator
    if (c_str == nullptr) return nullptr;
    std::memcpy(c_str, key_block->secret_key.Data(),
                key_block->secret_key.Size());
    c_str[key_block->secret_key.Size()] = '\0';
    return c_str;
  }
  return nullptr;
}

auto PasswordFor(int channel, Rust::GfrPassphraseState state, uint8_t** out_pwd,
                 Rust::GfrPasswordFetchStatus* out_status, void* /*user_data*/)
    -> int {
  // Default to a non-cancellation failure; success and cancellation upgrade it.
  if (out_status != nullptr) {
    *out_status = Rust::GfrPasswordFetchStatus::Failed;
  }

  PassphraseState pp_state{
      .info = state.info != nullptr ? QString::fromUtf8(state.info) : QString(),
      .fpr = QString::fromUtf8(state.fpr).toUpper(),
      .retry = state.retry,
      .ask_for_new = state.ask_for_new,
      .should_confirm = state.should_confirm,
      .card_serial = QString::fromUtf8(state.card_serial),
      .card_code = static_cast<CardCode>(state.card_code),
      .card_tries_left = state.card_tries_left,
      .card_pin_each_signature = state.card_pin_each_signature,
  };
  // Whatever answers for the user knows passphrases. Sent to a card as its
  // PIN, a passphrase costs one of the card's few tries.
  const bool card_pin = !pp_state.card_serial.isEmpty();

  // A passphrase given up front for this symmetric encryption or decryption
  // answers its request for a new password, and nothing else.
  if (!card_pin && t_symmetric_passphrase != nullptr &&
      !t_symmetric_passphrase->Empty() && pp_state.fpr.isEmpty() &&
      pp_state.ask_for_new) {
    return HandOutPassword(*t_symmetric_passphrase, out_pwd, out_status);
  }

  // Nobody to prompt on this thread: the source answers, or the request
  // fails, as declined (nothing) or as having none for this key (an empty
  // one), which lets a decryption go on to another of its keys.
  if (t_passphrase_source != nullptr) {
    auto given = card_pin ? std::make_optional(GFBuffer())
                          : (*t_passphrase_source)(pp_state);
    if (given.has_value() && !given->Empty()) {
      return HandOutPassword(*given, out_pwd, out_status);
    }
    *out_pwd = nullptr;
    if (out_status != nullptr) {
      *out_status = given.has_value() ? Rust::GfrPasswordFetchStatus::Failed
                                      : Rust::GfrPasswordFetchStatus::Cancelled;
    }
    return 0;
  }

  // A programmatic fetcher (e.g. a cached or test-supplied passphrase) takes
  // precedence over prompting the user. A non-empty result is always a provided
  // passphrase; an empty one falls through to the interactive prompt below.
  GFBuffer result_pwd;
  if (!card_pin) {
    // Copy the fetcher out under the lock, then release the lock BEFORE invoking
    // it. The lock only protects the map; holding it across an arbitrary
    // user-supplied callback would risk a self-deadlock (if the callback
    // re-enters SetChannelPasswordFetcher) and needlessly serialize password
    // fetches across all channels behind one slow callback.
    PasswordFetcher fetcher;
    {
      std::lock_guard<std::mutex> lock(g_fetcher_mutex);
      auto it = g_channel_fetchers.find(channel);
      if (it != g_channel_fetchers.end() && it->second) {
        fetcher = it->second;
      }
    }
    if (fetcher) {
      result_pwd = fetcher(pp_state);
    }
  }

  if (!result_pwd.Empty()) {
    return HandOutPassword(result_pwd, out_pwd, out_status);
  }

  PassphraseRequestStatus request_status = PassphraseRequestStatus::kFailed;
  result_pwd = PassphraseService::GetInstance(channel).RequestPassphrase(
      pp_state, &request_status);

  if (result_pwd.Empty()) {
    *out_pwd = nullptr;
    // The other files of the batch need the same card, as when the user gives
    // up on inserting it: without this, each of them asks for the PIN again.
    if (card_pin && request_status == PassphraseRequestStatus::kCancelled) {
      RequestCancelGpgBatch(channel);
    }
    // Map a deliberate user cancellation to a distinct status so the engine
    // surfaces GPG_ERR_CANCELED rather than a generic fetch failure; a timeout
    // or any other empty result keeps the Failed default. An empty new
    // passphrase the user submitted is one: the engine leaves a key whose
    // passphrase is changed to it unprotected, as GnuPG does.
    if (out_status != nullptr &&
        request_status == PassphraseRequestStatus::kCancelled) {
      *out_status = Rust::GfrPasswordFetchStatus::Cancelled;
    } else if (out_status != nullptr && pp_state.ask_for_new &&
               request_status == PassphraseRequestStatus::kProvided) {
      *out_status = Rust::GfrPasswordFetchStatus::Empty;
    }
    return 0;
  }

  return HandOutPassword(result_pwd, out_pwd, out_status);
}
}  // namespace

/// The engine calls these through a C ABI: an exception thrown in a key
/// database, a passphrase source or an allocation must not unwind into it, so
/// each ends as "nothing to give" instead.
auto FetchPublicKeyCallback(const char* fpr, void* user_data) noexcept
    -> char* {
  try {
    return PublicKeyBlockFor(fpr, user_data);
  } catch (...) {
    LOG_E() << "fetching a public key for the rPGP engine threw";
    return nullptr;
  }
}

auto FetchSecretKeyCallback(const char* fpr, void* user_data) noexcept
    -> char* {
  try {
    return SecretKeyBlockFor(fpr, user_data);
  } catch (...) {
    LOG_E() << "fetching a secret key for the rPGP engine threw";
    return nullptr;
  }
}

auto FetchPasswordCallback(int channel, Rust::GfrPassphraseState state,
                           uint8_t** out_pwd,
                           Rust::GfrPasswordFetchStatus* out_status,
                           void* user_data) noexcept -> int {
  try {
    return PasswordFor(channel, state, out_pwd, out_status, user_data);
  } catch (...) {
    LOG_E() << "fetching a passphrase for the rPGP engine threw";
    if (out_pwd != nullptr) *out_pwd = nullptr;
    if (out_status != nullptr) {
      *out_status = Rust::GfrPasswordFetchStatus::Failed;
    }
    return 0;
  }
}

}  // namespace GpgFrontend
