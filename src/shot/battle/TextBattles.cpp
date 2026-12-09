/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "ui/main_window/MainWindow.h"

/**
 * @file TextBattles.cpp
 * @brief Text operations on the editor: each one and its way back.
 */

namespace GpgFrontend::Screenshot {

namespace {

using UI::MainWindow;

const auto kPlainText =
    u"Battle test message.\n"
    u"Second line, with umlauts: äöü and a CJK word: 密码.\n"_s;

const auto kSymmetricPassphrase = u"battle-symmetric-1"_s;

/// The status an operation posted, as the check's detail.
auto StatusText(const std::optional<BattleStatus>& status) -> QString {
  return status ? QString::number(*status) : u"none"_s;
}

auto CheckStatus(BattleContext& ctx, const std::optional<BattleStatus>& status,
                 BattleStatus want, const QString& label) -> bool {
  return ctx.Check(status && *status == want, label,
                   u"status=%1 want=%2"_s.arg(StatusText(status)).arg(want));
}

auto EncryptDecrypt(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, kPlainText);
  if (window == nullptr || !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }

  const auto encrypted =
      RunTextOperation(ctx, window, &MainWindow::SlotEncrypt, u"encrypt"_s);
  if (!CheckStatus(ctx, encrypted, kINFO_ERROR_OK, u"encrypt-ok"_s)) {
    return false;
  }
  const auto cipher = EditorText(window);
  if (!ctx.Check(cipher.contains("-----BEGIN PGP MESSAGE-----"_L1) &&
                     !cipher.contains("Battle test message"_L1),
                 u"editor-holds-ciphertext"_s, cipher.left(80))) {
    return false;
  }

  const auto decrypted =
      RunTextOperation(ctx, window, &MainWindow::SlotDecrypt, u"decrypt"_s);
  if (!CheckStatus(ctx, decrypted, kINFO_ERROR_OK, u"decrypt-ok"_s)) {
    return false;
  }
  return ctx.Check(EditorText(window).contains(kPlainText.trimmed()),
                   u"editor-holds-plaintext"_s, EditorText(window).left(80));
}

auto SignVerify(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, kPlainText);
  if (window == nullptr || !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }

  const auto signed_status =
      RunTextOperation(ctx, window, &MainWindow::SlotSign, u"sign"_s);
  if (!CheckStatus(ctx, signed_status, kINFO_ERROR_OK, u"sign-ok"_s)) {
    return false;
  }
  if (!ctx.Check(EditorText(window).contains("-----BEGIN PGP"_L1),
                 u"editor-holds-signature"_s, EditorText(window).left(80))) {
    return false;
  }

  const auto verified =
      RunTextOperation(ctx, window, &MainWindow::SlotVerify, u"verify"_s);
  return CheckStatus(ctx, verified, kINFO_ERROR_OK, u"verify-ok"_s);
}

auto EncryptSignDecryptVerify(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, kPlainText);
  if (window == nullptr || !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }

  ExpectSigningKeyPicker(ctx, ctx.Keys().own_email);
  const auto sealed = RunTextOperation(
      ctx, window, &MainWindow::SlotEncryptSign, u"encrypt-sign"_s);
  if (!CheckStatus(ctx, sealed, kINFO_ERROR_OK, u"encrypt-sign-ok"_s)) {
    return false;
  }
  const auto opened = RunTextOperation(
      ctx, window, &MainWindow::SlotDecryptVerify, u"decrypt-verify"_s);
  if (!CheckStatus(ctx, opened, kINFO_ERROR_OK, u"decrypt-verify-ok"_s)) {
    return false;
  }
  return ctx.Check(EditorText(window).contains(kPlainText.trimmed()),
                   u"editor-holds-plaintext"_s, EditorText(window).left(80));
}

/// A signed text changed after signing must not verify as good.
auto TamperedSignature(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, kPlainText);
  if (window == nullptr || !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return false;
  }
  const auto signed_status =
      RunTextOperation(ctx, window, &MainWindow::SlotSign, u"sign"_s);
  if (!CheckStatus(ctx, signed_status, kINFO_ERROR_OK, u"sign-ok"_s)) {
    return false;
  }
  auto text = EditorText(window);
  if (!ctx.Check(text.contains("Battle test message"_L1),
                 u"signed-text-is-cleartext"_s, text.left(80))) {
    return false;
  }
  SetEditorText(
      window, text.replace("Battle test message"_L1, "Battle test messagE"_L1));
  const auto verified =
      RunTextOperation(ctx, window, &MainWindow::SlotVerify, u"verify"_s);
  return ctx.Check(verified && *verified != kINFO_ERROR_OK,
                   u"tampered-text-not-good"_s, StatusText(verified));
}

/// No key ticked: the text is encrypted to a passphrase, and opens with it.
auto Symmetric(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, kPlainText);
  if (window == nullptr) return false;

  AnswerPassphrases(ctx, u"symmetric-new"_s, {kSymmetricPassphrase});
  const auto encrypted =
      RunTextOperation(ctx, window, &MainWindow::SlotEncrypt, u"encrypt"_s);
  if (!CheckStatus(ctx, encrypted, kINFO_ERROR_OK, u"encrypt-ok"_s) ||
      !ctx.Check(EditorText(window).contains("-----BEGIN PGP MESSAGE-----"_L1),
                 u"editor-holds-ciphertext"_s, EditorText(window).left(80))) {
    return false;
  }
  // GnuPG's agent may still hold the passphrase and not ask again.
  AnswerPassphrases(ctx, u"symmetric-open"_s, {kSymmetricPassphrase});
  const auto decrypted =
      RunTextOperation(ctx, window, &MainWindow::SlotDecrypt, u"decrypt"_s);
  return CheckStatus(ctx, decrypted, kINFO_ERROR_OK, u"decrypt-ok"_s) &&
         ctx.Check(EditorText(window).contains(kPlainText.trimmed()),
                   u"editor-holds-plaintext"_s, EditorText(window).left(80));
}

}  // namespace

void RegisterTextBattles(QList<BattleScenario>& scenarios) {
  const auto windows = BattleBaseWindows();
  scenarios.append({u"text-encrypt-decrypt"_s,
                    {u"smoke"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    EncryptDecrypt});
  scenarios.append({u"text-sign-verify"_s,
                    {u"smoke"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    SignVerify});
  scenarios.append({u"text-encrypt-sign-decrypt-verify"_s,
                    {u"smoke"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    EncryptSignDecryptVerify});
  scenarios.append({u"text-symmetric"_s,
                    {u"smoke"_s, u"needs:pinentry"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    Symmetric});
  scenarios.append({u"text-tampered-signature"_s,
                    {u"full"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    TamperedSignature});
}

}  // namespace GpgFrontend::Screenshot
