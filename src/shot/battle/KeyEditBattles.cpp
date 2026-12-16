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

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>

#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"

/**
 * @file KeyEditBattles.cpp
 * @brief Changes made to a key pair from its details: user IDs, expiry,
 *        subkeys and passphrase.
 */

namespace GpgFrontend::Screenshot {

namespace {

using UI::MainWindow;

constexpr auto kUIDTab = "GpgFrontend::UI::KeyPairUIDTab";
constexpr auto kSubkeyTab = "GpgFrontend::UI::KeyPairSubkeyTab";
constexpr auto kOperaTab = "GpgFrontend::UI::KeyPairOperaTab";
constexpr auto kDetailTab = "GpgFrontend::UI::KeyPairDetailTab";

/// Peggy's key pair, from scripts/battle/gen_fixtures.sh.
const auto kPeggyEmail = u"peggy@example.org"_s;
const auto kPeggyPassphrase = u"battle-secret"_s;
const auto kPeggyKeyFile = u"battle/protected-secret.asc"_s;

auto ButtonNamed(QWidget* root, const QString& text) -> QPushButton* {
  for (auto* button : root->findChildren<QPushButton*>()) {
    if (button->text() == text) return button;
  }
  return nullptr;
}

auto LineEditFor(QWidget* root, const QString& placeholder) -> QLineEdit* {
  for (auto* edit : root->findChildren<QLineEdit*>()) {
    if (edit->placeholderText() == placeholder) return edit;
  }
  return nullptr;
}

/// Press OK in the button box of @p dialog.
void PressOk(QWidget* dialog) {
  auto* box = dialog->findChild<QDialogButtonBox*>();
  auto* ok = box != nullptr ? box->button(QDialogButtonBox::Ok) : nullptr;
  if (ok != nullptr) ok->click();
}

auto TableText(QTableWidget* table) -> QString {
  QStringList cells;
  for (int row = 0; table != nullptr && row < table->rowCount(); ++row) {
    for (int col = 0; col < table->columnCount(); ++col) {
      if (const auto* item = table->item(row, col)) cells.append(item->text());
    }
  }
  return cells.join(u'\n');
}

auto LabelsText(QWidget* root) -> QString {
  QStringList texts;
  for (auto* label : root->findChildren<QLabel*>()) texts.append(label->text());
  return texts.join(u'\n');
}

/**
 * @brief Key details of @p email, from the main window's key list.
 */
auto OpenDetailsOf(BattleContext& ctx, MainWindow* window, const QString& email)
    -> QWidget* {
  auto* action = window->findChild<QAction*>(u"show_key_details"_s);
  if (!ctx.Check(action != nullptr, u"show-details-available"_s) ||
      !SelectKeyRow(ctx, KeyTable(window), email.toLatin1().constData())) {
    return nullptr;
  }
  return WaitForTopLevel(
      ctx, [&]() { action->trigger(); }, kKeyDetailsClass,
      u"key-details-shown"_s);
}

/// Whether no window of @p class_name is on screen: a form that reported its
/// success must have closed itself.
auto NoneShown(const char* class_name) -> bool {
  const auto windows = QApplication::topLevelWidgets();
  return std::none_of(windows.begin(), windows.end(), [&](QWidget* w) {
    return w->inherits(class_name) && w->isVisible();
  });
}

/// Wait until @p predicate holds, after an expected window was handled.
auto WaitFor(BattleContext& ctx, const std::function<bool()>& predicate,
             const QString& label) -> bool {
  return ctx.WaitUntil({}, predicate, {}, label);
}

/// Expect the information box an edit ends with, and say when it came.
auto ExpectDone(BattleContext& ctx, const QString& label,
                const QString& pattern) -> QSharedPointer<bool> {
  auto done = QSharedPointer<bool>::create(false);
  ctx.Expect({label, u"QMessageBox"_s, QRegularExpression(pattern),
              [done](QWidget* w) {
                *done = true;
                auto* box = qobject_cast<QMessageBox*>(w);
                if (auto* ok = box != nullptr ? box->button(QMessageBox::Ok)
                                              : nullptr) {
                  ok->click();
                }
              }});
  return done;
}

/**
 * @brief Add a second user ID to the own key from its UIDs tab: the form
 *        closes once it reports, and the user ID is listed.
 * @return the UIDs tab, or null when a step failed
 */
auto AddOwnUid(BattleContext& ctx) -> QWidget* {
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr) return nullptr;
  auto* dialog = OpenDetailsOf(ctx, window, ctx.Keys().own_email);
  auto* tab = dialog != nullptr ? ShowTab(ctx, dialog, kUIDTab) : nullptr;
  auto* add = tab != nullptr ? ButtonNamed(tab, u"New UID"_s) : nullptr;
  if (!ctx.Check(add != nullptr && add->isEnabled(), u"new-uid-enabled"_s)) {
    return nullptr;
  }

