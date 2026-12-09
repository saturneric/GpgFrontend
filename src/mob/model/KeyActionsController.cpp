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

#include "model/KeyActionsController.h"

#include <QCoreApplication>
#include <QFile>
#include <QPointer>
#include <QTemporaryDir>
#include <algorithm>
#include <atomic>

#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGenerationOperation.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/UserIdOperation.h"
#include "core/function/openpgp/helper/OpSupport.h"
#include "core/function/openpgp/support/KeyGenerationOpSupport.h"
#include "core/function/openpgp/support/KeyImportExportOpSupport.h"
#include "core/function/openpgp/support/KeyManagementOpSupport.h"
#include "core/function/openpgp/support/UserIdOperaOpSupport.h"
#include "core/model/DataObject.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "core/model/GpgKeyGenerateInfo.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"
#include "core/utils/MemoryUtils.h"
#include "crypto/BiometricUnlock.h"
#include "crypto/PassphraseBroker.h"
#include "files/FileOperations.h"
#include "files/StagingArea.h"
#include "model/ChangeRelay.h"
#include "model/ErrorWording.h"
#include "model/KeyDescription.h"
#include "model/KeyGenProfilesController.h"
#include "model/KeyListController.h"
#include "model/KeyRoleModel.h"
#include "shell/rules/KeyExportRules.h"
#include "shell/rules/KeyGenProfile.h"
#include "shell/rules/PassphraseEntryRules.h"

