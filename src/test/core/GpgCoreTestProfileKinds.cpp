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

#include <gtest/gtest.h>

#include <QDir>

#include "core/profile/Profile.h"
#include "core/utils/BuildInfoUtils.h"

namespace GpgFrontend::Test {

// Every question below used to be a comparison against a kind enum somewhere
// else in the codebase — in the settings station, in the key manager, in the
// launcher — and each one was a place where a new shape of profile could be
// forgotten. They are now answered by the profile itself, and this is the
// table.

namespace {

constexpr auto kInstalledRoot = "/data/classic";
constexpr auto kPortableRoot = "/media/usb/GpgFrontend";

}  // namespace

// ------------------------------------------------------------- the keychain

TEST(ProfileKindsTest, OnlyProfilesThatStayHereMayUseTheKeychain) {
  // A key sealed with one machine's credential store cannot be opened on
  // another, so honouring the request would strand the profile rather than
  // protect it.
  EXPECT_TRUE(InstalledRootProfile(kInstalledRoot).AllowsSystemKeychain());

  // A named profile stays here only where the build does: a portable one keeps
  // its profiles in the directory it travels with.
  EXPECT_EQ(PersistProfile("work", QString(kInstalledRoot) + "/profiles/work")
                .AllowsSystemKeychain(),
            !IsPortableBuild());

  EXPECT_FALSE(PortableRootProfile(kPortableRoot).AllowsSystemKeychain());
  EXPECT_FALSE(
      PackagedProfile("/tmp/work.gfp", "/srv/profiles").AllowsSystemKeychain());
  EXPECT_FALSE(EphemeralProfile("/srv/profiles").AllowsSystemKeychain());
}

// -------------------------------------------------------------- key rotation

TEST(ProfileKindsTest, APackagedProfileNeverRotatesItsKey) {
  // A rotated key would be written into storage this process deletes on the
  // way out, taking everything it had encrypted with it.
  EXPECT_FALSE(
      PackagedProfile("/tmp/work.gfp", "/srv/profiles").AllowsKeyRotation());
  EXPECT_FALSE(EphemeralProfile("/srv/profiles").AllowsKeyRotation());

  EXPECT_TRUE(InstalledRootProfile(kInstalledRoot).AllowsKeyRotation());
  EXPECT_TRUE(PortableRootProfile(kPortableRoot).AllowsKeyRotation());
  EXPECT_TRUE(PersistProfile("work", QString(kInstalledRoot) + "/profiles/work")
                  .AllowsKeyRotation());
}

// ------------------------------------------------------------ where settings

TEST(ProfileKindsTest, RootedProfilesAreIniBackedOnEveryPlatform) {
  // Assertable unconditionally, unlike the platform branch it replaced: a
  // native store is keyed only by organization and application name, so every
  // profile would share one registry key or plist, and the file would sit
  // outside the profile root where no package could carry it.
  PortableRootProfile portable("/srv/p");
  PersistProfile persist("work", "/srv/p");
  PackagedProfile packaged("/tmp/work.gfp", "/srv/profiles");

  EXPECT_EQ(portable.SettingsFilePath(), QString("/srv/p/config/config.ini"));
  EXPECT_EQ(persist.SettingsFilePath(), QString("/srv/p/config/config.ini"));
  EXPECT_EQ(packaged.SettingsFilePath(),
            packaged.Root() + "/config/config.ini");
}

TEST(ProfileKindsTest, TheInstalledRootKeepsItsPlatformStore) {
  const auto path = InstalledRootProfile("/srv/p").SettingsFilePath();
#ifdef Q_OS_WINDOWS
  EXPECT_TRUE(path.endsWith("/config.ini"));
#else
  // empty means "use the native QSettings store", which is what every existing
  // POSIX installation already writes to
  EXPECT_TRUE(path.isEmpty());
#endif
}

// ------------------------------------------------------------- the registry

TEST(ProfileKindsTest, OnlyAPersistedProfileBelongsInTheRegistry) {
  // The two roots exist whether or not the registry has heard of them, and a
  // packaged profile is deliberately never recorded — the profile manager lists
  // what this machine keeps.
  EXPECT_TRUE(PersistProfile("work", QString(kInstalledRoot) + "/profiles/work")
                  .IsRegistrable());

  EXPECT_FALSE(InstalledRootProfile(kInstalledRoot).IsRegistrable());
  EXPECT_FALSE(PortableRootProfile(kPortableRoot).IsRegistrable());
  EXPECT_FALSE(
      PackagedProfile("/tmp/work.gfp", "/srv/profiles").IsRegistrable());
  EXPECT_FALSE(EphemeralProfile("/srv/profiles").IsRegistrable());
}

// ---------------------------------------------------------- disposable trees

TEST(ProfileKindsTest, OnlySessionProfilesAreTransient) {
  EXPECT_TRUE(PackagedProfile("/tmp/work.gfp", "/srv/profiles").IsTransient());
  EXPECT_TRUE(EphemeralProfile("/srv/profiles").IsTransient());

  EXPECT_FALSE(InstalledRootProfile(kInstalledRoot).IsTransient());
  EXPECT_FALSE(PortableRootProfile(kPortableRoot).IsTransient());
  EXPECT_FALSE(
      PersistProfile("work", QString(kInstalledRoot) + "/profiles/work")
          .IsTransient());
}

// --------------------------------------------------------------- relaunching

TEST(ProfileKindsTest, EachShapeKnowsWhatReopensItInANewProcess) {
  // Two profiles cannot share a process, so opening one is always a launch, and
  // the profile is the one place that knows what to put on the command line.
  EXPECT_EQ(PersistProfile("work", "/srv/p").LaunchArguments(),
            QStringList({"--profile", "work"}));

  EXPECT_EQ(PackagedProfile("/tmp/work.gfp", "/srv/profiles").LaunchArguments(),
            QStringList({"/tmp/work.gfp"}));

  // Nothing names a temporary profile, so reopening one makes another.
  EXPECT_EQ(EphemeralProfile("/srv/profiles").LaunchArguments(),
            QStringList({kTemporaryProfileOption}));

  // The two implicit profiles are what the resolver picks when nothing is
  // named, so naming them would only pin a decision that is already made.
  EXPECT_TRUE(InstalledRootProfile(kInstalledRoot).LaunchArguments().isEmpty());
  EXPECT_TRUE(PortableRootProfile(kPortableRoot).LaunchArguments().isEmpty());
}

// ------------------------------------------------------------------ policy

TEST(ProfileKindsTest, PortableIsSelfContainedWhateverItsMarkerSays) {
  // For this shape the location *is* the decision: a marker saying otherwise
  // came from a profile that was copied here.
  PortableRootProfile portable(kPortableRoot);
  EXPECT_TRUE(portable.Policy().self_contained);

  ProfileMarker marker;
  marker.self_contained = false;
  portable.ApplyMarkerPolicy(marker);
  EXPECT_TRUE(portable.Policy().self_contained);
}

TEST(ProfileKindsTest, EveryOtherShapeTakesThePolicyFromItsMarker) {
  PersistProfile persist("work", "/srv/p");
  EXPECT_FALSE(persist.Policy().self_contained);

  ProfileMarker marker;
  marker.self_contained = true;
  persist.ApplyMarkerPolicy(marker);
  EXPECT_TRUE(persist.Policy().self_contained);
}

// ------------------------------------------------------- roots hold profiles

TEST(ProfileKindsTest, ARootIsWhereThePersistedProfilesLive) {
  // This is what makes a root profile special: it is the directory that
  // contains the others, which is why there are only ever two of them.
  EXPECT_EQ(InstalledRootProfile(kInstalledRoot).ProfilesDir(),
            QString(kInstalledRoot) + "/profiles");
  EXPECT_EQ(PortableRootProfile(kPortableRoot).ProfilesDir(),
            QString(kPortableRoot) + "/profiles");
}

// --------------------------------------------------------- selection to type

TEST(ProfileKindsTest, EverySelectionProducesTheMatchingProfile) {
  ProfileSelection selection;
  selection.profiles_root = QString(kInstalledRoot) + "/profiles";

  selection.kind = ProfileKind::kINSTALLED_ROOT;
  selection.root = kInstalledRoot;
  EXPECT_EQ(MakeProfile(selection)->Kind(), ProfileKind::kINSTALLED_ROOT);

  selection.kind = ProfileKind::kPORTABLE_ROOT;
  selection.root = kPortableRoot;
  EXPECT_EQ(MakeProfile(selection)->Kind(), ProfileKind::kPORTABLE_ROOT);

  selection.kind = ProfileKind::kPERSIST;
  selection.id = "work";
  selection.root = QString(kInstalledRoot) + "/profiles/work";
  EXPECT_EQ(MakeProfile(selection)->Kind(), ProfileKind::kPERSIST);
  EXPECT_EQ(MakeProfile(selection)->Id(), QString("work"));

  selection.kind = ProfileKind::kPACKAGED;
  selection.package_path = "/tmp/work.gfp";
  const auto packaged = MakeProfile(selection);
  EXPECT_EQ(packaged->Kind(), ProfileKind::kPACKAGED);
  // A package's lock root is derived from its own path, so it is known before
  // anything is extracted — which is what lets the loader lock it first.
  EXPECT_EQ(packaged->LockRoot(), ProfileSessionRoot(selection.profiles_root,
                                                     selection.package_path));

  selection.kind = ProfileKind::kEPHEMERAL;
  const auto temporary = MakeProfile(selection);
  EXPECT_EQ(temporary->Kind(), ProfileKind::kEPHEMERAL);
  // Locked inside the profiles root like a package, behind a dot so the
  // registry scan never lists it.
  EXPECT_TRUE(temporary->LockRoot().startsWith(selection.profiles_root + "/."));
}

// ------------------------------------------------------- temporary profiles

TEST(ProfileKindsTest, ATemporaryProfileIsAlwaysSelfContained) {
  // A throwaway profile that reached for the user's real keyring would leave
  // its changes there after the window had gone -- whatever a marker says.
  EphemeralProfile temporary("/srv/profiles");
  EXPECT_TRUE(temporary.Policy().self_contained);

  ProfileMarker marker;
  marker.self_contained = false;
  temporary.ApplyMarkerPolicy(marker);
  EXPECT_TRUE(temporary.Policy().self_contained);
}

TEST(ProfileKindsTest, EveryTemporaryProfileIsANewOne) {
  // Nothing identifies one but its anchor, so two launches must never meet.
  EphemeralProfile first("/srv/profiles");
  EphemeralProfile second("/srv/profiles");

  EXPECT_NE(first.LockRoot(), second.LockRoot());
  EXPECT_NE(first.Id(), second.Id());
  EXPECT_TRUE(first.Id().startsWith("."));

  // No storage until it is mounted, exactly like a package.
  EXPECT_TRUE(first.Root().isEmpty());
}

TEST(ProfileKindsTest, EveryProfileLocksWhereItIsStoredExceptAPackage) {
  // For everything whose storage is simply where it lives, the two are one
  // question and must stay one answer.
  ProfileSelection selection;
  selection.profiles_root = QString(kInstalledRoot) + "/profiles";

  for (const auto kind : {ProfileKind::kINSTALLED_ROOT,
                          ProfileKind::kPORTABLE_ROOT, ProfileKind::kPERSIST}) {
    selection.kind = kind;
    selection.id = "work";
    selection.root = kind == ProfileKind::kPORTABLE_ROOT
                         ? kPortableRoot
                         : QString(kInstalledRoot);
    if (kind == ProfileKind::kPERSIST) {
      selection.root = QString(kInstalledRoot) + "/profiles/work";
    }

    const auto profile = MakeProfile(selection);
    EXPECT_EQ(profile->LockRoot(), profile->Root())
        << "kind: " << ProfileKindToString(kind).toStdString();
  }
}

TEST(ProfileKindsTest, APackageLockRootDoesNotDependOnWhereItIsStored) {
  // The reason the two are separate at all. Storage is chosen by probing for
  // somewhere the platform does not leave the tree readable, and probes differ
  // between processes — XDG_RUNTIME_DIR unset under `su -`, encryption refused
  // on one volume and not another. If the lock followed the storage, two
  // windows could each conclude they were the only one holding a package and
  // both write back over the other.
  ProfileSelection selection;
  selection.kind = ProfileKind::kPACKAGED;
  selection.profiles_root = QString(kInstalledRoot) + "/profiles";
  selection.package_path = "/tmp/work.gfp";

  const auto first = MakeProfile(selection);
  const auto second = MakeProfile(selection);

  // Two processes, no shared state, same answer.
  EXPECT_FALSE(first->LockRoot().isEmpty());
  EXPECT_EQ(first->LockRoot(), second->LockRoot());

  // And asking one of them for storage does not move the other's lock.
  second->MakeAccessor();
  EXPECT_EQ(first->LockRoot(), second->LockRoot());
}

TEST(ProfileKindsTest, APackageHandsOutOneStorageDriver) {
  // The loader asks for an accessor more than once, and every caller has to be
  // handed the same storage: choosing where a session goes is a decision, and a
  // decision taken twice is two decisions.
  ProfileSelection selection;
  selection.kind = ProfileKind::kPACKAGED;
  selection.profiles_root = QString(kInstalledRoot) + "/profiles";
  selection.package_path = "/tmp/work.gfp";

  const auto packaged = MakeProfile(selection);
  const auto first = packaged->MakeAccessor();
  const auto second = packaged->MakeAccessor();

  ASSERT_FALSE(first.isNull());
  EXPECT_EQ(first.data(), second.data());
  EXPECT_EQ(first->PathOf(ProfileArea::kRoot), packaged->Root());
}

TEST(ProfileKindsTest, AnEphemeralProfileMintsItsAnchorUnlessGivenOne) {
  // The anchor is the lock root; Root() stays empty until storage exists.
  const QString root = "/x/profiles";
  static const QRegularExpression kMinted(
      u"^/x/profiles/\\.tmp-[0-9a-f]{16}$"_s);

  // Every launch a new one, as before.
  const EphemeralProfile first(root);
  const EphemeralProfile second(root);
  EXPECT_TRUE(kMinted.match(first.LockRoot()).hasMatch())
      << first.LockRoot().toStdString();
  EXPECT_NE(first.LockRoot(), second.LockRoot());

  // A well-formed anchor is kept, so the same paths come back every launch.
  const EphemeralProfile fixed(root, {}, "0123456789abcdef");
  EXPECT_EQ(fixed.LockRoot(), "/x/profiles/.tmp-0123456789abcdef");
  EXPECT_EQ(fixed.Id(), ".tmp-0123456789abcdef");

  // Anything else cannot steer the path: it is minted instead.
  for (const auto* bad : {"", "0123456789ABCDEF", "0123456789abcde",
                          "../../../etc/xx", "0123456789abcdefg"}) {
    const EphemeralProfile minted(root, {}, bad);
    EXPECT_TRUE(kMinted.match(minted.LockRoot()).hasMatch())
        << bad << " -> " << minted.LockRoot().toStdString();
  }
}

}  // namespace GpgFrontend::Test
