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

#include "shot/battle/prim/Keys.h"

#include <QClipboard>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QInputDialog>
#include <QListWidget>
#include <QMenu>
#include <cstdlib>

#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Ui.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"

namespace GpgFrontend::Screenshot::Prim {

namespace {

constexpr auto kNewUidForm = "GpgFrontend::UI::KeyNewUIDDialog";
constexpr auto kCertifyForm = "GpgFrontend::UI::KeyUIDSignDialog";
constexpr auto kExpiryForm = "GpgFrontend::UI::KeySetExpireDateDialog";
constexpr auto kSubkeyForm = "GpgFrontend::UI::SubkeyGenerateDialog";
constexpr auto kCategoryForm = "GpgFrontend::UI::KeyCategoryEditDialog";
constexpr auto kRevocationForm = "GpgFrontend::UI::RevocationOptionsDialog";
constexpr auto kPrivateKeyHead = "-----BEGIN PGP PRIVATE KEY BLOCK-----";
constexpr auto kPublicKeyHead = "-----BEGIN PGP PUBLIC KEY BLOCK-----";

/// Whether @p a and @p b are the same day, give or take the engine's
/// rounding to a whole day.
auto NearDay(const QDateTime& a, const QDateTime& b) -> bool {
  return a.isValid() && b.isValid() && std::abs(a.daysTo(b)) <= 1;
}

auto TabClass(DetailsTab tab) -> const char* {
  switch (tab) {
    case DetailsTab::kKEY_PAIR:
      return "GpgFrontend::UI::KeyPairDetailTab";
    case DetailsTab::kUIDS:
      return "GpgFrontend::UI::KeyPairUIDTab";
    case DetailsTab::kKEYCHAIN:
      return "GpgFrontend::UI::KeyPairSubkeyTab";
    case DetailsTab::kOPERATIONS:
      return "GpgFrontend::UI::KeyPairOperaTab";
  }
  return "";
}

/// Press the button that accepts @p form's button box.
void Accept(QWidget* form) {
  auto* box = form->findChild<QDialogButtonBox*>();
  for (auto* button :
       box != nullptr ? box->buttons() : QList<QAbstractButton*>{}) {
    if (box->buttonRole(button) == QDialogButtonBox::AcceptRole) {
      button->click();
      return;
    }
  }
}

}  // namespace

// --- Key Management
// -----------------------------------------------------------

KeyMgmt::KeyMgmt(Battle& battle, QWidget* window, QTableView* table)
    : battle_(&battle), window_(window), table_(table) {}

auto KeyMgmt::Select(const QString& email) -> bool {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || table_ == nullptr) return false;
  return SelectKeyRow(ctx, table_, email.toLatin1().constData());
}

auto KeyMgmt::PopupEntry(const QStringList& path) -> QAction* {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || window_ == nullptr) return nullptr;
  auto* popup = window_->findChild<QMenu*>(u"keyPopupMenu"_s);
  if (!Expect(ctx, popup != nullptr, u"key-popup-menu"_s)) return nullptr;
  // The menu follows the selection, and some of it (the categories) is
  // filled in once the selection has settled.
  Within(ctx, kSettleMs,
         [&]() { return ActionAtPath(popup->actions(), path) != nullptr; });
  return MenuEntryIn(ctx, popup->actions(), path, u"key menu"_s);
}

auto KeyMgmt::Act(const QString& email, const QStringList& path) -> bool {
  if (!Select(email)) return false;
  return Trigger(battle_->Ctx(), PopupEntry(path),
                 u"key-menu:"_s + path.join(u'>'));
}

auto KeyMgmt::Action(const QString& object_name) -> QAction* {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || window_ == nullptr) return nullptr;
  auto* action = window_->findChild<QAction*>(object_name);
  Expect(ctx, action != nullptr, u"action:"_s + object_name);
  return action;
}

auto KeyMgmt::Listed(const QString& email, const QString& label) -> bool {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || table_ == nullptr) return false;
  return WaitKeyListed(ctx, table_, email, true, label);
}