namespace GpgFrontend::Mobile {

namespace {

auto Offered() -> QList<ResolvedKeyGenProfile> {
  // The profile's own, as the desktop made them, else the defaults.
  const auto stored = LoadStoredKeyGenProfiles();
  auto offered =
      OfferedKeyGenProfiles(UsableDefaultChannelHandle(), stored.profiles);
  // The one Quick Generate uses first, the rest in their usual order.
  const auto preferred =
      PickDefaultKeyGenProfile(offered, stored.default_profile);
  if (preferred > 0) offered.move(preferred, 0);
  return offered;
}

auto Failure(const GFError& err) -> QVariantMap {
  return DescribeActionError(err);
}

auto FindKey(int channel, const QString& fingerprint) -> GpgAbstractKeyPtr {
  return GpgKeyRepository::GetInstance(channel).GetKeyPtr(
      fingerprint.toUpper());
}

auto FindGpgKey(int channel, const QString& fingerprint) -> GpgKeyPtr {
  return qSharedPointerDynamicCast<GpgKey>(FindKey(channel, fingerprint));
}

/// What a passphrase saved for biometric unlock may be filed under for @p
/// key: the fingerprint of each of its keys, the primary first.
auto SavedPassphraseFingerprints(const GpgKeyPtr& key) -> QStringList {
  QStringList fingerprints;
  if (key == nullptr) return fingerprints;
  fingerprints << key->Fingerprint();
  for (const auto& subkey : key->SubKeys()) {
    fingerprints << subkey.Fingerprint();
  }
  fingerprints.removeDuplicates();
  return fingerprints;
}

/// The result's entry naming the saved passphrases a change made useless.
constexpr auto kForget = "forget_saved_passphrases";

/// Where @p subkey (a fingerprint) is among @p key's subkeys, the primary
/// being 0, as the engines number them; -1 when it is not there.
auto SubkeyIndex(const GpgKey& key, const QString& subkey) -> int {
  const auto subkeys = key.SubKeys();
  for (int i = 0; i < subkeys.size(); ++i) {
    if (subkeys.at(i).Fingerprint().compare(subkey, Qt::CaseInsensitive) == 0) {
      return i;
    }
  }
  return -1;
}

/// After a change to a key: read again, so what is shown is what is there.
void Reread(int channel) {
  GpgKeyRepository::GetInstance(channel).FlushKeyCache();
}

/// How a change to a key on @p channel ended: read again when it was made,
/// else what the engine said went wrong.
auto Settled(int channel, const GFError& err) -> QVariantMap {
  if (!err.Ok()) return Failure(err);
  Reread(channel);
  return {};
}

/// A revocation certificate for @p key, made by the engine (which asks for
/// the passphrase): the engine writes only files, so into a directory of
/// its own, read back, and the directory removed. Empty when none was made
/// (turned down, a wrong passphrase, no secret primary key).
auto MakeRevocation(int channel, const GpgKeyPtr& key, int reason,
                    const QString& text) -> GFBuffer {
  QTemporaryDir dir;
  if (!dir.isValid()) return {};
  const auto path = dir.filePath(QStringLiteral("key.rev"));
  if (!KeyManagementOperation::GetInstance(channel).GenerateRevokeCert(
          key, path, std::clamp(reason, 0, 3), text)) {
    return {};
  }
  auto [read, buffer] = ReadFileGFBuffer(path);
  return read ? buffer : GFBuffer();
}

/// No certificate came of it: the engine does not say why (the passphrase
/// turned down or wrong), so neither is guessed.
auto NoRevocation() -> QVariantMap {
  return {{QStringLiteral("error"),
           QCoreApplication::translate(
               "GpgFrontend::Mobile::KeyActionsController",
               "The revocation certificate could not be made. Was the "
               "passphrase entered?")},
          {QStringLiteral("reason"), QStringLiteral("failed")}};
}

/// The first thing wrong with a user ID, the name before the email before
/// the comment, as the desktop's wizard lists them.
auto FirstProblem(const KeyGenIdentityCheck& identity) -> QString {
  if (!identity.name.isEmpty()) return identity.name;
  if (!identity.email.isEmpty()) return identity.email;
  return identity.comment;
}

}  // namespace

KeyActionsController::KeyActionsController(QObject* parent) : QObject(parent) {
  // The profiles' and the validities' names are translated ones.
  connect(&LanguageRelay(), &ChangeRelay::SignalChanged, this,
          &KeyActionsController::SignalProfilesChanged);
  // Changed in Settings: Create a key offers them as they are now.
  connect(&KeyGenProfilesRelay(), &ChangeRelay::SignalChanged, this,
          &KeyActionsController::SignalProfilesChanged);
}

auto KeyActionsController::Busy() const -> bool { return busy_; }

auto KeyActionsController::Profiles() const -> QVariantList {
  QVariantList list;
  for (const auto& resolved : Offered()) {
    list.append(QVariantMap{
        {QStringLiteral("name"), KeyGenProfileDisplayName(resolved.profile)},
        // Its name as stored, which says which it is: the shown one is a
        // translation, and two may read the same.
        {QStringLiteral("storedName"), resolved.profile.name},
        {QStringLiteral("description"),
         KeyGenProfileDisplayDescription(resolved.profile)},
        // Set while the profile makes a 256-bit curve key; empty otherwise.
        {QStringLiteral("warning"), KeyGenProfileCurveWarning(resolved)},
    });
  }
  return list;
}

auto KeyActionsController::checkIdentity(const QString& name,
                                         const QString& email,
                                         const QString& comment) const
    -> QVariantMap {
  const auto identity = CheckKeyGenIdentity(name, email, comment);
  return {{QStringLiteral("ok"), identity.Ok()},
          {QStringLiteral("name"), identity.name},
          {QStringLiteral("email"), identity.email},
          {QStringLiteral("comment"), identity.comment}};
}

void KeyActionsController::generate(const QString& name, const QString& email,
                                    int profile, bool with_passphrase,
                                    const QString& comment) {
  const auto offered = Offered();
  if (profile < 0 || profile >= offered.size()) {
    emit SignalFinished(QStringLiteral("generate"), false,
                        Failure(GFError::Application(GFErrorCode::kINVALID_VALUE)));
    return;
  }
  const auto resolved = offered.at(profile);
  // The name and comment become part of a mail address: what would break it
  // is refused here, as the desktop's wizard refuses it.
  const auto identity = CheckKeyGenIdentity(name, email, comment);
  if (!identity.Ok()) {
    emit SignalFinished(QStringLiteral("generate"), false,
                        {{QStringLiteral("error"), FirstProblem(identity)}});
    return;
  }

  run(QStringLiteral("generate"), [=]() -> QVariantMap {
    auto key = SecureCreateSharedObject<KeyGenerateInfo>();
    QSharedPointer<KeyGenerateInfo> subkey;
    // Before the profile, which gives a subkey the same choice.
    key->SetNonPassPhrase(!with_passphrase);
    ApplyKeyGenProfile(resolved, QDateTime::currentDateTime(), *key, subkey);
    key->SetName(name.trimmed());
    key->SetEmail(email.trimmed());
    key->SetComment(comment.trimmed());
    ApplyDefaultKeyVersion(*key, subkey);

    const auto channel = UsableDefaultChannelHandle();
    auto& opera = KeyGenerationOperation::GetInstance(channel);
    auto [err, data] = subkey != nullptr
                           ? opera.GenerateKeyWithSubkeySync(key, subkey)
                           : opera.GenerateKeySync(key);
    if (!err.Ok() || data == nullptr ||
        data->GetObjectSize() == 0) {
      return Failure(err);
    }
    GpgKeyRepository::GetInstance(channel).FlushKeyCache();
    return {{QStringLiteral("fingerprint"),
             ExtractParams<GpgGenerateKeyResult>(data, 0).GetFingerprint()}};
  });
}

void KeyActionsController::generateCustom(
    const QString& name, const QString& email, const QVariantMap& primary,
    const QVariantMap& subkey, bool with_passphrase, const QString& comment) {
  const auto identity = CheckKeyGenIdentity(name, email, comment);
  if (!identity.Ok()) {
    emit SignalFinished(QStringLiteral("generate"), false,
                        {{QStringLiteral("error"), FirstProblem(identity)}});
    return;
  }
  const auto channel = UsableDefaultChannelHandle();
  auto key = KeyGenProfilesController::InfoFromChoices(
      primary, false, KeyGenerateInfo::GetSupportedKeyAlgo(channel), channel);
  QSharedPointer<KeyGenerateInfo> sub;
  if (!subkey.isEmpty()) {
    sub = KeyGenProfilesController::InfoFromChoices(
        subkey, true, KeyGenerateInfo::GetSupportedSubkeyAlgo(channel),
        channel);
  }
  if (key == nullptr || (!subkey.isEmpty() && sub == nullptr)) {
    emit SignalFinished(
        QStringLiteral("generate"), false,
        Failure(GFError::Application(GFErrorCode::kINVALID_VALUE)));
    return;
  }

  run(QStringLiteral("generate"), [=]() -> QVariantMap {
    key->SetName(name.trimmed());
    key->SetEmail(email.trimmed());
    key->SetComment(comment.trimmed());
    key->SetNonPassPhrase(!with_passphrase);
    if (sub != nullptr) sub->SetNonPassPhrase(!with_passphrase);
    ApplyDefaultKeyVersion(*key, sub);

    auto& opera = KeyGenerationOperation::GetInstance(channel);
    auto [err, data] = sub != nullptr
                           ? opera.GenerateKeyWithSubkeySync(key, sub)
                           : opera.GenerateKeySync(key);
    if (!err.Ok() || data == nullptr || data->GetObjectSize() == 0) {
      return Failure(err);
    }
    GpgKeyRepository::GetInstance(channel).FlushKeyCache();
    return {{QStringLiteral("fingerprint"),
             ExtractParams<GpgGenerateKeyResult>(data, 0).GetFingerprint()}};
  });
}

void KeyActionsController::reloadProfiles() { emit SignalProfilesChanged(); }

auto KeyActionsController::quickProblem() const -> QString {
  const auto stored = LoadStoredKeyGenProfiles();
  const auto offered =
      OfferedKeyGenProfiles(UsableDefaultChannelHandle(), stored.profiles);
  const auto index = PickDefaultKeyGenProfile(offered, stored.default_profile);
  // The default profile named in Settings, not merely one that will do: a
  // one-tap key is only made as the key that was asked for (the desktop's
  // QuickGenerateKey(), in its words).
  const auto named_missing =
      !stored.default_profile.isEmpty() &&
      (index < 0 || offered.at(index).profile.name.compare(
                        stored.default_profile, Qt::CaseInsensitive) != 0);
  if (index < 0 || named_missing) {
    return QObject::tr(
        "The default key generation profile cannot be generated in this key "
        "database. Choose another one in Settings, under Key Generation.");
  }
  return {};
}

void KeyActionsController::addCustomSubkey(const QString& fingerprint,
                                           const QVariantMap& choices,
                                           bool with_passphrase) {
  run(QStringLiteral("add_subkey"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    auto info = KeyGenProfilesController::InfoFromChoices(
        choices, true, KeyGenerateInfo::GetSupportedSubkeyAlgo(channel, *key),
        channel);
    if (info == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kINVALID_VALUE));
    }
    info->SetNonPassPhrase(!with_passphrase);
    auto [err, data] =
        KeyGenerationOperation::GetInstance(channel).GenerateSubkeySync(key,
                                                                        info);
    if (!err.Ok()) return Failure(err);
    Reread(channel);
    return {};
  });
}

