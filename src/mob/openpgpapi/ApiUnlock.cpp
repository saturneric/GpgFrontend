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

namespace GpgFrontend::Mobile {

namespace {

void AskTyped(const QString& fpr, const QString& name, bool wrong,
              ApiPassphrases& held, const std::function<qint64()>& now,
              const std::function<void(bool)>& done) {
  const auto& platform = Unlock();
  if (!platform.has_native_prompt || !platform.has_native_prompt()) {
    done(false);
    return;
  }
  SecretPromptSpec spec;
  spec.title = OpenPgpApiUnlock::tr("Unlock the key");
  spec.message = name;
  spec.error =
      wrong ? OpenPgpApiUnlock::tr("The passphrase was wrong. Try again.")
            : QString();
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

void OpenPgpApiUnlock::Ask(int channel, const QString& fpr,
                           ApiPassphrases& held,
                           const std::function<qint64()>& now,
                           const std::function<void(bool)>& done) {
  if (fpr.isEmpty()) {
    done(false);
    return;
  }
  const auto key = AbstractKeyRepository::GetInstance(channel).GetKey(fpr);
  const auto name = key != nullptr
                        ? key->UID() + QStringLiteral(" (") + key->ID() + ')'
                        : fpr;
  const bool wrong = held.WasWrong(fpr);

  // The vault's entry for this key, as the passphrase sheet saves it.
  const auto entry =
      key != nullptr ? PassphraseEntryName(key->Fingerprint()) : QString();
  const auto& platform = Unlock();
  if (!entry.isEmpty() && !wrong && platform.biometric_available &&
      platform.biometric_available() && platform.has_secret(entry)) {
    const BiometricTexts texts{tr("Unlock the key"), name,
                               tr("Use passphrase")};
    platform.open(entry, texts,
                  [fpr, name, &held, now, done](BiometricResult opened) {
                    switch (opened.status) {
                      case BiometricStatus::kOK:
                        held.Hold(fpr, opened.secret, now());
                        done(true);
                        return;
                      case BiometricStatus::kUSE_FALLBACK:
                      case BiometricStatus::kINVALIDATED:
                      case BiometricStatus::kABSENT:
                      case BiometricStatus::kUNAVAILABLE:
                        AskTyped(fpr, name, false, held, now, done);
                        return;
                      case BiometricStatus::kCANCELLED:
                      default:
                        done(false);
                        return;
                    }
                  });
    return;
  }
  AskTyped(fpr, name, wrong, held, now, done);
}

}  // namespace GpgFrontend::Mobile
