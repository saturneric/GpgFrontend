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

#include "ui/function/ProfileController.h"

#include <QFileDialog>
#include <QInputDialog>
#include <QUuid>
#include <algorithm>

#include "core/function/CacheManager.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/model/SettingsObject.h"
#include "core/profile/ProfileLoader.h"
#include "core/profile/ProfileLock.h"
#include "core/profile/ProfileMarker.h"
#include "core/profile/ProfilePackage.h"
#include "core/profile/ProfileSecureKeyManager.h"
#include "core/profile/ProfileSession.h"
#include "core/struct/settings_object/KeyDatabaseListSO.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/BuildInfoUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"
#include "platform/common/PlatformRelaunch.h"
#include "ui/dialog/AppKeyPinDialog.h"
#include "ui/dialog/MetaListDialog.h"
#include "ui/dialog/SecretPrompt.h"
#include "ui/dialog/profile/ProfileCreateDialog.h"
#include "ui/dialog/profile/ProfilePackageMeta.h"
#include "ui/function/FilePanelPath.h"
#include "ui/function/GpgOperaHelper.h"

namespace GpgFrontend::UI {

namespace {

/// Options whose value is a separate argument, so stripping the option also
/// strips what belongs to it.
const QStringList kProfileValueOptions = {"--profile",
                                          kTemporaryProfileSettingsOption};

/// Whether "write this session back into its package" has been answered for
/// good. Kept beside the question rather than at each call site: a close and a
/// restart both ask it, a save re-enters through its own completion, and every
/// one of those would otherwise need its own copy of "already asked".
bool g_session_write_back_settled = false;  // NOLINT(*-non-const-global-*)

/// Whether destroying this temporary profile has been agreed to. The close that
/// follows the answer re-enters the same handler, which must not ask again.
bool g_temporary_discard_settled = false;  // NOLINT(*-non-const-global-*)

/**
 * @brief Start a second instance of this application, detached.
 *
 * Detached on purpose: the new window outlives whichever window opened it, and
 * neither is the other's parent in any sense that matters.
 *
 * @param args arguments for the new instance, argv[0] excluded
 * @return kSTARTED when the process was launched
 */
auto Launch(const QStringList& args) -> ProfileLaunchResult {
  ProfileLaunchResult result;
  LOG_I() << "opening a new window with args" << args;

  // On macOS a bundled application is launched through the workspace, not by
  // running the executable: that is what gives the new instance its own Dock
  // entry and activation, and it is already how the deep restart comes back.
  // Inside an AppImage the .AppImage file: the mount this window runs from
  // goes away when it closes, and the new window with it.
  if (!RelaunchApplication(
          RelaunchProgram(QCoreApplication::applicationFilePath()), args)) {
    result.status = ProfileLaunchStatus::kFAILED;
    result.detail = QObject::tr("The new window could not be started.");
  }
  return result;
}

auto AskImportName(QWidget* parent, const QString& suggestion) -> QString {
  bool accepted = false;
  const auto name = QInputDialog::getText(
      parent, QObject::tr("Name This Profile"),
      QObject::tr("What should this profile be called on this computer?"),
      QLineEdit::Normal, suggestion, &accepted);
  if (!accepted) return {};

  return name.trimmed().isEmpty() ? suggestion : name.trimmed();
}

void FinishImport(QWidget* parent, const QString& package_path,
                  const QString& staging_dir,
                  const ProfilePackageReadResult& result,
                  const std::function<void()>& on_changed,
                  const std::function<void()>& on_opened) {
  // Whatever happens below, the extracted tree does not outlive this call: it
  // holds an unprotected copy of the package's application key.
  struct ScratchGuard {
    QString path;
    ~ScratchGuard() {
      if (!path.isEmpty()) QDir(path).removeRecursively();
    }
  } const guard{staging_dir};

  if (!result.Ok()) {
    const auto title = result.status == ProfilePackageReadStatus::kTAMPERED
                           ? QObject::tr("This File Has Been Altered")
                           : QObject::tr("Cannot Import Profile");
    QMessageBox::critical(
        parent, title,
        result.detail + "\n\n" + QDir::toNativeSeparators(package_path),
        QMessageBox::Ok);
    return;
  }

  // A package written by a newer build may describe a layout this one cannot
  // read; checked before anything is adopted rather than after.
  ProfileMarker as_marker;
  as_marker.schema_version = result.manifest.schema_version;
  as_marker.min_reader_version = result.manifest.min_reader_version;
  as_marker.profile = result.manifest.app_profile;
  as_marker.last_writer_version = result.manifest.writer_version;

  if (CheckProfileCompatibility(as_marker, true,
                                GetAppProfileSchemaVersion()) ==
      ProfileCompatibility::kTOO_NEW) {
    QMessageBox::critical(
        parent, QObject::tr("Cannot Import Profile"),
        QObject::tr(
            "This profile was made by a newer version of GpgFrontend (%1).")
            .arg(result.manifest.writer_version),
        QMessageBox::Ok);
    return;
  }

  const auto name = AskImportName(parent, result.manifest.display_name.isEmpty()
                                              ? result.manifest.profile_id
                                              : result.manifest.display_name);
  if (name.isEmpty()) return;

  // The folder is named by a fresh id, not by the name: the id is a directory
  // name and an identity, and neither should have to survive being typed.
  const auto roots = CurrentProfileRoots();
  const auto id = MintProfileDirectoryId(roots.profiles_root);
  if (id.isEmpty()) {
    QMessageBox::critical(parent, QObject::tr("Cannot Import Profile"),
                          QObject::tr("The profile could not be created."),
                          QMessageBox::Ok);
    return;
  }

  const auto root = roots.profiles_root + "/" + id;
  const auto error =
      AdoptExtractedProfile(staging_dir, root, id, name, result.manifest);
  if (!error.isEmpty()) {
    // Half an import is not left where the profile list looks: entries are
    // moved in name order, so a failure after profile.json went across would
    // list a profile whose keyring or key never arrived. The folder was minted
    // for this import alone, so nothing else is in it.
    if (QFileInfo::exists(root) &&
        !RemoveTreeWithoutFollowingLinks(root).isEmpty()) {
      LOG_W() << "a failed import could not be cleaned up:" << root;
    }
    QMessageBox::critical(parent, QObject::tr("Cannot Import Profile"), error,
                          QMessageBox::Ok);
    return;
  }

  if (on_changed) on_changed();

  // Now that the payload is open, what it says about itself is a fact rather
  // than a claim -- so this list carries no caveat, unlike the one shown before
  // the passphrase was typed.
  QList<MetaListRow> rows;
  rows.append(
      {.caption = QObject::tr("Profile"), .value = name, .emphasis = true});
  if (!result.manifest.writer_version.isEmpty()) {
    rows.append({.caption = QObject::tr("Written by"),
                 .value = QObject::tr("GpgFrontend %1")
                              .arg(result.manifest.writer_version)});
  }
  rows.append({.caption = QObject::tr("Workspace files"),
               .value = result.manifest.workspace_included
                            ? QObject::tr("Included")
                            : QObject::tr("None in the file"),
               .dimmed = !result.manifest.workspace_included});

  for (const auto& database : result.manifest.key_databases) {
    if (!database.external) continue;
    // Keys kept outside the profile never travel, so a database naming them
    // arrives pointing at nothing. Said once, about the first such database,
    // rather than once per database: the fix is the same for all of them.
    rows.append(
        {.caption = QObject::tr("Keys"),
         // A manifest entry records no id; the built-in database is never
         // packed as external, so the name alone tells them apart here.
         .value = QObject::tr("\"%1\" is unavailable")
                      .arg(KeyDatabaseDisplayName({}, database.name)),
         .detail = QObject::tr(
             "It pointed at keys kept outside the profile, which do not "
             "travel. Point it somewhere on this computer to use it."),
         .degraded = true});
    break;
  }

  MetaListDialog done(QObject::tr("Profile Imported"),
                      QObject::tr("\"%1\" is ready.").arg(name), parent);
  done.AddSection({}, rows);
  done.AddNote(QObject::tr("Open it now? It opens in a new window."));

  const auto open_it =
      done.AddButton(QObject::tr("Open"), QDialogButtonBox::AcceptRole);
  done.AddButton(QObject::tr("Not Now"), QDialogButtonBox::RejectRole);
  done.exec();

  if (done.Choice() != open_it) return;

  const auto opened = OpenProfileInNewWindow({.profile_id = id});
  if (!opened.Ok()) {
    QMessageBox::warning(parent, QObject::tr("Cannot Open Profile"),
                         opened.detail, QMessageBox::Ok);
    return;
  }
  if (on_opened) on_opened();
}

}  // namespace

auto StripProfileArgs(const QStringList& args) -> QStringList {
  QStringList out;
  if (args.isEmpty()) return out;

  out << args.first();
  for (int i = 1; i < args.size(); ++i) {
    const auto& arg = args.at(i);

    if (kProfileValueOptions.contains(arg)) {
      ++i;  // and its value
      continue;
    }
    if (arg.startsWith("--profile=") ||
        arg.startsWith(QString(kTemporaryProfileSettingsOption) + "=")) {
      continue;
    }
    // a new temporary profile per launch is the point of one; carrying the
    // switch over would make every window opened from it another temporary one
    if (arg == kTemporaryProfileOption) continue;
    // a package named on the command line selected the *previous* profile; a
    // switch away from it must not silently re-open it
    if (!arg.startsWith('-') &&
        arg.endsWith(kProfilePackageExtension, Qt::CaseInsensitive)) {
      continue;
    }
    out << arg;
  }
  return out;
}

auto ProfilePackageNameFilter() -> QString {
  return QObject::tr("GpgFrontend Profile File") + " (*" +
         QLatin1StringView(kProfilePackageExtension) + ")";
}

auto BuildLaunchArgs(const QStringList& args, const ProfileTarget& target)
    -> QStringList {
  auto stripped = StripProfileArgs(args);
  if (!stripped.isEmpty()) stripped.removeFirst();  // argv[0]

  if (target.IsTemporary()) {
    stripped << kTemporaryProfileOption;
    const auto inherited = EncodeInheritedSettings(target.inherited_settings);
    if (!inherited.isEmpty()) {
      stripped << kTemporaryProfileSettingsOption << inherited;
    }
  } else if (target.IsPackage()) {
    stripped << target.package_path;
  } else if (!target.profile_id.isEmpty() && target.profile_id != "classic" &&
             target.profile_id != "portable") {
    // The two implicit profiles are what the resolver picks when nothing is
    // named, so naming them would only pin a decision that is already made.
    stripped << "--profile" << target.profile_id;
  }
  return stripped;
}

auto CurrentProfilesRoot() -> QString {
  // Mirrored onto the application by the context: which root holds this
  // machine's persisted profiles is a property of the installation, and a
  // packaged profile has no opinion about it at all.
  return qApp->property("GFProfilesRoot").toString();
}

auto CurrentProfileRoots() -> ProfileRoots {
  const auto& profile = ProfileSession::Instance().Profile();

  ProfileRoots roots;
  roots.profiles_root = CurrentProfilesRoot();
  roots.classic_root =
      QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);

