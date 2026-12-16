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

#include <QSet>

#include "private/GFSDKGpgInternal.h"

// std::memset
#include <cstring>

// std::any_cast
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <any>

#include "core/function/gpg/GpgErrorCodes.h"
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgErrorMap.h"
#endif
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/model/DataObject.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgSubKey.h"
#include "core/model/GpgUID.h"
#include "core/model/GpgVerifyResult.h"
#include "core/typedef/GpgTypedef.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/RustUtils.h"
#include "shell/present/InfoBoardCardConverter.h"
#include "shell/present/InfoBoardReport.h"
#include "shell/result_analyse/GpgDecryptResultAnalyse.h"
#include "shell/result_analyse/GpgEncryptResultAnalyse.h"
#include "shell/result_analyse/GpgOperaOutcome.h"
#include "shell/result_analyse/GpgSignResultAnalyse.h"
#include "shell/result_analyse/GpgVerifyResultAnalyse.h"
#include "shell/rules/RecipientRules.h"
#include "ui/UIModuleManager.h"
#include "ui/function/ImportKey.h"

//
#include "GFHostImpl.h"
#include "private/GFHostContext.h"
#include "private/GFSDKPrivate.h"
#include "shell/present/KeyStatus.h"

// GFGpgKeyBriefRow::usability is a GpgKeyStatus passed through as a number.
static_assert(GF_KEY_USABLE ==
              static_cast<int>(GpgFrontend::GpgKeyStatus::kOk));
static_assert(GF_KEY_EXPIRING_SOON ==
              static_cast<int>(GpgFrontend::GpgKeyStatus::kExpiringSoon));
static_assert(GF_KEY_EXPIRED ==
              static_cast<int>(GpgFrontend::GpgKeyStatus::kExpired));
static_assert(GF_KEY_REVOKED ==
              static_cast<int>(GpgFrontend::GpgKeyStatus::kRevoked));
static_assert(GF_KEY_DISABLED ==
              static_cast<int>(GpgFrontend::GpgKeyStatus::kDisabled));

namespace {

// Convert an analysed result into the Info Board card JSON modules forward to
// the UI, reusing the same builder the native (non-module) operations use so
// emailed results render identically: the Outcome card with the result's
// errors and input hash, then its domain cards.
void EmitResultCards(const GpgFrontend::GpgOpResultInfo& info,
                     const char** cards) {
  if (cards == nullptr) return;
  const auto label = info.operation;
  const GpgFrontend::InfoBoardSource source{
      GpgFrontend::InfoBoardSource::kOPERATION, u"op:"_s + label, label, label};
  const auto card_list = GpgFrontend::BuildOpInfoCards(info, source);
  *cards = SdkStrDup(
      QString::fromUtf8(GpgFrontend::encode_info_board_cards(card_list)));
}

}  // namespace

