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

#include "KeyManagement.h"

#include <optional>

#include "core/function/gpg/GpgAssuanHelper.h"
#include "core/function/gpg/GpgAutomatonHandler.h"
#include "core/function/gpg/GpgCommandExecutor.h"
#include "core/function/gpg/GpgContext.h"
#include "core/function/gpg/GpgErrorMap.h"
#include "core/function/gpg/GpgModelConvert.h"
#include "core/function/gpg/MessageCryptoOperation.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/SmartCardEngine.h"
#include "core/model/DataObject.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "core/module/ModuleManager.h"
#include "core/typedef/GpgTypedef.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"

namespace GpgFrontend {

auto DeleteKeysGnuPGImpl(OpenPGPContext& ctx, const GpgAbstractKeyPtrList& keys)
    -> bool {
  auto& g_ctx = GpgCtx(ctx);
  auto all_deleted = true;
  for (const auto& key : keys) {
    if (key->KeyType() != GpgAbstractKeyType::kGPG_KEY || !key->IsGood()) {
      all_deleted = false;
      continue;
    }

    auto k = qSharedPointerDynamicCast<GpgKey>(key);
    auto err = CheckGpgError(
        gpgme_op_delete_ext(g_ctx.DefaultContext(), GpgmeKeyOf(*k),
                            GPGME_DELETE_ALLOW_SECRET | GPGME_DELETE_FORCE));
    if (err != GPG_ERR_NO_ERROR) {
      LOG_W() << "Failed to delete key: " << key->ID()
              << ", error code: " << err;
      all_deleted = false;
    }
  }
  return all_deleted;
}

auto SetExpireGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                        const SubkeyId& skey_fpr,
                        const std::optional<QDateTime>& expires) -> GpgError {
  auto& g_ctx = GpgCtx(ctx);
  unsigned long expires_time = 0;

  if (expires.has_value()) {
    // gpgme takes seconds from now, and 0 means "never". A date that has
    // already passed came out negative, wrapped to a huge unsigned value, and
    // set an expiry far in the future; one within the second set none at all.
    const auto secs = GpgmeSecondsFromNow(expires.value());
    if (!secs) {
      LOG_W() << "refusing an expiry date that is not in the future:"
              << expires.value();
      return GPG_ERR_INV_VALUE;
    }
    expires_time = *secs;
  }

  const auto is_primary = key->Fingerprint() == skey_fpr || skey_fpr.isEmpty();
  const auto subkey_fpr = skey_fpr.toUtf8();
  return CheckGpgError(
      gpgme_op_setexpire(g_ctx.DefaultContext(), GpgmeKeyOf(*key), expires_time,
                         is_primary ? nullptr : subkey_fpr.constData(), 0));
}