  // Only offer the portable entry where one actually exists. Listing it on an
  // installed copy would show a profile the user can never open.
  // A path test, not a string test: "/media/usb/GF2" starts with
  // "/media/usb/GF" too.
  const auto portable = ResolvePortableDataPath();
  const auto inside_portable = [&portable](const QString& path) {
    if (portable.isEmpty() || path.isEmpty()) return false;
    const auto root = QDir::cleanPath(portable);
    const auto candidate = QDir::cleanPath(path);
    return candidate == root || candidate.startsWith(root + "/");
  };
  if (profile.Kind() == ProfileKind::kPORTABLE_ROOT ||
      inside_portable(roots.profiles_root)) {
    roots.portable_root = portable;
  }
  return roots;
}

auto LoadProfiles() -> ProfileRegistryData {
  const auto roots = CurrentProfileRoots();
  auto data = LoadProfileRegistry(roots.profiles_root, roots.classic_root,
                                  roots.portable_root);

  // The profile this window is using is always in the list, even when it is an
  // ad-hoc root named on the command line that the registry has never heard
  // of. A list of profiles that leaves out the one in front of the user
  // invites them to read some other row as the one they are in.
  const auto& profile = ProfileSession::Instance().Profile();
  if (!data.Find(profile.Id()).has_value()) {
    ProfileRegistryEntry entry;
    entry.id = profile.Id();
    entry.root = profile.Root();
    entry.name = CurrentProfileDisplayName();
    entry.kind = profile.Kind();
    entry.implicit = true;  // nothing to persist, and nothing to delete
    data.profiles.prepend(entry);
  }
  return data;
}

