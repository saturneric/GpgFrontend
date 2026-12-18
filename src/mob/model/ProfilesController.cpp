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

#include "model/ProfilesController.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QPointer>
#include <QStandardPaths>
#include <limits>
#include <utility>

#include "core/GFConstants.h"
#include "core/model/GFBuffer.h"
#include "core/profile/ProfileMarker.h"
#include "core/profile/ProfilePackage.h"
#include "core/profile/ProfileRegistry.h"
#include "core/profile/ProfileSession.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/BuildInfoUtils.h"
#include "core/utils/GpgUtils.h"
#include "files/FileOperations.h"
#include "files/ScratchFiles.h"
#include "files/StagingArea.h"
#include "model/ChangeRelay.h"
#include "model/OffThread.h"
#include "shell/present/ProfileStatus.h"
#include "shell/rules/ProfileNameRules.h"
#include "shell/rules/ProfilePackageImport.h"
#include "shell/rules/SecretEntryRules.h"

namespace GpgFrontend::Mobile {

namespace {

/// The id the installed root goes by (ResolveProfileSelection()).
constexpr auto kInstalledRootId = "classic";

std::function<bool()> g_restarter;

auto InstalledRoot() -> QString {
  return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
}

auto ProfilesRoot() -> QString {
  const auto root =
      QCoreApplication::instance()->property("GFProfilesRoot").toString();
  return root.isEmpty() ? InstalledRoot() + "/profiles" : root;
}

/// Where packages are kept while they are written or read (ScratchFiles.h):
/// never the profile's own folders, and gone once the work is done. A page
/// left half way leaves no package behind (one may hold a profile's keys).
constexpr auto kScratchKind = "profile-packages";

auto ScratchFile(const QString& suffix) -> QString {
  return Mobile::ScratchFile(QString::fromLatin1(kScratchKind), suffix);
}

/// Package work runs on a worker, never the I/O runner, which the package
/// code may not run on.
constexpr auto kPackageRunner =
    Thread::TaskRunnerGetter::kTaskRunnerType_Default;

auto IsInstalledRoot(const ProfileRegistryEntry& entry) -> bool {
  return entry.kind == ProfileKind::kINSTALLED_ROOT;
}

auto ProfileName(const ProfileRegistryEntry& entry) -> QString {
  // The desktop's name for it (CurrentProfileDisplayName()).
  if (IsInstalledRoot(entry)) return Shell::ProfileKindName(entry.kind);
  return entry.name;
}

auto Registry() -> ProfileRegistryData {
  return LoadProfileRegistry(ProfilesRoot(), InstalledRoot());
}

/// What the profiles are called now, as the desktop counts them. Read on
/// the UI thread: the profiles root is the application object's property.
auto TakenNames() -> QStringList {
  return Shell::TakenProfileNames(Registry());
}

}  // namespace

/// The import under way: the package's copy here, and what it said.
struct ProfilesController::Pending {
  Scratch scratch;  ///< the copy in the cache
  QString package;  ///< its path
  bool sealed = false;
  /// Read and waiting for its name: the profile unpacked, its key in it
  /// unprotected, removed with the last holder; and what the package said.
  std::shared_ptr<Shell::ProfilePackageStaging> tree;
  Shell::ProfilePackageImportRead read;
};

void ProfilesController::RemoveLeftPackages() {
  RemoveScratchDirectory(QString::fromLatin1(kScratchKind));
  // A package read and waiting for its name when the application was killed:
  // the profile unpacked, its key in it unprotected. One process, at its
  // start: none of them is in use.
  RemoveProfilePackageScratchDirs(ProfilesRoot(), "extract");
}

ProfilesController::ProfilesController(QObject* parent) : QObject(parent) {
  // The default profile's name is a translated one.
  connect(&LanguageRelay(), &ChangeRelay::SignalChanged, this,
          &ProfilesController::SignalChanged);
}

ProfilesController::~ProfilesController() = default;

auto ProfilesController::Profiles() const -> QVariantList {
  if (!ProfileSession::Loaded()) return {};
  const auto current = ProfileSession::Instance().Profile().Id();
  QVariantList list;
  for (const auto& entry : Registry().profiles) {
    // A phone has the installed root alone; the portable one is the
    // desktop's.
    if (entry.implicit && !IsInstalledRoot(entry)) continue;
    list.append(QVariantMap{
        {QStringLiteral("id"), entry.id},
        {QStringLiteral("name"), ProfileName(entry)},
        {QStringLiteral("current"), entry.id == current},
    });
  }
  return list;
}

auto ProfilesController::CurrentName() const -> QString {
  if (!ProfileSession::Loaded()) return {};
  // The desktop's name for it.
  return CurrentProfileDisplayName();
}

auto ProfilesController::Busy() const -> bool { return busy_; }

auto ProfilesController::MinPassphraseLength() -> int {
  return kMinSecretLength;
}

auto ProfilesController::secretLength(const QString& text) const -> int {
  return Shell::SecretCharacterCount(text);
}

QString ProfilesController::nameProblem(const QString& name) const {
  const auto problem = Shell::CheckProfileName(name, TakenNames());
  // Said here, where the button waits for no name: the desktop says nothing.
  if (problem == Shell::ProfileNameProblem::kEmpty) {
    return tr("Give the profile a name.");
  }
  return Shell::DescribeProfileNameProblem(problem);
}

QString ProfilesController::create(const QString& name) {
  if (const auto problem = nameProblem(name); !problem.isEmpty()) {
    emit SignalFailed(problem);
    return {};
  }
  const auto root = ProfilesRoot();
  const auto id = MintProfileDirectoryId(root);
  if (id.isEmpty()) {
    emit SignalFailed(tr("The profile could not be created."));
    return {};
  }
  // Keys of its own: what one makes a second profile for.
  const auto result = CreateProfile(root, id, name.trimmed(), true);
  if (!result.Ok()) {
    emit SignalFailed(tr("The profile could not be created.") + "\n\n" +
                      result.detail);
    return {};
  }
  emit SignalChanged();
  return id;
}

QString ProfilesController::exportFileName() const {
  // As the desktop offers it.
  return Shell::ProfilePackageFileName(CurrentName());
}

void ProfilesController::exportTo(const QUrl& url, const QString& passphrase) {
  export_to(url, GFBuffer(passphrase), Shell::SecretCharacterCount(passphrase));
}

void ProfilesController::holdExportPassphrase(const QString& passphrase) {
  dropExportPassphrase();
  export_secret_ = GFBuffer(passphrase);
  export_secret_length_ = Shell::SecretCharacterCount(passphrase);
}

void ProfilesController::exportHeldTo(const QUrl& url) {
  // Taken: whatever happens next, it is no longer held here.
  auto secret = std::exchange(export_secret_, GFBuffer());
  const auto length = std::exchange(export_secret_length_, 0);
  export_to(url, std::move(secret), length);
}

void ProfilesController::dropExportPassphrase() {
  export_secret_.Zeroize();
  export_secret_ = GFBuffer();
  export_secret_length_ = 0;
}

auto ProfilesController::HoldsExportPassphrase() const -> bool {
  return !export_secret_.Empty();
}

void ProfilesController::export_to(const QUrl& url, GFBuffer passphrase,
                                   int length) {
  // Said, not dropped: the page waits for the answer.
  if (busy_ || !ProfileSession::Loaded()) {
    emit SignalExported(
        false, tr("Another profile package is still being written or read."));
    return;
  }
  // Characters, as the desktop counts them: an emoji is one, not two.
  if (length < kMinSecretLength) {
    emit SignalExported(false, tr("Use a passphrase of at least %1 characters.")
                                   .arg(kMinSecretLength));
    return;
  }

  // Gathered here, on the thread that owns the key and the settings.
  auto request = GatherOpenProfileExport(CurrentName());
  if (request.secure_members.isEmpty()) {
    emit SignalExported(false, tr("The application key is not available, so "
                                  "the profile could not be packed."));
    return;
  }
  // Written here first, then copied where the picker said: the package code
  // writes to a path, and the document is a content:// one.
  request.dest_path = ScratchFile(QStringLiteral(".gfp"));
  request.protection = ProfilePackageProtection::kPIN;
  request.passphrase = std::move(passphrase);
  request.include_workspace = false;

  set_busy(true);
  const auto written = request.dest_path;
  // Held by each step: gone with the last one, whether or not this page
  // is still there to hear how it went.
  const auto scratch = Scratch::create(written);
  auto result = QSharedPointer<ProfilePackageWriteResult>::create();
  OffThread(
      this, kPackageRunner, u"mobile_profile_package"_s,
      [request = std::move(request), result, scratch]() mutable {
        *result = ExportProfilePackage(std::move(request));
      },
      [this, result, written, url, scratch]() {
        if (!result->ok) {
          set_busy(false);
          emit SignalExported(false, result->error);
          return;
        }
        CopyOffThread(written, LocalOrContent(url),
                      std::numeric_limits<qint64>::max(), this,
                      [this, scratch](CopyOutcome outcome) {
                        const auto copied = outcome == CopyOutcome::kCopied;
                        set_busy(false);
                        emit SignalExported(
                            copied, copied ? QString{}
                                           : tr("The file could not be saved "
                                                "there."));
                      });
      });
}

void ProfilesController::importFrom(const QUrl& url) {
  if (busy_ || !ProfileSession::Loaded()) {
    emit SignalImported(
        false, tr("Another profile package is still being written or read."),
        {}, {}, {});
    return;
  }
  pending_ = std::make_unique<Pending>();
  pending_->package = ScratchFile(QStringLiteral(".gfp"));
  pending_->scratch = Scratch::create(pending_->package);
  set_busy(true);
  // Copied in first: a document may be read only for a while, and the
  // package code reads a path. The copy holds it too: a page left while it
  // is written does not leave it behind.
  CopyOffThread(LocalOrContent(url), pending_->package,
                std::numeric_limits<qint64>::max(), this,
                [this, scratch = pending_->scratch](CopyOutcome copied) {
                  if (copied != CopyOutcome::kCopied || pending_ == nullptr) {
                    finish_import(false, tr("The file could not be read."));
                    return;
                  }
                  // The header alone: cheap, and it says whether a
                  // passphrase is needed.
                  const auto inspection =
                      InspectProfilePackage(pending_->package);
                  if (!inspection.Ok()) {
                    finish_import(false, inspection.detail);
                    return;
                  }
                  pending_->sealed = inspection.header.protection ==
                                     ProfilePackageProtection::kPIN;
                  if (pending_->sealed) {
                    set_busy(false);
                    emit SignalPassphraseNeeded({});
                    return;
                  }
                  read_package({});
                });
}

void ProfilesController::importWith(const QString& passphrase) {
  if (busy_ || pending_ == nullptr) {
    emit SignalImported(
        false, tr("Another profile package is still being written or read."),
        {}, {}, {});
    return;
  }
  set_busy(true);
  read_package(passphrase);
}

void ProfilesController::cancelImport() {
  if (busy_) return;
  pending_.reset();
}

void ProfilesController::importAs(const QString& name) {
  if (busy_ || pending_ == nullptr || pending_->tree == nullptr) {
    emit SignalImported(
        false, tr("Another profile package is still being written or read."),
        {}, {}, {});
    return;
  }
  // As a new profile is named, and the desktop names an import.
  if (const auto problem = nameProblem(name); !problem.isEmpty()) {
    emit SignalNameNeeded(name, problem);
    return;
  }
  set_busy(true);
  adopt(name.trimmed());
}

void ProfilesController::read_package(const QString& passphrase) {
  struct Outcome {
    Shell::ProfilePackageImportRead read;
    QString error;
  };

  const auto root = ProfilesRoot();
  const auto package = pending_->package;
  const auto scratch = pending_->scratch;
  auto staging = std::make_shared<Shell::ProfilePackageStaging>(root);
  if (staging->Path().isEmpty()) {
    finish_import(false, tr("A temporary folder could not be made."));
    return;
  }

  auto outcome = QSharedPointer<Outcome>::create();
  OffThread(
      this, kPackageRunner, u"mobile_profile_package"_s,
      [outcome, package, scratch, staging, secret = GFBuffer(passphrase)]() {
        // The extracted tree does not stay behind: it holds the profile's
        // key unprotected. Kept only while its name is asked for, by the
        // import waiting for it; else it goes with this work.
        outcome->read = Shell::ReadProfilePackageForImport(
            package, staging->Path(), secret);
        const auto& manifest = outcome->read.read.manifest;
        if (outcome->read.stage == Shell::ProfilePackageImportStage::kTooNew) {
          outcome->error = QObject::tr(
                               "This profile was made by a newer version of "
                               "GpgFrontend (%1).")
                               .arg(manifest.writer_version);
          return;
        }
      },
      [this, outcome, staging]() {
        const auto& read = outcome->read.read;
        if (outcome->read.stage ==
                Shell::ProfilePackageImportStage::kBadPassphrase &&
            pending_ != nullptr) {
          // Asked again, the copy kept.
          set_busy(false);
          emit SignalPassphraseNeeded(read.detail.isEmpty()
                                          ? tr("That passphrase does not "
                                               "open this file.")
                                          : read.detail);
          return;
        }
        if (!read.Ok()) {
          finish_import(false, read.detail);
          return;
        }
        if (outcome->read.stage != Shell::ProfilePackageImportStage::kRead ||
            pending_ == nullptr) {
          finish_import(false, outcome->error);
          return;
        }
        // Named by the person, as the desktop asks for the name: offered
        // one that is free here.
        pending_->tree = staging;
        pending_->read = outcome->read;
        set_busy(false);
        emit SignalNameNeeded(
            Shell::FreeProfileName(outcome->read.suggested_name, TakenNames()),
            {});
      });
}

void ProfilesController::adopt(const QString& name) {
  const auto tree = pending_->tree;
  const auto manifest = pending_->read.read.manifest;
  auto imported = QSharedPointer<Shell::ProfilePackageImported>::create();
  OffThread(
      this, kPackageRunner, u"mobile_profile_package"_s,
      [imported, tree, manifest, name, root = ProfilesRoot()]() {
        *imported = Shell::AdoptImportedProfilePackage(tree->Path(), root, name,
                                                       manifest);
      },
      [this, imported, name]() {
        if (!imported->error.isEmpty()) {
          finish_import(false, imported->error);
          return;
        }
        // Keys kept outside the profile never travel: said once. Not with
        // the desktop's advice to point it elsewhere, which a phone cannot
        // follow: its key databases live in the profile only.
        QString note;
        if (!imported->unavailable_database.isEmpty()) {
          note = QObject::tr("\"%1\" is unavailable")
                     .arg(imported->unavailable_database) +
                 "\n" +
                 QObject::tr(
                     "It pointed at keys kept outside the profile, "
                     "which stay on the other device.");
        }
        finish_import(true, {}, imported->id, name, note);
      });
}

void ProfilesController::finish_import(bool succeeded, const QString& error,
                                       const QString& id, const QString& name,
                                       const QString& note) {
  pending_.reset();
  set_busy(false);
  if (succeeded) emit SignalChanged();
  emit SignalImported(succeeded, error, id, name, note);
}

bool ProfilesController::switchTo(const QString& id) {
  if (busy_ || !ProfileSession::Loaded()) return false;
  bool known = false;
  for (const auto& entry : Registry().profiles) {
    known |= entry.id == id && (!entry.implicit || IsInstalledRoot(entry));
  }
  if (!known) {
    emit SignalFailed(tr("There is no such profile."));
    return false;
  }
  if (id == ProfileSession::Instance().Profile().Id()) return true;

  const auto file = ChosenProfileFile(InstalledRoot());
  QDir().mkpath(QFileInfo(file).absolutePath());
  QFile out(file);
  if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate) ||
      out.write(id.toUtf8()) != id.toUtf8().size()) {
    emit SignalFailed(tr("The choice could not be kept."));
    return false;
  }
  out.close();

  if (!g_restarter || !g_restarter()) {
    emit SignalFailed(
        tr("GpgFrontend could not start again. It opens this "
           "profile the next time it starts."));
    return false;
  }
  return true;
}