namespace gf_host {

auto GFGpgPublicKey(int channel, const char* key_id, int ascii) -> GFBufferRef {
  // A handle from another run of the context, or one never issued, names no
  // database. Refused here rather than handed to GetInstance(), which would
  // build a placeholder context for it. Held for the whole call, so the
  // database cannot be reclaimed while the call is still using it.
  const auto lease = GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
  if (!lease) return nullptr;
  auto key = GpgFrontend::GpgKeyRepository::GetInstance(channel).GetKeyPtr(
      GFStrView(key_id));
  if (key == nullptr) return nullptr;

  auto [err, buffer] =
      GpgFrontend::KeyImportExportOperation::GetInstance(channel).ExportKey(
          key, false, ascii != 0, true);

  if (!err.Ok()) return nullptr;

  // Octets, not text: a binary export is not UTF-8, and a round trip through
  // QString would replace every invalid sequence.
  return GFBufferNewFromBytes(buffer.Data(), buffer.Size());
}

auto GFGpgKeyPrimaryUidParts(int channel, const char* key_id)
    -> std::optional<std::array<QString, 3>> {
  const auto lease = GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
  if (!lease) return std::nullopt;
  auto key = GpgFrontend::GpgKeyRepository::GetInstance(channel).GetKey(
      GFStrView(key_id));

  if (!key.IsGood()) return std::nullopt;

  auto uids = key.UIDs();
  if (uids.empty()) return std::nullopt;
  const auto& primary_uid = uids.front();
  return std::array<QString, 3>{primary_uid.GetName(), primary_uid.GetEmail(),
                                primary_uid.GetComment()};
}

auto GFGpgImportKeys(int channel, const GpgFrontend::GFBuffer& data) -> int {
  const auto lease = GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
  if (!lease) return -1;
  // The Host parents its own import dialog; nothing from a module is ever
  // taken for a widget.
  GpgFrontend::UI::ImportKeys(nullptr, channel, data);
  return 0;
}

auto GFGpgImportKeysMatching(int channel, const GpgFrontend::GFBuffer& data,
                             const QStringList& wanted, int* dropped) -> int {
  const auto lease = GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
  if (!lease) return -1;
  const auto kept =
      GpgFrontend::FilterRequestedPublicKeys(data, wanted, dropped);
  if (kept.Empty()) return -2;
  GpgFrontend::UI::ImportKeys(nullptr, channel, kept);
  return 0;
}

auto GFGpgCurrentGpgContextChannel() -> int {
  // Read on the GUI thread, where the main window lives.
  return GpgFrontend::UI::CurrentGpgContextChannel();
}

auto GFGpgExportKey(int channel, const char* key_id, int ascii,
                    GFBufferRef* out) -> int {
  if (out == nullptr) return -1;
  *out = nullptr;
  const auto lease = GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
  if (!lease) return -1;

  auto key = GpgFrontend::GpgKeyRepository::GetInstance(channel).GetKeyPtr(
      GFStrView(key_id));
  if (key == nullptr) return -1;

  auto [err, buffer] =
      GpgFrontend::KeyImportExportOperation::GetInstance(channel).ExportKey(
          key, false, ascii != 0, false);
  if (!err.Ok()) return -1;

  // Octets, not text; see GFGpgPublicKey.
  *out = GFBufferNewFromBytes(buffer.Data(), buffer.Size());
  return *out == nullptr ? -1 : 0;
}

namespace {

// Serialize the structured result so a module can reason about individual
// signatures and recipients. Cards and the report are for display; this is
// for decisions, and re-parsing prose to recover a fingerprint is not a
// decision path worth having.
auto SignerToJson(const GpgFrontend::GpgSignerInfo& signer) -> QJsonObject {
  return QJsonObject{
      {"uid", signer.uid},
      {"fingerprint", signer.fingerprint},
      {"keyId", signer.keyId},
      {"pubkeyAlgo", signer.pubkeyAlgo},
      {"hashAlgo", signer.hashAlgo},
      {"signTime", signer.signTime.isValid()
                       ? signer.signTime.toUTC().toString(Qt::ISODate)
                       : QString()}};
}

auto OpInfoToJson(const GpgFrontend::GpgOpResultInfo& info) -> QByteArray {
  QJsonArray stage_errors;
  for (const auto& e : info.stageErrors) {
    QJsonArray details;
    for (const auto& d : e.engineDetails) details.append(d.second);
    stage_errors.append(QJsonObject{
        {"scope", GpgFrontend::GpgOperationName(e.scope)},
        {"origin", e.FromEngine() ? "engine" : "application"},
        // GnuPG's number, as modules have always been given.
        {"code", static_cast<qint64>(GpgFrontend::GnuPGErrorValueOf(e.error) &
                                     GpgFrontend::kGnuPGCodeMask)},
        {"codeText", e.codeText},
        {"engineDetails", details}});
  }

  QJsonObject root{
      {"status", info.status},
      {"operation", info.operation},
      {"opId", static_cast<int>(info.op)},
      {"stageErrors", stage_errors},
      {"engine", info.engine},
      {"description", info.description},
      {"inputHash", info.inputHash},
      {"details", QJsonArray::fromStringList(info.details)},
  };

  if (!info.signatures.isEmpty()) {
    QJsonArray sigs;
    for (const auto& sig : info.signatures) {
      auto obj = SignerToJson(sig.signer);
      obj.insert("validity", static_cast<int>(sig.validity));
      obj.insert("warnings", QJsonArray::fromStringList(sig.warnings));
      sigs.append(obj);
    }
    root.insert("signatures", sigs);
  }

  if (!info.newSignatures.isEmpty()) {
    QJsonArray sigs;
    for (const auto& sig : info.newSignatures) {
      auto obj = SignerToJson(sig.signer);
      obj.insert("sigMode", sig.sigMode);
      sigs.append(obj);
    }
    root.insert("newSignatures", sigs);
  }

  if (!info.invalidSigners.isEmpty()) {
    QJsonArray invalid;
    for (const auto& pair : info.invalidSigners) {
      invalid.append(
          QJsonObject{{"fingerprint", pair.first}, {"error", pair.second}});
    }
    root.insert("invalidSigners", invalid);
  }

  if (!info.recipients.isEmpty()) {
    QJsonArray recipients;
    for (const auto& reci : info.recipients) {
      recipients.append(
          QJsonObject{{"uid", reci.uid},
                      {"fingerprint", reci.fingerprint},
                      {"keyId", reci.keyId},
                      {"pubkeyAlgo", reci.pubkeyAlgo},
                      {"keyFound", reci.keyFound},
                      {"algoIsPrimaryKey", reci.algoIsPrimaryKey}});
    }
    root.insert("recipients", recipients);
  }

  if (!info.filename.isEmpty()) root.insert("filename", info.filename);
  if (!info.symmetricAlgo.isEmpty()) {
    root.insert("symmetricAlgo", info.symmetricAlgo);
  }
  root.insert("mimeEncoded", info.mimeEncoded);
  root.insert("messageIntegrityProtected", info.messageIntegrityProtected);

  return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

void EmitResultInfo(const GpgFrontend::GpgOpResultInfo& info,
                    const char** info_json) {
  if (info_json == nullptr) return;
  *info_json = SdkStrDup(QString::fromUtf8(OpInfoToJson(info)));
}

/// The error a module hands back, the GnuPG value it was given, read as the
/// engine on @p channel reported it.
auto ModuleErrorOf(int channel, uint32_t err) -> GpgFrontend::GFError {
#if GF_ENGINE_GNUPG
  auto error = GpgFrontend::FromGpgError(err);
  if (error.origin == GpgFrontend::GFErrorOrigin::kGNUPG &&
      GpgFrontend::OpenPGPContext::GetInstance(channel).Engine() ==
          GpgFrontend::OpenPGPEngine::kRPGP) {
    error = GpgFrontend::EngineErrorOf(channel, error.code);
  }
  return error;
#else
  const auto code =
      GpgFrontend::GFErrorCodeOfGnuPG(err & GpgFrontend::kGnuPGCodeMask);
  if (code == GpgFrontend::GFErrorCode::kOK) return {};
  // GpgFrontend's own stop, as FromGpgError() reads it.
  if (code == GpgFrontend::GFErrorCode::kABORTED) {
    return GpgFrontend::GFError::Application(code);
  }
  return GpgFrontend::EngineErrorOf(channel, code);
#endif
}

// Engine-neutral analysis. Either engine's result is a Gpg*Result model, which
// the SDK keeps in the result handle. Recover that model and run the analyser
// the application uses, so both engines produce identical reports and status
// codes. The report, the cards and the structured form come from one call
// because the capsule is consumed on first use. Returns -1 when the capsule is
// missing or holds an unexpected type.
template <typename ResultT, typename AnalyseT>
auto AnalyseResultInfoByCapsule(int channel, uint32_t err,
                                const char* capsule_id, const char** analyse,
                                const char** cards, const char** info_json)
    -> int {
  // Taken first, before any refusal: the capsule is consumed on first use,
  // and one left behind by a refusal below would only sit in the index until
  // evicted.
  auto capsule = TakeResultModel(capsule_id);
  if (analyse == nullptr) return -1;

  const auto lease = GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
  if (!lease) return -1;

  auto* result = std::any_cast<ResultT>(&capsule);
  if (result == nullptr) return -1;

  AnalyseT ra(channel, ModuleErrorOf(channel, err), *result);
  ra.Analyse();
  *analyse = SdkStrDup(ra.GetResultReport());
  EmitResultCards(ra.GetOpInfo(), cards);
  EmitResultInfo(ra.GetOpInfo(), info_json);
  return ra.GetStatus();
}

// A document view's own operation, as BuildSimpleGpgOperasHelper sees the
// application's: stopped before analysis (cancelled, say), or analysed.
// Nothing for a channel that is not live: asking its context anything would
// build a placeholder for it.
template <typename ResultT, typename AnalyseT>
auto DocumentOpInfo(int channel, uint32_t err, std::any capsule,
                    const QString& reason)
    -> std::optional<GpgFrontend::GpgOpResultInfo> {
  const auto lease = GpgFrontend::TryAcquireEngineLease(channel, nullptr, true);
  if (!lease) return std::nullopt;
  const auto error = ModuleErrorOf(channel, err);
  auto* result = std::any_cast<ResultT>(&capsule);
  if (result != nullptr && !GpgFrontend::IsStoppedBeforeAnalysis(error)) {
    AnalyseT ra(channel, error, *result);
    ra.Analyse();
    return ra.GetOpInfo();
  }
  QList<QPair<GpgFrontend::GpgOperation, QString>> details;
  if (result != nullptr && !result->ErrorDetail().isEmpty()) {
    details.append({AnalyseT::kOperation, result->ErrorDetail()});
  }
  if (!reason.isEmpty()) details.append({AnalyseT::kOperation, reason});
  return GpgFrontend::MakeAbortedOpInfo(
      AnalyseT::kOperation, error, GpgFrontend::DescribeOpenPGPEngine(channel),
      details);
}

}  // namespace

auto AnalyseDocumentResult(int channel, int operation, uint32_t err,
                           const char* capsule_id, const QString& module,
                           const QString& reason)
    -> std::optional<GpgFrontend::GpgOpResultInfo> {
  // Taken whatever happens next: the capsule is consumed on first use.
  auto capsule = TakeResultModelFor(capsule_id, module);
  switch (operation) {
    case GF_GPG_ANALYSE_ENCRYPT:
      return DocumentOpInfo<GpgFrontend::GpgEncryptResult,
                            GpgFrontend::GpgEncryptResultAnalyse>(
          channel, err, std::move(capsule), reason);
    case GF_GPG_ANALYSE_DECRYPT:
      return DocumentOpInfo<GpgFrontend::GpgDecryptResult,
                            GpgFrontend::GpgDecryptResultAnalyse>(
          channel, err, std::move(capsule), reason);
    case GF_GPG_ANALYSE_SIGN:
      return DocumentOpInfo<GpgFrontend::GpgSignResult,
                            GpgFrontend::GpgSignResultAnalyse>(
          channel, err, std::move(capsule), reason);
    case GF_GPG_ANALYSE_VERIFY:
      return DocumentOpInfo<GpgFrontend::GpgVerifyResult,
                            GpgFrontend::GpgVerifyResultAnalyse>(
          channel, err, std::move(capsule), reason);
    default:
      return std::nullopt;
  }
}

auto GFAnalyseVerifyResultInfoByCapsule(int channel, uint32_t err,
                                        const char* capsule_id,
                                        const char** analyse,
                                        const char** cards,
                                        const char** info_json) -> int {
  return AnalyseResultInfoByCapsule<GpgFrontend::GpgVerifyResult,
                                    GpgFrontend::GpgVerifyResultAnalyse>(
      channel, err, capsule_id, analyse, cards, info_json);
}

auto GFAnalyseSignResultInfoByCapsule(int channel, uint32_t err,
                                      const char* capsule_id,
                                      const char** analyse, const char** cards,
                                      const char** info_json) -> int {
  return AnalyseResultInfoByCapsule<GpgFrontend::GpgSignResult,
                                    GpgFrontend::GpgSignResultAnalyse>(
      channel, err, capsule_id, analyse, cards, info_json);
}

auto GFAnalyseEncryptResultInfoByCapsule(int channel, uint32_t err,
                                         const char* capsule_id,
                                         const char** analyse,
                                         const char** cards,
                                         const char** info_json) -> int {
  return AnalyseResultInfoByCapsule<GpgFrontend::GpgEncryptResult,
                                    GpgFrontend::GpgEncryptResultAnalyse>(
      channel, err, capsule_id, analyse, cards, info_json);
}

auto GFAnalyseDecryptResultInfoByCapsule(int channel, uint32_t err,
                                         const char* capsule_id,
                                         const char** analyse,
                                         const char** cards,
                                         const char** info_json) -> int {
  return AnalyseResultInfoByCapsule<GpgFrontend::GpgDecryptResult,
                                    GpgFrontend::GpgDecryptResultAnalyse>(
      channel, err, capsule_id, analyse, cards, info_json);
}

namespace {

/// Usable means it may still be used: expiring soon is a warning, not a stop.
auto StatusUsable(int status) -> bool {
  return status == GF_KEY_USABLE || status == GF_KEY_EXPIRING_SOON;
}

/// The row facts every lookup shares, all about the key as a whole.
auto BriefRowOfKey(const GpgFrontend::GpgKey& key) -> KeyBriefRow {
  KeyBriefRow row;
  row.fingerprint = key.Fingerprint().toUtf8();
  row.key_id = key.ID().toUtf8();
  row.uid = key.UID().toUtf8();
  const auto expires = key.ExpirationTime();
  row.expires_at =
      expires.isValid() ? static_cast<int64_t>(expires.toSecsSinceEpoch()) : 0;
  // Usability only. Whether this key belongs to whoever claimed an address is
  // a separate question, answered by the matched_uid_* fields and by the
  // caller -- never folded into this number.
  row.usability = static_cast<int>(GpgFrontend::GetKeyStatus(&key));
  row.can_encrypt = key.IsHasEncrCap() ? 1 : 0;
  // The key's own capability getters already answer "can THIS computer do
  // it": signing needs a secret subkey able to sign.
  row.can_sign = key.IsHasSignCap() ? 1 : 0;
  row.has_secret = key.IsPrivateKey() ? 1 : 0;
  row.sign_usable = row.can_sign != 0 && StatusUsable(row.usability) ? 1 : 0;
  return row;
}

}  // namespace

auto FindKeyBriefRows(int channel, const QString& email)
    -> std::optional<QList<KeyBriefRow>> {
  const auto wanted = email.trimmed();
  if (wanted.isEmpty()) return std::nullopt;

  QList<KeyBriefRow> rows;
  auto all = GpgFrontend::AbstractKeyRepository::GetInstance(channel).Fetch();
  for (const auto& abstract_key : all) {
    if (abstract_key == nullptr) continue;
    if (abstract_key->KeyType() != GpgFrontend::GpgAbstractKeyType::kGPG_KEY) {
      continue;
    }

    auto key = qSharedPointerDynamicCast<GpgFrontend::GpgKey>(abstract_key);
    if (key == nullptr) continue;

    // Every UID, not just the primary one: one key legitimately carries
    // several addresses, and matching only the primary reports "no key" for a
    // key that is sitting right there.
    const auto uids = key->UIDs();
    for (qsizetype i = 0; i < uids.size(); ++i) {
      const auto& uid = uids[i];
      if (uid.GetEmail().compare(wanted, Qt::CaseInsensitive) != 0) continue;

      auto row = BriefRowOfKey(*key);
      row.matched_email = uid.GetEmail().toUtf8();
      row.matched_uid_is_primary = i == 0 ? 1 : 0;
      row.matched_uid_revoked = uid.GetRevoked() ? 1 : 0;
      rows.append(row);
      break;
    }
  }
  return rows;
}

auto KeyBriefRowsOf(int channel, const QString& spec)
    -> std::optional<QList<KeyBriefRow>> {
  auto wanted = spec.trimmed();
  // A subkey picked on its own, as the signing-key pickers give it.
  const bool subkey_named = wanted.endsWith(u'!');
  if (subkey_named) wanted.chop(1);
  if (wanted.isEmpty()) return std::nullopt;

  auto found =
      GpgFrontend::GpgKeyRepository::GetInstance(channel).GetKeyORSubkeyPtr(
          wanted);
  if (found == nullptr) return QList<KeyBriefRow>{};

  if (found->KeyType() == GpgFrontend::GpgAbstractKeyType::kGPG_KEY) {
    auto key = qSharedPointerDynamicCast<GpgFrontend::GpgKey>(found);
    if (key == nullptr || !key->IsGood()) return QList<KeyBriefRow>{};
    return QList<KeyBriefRow>{BriefRowOfKey(*key)};
  }

  auto s_key = qSharedPointerDynamicCast<GpgFrontend::GpgSubKey>(found);
  if (s_key == nullptr) return QList<KeyBriefRow>{};
  auto key = s_key->Convert2GpgKey();
  if (key == nullptr || !key->IsGood()) return QList<KeyBriefRow>{};

  auto row = BriefRowOfKey(*key);
  // The subkey answers for itself, by the rule the signing-key picker offers
  // subkeys by: its key may sign through another subkey while this one has
  // expired, and the reverse.
  row.sign_usable =
      GpgFrontend::IsUsableSigningSubkey(*s_key) && StatusUsable(row.usability)
          ? 1
          : 0;
  return QList<KeyBriefRow>{row};
}

auto ListKeyAddressRows(int channel, bool secret_only) -> QList<QByteArray> {
  QStringList entries;
  QSet<QString> seen;

  auto all = GpgFrontend::AbstractKeyRepository::GetInstance(channel).Fetch();
  for (const auto& abstract_key : all) {
    if (abstract_key == nullptr) continue;
    if (abstract_key->KeyType() != GpgFrontend::GpgAbstractKeyType::kGPG_KEY) {
      continue;
    }

    auto key = qSharedPointerDynamicCast<GpgFrontend::GpgKey>(abstract_key);
    if (key == nullptr) continue;

    // The identities this user can send AS are exactly the ones they hold a
    // secret half for. A public key in the keyring is someone else's address.
    if (secret_only && !key->IsPrivateKey()) continue;

    // Every UID, not only the primary: one key legitimately carries several
    // addresses, and offering only the first hides the rest of them.
    for (const auto& uid : key->UIDs()) {
      // A revoked UID is an address its owner has withdrawn. Offering it as a
      // suggestion would invite the user to send to an identity that has been
      // retired, which is worse than not suggesting anything.
      if (uid.GetRevoked()) continue;

      const auto email = uid.GetEmail().trimmed();
      if (email.isEmpty()) continue;

      // Deduplicated on the address alone: a correspondent who appears on
      // three keys is one entry, and the name attached to the first is as good
      // as any. This list is a hint, not an identity claim.
      const auto seen_key = email.toLower();
      if (seen.contains(seen_key)) continue;
      seen.insert(seen_key);

      const auto name = uid.GetName().trimmed();
      entries.append(name.isEmpty() ? email
                                    : QString("%1 <%2>").arg(name, email));
    }
  }

  entries.sort(Qt::CaseInsensitive);
  QList<QByteArray> rows;
  rows.reserve(entries.size());
  for (const auto& e : entries) rows.append(e.toUtf8());
  return rows;
}

namespace {

/// Fill @p row with the key @p key_id names on @p repository, if it holds
/// one. Resolves a key id OR a fingerprint, and a subkey as readily as a
/// primary -- which is what both callers need, since a PKESK names the
/// encryption subkey and a signature the signing one. Engine-neutral, so it is
/// equally right on a GnuPG channel and an rPGP one.
void ResolveNamedKey(GpgFrontend::AbstractKeyRepository& repository,
                     const QString& key_id, RecipientRow& row) {
  auto key = repository.GetKey(key_id);
  if (key == nullptr) return;
  row.key_found = 1;
  row.has_secret = key->IsPrivateKey() ? 1 : 0;
  row.pub_algo = key->PublicKeyAlgo().toUtf8();
  row.fingerprint = key->Fingerprint().toUtf8();
  row.uid = key->UID().toUtf8();
  // The named key is usually a subkey; this is the certificate's, which is
  // who a reader or a signer is.
  row.primary_fingerprint = row.fingerprint;
  if (key->KeyType() == GpgFrontend::GpgAbstractKeyType::kGPG_SUBKEY) {
    const auto* sub = dynamic_cast<const GpgFrontend::GpgSubKey*>(key.get());
    const auto primary = sub == nullptr ? nullptr : sub->Convert2GpgKey();
    row.primary_fingerprint =
        primary == nullptr ? QByteArray() : primary->Fingerprint().toUtf8();
  }
}

}  // namespace

auto SniffRecipientRows(int channel, const GpgFrontend::GFBuffer& data)
    -> QList<RecipientRow> {
  QList<RecipientRow> rows;
  const auto key_ids = GpgFrontend::SniffRecipientKeyIds(data);
  // Before the repository is touched: bytes that name no recipient need no
  // key lookup, and reaching for a channel's repository creates its context.
  if (key_ids.isEmpty()) return rows;
  auto& repository = GpgFrontend::AbstractKeyRepository::GetInstance(channel);

  for (const auto& key_id : key_ids) {
    RecipientRow row;
    row.key_id = key_id.toUtf8();

    // An all-zero identifier is the wildcard key id: the sender asked for the
    // recipient to be withheld. Looking it up would report "no such key" for
    // what is really "no answer given", and the user may well be that hidden
    // recipient themselves.
    if (key_id.count('0') == key_id.size()) {
      row.hidden = 1;
      rows.append(row);
      continue;
    }

    // The secret half, and nothing else, is what decides decryptability.
    ResolveNamedKey(repository, key_id, row);
    rows.append(row);
  }
  return rows;
}

auto SniffSignerRows(int channel, const GpgFrontend::GFBuffer& data)
    -> QList<RecipientRow> {
  QList<RecipientRow> rows;
  const auto issuers = GpgFrontend::SniffSignerIssuers(data);
  // As for recipients: no signer named, no repository touched.
  if (issuers.isEmpty()) return rows;
  auto& repository = GpgFrontend::AbstractKeyRepository::GetInstance(channel);

  for (const auto& issuer : issuers) {
    RecipientRow row;
    row.key_id = issuer.toUtf8();
    ResolveNamedKey(repository, issuer, row);
    rows.append(row);
  }
  return rows;
}

}  // namespace gf_host