auto GenerateRevCertGnuPGImpl(OpenPGPContext& ctx_, const GpgKeyPtr& key,
                              const QString& output_path, int reason_code,
                              const QString& reason_text) -> bool {
  // dealing with reason text
  auto reason_text_lines = GpgFrontend::SecureCreateSharedObject<QStringList>(
      reason_text.split('\n', Qt::SkipEmptyParts));

  // gpg creates its output with the umask's permissions and follows a link
  // already at the path. It writes into a directory only this user can enter
  // instead, and the certificate is copied out owner-only, as on rPGP.
  const QTemporaryDir staging;
  if (!staging.isValid()) {
    LOG_W() << "cannot create a private directory for the revocation "
               "certificate";
    return false;
  }
  const auto staged_path = staging.filePath("revocation.asc");

  // Through the channel's executor rather than the static one: that is what
  // supplies --homedir, and it supplies the home GnuPG was actually started
  // against. Spelling the argument here meant spelling KeyDBPath(), which is
  // the wrong directory whenever the agent was given a shorter link.
  auto [exit_code, p_out, p_err] =
      GpgCommandExecutor::GetInstance(ctx_.GetChannel())
          .GpgExecuteSync(
              {{},
               QStringList{"--command-fd", "0", "--status-fd", "1", "--no-tty",
                           "-o", QDir::toNativeSeparators(staged_path),
                           "--gen-revoke", key->Fingerprint()},
               {},
               nullptr,
               [reason_code, reason_text_lines](QProcess* proc) -> void {
                 // Code From Gpg4Win
                 while (proc->canReadLine()) {
                   const QString line =
                       QString::fromUtf8(proc->readLine()).trimmed();
                   LOG_D() << "gpg revoke proc line:" << line;

                   if (line == "[GNUPG:] GET_BOOL gen_revoke.okay"_L1) {
                     proc->write("y\n");
                   } else if (line ==
                              "[GNUPG:] GET_LINE "
                              "ask_revocation_reason.code"_L1) {
                     proc->write(QString("%1\n").arg(reason_code).toLatin1());
                   } else if (line ==
                              "[GNUPG:] GET_LINE "
                              "ask_revocation_reason.text"_L1) {
                     if (!reason_text_lines->isEmpty()) {
                       proc->write(reason_text_lines->takeFirst().toUtf8());
                     }
                     proc->write("\n");
                   } else if (line ==
                              "[GNUPG:] GET_BOOL "
                              "ask_revocation_reason.okay"_L1) {
                     proc->write("y\n");
                   }
                 }
               }});

  if (exit_code != 0) {
    LOG_W() << "gnupg gen revoke execute error, process stderr: " << p_err
            << ", process stdout: " << p_out;
    return false;
  }

  LOG_D() << "gnupg gen revoke exit_code: " << exit_code
          << "process stdout size: " << p_out.size();

  auto [read_ok, certificate] = ReadFileGFBuffer(staged_path);
  if (!read_ok || certificate.Empty()) {
    LOG_W() << "gnupg did not write a revocation certificate";
    return false;
  }
  return WriteFileGFBuffer(output_path, certificate);
}

auto ModifyKeyPassphraseGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                                  const DataObjectPtr& data_object)
    -> GpgError {
  auto& g_ctx = GpgCtx(ctx);
  return gpgme_op_passwd(g_ctx.DefaultContext(), GpgmeKeyOf(*key), 0);
}

auto ModifySubkeyPassphraseGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                                     const SubkeyId& skey_fpr,
                                     const DataObjectPtr& data_object)
    -> GpgError {
  if (skey_fpr.isEmpty()) {
    LOG_E() << "no subkey fingerprint given for key: " << key->Fingerprint();
    return GPG_ERR_INV_ARG;
  }

  QString keygrip;
  for (const auto& s_key : key->SubKeys()) {
    if (s_key.Fingerprint().compare(skey_fpr, Qt::CaseInsensitive) == 0) {
      keygrip = s_key.Keygrip();
      break;
    }
  }

  if (keygrip.isEmpty()) {
    LOG_E() << "no keygrip found for subkey with fpr: " << skey_fpr;
    return GPG_ERR_NOT_FOUND;
  }

  // gpg-agent prompts for the current and the new passphrase itself via
  // pinentry, so there is nothing to feed in here.
  auto [err, status] =
      GpgAssuanHelper::GetInstance(ctx.GetChannel())
          .SendStatusCommand(GpgComponentType::kGPG_AGENT,
                             QString("PASSWD %1").arg(keygrip));
  if (err != GPG_ERR_NO_ERROR) {
    LOG_E() << "command PASSWD failed for keygrip: " << keygrip
            << "status:" << status.join(' ');
  }

  return err;
}

auto AddADSKGnuPGIImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                       const GpgSubKey& adsk, const DataObjectPtr& data_object)
    -> GpgError {
  auto& g_ctx = GpgCtx(ctx);
  auto algo = adsk.Fingerprint();
  unsigned int flags = GPGME_CREATE_ADSK;

  LOG_D() << "add adsk args: " << key->ID() << algo;

  auto err = gpgme_op_createsubkey(g_ctx.DefaultContext(), GpgmeKeyOf(*key),
                                   algo.toLatin1(), 0, 0, flags);
  if (CheckGpgError(err) != GPG_ERR_NO_ERROR) {
    data_object->Swap({GpgGenerateKeyResult{}});
    return err;
  }

  data_object->Swap(
      {GenerateKeyResultOf(gpgme_op_genkey_result(g_ctx.DefaultContext()))});
  return CheckGpgError(err);
}