auto ProfileKindDisplayName(ProfileKind kind) -> QString {
  switch (kind) {
    case ProfileKind::kINSTALLED_ROOT:
      return QObject::tr("Default");
    case ProfileKind::kPORTABLE_ROOT:
      return QObject::tr("Portable");
    case ProfileKind::kPACKAGED:
      return QObject::tr("From a package");
    case ProfileKind::kEPHEMERAL:
      return QObject::tr("Temporary");
    default:
      return QObject::tr("Local");
  }
}

auto CurrentProfileDisplayName() -> QString {
  const auto& session = ProfileSession::Instance();

  switch (session.Profile().Kind()) {
    case ProfileKind::kINSTALLED_ROOT:
      return QObject::tr("Default");
    case ProfileKind::kPORTABLE_ROOT:
      return QObject::tr("Portable");
    case ProfileKind::kEPHEMERAL:
      return QObject::tr("Temporary");
    default:
      break;
  }

  // Read from the profile's own marker rather than the registry: the marker
  // travels with the profile and the session already holds it, while the
  // registry is a machine-local index that a read here would also reconcile.
  if (const auto& name = session.Marker().display_name; !name.isEmpty()) {
    return name;
  }
  return session.Profile().DisplayName();
}

auto ProfileTargetLockRoot(const ProfileTarget& target) -> QString {
  if (target.IsPackage()) {
    return ProfileSessionRoot(CurrentProfilesRoot(), target.package_path);
  }

  const auto roots = CurrentProfileRoots();
  const auto data = LoadProfileRegistry(roots.profiles_root, roots.classic_root,
                                        roots.portable_root);
  const auto entry = data.Find(target.profile_id);
  return entry.has_value() ? entry->root : QString{};
}