auto KeyMgmt::Tick(const QStringList& emails) -> bool {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || table_ == nullptr) return false;
  auto* model = table_->model();
  for (int row = 0; row < model->rowCount(); ++row) {
    model->setData(model->index(row, 0), Qt::Unchecked, Qt::CheckStateRole);
  }
  for (const auto& email : emails) {
    if (!CheckKeyRow(ctx, table_, email.toLatin1().constData())) return false;
  }
  ctx.Step(u"kpm-ticked:"_s + emails.join(u','));
  return Live(ctx);
}

auto KeyMgmt::Menu(const QStringList& path) -> bool {
  auto& ctx = battle_->Ctx();
  return Live(ctx) && window_ != nullptr && Prim::Menu(ctx, window_, path);
}

auto KeyMgmt::ExportPrivate(const QString& email, const QString& path) -> bool {
  auto& ctx = battle_->Ctx();
  OnMessageBox(ctx, u"export-private-warning"_s, u"PRIVATE KEY"_s,
               QMessageBox::Ok);
  OnFileDialog(ctx, u"export-private-file"_s, u"Export Key To File"_s, path);
  const auto done =
      OnDone(ctx, u"export-private-done"_s, u"successfully exported"_s);
  return Act(email, {u"Export"_s, u"Export Private Key..."_s}) &&
         Came(ctx, done, u"export-private-reported"_s) &&
         battle_->FileStarts(path, kPrivateKeyHead, u"file-holds-secret-key"_s);
}

auto KeyMgmt::CopyPublicKey(const QString& email) -> bool {
  auto& ctx = battle_->Ctx();
  QGuiApplication::clipboard()->clear();
  if (!Act(email, {u"Copy"_s, u"Copy Public Key Block"_s})) return false;
  const auto copied = WaitFor(
      ctx,
      []() { return Clipboard().contains(QLatin1StringView(kPublicKeyHead)); },
      u"clipboard-holds-public-key"_s, []() { return Clipboard().left(80); });
  return copied && Expect(ctx, !Clipboard().contains(u"PRIVATE"_s),
                          u"nothing-secret-copied"_s);
}

auto KeyMgmt::DeleteChecked(const QStringList& emails) -> bool {
  auto& ctx = battle_->Ctx();
  if (!Tick(emails)) return false;
  // One question for them all, even with a secret key among them.
  OnMessageBox(ctx, u"delete-checked-confirmation"_s, u"[Dd]elete"_s,
               QMessageBox::Yes);
  if (!Menu({u"Key"_s, u"Delete"_s, u"Delete Checked Keys"_s})) return false;
  for (const auto& email : emails) {
    if (!WaitKeyListed(ctx, table_, email, false, u"gone:"_s + email) ||
        !battle_->Gone(email, u"gone-from-main-window:"_s + email)) {
      return false;
    }
  }
  return true;
}

auto KeyMgmt::ExtendExpiryChecked(const QStringList& emails, int days) -> bool {
  auto& ctx = battle_->Ctx();
  if (!Tick(emails)) return false;
  QMap<QString, QDateTime> before;
  QStringList own;
  for (const auto& email : emails) {
    before.insert(email, battle_->ExpiryOf(email));
    if (TypeOf(email).contains(u"sec"_s)) own.append(email);
  }
  const auto target = QDateTime::currentDateTime().addDays(days);
  OnWindow(
      ctx, u"extend-expiry-form"_s, u"QDialog"_s,
      [target](QWidget* form) {
        if (auto* edit = form->findChild<QDateTimeEdit*>()) {
          edit->setDateTime(target);
        }
        Accept(form);
      },
      u"Extend Expiry"_s);
  if (!Menu({u"Operations"_s, u"Bulk"_s,
             u"Extend Expiry of Checked Keys..."_s})) {
    return false;
  }
  // The engine counts from its own clock.
  const auto want = ExpiryBase(ctx).addDays(days);
  for (const auto& email : emails) {
    const auto mine = own.contains(email);
    const auto label =
        (mine ? u"expiry-extended:"_s : u"expiry-kept:"_s) + email;
    if (!WaitFor(
            ctx,
            [&]() {
              const auto now = battle_->ExpiryOf(email);
              return mine ? NearDay(now, want) : now == before.value(email);
            },
            label,
            [&]() {
              return battle_->ExpiryOf(email).toString(Qt::ISODate) +
                     u" want "_s + want.toString(Qt::ISODate);
            })) {
      return false;
    }
  }
  return true;
}

