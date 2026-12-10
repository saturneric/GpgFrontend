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

#include "core/profile/Profile.h"

#include "core/function/AESCryptoHelper.h"
#include "core/function/GFBufferFactory.h"
#include "core/function/SettingCatalog.h"
#include "core/profile/ProfilePackage.h"
#include "core/profile/ProfileRegistry.h"
#include "core/profile/ProfileSecureKeyManager.h"
#include "core/profile/ProtectedFsProfileAccessor.h"
#include "core/utils/BuildInfoUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/IOUtils.h"
#include "plat/common/PlatformEnv.h"

namespace GpgFrontend {

namespace {

/// The stored tokens. Unchanged from what every existing profile.json holds.
constexpr auto kTokenInstalledRoot = "classic";
constexpr auto kTokenPortableRoot = "portable";
constexpr auto kTokenPersist = "named";
constexpr auto kTokenPackaged = "package_linked";
constexpr auto kTokenEphemeral = "ephemeral";

/// What a temporary profile asks its storage for. It starts empty and only
/// ever holds a keyring and a session's worth of files; asking for more would
/// only push it off a small tmpfs onto storage that is left readable.
constexpr qint64 kEphemeralStorageBudget = 64LL * 1024 * 1024;

auto MountStatusFor(ProfilePackageReadStatus status) -> ProfileMountStatus {
  switch (status) {
    case ProfilePackageReadStatus::kOK:
      return ProfileMountStatus::kOK;
    case ProfilePackageReadStatus::kNOT_A_PACKAGE:
      return ProfileMountStatus::kNOT_A_PACKAGE;
    case ProfilePackageReadStatus::kTOO_NEW:
      return ProfileMountStatus::kTOO_NEW;
    case ProfilePackageReadStatus::kBAD_PASSPHRASE:
      return ProfileMountStatus::kBAD_PASSPHRASE;
    case ProfilePackageReadStatus::kTAMPERED:
      return ProfileMountStatus::kTAMPERED;
    case ProfilePackageReadStatus::kMALFORMED:
      return ProfileMountStatus::kMALFORMED;
    case ProfilePackageReadStatus::kNO_SPACE:
      return ProfileMountStatus::kNO_SPACE;
    case ProfilePackageReadStatus::kTOO_LARGE:
      return ProfileMountStatus::kTOO_LARGE;
    case ProfilePackageReadStatus::kIO_FAILED:
      return ProfileMountStatus::kIO_FAILED;
  }
  // Not dead code, and not a safety net either: the trailing return means a
  // status added upstream lands here silently rather than failing to compile,
  // so anything new must be added above deliberately.
  return ProfileMountStatus::kIO_FAILED;
}

}  // namespace

auto ProfileKindToString(ProfileKind kind) -> QString {
  switch (kind) {
    case ProfileKind::kINSTALLED_ROOT:
      return kTokenInstalledRoot;
    case ProfileKind::kPORTABLE_ROOT:
      return kTokenPortableRoot;
    case ProfileKind::kPERSIST:
      return kTokenPersist;
    case ProfileKind::kPACKAGED:
      return kTokenPackaged;
    case ProfileKind::kEPHEMERAL:
      return kTokenEphemeral;
  }
  return kTokenInstalledRoot;
}

auto ProfileKindFromString(const QString &s) -> ProfileKind {
  if (s == kTokenPortableRoot) return ProfileKind::kPORTABLE_ROOT;
  if (s == kTokenPersist) return ProfileKind::kPERSIST;
  if (s == kTokenPackaged) return ProfileKind::kPACKAGED;
  if (s == kTokenEphemeral) return ProfileKind::kEPHEMERAL;
  return ProfileKind::kINSTALLED_ROOT;
}

auto Profile::DisplayName() const -> QString { return Id(); }

void Profile::ApplyMarkerPolicy(const ProfileMarker &marker) {
  policy_.self_contained = marker.self_contained;
}

void Profile::Unmount(ProfileUnmountMode /*mode*/) {}

auto Profile::IsTransient() const -> bool { return false; }

auto Profile::AllowsSystemKeychain() const -> bool { return true; }

auto Profile::AllowsKeyRotation() const -> bool { return true; }

auto Profile::IsRegistrable() const -> bool { return false; }

auto Profile::SettingsFilePath() const -> QString {
  return Root() + "/config/config.ini";
}

auto Profile::LockRoot() const -> QString { return Root(); }

auto Profile::MakeAccessor() const -> QSharedPointer<ProfileAccessor> {
  return QSharedPointer<FsProfileAccessor>::create(Root(), SettingsFilePath());
}

auto Profile::MarkerPath() const -> QString {
  return ProfileMarkerPathFor(Root());
}

auto UnpackagedProfile::Mount(const ProfileMountContext & /*ctx*/)
    -> ProfileMountResult {
  // Already unpacked by definition; making the root exist is the whole job.
  // The individual areas are provisioned by the accessor, which is the thing
  // that knows what they are called.
  if (root_.isEmpty()) {
    return {ProfileMountStatus::kIO_FAILED, "this profile has no location"};
  }

  if (!QDir(root_).exists() && !QDir(root_).mkpath(".")) {
    return {ProfileMountStatus::kIO_FAILED, root_};
  }

  return {};
}

auto RootProfile::ProfilesDir() const -> QString { return root_ + "/profiles"; }

auto RootProfile::IsRegistrable() const -> bool { return false; }

InstalledRootProfile::InstalledRootProfile(QString root)
    : RootProfile(std::move(root)) {}

auto InstalledRootProfile::Kind() const -> ProfileKind {
  return ProfileKind::kINSTALLED_ROOT;
}

auto InstalledRootProfile::Id() const -> QString { return kTokenInstalledRoot; }

auto InstalledRootProfile::SettingsFilePath() const -> QString {
  // Where the platform keeps it. Empty, almost everywhere, is the one profile
  // that keeps Qt's native store, keyed by the organization and application
  // name set in GpgFrontendApplication's constructor. Every existing
  // installation's settings are already there; migrating them would silently
  // orphan all of them.
  return Platform::InstalledSettingsFilePath();
}

auto InstalledRootProfile::LaunchArguments() const -> QStringList { return {}; }

PortableRootProfile::PortableRootProfile(QString root)
    : RootProfile(std::move(root)) {
  policy_.self_contained = true;
}

auto PortableRootProfile::Kind() const -> ProfileKind {
  return ProfileKind::kPORTABLE_ROOT;
}

auto PortableRootProfile::Id() const -> QString { return kTokenPortableRoot; }

auto PortableRootProfile::AllowsSystemKeychain() const -> bool {
  // A portable directory exists to be plugged into another computer, and a key
  // wrapped with this one's credential store cannot be opened there.
  return false;
}

auto PortableRootProfile::LaunchArguments() const -> QStringList { return {}; }

void PortableRootProfile::ApplyMarkerPolicy(const ProfileMarker & /*marker*/) {
  // Deliberately ignored: for this shape the location is the decision, and a
  // marker saying otherwise came from a profile that was copied here.
}

PersistProfile::PersistProfile(QString id, QString root)
    : UnpackagedProfile(std::move(root)), id_(std::move(id)) {}

auto PersistProfile::Kind() const -> ProfileKind {
  return ProfileKind::kPERSIST;
}

auto PersistProfile::Id() const -> QString { return id_; }

auto PersistProfile::IsRegistrable() const -> bool { return true; }

auto PersistProfile::AllowsSystemKeychain() const -> bool {
  // A portable build keeps its named profiles in the portable directory, so
  // they travel to the next computer with it exactly as its root profile does,
  // and a key sealed with this one's credential store cannot be opened there.
  return !IsPortableBuild();
}

auto PersistProfile::LaunchArguments() const -> QStringList {
  return {"--profile", id_};
}

TransientProfile::TransientProfile(QString profiles_root, QString anchor)
    : profiles_root_(std::move(profiles_root)), anchor_(std::move(anchor)) {
  id_ = QFileInfo(anchor_).fileName();
}

auto TransientProfile::Id() const -> QString { return id_; }

auto TransientProfile::LockRoot() const -> QString { return anchor_; }

auto TransientProfile::MakeAccessor() const -> QSharedPointer<ProfileAccessor> {
  // The one place where a transient session's storage is decided. Cached
  // rather than rebuilt, because the loader asks for an accessor more than once
  // and every caller has to be handed the same storage — and because probing
  // twice could answer differently the second time.
  if (!storage_.isNull() || storage_refused_) return storage_;

  ProfileAccessorSpec spec;
  spec.digest = QFileInfo(anchor_).fileName();
  spec.anchor = anchor_;
  spec.policy = ResolveProfileStoragePolicy();
  spec.budget_bytes = StorageBudgetBytes();

  // The digest is the anchor's directory name, which is dot-prefixed so that
  // the profiles-folder scan skips it. Inside another base that leading dot
  // would only hide the session from the sweep that has to find it.
  while (spec.digest.startsWith('.')) spec.digest.remove(0, 1);

  auto result = MakeProfileAccessorFor(spec);
  storage_rejections_ = result.rejections;

  if (result.accessor.isNull()) {
    // Remembered, so that a second ask does not re-probe and does not report
    // the same refusal twice.
    storage_refused_ = true;
    return storage_;
  }

  storage_anchor_state_ = result.anchor_state;
  storage_ = result.accessor;
  return storage_;
}

auto TransientProfile::ProvisionStorage() -> ProfileMountResult {
  if (anchor_.isEmpty()) {
    return {ProfileMountStatus::kIO_FAILED,
            "there is nowhere to open this profile"};
  }

  auto storage = MakeAccessor();
  if (storage.isNull()) {
    // Every reason, verbatim: which candidate was passed over and why is the
    // only part of this a user can act on.
    return {ProfileMountStatus::kNO_PROTECTED_STORAGE,
            storage_rejections_.join("\n")};
  }

  // Before anything is written into it, never after: the anchor is the only
  // thing that knows where this session's tree went, and a process that dies
  // between provisioning and recording it strands that tree somewhere no later
  // sweep would think to look.
  //
  // Taken from the factory rather than from the accessor. The accessor may be
  // wrapped -- a driver that holds an area in memory is still a
  // ProfileAccessor -- and a cast to the concrete type would silently return
  // null and skip this, which is exactly the failure the pointer exists to
  // prevent.
  if (!storage_anchor_state_.isEmpty() &&
      !WriteSessionPointer(anchor_, storage_anchor_state_)) {
    LOG_W() << "could not record where this session's storage went:" << anchor_;
  }
  return {};
}

void TransientProfile::DiscardSessionStorage() {
  bool storage_gone = true;
  if (storage_) {
    const auto root = storage_->PathOf(ProfileArea::kRoot);
    storage_->Release(ProfileStorageRelease::kSCRUB);
    storage_gone = root.isEmpty() || !QFileInfo::exists(root);
  }
  storage_.reset();

  if (anchor_.isEmpty()) return;

  // Kept while the tree is still there: the anchor holds the only record of
  // where it went, and without it no later sweep would come back for what may
  // be an unpacked copy of somebody's keys.
  if (!storage_gone) {
    LOG_W() << "session storage could not be removed; its anchor is kept for "
               "a later sweep:"
            << anchor_;
    return;
  }

  // The anchor was made only so that it could be locked. Leaving it behind
  // would litter the profiles folder with one empty directory per session that
  // failed to open, and the sweep deliberately ignores those.
  RemoveTreeWithoutFollowingLinks(anchor_);
}

auto TransientProfile::Root() const -> QString {
  // Empty until storage has been provisioned, and deliberately so: where a
  // session's tree lives is chosen, not derived, and anything that assumed
  // otherwise should fail loudly here rather than quietly read the anchor.
  return storage_.isNull() ? QString{} : storage_->PathOf(ProfileArea::kRoot);
}

auto TransientProfile::IsTransient() const -> bool { return true; }

auto TransientProfile::AllowsSystemKeychain() const -> bool {
  // A session leaves nothing on this machine to come back to, and a packaged
  // one is inside a file that was written to be carried somewhere else, quite
  // possibly to an operating system where "the system credential store" is not
  // the same thing and often is not anything at all.
  return false;
}

auto TransientProfile::AllowsKeyRotation() const -> bool {
  // A rotated key would be written into storage this process deletes on the
  // way out, taking everything it had encrypted with it.
  return false;
}

auto TransientProfile::IsRegistrable() const -> bool { return false; }

void TransientProfile::Unmount(ProfileUnmountMode mode) {
  if (!mounted_) return;

  // Whatever the mode: the tree holds the profile's key material and must not
  // survive the process that made it. Writing a package session back to the
  // file it came from happens before this, and belongs to the application —
  // it needs the resident key and the live settings, which a profile has no
  // business reaching for.
  //
  // A forced unmount runs from the shutdown watchdog's thread against a
  // deadline, so it gets the cheap destruction rather than the thorough one.
  if (storage_) {
    storage_->Release(mode == ProfileUnmountMode::kFORCED
                          ? ProfileStorageRelease::kFAST
                          : ProfileStorageRelease::kSCRUB);
  }
  mounted_ = false;
}

// Derived from the package's own path rather than minted at random, so the
// anchor is known before anything is extracted — which is what lets the loader
// take the profile lock first, and lets a second window work out for itself
// that this very package is already open.
PackagedProfile::PackagedProfile(QString package_path,
                                 const QString &profiles_root)
    : TransientProfile(profiles_root,
                       ProfileSessionRoot(profiles_root, package_path)),
      package_path_(std::move(package_path)) {}

auto PackagedProfile::StorageBudgetBytes() const -> qint64 {
  // The size the package declares, when it declares one. Mount() peeks the
  // manifest before asking for storage precisely so that this is not a guess:
  // sizing from the *compressed* file hands a profile that compressed well a
  // storage too small to open in, which surfaces part way through unpacking or,
  // worse, at the close that has to write it back.
  //
  // Zero for a package written before the field existed, which is the case the
  // heuristic still covers.
  return ProfileStorageBudget(QFileInfo(package_path_).size(), declared_bytes_);
}

auto PackagedProfile::Kind() const -> ProfileKind {
  return ProfileKind::kPACKAGED;
}

auto PackagedProfile::DisplayName() const -> QString {
  if (!manifest_.display_name.isEmpty()) return manifest_.display_name;
  return QFileInfo(package_path_).completeBaseName();
}

auto PackagedProfile::LaunchArguments() const -> QStringList {
  return {package_path_};
}

auto PackagedProfile::Protection() const -> ProfilePackageProtection {
  return protection_;
}

auto PackagedProfile::Manifest() const -> const ProfilePackageManifest & {
  return manifest_;
}

auto PackagedProfile::Inspect() -> ProfileMountResult {
  const auto inspection = InspectProfilePackage(package_path_);
  if (!inspection.Ok()) {
    return {MountStatusFor(inspection.status), inspection.detail};
  }

  protection_ = inspection.header.protection;
  inspected_ = true;

  if (protection_ == ProfilePackageProtection::kPIN) {
    return {ProfileMountStatus::kNEEDS_PASSPHRASE, package_path_};
  }
  return {};
}

auto PackagedProfile::Mount(const ProfileMountContext &ctx)
    -> ProfileMountResult {
  if (!inspected_) {
    if (const auto inspection = Inspect();
        inspection.status != ProfileMountStatus::kOK &&
        inspection.status != ProfileMountStatus::kNEEDS_PASSPHRASE) {
      return inspection;
    }
  }

  // Ask the package how big it is before asking for anywhere to put it. This
  // is the only window in which the answer can matter: storage has to exist
  // before there is anywhere to unpack into, so a size learned afterwards would
  // arrive too late to size it.
  //
  // Best effort by design. A package that will not describe itself here is not
  // refused -- it may be one written before the field existed, and it may
  // simply be a wrong passphrase, which the real open below reports properly.
  if (declared_bytes_ == 0 && Root().isEmpty()) {
    const auto peeked =
        PeekProfilePackageManifest(package_path_, ctx.passphrase);
    if (peeked.Ok()) declared_bytes_ = peeked.manifest.uncompressed_bytes;

    // The one answer worth acting on here. Provisioned now, the storage would
    // be kept, sized by the guess, for the right passphrase that follows, and
    // that one would never get to peek.
    if (peeked.status == ProfilePackageReadStatus::kBAD_PASSPHRASE) {
      return {ProfileMountStatus::kBAD_PASSPHRASE, peeked.detail};
    }
  }

  // The storage is what decides where the tree may be unpacked, so it has to
  // exist before there is anywhere to unpack into.
  if (auto provisioned = ProvisionStorage(); !provisioned.Ok()) {
    return provisioned;
  }
  auto storage = MakeAccessor();

  const auto opened =
      OpenPackageSession(package_path_, *storage, ctx.passphrase,
                         ctx.schema_version, declared_bytes_);
  if (!opened.Ok()) {
    return {MountStatusFor(opened.status), opened.detail};
  }

  manifest_ = opened.manifest;
  passphrase_ = ctx.passphrase;
  policy_.self_contained = manifest_.self_contained;
  mounted_ = true;

  if (const auto error = seal_extracted_key(); !error.isEmpty()) {
    // The tree holds an unprotected copy of the profile's key and we could not
    // protect it, so it does not get to exist.
    Unmount(ProfileUnmountMode::kNORMAL);
    return {ProfileMountStatus::kIO_FAILED, error};
  }

  return {};
}

auto PackagedProfile::seal_extracted_key() -> QString {
  // A package carries its key unprotected — the package's own passphrase is
  // what protected it. Inside the session that passphrase is still the only
  // secret in play, so the stored form is sealed with it rather than left as
  // plaintext for as long as the window is open.
  //
  // The alternative was a second secret, which would be a second thing to
  // forget, and this way the user is asked exactly once.
  //
  // Through the accessor rather than by path: the driver may hold this area in
  // memory, in which case there is no file here and never was. What this
  // decides is the *stored form* — what init_root_key() will Read() and hand
  // to UnsealKey() — not whether anything on a disk needs erasing.
  auto storage = MakeAccessor();
  if (storage.isNull()) return "the profile's key has nowhere to live";

  auto stored = storage->Read(ProfileArea::kSecure, kProfileRootKeyName);
  if (!stored) return "the profile's key could not be read";

  const bool wanted = protection_ == ProfilePackageProtection::kPIN;
  const bool sealed = AESCryptoHelper::IsEncryptedBuffer(*stored);

  // Idempotent: what is already in the right form is left exactly as it is.
  if (wanted == sealed) {
    record_key_protection(wanted);
    return {};
  }

  // Only one direction is reachable — a package always unpacks a plaintext
  // key — and unsealing one here would mean writing a plaintext key out.
  if (!wanted) return {};

  auto protect = ProfileSecureKeyManager::SealKey(passphrase_, {}, *stored);
  if (!protect) return "the profile's key could not be protected";

  // Proven to open before it replaces the only copy of the key: this is a copy
  // of key material, and a sealed file nothing can unseal is the same as no key
  // at all.
  auto proof = ProfileSecureKeyManager::UnsealKey(passphrase_, {}, *protect);
  if (!proof || *proof != *stored) {
    return "the profile's key did not survive being protected";
  }

  if (!storage->Write(ProfileArea::kSecure, kProfileRootKeyName, *protect)) {
    return "the profile's key could not be written";
  }

  record_key_protection(true);
  return {};
}

void PackagedProfile::record_key_protection(bool pin) {
  // The setting has to agree with the file, or the next thing to read it
  // resolves a protection the key on disk does not have. AdoptExtractedProfile
  // writes "none" for the import path, where a local copy deliberately does not
  // inherit the package's passphrase; a session does.
  auto settings = MakeAccessor()->Settings();
  SettingItems::kAppKeyProtection.Write(
      settings, AppKeyProtectionToString(pin ? AppKeyProtection::kPIN
                                             : AppKeyProtection::kNONE));
  settings.sync();
}

auto PackagedProfile::WriteBackRequest() const -> ProfileExportRequest {
  ProfileExportRequest request;
  request.profile_root = Root();

  // Staged inside this session's own storage. The staging tree is a full
  // plaintext copy of the profile *including an unprotected application key*,
  // and putting that in the profiles folder would undo, at the last moment,
  // exactly what opening the package in protected storage was for.
  request.dest_path = package_path_;
  request.include_workspace = manifest_.workspace_included;
  request.protection = protection_;
  request.passphrase = passphrase_;

  // Keep the package's identity across the rewrite: this is the same package,
  // saved again, not a new one that happens to sit at the same path.
  request.manifest.package_id = manifest_.package_id;
  request.manifest.display_name = manifest_.display_name;
  request.manifest.profile_id = manifest_.profile_id;
  request.manifest.self_contained = manifest_.self_contained;

  return request;
}

auto SettingInheritedByNewProfile(const QString &key) -> bool {
  // Secret is checked as well as inheritable: an inherited value can travel
  // on a command line, and a credential must never be one.
  const auto *meta = FindSetting(key);
  return meta != nullptr && meta->inheritable && !meta->secret;
}

auto SnapshotInheritedSettings(QSettings &settings,
                               const QList<SettingGroup> &groups)
    -> QMap<QString, QVariant> {
  settings.sync();

  QMap<QString, QVariant> snapshot;
  for (const auto *meta : SettingItems::kAll) {
    if (!groups.contains(meta->group)) continue;
    if (!SettingInheritedByNewProfile(QLatin1StringView(meta->key))) continue;

    // Only what this window actually set. An unset value is the default
    // here and will be the default there, and copying it would pin today's
    // default into a profile that should follow tomorrow's.
    const auto key = QLatin1StringView(meta->key);
    if (settings.contains(key)) snapshot.insert(key, settings.value(key));
  }
  return snapshot;
}

auto EncodeInheritedSettings(const QMap<QString, QVariant> &settings)
    -> QString {
  if (settings.isEmpty()) return {};

  // JSON for the shape, base64url so the token survives every shell and
  // LaunchServices untouched. Nothing here is secret -- the allow-list sees to
  // that -- so a process listing showing it costs nothing.
  const auto json = QJsonDocument(QJsonObject::fromVariantMap(settings))
                        .toJson(QJsonDocument::Compact);
  return QString::fromLatin1(json.toBase64(QByteArray::Base64UrlEncoding |
                                           QByteArray::OmitTrailingEquals));
}

auto DecodeInheritedSettings(const QString &token) -> QMap<QString, QVariant> {
  if (token.isEmpty()) return {};

  const auto decoded = QByteArray::fromBase64Encoding(
      token.toLatin1(),
      QByteArray::Base64UrlEncoding | QByteArray::AbortOnBase64DecodingErrors);
  if (!decoded) return {};

  const auto document = QJsonDocument::fromJson(*decoded);
  if (!document.isObject()) return {};

  QMap<QString, QVariant> settings;
  const auto object = document.object();
  for (auto it = object.begin(); it != object.end(); ++it) {
    if (!SettingInheritedByNewProfile(it.key())) continue;
    // Only plain values: an object or array was never a setting the launcher
    // could have sent.
    if (it.value().isObject() || it.value().isArray()) continue;
    settings.insert(it.key(), it.value().toVariant());
  }
  return settings;
}

namespace {

/// An ephemeral profile's anchor: the given one when it is well formed, else
/// minted at random.
auto EphemeralAnchor(const QString &given) -> QString {
  static const QRegularExpression kAnchor(u"^[0-9a-f]{16}$"_s);
  if (kAnchor.match(given).hasMatch()) return given;
  return QUuid::createUuid().toString(QUuid::Id128).left(16);
}

}  // namespace

EphemeralProfile::EphemeralProfile(const QString &profiles_root,
                                   const QMap<QString, QVariant> &inherited)
    : EphemeralProfile(profiles_root, inherited, QString()) {}

EphemeralProfile::EphemeralProfile(const QString &profiles_root,
                                   const QMap<QString, QVariant> &inherited,
                                   const QString &anchor)
    : TransientProfile(
          profiles_root,
          // Dot-prefixed like a package's anchor, so the registry scan skips
          // it and the sweep finds it once the process that made it is gone.
          profiles_root + "/.tmp-" + EphemeralAnchor(anchor)) {
  policy_.self_contained = true;

  // Filtered here as well as when decoded, so no caller can construct one that
  // starts on the user's real keyring.
  for (auto it = inherited.cbegin(); it != inherited.cend(); ++it) {
    if (SettingInheritedByNewProfile(it.key())) {
      inherited_.insert(it.key(), it.value());
    }
  }
}

auto EphemeralProfile::Kind() const -> ProfileKind {
  return ProfileKind::kEPHEMERAL;
}

auto EphemeralProfile::DisplayName() const -> QString { return "Temporary"; }

auto EphemeralProfile::LaunchArguments() const -> QStringList {
  return {kTemporaryProfileOption};
}

auto EphemeralProfile::StorageBudgetBytes() const -> qint64 {
  return kEphemeralStorageBudget;
}

void EphemeralProfile::ApplyMarkerPolicy(const ProfileMarker & /*marker*/) {
  // Deliberately ignored: a throwaway profile that reached for the user's real
  // keyring would leave its changes there after the window had gone.
}

auto EphemeralProfile::Mount(const ProfileMountContext & /*ctx*/)
    -> ProfileMountResult {
  if (auto provisioned = ProvisionStorage(); !provisioned.Ok()) {
    return provisioned;
  }

  // Nothing to unpack, so the marker is the whole of what makes this a
  // profile. Written the way every other new profile is, so the loader cannot
  // tell it from one the profile manager made except by its kind.
  const auto marker =
      NewProfileMarker(Id(), DisplayName(), ProfileKind::kEPHEMERAL, true);
  if (!WriteProfileMarker(MarkerPath(), marker)) {
    const auto path = MarkerPath();
    DiscardSessionStorage();
    return {ProfileMountStatus::kIO_FAILED, path};
  }

  // Before anything reads the settings, so the window opens already running
  // the engine and the look of the one that opened it.
  if (!inherited_.isEmpty()) {
    auto settings = MakeAccessor()->Settings();
    for (auto it = inherited_.cbegin(); it != inherited_.cend(); ++it) {
      settings.setValue(it.key(), it.value());
    }
    settings.sync();
  }

  mounted_ = true;
  return {};
}

auto ApplicationCommandLineOptions() -> QList<QCommandLineOption> {
  // The two temporary-profile switches are spelled where the launcher writes
  // them; the parser wants them without their dashes. An option with one name
  // is given it alone: an empty name beside it is dropped with a warning.
  const auto bare = [](const char *option) {
    return QString::fromLatin1(option).mid(2);
  };
  return {
      {{"v", "version"}, "show version information"},
      {{"e", "environment"}, "show environment information"},
      // A testing aid: start, let the module system settle, write what it did
      // as JSON, and exit. The smoke tests used to grep a log line for this,
      // which coupled them to a sentence, to a hardcoded module count, and to
      // knowing where a given flavor puts its log.
      {QStringLiteral("module-status"),
       "load modules, write a JSON status report to FILE, and exit", "file"},
      {{"l", "log-level"},
       "set the log level (trace, debug, info, warn, error)",
       "level"},
      // Resolved long before main()'s parser exists, because where the
      // settings live is exactly what it decides. Declared to the parser only
      // so that parser.process() does not reject it as unknown.
      {QStringLiteral("profile"), "open the named local profile", "id"},
      {bare(kTemporaryProfileOption),
       "open an empty profile that is destroyed when its window closes"},
      {bare(kTemporaryProfileSettingsOption),
       "settings the temporary profile starts with (written by the launcher)",
       "token"},
  };
}

auto IsValueTakingOption(const QString &arg) -> bool {
  static const QStringList kValueOptions = [] {
    QStringList options;
    for (const auto &option : ApplicationCommandLineOptions()) {
      if (option.valueName().isEmpty()) continue;
      for (const auto &name : option.names()) {
        options << (name.size() == 1 ? "-" + name : "--" + name);
      }
    }
    return options;
  }();
  return kValueOptions.contains(arg);
}

namespace {

/// "--" ends the options, as it does for main()'s parser: what follows is
/// positional, whatever it looks like.
constexpr auto kEndOfOptions = "--";

auto OptionValue(const QStringList &args, const QString &name) -> QString {
  const auto long_form = "--" + name;
  for (int i = 1; i < args.size(); ++i) {
    const auto &arg = args.at(i);
    if (arg == kEndOfOptions) break;
    if (IsValueTakingOption(arg) && arg != long_form) {
      ++i;  // another option's value
      continue;
    }
    if (arg == long_form) {
      return i + 1 < args.size() ? args.at(i + 1) : QString{};
    }
    if (arg.startsWith(long_form + "=")) {
      return arg.mid(long_form.size() + 1);
    }
  }
  return {};
}

auto PositionalPackage(const QStringList &args) -> QString {
  auto options_ended = false;
  for (int i = 1; i < args.size(); ++i) {
    const auto &arg = args.at(i);
    if (!options_ended) {
      if (arg == kEndOfOptions) {
        options_ended = true;
        continue;
      }
      if (IsValueTakingOption(arg)) {
        ++i;  // skip the value
        continue;
      }
      if (arg.startsWith('-')) continue;
    }
    if (arg.endsWith(kProfilePackageExtension, Qt::CaseInsensitive)) return arg;
  }
  return {};
}

/// Reserved on Windows regardless of extension; creating one of these produces
/// a directory that exists on Linux and cannot on Windows, which is exactly the
/// kind of asymmetry a portable profile must not have.
auto IsWindowsDeviceName(const QString &id) -> bool {
  static const QStringList kReserved = {
      "con",  "prn",  "aux",  "nul",  "com1", "com2", "com3", "com4",
      "com5", "com6", "com7", "com8", "com9", "lpt1", "lpt2", "lpt3",
      "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9"};
  return kReserved.contains(id.toLower());
}

auto ResolvePersist(const QString &id, const ProfileSelectionInput &in,
                    const QString &profiles_root) -> ProfileSelectionResult {
  ProfileSelectionResult r;
  r.selection.profiles_root = profiles_root;

  // the fallback must be usable: an error still leaves the process on a sane
  // installed-root selection, so nothing downstream has to cope with a
  // half-resolved run
  r.selection.kind = ProfileKind::kINSTALLED_ROOT;
  r.selection.id = "classic";
  r.selection.root = in.installed_root;

  if (!IsValidProfileId(id)) {
    r.error = QString("'%1' is not a valid profile name.").arg(id);
    return r;
  }

  // A directory scan is authoritative, so an id that is not in it is a typo or
  // a profile that has been deleted. Falling through would provision a fresh
  // empty profile under that name, which looks to the user exactly like their
  // keys having disappeared.
  if (!in.known_ids.contains(id)) {
    r.error = QString("There is no profile named '%1'.").arg(id);
    return r;
  }

  r.selection.kind = ProfileKind::kPERSIST;
  r.selection.id = id;
  r.selection.root = profiles_root + "/" + id;
  return r;
}

/// This build's root profile: the bottom of the precedence ladder, and the only
/// answer at all where profiles are not offered.
auto ImplicitDefault(const ProfileSelectionInput &in,
                     const QString &profiles_root) -> ProfileSelectionResult {
  ProfileSelectionResult r;
  r.selection.profiles_root = profiles_root;
  if (in.portable_build) {
    r.selection.kind = ProfileKind::kPORTABLE_ROOT;
    r.selection.id = "portable";
    r.selection.root = in.portable_root;
  } else {
    r.selection.kind = ProfileKind::kINSTALLED_ROOT;
    r.selection.id = "classic";
    r.selection.root = in.installed_root;
  }
  return r;
}

}  // namespace

auto IsValidProfileId(const QString &id) -> bool {
  if (id.isEmpty() || id.size() > 64) return false;
  if (IsWindowsDeviceName(id)) return false;

  static const QRegularExpression kPattern(u"^[a-z0-9_-]+$"_s);
  if (!kPattern.match(id).hasMatch()) return false;

  // "." and ".." cannot match the pattern above, but a leading hyphen would
  // read as an option everywhere the id is passed on a command line
  return !id.startsWith('-');
}

auto ResolveProfileSelection(const ProfileSelectionInput &in)
    -> ProfileSelectionResult {
  const auto base = in.portable_build ? in.portable_root : in.installed_root;
  const auto profiles_root = base + "/profiles";

  // A build without profiles has exactly one thing to resolve to, so the whole
  // ladder below is skipped rather than each rung being guarded. Silently: a
  // deep restart hands this process its predecessor's argv, so a `--profile`
  // left over from an installation that once had profiles must not turn into a
  // startup error the user cannot act on.
  if (!in.multi_profile) return ImplicitDefault(in, profiles_root);

  // 1. a named profile. Explicit selection outranks the build flavour: on a
  // portable build this opens <portable-root>/profiles/<id>, and that profile's
  // own policy decides whether it is self-contained — the flavour only chooses
  // the implicit default at the bottom of this ladder.
  const auto cli_named = OptionValue(in.args, "profile");
  if (!cli_named.isEmpty()) return ResolvePersist(cli_named, in, profiles_root);

  // 2. a temporary profile. Nothing to name and nothing to find: every launch
  // is a new one, so there is nothing here that could be an error.
  if (in.args.contains(kTemporaryProfileOption)) {
    ProfileSelectionResult r;
    r.selection.profiles_root = profiles_root;
    r.selection.kind = ProfileKind::kEPHEMERAL;
    r.selection.inherited_settings = DecodeInheritedSettings(
        OptionValue(in.args, QString(kTemporaryProfileSettingsOption).mid(2)));
    return r;
  }

  // 3. a package named on the command line. It has no root of its own until it
  // is extracted, which the loader does — and which may need a passphrase, so
  // it cannot happen in a pure function.
  const auto package = PositionalPackage(in.args);
  if (!package.isEmpty()) {
    ProfileSelectionResult r;
    r.selection.profiles_root = profiles_root;
    r.selection.kind = ProfileKind::kPACKAGED;
    r.selection.package_path = package;
    r.selection.id = QFileInfo(package).completeBaseName();
    return r;
  }

  // 4. the environment, for CI and headless runs
  if (!in.env_profile.isEmpty()) {
    return ResolvePersist(in.env_profile, in, profiles_root);
  }

  // 5. the implicit default: this build's root profile. Nothing is remembered
  // between runs on purpose — an instance always starts here, and another
  // profile or a package is opened from here into a new window.
  return ImplicitDefault(in, profiles_root);
}

auto MakeProfile(const ProfileSelection &selection) -> QSharedPointer<Profile> {
  switch (selection.kind) {
    case ProfileKind::kPORTABLE_ROOT:
      return QSharedPointer<PortableRootProfile>::create(selection.root);
    case ProfileKind::kPERSIST:
      return QSharedPointer<PersistProfile>::create(selection.id,
                                                    selection.root);
    case ProfileKind::kPACKAGED:
      return QSharedPointer<PackagedProfile>::create(selection.package_path,
                                                     selection.profiles_root);
    case ProfileKind::kEPHEMERAL:
      return QSharedPointer<EphemeralProfile>::create(
          selection.profiles_root, selection.inherited_settings);
    case ProfileKind::kINSTALLED_ROOT:
      break;
  }
  return QSharedPointer<InstalledRootProfile>::create(selection.root);
}

}  // namespace GpgFrontend