auto ProfilesController::ApplyChosenProfile(const QString& installed_root)
    -> bool {
  QFile in(ChosenProfileFile(installed_root));
  if (!in.open(QIODevice::ReadOnly)) return false;
  const auto id = QString::fromUtf8(in.read(256)).trimmed();
  in.close();

  if (id.isEmpty() || id == QLatin1StringView(kInstalledRootId)) {
    qunsetenv("GF_PROFILE");
    return false;
  }
  for (const auto& entry : ScanProfilesRoot(installed_root + "/profiles")) {
    if (entry.id == id) {
      qputenv("GF_PROFILE", id.toUtf8());
      return true;
    }
  }
  // Gone since: the default opens, and stays the choice.
  QFile::remove(in.fileName());
  return false;
}

auto ProfilesController::OpenDefaultProfile(const QString& installed_root)
    -> bool {
  const auto file = ChosenProfileFile(installed_root);
  if (QFile::exists(file) && !QFile::remove(file)) return false;
  return g_restarter && g_restarter();
}

auto ProfilesController::ChosenProfileFile(const QString& installed_root)
    -> QString {
  // Dot-named: never taken for a profile, and not inside any one of them.
  return installed_root + "/profiles/.chosen-profile";
}

void ProfilesController::SetRestarter(std::function<bool()> restarter) {
  g_restarter = std::move(restarter);
}

void ProfilesController::set_busy(bool busy) {
  if (busy_ == busy) return;
  busy_ = busy;
  emit SignalBusyChanged();
}

}  // namespace GpgFrontend::Mobile