auto KeyMgmt::CertifyKey(const QString& email) -> bool {
  auto& ctx = battle_->Ctx();
  // The own key is the only one that can certify, so it is ticked already.
  OnWindow(ctx, u"certify-key-form"_s, QString::fromLatin1(kCertifyForm),
           Accept);
  const auto done = OnDone(ctx, u"key-certified"_s, u"has been certified"_s);
  return Select(email) &&
         Trigger(ctx, Action(u"certify_key"_s), u"certify-key"_s) &&
         Came(ctx, done, u"certify-key-reported"_s) &&
         WaitFor(
             ctx, []() { return NoneShown(kCertifyForm); },
             u"certify-key-form-closed"_s);
}

auto KeyMgmt::SetOwnerTrust(const QString& email, const QString& level)
    -> bool {
  auto& ctx = battle_->Ctx();
  OnWindow(
      ctx, u"owner-trust-form"_s, u"QInputDialog"_s,
      [level](QWidget* w) {
        auto* dialog = qobject_cast<QInputDialog*>(w);
        if (dialog == nullptr) return;
        dialog->setTextValue(level);
        dialog->accept();
      },
      u"Owner Trust"_s);
  if (!Act(email, {u"Key Operations"_s, u"Set Owner Trust Level"_s})) {
    return false;
  }
  return WaitFor(
      ctx, [&]() { return battle_->OwnerTrustOf(email) == level; },
      u"owner-trust-set"_s, [&]() { return battle_->OwnerTrustOf(email); });
}

auto KeyMgmt::NewCategory(const QString& name) -> bool {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || window_ == nullptr) return false;
  OnWindow(
      ctx, u"new-category-form"_s, QString::fromLatin1(kCategoryForm),
      [&ctx, name](QWidget* form) {
        Type(ctx,
             Find<QLineEdit>(form, By::Placeholder(u"e.g. Work Contacts"_s)),
             name, u"category-name"_s);
        Accept(form);
      });
  auto* rail = Await<QListWidget>(ctx, window_, By::Name(u"KeyCategoryList"_s),
                                  u"category-rail"_s);
  const auto showing = rail != nullptr ? rail->currentRow() : -1;
  if (!Click(ctx, window_, By::Name(u"addCategoryButton"_s),
             u"new-category"_s) ||
      !WaitFor(
          ctx,
          [rail, name]() {
            return !rail->findItems(name, Qt::MatchContains).isEmpty();
          },
          u"category-listed"_s)) {
    return false;
  }
  // The rail moves to the new category, empty as it is; back to the list
  // the moves after this work on.
  rail->setCurrentRow(showing);
  return WaitFor(
      ctx, [this]() { return table_->isVisible(); }, u"key-list-shown-again"_s);
}

auto KeyMgmt::ShowCategory(const QString& name) -> QTableView* {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || window_ == nullptr) return nullptr;
  auto* rail = Await<QListWidget>(ctx, window_, By::Name(u"KeyCategoryList"_s),
                                  u"category-rail"_s);
  if (rail == nullptr) return nullptr;
  const auto items = rail->findItems(name, Qt::MatchContains);
  if (!Expect(ctx, !items.isEmpty(), u"category:"_s + name)) return nullptr;
  const auto id = items.first()->data(Qt::UserRole).toString();
  rail->setCurrentItem(items.first());
  return Await<QTableView>(ctx, window_, By::Name(id), u"category-shown"_s);
}

auto KeyMgmt::AddToCategory(const QString& email, const QString& name) -> bool {
  auto& ctx = battle_->Ctx();
  if (!Act(email, {u"Category"_s, name})) return false;
  auto* shown = ShowCategory(name);
  return shown != nullptr &&
         WaitKeyListed(ctx, shown, email, true, u"category-lists-key"_s);
}

KeyGroup::KeyGroup(Battle& battle, QWidget* dialog, QString name)
    : battle_(&battle), dialog_(dialog), name_(std::move(name)) {}