void KeyActionsController::exportPublic(const QString& fingerprint) {
  run(QStringLiteral("export"), [fingerprint]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindKey(channel, fingerprint);
    if (key == nullptr)
      return Failure(GFError::Application(GFErrorCode::kNO_PUBLIC_KEY));
    const auto options =
        Shell::KeyExportOptionsFor(Shell::KeyExportKind::kPublic);
    auto [err, armored] =
        KeyImportExportOperation::GetInstance(channel).ExportKey(
            key, options.secret, options.ascii, options.shortest);
    if (!err.Ok()) return Failure(err);
    return {{QStringLiteral("armored"),
             QString::fromUtf8(armored.ConvertToQByteArray())},
            {QStringLiteral("fileName"),
             Shell::ExportKeyFileName(key->Name(), key->Email(), key->ID(),
                                      options.type)}};
  });
}

auto KeyActionsController::secretKeyFileName(const QString& fingerprint) const
    -> QString {
  const auto key = FindKey(UsableDefaultChannelHandle(), fingerprint);
  if (key == nullptr) return {};
  return Shell::ExportKeyFileName(
      key->Name(), key->Email(), key->ID(),
      Shell::KeyExportOptionsFor(Shell::KeyExportKind::kFullSecret).type);
}

void KeyActionsController::exportSecret(const QString& fingerprint,
                                        const QUrl& url) {
  // A picked place is a content:// URI on Android, which QFile opens as is.
  const auto path = LocalOrContent(url);
  run(QStringLiteral("export_secret"), [fingerprint, path]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindKey(channel, fingerprint);
    if (key == nullptr || !key->IsPrivateKey()) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    // Straight from the engine's buffer to the file: the key never becomes
    // a string anywhere, and stays protected by its own passphrase.
    // The whole key, as the desktop's full secret export.
    const auto options =
        Shell::KeyExportOptionsFor(Shell::KeyExportKind::kFullSecret);
    auto [err, armored] =
        KeyImportExportOperation::GetInstance(channel).ExportKey(
            key, options.secret, options.ascii, options.shortest);
    if (!err.Ok()) return Failure(err);
    if (armored.Empty()) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    // Whole or not at all: never a part that looks like a backup.
    if (!WriteWhole(armored.Data(), static_cast<qint64>(armored.Size()),
                    path)) {
      return Failure(GFError::Application(GFErrorCode::kIO));
    }
    return {};
  });
}

