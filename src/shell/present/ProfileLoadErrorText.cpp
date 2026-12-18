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

#include "shell/present/ProfileLoadErrorText.h"

#include "core/function/SystemSecretStore.h"
#include "core/profile/ProfileAreaTraits.h"
#include "core/profile/ProfileSession.h"

namespace GpgFrontend {

auto DescribeProfileLoadError(const ProfileLoadError& error)
    -> std::optional<ProfileLoadErrorText> {
  const auto subject = QDir::toNativeSeparators(error.subject);

  switch (error.failure) {
    case ProfileLoadFailure::kCANCELLED:
      // The user backed out on purpose; saying so again would be nagging.
      return std::nullopt;

    case ProfileLoadFailure::kSELECTION_INVALID:
      return ProfileLoadErrorText{QObject::tr("Cannot Open Profile"),
                                  error.detail};

    case ProfileLoadFailure::kALREADY_OPEN:
      return ProfileLoadErrorText{
          QObject::tr("Profile Is Already Open"),
          QObject::tr("This profile is already open in another window.") +
              "\n\n" + subject};

    case ProfileLoadFailure::kLOCK_UNAVAILABLE:
      return ProfileLoadErrorText{
          QObject::tr("Cannot Lock Profile"),
          QObject::tr("The lock file at %1 could not be created.")
                  .arg(subject) +
              "\n" + QObject::tr("Please check your storage and permissions.")};

    case ProfileLoadFailure::kNOT_A_PACKAGE:
    case ProfileLoadFailure::kPACKAGE_MALFORMED:
    case ProfileLoadFailure::kMOUNT_FAILED:
      return ProfileLoadErrorText{QObject::tr("Cannot Open Profile"),
                                  error.detail + "\n\n" + subject};

    case ProfileLoadFailure::kSTORAGE_UNAVAILABLE: {
      // Every reason verbatim. "This machine cannot" is not something anyone
      // can act on; "/dev/shm: not a RAM-backed filesystem" is, and it is the
      // difference between a bug report and a settings change.
      auto text = QObject::tr(
          "This profile is set to open only in storage that is not "
          "left readable on this disk, and none is available "
          "here.");
      if (!error.detail.isEmpty()) text += "\n\n" + error.detail;
      text += "\n\n" + QObject::tr(
                           "Change 'Profile package storage' in Settings to "
                           "allow an ordinary temporary folder.");

      return ProfileLoadErrorText{QObject::tr("Cannot Open Profile Safely"),
                                  text};
    }

    case ProfileLoadFailure::kSTORAGE_FULL:
      return ProfileLoadErrorText{
          QObject::tr("Not Enough Room"),
          QObject::tr("There was not enough room to unpack this profile.") +
              (error.detail.isEmpty()
                   ? QString()
                   : "\n\n" + QObject::tr("Storage: %1").arg(error.detail)) +
              "\n\n" +
              QObject::tr("The file itself is fine — free some space and try "
                          "again.")};

    case ProfileLoadFailure::kPACKAGE_TOO_LARGE:
      return ProfileLoadErrorText{
          QObject::tr("This Profile File Is Too Large"),
          QObject::tr("Opening a profile file needs to hold all of it in "
                      "memory at once, and this one is bigger than this "
                      "version can manage.") +
              (error.detail.isEmpty()
                   ? QString()
                   : "\n\n" +
                         QObject::tr("Size / limit: %1").arg(error.detail)) +
              "\n\n" +
              QObject::tr("Nothing has been unpacked. This version cannot "
                          "create a file this large either, so it was made "
                          "somewhere else or has been damaged.")};

    case ProfileLoadFailure::kPACKAGE_TAMPERED:
      return ProfileLoadErrorText{QObject::tr("This File Has Been Altered"),
                                  error.detail + "\n\n" + subject};

    case ProfileLoadFailure::kTOO_NEW:
    case ProfileLoadFailure::kUPGRADE_REFUSED: {
      const auto writer =
          error.actor.isEmpty() ? QObject::tr("a newer version") : error.actor;
      return ProfileLoadErrorText{
          error.failure == ProfileLoadFailure::kTOO_NEW
              ? QObject::tr("Profile Is Too New")
              : QObject::tr("Profile Cannot Be Opened"),
          QObject::tr("This application data was last used by %1, which stores "
                      "it in a format this version does not understand.")
                  .arg(writer) +
              "\n\n" + error.detail + "\n\n" +
              QObject::tr("Continuing would damage it. Please use %1 or later, "
                          "or start this version with a different profile.")
                  .arg(writer) +
              "\n\n" + QObject::tr("Data folder: %1").arg(subject)};
    }

    case ProfileLoadFailure::kUPGRADE_FAILED:
      return ProfileLoadErrorText{
          QObject::tr("Profile Upgrade Failed"),
          QObject::tr("Upgrading this profile stopped at step '%1'.")
                  .arg(error.actor) +
              "\n\n" + error.detail + "\n\n" +
              QObject::tr("The profile is intact. Please report this.")};

    case ProfileLoadFailure::kKEY_WRITE_FAILED:
      // Continuing would be silent data loss: everything encrypted during this
      // session gets a key ID that no longer exists on the next start, so it
      // would come back as unreadable rather than merely unsaved.
      return ProfileLoadErrorText{
          QObject::tr("Save Key Failed"),
          QObject::tr("The application secure key could not be saved: %1")
                  .arg(error.detail) +
              "\n" +
              QObject::tr("Anything saved now would be unreadable after a "
                          "restart, so the application will not continue. "
                          "Please check your storage and permissions.")};

    case ProfileLoadFailure::kKEY_DECRYPT_FAILED:
      // A wrong PIN is caught and retried before the key loader ever runs, so
      // reaching here means the key file itself will not decrypt.
      return ProfileLoadErrorText{
          QObject::tr("App Secure Key Error"),
          QObject::tr("Failed to decrypt the application secure key. The key "
                      "file may be corrupted.") +
              "\n" + QObject::tr("Please clear the secure key and try again.")};

    case ProfileLoadFailure::kKEY_READ_FAILED:
      return ProfileLoadErrorText{
          QObject::tr("App Secure Key Error"),
          QObject::tr(
              "Failed to read the application secure key from disk at: %1")
                  .arg(error.detail) +
              "\n" +
              QObject::tr(
                  "Please ensure the key file exists and is "
                  "accessible, or try re-initializing the secure key.")};

    case ProfileLoadFailure::kKEY_GENERATE_FAILED:
      return ProfileLoadErrorText{
          QObject::tr("Secure Key Generation Failed"),
          QObject::tr("Failed to generate an application secure key.") + "\n" +
              QObject::tr("Please check your system's cryptography support.")};

    case ProfileLoadFailure::kKEY_IO_FAILED:
      return ProfileLoadErrorText{
          QObject::tr("App Secure Key Error"),
          QObject::tr("The application secure key at %1 could not be read or "
                      "rewritten.")
                  .arg(error.detail) +
              "\n" + QObject::tr("Please check your storage and permissions.")};

    case ProfileLoadFailure::kKEY_STORE_LOCKED: {
      // Not the lost-key case: the store did not answer, which says nothing
      // about whether the secret is still in it. So no word of resetting.
      auto text = QObject::tr(
          "The secret that opens this profile's key is kept in the system "
          "credential store, which could not be reached. Nothing has been "
          "lost.");
      if (!error.detail.isEmpty()) text += "\n\n" + error.detail;
      text += "\n\n" + QObject::tr(
                           "Make sure the credential store is available and "
                           "unlocked, then start the application again.");
      return ProfileLoadErrorText{QObject::tr("Credential Store Unavailable"),
                                  text};
    }

    case ProfileLoadFailure::kKEY_LOCKED_OUT:
      // The offer to reset was already made and declined; quitting leaves the
      // key intact so the keychain can be unlocked and the start retried.
      return std::nullopt;
  }
  return std::nullopt;
}

auto BuildProfileLockConflictTexts(const ProfileLockResult& held)
    -> ProfileLockConflictTexts {
  const auto held_by =
      held.pid != 0
          ? QObject::tr("Process %1 on %2")
                .arg(held.pid)
                .arg(held.host.isEmpty() ? QObject::tr("this computer")
                                         : held.host)
          : QObject::tr("Another process");

  return {
      QObject::tr("Profile Is Already Open"),
      QObject::tr("Opening it twice would corrupt its stored data."),
      {
          {.caption = QObject::tr("Profile"), .value = held.path, .path = true},
          {.caption = QObject::tr("Held by"), .value = held_by},
      },
      // What forcing the lock actually risks, read before the choice rather
      // than in a second box after it.
      QObject::tr("Only do this if you are certain no other GpgFrontend "
                  "window has this profile open. If one does, both copies "
                  "will corrupt the profile's stored data."),
  };
}

auto DescribeProfileKeyReset(ProfileKeyResetReason reason)
    -> std::optional<ProfileKeyResetText> {
  switch (reason) {
    case ProfileKeyResetReason::kKEYCHAIN_SECRET_LOST:
#if defined(Q_OS_ANDROID)
      // No keychain to unlock on a phone: the key is gone from the device's
      // secure storage, and a package exported earlier is the only copy
      // left. In the phone's words, which its catalog keeps.
      return ProfileKeyResetText{
          .title = QObject::tr("Secure Key Unavailable"),
          .text = QCoreApplication::translate(
              "ConfirmSheet",
              "The key that opens this profile is no longer in this "
              "device's secure storage."),
          .informative = QCoreApplication::translate(
              "ConfirmSheet",
              "Resetting the key lets the application start, but everything "
              "it previously encrypted becomes permanently unreadable. If you "
              "exported this profile as a package, you can import it after "
              "resetting."),
          .detail = SystemSecretStoreReason(),
          .reset_label = QObject::tr("Reset Secure Key"),
      };
#endif
#if defined(Q_OS_WINDOWS) || defined(Q_OS_MACOS)
      // A store that is locked, or does not answer, is asked again and never
      // reaches this prompt (ProfileLoader, kASK_RETRY): here the secret is
      // really gone, and unlocking it is no way out.
      return ProfileKeyResetText{
          .title = QObject::tr("Secure Key Unavailable"),
          .text = QObject::tr("The application key is protected by a secret "
                              "kept in the system keychain, and that secret "
                              "could not be read."),
          .informative =
              QObject::tr("The secret is no longer in the system keychain. "
                          "This usually means the keychain was reset, or this "
                          "profile was copied from another computer or user "
                          "account.") +
              "\n\n" +
              QObject::tr("Resetting the key lets the application start, but "
                          "everything it previously encrypted becomes "
                          "permanently unreadable."),
          .detail = SystemSecretStoreReason(),
          .reset_label = QObject::tr("Reset Secure Key"),
      };
#endif
      // The store's own message is the only thing that tells a keyring that
      // refused to unlock from a profile carried over from another machine.
      return ProfileKeyResetText{
          .title = QObject::tr("Secure Key Unavailable"),
          .text = QObject::tr("The application key is protected by a secret "
                              "kept in the system keychain, and that secret "
                              "could not be read."),
          .informative =
              QObject::tr("This usually means the keychain is locked, was "
                          "reset, or this profile was copied from another "
                          "computer or user account.") +
              "\n\n" +
              QObject::tr("You can unlock the keychain and start the "
                          "application again. Resetting the key instead lets "
                          "the application start, but everything it "
                          "previously encrypted becomes permanently "
                          "unreadable."),
          .detail = SystemSecretStoreReason(),
          .reset_label = QObject::tr("Reset Secure Key"),
      };
    case ProfileKeyResetReason::kKEY_FILE_MISSING:
      return ProfileKeyResetText{
          .title = QObject::tr("Secure Key Missing"),
          .text = QObject::tr("The application key file is missing, but this "
                              "profile still holds settings and data "
                              "encrypted with it."),
          .informative =
              QObject::tr("This usually means the data folder was restored or "
                          "copied without the key file.") +
              "\n\n" +
              QObject::tr("You can quit, put the key file back from your "
                          "backup, and start the application again. Creating "
                          "a new key instead lets the application start, but "
                          "everything it previously encrypted becomes "
                          "permanently unreadable."),
          .detail = QObject::tr("Expected key file: %1")
                        .arg(ProfileSession::Instance().Accessor().PathOf(
                            ProfileArea::kSecure, kProfileRootKeyName)),
          .reset_label = QObject::tr("Create New Key"),
      };
    case ProfileKeyResetReason::kPIN_FORGOTTEN:
      return std::nullopt;
  }
  return std::nullopt;
}

}  // namespace GpgFrontend
