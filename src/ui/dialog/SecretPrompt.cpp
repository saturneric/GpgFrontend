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

#include "ui/dialog/SecretPrompt.h"

#include "ui/dialog/AppKeyPinDialog.h"

namespace GpgFrontend::UI {

namespace {

/// Whether the mode has the user choose a secret rather than recall one. The
/// distinction decides three things at once — whether a confirmation field
/// exists, whether the length floor applies, and whether the irreversibility
/// warning is shown — so it is worth naming rather than repeating.
auto ChoosesASecret(SecretPromptMode mode) -> bool {
  return mode != SecretPromptMode::kUNLOCK;
}

/**
 * @brief Wording for the application key kept on this computer.
 *
 * Every string here goes through AppKeyPinDialog::tr() rather than
 * QObject::tr(), and that is not incidental. These twenty strings are already
 * translated into eight languages under the context
 * GpgFrontend::UI::AppKeyPinDialog; naming any other context would orphan all
 * of them at once, silently, with the prompts falling back to English. The
 * strings themselves are reproduced verbatim from the dialog they came from and
 * pinned by GFUiSecretPromptTextsTest, so generalising the dialog cannot
 * quietly reword a prompt that was already in front of users.
 */
auto AppKeyTexts(SecretPromptMode mode) -> SecretPromptTexts {
  SecretPromptTexts texts;

  switch (mode) {
    case SecretPromptMode::kUNLOCK:
      texts.window_title = AppKeyPinDialog::tr("Unlock Application Key");
      break;
    case SecretPromptMode::kCHANGE:
      texts.window_title = AppKeyPinDialog::tr("Change Application PIN");
      break;
    case SecretPromptMode::kSET:
      texts.window_title = AppKeyPinDialog::tr("Set an Application PIN");
      break;
  }

  texts.subtitle =
      ChoosesASecret(mode)
          ? AppKeyPinDialog::tr(
                "This PIN encrypts the application key on disk. You will be "
                "asked for it every time the application starts.")
          : AppKeyPinDialog::tr(
                "This application's key is protected by a PIN. Enter it to "
                "continue.");

  texts.current_label = mode == SecretPromptMode::kCHANGE
                            ? AppKeyPinDialog::tr("Current PIN")
                            : AppKeyPinDialog::tr("PIN");
  texts.new_label = mode == SecretPromptMode::kCHANGE
                        ? AppKeyPinDialog::tr("New PIN")
                        : AppKeyPinDialog::tr("PIN");
  texts.confirm_label = AppKeyPinDialog::tr("Confirm");
  texts.reveal_label = AppKeyPinDialog::tr("Show PIN");
  texts.strength_caption = AppKeyPinDialog::tr("Strength");

  texts.accept_button = mode == SecretPromptMode::kUNLOCK
                            ? AppKeyPinDialog::tr("Unlock")
                            : AppKeyPinDialog::tr("OK");

  // Unlocking is the startup prompt, where cancelling closes the application
  // rather than merely dismissing a dialog. Name the button after what it
  // does so the consequence is not a surprise. Settings asks for the same PIN
  // with AppKeyConfirmPinTexts(), where cancelling only cancels.
  if (mode == SecretPromptMode::kUNLOCK) {
    texts.cancel_button = AppKeyPinDialog::tr("Quit");
  }

  texts.hint =
      ChoosesASecret(mode)
          ? AppKeyPinDialog::tr("Use at least %1 characters.")
                .arg(kMinSecretLength)
          : AppKeyPinDialog::tr("This PIN cannot be recovered if it is lost.");

  // The one thing a user must understand before choosing a PIN: there is no
  // recovery path, because the key is encrypted with it and nothing else. Never
  // shown when unlocking, where that choice was made long ago.
  if (ChoosesASecret(mode)) {
    texts.warning = AppKeyPinDialog::tr(
        "If you forget this PIN, everything the application has encrypted "
        "becomes permanently unreadable. There is no recovery.");
  }

  texts.too_short_message =
      AppKeyPinDialog::tr("The PIN must be at least %1 characters.");
  texts.mismatch_message = AppKeyPinDialog::tr("The two PINs do not match.");
  // Deliberately left empty. A kCHANGE form with nothing in the current-PIN
  // field has always simply kept its accept button disabled and its hint up:
  // the user is mid-way through filling in a form, which is not yet a mistake
  // worth naming.
  texts.current_missing_message = {};

  return texts;
}

/**
 * @brief Wording for a profile file's passphrase.
 *
 * Deliberately never says "PIN". These are new strings with no translations to
 * preserve, so they go through QObject::tr() and take their own context.
 */
auto ProfilePackageTexts(SecretPromptMode mode) -> SecretPromptTexts {
  SecretPromptTexts texts;

  switch (mode) {
    case SecretPromptMode::kUNLOCK:
      texts.window_title = QObject::tr("Open a Profile File");
      texts.subtitle =
          QObject::tr("Enter the passphrase that opens this file.");
      texts.accept_button = QObject::tr("Open");
      // Deliberately empty. Everything the old hint said — that the file stays
      // unreadable until the passphrase opens it — the subtitle and the note's
      // caveat already say, and a prompt that says one thing three ways is how
      // the sentence that matters stops being read. The message row stays for
      // the retry message, which is the only thing left worth putting there.
      texts.hint = {};
      break;

    case SecretPromptMode::kSET:
    case SecretPromptMode::kCHANGE:
      texts.window_title = QObject::tr("Protect This Profile File");
      texts.subtitle =
          QObject::tr("Choose the passphrase this file will be sealed with.");
      texts.accept_button = QObject::tr("Save");
      // Said because it is otherwise unsaid: this prompt does not verify the
      // old passphrase, it replaces it. Someone re-typing what they believe the
      // file already uses can hand it a new one without ever being told.
      texts.hint = QObject::tr(
          "A different passphrase replaces the old one, which will no longer "
          "open this file.");
      texts.warning = QObject::tr(
          "If you lose this passphrase, this file can never be opened again.");
      break;
  }

  texts.current_label = QObject::tr("Passphrase");
  texts.new_label = QObject::tr("Passphrase");
  texts.confirm_label = QObject::tr("Repeat");
  texts.reveal_label = QObject::tr("Show passphrase");
  texts.strength_caption = QObject::tr("Strength");

  texts.too_short_message =
      QObject::tr("The passphrase must be at least %1 characters.");
  texts.mismatch_message = QObject::tr("The two entries do not match.");
  texts.current_missing_message = {};

  return texts;
}

/**
 * @brief Wording for the PIN that seals a key package's key file.
 *
 * A PIN, because that is what the import prompt has always called it, and the
 * word typed at import has to be the word chosen at export. New strings, so
 * they take QObject::tr()'s context like the profile file's.
 */
auto KeyPackageTexts(SecretPromptMode mode) -> SecretPromptTexts {
  SecretPromptTexts texts;

  if (mode == SecretPromptMode::kUNLOCK) {
    texts.window_title = QObject::tr("Import Key Package");
    texts.subtitle = QObject::tr("Enter the PIN that opens this key file.");
    texts.accept_button = QObject::tr("Import");
  } else {
    texts.window_title = QObject::tr("Protect This Key Package");
    texts.subtitle =
        QObject::tr("Choose the PIN that will seal the package's key file.");
    texts.accept_button = QObject::tr("Save");
    texts.hint =
        QObject::tr("Use at least %1 characters.").arg(kMinSecretLength);
    texts.warning = QObject::tr(
        "If you lose this PIN, the key package can never be opened again.");
  }

  texts.current_label = QObject::tr("PIN");
  texts.new_label = QObject::tr("PIN");
  texts.confirm_label = QObject::tr("Repeat");
  texts.reveal_label = QObject::tr("Show PIN");
  texts.strength_caption = QObject::tr("Strength");
  texts.generate_label = QObject::tr("Generate a strong PIN");

  texts.too_short_message =
      QObject::tr("The PIN must be at least %1 characters.");
  texts.mismatch_message = QObject::tr("The two entries do not match.");
  texts.current_missing_message = {};

  return texts;
}

}  // namespace

auto DefaultSecretPromptTexts(SecretPromptSubject subject,
                              SecretPromptMode mode) -> SecretPromptTexts {
  switch (subject) {
    case SecretPromptSubject::kAppKey:
      return AppKeyTexts(mode);
    case SecretPromptSubject::kProfilePackage:
      return ProfilePackageTexts(mode);
    case SecretPromptSubject::kKeyPackage:
      return KeyPackageTexts(mode);
  }
  return ProfilePackageTexts(mode);
}

auto AppKeyConfirmPinTexts() -> SecretPromptTexts {
  auto texts = AppKeyTexts(SecretPromptMode::kUNLOCK);
  texts.window_title = AppKeyPinDialog::tr("Confirm Your PIN");
  texts.subtitle = AppKeyPinDialog::tr(
      "Enter the current PIN to change how the application key is "
      "protected.");
  texts.accept_button = AppKeyPinDialog::tr("Continue");
  // Cancelling here only keeps the protection as it is; the platform's own
  // word says so.
  texts.cancel_button = {};
  return texts;
}

}  // namespace GpgFrontend::UI