void KeyActionsController::remove(const QString& fingerprint) {
  run(QStringLiteral("delete"), [fingerprint]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindKey(channel, fingerprint);
    if (key == nullptr) return Failure(GFError::Application(GFErrorCode::kNO_PUBLIC_KEY));
    const auto saved =
        SavedPassphraseFingerprints(FindGpgKey(channel, fingerprint));
    const auto deleted =
        KeyManagementOperation::GetInstance(channel).DeleteKey(key);
    auto& repository = GpgKeyRepository::GetInstance(channel);
    repository.FlushKeyCache();
    if (!deleted || FindKey(channel, fingerprint) != nullptr) {
      return Failure(GFError::Application(GFErrorCode::kGENERAL));
    }
    return {{QString::fromLatin1(kForget), saved}};
  });
}

auto KeyActionsController::Validities() const -> QVariantList {
  QVariantList list;
  for (const auto& id : KeyGenValidityPresets()) {
    list.append(
        QVariantMap{{QStringLiteral("id"), id},
                    {QStringLiteral("name"), KeyGenValidityDisplayName(id)}});
  }
  return list;
}

auto KeyActionsController::DefaultValidity() -> QString {
  return kDefaultKeyValidity;
}

auto KeyActionsController::NoPassphraseWarning() -> QString {
  return Shell::NoPassphraseKeyWarning();
}