  const auto email = u"second-identity@example.org"_s;
  ctx.Expect({u"new-uid-form"_s, u"GpgFrontend::UI::KeyNewUIDDialog"_s,
              QRegularExpression(), [email](QWidget* form) {
                if (auto* name = LineEditFor(form, u"Full name"_s)) {
                  name->setText(u"Battle Second Identity"_s);
                }
                if (auto* mail = LineEditFor(form, u"name@example.com"_s)) {
                  mail->setText(email);
                }
                PressOk(form);
              }});
  const auto done = ExpectDone(ctx, u"uid-added"_s, u"added a new UID"_s);
  add->click();
  auto* uids = tab->findChild<QTableWidget*>();
  const auto ok =
      WaitFor(
          ctx, [done]() { return *done; }, u"uid-added-reported"_s) &&
      WaitFor(
          ctx, []() { return NoneShown("GpgFrontend::UI::KeyNewUIDDialog"); },
          u"new-uid-form-closed"_s) &&
      WaitFor(
          ctx, [&]() { return TableText(uids).contains(email); },
          u"new-uid-listed"_s);
  return ok ? tab : nullptr;
}

auto AddUid(BattleContext& ctx) -> bool { return AddOwnUid(ctx) != nullptr; }

/// The action of @p tab whose text is @p text.
auto ActionNamed(QWidget* tab, const QString& text) -> QAction* {
  for (auto* action :
       tab != nullptr ? tab->findChildren<QAction*>() : QList<QAction*>{}) {
    if (action->text() == text) return action;
  }
  return nullptr;
}

/**
 * @brief Certify the peer's user ID with the own key, from its UIDs tab: the
 *        form closes once it reports, and the certification is listed.
 * @return the UIDs tab, or null when a step failed
 */
auto CertifyPeerUid(BattleContext& ctx) -> QWidget* {
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr) return nullptr;
  auto* dialog = OpenDetailsOf(ctx, window, ctx.Keys().peer_email);
  auto* tab = dialog != nullptr ? ShowTab(ctx, dialog, kUIDTab) : nullptr;
  auto* certify = ActionNamed(tab, u"Certify User ID..."_s);
  if (!ctx.Check(certify != nullptr && certify->isEnabled(),
                 u"certify-uid-offered"_s)) {
    return nullptr;
  }

  ctx.Expect({u"certify-form"_s, u"GpgFrontend::UI::KeyUIDSignDialog"_s,
              QRegularExpression(), [](QWidget* form) {
                // The own key is the only one that can certify, so it is
                // already ticked.
                auto* box = form->findChild<QDialogButtonBox*>();
                for (auto* button : box != nullptr
                                        ? box->buttons()
                                        : QList<QAbstractButton*>{}) {
                  if (box->buttonRole(button) == QDialogButtonBox::AcceptRole) {
                    button->click();
                  }
                }
              }});
  const auto done = ExpectDone(ctx, u"certified"_s, u"has been certified"_s);
  certify->trigger();
  const auto own = ctx.Keys().own_email;
  auto* signatures = tab->findChildren<QTableWidget*>().value(1);
  const auto ok =
      WaitFor(
          ctx, [done]() { return *done; }, u"certify-reported"_s) &&
      WaitFor(
          ctx, []() { return NoneShown("GpgFrontend::UI::KeyUIDSignDialog"); },
          u"certify-form-closed"_s) &&
      WaitFor(
          ctx, [&]() { return TableText(signatures).contains(own); },
          u"certification-listed"_s);
  return ok ? tab : nullptr;
}

auto CertifyUid(BattleContext& ctx) -> bool {
  return CertifyPeerUid(ctx) != nullptr;
}

/**
 * @brief Certify the peer's user ID, then revoke that certification from
 *        the list: it is no longer listed.
 */