auto KeyGroup::Add(const QString& email) -> bool {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || dialog_ == nullptr) return false;
  auto* available = Await<QTableView>(
      ctx, dialog_, By::Name(u"keygroup-available"_s), u"available-keys"_s);
  if (available == nullptr) return false;
  auto* model = available->model();
  for (int row = 0; row < model->rowCount(); ++row) {
    model->setData(model->index(row, 0), Qt::Unchecked, Qt::CheckStateRole);
  }
  return CheckKeyRow(ctx, available, email.toLatin1().constData()) &&
         Click(ctx, dialog_, By::Text(u"Add"_s), u"add-to-group"_s) &&
         WaitFor(
             ctx,
             [&]() { return battle_->GroupMembersOf(name_).contains(email); },
             u"member-added:"_s + email,
             [&]() { return battle_->GroupMembersOf(name_).join(u','); });
}

auto KeyGroup::Remove(const QString& email) -> bool {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || dialog_ == nullptr) return false;
  auto* members = Await<QAbstractItemView>(
      ctx, dialog_, By::Class(u"GpgFrontend::UI::KeyTreeView"_s), u"members"_s);
  const auto row = members != nullptr ? RowHolding(members, email) : -1;
  if (!Expect(ctx, row >= 0, u"member-listed:"_s + email,
              members != nullptr ? ViewText(members) : QString())) {
    return false;
  }
  auto* model = members->model();
  model->setData(model->index(row, 0), Qt::Checked, Qt::CheckStateRole);
  return Click(ctx, dialog_, By::Text(u"Remove"_s), u"remove-from-group"_s) &&
         WaitFor(
             ctx,
             [&]() { return !battle_->GroupMembersOf(name_).contains(email); },
             u"member-removed:"_s + email,
             [&]() { return battle_->GroupMembersOf(name_).join(u','); });
}

auto KeyGroup::Close() -> bool {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || dialog_ == nullptr) return false;
  const auto closed = Prim::Close(ctx, dialog_, u"group-manage-closed"_s);
  if (closed) dialog_ = nullptr;
  return closed;
}

auto KeyMgmt::Delete(const QString& email) -> bool {
  auto& ctx = battle_->Ctx();
  if (!Select(email)) return false;
  OnMessageBox(ctx, u"delete-confirmation"_s, u"[Dd]elete"_s, QMessageBox::Yes);
  return Trigger(ctx, Action(u"delete_selected_keys"_s),
                 u"delete-selected-keys"_s) &&
         WaitKeyListed(ctx, table_, email, false, u"deleted-key-gone"_s) &&
         battle_->Gone(email, u"deleted-key-gone-from-main-window"_s);
}

auto KeyMgmt::TypeOf(const QString& email) const -> QString {
  return CellUnder(table_, RowHolding(table_, email), u"Type"_s);
}

auto KeyMgmt::Close() -> bool {
  return Prim::Close(battle_->Ctx(), window_, u"key-management-closed"_s);
}

// --- Key details
// --------------------------------------------------------------

KeyDetails::KeyDetails(Battle& battle, QWidget* dialog, QString email)
    : battle_(&battle), dialog_(dialog), email_(std::move(email)) {}

auto KeyDetails::Show(DetailsTab tab) -> QWidget* {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || dialog_ == nullptr) return nullptr;
  return Tab(ctx, dialog_, TabClass(tab));
}

auto KeyDetails::Button(DetailsTab tab, const QString& text) -> QPushButton* {
  auto& ctx = battle_->Ctx();
  auto* button = Find<QPushButton>(Show(tab), By::Text(text));
  if (!Expect(ctx, button != nullptr && button->isEnabled(),
              u"button-enabled:"_s + text)) {
    return nullptr;
  }
  return button;
}

auto KeyDetails::TabAction(DetailsTab tab, const QString& text) -> QAction* {
  auto& ctx = battle_->Ctx();
  auto* page = Show(tab);
  QAction* found = nullptr;
  for (auto* action :
       page != nullptr ? page->findChildren<QAction*>() : QList<QAction*>{}) {
    if (SameLabel(action->text(), text) || action->objectName() == text) {
      found = action;
    }
  }
  if (!Expect(ctx, found != nullptr && found->isEnabled(),
              u"action-enabled:"_s + text)) {
    return nullptr;
  }
  return found;
}