auto KeyActionsController::describe(const QString& fingerprint) const
    -> QVariantMap {
  return DescribeKey(UsableDefaultChannelHandle(), fingerprint);
}

void KeyActionsController::addSubkey(const QString& fingerprint,
                                     const QString& purpose,
                                     const QString& validity,
                                     bool with_passphrase) {
  const auto parsed = ParseSubkeyPurpose(purpose);
  if (!parsed) {
    emit SignalFinished(
        QStringLiteral("add_subkey"), false,
        Failure(GFError::Application(GFErrorCode::kINVALID_VALUE)));
    return;
  }
  run(QStringLiteral("add_subkey"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    const auto subkey_purpose = *parsed;
    const auto algo = SuggestSubkeyAlgo(
        subkey_purpose, NormalizeKeyAlgoId(key->Algo()),
        KeyGenerateInfo::GetSupportedSubkeyAlgo(channel, *key));
    if (algo == KeyGenerateInfo::kNoneAlgo) {
      return Failure(GFError::Application(GFErrorCode::kNOT_SUPPORTED));
    }

    auto info = SecureCreateSharedObject<KeyGenerateInfo>(true);
    // A hybrid (ML-KEM under a post-quantum primary) gets its second half,
    // as the desktop's editor gives it.
    ApplySubkeyPurpose(*info, subkey_purpose, algo, channel);
    const auto never = IsNeverExpiringValidity(validity);
    info->SetNonExpired(never);
    if (!never) {
      info->SetExpireTime(
          ParseKeyGenValidity(validity, QDateTime::currentDateTime()));
    }
    info->SetNonPassPhrase(!with_passphrase);

    auto [err, data] =
        KeyGenerationOperation::GetInstance(channel).GenerateSubkeySync(key,
                                                                        info);
    if (!err.Ok()) return Failure(err);
    Reread(channel);
    return {};
  });
}

void KeyActionsController::setExpiration(const QString& fingerprint,
                                         const QString& subkey,
                                         const QString& validity) {
  run(QStringLiteral("expiration"), [=]() -> QVariantMap {
    const auto never = IsNeverExpiringValidity(validity);
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    const auto err = KeyManagementOperation::GetInstance(channel).SetExpire(
        key, subkey,
        never ? std::optional<QDateTime>()
              : std::optional<QDateTime>(ParseKeyGenValidity(
                    validity, QDateTime::currentDateTime())));
    if (!err.Ok()) return Failure(err);
    Reread(channel);
    return {};
  });
}

void KeyActionsController::revokeSubkey(const QString& fingerprint,
                                        const QString& subkey, int reason,
                                        const QString& text) {
  run(QStringLiteral("revoke_subkey"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    // The primary key is not a subkey to revoke.
    const auto index = SubkeyIndex(*key, subkey);
    if (index <= 0) {
      return Failure(GFError::Application(GFErrorCode::kINVALID_VALUE));
    }
    const auto err =
        KeyManagementOperation::GetInstance(channel).RevokeSubkeySync(
            key, index, std::clamp(reason, 0, 3), text);
    return Settled(channel, err);
  });
}