auto OpenProfileInNewWindow(const ProfileTarget& target)
    -> ProfileLaunchResult {
  ProfileLaunchResult result;

  // Nothing to find and nothing anybody else could hold: every launch makes a
  // new one, behind a lock of its own.
  if (target.IsTemporary()) {
    return Launch(BuildLaunchArgs(qApp->arguments(), target));
  }

  auto resolved = target;
  QString name;

  if (target.IsPackage()) {
    if (!QFileInfo::exists(target.package_path)) {
      result.status = ProfileLaunchStatus::kNOT_FOUND;
      result.detail = QObject::tr("This file is no longer there:") + "\n" +
                      QDir::toNativeSeparators(target.package_path);
      return result;
    }
    resolved.package_path = QFileInfo(target.package_path).absoluteFilePath();
    name = QFileInfo(resolved.package_path).fileName();
  } else {
    if (target.profile_id == ProfileSession::Instance().Profile().Id()) {
      result.status = ProfileLaunchStatus::kALREADY_OPEN;
      result.detail = QObject::tr("This window is already using that profile.");
      return result;
    }

    const auto roots = CurrentProfileRoots();
    const auto data = LoadProfileRegistry(
        roots.profiles_root, roots.classic_root, roots.portable_root);
    const auto entry = data.Find(target.profile_id);
    if (!entry.has_value()) {
      result.status = ProfileLaunchStatus::kNOT_FOUND;
      result.detail = QObject::tr("There is no profile called \"%1\".")
                          .arg(target.profile_id);
      return result;
    }
    name = entry->name;
    // Nothing is recorded here: the process about to start stamps its own
    // marker once it has actually opened the profile, which is the only moment
    // at which "was opened" is true.
  }

  // Asked before the process is launched, so a root somebody already has is a
  // message here rather than a window that appears and immediately refuses. A
  // package is asked about in exactly the same way: its session root is derived
  // from its path, so both windows work out the same directory.
  const auto lock = ProfileLock::Probe(ProfileTargetLockRoot(resolved));
  if (lock.status == ProfileLockStatus::kHELD_ELSEWHERE) {
    result.status = ProfileLaunchStatus::kALREADY_OPEN;
    result.detail =
        lock.pid > 0
            ? QObject::tr(
                  "\"%1\" is open in another window (process %2 on %3).")
                  .arg(name)
                  .arg(lock.pid)
                  .arg(lock.host)
            : QObject::tr("\"%1\" is open in another window.").arg(name);
    return result;
  }

  return Launch(BuildLaunchArgs(qApp->arguments(), resolved));
}