auto KeyDetails::Labels(DetailsTab tab) -> QString {
  return LabelsText(Show(tab));
}

auto KeyDetails::UidTable(int index) -> QTableWidget* {
  auto* page = Show(DetailsTab::kUIDS);
  return page != nullptr ? page->findChildren<QTableWidget*>().value(index)
                         : nullptr;
}

auto KeyDetails::KeychainTable() -> QTableWidget* {
  auto* page = Show(DetailsTab::kKEYCHAIN);
  return page != nullptr ? page->findChild<QTableWidget*>() : nullptr;
}

auto KeyDetails::AddUid(const QString& name, const QString& email) -> bool {
  auto& ctx = battle_->Ctx();
  auto* add = Button(DetailsTab::kUIDS, u"New UID"_s);
  auto* uids = UidTable(0);
  if (add == nullptr || uids == nullptr) return false;
  OnForm(ctx, u"new-uid-form"_s, QString::fromLatin1(kNewUidForm),
         [name, email](QWidget* form) {
           if (auto* edit =
                   Find<QLineEdit>(form, By::Placeholder(u"Full name"_s))) {
             edit->setText(name);
           }
           if (auto* edit = Find<QLineEdit>(
                   form, By::Placeholder(u"name@example.com"_s))) {
             edit->setText(email);
           }
         });
  const auto done = OnDone(ctx, u"uid-added"_s, u"added a new UID"_s);
  return Click(ctx, add, u"new-uid"_s) &&
         Came(ctx, done, u"uid-added-reported"_s) &&
         WaitFor(
             ctx, []() { return NoneShown(kNewUidForm); },
             u"new-uid-form-closed"_s) &&
         WaitFor(
             ctx, [&]() { return ViewText(uids).contains(email); },
             u"new-uid-listed"_s, [&]() { return ViewText(uids); });
}

auto KeyDetails::CertifyUid(const QString& certifier) -> bool {
  auto& ctx = battle_->Ctx();
  auto* certify = TabAction(DetailsTab::kUIDS, u"Certify User ID..."_s);
  auto* signatures = UidTable(1);
  if (certify == nullptr || signatures == nullptr) return false;
  // The certifier is the only key that can certify, so it is ticked already.
  OnWindow(ctx, u"certify-form"_s, QString::fromLatin1(kCertifyForm), Accept);
  const auto done = OnDone(ctx, u"certified"_s, u"has been certified"_s);
  return Trigger(ctx, certify, u"certify-uid"_s) &&
         Came(ctx, done, u"certify-reported"_s) &&
         WaitFor(
             ctx, []() { return NoneShown(kCertifyForm); },
             u"certify-form-closed"_s) &&
         WaitFor(
             ctx, [&]() { return ViewText(signatures).contains(certifier); },
             u"certification-listed"_s, [&]() { return ViewText(signatures); });
}

auto KeyDetails::SetExpiry(int days) -> bool {
  auto& ctx = battle_->Ctx();
  auto* modify = Button(DetailsTab::kOPERATIONS,
                        u"Modify Expiration Datetime (Primary Key)"_s);
  if (modify == nullptr) return false;
  // The editor's lower bound is the real time; the engine may count the
  // expiry from a clock of its own.
  const auto target = QDateTime::currentDateTime().addDays(days);
  const auto year =
      QString::number(ExpiryBase(ctx).addDays(days).date().year());
  if (!Expect(ctx, !Labels(DetailsTab::kKEY_PAIR).contains(year),
              u"year-not-shown-yet"_s, year)) {
    return false;
  }
  Show(DetailsTab::kOPERATIONS);
  OnWindow(ctx, u"expiry-form"_s, QString::fromLatin1(kExpiryForm),
           [target](QWidget* form) {
             // As a person does: "Custom Date" first, which enables the date;
             // a key that never expires starts on "Never".
             if (auto* period = form->findChild<QComboBox*>()) {
               period->setCurrentIndex(0);
             }
             auto* edit = form->findChild<QDateTimeEdit*>();
             if (edit != nullptr && edit->isEnabled())
               edit->setDateTime(target);
             if (auto* ok = AcceptButtonOf(form)) ok->click();
           });
  const auto done =
      OnDone(ctx, u"expiry-updated"_s, u"expire date .* updated"_s);
  if (!Click(ctx, modify, u"modify-expiry"_s) ||
      !Came(ctx, done, u"expiry-reported"_s)) {
    return false;
  }
  auto* pair = Show(DetailsTab::kKEY_PAIR);
  return WaitFor(
      ctx, [&]() { return LabelsText(pair).contains(year); },
      u"new-expiry-shown"_s, [&]() { return year; });
}

