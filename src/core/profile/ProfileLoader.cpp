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

#include "core/profile/ProfileLoader.h"

#include <QDir>
#include <QUuid>
#include <optional>

#include "core/GFConstants.h"
#include "core/function/AESCryptoHelper.h"
#include "core/function/SettingCatalog.h"
#include "core/profile/ProfileMigration.h"
#include "core/profile/ProfilePackage.h"
#include "core/utils/BuildInfoUtils.h"
#include "plat/common/PlatformEnv.h"

namespace {

/// The secure level at which a pre-split profile sealed its key file with a
/// PIN.
constexpr int kLegacyPinSecureLevel = 3;

/// How long to wait for another process to let go of the lock. The wait exists
/// for the deep restart, which by construction has the outgoing process still
/// alive when the incoming one starts.
constexpr int kLockWaitMs = 5000;

/// Timestamp recorded on a migration rung. Passed into the ladder rather than
/// read inside it, so a run stays reproducible in a test.
auto MigrationTimestamp() -> QString {
  return QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
}

}  // namespace

namespace GpgFrontend {

namespace {

auto FailureFor(ProfileMountStatus status) -> ProfileLoadFailure {
  switch (status) {
    case ProfileMountStatus::kNOT_A_PACKAGE:
      return ProfileLoadFailure::kNOT_A_PACKAGE;
    case ProfileMountStatus::kTOO_NEW:
      return ProfileLoadFailure::kTOO_NEW;
    case ProfileMountStatus::kTAMPERED:
      return ProfileLoadFailure::kPACKAGE_TAMPERED;
    case ProfileMountStatus::kMALFORMED:
      return ProfileLoadFailure::kPACKAGE_MALFORMED;
    case ProfileMountStatus::kNO_PROTECTED_STORAGE:
      return ProfileLoadFailure::kSTORAGE_UNAVAILABLE;
    case ProfileMountStatus::kNO_SPACE:
      return ProfileLoadFailure::kSTORAGE_FULL;
    case ProfileMountStatus::kTOO_LARGE:
      return ProfileLoadFailure::kPACKAGE_TOO_LARGE;
    // The default arm means a status added upstream lands on a generic message
    // rather than failing to compile, so anything that deserves its own must be
    // named above.
    default:
      return ProfileLoadFailure::kMOUNT_FAILED;
  }
}

auto FailureFor(ProfileKeyLoadStatus status) -> ProfileLoadFailure {
  switch (status) {
    case ProfileKeyLoadStatus::kREAD_FAILED:
      return ProfileLoadFailure::kKEY_READ_FAILED;
    case ProfileKeyLoadStatus::kDECRYPT_FAILED:
      return ProfileLoadFailure::kKEY_DECRYPT_FAILED;
    case ProfileKeyLoadStatus::kWRITE_FAILED:
      return ProfileLoadFailure::kKEY_WRITE_FAILED;
    case ProfileKeyLoadStatus::kGENERATE_FAILED:
      return ProfileLoadFailure::kKEY_GENERATE_FAILED;
    case ProfileKeyLoadStatus::kOK:
      break;
  }
  return ProfileLoadFailure::kKEY_READ_FAILED;
}

}  // namespace

auto ProfileLoader::CurrentWrapAccount() -> QString {
  const auto& session = ProfileSession::Instance();
  const auto root = session.Root();

  // canonicalPath() is empty for a directory that does not exist yet, which on
  // a first run would fold every fresh profile onto the same derived name
  const auto canonical = QDir(root).canonicalPath();

  return DeriveAppKeyWrapAccount(
      session.Profile().Kind(), session.Profile().Id(),
      canonical.isEmpty() ? QDir::cleanPath(root) : canonical,
      session.Marker().profile_uuid);
}

auto ProfileLoader::AppKeyProtectionFromApp() -> AppKeyProtection {
  if (qApp == nullptr) return AppKeyProtection::kNONE;
  return AppKeyProtectionFromString(
      qApp->property(kAppPropAppKeyProtection).toString());
}

auto ProfileLoader::AppKeyProtectionDecidedInApp() -> bool {
  if (qApp == nullptr) return false;
  return qApp->property(kAppPropAppKeyProtectionDecided).toBool();
}

void ProfileLoader::SetAppKeyProtectionInApp(AppKeyProtection protection) {
  if (qApp == nullptr) return;
  qApp->setProperty(kAppPropAppKeyProtection,
                    AppKeyProtectionToString(protection));
}

auto ProfileLoader::ApplyProfilePortabilityRule(AppKeyProtection resolved,
                                                bool keychain_allowed)
    -> AppKeyProtection {
  if (!keychain_allowed && resolved == AppKeyProtection::kKEYCHAIN) {
    return AppKeyProtection::kNONE;
  }
  return resolved;
}

auto ProfileLoader::ResolveAppKeyProtection(
    const QVariant& env_protection, const QVariant& env_secure_level,
    const QVariant& env_os_secret_store, const QVariant& user_protection,
    const QVariant& user_secure_level, const QVariant& user_os_secret_store,
    AppKeyProtection fallback, bool* decided) -> AppKeyProtection {
  // Each layer is tried in full — its own key, then the two keys it replaced —
  // before falling through, so a marker that says anything at all about the
  // protection always beats a user setting that says something else.
  const auto layer =
      [](const QVariant& protection, const QVariant& secure_level,
         const QVariant& os_secret_store, AppKeyProtection& out) -> bool {
    // A spelling this build cannot read says nothing: read as "none" it
    // would take the protection off a sealed key.
    if (protection.isValid()) {
      if (auto parsed = ParseAppKeyProtection(protection.toString())) {
        out = *parsed;
        return true;
      }
      LOG_W() << "ignoring an app key protection this build does not know:"
              << protection.toString();
    }
    // A pre-split profile at this level has a PIN-sealed key file, so it has to
    // keep resolving to kPIN or it would fail to open on the next start. Lower
    // levels said nothing about protection and must fall through.
    if (secure_level.isValid() &&
        secure_level.toInt() >= kLegacyPinSecureLevel) {
      out = AppKeyProtection::kPIN;
      return true;
    }
    // An explicit false is an answer, not an absence: it must stop the ladder
    // rather than let a lower layer turn protection back on.
    if (os_secret_store.isValid()) {
      out = os_secret_store.toBool() ? AppKeyProtection::kKEYCHAIN
                                     : AppKeyProtection::kNONE;
      return true;
    }
    return false;
  };

  auto result = AppKeyProtection::kNONE;
  const bool stated =
      layer(env_protection, env_secure_level, env_os_secret_store, result) ||
      layer(user_protection, user_secure_level, user_os_secret_store, result);
  if (decided != nullptr) *decided = stated;
  return stated ? result : fallback;
}

auto ProfileLoader::WrapIntentFor(AppKeyProtection protection, bool decided,
                                  bool key_sealed) -> bool {
  if (protection == AppKeyProtection::kKEYCHAIN) return true;
  return protection == AppKeyProtection::kNONE && !decided && key_sealed;
}

auto ProfileLoader::ActionForWrapStatus(AppKeyWrapStatus status)
    -> AppKeyWrapAction {
  switch (status) {
    case AppKeyWrapStatus::kNOT_WRAPPED:
    case AppKeyWrapStatus::kWRAPPED:
    case AppKeyWrapStatus::kJUST_ENABLED:
    case AppKeyWrapStatus::kJUST_DISABLED:
      return AppKeyWrapAction::kPROCEED;
    case AppKeyWrapStatus::kSTORE_UNAVAILABLE:
      return AppKeyWrapAction::kPROCEED_UNPROTECTED;
    case AppKeyWrapStatus::kSTORE_LOCKED:
      return AppKeyWrapAction::kASK_RETRY;
    case AppKeyWrapStatus::kLOCKED_OUT:
      return AppKeyWrapAction::kOFFER_RESET;
    case AppKeyWrapStatus::kIO_FAILED:
      return AppKeyWrapAction::kFAIL;
  }
  return AppKeyWrapAction::kFAIL;
}

auto ProfileLoaderDelegate::AskRetryLockedStore(
    const AppKeyStoreLockedRequest& /*request*/) -> bool {
  return false;
}

ProfileLoader::ProfileLoader(QSharedPointer<Profile> profile,
                             ProfileLoaderDelegate* delegate)
    : profile_(std::move(profile)), delegate_(delegate) {
  Q_ASSERT(!profile_.isNull());
  Q_ASSERT(delegate_ != nullptr);
}

auto ProfileLoader::acquire_lock() -> bool {
  // The lock root, not the storage root: which directory is locked has to be a
  // pure function of the selection, or two processes that chose their storage
  // differently would each conclude they were the only one holding this
  // package and both write back over the other.
  const auto root = profile_->LockRoot();

  auto result = ProfileLock::Acquire(root, kLockWaitMs);
  if (result.Ok()) return true;

  if (result.status == ProfileLockStatus::kIO_FAILED) {
    delegate_->Report({ProfileLoadFailure::kLOCK_UNAVAILABLE, result.path});
    return false;
  }

  if (!delegate_->ConfirmForceUnlock(result)) {
    // Cancelled, not newly failed: the refusal that was just read said all of
    // this, and reporting it as a fresh problem would put the same sentence in
    // front of the user a second time for having agreed with it.
    delegate_->Report({ProfileLoadFailure::kCANCELLED, root});
    return false;
  }

  // The holder may have quit while the question was up; then it is simply
  // free, and nobody's lock needs removing.
  if (ProfileLock::Acquire(root, 0).Ok()) return true;

  ProfileLock::ForceUnlock(root);
  if (ProfileLock::Acquire(root, 1000).Ok()) return true;

  delegate_->Report({ProfileLoadFailure::kALREADY_OPEN, root});
  return false;
}

auto ProfileLoader::mount_package(int schema_version)
    -> std::optional<ProfileLoadError> {
  auto& packaged = static_cast<PackagedProfile&>(*profile_);

  // The failure is returned rather than reported here, because reporting it
  // shows a dialog and waits for a human — and the storage this attempt claimed
  // should be given back before that, not after.

  // The header first: it is cheap, and it answers "does this need a passphrase"
  // before anybody is asked for one.
  const auto inspection = packaged.Inspect();
  if (inspection.status != ProfileMountStatus::kOK &&
      inspection.status != ProfileMountStatus::kNEEDS_PASSPHRASE) {
    return ProfileLoadError{FailureFor(inspection.status),
                            packaged.PackagePath(), inspection.detail};
  }

  const bool needs_passphrase =
      inspection.status == ProfileMountStatus::kNEEDS_PASSPHRASE;

  ProfileMountContext ctx;
  ctx.schema_version = schema_version;

  bool retry = false;
  while (true) {
    if (needs_passphrase) {
      auto entered =
          delegate_->AskPackagePassphrase(packaged.PackagePath(), retry);
      if (!entered) {
        return ProfileLoadError{ProfileLoadFailure::kCANCELLED,
                                packaged.PackagePath()};
      }
      ctx.passphrase = *entered;
    }

    const auto mounted = packaged.Mount(ctx);
    if (mounted.Ok()) return {};

    // Only a wrong passphrase is worth asking again about; everything else is a
    // property of the file that another attempt cannot change. Gated on the
    // package actually having a passphrase, so the loop can never run without a
    // prompt in it.
    if (mounted.status == ProfileMountStatus::kBAD_PASSPHRASE &&
        needs_passphrase) {
      retry = true;
      continue;
    }

    return ProfileLoadError{
        FailureFor(mounted.status), packaged.PackagePath(), mounted.detail,
        mounted.status == ProfileMountStatus::kTOO_NEW ? mounted.detail
                                                       : QString{}};
  }
}

auto ProfileLoader::Mount(int schema_version) -> bool {
  if (profile_->LockRoot().isEmpty()) {
    delegate_->Report({ProfileLoadFailure::kSELECTION_INVALID});
    return false;
  }

  // The lock comes before the storage, and takes the root into existence on the
  // way — creating an empty directory is not a data write, and a root that does
  // not exist yet cannot be locked.
  if (!acquire_lock()) return false;

  auto* transient = dynamic_cast<TransientProfile*>(profile_.data());
  if (transient != nullptr) {
    // Anything a crashed session left behind, including a stale copy of this
    // package's own root. Cheap, and this is the one moment when nothing else
    // can be holding one.
    SweepTransientProfileRoots(transient->ProfilesRoot(),
                               transient->LockRoot());
  }

  if (profile_->Kind() == ProfileKind::kPACKAGED) {
    // Deliberately not provisioned here. Mount() reads the package's declared
    // size first and then asks, and provisioning eagerly would settle where the
    // session goes -- and how much room it gets -- before anything had been
    // read that could inform either.
    if (const auto error = mount_package(schema_version)) {
      ProfileLock::Release();

      // Nothing was extracted, and both the storage and the anchor were only
      // claimed so that this attempt could be made. Given back before the
      // report, which stops to wait for a human.
      transient->DiscardSessionStorage();

      delegate_->Report(*error);
      return false;
    }
  } else {
    const auto mounted = profile_->Mount({});
    if (!mounted.Ok()) {
      const auto root = profile_->Root();
      ProfileLock::Release();

      // A temporary profile claimed its storage and anchor for this attempt
      // alone, so both go back before the report waits for a human.
      if (transient != nullptr) transient->DiscardSessionStorage();

      delegate_->Report({FailureFor(mounted.status), root, mounted.detail});
      return false;
    }
  }

  auto accessor = profile_->MakeAccessor();
  for (const auto area :
       {ProfileArea::kRoot, ProfileArea::kConfig, ProfileArea::kDataObjects,
        ProfileArea::kSecure, ProfileArea::kLogs, ProfileArea::kModules,
        ProfileArea::kScratch}) {
    // The config area is only made where an INI actually lands in it; an
    // installed root on POSIX writes through the native store and has no
    // directory of its own to make.
    if (area == ProfileArea::kConfig &&
        profile_->SettingsFilePath().isEmpty()) {
      continue;
    }

    // Scratch belongs to a session, not to a profile. Making one in every
    // installed root would leave an empty directory in the user's data folder
    // that nothing ever writes to.
    if (area == ProfileArea::kScratch && !profile_->IsTransient()) continue;
    accessor->Ensure(area);
  }

  session_ = QSharedPointer<ProfileSession>(
      new ProfileSession(profile_, std::move(accessor)));

  // The resolver is pure and never reads a file, but a profile's policy is
  // recorded in its own marker — so it is taken now, once there is a marker to
  // take it from, and subject to whatever the profile's shape forces.
  profile_->ApplyMarkerPolicy(session_->Marker());

  ProfileSession::publish(session_);

  LOG_I() << "profile mounted:" << profile_->Id() << "("
          << ProfileKindToString(profile_->Kind()) << ") at"
          << profile_->Root();
  return true;
}

auto ProfileLoader::run_migrations(int schema_version,
                                   ProfileMigrationStage stage) -> bool {
  const auto path = profile_->MarkerPath();
  const auto marker = ReadProfileMarker(path);

  // A marker that exists but will not parse is treated as absent. A truncated
  // file after a power cut must not brick the application.
  const auto plan =
      PlanProfileMigration(marker.value_or(ProfileMarker{}), marker.has_value(),
                           schema_version, AllProfileMigrationNames());

  if (plan.verdict == ProfileMigrationVerdict::kTOO_NEW ||
      plan.verdict == ProfileMigrationVerdict::kREFUSE) {
    delegate_->Report({plan.verdict == ProfileMigrationVerdict::kTOO_NEW
                           ? ProfileLoadFailure::kTOO_NEW
                           : ProfileLoadFailure::kUPGRADE_REFUSED,
                       path, plan.reason, plan.writer_version});
    return false;
  }

  // No marker: nothing to climb from, but a profile from before markers may
  // hold settings under their old names. Before the identity is stamped.
  if (!marker.has_value() && stage == ProfileMigrationStage::kPRE_KEY) {
    const auto outcome = MigrateUnmarkedProfileSettings();
    if (!outcome.ok) {
      delegate_->Report({ProfileLoadFailure::kUPGRADE_FAILED, path,
                         outcome.detail, "unmarked-profile-settings"});
      return false;
    }
  }

  if (plan.verdict != ProfileMigrationVerdict::kUPGRADE) return true;

  const auto result =
      RunProfileMigration(profile_->Root(), path, plan, stage,
                          profile_->Kind() == ProfileKind::kINSTALLED_ROOT,
                          MigrationTimestamp(), AllProfileMigrations());

  if (!result.ok) {
    delegate_->Report({ProfileLoadFailure::kUPGRADE_FAILED, path, result.detail,
                       result.failed_rung});
    return false;
  }

  session_->reload_marker();
  return true;
}

void ProfileLoader::ensure_identity() {
  if (!session_->Marker().profile_uuid.isEmpty()) return;

  // Minted once and never regenerated: it is what makes deleting a profile and
  // recreating it under the same name a genuinely different identity rather
  // than one that collides with the credential entry the old one left behind.
  // It has to exist before the key file is opened, because the credential
  // account is derived from it.
  bool minted = false;
  session_->UpdateMarker([&minted](ProfileMarker& marker) {
    if (!marker.profile_uuid.isEmpty()) return;
    minted = true;

    marker.profile_uuid =
        QUuid::createUuid().toString(QUuid::WithoutBraces).remove('-');
    marker.created = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    marker.created_by_version = GetProjectVersion();

    if (marker.schema_version == 0) {
      marker.schema_version = GetAppProfileSchemaVersion();
      marker.min_reader_version = GetAppProfileMinReaderSchema();
      marker.profile = GetAppProfileName();
    }
  });
  session_->created_this_run_ = minted;
}

void ProfileLoader::stamp_marker() {
  const auto kind = ProfileKindToString(profile_->Kind());
  const auto id = profile_->Id();
  const auto self_contained = profile_->Policy().self_contained;

  session_->UpdateMarker([&](ProfileMarker& marker) {
    marker.schema_version = GetAppProfileSchemaVersion();
    marker.profile = GetAppProfileName();
    marker.last_writer_version = GetProjectVersion();
    marker.last_writer_stable = IsStableBuild();

    // Only ever raised by a migration that genuinely makes the profile
    // unreadable to older builds; stamping must not quietly raise it.
    if (marker.min_reader_version == 0) {
      marker.min_reader_version = GetAppProfileMinReaderSchema();
    }

    marker.profile_id = id;
    marker.kind = kind;
    marker.self_contained = self_contained;

    // Every process records itself, here rather than in whichever other window
    // happened to launch it — a profile opened straight from a shell with
    // `--profile` was otherwise never recorded as opened at all.
    marker.last_opened = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
  });
}

void ProfileLoader::turn_protection_off() {
  // Back to the platform's default rather than to "none". On the desktop they
  // are the same thing. Where the default is the device keystore there is no
  // setting to turn protection back on, so a "none" written here would hold for
  // good over one start the store could not serve, or one reset; the default
  // has the next start try again, and seal the key once the store answers.
  auto settings = session_->Settings();
  SettingItems::kAppKeyProtection.Write(
      settings, AppKeyProtectionToString(Platform::DefaultAppKeyProtection()));
  settings.sync();

  // The stored setting is only half of it: the Advanced tab, the About dialog
  // and the startup banner all read the property to say what this run is
  // actually using, and one still saying "keychain" over a key file nothing
  // wrapped would offer the user a protection they do not have.
  SetAppKeyProtectionInApp(AppKeyProtection::kNONE);
}

auto ProfileLoader::reset_key_storage() -> bool {
  const auto key_dir = session_->Accessor().PathOf(ProfileArea::kSecure);

  // A driver that holds the secure area in memory has no directory to empty,
  // and ResetKeyStorage() would take the empty path for the current working
  // directory: it would find no app.key there, report success, and tell the
  // user their key was reset when nothing had been touched. No packaged
  // profile reaches here today -- resolve_secret() returns before either call
  // site -- but that is incidental, and a silent false success is the worst
  // shape this could fail in.
  if (key_dir.isEmpty()) {
    LOG_E() << "refusing to reset a key store that has no directory";
    return false;
  }

  if (!ProfileSecureKeyManager::ResetKeyStorage(key_dir)) return false;

  if (auto* store = GetSystemSecretStore(); store != nullptr) {
    // this profile's own entry, not the shared one: resetting one profile's key
    // must not strip the protection from every other profile
    store->Remove(CurrentWrapAccount());
  }

  turn_protection_off();

  qWarning() << "the profile secure key was reset at the user's request";
  delegate_->Note(ProfileLoadNotice::kKEY_WAS_RESET, key_dir);
  return true;
}

auto ProfileLoader::resolve_secret(AppKeyProtection protection, bool decided,
                                   GFBuffer& pin, GFBuffer& wrap) -> bool {
  const auto key_path =
      session_->Accessor().PathOf(ProfileArea::kSecure, kProfileRootKeyName);

  // A temporary profile has no secret at all. Its key is made fresh, held only
  // in this process's memory, and destroyed with it, so there is nothing to
  // ask for and nothing that could be kept anywhere to resolve one from.
  if (profile_->Kind() == ProfileKind::kEPHEMERAL) return true;

  // A packaged profile has exactly one secret. The passphrase that opened the
  // package is also what seals the key inside it, so there is nothing to ask
  // for and nothing to resolve from the settings.
  //
  // Which of the two forms the key is in is read from the file rather than
  // assumed, exactly as ResolveWrapSecret() does below: an unprotected package
  // unpacks a plaintext key, and a session whose protection was turned off
  // while it was open comes back plaintext too. Handing a passphrase to a
  // plaintext file would fail to open a key that is sitting right there.
  if (profile_->Kind() == ProfileKind::kPACKAGED) {
    const auto stored =
        session_->Accessor().Read(ProfileArea::kSecure, kProfileRootKeyName);
    if (stored && AESCryptoHelper::IsEncryptedBuffer(*stored)) {
      pin = static_cast<PackagedProfile&>(*profile_).Passphrase();
    }
    return true;
  }

  if (protection != AppKeyProtection::kPIN) {
    // A key in the clear where the keychain was asked for is about to be
    // sealed with it as it stands. Not before it is shown to be this
    // profile's own: one that opens none of the stored objects was put there
    // by somebody else, and sealing it would make it ours.
    if (protection == AppKeyProtection::kKEYCHAIN &&
        !plaintext_key_is_ours(key_path)) {
      return false;
    }

    // Only a stated "none" takes the protection off a sealed key. A default
    // one -- nothing set, or nothing this build could read -- keeps it sealed
    // and opens it with its secret: the protection the file really has.
    const auto stored =
        session_->Accessor().Read(ProfileArea::kSecure, kProfileRootKeyName);
    const bool intent =
        WrapIntentFor(protection, decided,
                      stored && AESCryptoHelper::IsEncryptedBuffer(*stored));
    const bool keep_sealed = intent && protection == AppKeyProtection::kNONE;

    AppKeyStoreLockedRequest locked;
    while (true) {
      const auto result = ProfileSecureKeyManager::ResolveWrapSecret(
          key_path, GetSystemSecretStore(), intent, CurrentWrapAccount());

      switch (ActionForWrapStatus(result.status)) {
        case AppKeyWrapAction::kPROCEED:
          wrap = result.secret;
          if (keep_sealed && result.status == AppKeyWrapStatus::kWRAPPED) {
            record_protection(AppKeyProtection::kKEYCHAIN);
          }
          return true;

        case AppKeyWrapAction::kPROCEED_UNPROTECTED:
          // Turn the preference back off rather than retrying, and failing, at
          // every launch. The key stays exactly as it was, just unprotected.
          turn_protection_off();
          delegate_->Note(ProfileLoadNotice::kKEYCHAIN_UNAVAILABLE,
                          result.detail);
          return true;

        case AppKeyWrapAction::kASK_RETRY:
          // The store could not answer, which says nothing about whether the
          // secret is still there. A reset is never offered from here: it
          // would destroy a key that unlocking the device opens.
          locked.device_locked = result.device_locked;
          locked.detail = result.detail;
          if (delegate_->AskRetryLockedStore(locked)) {
            ++locked.attempts;
            continue;
          }
          delegate_->Report(
              {ProfileLoadFailure::kKEY_STORE_LOCKED, key_path, result.detail});
          return false;

        case AppKeyWrapAction::kFAIL:
          delegate_->Report(
              {ProfileLoadFailure::kKEY_IO_FAILED, result.detail});
          return false;

        case AppKeyWrapAction::kOFFER_RESET:
          // The file may be sealed with a PIN after all: a change of
          // protection interrupted between rewriting the key file and storing
          // the setting leaves exactly this, and nothing in the file says
          // which secret sealed it. Asked before the reset, never after.
          if (const auto pin_outcome = try_pin_instead(key_path, pin)) {
            return *pin_outcome;
          }

          // Never reset on the user's behalf: resetting is unrecoverable,
          // whereas quitting costs nothing and lets them unlock the keychain
          // and retry.
          if (!delegate_->ConfirmKeyReset(
                  ProfileKeyResetReason::kKEYCHAIN_SECRET_LOST)) {
            delegate_->Report(
                {ProfileLoadFailure::kKEY_LOCKED_OUT, key_path, result.detail});
            return false;
          }
          if (!reset_key_storage()) {
            delegate_->Report({ProfileLoadFailure::kKEY_IO_FAILED, key_path});
            return false;
          }
          return true;
      }
      return false;
    }
  }

  // A PIN: trial-unseal it here rather than leaving it to the key loader,
  // because once inside the loader a mistyped PIN and a corrupted key file are
  // indistinguishable — and that turns the first into a refusal to launch.
  AppKeyPinRequest request;
  request.key_path = key_path;

  // Asked of the storage, not of a path: a driver holding the secure area in
  // memory has no path, and the empty one it answers never exists.
  if (!session_->Accessor().Exists(ProfileArea::kSecure, kProfileRootKeyName)) {
    // A fresh profile that opted into a PIN before a key existed: collect it
    // once and use it to seal the key about to be generated.
    request.creating = true;
    while (true) {
      const auto answer = delegate_->AskAppKeyPin(request);
      if (answer.action == AppKeyPinAnswer::Action::kRetry) continue;
      if (answer.action != AppKeyPinAnswer::Action::kUsePin) {
        delegate_->Report({ProfileLoadFailure::kCANCELLED, key_path});
        return false;
      }
      // Every interface asks for kMinSecretLength characters; one that
      // sends fewer bytes than that is asked again, never taken.
      if (answer.pin.Size() < static_cast<size_t>(kMinSecretLength)) {
        ++request.failures;
        continue;
      }
      pin = answer.pin;
      return true;
    }
  }

  auto on_disk =
      session_->Accessor().Read(ProfileArea::kSecure, kProfileRootKeyName);
  if (!on_disk) {
    // The file exists but will not read: an unlock loop can only repeat, so say
    // what is actually wrong and stop.
    delegate_->Report({ProfileLoadFailure::kKEY_READ_FAILED, key_path});
    return false;
  }

  if (!AESCryptoHelper::IsEncryptedBuffer(*on_disk)) {
    // The setting and the file disagree — a crashed transition or a hand-edited
    // ini. The key is intact, so proceed unprotected rather than refusing --
    // once it is shown to be this profile's own. A key that opens none of the
    // stored objects was put there by somebody else.
    if (!plaintext_key_is_ours(key_path)) return false;

    turn_protection_off();
    delegate_->Note(ProfileLoadNotice::kPIN_SET_BUT_KEY_PLAINTEXT, key_path);
    return true;
  }

  // Sealed, but perhaps by the keychain: a change from a PIN to the keychain
  // interrupted before the setting was stored leaves the file sealed with the
  // keychain's secret and the setting still saying PIN, and no PIN would ever
  // open it. Cheap to find out, and it asks the user nothing.
  if (auto secret = keychain_secret_for(*on_disk)) {
    wrap = *secret;
    record_protection(AppKeyProtection::kKEYCHAIN);
    return true;
  }

  switch (AskPinUntilUnsealed(*delegate_, request, *on_disk, pin)) {
    case PinUnlockOutcome::kOPENED:
      return true;

    case PinUnlockOutcome::kQUIT:
      delegate_->Report({ProfileLoadFailure::kCANCELLED, key_path});
      return false;

    case PinUnlockOutcome::kRESET:
      // Already confirmed with the user by the delegate; a reset key file
      // proceeds with no PIN onto freshly generated material.
      if (!reset_key_storage()) {
        delegate_->Report({ProfileLoadFailure::kKEY_IO_FAILED, key_path});
        return false;
      }
      return true;
  }
  return false;
}

auto ProfileLoader::AskPinUntilUnsealed(ProfileLoaderDelegate& delegate,
                                        AppKeyPinRequest& request,
                                        const GFBuffer& sealed, GFBuffer& pin)
    -> PinUnlockOutcome {
  // A locked keyring has a lockout; a PIN does not, so there is nothing to be
  // gained by capping attempts — only the user's own patience limits them.
  while (true) {
    const auto answer = delegate.AskAppKeyPin(request);

    switch (answer.action) {
      case AppKeyPinAnswer::Action::kQuit:
        return PinUnlockOutcome::kQUIT;

      case AppKeyPinAnswer::Action::kResetKey:
        return PinUnlockOutcome::kRESET;

      case AppKeyPinAnswer::Action::kRetry:
        // Backed out of a reset: the same question again, and no PIN was
        // typed, so nothing to count.
        continue;

      case AppKeyPinAnswer::Action::kUsePin:
        // An empty PIN is never tried: with no secret at all there is nothing
        // to unseal with, and the key file must never be taken as it stands.
        // Only empty, not short: kMinSecretLength applies to a PIN being
        // chosen, and a profile from before it may still have a shorter one.
        if (!answer.pin.Empty() &&
            ProfileSecureKeyManager::UnsealKey(answer.pin, {}, sealed)) {
          pin = answer.pin;
          return PinUnlockOutcome::kOPENED;
        }
        ++request.failures;
        continue;
    }
  }
}

void ProfileLoader::record_protection(AppKeyProtection protection) {
  auto settings = session_->Settings();
  SettingItems::kAppKeyProtection.Write(settings,
                                        AppKeyProtectionToString(protection));
  settings.sync();
  SetAppKeyProtectionInApp(protection);
  LOG_W() << "the stored key protection disagreed with the key file; it now "
             "says"
          << AppKeyProtectionToString(protection);
}

auto ProfileLoader::plaintext_key_is_ours(const QString& key_path) -> bool {
  const auto stored =
      session_->Accessor().Read(ProfileArea::kSecure, kProfileRootKeyName);
  if (!stored || AESCryptoHelper::IsEncryptedBuffer(*stored)) return true;

  if (ProfileSecureKeyManager::KeyOpensStoredObjects(session_->Accessor(),
                                                     *stored)) {
    return true;
  }

  LOG_E() << "the key file is in the clear and opens none of this profile's "
             "stored objects; refusing to adopt it:"
          << key_path;
  delegate_->Report({ProfileLoadFailure::kKEY_LOCKED_OUT, key_path,
                     "the key file is not the one this profile's data was "
                     "sealed with"});
  return false;
}

auto ProfileLoader::keychain_secret_for(const GFBuffer& sealed)
    -> std::optional<GFBuffer> {
  if (!profile_->AllowsSystemKeychain()) return std::nullopt;

  auto* store = GetSystemSecretStore();
  if (store == nullptr) return std::nullopt;

  const auto account = CurrentWrapAccount();
  if (account.isEmpty()) return std::nullopt;

  auto read = store->ReadDetailed(account);
  if (read.status != SecretReadStatus::kOK || !read.secret) {
    return std::nullopt;
  }
  if (!ProfileSecureKeyManager::UnsealKey({}, *read.secret, sealed)) {
    return std::nullopt;
  }
  return read.secret;
}

auto ProfileLoader::try_pin_instead(const QString& key_path, GFBuffer& pin)
    -> std::optional<bool> {
  const auto stored =
      session_->Accessor().Read(ProfileArea::kSecure, kProfileRootKeyName);
  if (!stored || !AESCryptoHelper::IsEncryptedBuffer(*stored)) {
    return std::nullopt;
  }
  if (!delegate_->OfferPinForSealedKey()) return std::nullopt;

  AppKeyPinRequest request;
  request.key_path = key_path;

  switch (AskPinUntilUnsealed(*delegate_, request, *stored, pin)) {
    case PinUnlockOutcome::kOPENED:
      record_protection(AppKeyProtection::kPIN);
      return true;

    case PinUnlockOutcome::kQUIT:
      delegate_->Report({ProfileLoadFailure::kCANCELLED, key_path});
      return false;

    case PinUnlockOutcome::kRESET:
      if (!reset_key_storage()) {
        delegate_->Report({ProfileLoadFailure::kKEY_IO_FAILED, key_path});
        return false;
      }
      return true;
  }
  return false;
}

auto ProfileLoaderDelegate::OfferPinForSealedKey() -> bool { return false; }

auto ProfileLoader::Open(int schema_version, bool rotation_requested) -> bool {
  Q_ASSERT(!session_.isNull());

  // The compatibility decision comes first and is pure: an incompatible profile
  // is not written to at all — not the marker, not a timestamp, not a
  // directory. A profile written by a newer build has to survive being opened
  // by an older one exactly as it was, or looking at it is what corrupts it.
  if (!run_migrations(schema_version, ProfileMigrationStage::kPRE_KEY)) {
    return false;
  }

  // After the gate, before the key: the credential account is derived from the
  // profile uuid, so the uuid has to exist by the time the key file is opened.
  ensure_identity();

  // Before the secret: a missing key file otherwise means "create one", which
  // for a PIN would even ask the user to choose a new PIN, and the fresh key
  // would quietly orphan every stored object. Quitting leaves the old data
  // intact, so the key file can be restored from a backup and the start
  // retried.
  if (ProfileSecureKeyManager::WouldOrphanSealedData(session_->Accessor()) &&
      !delegate_->ConfirmKeyReset(ProfileKeyResetReason::kKEY_FILE_MISSING)) {
    delegate_->Report(
        {ProfileLoadFailure::kKEY_LOCKED_OUT,
         session_->Accessor().PathOf(ProfileArea::kSecure,
                                     kProfileRootKeyName)});
    return false;
  }

  const auto in_app = AppKeyProtectionFromApp();
  const auto protection =
      ApplyProfilePortabilityRule(in_app, profile_->AllowsSystemKeychain());

  // The portability rule is a decision too: a profile that travels may not
  // keep a key the credential store sealed.
  const bool decided = AppKeyProtectionDecidedInApp() || protection != in_app;

  // The three backends are mutually exclusive and stay distinct because their
  // secrets are not alike: a PIN is low entropy and is stretched with Argon2id,
  // while the credential store's secret is 32 random bytes and uses a fast
  // derivation. Whichever is in use fills exactly one of the two slots below.
  GFBuffer pin;
  GFBuffer wrap;
  if (!resolve_secret(protection, decided, pin, wrap)) return false;

  auto keys =
      QSharedPointer<ProfileSecureKeyManager>::create(profile_->MakeAccessor());

  // The security level asks; the profile has the last word. A packaged profile
  // would write a rotated key into storage this process deletes on the way out.
  const auto result = keys->Load(
      pin, wrap, rotation_requested && profile_->AllowsKeyRotation());
  if (!result.Ok()) {
    delegate_->Report({FailureFor(result.status), result.detail});
    return false;
  }

  // While the PIN that a pre-split profile derived its object IDs from is
  // still known: once it changes, an object left under the old ID has lost its
  // key. Nothing else is writing objects yet.
  keys->RefileLegacyObjects();

  session_->attach_keys(std::move(keys));

  // The rungs that could not run earlier: everything under data_objs/ is sealed
  // and only decrypts now. Before the stamp, so the stamp records a profile
  // that really is at the version it claims.
  if (!run_migrations(schema_version, ProfileMigrationStage::kPOST_KEY)) {
    return false;
  }

  // Only now: claiming a profile this build could not open would stamp our
  // version onto data we never successfully read.
  stamp_marker();
  return true;
}

}  // namespace GpgFrontend
