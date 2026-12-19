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

#include <QMessageBox>
#include <QTableWidget>

#include "shot/battle/BattleScenario.h"
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Keys.h"
#include "shot/battle/prim/Ui.h"
#include "shot/scenarios/ScenarioHelpers.h"

/**
 * @file KeyEditBattles.cpp
 * @brief Changes made to a key pair from its details: user IDs, expiry,
 *        subkeys and passphrase.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::DetailsTab;
using Prim::Op;

const auto kSecondEmail = u"second-identity@example.org"_s;

auto AddUid(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.OpenDetails(b.Own()).AddUid(u"Battle Second Identity"_s, kSecondEmail);
  return b.Ok();
}

auto CertifyUid(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.OpenDetails(b.Peer()).CertifyUid(b.Own());
  return b.Ok();
}

/// The row of @p table one of whose cells holds @p needle, selected.
auto SelectRowHolding(BattleContext& ctx, QTableWidget* table,
                      const QString& needle, const QString& label) -> bool {
  const auto row = Prim::RowHolding(table, needle);
  if (!Prim::Expect(ctx, row >= 0, label, Prim::ViewText(table))) return false;
  table->selectRow(row);
  return true;
}

/**
 * @brief Certify the peer's user ID, then revoke that certification from
 *        the list: it is no longer listed.
 */
auto RevokeCertification(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto details = b.OpenDetails(b.Peer());
  details.CertifyUid(b.Own());
  auto* revoke =
      details.TabAction(DetailsTab::kUIDS, u"Revoke Certification..."_s);
  auto* signatures = details.UidTable(1);
  if (!SelectRowHolding(ctx, signatures, b.Own(), u"own-certification-row"_s)) {
    return false;
  }

  Prim::OnMessageBox(ctx, u"revoke-confirm"_s,
                     u"revoke the following certification"_s, QMessageBox::Yes);
  const auto done = Prim::OnDone(ctx, u"revoked"_s, u"has been revoked"_s);
  Prim::Trigger(ctx, revoke, u"revoke-certification"_s);
  Prim::Came(ctx, done, u"revoke-reported"_s);
  Prim::WaitFor(
      ctx, [&]() { return !Prim::ViewText(signatures).contains(b.Own()); },
      u"revoked-certification-gone"_s);

  // What is left is the peer's own self-signature: that is not revoked as a
  // certification, and stays listed.
  b.Expect(signatures->rowCount() == 1 &&
               Prim::ViewText(signatures).contains(u"Self-signature"_s),
           u"self-signature-left"_s, Prim::ViewText(signatures));
  signatures->selectRow(0);
  const auto refused = Prim::OnDone(ctx, u"self-signature-refused"_s,
                                    u"withdrawing the user ID"_s);
  Prim::Trigger(ctx, revoke, u"revoke-self-signature"_s);
  Prim::Came(ctx, refused, u"self-signature-refusal-shown"_s);
  b.Expect(signatures->rowCount() == 1, u"self-signature-kept"_s);
  return b.Ok();
}

/**
 * @brief On the own key, revoking a secondary user ID's self-signature offers
 *        Revoke UID, and its button opens that confirmation.
 */
auto SelfSignatureOffersRevokeUid(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto details = b.OpenDetails(b.Own());
  details.AddUid(u"Battle Second Identity"_s, kSecondEmail);
  auto* uids = details.UidTable(0);
  auto* signatures = details.UidTable(1);
  auto* revoke =
      details.TabAction(DetailsTab::kUIDS, u"Revoke Certification..."_s);
  if (!b.Ok()) return false;
  // The primary user ID is listed first; the other one can be withdrawn.
  uids->selectRow(1);
  Prim::WaitFor(
      ctx,
      [&]() {
        return signatures->rowCount() == 1 &&
               Prim::ViewText(signatures).contains(u"Self-signature"_s);
      },
      u"self-signature-listed"_s, [&]() { return Prim::ViewText(signatures); });
  signatures->selectRow(0);

  Prim::OnMessageBoxButton(ctx, u"self-signature-explained"_s,
                           u"withdrawing the user ID"_s, u"Revoke UID..."_s);
  // Only that it opens: the user ID stays.
  Prim::OnMessageBox(ctx, u"revoke-uid-confirm"_s, u"permanently unusable"_s,
                     QMessageBox::Cancel);
  Prim::Trigger(ctx, revoke, u"revoke-self-signature"_s);
  Prim::WaitFor(
      ctx, [&ctx]() { return ctx.UnmetExpectations().isEmpty(); },
      u"revoke-uid-opened"_s);
  return b.Ok();
}

auto SetExpiry(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.OpenDetails(b.Own()).SetExpiry(400);
  return b.Ok();
}

auto AddSubkey(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.OpenDetails(b.Own()).AddSubkey(u"battle-subkey-1"_s);
  return b.Ok();
}

/**
 * @brief Change Peggy's passphrase; the new one signs, the old one is gone.
 */
