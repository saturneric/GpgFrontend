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

#include <QDir>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <algorithm>

#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Files.h"
#include "shot/battle/prim/Flows.h"
#include "shot/battle/prim/Modules.h"
#include "shot/battle/prim/Ui.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"

/**
 * @file ModuleBattles.cpp
 * @brief What the bundled modules add: switching one off and on, the
 *        structure inspector, instant messages, e-mails and the Mailbox.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::By;
using Prim::Op;
using Prim::Want;

const auto kInspectMenu = u"pgp_inspect.menu"_s;
const auto kPlain = u"A message for the modules.\n"_s;

/**
 * @brief Deactivating the inspector in the Module Controller takes its menu
 *        entry away; activating it again brings it back.
 */
auto ModulesToggle(BattleContext& ctx) -> bool {
  Battle b(ctx);
  const auto module = QString::fromLatin1(Prim::kInspectModule);
  b.ModuleAction(kInspectMenu);
  Prim::SetModuleActive(b, module, false);
  Prim::WaitFor(
      ctx, [&]() { return !b.HasModuleAction(kInspectMenu); },
      u"inspector-entry-gone"_s);
  Prim::SetModuleActive(b, module, true);
  Prim::WaitFor(
      ctx, [&]() { return b.HasModuleAction(kInspectMenu); },
      u"inspector-entry-back"_s);
  return b.Ok();
}

/**
 * @brief The structure inspector on the editor's encrypted text, and on a
 *        binary encrypted file from the File Panel: each shows the session
 *        key packet.
 */
auto InspectTextFile(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlain);
  b.Tick({b.Own()});
  b.Do(Op::kENCRYPT);
  auto* entry = b.ModuleAction(kInspectMenu);
  const auto text = Prim::InspectorText(
      b, [&]() { Prim::Trigger(ctx, entry, u"inspect-text"_s); });
  b.Expect(text.contains(u"Block 1: PGP MESSAGE"_s) &&
               text.contains(u"Public-Key Encrypted Session Key"_s),
           u"text-structure-shown"_s, text.left(300));

  const auto plain = b.WriteFile(u"secret.bin"_s, Prim::BinaryFileData());
  b.DoFiles(Op::kENCRYPT, {plain}, {plain + u".gpg"_s}, false);
  auto panel = Prim::FilePanel::Open(b, QFileInfo(plain).path());
  panel.Select({u"secret.bin.gpg"_s});
  const auto file = Prim::InspectorText(b, [&]() {
    panel.ContextMenu({u"Inspect OpenPGP Structure"_s}, u"inspect-file"_s);
  });
  b.Expect(file.contains(u"Public-Key Encrypted Session Key"_s) &&
               file.contains(u"secret.bin.gpg"_s),
           u"file-structure-shown"_s, file.left(300));
  return b.Ok();
}

/**
 * @brief IM Encrypt turns the text into one Base58 word, with the default
 *        Message Book; Decrypt gives the text back.
 */
auto ImRoundTrip(BattleContext& ctx) -> bool {
  const auto text = u"Meet at noon."_s;
  Battle b(ctx, text);
  b.Tick({b.Own()});
  Prim::OnMessageBoxButton(ctx, u"no-book-phrase"_s,
                           u"not set a Message Book phrase"_s,
                           u"Continue with Default"_s);
  b.DoAction(b.ModuleAction(u"im.encrypt"_s), u"im-encrypt"_s);
  const auto token = b.Text().trimmed();
  b.Expect(
      QRegularExpression(u"^[1-9A-HJ-NP-Za-km-z]+$"_s).match(token).hasMatch(),
      u"one-base58-word"_s, token.left(80));
  b.Do(Op::kDECRYPT);
  b.Expect(b.Text().trimmed() == text, u"im-text-came-back"_s,
           b.Text().left(80));
  return b.Ok();
}

/// An e-mail from the own key's address, as a mail program saves it, opened
/// from the File Panel.
auto OpenEmail(Battle& b) -> bool {
  const auto name = u"mail.eml"_s;
  const auto eml =
      u"From: Battle <%1>\r\n"
      u"To: Peer <%2>\r\n"
      u"Subject: Battle mail\r\n"
      u"Date: Thu, 15 Jan 2026 10:00:00 +0000\r\n"
      u"Message-ID: <battle-mail@example.net>\r\n"
      u"MIME-Version: 1.0\r\n"
      u"Content-Type: text/plain; charset=utf-8\r\n"
      u"Content-Transfer-Encoding: 7bit\r\n"
      u"\r\n"
      u"Battle mail body.\r\n"_s.arg(b.Own(), b.Peer());
  const auto path = b.WriteFile(name, eml.toUtf8());
  if (path.isEmpty()) return false;
  auto panel = Prim::FilePanel::Open(b, QFileInfo(path).path());
  return panel.OpenInEditor(name);
}