auto KeyDetails::AddSubkey(const QString& passphrase) -> bool {
  auto& ctx = battle_->Ctx();
  auto* page = Show(DetailsTab::kKEYCHAIN);
  auto* action = page != nullptr
                     ? page->findChild<QAction*>(u"newSubkeyAction"_s)
                     : nullptr;
  auto* subkeys = KeychainTable();
  if (!Expect(ctx, subkeys != nullptr, u"keychain-listed"_s)) return false;
  const auto rows = subkeys->rowCount();
  // The new subkey gets a passphrase of its own, asked for as a new key's.
  battle_->Answer(u"new-subkey-passphrase"_s, {passphrase});
  OnWindow(ctx, u"subkey-form"_s, QString::fromLatin1(kSubkeyForm),
           [](QWidget* form) {
             if (auto* generate =
                     form->findChild<QPushButton*>(u"generateButton"_s)) {
               generate->click();
             }
           });
  const auto done = OnDone(ctx, u"subkey-added"_s, u"generated and added"_s);
  return Trigger(ctx, action, u"new-subkey"_s) &&
         Came(ctx, done, u"subkey-reported"_s) &&
         WaitFor(
             ctx, [&]() { return subkeys->rowCount() == rows + 1; },
             u"new-subkey-listed"_s,
             [&]() { return QString::number(subkeys->rowCount()); });
}

auto KeyDetails::GenerateRevocation(const QString& path) -> bool {
  auto& ctx = battle_->Ctx();
  auto* generate =
      TabAction(DetailsTab::kOPERATIONS, u"Generate Revoke Certificate"_s);
  if (generate == nullptr) return false;
  OnWindow(ctx, u"revocation-options"_s, QString::fromLatin1(kRevocationForm),
           Accept);
  OnFileDialog(ctx, u"revocation-file"_s, u"Generate revocation certificate"_s,
               path);
  return Trigger(ctx, generate, u"generate-revocation"_s) &&
         battle_->FileHas(path, "-----BEGIN PGP", u"revocation-written"_s) &&
         Expect(ctx, !battle_->IsRevoked(email_), u"not-revoked-yet"_s);
}

auto KeyDetails::ImportRevocation(const QString& path) -> bool {
  auto& ctx = battle_->Ctx();
  auto* import =
      TabAction(DetailsTab::kOPERATIONS, u"Import Revoke Certificate"_s);
  if (import == nullptr) return false;
  OnMessageBox(ctx, u"revocation-import-warning"_s, u"REVOCATION CERTIFICATE"_s,
               QMessageBox::Ok);
  OnFileDialog(ctx, u"revocation-import-file"_s,
               u"Import Key Revocation Certificate"_s, path);
  const auto done =
      OnDone(ctx, u"key-revoked"_s, u"The key has been revoked"_s);
  return Trigger(ctx, import, u"import-revocation"_s) &&
         Came(ctx, done, u"key-revoked-reported"_s) &&
         WaitFor(
             ctx, [this]() { return battle_->IsRevoked(email_); },
             u"key-revoked-in-database"_s);
}

auto KeyDetails::pick_subkey(int row) -> QString {
  auto& ctx = battle_->Ctx();
  auto* table = KeychainTable();
  if (!Expect(ctx, table != nullptr && row < table->rowCount(),
              u"keychain-row"_s, QString::number(row))) {
    return {};
  }
  table->clearSelection();
  table->selectRow(row);
  const auto* item = table->item(row, 0);
  return item != nullptr ? item->text() : QString();
}