auto IsCurrentPackageSession(const QString& path) -> bool {
  if (path.isEmpty()) return false;

  const auto* packaged = dynamic_cast<const PackagedProfile*>(
      &ProfileSession::Instance().Profile());
  if (packaged == nullptr) return false;

  // Both sides through QFileInfo, because one of these came from a file manager
  // and the other from this process's own command line, and the two spell the
  // same file differently often enough to matter.
  return QFileInfo(packaged->PackagePath()).absoluteFilePath() ==
         QFileInfo(path).absoluteFilePath();
}

auto MaybeWriteBackPackageSession(QWidget* parent,
                                  const std::function<void()>& on_done)
    -> bool {
  const auto& session = ProfileSession::Instance();
  const auto* packaged =
      dynamic_cast<const PackagedProfile*>(&session.Profile());
  if (packaged == nullptr || g_session_write_back_settled) return true;

  const auto file = QDir::toNativeSeparators(packaged->PackagePath());

  MetaListDialog box(
      QObject::tr("Save Changes?"),
      QObject::tr("This profile was opened from a file. It is not kept on this "
                  "computer, and the copy it is running from is about to be "
                  "deleted."),
      parent);
  box.AddSection({}, BuildProfilePackageRows(QFileInfo(file), {}, false));
  box.AddNote(QObject::tr("Anything you changed is lost unless it is written "
                          "back into that file."),
              true);

  const auto save =
      box.AddButton(QObject::tr("Save Changes"), QDialogButtonBox::AcceptRole);
  const auto discard =
      box.AddButton(QObject::tr("Discard"), QDialogButtonBox::DestructiveRole);
  box.AddButton(QObject::tr("Cancel"), QDialogButtonBox::RejectRole);
  box.exec();

  if (box.Choice() == discard) {
    g_session_write_back_settled = true;
    return true;
  }
  // Cancel is not an answer: the next attempt to close asks again.
  if (box.Choice() != save) return false;

  auto request = packaged->WriteBackRequest();

  auto passphrase = request.passphrase;
  if (request.protection == ProfilePackageProtection::kPIN &&
      passphrase.Empty()) {
    // Only reachable when this process did not open the package itself — a deep
    // restart comes back on the same file with nothing carried over in memory.
    //
    // Asked for as kSET rather than kUNLOCK, because that is what it is: this
    // prompt does not verify anything against the file, it chooses the
    // passphrase the file is re-sealed with. Without a confirmation field a
    // single typo here seals the file under something nobody knows, including
    // the person who just typed it.
    //
    // The floor is lowered to one character for this prompt alone. A package
    // sealed before the floor existed may use four, and someone re-typing the
    // passphrase their file already has must not be forced to give it a new one
    // just to save their work.
    auto texts = DefaultSecretPromptTexts(SecretPromptSubject::kProfilePackage,
                                          SecretPromptMode::kSET);
    texts.context_rows = BuildProfilePackageRows(QFileInfo(file), {}, false);
    texts.min_length = 1;

    AppKeyPinDialog dialog(SecretPromptMode::kSET, texts, parent);
    if (dialog.exec() != QDialog::Accepted) return false;

    passphrase = dialog.Pin();
    if (passphrase.Empty()) return false;
  }
  request.passphrase = passphrase;

  const auto& profile = session.Profile();

  // The key database paths that travel are normalised to the `@profile/` form,
  // so the copy finds its keys at whatever root it is opened under. The
  // sender's own stored list is left exactly as it is: it names directories on
  // this machine, which is right here and wrong everywhere else, and the
  // rewritten copy goes into the package as a member of its own below.
  const auto stored = KeyDatabaseListSO(SettingsObject(kKeyDatabaseListObject));
  const auto packed =
      RewriteKeyDatabaseListForPacking(stored.key_databases, profile.Root());

  // The durable cache reaches disk on a timer. What was saved since its last
  // run is still only in memory, and the package is made from the files: a
  // write-back of a package session would lose it for good, as the tree it was
  // running from is deleted right after.
  CacheManager::GetInstance().FlushCacheStorage();

  const auto& marker = session.Marker();

  // Read here rather than inside the packing: the key manager and QSettings
  // both belong to this thread, and the packing does not run on it.
  // One call, because which key comes from where is not this file's business
  // to remember: ResolveSecureAreaMembers() is where that lives.
  request.secure_members =
      ResolveSecureAreaMembers(session.Accessor(), session.Keys().RootKey());
  auto settings = GetSettings();
  request.settings = SnapshotSettings(settings);

  request.manifest.schema_version = marker.schema_version > 0
                                        ? marker.schema_version
                                        : GetAppProfileSchemaVersion();
  request.manifest.min_reader_version = marker.min_reader_version > 0
                                            ? marker.min_reader_version
                                            : GetAppProfileMinReaderSchema();
  request.manifest.app_profile = GetAppProfileName();
  request.manifest.display_name = CurrentProfileDisplayName();
  request.manifest.key_databases = DescribeKeyDatabasesForManifest(packed);

  // Sealed here, on the thread that owns the key material, for the same reason
  // the settings are snapshotted here. Without it the package would carry the
  // stored object instead, and that one names directories on this machine.
  if (auto member = MakeTravellingKeyDatabaseMember(
          packed,
          TravellingDefaultKeyDatabaseId(stored.default_database_id, packed))) {
    request.data_object_members.append(*member);
  } else {
    LOG_W() << "the package will carry the stored key database list unchanged";
  }

  if (request.secure_members.isEmpty()) {
    QMessageBox::critical(
        parent, QObject::tr("Cannot Save Changes"),
        QObject::tr("The application key is not available, so the profile "
                    "could not be packed."),
        QMessageBox::Ok);
    return false;
  }

  auto result = std::make_shared<ProfilePackageWriteResult>();
  GpgOperaHelper::WaitForOpera(
      parent, QObject::tr("Saving Profile"), [=](const OperaWaitingHd& op_hd) {
        RunOperaAsync(
            [=](const DataObjectPtr&) -> GFError {
              *result = ExportProfilePackage(request);
              return result->ok ? 0 : -1;
            },
            [=](GFError, const DataObjectPtr&) {
              op_hd();

              if (!result->ok) {
                // The window stays open: the session is still there, so the
                // changes are still there, and a retry is still possible.
                QMessageBox::critical(
                    parent, QObject::tr("Cannot Save Changes"),
                    result->error + "\n\n" + file, QMessageBox::Ok);
                return;
              }

              // What a package carries is an allow-list, so anything else in
              // the session folder is not saved. Logged rather than shown: the
              // save the user asked for succeeded, and the format leaving out
              // what it never carried is not a failure to interrupt them with
              // on the way out.
              if (!result->skipped.isEmpty()) {
                LOG_W() << "profile package write-back left out non-profile "
                           "members:"
                        << result->skipped.join(", ");
              }

              g_session_write_back_settled = true;
              on_done();
            },
            "write_back_profile_session");
      });

  return false;
}