auto RevokeCertification(BattleContext& ctx) -> bool {
  auto* tab = CertifyPeerUid(ctx);
  if (tab == nullptr) return false;
  auto* revoke = ActionNamed(tab, u"Revoke Certification..."_s);
  auto* signatures = tab->findChildren<QTableWidget*>().value(1);
  if (!ctx.Check(revoke != nullptr && signatures != nullptr,
                 u"revoke-offered"_s)) {
    return false;
  }
  const auto own = ctx.Keys().own_email;
  int row = -1;
  for (int r = 0; r < signatures->rowCount(); ++r) {
    for (int c = 0; c < signatures->columnCount(); ++c) {
      if (const auto* item = signatures->item(r, c);
          item != nullptr && item->text().contains(own)) {
        row = r;
      }
    }
  }
  if (!ctx.Check(row >= 0, u"own-certification-row"_s, TableText(signatures))) {
    return false;
  }
  signatures->selectRow(row);

  ctx.Expect({u"revoke-confirm"_s, u"QMessageBox"_s,
              QRegularExpression(u"revoke the following certification"_s),
              [](QWidget* w) {
                auto* box = qobject_cast<QMessageBox*>(w);
                if (auto* yes = box != nullptr ? box->button(QMessageBox::Yes)
                                               : nullptr) {
                  yes->click();
                }
              }});
  const auto done = ExpectDone(ctx, u"revoked"_s, u"has been revoked"_s);
  revoke->trigger();
  if (!WaitFor(
          ctx, [done]() { return *done; }, u"revoke-reported"_s) ||
      !WaitFor(
          ctx, [&]() { return !TableText(signatures).contains(own); },
          u"revoked-certification-gone"_s)) {
    return false;
  }

  // What is left is the peer's own self-signature: that is not revoked as a
  // certification, and stays listed.
  if (!ctx.Check(signatures->rowCount() == 1 &&
                     TableText(signatures).contains(u"Self-signature"_s),
                 u"self-signature-left"_s, TableText(signatures))) {
    return false;
  }
  signatures->selectRow(0);
  const auto refused = ExpectDone(ctx, u"self-signature-refused"_s,
                                  u"withdrawing the user ID"_s);
  revoke->trigger();
  return WaitFor(
             ctx, [refused]() { return *refused; },
             u"self-signature-refusal-shown"_s) &&
         ctx.Check(signatures->rowCount() == 1, u"self-signature-kept"_s);
}

/**
 * @brief On the own key, revoking a secondary user ID's self-signature offers
 *        Revoke UID, and its button opens that confirmation.
 */
auto SelfSignatureOffersRevokeUid(BattleContext& ctx) -> bool {
  auto* tab = AddOwnUid(ctx);
  if (tab == nullptr) return false;
  const auto tables = tab->findChildren<QTableWidget*>();
  auto* uids = tables.value(0);
  auto* signatures = tables.value(1);
  auto* revoke = ActionNamed(tab, u"Revoke Certification..."_s);
  if (!ctx.Check(uids != nullptr && signatures != nullptr && revoke != nullptr,
                 u"revoke-offered"_s)) {
    return false;
  }
  // The primary user ID is listed first; the other one can be withdrawn.
  uids->selectRow(1);
  if (!WaitFor(
          ctx,
          [&]() {
            return signatures->rowCount() == 1 &&
                   TableText(signatures).contains(u"Self-signature"_s);
          },
          u"self-signature-listed"_s)) {
    return false;
  }
  signatures->selectRow(0);

  auto offered = QSharedPointer<bool>::create(false);
  ctx.Expect({u"self-signature-explained"_s, u"QMessageBox"_s,
              QRegularExpression(u"withdrawing the user ID"_s),
              [offered](QWidget* w) {
                for (auto* button : w->findChildren<QPushButton*>()) {
                  if (button->text() == "Revoke UID..."_L1) {
                    *offered = true;
                    button->click();
                  }
                }
              }});
  auto confirmed = QSharedPointer<bool>::create(false);
  ctx.Expect(
      {u"revoke-uid-confirm"_s, u"QMessageBox"_s,
       QRegularExpression(u"permanently unusable"_s), [confirmed](QWidget* w) {
         *confirmed = true;
         // Only that it opens: the user ID stays.
         auto* box = qobject_cast<QMessageBox*>(w);
         if (auto* cancel =
                 box != nullptr ? box->button(QMessageBox::Cancel) : nullptr) {
           cancel->click();
         }
       }});
  revoke->trigger();
  return WaitFor(
             ctx, [confirmed]() { return *confirmed; },
             u"revoke-uid-opened"_s) &&
         ctx.Check(*offered, u"revoke-uid-offered"_s);
}

