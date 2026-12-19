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

#include <QTableWidget>

#include "shot/battle/BattleScenario.h"
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Keys.h"
#include "shot/battle/prim/Ui.h"
#include "shot/scenarios/ScenarioHelpers.h"

/**
 * @file KeyMgmtBattles.cpp
 * @brief Keys as the KeyPair Management window handles them: brought in from
 *        anywhere, exported, copied, deleted and changed in bulk, certified,
 *        trusted and sorted into categories.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::From;

/// Grace's key three ways: from the editor, the clipboard and a file. Each
/// time she is deleted again, so the next import has something to bring.
auto ImportSources(BattleContext& ctx) -> bool {
  const auto grace = Prim::Grace();
  Battle b(ctx);
  const auto data = b.Fixture(grace.file);
  for (const auto from : {From::kEDITOR, From::kCLIPBOARD, From::kFILE}) {
    b.ImportFrom(from, data, grace.email);
    auto kpm = b.OpenKeyMgmt(grace.email);
    kpm.Delete(grace.email);
    kpm.Close();
  }
  return b.Ok();
}

/// Text with no key in it, from the editor and the clipboard: the app says
/// so, and nothing is added.
auto ImportNothing(BattleContext& ctx) -> bool {
  const auto text = "Dear Bob, no key in here.\n"_ba;
  Battle b(ctx);
  b.ImportNothing(From::kEDITOR, text);
  b.ImportNothing(From::kCLIPBOARD, text);
  return b.Ok();
}

/// The own key pair to a file, gone, and back from that file with its secret
/// part.
auto ExportPrivate(BattleContext& ctx) -> bool {
  Battle b(ctx);
  const auto file = b.NewPath(u"own-secret.asc"_s);
  auto kpm = b.OpenKeyMgmt(b.Own());
  kpm.ExportPrivate(b.Own(), file);
  kpm.Delete(b.Own());
  kpm.Close();
  b.ImportFrom(From::kFILE, b.ReadFile(file), b.Own());
  b.Expect(b.TypeOf(b.Own()).contains(u"sec"_s), u"secret-part-back"_s,
           b.TypeOf(b.Own()));
  return b.Ok();
}

/**
 * @brief The peer's public key block copied, the key deleted and brought back
 *        from the clipboard; then its fingerprint appended to the editor.
 */
auto CopyAndAppend(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto kpm = b.OpenKeyMgmt(b.Peer());
  kpm.CopyPublicKey(b.Peer());
  const auto block = Prim::Clipboard().toUtf8();
  kpm.Delete(b.Peer());
  kpm.Close();
  b.ImportFrom(From::kCLIPBOARD, block, b.Peer());

  const auto fingerprint = b.FingerprintOf(b.Peer());
  b.SetText({});
  b.Select(b.Peer());
  Prim::Trigger(ctx, b.Action(u"append_key_fingerprint"_s),
                u"append-fingerprint"_s);
  b.Expect(!fingerprint.isEmpty() &&
               b.Text().remove(u' ').contains(fingerprint, Qt::CaseInsensitive),
           u"fingerprint-appended"_s, b.Text().left(80));
  return b.Ok();
}

/// Two keys ticked and deleted with one confirmation.
auto DeleteChecked(BattleContext& ctx) -> bool {
  const auto grace = Prim::Grace();
  Battle b(ctx);
  b.Import(grace);
  auto kpm = b.OpenKeyMgmt(grace.email);
  kpm.DeleteChecked({b.Peer(), grace.email});
  b.Listed(b.Own(), u"own-key-kept"_s);
  return b.Ok();
}

/// The own key and the peer's ticked: only the own one, which has its
/// secret part, gets the new expiry.
auto BulkExtendExpiry(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto kpm = b.OpenKeyMgmt(b.Own());
  kpm.ExtendExpiryChecked({b.Own(), b.Peer()}, 500);
  return b.Ok();
}

/// Certify the whole of the peer's key: its user ID lists the own
/// certification.
auto CertifyKey(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto kpm = b.OpenKeyMgmt(b.Peer());
  kpm.CertifyKey(b.Peer());
  kpm.Close();
  auto details = b.OpenDetails(b.Peer());
  auto* signatures = details.UidTable(1);
  Prim::WaitFor(
      ctx,
      [&]() {
        return signatures != nullptr &&
               Prim::ViewText(signatures).contains(b.Own());
      },
      u"certification-listed"_s,
      [&]() {
        return signatures != nullptr ? Prim::ViewText(signatures) : QString();
      });
  details.Close();
  return b.Ok();
}

auto OwnerTrust(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto kpm = b.OpenKeyMgmt(b.Peer());
  kpm.SetOwnerTrust(b.Peer(), u"Marginal"_s);
  kpm.SetOwnerTrust(b.Peer(), u"Full"_s);
  return b.Ok();
}

auto Category(BattleContext& ctx) -> bool {
  const auto name = u"Battle Friends"_s;
  Battle b(ctx);
  auto kpm = b.OpenKeyMgmt(b.Peer());
  kpm.NewCategory(name);
  kpm.AddToCategory(b.Peer(), name);
  auto* shown = kpm.ShowCategory(name);
  b.Expect(shown != nullptr && RowOf(shown, b.Own()) < 0,
           u"only-the-added-key"_s);
  return b.Ok();
}

}  // namespace

void RegisterKeyMgmtBattles(QList<BattleScenario>& scenarios) {
  auto windows = BattleBaseWindows();
  windows.append(QString::fromLatin1(kKeyMgmtClass));
  const QList<BattleEngine> both{BattleEngine::kGNUPG, BattleEngine::kRPGP};
  const auto add = [&](const QString& name, const QStringList& tags,
                       const QList<BattleEngine>& engines,
                       const QStringList& allowed,
                       std::function<bool(BattleContext&)> run) {
    scenarios.append({name, tags, engines, allowed, std::move(run)});
  };
  add(u"key-import-sources"_s, {u"smoke"_s}, both, windows, ImportSources);
  add(u"key-import-nothing"_s, {u"full"_s}, both, windows, ImportNothing);
  add(u"key-export-private"_s, {u"full"_s}, both, windows, ExportPrivate);
  add(u"key-copy-and-append"_s, {u"full"_s}, both, windows, CopyAndAppend);
  add(u"key-delete-checked"_s, {u"full"_s}, both, windows, DeleteChecked);
  add(u"key-bulk-extend-expiry"_s, {u"full"_s}, both, windows,
      BulkExtendExpiry);
  auto details = windows;
  details.append(QString::fromLatin1(kKeyDetailsClass));
  add(u"key-certify-key"_s, {u"full"_s}, both, details, CertifyKey);
  // Owner trust is GnuPG's: rPGP keeps none.
  add(u"key-owner-trust"_s, {u"full"_s}, {BattleEngine::kGNUPG}, windows,
      OwnerTrust);
  add(u"key-category"_s, {u"full"_s}, both, windows, Category);
}

}  // namespace GpgFrontend::Screenshot
