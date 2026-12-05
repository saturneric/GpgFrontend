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

#include <QList>
#include <QStringList>
#include <cstdint>
#include <functional>
#include <optional>

#include "core/model/GFBuffer.h"

/**
 * @file PlatformOpenPgpApi.h
 * @brief GpgFrontend as the OpenPGP provider of other applications: the
 * OpenPGP API of OpenKeychain, which mail applications bind to (on Android,
 * OpenPgpApiService.java). The platform reads each call and writes its
 * reply; what a call does is the application's (OpenPgpApiHooks).
 */

namespace GpgFrontend {

/// The action of a lookup of addresses in the keyring: what a mail
/// application's recipient field asks through the content provider of
/// OpenKeychain's ("<package>.provider.exported/autocrypt_status"). Never
/// shows anything: a caller not allowed gets an error.
inline constexpr const char* kOpenPgpApiAddressLookup =
    "com.bktus.gpgfrontend.action.ADDRESS_LOOKUP";

/// The API's result codes.
enum class OpenPgpApiResultCode : std::uint8_t {
  kERROR = 0,
  kSUCCESS = 1,
  kINTERACTION = 2,  ///< the person is asked first (OpenPgpApiInteraction)
};

/// The API's error ids (OpenPgpError).
enum class OpenPgpApiError : std::uint8_t {
  kGENERIC = 0,
  kINCOMPATIBLE_API_VERSIONS = 1,
  kNO_OR_WRONG_PASSPHRASE = 2,
  kNO_USER_IDS = 3,
  kOPPORTUNISTIC_MISSING_KEYS = 4,
};

/// What the person is asked before a call can be served; OpenPgpApiActivity
/// asks it. The reply's texts are {title, message, ok, cancel}.
enum class OpenPgpApiInteraction : std::uint8_t {
  kNONE = 0,
  kSTART = 1,            ///< open GpgFrontend (the platform's own)
  kALLOW = 2,            ///< let the calling application use GpgFrontend
  kCHOOSE_SIGN_KEY = 3,  ///< one of the choices, as the signing key
  kCHOOSE_KEYS = 4,      ///< any of the choices, as recipients
  kUNLOCK = 5,           ///< the passphrase of the key unlock_fpr
};

/// The API's signature results (OpenPgpSignatureResult).
enum class OpenPgpApiSignature : std::int8_t {
  kNO_SIGNATURE = -1,
  kINVALID_SIGNATURE = 0,
  kVALID_KEY_CONFIRMED = 1,
  kKEY_MISSING = 2,
  kVALID_KEY_UNCONFIRMED = 3,
  kINVALID_KEY_REVOKED = 4,
  kINVALID_KEY_EXPIRED = 5,
  kINVALID_KEY_INSECURE = 6,
};

/// Whether the signer's key names the sender (SenderStatusResult).
enum class OpenPgpApiSenderStatus : std::uint8_t {
  kUNKNOWN = 0,
  kUSER_ID_CONFIRMED = 1,
  kUSER_ID_UNCONFIRMED = 2,
  kUSER_ID_MISSING = 3,
};

/// The API's decryption results (OpenPgpDecryptionResult).
enum class OpenPgpApiDecryption : std::int8_t {
  kNOT_ENCRYPTED = -1,
  kINSECURE = 0,
  kENCRYPTED = 1,
};

/// One call: its action and the extras GpgFrontend reads.
struct OpenPgpApiCall {
  QString action;  ///< "org.openintents.openpgp.action.*"
  QString caller;  ///< the calling application's package
  QString caller_label;
  QString caller_cert;  ///< SHA-256 of its signing certificate, hex
  QStringList user_ids;
  QList<qint64> key_ids;
  std::optional<QList<qint64>> key_ids_selected;
  std::optional<qint64> sign_key_id;
  std::optional<qint64> preselect_key_id;
  QString user_id;
  std::optional<qint64> key_id;
  std::optional<bool> armor;
  QString original_filename;
  bool opportunistic = false;
  bool minimize = false;
  QString minimize_user_id;
  std::optional<GFBuffer> detached_signature;
  QString sender_address;
  std::optional<GFBuffer>
      passphrase;                 ///< given by the caller (EXTRA_PASSPHRASE)
  std::optional<GFBuffer> input;  ///< none: no input stream
  bool has_output = false;        ///< an output stream was given
};

/// A signature's result.
struct OpenPgpApiSignatureResult {
  OpenPgpApiSignature result = OpenPgpApiSignature::kNO_SIGNATURE;
  QString primary_user_id;
  qint64 key_id = 0;
  QStringList user_ids;
  QStringList confirmed_user_ids;
  OpenPgpApiSenderStatus sender_status = OpenPgpApiSenderStatus::kUNKNOWN;
  qint64 time_ms = 0;  ///< 0: unknown
};

/// What the literal data says of itself.
struct OpenPgpApiMetadata {
  QString filename;
  QString mime_type;
  qint64 modification_time_ms = 0;
  qint64 original_size = 0;
};

/// An address an address lookup found, or was asked about.
struct OpenPgpApiAddress {
  QString address;  ///< as asked; the user ID's address when searched
  QString user_id;  ///< the user ID with it; empty when there is no key
  int status = 0;   ///< 0: no key, 1: another's key, 2: one's own
};

/// The reply to a call.
struct OpenPgpApiReply {
  OpenPgpApiResultCode code = OpenPgpApiResultCode::kERROR;
  OpenPgpApiError error = OpenPgpApiError::kGENERIC;
  QString error_message;