auto KeyDetails::subkey_facts(const QString& id) const -> SubkeyFacts {
  for (const auto& facts : battle_->SubkeysOf(email_)) {
    if (!id.isEmpty() && (facts.id.endsWith(id, Qt::CaseInsensitive) ||
                          id.endsWith(facts.id, Qt::CaseInsensitive))) {
      return facts;
    }
  }
  return {};
}

auto KeyDetails::ExportSubkey(int row, const QString& path) -> bool {
  auto& ctx = battle_->Ctx();
  if (pick_subkey(row).isEmpty()) return false;
  OnMessageBox(ctx, u"export-subkey-question"_s, u"without the primary key"_s,
               QMessageBox::Yes);
  OnFileDialog(ctx, u"export-subkey-file"_s, u"Export Key To File"_s, path);
  const auto done =
      OnDone(ctx, u"export-subkey-done"_s, u"successfully exported"_s);
  return Click(ctx, Show(DetailsTab::kKEYCHAIN),
               By::Name(u"exportSubkeyButton"_s), u"export-subkey"_s) &&
         Came(ctx, done, u"export-subkey-reported"_s) &&
         battle_->FileStarts(path, kPrivateKeyHead,
                             u"file-holds-secret-subkey"_s);
}

auto KeyDetails::SubkeyExpiry(int row, int days) -> bool {
  auto& ctx = battle_->Ctx();
  const auto id = pick_subkey(row);
  auto* edit = TabAction(DetailsTab::kKEYCHAIN, u"Set Expiry..."_s);
  if (id.isEmpty() || edit == nullptr) return false;
  const auto target = QDateTime::currentDateTime().addDays(days);
  OnWindow(ctx, u"subkey-expiry-form"_s, QString::fromLatin1(kExpiryForm),
           [target](QWidget* form) {
             if (auto* period = form->findChild<QComboBox*>()) {
               period->setCurrentIndex(0);
             }
             auto* date = form->findChild<QDateTimeEdit*>();
             if (date != nullptr && date->isEnabled()) {
               date->setDateTime(target);
             }
             if (auto* ok = AcceptButtonOf(form)) ok->click();
           });
  const auto done =
      OnDone(ctx, u"subkey-expiry-updated"_s, u"expire date .* updated"_s);
  // The engine counts from its own clock.
  const auto want = ExpiryBase(ctx).addDays(days);
  return Trigger(ctx, edit, u"subkey-expiry"_s) &&
         Came(ctx, done, u"subkey-expiry-reported"_s) &&
         WaitFor(
             ctx, [&]() { return NearDay(subkey_facts(id).expires, want); },
             u"subkey-expiry-in-database"_s,
             [&]() {
               return subkey_facts(id).expires.toString(Qt::ISODate) +
                      u" want "_s + want.toString(Qt::ISODate);
             });
}

auto KeyDetails::RevokeSubkey(int row) -> bool {
  auto& ctx = battle_->Ctx();
  const auto id = pick_subkey(row);
  auto* revoke = TabAction(DetailsTab::kKEYCHAIN, u"Revoke..."_s);
  if (id.isEmpty() || revoke == nullptr) return false;
  OnMessageBox(ctx, u"revoke-subkey-confirm"_s, u"Revoke Subkey"_s,
               QMessageBox::Yes);
  OnWindow(ctx, u"subkey-revocation-options"_s,
           QString::fromLatin1(kRevocationForm), Accept);
  const auto done = OnDone(ctx, u"subkey-revoked"_s, u"successfully revoked"_s);
  return Trigger(ctx, revoke, u"revoke-subkey"_s) &&
         Came(ctx, done, u"subkey-revoked-reported"_s) &&
         WaitFor(
             ctx, [&]() { return subkey_facts(id).revoked; },
             u"subkey-revoked-in-database"_s) &&
         Expect(ctx, !battle_->IsRevoked(email_), u"key-pair-not-revoked"_s);
}

