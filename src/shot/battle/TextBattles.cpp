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

#include <QCheckBox>
#include <QLineEdit>

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "shot/battle/BattleScenario.h"
#include "shot/battle/prim/App.h"
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Flows.h"
#include "shot/battle/prim/Ui.h"
#include "ui/main_window/MainWindow.h"

/**
 * @file TextBattles.cpp
 * @brief Text operations on the editor: each one and its way back.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::By;
using Prim::Op;
using Prim::Want;

const auto kPlainText =
    u"Battle test message.\n"
    u"Second line, with umlauts: äöü and a CJK word: 密码.\n"_s;

const auto kSymmetricPassphrase = u"battle-symmetric-1"_s;

auto EncryptDecrypt(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  b.Tick({b.Own()});
  Prim::RoundTripText(b, Op::kENCRYPT, Op::kDECRYPT);
  return b.Ok();
}

auto SignVerify(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  b.Tick({b.Own()});
  b.Do(Op::kSIGN);
  b.Do(Op::kVERIFY);
  return b.Ok();
}

auto EncryptSignDecryptVerify(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  b.Tick({b.Own()});
  Prim::RoundTripText(b, Op::kENCRYPT_SIGN, Op::kDECRYPT_VERIFY);
  return b.Ok();
}

/// A signed text changed after signing must not verify as good.
auto TamperedSignature(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  b.Tick({b.Own()});
  b.Do(Op::kSIGN);
  b.TextHas(u"Battle test message"_s, u"signed-text-is-cleartext"_s);
  b.SetText(
      b.Text().replace(u"Battle test message"_s, u"Battle test messagE"_s));
  b.Do(Op::kVERIFY, Want::kNOT_OK);
  return b.Ok();
}

/// No key ticked: the text is encrypted to a passphrase, and opens with it.
auto Symmetric(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  b.SymmetricEncrypt(kSymmetricPassphrase);
  b.SymmetricDecrypt(kSymmetricPassphrase);
  return b.Ok();
}

/**
 * @brief A text signed by Grace, whose key is not here, and the key server
 *        declined: the signed text is shown, the app says the check is
 *        incomplete, and nothing was imported.
 */
auto VerifyMissingKey(BattleContext& ctx) -> bool {
  const auto grace = Prim::Grace();
  Battle b(ctx);
  b.SetText(QString::fromUtf8(b.Fixture(u"battle/signed-by-grace.asc"_s)));
  b.TickNone();
  Prim::OnMessageBox(ctx, u"missing-keys"_s, u"keys are missing"_s,
                     QMessageBox::No);
  const auto incomplete = Prim::OnDone(ctx, u"verification-incomplete"_s,
                                       u"Verification was incomplete"_s);
  b.Do(Op::kVERIFY, Want::kSIGNER_MISSING);
  Prim::Came(ctx, incomplete, u"verification-incomplete-said"_s);
  b.Expect(!b.InDatabase(grace.email), u"signer-not-imported"_s);
  return b.Ok();
}

/**
 * @brief With "Confirm encrypting to several recipients" on, encrypting to
 *        two keys asks first: Cancel leaves the text, Encrypt goes ahead.
 *        One recipient is not asked about.
 */
auto ConfirmRecipients(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  auto settings = b.OpenSettings("GpgFrontend::UI::GeneralTab");
  Prim::Tick(
      ctx,
      Prim::Await<QCheckBox>(ctx, settings.Page(),
                             By::Name(u"confirmMultipleRecipientsCheckBox"_s),
                             u"confirm-recipients-offered"_s),
      true, u"confirm-recipients"_s);
  settings.Ok();
  if (!b.Ok()) return false;
  b.Expect(SettingItems::kConfirmMultipleRecipients.Read(GetSettings()),
           u"confirm-recipients-saved"_s);

  b.Tick({b.Own(), b.Peer()});
  const auto question = u"Encrypt to 2 recipients"_s;
  Prim::OnMessageBoxButton(ctx, u"recipients-asked"_s, question, u"Cancel"_s);
  b.Do(Op::kENCRYPT, Want::kCANCELLED);
  Prim::OnMessageBoxButton(ctx, u"recipients-confirmed"_s, question,
                           u"Encrypt"_s);
  b.Do(Op::kENCRYPT);
  b.Do(Op::kDECRYPT);

  b.SetText(kPlainText);
  b.Tick({b.Own()});
  b.Do(Op::kENCRYPT);
  return b.Ok();
}

/**
 * @brief The editor's own tools: Remove spacing drops the blank lines,
 *        Quote marks every line, Find selects what is typed.
 */
auto EditorTools(BattleContext& ctx) -> bool {
  Battle b(ctx, u"first line\n\nsecond line\n\nthird line"_s);
  Prim::Trigger(ctx, b.Action(u"remove_spacing"_s), u"remove-spacing"_s);
  b.Expect(b.Text() == u"first line\nsecond line\nthird line"_s,
           u"spacing-removed"_s, b.Text());
  Prim::Trigger(ctx, b.Action(u"quote"_s), u"quote"_s);
  b.Expect(b.Text() == u"> first line\n> second line\n> third line"_s,
           u"every-line-quoted"_s, b.Text());

  Prim::Trigger(ctx, b.Action(u"find"_s), u"find"_s);
  auto* bar = Prim::Await<QWidget>(ctx, b.Window(),
                                   By::Class(u"GpgFrontend::UI::FindWidget"_s),
                                   u"find-bar-shown"_s);
  auto* field = bar != nullptr ? bar->findChild<QLineEdit*>() : nullptr;
  Prim::Type(ctx, field, u"second"_s, u"find-text"_s);
  b.Expect(b.SelectedText() == u"second"_s, u"found-text-selected"_s,
           b.SelectedText());
  return b.Ok();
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
  scenarios.append({u"text-verify-missing-key"_s,
                    {u"full"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    VerifyMissingKey});
  auto settings_windows = windows;
  settings_windows.append(QString::fromLatin1(Prim::kSettingsDialogClass));
  scenarios.append({u"text-confirm-recipients"_s,
                    {u"full"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    settings_windows,
                    ConfirmRecipients});
  scenarios.append({u"text-editor-tools"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    EditorTools});
}

}  // namespace GpgFrontend::Screenshot