  std::optional<GFBuffer> output;  ///< written to the output stream

  OpenPgpApiInteraction interaction = OpenPgpApiInteraction::kNONE;
  QStringList texts;  ///< {title, message, ok, cancel}
  QList<qint64> choice_ids;
  QStringList choice_labels;
  QList<bool> choice_checked;
  QString unlock_fpr;

  std::optional<qint64> sign_key_id;
  QString primary_user_id;     ///< with sign_key_id
  qint64 key_creation_ms = 0;  ///< with sign_key_id
  std::optional<QList<qint64>> key_ids;
  std::optional<GFBuffer> detached_signature;
  QString micalg;  ///< with detached_signature
  std::optional<OpenPgpApiSignatureResult> signature;
  std::optional<OpenPgpApiDecryption> decryption;
  std::optional<OpenPgpApiMetadata> metadata;
  std::optional<int> autocrypt_status;
  bool keys_confirmed = false;         ///< with autocrypt_status
  QList<OpenPgpApiAddress> addresses;  ///< an address lookup's
};

/// What serves the calls.
struct OpenPgpApiHooks {
  /// Serve @p call, on a thread of the platform's (a binder thread): never
  /// the interface thread, which it may wait for.
  std::function<OpenPgpApiReply(const OpenPgpApiCall&)> execute;
  /// The person allowed @p caller, signed with @p cert; on the interface
  /// thread.
  std::function<void(const QString& caller, const QString& cert,
                     const QString& label)>
      allow;
  /// Ask the person for the passphrase of the key @p fpr, for the next call
  /// of @p caller (its name, as the system shows it) with the action
  /// @p action (the call's, as OpenPgpApiCall::action); @p done(true) once
  /// it is held. On the interface thread; prompts show over the API's own
  /// activity.
  std::function<void(const QString& fpr, const QString& caller,
                     const QString& action, std::function<void(bool)> done)>
      unlock;
};

/// Whether this platform offers the API at all.
auto HasOpenPgpApi() -> bool;

/**
 * @brief Serve calls with @p hooks from now on; none stops serving, and a call
 * is then answered by opening GpgFrontend. On the interface thread.
 *
 * Stopping waits a while for the calls still being served, which hold the
 * hooks, to end.
 *
 * @return false when a call still runs after that wait: the hooks may still
 * be used, and what they refer to must not be destroyed
 */
auto ServeOpenPgpApi(std::optional<OpenPgpApiHooks> hooks) -> bool;

}  // namespace GpgFrontend