/// Wait until the current tab's document holds each of @p needles.
auto DocumentHas(Battle& b, const QStringList& needles, const QString& label)
    -> bool {
  return Prim::WaitFor(
      b.Ctx(),
      [&]() {
        const auto text = b.DocumentText();
        return std::all_of(
            needles.cbegin(), needles.cend(),
            [&text](const QString& needle) { return text.contains(needle); });
      },
      label, [&]() { return b.DocumentText().left(300); });
}

/**
 * @brief An .eml opened from File: Sign makes it a signed e-mail, and
 *        Verify says the signature is good.
 */
auto MailSignVerify(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.Tick({b.Own()});
  OpenEmail(b);
  // An e-mail is signed by one key, which the app asks for.
  ExpectSigningKeyPicker(ctx, b.Own());
  b.DoAction(u"sign"_s);
  // The module writes the signed e-mail back once it has posted its result.
  DocumentHas(b, {u"multipart/signed"_s, u"application/pgp-signature"_s},
              u"mail-signed"_s);
  b.DoAction(u"verify"_s);
  Prim::WaitFor(
      ctx, [&]() { return Prim::EmailSecurity(b) == u"Signature verified"_s; },
      u"mail-signature-verified"_s, [&]() { return Prim::EmailSecurity(b); });
  return b.Ok();
}

/**
 * @brief An .eml encrypted to the own key becomes a PGP/MIME message, and
 *        decrypts to its body again.
 */
auto MailEncryptDecrypt(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.Tick({b.Own()});
  OpenEmail(b);
  b.DoAction(u"encrypt"_s);
  DocumentHas(b, {u"multipart/encrypted"_s, u"-----BEGIN PGP MESSAGE-----"_s},
              u"mail-encrypted"_s);
  b.Expect(!b.DocumentText().contains(u"Battle mail body."_s),
           u"mail-body-sealed"_s);
  b.DoAction(u"decrypt"_s);
  DocumentHas(b, {u"Battle mail body."_s}, u"mail-decrypted"_s);
  b.Expect(!b.DocumentText().contains(u"-----BEGIN PGP MESSAGE-----"_s),
           u"mail-opened"_s);
  return b.Ok();
}

/// File > Workspace > Mailbox with no account: it offers to add one.
auto MailboxNoAccount(BattleContext& ctx) -> bool {
  Battle b(ctx);
  Prim::Trigger(ctx, b.ModuleAction(u"email.mailbox"_s), u"mailbox"_s);
  Prim::Await<QLabel>(ctx, b.Window(),
                      By::Text(u"Add a mail account to read your mail here."_s),
                      u"mailbox-asks-for-an-account"_s);
  auto* add = Prim::Await<QPushButton>(
      ctx, b.Window(), By::Text(u"Add Account"_s), u"add-account-offered"_s);
  b.Expect(add == nullptr || add->isVisible(), u"add-account-shown"_s);
  return b.Ok();
}

}  // namespace

void RegisterModuleBattles(QList<BattleScenario>& scenarios) {
  const auto windows = BattleBaseWindows();
  auto with_frame = windows;
  with_frame.append(QString::fromLatin1(kNativeDialogClass));
  const QList<BattleEngine> both{BattleEngine::kGNUPG, BattleEngine::kRPGP};
  // The modules are the same whichever engine the database runs on; what
  // they do with keys runs on both.
  scenarios.append({u"modules-toggle"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    ModulesToggle});
  scenarios.append({u"inspect-text-file"_s,
                    {u"smoke"_s},
                    {BattleEngine::kRPGP},
                    with_frame,
                    InspectTextFile});
  scenarios.append(
      {u"im-roundtrip"_s, {u"smoke"_s}, both, windows, ImRoundTrip});
  scenarios.append(
      {u"mail-sign-verify-eml"_s, {u"smoke"_s}, both, windows, MailSignVerify});
  scenarios.append({u"mail-encrypt-decrypt-eml"_s,
                    {u"full"_s},
                    both,
                    windows,
                    MailEncryptDecrypt});
  scenarios.append({u"mailbox-no-account"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    MailboxNoAccount});
}

}  // namespace GpgFrontend::Screenshot
