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

#include "openpgpapi/ApiUnlock.h"

#include "core/function/openpgp/AbstractKeyRepository.h"
#include "crypto/BiometricUnlock.h"
#include "shell/present/KeyPresentation.h"

namespace GpgFrontend::Mobile {

namespace {

void AskTyped(int channel, const QString& fpr, const GpgAbstractKeyPtr& key,
              const QString& purpose, const QString& error,
              ApiPassphrases& held, const std::function<qint64()>& now,
              const std::function<void(bool)>& done) {
  const auto& platform = Unlock();
  if (!platform.has_native_prompt || !platform.has_native_prompt()) {
    done(false);
    return;
  }
  SecretPromptSpec spec;
  spec.title = OpenPgpApiUnlock::tr("Unlock the key");
  spec.purpose = purpose;
  spec.key_name = Shell::KeyNameWithNickname(channel, key.get());
  spec.key_email = key != nullptr ? key->Email() : QString();
  spec.key_id = key != nullptr ? key->ID() : fpr;
  spec.error = error;
  spec.label = OpenPgpApiUnlock::tr("Passphrase");
  spec.show = OpenPgpApiUnlock::tr("Show passphrase");
  spec.ok = OpenPgpApiUnlock::tr("Unlock");
  spec.cancel = OpenPgpApiUnlock::tr("Cancel");
  platform.show_prompt(
      spec, [fpr, &held, now, done](SecretPromptAnswer answer) {
        if (!answer.secret.has_value() || answer.secret->Empty()) {
          done(false);
          return;
        }
        held.Hold(fpr, *answer.secret, now());
        done(true);
      });
}

}  // namespace

auto OpenPgpApiUnlock::Purpose(const QString& caller, const QString& action)
    -> QString {
  const auto name = caller.isEmpty() ? tr("An application") : caller;
  // The actions that need a secret key: decrypting, and the signing ones
  // (SIGN_AND_ENCRYPT, DETACHED_SIGN, CLEARTEXT_SIGN).
  const auto verb = action.section(QLatin1Char('.'), -1);
  if (verb == QLatin1String("DECRYPT_VERIFY")) {
    return tr("%1 asks to decrypt a message").arg(name);
  }
  if (verb.contains(QLatin1String("SIGN"))) {
    return tr("%1 asks to sign a message").arg(name);
  }
  return tr("%1 asks to use this key").arg(name);
}

void OpenPgpApiUnlock::Ask(int channel, const QString& fpr,
                           const QString& purpose, ApiPassphrases& held,
                           const std::function<qint64()>& now,
                           const std::function<void(bool)>& done) {
  if (fpr.isEmpty()) {
    done(false);
    return;
  }
  const auto key = AbstractKeyRepository::GetInstance(channel).GetKey(fpr);
  auto name = key != nullptr
                  ? key->UID() + QStringLiteral(" (") + key->ID() + ')'
                  : fpr;
  if (const auto nickname = Shell::KeyNickname(channel, key.get());
      !nickname.isEmpty()) {
    name = Shell::NicknameInText(nickname) + QStringLiteral(" \u00b7 ") + name;
  }
  const bool wrong = held.WasWrong(fpr);

  // The vault's entry for this key, as the passphrase sheet saves it.
  const auto entry =
      key != nullptr ? PassphraseEntryName(key->Fingerprint()) : QString();
  const auto& platform = Unlock();
  // The saved passphrase was turned down: changed elsewhere since. Forgotten,
  // as the passphrase sheet forgets one, or every call after the typed one
  // has expired would try it again.
  QString error;
  if (held.TakeWrongSaved(fpr) && !entry.isEmpty() && platform.forget_secret) {
    platform.forget_secret(entry);
    error =
        tr("The saved passphrase no longer works, so biometric unlock was "
           "turned off for this key.");
  } else if (wrong) {
    error = tr("The passphrase was wrong. Try again.");
  }
  if (!entry.isEmpty() && !wrong && platform.biometric_available &&
      platform.biometric_available() && platform.has_secret(entry)) {
    // Who asks and what for, as the typed prompt says it: one touch unlocks
    // the key for every allowed app, so the sheet has to tell them apart.
    const BiometricTexts texts{
        purpose.isEmpty() ? tr("Unlock the key") : purpose, name,
        tr("Use passphrase")};
    platform.open(
        entry, texts,
        [channel, fpr, key, purpose, &held, now, done](BiometricResult opened) {
          switch (opened.status) {
            case BiometricStatus::kOK:
              held.Hold(fpr, opened.secret, now(), true);
              done(true);
              return;
            case BiometricStatus::kUSE_FALLBACK:
            case BiometricStatus::kINVALIDATED:
            case BiometricStatus::kABSENT:
            case BiometricStatus::kUNAVAILABLE:
              AskTyped(channel, fpr, key, purpose, {}, held, now, done);
              return;
            case BiometricStatus::kCANCELLED:
            default:
              done(false);
              return;
          }
        });
    return;
  }
  AskTyped(channel, fpr, key, purpose, error, held, now, done);
}

}  // namespace GpgFrontend::Mobile