auto AskProfilePackageAction(QWidget* parent, const QString& path)
    -> ProfilePackageAction {
  const QFileInfo info(path);
  const auto file = QDir::toNativeSeparators(info.absoluteFilePath());

  // The header is unencrypted and a few hundred bytes, so it is read before the
  // question rather than after the answer. A file that is not a package, or is
  // written by a build newer than this one, says so here -- rather than after a
  // choice has been made and, for a protected file, a passphrase typed.
  const auto inspection = InspectProfilePackage(path);
  if (!inspection.Ok()) {
    QMessageBox::critical(parent, QObject::tr("Cannot Open Profile"),
                          inspection.detail + "\n\n" + file, QMessageBox::Ok);
    return ProfilePackageAction::kCANCEL;
  }

  MetaListDialog dialog(
      QObject::tr("Open Profile File"),
      QObject::tr("\"%1\" is a profile file. Choose what to do with it.")
          .arg(info.fileName()),
      parent);
  dialog.AddSection({}, BuildProfilePackageRows(info, inspection.header, true));

  // Both offered rather than one of them guessed: the Profiles menu keeps
  // "Open" and "Import" apart precisely because they are routinely read as the
  // same act, and a double-click says which file is meant, not which act. What
  // each act costs is a row beside it rather than a paragraph under both.
  dialog.AddSection(
      QObject::tr("What happens next"),
      {{.caption = QObject::tr("Open"),
        .value = QObject::tr("Work in the file itself"),
        .detail = QObject::tr(
            "Nothing is kept on this computer. What you change is written back "
            "into the file.")},
       {.caption = QObject::tr("Import"),
        .value = QObject::tr("Copy it into a profile kept here"),
        .detail = QObject::tr(
            "The copy lives on this computer from then on, and the file is not "
            "used again.")}});

  const auto open_it =
      dialog.AddButton(QObject::tr("Open"), QDialogButtonBox::AcceptRole);
  const auto import_it =
      dialog.AddButton(QObject::tr("Import"), QDialogButtonBox::ActionRole);
  dialog.AddButton(QObject::tr("Cancel"), QDialogButtonBox::RejectRole);
  dialog.exec();

  if (dialog.Choice() == open_it) return ProfilePackageAction::kOPEN;
  if (dialog.Choice() == import_it) return ProfilePackageAction::kIMPORT;
  return ProfilePackageAction::kCANCEL;
}