auto DeleteSubKeyGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                           int skey_index) -> GFError {
  auto& ah = GpgAutomatonHandler::GetInstance(ctx.GetChannel());

  // 0 is the primary, which is not a subkey to delete.
  if (skey_index < 1 || skey_index >= static_cast<int>(key->SubKeys().size())) {
    LOG_W() << "illegal subkey index: " << skey_index;
    return GFError::Application(GFErrorCode::kINVALID_VALUE);
  }

  return ah.DoRemoveItem(key, QString("key %1").arg(skey_index), "delkey",
                         "keyedit.remove.subkey.okay");
}

auto RevokeSubKeyGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                           int subkey_index, int reason_code,
                           const QString& reason_text) -> GFError {
  auto& ah = GpgAutomatonHandler::GetInstance(ctx.GetChannel());

  // 0 is the primary: "key 0" selects nothing, and gpg answers revkey with
  // nothing selected by revoking the whole key.
  if (subkey_index < 1 ||
      subkey_index >= static_cast<int>(key->SubKeys().size())) {
    LOG_W() << "illegal subkey index: " << subkey_index;
    return GFError::Application(GFErrorCode::kINVALID_VALUE);
  }

  return ah.DoRevokeItem(key, QString("key %1").arg(subkey_index), "revkey",
                         "keyedit.revoke.subkey.okay", reason_code,
                         reason_text);
}

auto SetOwnerTrustLevelGnuPGImpl(OpenPGPContext& ctx,
                                 const GpgAbstractKeyPtr& key, int trust_level)
    -> bool {
  auto& ah = GpgAutomatonHandler::GetInstance(ctx.GetChannel());

  if (trust_level < 1 || trust_level > 5) {
    FLOG_W("illegal owner trust level: %d", trust_level);
    return false;
  }

  GpgAutomatonHandler::AutomatonNextStateHandler next_state_handler =
      [](AutomatonState state, const QString& status, const QString& args) {
        auto tokens = args.split(' ');

        switch (state) {
          case GpgAutomatonHandler::kAS_START:
            if (status == "GET_LINE" && args == "keyedit.prompt") {
              return GpgAutomatonHandler::kAS_COMMAND;
            }
            return GpgAutomatonHandler::kAS_ERROR;
          case GpgAutomatonHandler::kAS_COMMAND:
            if (status == "GET_LINE" && args == "edit_ownertrust.value") {
              return GpgAutomatonHandler::kAS_VALUE;
            }
            return GpgAutomatonHandler::kAS_ERROR;
          case GpgAutomatonHandler::kAS_VALUE:
            if (status == "GET_LINE" && args == "keyedit.prompt") {
              return GpgAutomatonHandler::kAS_QUIT;
            } else if (status == "GET_BOOL" &&
                       args == "edit_ownertrust.set_ultimate.okay") {
              return GpgAutomatonHandler::kAS_REALLY_ULTIMATE;
            }
            return GpgAutomatonHandler::kAS_ERROR;
          case GpgAutomatonHandler::kAS_REALLY_ULTIMATE:
            if (status == "GET_LINE" && args == "keyedit.prompt") {
              return GpgAutomatonHandler::kAS_QUIT;
            }
            return GpgAutomatonHandler::kAS_ERROR;
          case GpgAutomatonHandler::kAS_QUIT:
            if (status == "GET_BOOL" && args == "keyedit.save.okay") {
              return GpgAutomatonHandler::kAS_SAVE;
            }
            return GpgAutomatonHandler::kAS_ERROR;
          case GpgAutomatonHandler::kAS_ERROR:
            if (status == "GET_LINE" && args == "keyedit.prompt") {
              return GpgAutomatonHandler::kAS_QUIT;
            }
            return GpgAutomatonHandler::kAS_ERROR;
          default:
            return GpgAutomatonHandler::kAS_ERROR;
        };
      };

  AutomatonActionHandler action_handler =
      [trust_level](AutomatonHandelStruct& handler, AutomatonState state) {
        switch (state) {
          case GpgAutomatonHandler::kAS_COMMAND:
            return QString("trust");
          case GpgAutomatonHandler::kAS_VALUE:
            handler.SetSuccess(true);
            return QString::number(trust_level);
          case GpgAutomatonHandler::kAS_REALLY_ULTIMATE:
            handler.SetSuccess(true);
            return QString("Y");
          case GpgAutomatonHandler::kAS_QUIT:
            return QString("quit");
          case GpgAutomatonHandler::kAS_SAVE:
            handler.SetSuccess(true);
            return QString("Y");
          case GpgAutomatonHandler::kAS_START:
          case GpgAutomatonHandler::kAS_ERROR:
          default:
            return QString("");
        }
        return QString("");
      };

  auto gpg_keys = ConvertKey2GpgKeyList(ctx.GetChannel(), {key});

  bool all_succ = true;
  for (const auto& gpg_key : gpg_keys) {
    auto [err, succ] =
        ah.DoInteract(gpg_key, next_state_handler, action_handler);

    all_succ = all_succ && err == GPG_ERR_NO_ERROR && succ;
  }

  return all_succ;
}