auto ChangePassphrase(BattleContext& ctx) -> bool {
  const auto peggy = Prim::Peggy();
  const auto fresh = u"battle-secret-2"_s;
  Battle b(ctx, u"Signed after a new passphrase.\n"_s);
  b.Import(peggy);
  auto details = b.OpenDetails(peggy.email);
  details.ChangePassphrase(peggy.passphrase, fresh);
  details.Close();
  b.Tick({peggy.email});
  b.Answer(u"new-passphrase"_s, {fresh});
  b.Do(Op::kSIGN);
  return b.Ok();
}

/// A revocation certificate made, then imported: the key pair is revoked.
auto RevocationCertificate(BattleContext& ctx) -> bool {
  Battle b(ctx);
  const auto file = b.NewPath(u"own.rev"_s);
  auto details = b.OpenDetails(b.Own());
  details.GenerateRevocation(file);
  details.ImportRevocation(file);
  return b.Ok();
}

/**
 * @brief The encryption subkey's secret part alone to a file; the key pair
 *        deleted and brought back from it has no primary secret.
 */
auto ExportSubkeys(BattleContext& ctx) -> bool {
  Battle b(ctx);
  const auto file = b.NewPath(u"own-subkey.asc"_s);
  auto details = b.OpenDetails(b.Own());
  details.ExportSubkey(1, file);
  details.Close();
  auto kpm = b.OpenKeyMgmt(b.Own());
  kpm.Delete(b.Own());
  kpm.Close();
  b.ImportFrom(Prim::From::kFILE, b.ReadFile(file), b.Own());
  b.Expect(b.TypeOf(b.Own()).contains(u'#'), u"primary-secret-left-out"_s,
           b.TypeOf(b.Own()));
  return b.Ok();
}

/// The encryption subkey given an expiry, revoked, then deleted.
auto SubkeyLifecycle(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto details = b.OpenDetails(b.Own());
  details.SubkeyExpiry(1, 300);
  details.RevokeSubkey(1);
  details.DeleteSubkey(1);
  return b.Ok();
}

/**
 * @brief A second user ID made the primary one; the first is deleted.
 *
 * A key with a second user ID already uses that one: GnuPG's clock is frozen
 * for the run, and a user ID added in this second could not be made primary
 * in the same second ("Time conflict").
 */
auto UidPrimaryDelete(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto details = b.OpenDetails(b.Own());
  auto others = b.UidEmailsOf(b.Own());
  others.removeAll(b.Own());
  auto second = others.value(0);
  if (second.isEmpty()) {
    second = kSecondEmail;
    details.AddUid(u"Battle Second Identity"_s, second);
  }
  details.SetPrimaryUid(second);
  details.DeleteUid(b.Own());
  return b.Ok();
}

}  // namespace

void RegisterKeyEditBattles(QList<BattleScenario>& scenarios) {
  auto windows = BattleBaseWindows();
  windows.append(QString::fromLatin1(kKeyDetailsClass));
  const QList<BattleEngine> both{BattleEngine::kGNUPG, BattleEngine::kRPGP};
  scenarios.append({u"key-add-uid"_s, {u"full"_s}, both, windows, AddUid});
  scenarios.append(
      {u"key-certify-uid"_s, {u"full"_s}, both, windows, CertifyUid});
  // Only GnuPG revokes a certification.
  scenarios.append({u"key-revoke-certification"_s,
                    {u"full"_s},
                    {BattleEngine::kGNUPG},
                    windows,
                    RevokeCertification});
  scenarios.append({u"key-self-signature-revoke-uid"_s,
                    {u"full"_s},
                    {BattleEngine::kGNUPG},
                    windows,
                    SelfSignatureOffersRevokeUid});
  scenarios.append(
      {u"key-set-expiry"_s, {u"full"_s}, both, windows, SetExpiry});
  scenarios.append({u"key-add-subkey"_s,
                    {u"full"_s, u"needs:pinentry"_s},
                    both,
                    windows,
                    AddSubkey});
  scenarios.append({u"key-change-passphrase"_s,
                    {u"full"_s, u"needs:pinentry"_s},
                    both,
                    windows,
                    ChangePassphrase});
  scenarios.append({u"key-revocation-certificate"_s,
                    {u"full"_s},
                    both,
                    windows,
                    RevocationCertificate});
  auto with_kpm = windows;
  with_kpm.append(QString::fromLatin1(kKeyMgmtClass));
  scenarios.append(
      {u"key-export-subkeys"_s, {u"full"_s}, both, with_kpm, ExportSubkeys});
  scenarios.append(
      {u"key-subkey-lifecycle"_s, {u"full"_s}, both, windows, SubkeyLifecycle});
  scenarios.append({u"key-uid-primary-delete"_s,
                    {u"full"_s},
                    both,
                    windows,
                    UidPrimaryDelete});
}

}  // namespace GpgFrontend::Screenshot