void ImportProfileInteractive(QWidget* parent,
                              const std::function<void()>& on_changed,
                              const std::function<void()>& on_opened) {
  const auto path = QFileDialog::getOpenFileName(
      parent, QObject::tr("Import Profile File"), GetDefaultUserFilePath(),
      ProfilePackageNameFilter());
  if (path.isEmpty()) return;

  ImportProfileInteractive(parent, path, on_changed, on_opened);
}

void ImportProfileInteractive(QWidget* parent, const QString& path,
                              const std::function<void()>& on_changed,
                              const std::function<void()>& on_opened) {
  if (path.isEmpty()) return;

  // The header is read first because it is cheap and says whether a passphrase
  // is needed at all — asking for one before knowing that would be a question
  // with no right answer.
  const auto inspection = InspectProfilePackage(path);
  if (!inspection.Ok()) {
    QMessageBox::critical(parent, QObject::tr("Cannot Import Profile"),
                          inspection.detail, QMessageBox::Ok);
    return;
  }

  GFBuffer passphrase;
  if (inspection.header.protection == ProfilePackageProtection::kPIN) {
    // The same prompt the startup path uses, so a passphrase is asked for the
    // same way wherever a profile file is opened. The header was already read
    // above, so its claims come free — and are shown as claims: it sits outside
    // the sealed payload, where anyone holding the file could have written it.
    const auto entered = AppKeyPinDialog::AskPackagePassphrase(
        parent, AppKeyPinDialog::Mode::kUNLOCK, false,
        BuildProfilePackageRows(QFileInfo(path), inspection.header, true));
    if (!entered.has_value()) return;
    passphrase = *entered;
  }

  const auto roots = CurrentProfileRoots();
  const auto staging =
      MakeProfilePackageScratchDir(roots.profiles_root, "extract");
  if (staging.isEmpty()) {
    QMessageBox::critical(parent, QObject::tr("Cannot Import Profile"),
                          QObject::tr("A temporary folder could not be made."),
                          QMessageBox::Ok);
    return;
  }

  auto result = std::make_shared<ProfilePackageReadResult>();
  GpgOperaHelper::WaitForOpera(
      parent, QObject::tr("Reading Profile"), [=](const OperaWaitingHd& op_hd) {
        RunOperaAsync(
            [=](const DataObjectPtr&) -> GFError {
              *result = ReadProfilePackage(path, staging, passphrase);
              return result->Ok() ? 0 : -1;
            },
            [=](GFError, const DataObjectPtr&) {
              op_hd();
              FinishImport(parent, path, staging, *result, on_changed,
                           on_opened);
            },
            "read_profile_package");
      });
}

void CreateProfileInteractive(QWidget* parent,
                              const std::function<void()>& on_changed,
                              const std::function<void()>& on_opened) {
  ProfileCreateDialog dialog(parent);
  if (dialog.exec() != QDialog::Accepted) return;

  const auto profiles_root = CurrentProfileRoots().profiles_root;
  const auto id = MintProfileDirectoryId(profiles_root);
  if (id.isEmpty()) {
    QMessageBox::critical(parent, QObject::tr("Cannot Create Profile"),
                          QObject::tr("The profile could not be created."),
                          QMessageBox::Ok);
    return;
  }

  QMap<QString, QVariant> inherited;
  if (const auto groups = dialog.InheritedGroups(); !groups.isEmpty()) {
    auto settings = GetSettings();
    inherited = SnapshotInheritedSettings(settings, groups);
  }

  const auto result = CreateProfile(profiles_root, id, dialog.DisplayName(),
                                    dialog.SelfContained(), inherited);

  if (!result.Ok()) {
    QMessageBox::critical(parent, QObject::tr("Cannot Create Profile"),
                          QObject::tr("The profile could not be created.") +
                              "\n\n" + result.detail,
                          QMessageBox::Ok);
    return;
  }

  if (on_changed) on_changed();

  if (QMessageBox::question(
          parent, QObject::tr("Profile Created"),
          QObject::tr("\"%1\" is ready.").arg(dialog.DisplayName()) + "\n\n" +
              QObject::tr("Open it now? It opens in a new window."),
          QMessageBox::Yes | QMessageBox::No,
          QMessageBox::Yes) != QMessageBox::Yes) {
    return;
  }

  const auto opened = OpenProfileInNewWindow({.profile_id = id});
  if (!opened.Ok()) {
    QMessageBox::warning(parent, QObject::tr("Cannot Open Profile"),
                         opened.detail, QMessageBox::Ok);
    return;
  }

  if (on_opened) on_opened();
}