namespace {

/// Whether @p key certifies with a smart card while cards are not GnuPG's to
/// use. gpg would ask for the card and wait for one our agents never see, as in
/// SetSignersGnuPGImpl().
auto CertifiesWithCardOfOtherEngine(const GpgKey& key) -> bool {
  if (SmartCardEngine() == OpenPGPEngine::kGNUPG) return false;
  // Only the primary key certifies, and it is the first part.
  const auto parts = key.SubKeys();
  if (parts.isEmpty() || !parts.front().IsCardKey()) return false;
  LOG_W() << "not certifying: smart cards are not GnuPG's to use:"
          << key.Fingerprint();
  return true;
}

}  // namespace

auto RevKeySignatureGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                              const SignIdArgsList& signature_id,
                              const DataObjectPtr&) -> GpgError {
  auto& g_ctx = GpgCtx(ctx);
  auto& key_getter = GpgKeyRepository::GetInstance(ctx.GetChannel());

  for (const auto& sign_id : signature_id) {
    // Revoking a certification makes a new signature, so it needs the
    // signer's private key, not just its public half.
    auto signing_key = key_getter.GetKey(sign_id.first);
    if (!signing_key.IsGood() || !signing_key.IsPrivateKey()) {
      return GPG_ERR_NO_SECKEY;
    }
    if (CertifiesWithCardOfOtherEngine(signing_key)) return GPG_ERR_NO_SCDAEMON;

    // An empty user ID would make gpg search for "", so pass NULL to mean
    // every user ID instead.
    const auto uid = sign_id.second.toUtf8();
    auto err = CheckGpgError(gpgme_op_revsig(
        g_ctx.DefaultContext(), GpgmeKeyOf(*key), GpgmeKeyOf(signing_key),
        sign_id.second.isEmpty() ? nullptr : uid.constData(), 0));
    if (err != GPG_ERR_NO_ERROR) return err;
  }
  return GPG_ERR_NO_ERROR;
}

namespace {

/// The certifications gpg lists on one user ID, as the rPGP engine lists
/// them: one per signer. gpg lists a revocation as a signature of its own,
/// beside the certification it withdraws; here it marks that certification
/// revoked instead. The one in force is the newest valid and unexpired
/// certification, else the newest valid one, else the newest.
auto OnePerSigner(const QList<GpgKeySignature>& sigs)
    -> QList<GpgKeySignature> {
  QStringList order;
  QHash<QString, QList<GpgKeySignature>> certifications;
  QHash<QString, QDateTime> newest_revocation;
  for (const auto& sig : sigs) {
    const auto signer = sig.GetKeyID().toUpper();
    if (!order.contains(signer)) order.append(signer);
    if (sig.IsRevoked()) {
      auto& newest = newest_revocation[signer];
      if (!newest.isValid() || sig.GetCreateTime() > newest) {
        newest = sig.GetCreateTime();
      }
    } else {
      certifications[signer].append(sig);
    }
  }

  const auto newest_of = [](const QList<GpgKeySignature>& list,
                            const auto& wanted) -> const GpgKeySignature* {
    const GpgKeySignature* newest = nullptr;
    for (const auto& sig : list) {
      if (!wanted(sig)) continue;
      if (newest == nullptr || sig.GetCreateTime() >= newest->GetCreateTime()) {
        newest = &sig;
      }
    }
    return newest;
  };

  QList<GpgKeySignature> listed;
  for (const auto& signer : order) {
    const auto& list = certifications[signer];
    const auto* in_force = newest_of(
        list, [](const auto& s) { return !s.IsInvalid() && !s.IsExpired(); });
    if (in_force == nullptr) {
      in_force = newest_of(list, [](const auto& s) { return !s.IsInvalid(); });
    }
    if (in_force == nullptr) {
      in_force = newest_of(list, [](const auto&) { return true; });
    }
    if (in_force == nullptr) continue;  // a revocation of nothing listed

    auto sig = *in_force;
    // A revocation made in the same second still withdraws it: gpg keeps
    // whole seconds.
    const auto revoked_at = newest_revocation.value(signer);
    if (revoked_at.isValid() && revoked_at >= sig.GetCreateTime()) {
      sig.SetRevoked(true);
    }
    listed.append(sig);
  }
  return listed;
}

}  // namespace