void KeyActionsController::revokeKey(const QString& fingerprint, int reason,
                                     const QString& text) {
  run(QStringLiteral("revoke_key"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr || !key->IsPrivateKey() || !key->IsHasMasterKey()) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    // Once is enough: a second certificate changes nothing.
    if (key->IsRevoked()) {
      return Failure(GFError::Application(GFErrorCode::kKEY_REVOKED));
    }
    const auto certificate = MakeRevocation(channel, key, reason, text);
    if (certificate.Empty()) return NoRevocation();
    const auto info =
        KeyImportExportOperation::GetInstance(channel).ImportRevCert(
            certificate);
    // Applied, as the desktop checks it: the key took the revocation.
    if (info == nullptr ||
        (info->new_revocations == 0 && info->imported == 0)) {
      return {{QStringLiteral("error"),
               QCoreApplication::translate(
                   "GpgFrontend::Mobile::KeyActionsController",
                   "The revocation could not be applied, so the key has not "
                   "been revoked.")},
              {QStringLiteral("reason"), QStringLiteral("failed")}};
    }
    Reread(channel);
    return {};
  });
}

void KeyActionsController::saveRevocation(const QString& fingerprint,
                                          const QUrl& url, int reason,
                                          const QString& text) {
  // A picked place is a content:// URI on Android, which QFile opens as is.
  const auto path = LocalOrContent(url);
  run(QStringLiteral("save_revocation"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr || !key->IsPrivateKey() || !key->IsHasMasterKey()) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    const auto certificate = MakeRevocation(channel, key, reason, text);
    if (certificate.Empty()) return NoRevocation();
    if (!WriteWhole(certificate.Data(), static_cast<qint64>(certificate.Size()),
                    path)) {
      return Failure(GFError::Application(GFErrorCode::kIO));
    }
    return {};
  });
}

auto KeyActionsController::revocationFileName(const QString& fingerprint) const
    -> QString {
  const auto key = FindKey(UsableDefaultChannelHandle(), fingerprint);
  if (key == nullptr) return {};
  // The desktop's name for it, in this platform's file name style.
  return Shell::RevocationCertFileName(key->Name(), key->Email(), key->ID());
}

void KeyActionsController::deleteSubkey(const QString& fingerprint,
                                        const QString& subkey) {
  run(QStringLiteral("delete_subkey"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    const auto index = SubkeyIndex(*key, subkey);
    if (index <= 0) {
      return Failure(GFError::Application(GFErrorCode::kINVALID_VALUE));
    }
    const auto err =
        KeyManagementOperation::GetInstance(channel).DeleteSubkeySync(key,
                                                                      index);
    return Settled(channel, err);
  });
}

void KeyActionsController::addUid(const QString& fingerprint,
                                  const QString& name, const QString& email,
                                  const QString& comment) {
  // As a new key's user ID is checked: its parts become a mail address.
  const auto identity = CheckKeyGenIdentity(name, email, comment);
  if (!identity.Ok()) {
    emit SignalFinished(QStringLiteral("add_uid"), false,
                        {{QStringLiteral("error"), FirstProblem(identity)}});
    return;
  }
  run(QStringLiteral("add_uid"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    const auto err = UserIdOperation::GetInstance(channel).AddUIDSync(
        key, name.trimmed(), comment.trimmed(), email.trimmed());
    return Settled(channel, err);
  });
}

void KeyActionsController::setPrimaryUid(const QString& fingerprint,
                                         const QString& uid) {
  run(QStringLiteral("primary_uid"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    const auto err =
        UserIdOperation::GetInstance(channel).SetPrimaryUIDSync(key, uid);
    return Settled(channel, err);
  });
}

void KeyActionsController::revokeUid(const QString& fingerprint,
                                     const QString& uid, int reason,
                                     const QString& text) {
  run(QStringLiteral("revoke_uid"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    // The primary user ID is the key's name: it is not revoked on its own.
    if (!key->UIDs().isEmpty() && key->UIDs().front().GetUID() == uid) {
      return Failure(GFError::Application(GFErrorCode::kINVALID_VALUE));
    }
    // The reason as given: a user ID takes only 0 (none) or 4 (no longer
    // valid), and the core refuses any other.
    const auto err = UserIdOperation::GetInstance(channel).RevokeUIDSync(
        key, uid, reason, text);
    return Settled(channel, err);
  });
}