auto KeyDetails::DeleteSubkey(int row) -> bool {
  auto& ctx = battle_->Ctx();
  auto* table = KeychainTable();
  const auto id = pick_subkey(row);
  auto* remove = TabAction(DetailsTab::kKEYCHAIN, u"Delete..."_s);
  if (id.isEmpty() || remove == nullptr) return false;
  const auto rows = table->rowCount();
  OnMessageBox(ctx, u"delete-subkey-confirm"_s, u"delete the subkey"_s,
               QMessageBox::Yes);
  const auto done = OnDone(ctx, u"subkey-deleted"_s, u"successfully deleted"_s);
  return Trigger(ctx, remove, u"delete-subkey"_s) &&
         Came(ctx, done, u"subkey-deleted-reported"_s) &&
         WaitFor(
             ctx,
             [&]() {
               return table->rowCount() == rows - 1 &&
                      subkey_facts(id).id.isEmpty();
             },
             u"subkey-gone"_s,
             [&]() { return QString::number(table->rowCount()); });
}

auto KeyDetails::pick_uid(const QString& email) -> bool {
  auto& ctx = battle_->Ctx();
  auto* uids = UidTable(0);
  const auto row = uids != nullptr ? RowHolding(uids, email) : -1;
  if (!Expect(ctx, row >= 0, u"uid-row:"_s + email,
              uids != nullptr ? ViewText(uids) : QString())) {
    return false;
  }
  uids->clearSelection();
  uids->selectRow(row);
  return true;
}

auto KeyDetails::SetPrimaryUid(const QString& email) -> bool {
  auto& ctx = battle_->Ctx();
  if (!pick_uid(email)) return false;
  OnMessageBox(ctx, u"set-primary-confirm"_s, u"set the Primary UID"_s,
               QMessageBox::Yes);
  auto* uids = UidTable(0);
  return Trigger(ctx, TabAction(DetailsTab::kUIDS, u"Set As Primary"_s),
                 u"set-primary-uid"_s) &&
         WaitFor(
             ctx, [&]() { return battle_->PrimaryEmailOf(email) == email; },
             u"primary-uid-in-database"_s,
             [&]() { return battle_->PrimaryEmailOf(email); }) &&
         // The primary user ID is listed first.
         WaitFor(
             ctx, [&]() { return RowHolding(uids, email) == 0; },
             u"primary-uid-listed-first"_s, [&]() { return ViewText(uids); });
}

auto KeyDetails::DeleteUid(const QString& email) -> bool {
  auto& ctx = battle_->Ctx();
  if (!pick_uid(email)) return false;
  auto* uids = UidTable(0);
  // Looked up through a user ID that stays: one that is gone finds no key,
  // and an empty list holds nothing.
  auto others = battle_->UidEmailsOf(email_);
  others.removeAll(email);
  if (!Expect(ctx, !others.isEmpty(), u"another-uid-stays"_s)) return false;
  const auto stays = others.first();
  if (email == email_) email_ = stays;
  OnMessageBox(ctx, u"delete-uid-confirm"_s, u"delete the following UID"_s,
               QMessageBox::Yes);
  const auto done =
      OnDone(ctx, u"uid-deleted"_s, u"Successfully deleted the UID"_s);
  return Trigger(ctx, TabAction(DetailsTab::kUIDS, u"Delete UID"_s),
                 u"delete-uid"_s) &&
         Came(ctx, done, u"uid-deleted-reported"_s) &&
         WaitFor(
             ctx,
             [&]() {
               const auto left = battle_->UidEmailsOf(stays);
               return !ViewText(uids).contains(email) && left.contains(stays) &&
                      !left.contains(email);
             },
             u"uid-gone"_s, [&]() { return ViewText(uids); });
}

auto KeyDetails::ChangePassphrase(const QString& old_passphrase,
                                  const QString& new_passphrase) -> bool {
  auto& ctx = battle_->Ctx();
  auto* modify = Button(DetailsTab::kOPERATIONS, u"Modify Password"_s);
  if (modify == nullptr) return false;
  battle_->Answer(u"old-then-new"_s, {old_passphrase, new_passphrase});
  const auto done =
      OnDone(ctx, u"passphrase-changed"_s, u"completed successfully"_s);
  return Click(ctx, modify, u"modify-password"_s) &&
         Came(ctx, done, u"passphrase-reported"_s);
}

auto KeyDetails::Close() -> bool {
  return Prim::Close(battle_->Ctx(), dialog_, u"key-details-closed"_s);
}

}  // namespace GpgFrontend::Screenshot::Prim