auto IsTemporaryProfileSession() -> bool {
  return ProfileSession::Loaded() &&
         ProfileSession::Instance().Profile().Kind() == ProfileKind::kEPHEMERAL;
}

auto ConfirmDiscardTemporarySession(QWidget* parent) -> bool {
  if (!IsTemporaryProfileSession() || g_temporary_discard_settled) return true;

  QMessageBox box(parent);
  box.setIcon(QMessageBox::Warning);
  box.setWindowTitle(QObject::tr("Destroy Temporary Profile?"));
  box.setText(
      QObject::tr("Everything in this temporary profile will be "
                  "destroyed: its keys, settings and files."));
  box.setInformativeText(
      QObject::tr("To keep it, choose Cancel and use Profiles > Export This "
                  "Profile first."));
  auto* destroy =
      box.addButton(QObject::tr("Destroy and Close"), QMessageBox::AcceptRole);
  box.addButton(QMessageBox::Cancel);
  box.setDefaultButton(QMessageBox::Cancel);
  box.exec();

  if (box.clickedButton() != destroy) return false;

  g_temporary_discard_settled = true;
  return true;
}

void ShowTemporaryProfileRestartRefusal(QWidget* parent,
                                        const QStringList& pages) {
  QMessageBox box(parent);
  box.setIcon(QMessageBox::Information);
  box.setWindowTitle(QObject::tr("Restart Not Possible"));
  box.setText(
      QObject::tr("These changes need GpgFrontend to restart, and "
                  "restarting would destroy this temporary profile."));
  box.setInformativeText(
      pages.isEmpty()
          ? QObject::tr("They can't be applied in a temporary profile.")
          : QObject::tr("Pages with changes that need this: %1.\n\nUndo "
                        "those changes, or choose Cancel to discard everything "
                        "you changed in this dialog.")
                .arg(pages.join(u", "_s)));
  box.setStandardButtons(QMessageBox::Ok);
  box.exec();
}

void OpenTemporaryProfileInteractive(QWidget* parent,
                                     const std::function<void()>& on_opened) {
  // Always from this window: a throwaway profile is for trying something
  // without consequences, and that means trying it the way this window runs.
  ProfileTarget target{.temporary = true};
  auto settings = GetSettings();
  target.inherited_settings =
      SnapshotInheritedSettings(settings, InheritableSettingGroups());

  const auto opened = OpenProfileInNewWindow(target);
  if (!opened.Ok()) {
    QMessageBox::warning(parent, QObject::tr("Cannot Open Profile"),
                         opened.detail, QMessageBox::Ok);
    return;
  }
  if (on_opened) on_opened();
}

auto RecentProfiles(int limit) -> QList<ProfileRegistryEntry> {
  auto entries = LoadProfiles().profiles;

  const auto current = ProfileSession::Instance().Profile().Id();
  entries.removeIf([&current](const ProfileRegistryEntry& e) {
    // Never offered: the one this window is already running, and any profile
    // that has never been opened, which has no place in a "recent" list.
    return e.id == current || e.last_opened.isEmpty();
  });

  // ISO-8601 in UTC, so lexicographic order is chronological order.
  std::sort(entries.begin(), entries.end(),
            [](const ProfileRegistryEntry& a, const ProfileRegistryEntry& b) {
              return a.last_opened > b.last_opened;
            });

  if (limit > 0 && entries.size() > limit)
    entries.erase(entries.begin() + limit, entries.end());
  return entries;
}

}  // namespace GpgFrontend::UI