void KeyActionsController::deleteUid(const QString& fingerprint,
                                     const QString& uid) {
  run(QStringLiteral("delete_uid"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    if (!key->UIDs().isEmpty() && key->UIDs().front().GetUID() == uid) {
      return Failure(GFError::Application(GFErrorCode::kINVALID_VALUE));
    }
    const auto err =
        UserIdOperation::GetInstance(channel).DeleteUIDSync(key, uid);
    return Settled(channel, err);
  });
}

void KeyActionsController::changePassphrase(const QString& fingerprint) {
  run(QStringLiteral("passphrase"), [=]() -> QVariantMap {
    const auto channel = UsableDefaultChannelHandle();
    const auto key = FindGpgKey(channel, fingerprint);
    if (key == nullptr) {
      return Failure(GFError::Application(GFErrorCode::kNO_SECRET_KEY));
    }
    auto [err, data] =
        KeyManagementOperation::GetInstance(channel).ModifyPasswordSync(key);
    if (!err.Ok()) return Failure(err);
    Reread(channel);
    // The old passphrase, saved, would only fail now.
    return {{QString::fromLatin1(kForget), SavedPassphraseFingerprints(key)}};
  });
}

namespace {

/// Key actions under way, in every instance: a key database is not
/// switched under one (KeyDatabasesController).
std::atomic<int> g_running{0};

/// Whether @p action changes a key, rather than only writing it out.
auto ChangesKeys(const QString& action) -> bool {
  return action != QStringLiteral("export") &&
         action != QStringLiteral("export_secret") &&
         action != QStringLiteral("save_revocation");
}

}  // namespace

auto KeyActionsController::AnyRunning() -> bool { return g_running.load() > 0; }

void KeyActionsController::CountRunning(int change) { g_running += change; }

auto KeyActionsController::begin() -> bool {
  if (busy_) return false;
  busy_ = true;
  emit SignalBusyChanged();
  return true;
}

void KeyActionsController::run(const QString& action,
                               std::function<QVariantMap()> work) {
  if (!begin()) {
    // Said, not dropped: a sheet waits for this answer.
    emit SignalFinished(
        action, false,
        {{QStringLiteral("error"),
          tr("Another change is still under way. Try again once it is "
             "done.")},
         {QStringLiteral("reason"), QStringLiteral("busy")}});
    return;
  }
  ++g_running;
  // An engine call that only says it made nothing (a revocation) failed
  // because the person declined its prompt, when they did meanwhile.
  const auto declined = PassphraseBroker::Declined();

  auto detail = QSharedPointer<QVariantMap>::create();
  QPointer<KeyActionsController> self(this);
  auto* task = new Thread::Task(
      [work = std::move(work), detail](const DataObjectPtr&) -> int {
        *detail = work();
        return 0;
      },
      "mobile_key_" + action, TransferParams(),
      [self, action, detail, declined](int, const DataObjectPtr&) {
        --g_running;
        if (detail->value(QStringLiteral("reason")) ==
                QStringLiteral("failed") &&
            PassphraseBroker::Declined() > declined) {
          detail->insert(QStringLiteral("reason"), QStringLiteral("cancelled"));
        }
        // The key list shows a change at once, from the keys the change
        // read again (its database only): never a second read of every
        // database. Here, not on the page: one left meanwhile still made it.
        const auto ok = !detail->contains(QStringLiteral("error"));
        if (ok && ChangesKeys(action)) KeyListController::Reload();
        for (const auto& fingerprint :
             detail->take(QString::fromLatin1(kForget)).toStringList()) {
          Unlock().forget_secret(PassphraseEntryName(fingerprint));
        }
        if (self == nullptr) return;
        self->busy_ = false;
        emit self->SignalBusyChanged();
        emit self->SignalFinished(action, ok, *detail);
      });

  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_GPG)
      ->PostTask(task);
}

}  // namespace GpgFrontend::Mobile