auto SetExpiry(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr) return false;
  auto* dialog = OpenDetailsOf(ctx, window, ctx.Keys().own_email);
  auto* tab = dialog != nullptr ? ShowTab(ctx, dialog, kOperaTab) : nullptr;
  auto* modify =
      tab != nullptr
          ? ButtonNamed(tab, u"Modify Expiration Datetime (Primary Key)"_s)
          : nullptr;
  if (!ctx.Check(modify != nullptr && modify->isEnabled(),
                 u"modify-expiry-enabled"_s)) {
    return false;
  }
  auto* detail = ShowTab(ctx, dialog, kDetailTab);
  if (detail == nullptr) return false;
  // The editor's lower bound is the real time, not the pinned clock.
  const auto target = QDateTime::currentDateTime().addDays(400);
  // GnuPG takes an expiry as seconds from its now, which battle runs pin.
  const auto expected = ctx.Engine() == BattleEngine::kGNUPG
                            ? ctx.GetOptions().clock.addDays(400)
                            : target;
  const auto year = QString::number(expected.date().year());
  if (!ctx.Check(!LabelsText(detail).contains(year), u"year-not-shown-yet"_s,
                 year)) {
    return false;
  }

  ctx.Expect({u"expiry-form"_s, u"GpgFrontend::UI::KeySetExpireDateDialog"_s,
              QRegularExpression(), [target](QWidget* form) {
                // As a person does: "Custom Date" first, which enables the
                // date; a key that never expires starts on "Never".
                if (auto* period = form->findChild<QComboBox*>()) {
                  period->setCurrentIndex(0);
                }
                auto* edit = form->findChild<QDateTimeEdit*>();
                if (edit != nullptr && edit->isEnabled()) {
                  edit->setDateTime(target);
                }
                PressOk(form);
              }});
  const auto done =
      ExpectDone(ctx, u"expiry-updated"_s, u"expire date .* updated"_s);
  modify->click();
  return WaitFor(
             ctx, [done]() { return *done; }, u"expiry-reported"_s) &&
         WaitFor(
             ctx, [&]() { return LabelsText(detail).contains(year); },
             u"new-expiry-shown"_s);
}

auto AddSubkey(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr) return false;
  auto* dialog = OpenDetailsOf(ctx, window, ctx.Keys().own_email);
  auto* tab = dialog != nullptr ? ShowTab(ctx, dialog, kSubkeyTab) : nullptr;
  auto* action =
      tab != nullptr ? tab->findChild<QAction*>(u"newSubkeyAction"_s) : nullptr;
  auto* subkeys = tab != nullptr ? tab->findChild<QTableWidget*>() : nullptr;
  if (!ctx.Check(action != nullptr && action->isEnabled() && subkeys != nullptr,
                 u"new-subkey-enabled"_s)) {
    return false;
  }
  const auto rows = subkeys->rowCount();
  // The new subkey gets a passphrase of its own, asked for as a new key's.
  AnswerPassphrases(ctx, u"new-subkey-passphrase"_s, {u"battle-subkey-1"_s});

  ctx.Expect({u"subkey-form"_s, u"GpgFrontend::UI::SubkeyGenerateDialog"_s,
              QRegularExpression(), [](QWidget* form) {
                if (auto* generate =
                        form->findChild<QPushButton*>(u"generateButton"_s)) {
                  generate->click();
                }
              }});
  const auto done =
      ExpectDone(ctx, u"subkey-added"_s, u"generated and added"_s);
  action->trigger();
  return WaitFor(
             ctx, [done]() { return *done; }, u"subkey-reported"_s) &&
         WaitFor(
             ctx, [&]() { return subkeys->rowCount() == rows + 1; },
             u"new-subkey-listed"_s);
}

/**
 * @brief Change Peggy's passphrase; the new one signs, the old one is gone.
 */
auto ChangePassphrase(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"Signed after a new passphrase.\n"_s);
  const auto data = ReadFixture(ctx, kPeggyKeyFile);
  if (window == nullptr || data.isEmpty() || !ImportKeyData(ctx, data) ||
      !WaitKeyListed(ctx, KeyTable(window), kPeggyEmail, true,
                     u"protected-key-listed"_s)) {
    return false;
  }
  auto* dialog = OpenDetailsOf(ctx, window, kPeggyEmail);
  auto* tab = dialog != nullptr ? ShowTab(ctx, dialog, kOperaTab) : nullptr;
  auto* modify =
      tab != nullptr ? ButtonNamed(tab, u"Modify Password"_s) : nullptr;
  if (!ctx.Check(modify != nullptr && modify->isEnabled(),
                 u"modify-password-enabled"_s)) {
    return false;
  }

  const auto fresh = u"battle-secret-2"_s;
  AnswerPassphrases(ctx, u"old-then-new"_s, {kPeggyPassphrase, fresh});
  const auto done =
      ExpectDone(ctx, u"passphrase-changed"_s, u"completed successfully"_s);
  modify->click();
  if (!WaitFor(ctx, [done]() { return *done; }, u"passphrase-reported"_s)) {
    return false;
  }
  dialog->close();

  if (!CheckOnly(ctx, window, kPeggyEmail)) return false;
  AnswerPassphrases(ctx, u"new-passphrase"_s, {fresh});
  const auto status =
      RunTextOperation(ctx, window, &MainWindow::SlotSign, u"sign"_s);
  return ctx.Check(status == kINFO_ERROR_OK, u"new-passphrase-signs"_s,
                   status ? QString::number(*status) : u"none"_s);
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
}

}  // namespace GpgFrontend::Screenshot