auto ListCertificationsGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key)
    -> KeyCertifications {
  KeyCertifications result;
  if (key == nullptr) return result;
  auto& repository = GpgKeyRepository::GetInstance(ctx.GetChannel());
  for (const auto& uid : key->UIDs()) {
    auto sigs = OnePerSigner(uid.GetSignatures());
    // gpg lists a certification by the signer's key ID only; the fingerprint
    // is known when the signer's key is here.
    for (auto& sig : sigs) {
      if (!sig.GetFingerprint().isEmpty() || sig.GetKeyID().isEmpty()) {
        continue;
      }
      const auto signer = repository.GetKeyPtr(sig.GetKeyID());
      if (signer != nullptr) sig.SetFingerprint(signer->Fingerprint());
    }
    result[uid.GetUID()].append(sigs);
  }
  return result;
}

auto SignKeyGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                      const GpgAbstractKeyPtrList& keys, const QString& uid,
                      const std::optional<QDateTime>& expires,
                      const DataObjectPtr&) -> GpgError {
  auto& g_ctx = GpgCtx(ctx);
  auto* gpg_ctx = g_ctx.DefaultContext();

  // gpg certifies neither an expired nor a revoked key, says only "Key not
  // changed", and gpgme reports that as success: refused here, by name.
  if (key->IsRevoked()) return GPG_ERR_CERT_REVOKED;
  if (key->IsExpired()) return GPG_ERR_KEY_EXPIRED;

  unsigned int flags = 0;
  unsigned long expires_time = 0;

  // gpgme takes the expiry as seconds from now, not as a point in time.
  if (expires == std::nullopt) {
    flags |= GPGME_KEYSIGN_NOEXPIRE;
  } else {
    const auto secs = GpgmeSecondsFromNow(*expires);
    if (!secs) return GPG_ERR_INV_VALUE;
    expires_time = *secs;
  }

  // Not SetSignersGnuPGImpl(): that keeps only keys able to sign data, while a
  // certification needs the certify capability. A signer dropped here would
  // leave gpg to pick its default key, so refuse when none is usable.
  gpgme_signers_clear(gpg_ctx);
  for (const auto& signer : ConvertKey2GpgKeyList(ctx.GetChannel(), keys)) {
    if (!signer->IsGood() || !signer->IsPrivateKey() ||
        !signer->IsHasCertCap()) {
      continue;
    }
    if (CertifiesWithCardOfOtherEngine(*signer)) {
      gpgme_signers_clear(gpg_ctx);
      return GPG_ERR_NO_SCDAEMON;
    }
    CheckGpgError(gpgme_signers_add(gpg_ctx, GpgmeKeyOf(*signer)));
  }
  if (gpgme_signers_count(gpg_ctx) == 0) return GPG_ERR_NO_SECKEY;

  // An empty user ID would make gpg search for "", so pass NULL to certify
  // every user ID instead.
  const auto uid_bytes = uid.toUtf8();
  auto err = CheckGpgError(gpgme_op_keysign(
      gpg_ctx, GpgmeKeyOf(*key),
      uid.isEmpty() ? nullptr : uid_bytes.constData(), expires_time, flags));

  // The context is shared; don't leave these signers behind for the next op.
  gpgme_signers_clear(gpg_ctx);
  return err;
}

}  // namespace GpgFrontend
