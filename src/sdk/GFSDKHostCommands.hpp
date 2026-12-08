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

#include "GFSDKCommand.hpp"
#include "GFSDKHostApi.h"

/**
 * @file GFSDKHostCommands.hpp
 * @brief The commands the Host itself provides, as types.
 *
 * Ids, arguments and results only. Their titles are the Host's and are
 * written -- and translated -- beside the implementations, because the
 * Host's translation scan does not reach the SDK. The titles below are
 * placeholders for the descriptor and never shown.
 *
 * Semantic, not mechanical: "open a document", "encrypt this document" --
 * never "set this widget's text". Near-identical operations are one family
 * with a typed target, not one id per document type: `crypto.encrypt`
 * encrypts a text document and an e-mail alike, and the document's own type
 * decides how.
 */

namespace gf::cmd::host {

namespace detail {

/// No arguments beyond which document.
struct TargetArgs {
  DocumentRef target;  ///< id 0: the active document
  static constexpr auto Fields() {
    return std::make_tuple(F("target", &TargetArgs::target));
  }
};

struct DocumentResult {
  qint64 document_id = 0;
  static constexpr auto Fields() {
    return std::make_tuple(F("document_id", &DocumentResult::document_id));
  }
};

}  // namespace detail

// ------------------------------------------------------------------ documents

/// A new, empty document of @p type, in a tab of its own.
struct DocumentNew {
  static constexpr Meta kMeta{"org.gpgfrontend.document.new",
                              "New Document",
                              "",
                              "",
                              0,
                              kNeedsGuiThread};
  struct Args {
    QString type;   ///< "text", or a document type a module provides
    QString title;  ///< may be empty: the Host picks one
    static constexpr auto Fields() {
      return std::make_tuple(F("type", &Args::type), F("title", &Args::title));
    }
  };
  using Result = detail::DocumentResult;
};

/// A document with content, in a tab of its own.
///
/// From a module, @p path and @p saved are ignored: a module cannot bind a
/// tab to a file, so what it opens is always a new, unsaved document.
struct DocumentOpen {
  static constexpr Meta kMeta{"org.gpgfrontend.document.open",
                              "Open Document",
                              "",
                              "",
                              0,
                              kNeedsGuiThread};
  struct Args {
    QString type;
    QString title;
    QString path;           ///< where it came from, or empty
    Blob content;           ///< the document's bytes, never copied into CBOR
    bool saved = false;     ///< true: identical to @p path on disk
    bool modified = false;  ///< true: a draft nobody has saved yet
    static constexpr auto Fields() {
      return std::make_tuple(
          F("type", &Args::type), F("title", &Args::title),
          F("path", &Args::path), F("content", &Args::content),
          F("saved", &Args::saved), F("modified", &Args::modified));
    }
  };
  using Result = detail::DocumentResult;
};

struct DocumentSave {
  static constexpr Meta kMeta{"org.gpgfrontend.document.save",
                              "Save",
                              "",
                              "",
                              GF_HOST_CAP_EDITOR,
                              kNeedsGuiThread};
  using Args = detail::TargetArgs;
  using Result = Unit;
};

struct DocumentSaveAs {
  static constexpr Meta kMeta{"org.gpgfrontend.document.save_as",
                              "Save As",
                              "",
                              "",
                              GF_HOST_CAP_EDITOR,
                              kNeedsGuiThread};
  using Args = detail::TargetArgs;
  using Result = Unit;
};

struct DocumentClose {
  static constexpr Meta kMeta{"org.gpgfrontend.document.close",
                              "Close",
                              "",
                              "",
                              GF_HOST_CAP_EDITOR,
                              kNeedsGuiThread};
  using Args = detail::TargetArgs;
  using Result = Unit;
};

/// Brings an open document's tab to the front. Fails with GF_CMD_E_BAD_ARGS
/// when the document is no longer open, so a caller that remembers what it
/// opened can open it again instead.
struct DocumentFocus {
  static constexpr Meta kMeta{
      "org.gpgfrontend.document.focus", "Show Tab", "", "", 0, kNeedsGuiThread};
  using Args = detail::TargetArgs;
  using Result = Unit;
};

// ------------------------------------------------------------------ crypto
//
// One family over every document type. Each starts the Host's own operation
// -- key selection, passphrase, progress -- on the target document and
// returns once it has started; the result lands in the document.

#define GF_HOST_CRYPTO_COMMAND(Name, id, title)                        \
  struct Name {                                                        \
    static constexpr Meta kMeta{id, title,           "",               \
                                "", GF_HOST_CAP_GPG, kNeedsGuiThread}; \
    using Args = detail::TargetArgs;                                   \
    using Result = Unit;                                               \
  };

GF_HOST_CRYPTO_COMMAND(CryptoEncrypt, "org.gpgfrontend.crypto.encrypt",
                       "Encrypt")
GF_HOST_CRYPTO_COMMAND(CryptoDecrypt, "org.gpgfrontend.crypto.decrypt",
                       "Decrypt")
GF_HOST_CRYPTO_COMMAND(CryptoSign, "org.gpgfrontend.crypto.sign", "Sign")
GF_HOST_CRYPTO_COMMAND(CryptoVerify, "org.gpgfrontend.crypto.verify", "Verify")
GF_HOST_CRYPTO_COMMAND(CryptoEncryptSign, "org.gpgfrontend.crypto.encrypt_sign",
                       "Encrypt and Sign")
GF_HOST_CRYPTO_COMMAND(CryptoDecryptVerify,
                       "org.gpgfrontend.crypto.decrypt_verify",
                       "Decrypt and Verify")

#undef GF_HOST_CRYPTO_COMMAND

// ------------------------------------------------------------------ codecs
//
// A codec transforms bytes around the Host's own OpenPGP operation and does
// nothing else: no dialog, no network, no editor. The Host keeps key
// selection, the editor and the result display.
//
//  - kInputDecoder: before a text Decrypt, the Host offers the text to every
//    decoder in id order. The first to answer kHandled supplies the OpenPGP
//    message the Host then decrypts; kFailed ends the operation with its
//    error; when none claims the text, the Host decrypts it as it is. A
//    decoder that cannot be reached counts as not claiming it.
//  - kOutputEncoder: CryptoEncryptEncoded encrypts with the Host's own flow,
//    then has the named encoder turn the binary OpenPGP message into the text
//    that replaces the document.

enum class CodecOutcome : int {
  kNotHandled = 0,  ///< not mine; the Host carries on without me
  kHandled = 1,     ///< `output` is the result
  kFailed = 2,      ///< mine, but broken: `error` says why
};

/// What a codec is given: the bytes, never the document.
struct CodecArgs {
  Blob input;
  static constexpr auto Fields() {
    return std::make_tuple(F("input", &CodecArgs::input));
  }
};

/// What a codec answers. `cards` is optional info-board card JSON, in the
/// format of an operation's `result_cards`; the Host renders it.
struct CodecResult {
  CodecOutcome outcome = CodecOutcome::kNotHandled;
  std::optional<Blob> output;
  QString error;
  QString cards;
  static constexpr auto Fields() {
    return std::make_tuple(F("outcome", &CodecResult::outcome),
                           F("output", &CodecResult::output),
                           F("error", &CodecResult::error),
                           F("cards", &CodecResult::cards));
  }
};

/// Encrypt the document the Host's way -- the checked keys, or a passphrase
/// when none are checked and it is not signing -- as binary OpenPGP, then
/// replace the document with what the caller's own `encoder` (a
/// kOutputEncoder command) makes of it.
struct CryptoEncryptEncoded {
  static constexpr Meta kMeta{"org.gpgfrontend.crypto.encrypt_encoded",
                              "Encrypt and Encode",
                              "",
                              "",
                              GF_HOST_CAP_GPG | GF_HOST_CAP_EDITOR,
                              kNeedsGuiThread};
  struct Args {
    DocumentRef target;  ///< id 0: the active document
    QString encoder;     ///< a kOutputEncoder command in the caller's namespace
    bool sign = false;
    static constexpr auto Fields() {
      return std::make_tuple(F("target", &Args::target),
                             F("encoder", &Args::encoder),
                             F("sign", &Args::sign));
    }
  };
  using Result = Unit;
};

// ------------------------------------------------------------------ keys

/// Import keys from bytes, with the Host's own import dialog and report.
struct KeysImport {
  static constexpr Meta kMeta{"org.gpgfrontend.keys.import",
                              "Import Keys",
                              "",
                              "",
                              GF_HOST_CAP_GPG,
                              kNeedsGuiThread};
  struct Args {
    Blob data;  ///< may hold secret keys, so never inside the CBOR
    static constexpr auto Fields() {
      return std::make_tuple(F("data", &Args::data));
    }
  };
  using Result = Unit;
};

/// The keys checked in the main window's Key ToolBox, on the page it shows.
///
/// What the user ticked there, read when they act on it -- a module asks at
/// the moment of Save, so the answer is the user's choice right then.
struct KeysChecked {
  static constexpr Meta kMeta{"org.gpgfrontend.keys.checked",
                              "Checked Keys",
                              "",
                              "",
                              GF_HOST_CAP_GPG,
                              kNeedsGuiThread};
  using Args = Unit;
  struct Result {
    qint64 channel = -1;  ///< the key database the Key ToolBox shows
    QList<KeyRef> keys;
    static constexpr auto Fields() {
      return std::make_tuple(F("channel", &Result::channel),
                             F("keys", &Result::keys));
    }
  };
};

/// Check exactly these keys in the Key ToolBox, by primary fingerprint.
///
/// Only while it shows key database @p channel: a list of another database's
/// keys means nothing there, so then nothing changes and `applied` is false.
struct KeysSetChecked {
  static constexpr Meta kMeta{"org.gpgfrontend.keys.set_checked",
                              "Check Keys",
                              "",
                              "",
                              GF_HOST_CAP_GPG,
                              kNeedsGuiThread};
  struct Args {
    qint64 channel = -1;  ///< -1: whatever the Key ToolBox shows
    QStringList fingerprints;
    static constexpr auto Fields() {
      return std::make_tuple(F("channel", &Args::channel),
                             F("fingerprints", &Args::fingerprints));
    }
  };
  struct Result {
    bool applied = false;
    qint64 checked = 0;  ///< how many of the fingerprints were on the page
    static constexpr auto Fields() {
      return std::make_tuple(F("applied", &Result::applied),
                             F("checked", &Result::checked));
    }
  };
};

/// Let the user choose keys in the Host's own key picker.
///
/// The encryption picker, or the signing picker (secret keys that can sign)
/// when @p sign is true. Answered when the user closes it, so a module never
/// has to build a key list of its own.
struct KeysPick {
  static constexpr Meta kMeta{"org.gpgfrontend.keys.pick",
                              "Select Keys",
                              "",
                              "",
                              GF_HOST_CAP_GPG,
                              kNeedsGuiThread};
  struct Args {
    qint64 channel = -1;  ///< -1: whatever the Key ToolBox shows
    bool sign = false;    ///< true: the signing picker
    QStringList offer;    ///< only these keys; empty: every key that fits
    QStringList checked;  ///< ticked when the picker opens
    static constexpr auto Fields() {
      return std::make_tuple(F("channel", &Args::channel),
                             F("sign", &Args::sign), F("offer", &Args::offer),
                             F("checked", &Args::checked));
    }
  };
  /// A key ticked together with one of its own subkeys means that subkey;
  /// a group stands for its members.
  struct Result {
    bool picked = false;       ///< false: the user cancelled
    QStringList fingerprints;  ///< the primary keys, as KeysSetChecked takes
    /// Per entry of fingerprints, what to hand an operation: that key's
    /// fingerprint, or the chosen subkey's followed by `!`, which pins it.
    QStringList use;
    static constexpr auto Fields() {
      return std::make_tuple(F("picked", &Result::picked),
                             F("fingerprints", &Result::fingerprints),
                             F("use", &Result::use));
    }
  };
};

struct KeysOpenManager {
  static constexpr Meta kMeta{"org.gpgfrontend.keys.open_manager",
                              "Key Management",
                              "",
                              "",
                              0,
                              kNeedsGuiThread};
  using Args = Unit;
  using Result = Unit;
};

/// Show the Host's details dialog for one key.
///
/// @p key may name a primary key or one of its subkeys, by fingerprint or key
/// id -- a signature names its signing subkey -- and the certificate owning it
/// is shown. A key this database does not hold is refused, so a module can
/// offer the link only for keys it has seen resolve.
struct KeysShowDetails {
  static constexpr Meta kMeta{"org.gpgfrontend.keys.show_details",
                              "Key Details",
                              "",
                              "",
                              GF_HOST_CAP_GPG,
                              kNeedsGuiThread};
  struct Args {
    qint64 channel = -1;  ///< -1: whatever the Key ToolBox shows
    QString key;
    static constexpr auto Fields() {
      return std::make_tuple(F("channel", &Args::channel),
                             F("key", &Args::key));
    }
  };
  using Result = Unit;
};

// ------------------------------------------------------------------ views

/// Open one of the caller's own mounted views -- a dialog, say. A module may
/// open only what it mounted.
struct ViewOpen {
  static constexpr Meta kMeta{
      "org.gpgfrontend.view.open", "Open", "", "", 0, kNeedsGuiThread};
  struct Args {
    ViewRef view;
    static constexpr auto Fields() {
      return std::make_tuple(F("view", &Args::view));
    }
  };
  using Result = Unit;
};

// ------------------------------------------------------------------ app

struct AppOpenSettings {
  static constexpr Meta kMeta{"org.gpgfrontend.app.open_settings",
                              "Settings",
                              "",
                              "",
                              0,
                              kNeedsGuiThread};
  using Args = Unit;
  using Result = Unit;
};

/// A message to the user, from the Host's window, in the Host's style.
/// Replaces message boxes a module used to parent to a Host window.
struct AppMessage {
  static constexpr Meta kMeta{
      "org.gpgfrontend.app.message", "Message", "", "", 0, kNeedsGuiThread};
  enum class Severity : int { kInfo = 0, kWarning = 1, kError = 2 };
  struct Args {
    Severity severity = Severity::kInfo;
    QString title;
    QString text;
    static constexpr auto Fields() {
      return std::make_tuple(F("severity", &Args::severity),
                             F("title", &Args::title), F("text", &Args::text));
    }
  };
  using Result = Unit;
};

}  // namespace gf::cmd::host
