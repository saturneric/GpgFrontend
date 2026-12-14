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

#include <QAction>
#include <QApplication>
#include <QCborMap>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QProgressBar>
#include <QToolButton>
#include <QTreeView>

#include "core/function/CacheManager.h"
#include "core/function/GlobalSettingStation.h"
#include "core/model/GFBuffer.h"
#include "core/module/ModuleSettingsPolicy.h"
#include "shot/ScreenshotEnv.h"
#include "shot/ScreenshotScenario.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/command/CommandRegistry.h"
#include "ui/main_window/MainWindow.h"
#include "ui/widgets/TextEdit.h"

namespace GpgFrontend::Screenshot {

namespace {

using UI::MainWindow;

constexpr auto kEmailModule = "com.bktus.gpgfrontend.module.email";
/// The email module's views: not exported, so only reached by class name.
constexpr auto kPageViewClass = "EMailPageView";
/// What the module's Message Details window is, by class.
constexpr auto kDetailsDialogClass = "QDialog";
constexpr auto kMailboxViewClass = "EMailMailboxView";
constexpr auto kFolderTreeClass = "EMailFolderTree";
/// Where the mock IMAP server (scripts/shot/imapmock.py) listens, host:port.
constexpr auto kMailServerEnv = "GF_SCREENSHOT_MAIL_SERVER";
/// The only port the module speaks IMAP on without TLS.
constexpr quint16 kCleartextImapPort = 143;
/// Alice's account in SeedMailAccounts(), the one the Mailbox opens.
constexpr auto kAliceAccountId = "6f1c2a52-0b5e-4c2e-9d6a-1a2b3c4d5e01";
/// The signed message selected in the Mailbox shots, from Alice herself.
constexpr auto kChecklistSubject = "Release checklist";

auto Account(const QString& id, bool enabled, const QString& name,
             const QString& address, const QString& domain) -> QJsonObject {
  const auto transport = [&](const QString& host) {
    return QJsonObject{{"enabled", true},
                       {"host", host + u"."_s + domain},
                       {"tls", u"implicit"_s},
                       {"username", address},
                       {"pinned_cert_sha256", QString()}};
  };
  return QJsonObject{{"id", id},
                     {"enabled", enabled},
                     {"display_name", name},
                     {"address", address},
                     {"reply_to", QString()},
                     {"default_key_fpr", QString()},
                     {"imap", transport(u"imap"_s)},
                     {"smtp", transport(u"smtp"_s)},
                     {"sent_folder_override", QString()}};
}

/**
 * @brief Give the email module Alice's account and a disabled old one, as
 *        Add Account would have stored them. Fixed ids, so nothing in the
 *        image changes between runs; no password, since nothing connects.
 */
void SeedMailAccounts() {
  const auto group =
      Module::ModuleSettingsGroup(QString::fromLatin1(kEmailModule));
  const QJsonArray accounts{
      Account(u"6f1c2a52-0b5e-4c2e-9d6a-1a2b3c4d5e01"_s, true,
              u"Alice Example"_s, u"alice@example.com"_s, u"example.com"_s),
      Account(u"6f1c2a52-0b5e-4c2e-9d6a-1a2b3c4d5e02"_s, false,
              u"Alice Example"_s, u"alice@old.example.net"_s,
              u"old.example.net"_s),
  };
  auto settings = GetSettings();
  settings.setValue(group + u"/schema_version"_s, 1);
  settings.setValue(group + u"/accounts"_s,
                    QString::fromUtf8(QJsonDocument(accounts).toJson(
                        QJsonDocument::Compact)));
  settings.setValue(group + u"/default_account"_s,
                    accounts.first().toObject().value("id").toString());
  settings.sync();
}

/**
 * @brief The main window with the fixture @p name open in an email tab.
 * @return the window and the tab's view, or nulls after the failure
 */
auto OpenEmail(ScenarioContext& ctx, const QString& name, bool saved)
    -> std::pair<MainWindow*, QWidget*> {
  QFile file(ctx.FixturePath(name));
  if (!file.open(QIODevice::ReadOnly)) {
    ctx.Fail(kEXIT_USAGE, u"fixture-missing"_s, file.fileName());
    return {};
  }
  // Behind a dialog-only capture, the backdrop size.
  const auto size = ctx.GetSize().isValid() ? ctx.GetSize() : kBackdropSize;
  auto* window = OpenMainWindow(ctx, size, u"note.txt"_s, LetterText());
  auto* edit = window != nullptr ? window->findChild<UI::TextEdit*>() : nullptr;
  if (edit == nullptr) return {};
  edit->OpenDocument(u"email"_s, name, saved ? file.fileName() : QString(),
                     GFBuffer(file.readAll()), saved);

  QWidget* view = nullptr;
  if (!ctx.WaitUntil(
          {},
          [&]() {
            for (auto* w : window->findChildren<QWidget*>()) {
              if (w->isVisible() && w->inherits(kPageViewClass)) view = w;
            }
            return view != nullptr;
          },
          {}, u"email-view-shown"_s)) {
    return {};
  }
  return {window, view};
}

/// The security badge of @p view's message, and the menu behind it.
auto SecurityBadge(ScenarioContext& ctx, QWidget* view) -> QToolButton* {
  auto* badge = view->findChild<QToolButton*>(u"emailSecurityButton"_s);
  if (badge == nullptr || badge->menu() == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"email-security-badge-missing"_s);
    return nullptr;
  }
  if (!ctx.WaitUntil(
          {}, [&]() { return badge->isVisible(); }, {},
          u"email-security-badge-shown"_s)) {
    return nullptr;
  }
  return badge;
}

/// The badge menu's entry at @p index, built fresh for the current state.
auto BadgeEntry(QToolButton* badge, int index) -> QAction* {
  QList<QAction*> entries;
  for (auto* action : badge->menu()->actions()) {
    if (!action->isSeparator()) entries.append(action);
  }
  return index < entries.size() ? entries.at(index) : nullptr;
}

/**
 * @brief The signed message opened and its signature checked.
 */
auto OpenVerified(ScenarioContext& ctx)
    -> std::tuple<MainWindow*, QWidget*, QToolButton*> {
  auto [window, view] = OpenEmail(ctx, u"signed-release.eml"_s, true);
  auto* badge = view != nullptr ? SecurityBadge(ctx, view) : nullptr;
  if (badge == nullptr) return {};
  // Verify is the host's Operations action, which hands the e-mail tab to
  // the module; the badge menu only looks things up.
  auto* verify = window->findChild<QAction*>(u"verify"_s);
  if (verify == nullptr || !verify->isEnabled()) {
    ctx.Fail(kEXIT_USAGE, u"email-verify-missing"_s);
    return {};
  }
  const auto before = badge->text();
  if (!ctx.WaitUntil(
          [&]() { verify->trigger(); },
          [&]() { return badge->text() != before && !WaitingDialogVisible(); },
          {}, u"email-verified"_s,
          [&]() { return u"badge=%1"_s.arg(badge->text()); })) {
    return {};
  }
  return {window, view, badge};
}

auto VerifiedScenario(ScenarioContext& ctx) -> bool {
  auto [window, view, badge] = OpenVerified(ctx);
  if (badge == nullptr) return false;
  ctx.SetTarget(window, CaptureMode::kWINDOW);
  ctx.AddHighlight(u"securityBadge"_s, badge);
  return SettleActive(ctx, window, u"email-verified-settled"_s);
}

/**
 * @brief Message Details on its Security tab, from the verified badge.
 */
auto SignatureDetailsScenario(ScenarioContext& ctx) -> bool {
  auto [window, view, badge] = OpenVerified(ctx);
  if (badge == nullptr) return false;
  // Signature Details... leads the menu of a signed message.
  auto* details = BadgeEntry(badge, 0);
  if (details == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"email-details-missing"_s);
    return false;
  }
  QWidget* dialog = nullptr;
  if (!ctx.WaitUntil([&]() { details->trigger(); },
                     [&]() {
                       dialog =
                           view->findChild<QWidget*>(u"emailDetailsDialog"_s);
                       return dialog != nullptr && dialog->isVisible();
                     },
                     {}, u"email-details-shown"_s)) {
    return false;
  }
  if (ctx.GetSize().isValid()) dialog->resize(ctx.GetSize());
  ctx.SetTarget(dialog, CaptureMode::kDIALOG);
  return SettleActive(ctx, dialog, u"email-details-settled"_s);
}

/**
 * @brief A draft in the Mail Editor, the Operations menu open at Sign.
 *
 * Sign and Encrypt are the Host's operations on the current tab; the
 * draft's security badge only says what the message is.
 */
auto EditorSecurityMenuScenario(ScenarioContext& ctx) -> bool {
  auto [window, view] = OpenEmail(ctx, u"draft-release.eml"_s, false);
  if (view == nullptr) return false;

  auto* bar = window->menuBar();
  auto* sign = window->findChild<QAction*>(u"sign"_s);
  auto [menu, entry] = MenuHolding(bar->actions(), sign);
  if (menu == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"operations-menu-missing"_s);
    return false;
  }
  // Sign is offered once the sender's key is ticked in the Key ToolBox.
  if (!CheckKeyRow(ctx, KeyTable(window), kAliceEmail) ||
      !ctx.WaitUntil(
          {}, [&]() { return sign->isEnabled(); }, {},
          u"email-sign-enabled"_s)) {
    return false;
  }

  // Through the menu bar, so "Operations" is drawn as the open item.
  if (!ctx.WaitUntil([&]() { bar->setActiveAction(entry); },
                     [&]() { return menu->isVisible(); },
                     {ScenarioContext::On(menu, &QMenu::aboutToShow)},
                     u"email-security-menu"_s)) {
    return false;
  }
  menu->setActiveAction(sign);

  ctx.SetTarget(window, CaptureMode::kCOMPOSITE);
  ctx.AddPopup(menu);
  ctx.AddHighlight(u"sign"_s, menu, menu->actionGeometry(sign));
  return ctx.WaitSettled(
      window,
      [&]() {
        return bar->activeAction() == entry && menu->activeAction() == sign;
      },
      u"email-security-menu-settled"_s);
}

/**
 * @brief An HTML-only message, shown as its source with the notice above.
 */
auto HtmlNoticeScenario(ScenarioContext& ctx) -> bool {
  auto [window, view] = OpenEmail(ctx, u"newsletter.eml"_s, true);
  if (view == nullptr) return false;
  ctx.SetTarget(window, CaptureMode::kWINDOW);
  return SettleActive(ctx, window, u"email-html-settled"_s);
}

/**
 * @brief Settings > Mail Accounts with Alice's account and a disabled one.
 */
auto AccountsPageScenario(ScenarioContext& ctx) -> bool {
  SeedMailAccounts();
  auto* window =
      OpenMainWindow(ctx, kBackdropSize, u"note.txt"_s, LetterText());
  if (window == nullptr) return false;
  auto [dialog, page] =
      OpenSettingsPage(ctx, window, "EMailAccountSettingsPage");
  if (page == nullptr) return false;
  ctx.SetTarget(dialog, CaptureMode::kDIALOG);
  return SettleActive(ctx, dialog, u"email-accounts-settled"_s);
}

/**
 * @brief Alice's account served by the mock IMAP server, its password stored
 *        as the account form would have: the Mailbox connects at once.
 */
auto SeedMailboxAccount(ScenarioContext& ctx) -> bool {
  const auto address = qEnvironmentVariable(kMailServerEnv).split(u':');
  bool port_ok = false;
  const auto port = address.size() == 2 ? address[1].toUShort(&port_ok) : 0;
  if (!port_ok || port != kCleartextImapPort) {
    ctx.Fail(kEXIT_USAGE, u"mail-server-missing"_s,
             QString::fromLatin1(kMailServerEnv));
    return false;
  }
  const auto id = QString::fromLatin1(kAliceAccountId);
  const auto transport = [&](bool enabled) {
    return QJsonObject{{"enabled", enabled},
                       {"host", enabled ? address[0] : QString()},
                       {"tls", u"none"_s},
                       {"username", u"alice@example.com"_s},
                       {"pinned_cert_sha256", QString()}};
  };
  const QJsonArray accounts{QJsonObject{{"id", id},
                                        {"enabled", true},
                                        {"display_name", u"Alice Example"_s},
                                        {"address", u"alice@example.com"_s},
                                        {"reply_to", QString()},
                                        {"default_key_fpr", QString()},
                                        {"imap", transport(true)},
                                        {"smtp", transport(false)},
                                        {"sent_folder_override", QString()}}};
  const auto group =
      Module::ModuleSettingsGroup(QString::fromLatin1(kEmailModule));
  auto settings = GetSettings();
  settings.setValue(group + u"/schema_version"_s, 1);
  settings.setValue(group + u"/accounts"_s,
                    QString::fromUtf8(QJsonDocument(accounts).toJson(
                        QJsonDocument::Compact)));
  settings.setValue(group + u"/default_account"_s, id);
  settings.sync();

  // The module's secure durable store (2), under its credential key.
  CacheManager::GetInstance().SaveSecDurableCache(
      u"__module_v2/%1/2/mail/cred/%2"_s.arg(QString::fromLatin1(kEmailModule),
                                             id),
      GFBuffer(QByteArray("demo")), true);
  return true;
}

/// The Mailbox's message list: the tree that is not the folder list.
auto MessageList(QWidget* mailbox) -> QTreeView* {
  for (auto* tree : mailbox->findChildren<QTreeView*>()) {
    if (!tree->inherits(kFolderTreeClass)) return tree;
  }
  return nullptr;
}

/// The row of @p list whose subject is @p subject; -1 when none is.
auto MessageRow(QTreeView* list, const QString& subject) -> int {
  auto* model = list->model();
  for (int row = 0; row < model->rowCount(); ++row) {
    for (int column = 0; column < model->columnCount(); ++column) {
      if (model->index(row, column).data().toString() == subject) return row;
    }
  }
  return -1;
}

/// Whether some cell of @p list says @p text.
auto ListSays(QTreeView* list, const QString& text) -> bool {
  auto* model = list->model();
  for (int row = 0; row < model->rowCount(); ++row) {
    for (int column = 0; column < model->columnCount(); ++column) {
      if (model->index(row, column).data().toString() == text) return true;
    }
  }
  return false;
}

/// No download, check or listing of @p mailbox is under way.
auto MailboxIdle(QWidget* mailbox, QTreeView* list) -> bool {
  for (auto* bar : mailbox->findChildren<QProgressBar*>()) {
    if (bar->isVisible()) return false;
  }
  return !ListSays(
      list, QCoreApplication::translate("EMailMessageModel", "Checking..."));
}

/**
 * @brief The main window with the Mailbox tab of Alice's account open on the
 *        mock server's Inbox, every signature checked.
 * @return the window, the Mailbox and its message list, or nulls
 */
auto OpenMailbox(ScenarioContext& ctx)
    -> std::tuple<MainWindow*, QWidget*, QTreeView*> {
  if (!SeedMailboxAccount(ctx)) return {};
  auto* window =
      OpenMainWindow(ctx, ctx.GetSize(), u"note.txt"_s, LetterText());
  if (window == nullptr) return {};

  QWidget* mailbox = nullptr;
  QTreeView* list = nullptr;
  if (!ctx.WaitUntil(
          [&]() {
            const auto ticket = UI::CommandRegistry::Instance().Invoke(
                QString::fromLatin1(kEmailModule) + u".open_mailbox"_s,
                QCborMap{}, {}, UI::CommandCaller{}, {},
                [](const gf::cmd::RawResult&) {});
            if (ticket.status != GF_CMD_OK) {
              ctx.Fail(kEXIT_USAGE, u"mailbox-command-refused"_s,
                       QString::number(ticket.status));
            }
          },
          [&]() {
            for (auto* w : window->findChildren<QWidget*>()) {
              if (w->isVisible() && w->inherits(kMailboxViewClass)) {
                mailbox = w;
              }
            }
            list = mailbox != nullptr ? MessageList(mailbox) : nullptr;
            return list != nullptr;
          },
          {}, u"mailbox-shown"_s)) {
    return {};
  }

  // The Inbox listed, and each signature in it looked at.
  const auto verified =
      QCoreApplication::translate("EMailMessageModel", "Verified");
  if (!ctx.WaitUntil(
          {},
          [&]() {
            return list->model()->rowCount() >= 6 && ListSays(list, verified) &&
                   MailboxIdle(mailbox, list);
          },
          ModelHooks(list->model()), u"mailbox-listed"_s,
          [&]() { return u"rows=%1"_s.arg(list->model()->rowCount()); })) {
    return {};
  }
  return {window, mailbox, list};
}

/// Selects the message @p subject in @p list and waits for its card.
auto SelectMessage(ScenarioContext& ctx, QWidget* mailbox, QTreeView* list,
                   const QString& subject) -> bool {
  const auto row = MessageRow(list, subject);
  if (row < 0) {
    ctx.Fail(kEXIT_USAGE, u"mailbox-message-missing"_s, subject);
    return false;
  }
  list->selectionModel()->setCurrentIndex(
      list->model()->index(row, 0),
      QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
  return ctx.WaitUntil(
      {},
      [&]() {
        QWidget* card = nullptr;
        for (auto* w : mailbox->findChildren<QWidget*>()) {
          if (w->isVisible() && w->inherits("EMailMessageCard")) card = w;
        }
        return card != nullptr && MailboxIdle(mailbox, list);
      },
      {}, u"mailbox-message-shown"_s);
}

/**
 * @brief The Mailbox on the Inbox, the release checklist Alice signed
 *        selected and its card beside the list.
 */
auto MailboxOverviewScenario(ScenarioContext& ctx) -> bool {
  auto [window, mailbox, list] = OpenMailbox(ctx);
  if (list == nullptr ||
      !SelectMessage(ctx, mailbox, list,
                     QString::fromLatin1(kChecklistSubject))) {
    return false;
  }
  ctx.SetTarget(window, CaptureMode::kWINDOW);
  return SettleActive(ctx, window, u"mailbox-overview-settled"_s);
}

/**
 * @brief The Inbox narrowed to signed messages by "is:signed" in the search.
 */
auto MailboxSearchScenario(ScenarioContext& ctx) -> bool {
  auto [window, mailbox, list] = OpenMailbox(ctx);
  if (list == nullptr) return false;
  QLineEdit* search = nullptr;
  for (auto* edit : mailbox->findChildren<QLineEdit*>()) {
    if (edit->isVisible() && edit->isClearButtonEnabled()) search = edit;
  }
  if (search == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"mailbox-search-missing"_s);
    return false;
  }
  // Typing filters what is listed, after a short pause; the signed ones are
  // the conference invitation and the checklist.
  if (!ctx.WaitUntil(
          [&]() { search->setText(u"is:signed"_s); },
          [&]() { return list->model()->rowCount() == 2; },
          ModelHooks(list->model()), u"mailbox-searched"_s,
          [&]() { return u"rows=%1"_s.arg(list->model()->rowCount()); }) ||
      !SelectMessage(ctx, mailbox, list,
                     QString::fromLatin1(kChecklistSubject))) {
    return false;
  }
  ctx.SetTarget(window, CaptureMode::kWINDOW);
  ctx.AddHighlight(u"search"_s, search);
  return SettleActive(ctx, window, u"mailbox-search-settled"_s);
}

/**
 * @brief More > Move To on the selected message, the folders of the account
 *        listed and Archive picked.
 */
auto MailboxMoveMenuScenario(ScenarioContext& ctx) -> bool {
  auto [window, mailbox, list] = OpenMailbox(ctx);
  if (list == nullptr ||
      !SelectMessage(ctx, mailbox, list,
                     QString::fromLatin1(kChecklistSubject))) {
    return false;
  }
  QToolButton* more = nullptr;
  const auto more_name =
      QCoreApplication::translate("EMailMailboxView", "More");
  for (auto* button : mailbox->findChildren<QToolButton*>()) {
    if (button->isVisible() && button->menu() != nullptr &&
        button->accessibleName() == more_name) {
      more = button;
    }
  }
  if (more == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"mailbox-more-missing"_s);
    return false;
  }
  // The menu is filled as it shows, so its entries are looked up after.
  // popup() rather than showMenu(): the latter runs a nested event loop.
  auto* menu = more->menu();
  if (!FocusWhenActive(ctx, window, nullptr) ||
      !ctx.WaitUntil(
          [&]() { menu->popup(more->mapToGlobal(QPoint(0, more->height()))); },
          [&]() { return menu->isVisible(); },
          {ScenarioContext::On(menu, &QMenu::aboutToShow)},
          u"mailbox-more-menu"_s)) {
    return false;
  }
  const auto move_text =
      QCoreApplication::translate("EMailMailboxView", "Move To");
  QAction* move = nullptr;
  for (auto* action : menu->actions()) {
    if (action->menu() != nullptr && action->text() == move_text) {
      move = action;
    }
  }
  auto* folders = move != nullptr ? OpenSubmenu(ctx, menu, move) : nullptr;
  if (folders == nullptr) {
    if (move == nullptr) ctx.Fail(kEXIT_USAGE, u"mailbox-move-missing"_s);
    return false;
  }
  QAction* archive = nullptr;
  for (auto* action : folders->actions()) {
    if (action->text().remove(u'&') == u"Archive"_s) archive = action;
  }
  if (archive == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"mailbox-archive-missing"_s);
    return false;
  }
  folders->setActiveAction(archive);

  ctx.SetTarget(window, CaptureMode::kCOMPOSITE);
  ctx.AddPopup(menu);
  ctx.AddPopup(folders);
  ctx.AddHighlight(u"archive"_s, folders, folders->actionGeometry(archive));
  return ctx.WaitSettled(
      window,
      [&]() {
        return menu->isVisible() && folders->isVisible() &&
               menu->activeAction() == move &&
               folders->activeAction() == archive;
      },
      u"mailbox-move-menu-settled"_s);
}

}  // namespace

void RegisterEmailScenarios(QList<Scenario>& scenarios) {
  const QString main_window = u"GpgFrontend::UI::MainWindow"_s;
  const QString waiting = u"GpgFrontend::UI::WaitingDialog"_s;
  const QSize window = kMainWindowSize;

  scenarios.append({u"email-security-menu"_s,
                    window,
                    CaptureMode::kCOMPOSITE,
                    {main_window},
                    false,
                    true,
                    EditorSecurityMenuScenario});
  scenarios.append({u"email-verified"_s,
                    window,
                    CaptureMode::kWINDOW,
                    {main_window, waiting},
                    false,
                    true,
                    VerifiedScenario});
  scenarios.append(
      {u"email-signature-details"_s,
       QSize(),
       CaptureMode::kDIALOG,
       {main_window, waiting, QString::fromLatin1(kDetailsDialogClass)},
       false,
       true,
       SignatureDetailsScenario});
  scenarios.append({u"email-html-notice"_s,
                    window,
                    CaptureMode::kWINDOW,
                    {main_window},
                    false,
                    true,
                    HtmlNoticeScenario});
  scenarios.append({u"email-accounts-page"_s,
                    QSize(900, 660),
                    CaptureMode::kDIALOG,
                    {main_window, u"GpgFrontend::UI::SettingsDialog"_s},
                    false,
                    true,
                    AccountsPageScenario});
  scenarios.append({u"mailbox-overview"_s,
                    window,
                    CaptureMode::kWINDOW,
                    {main_window},
                    false,
                    true,
                    MailboxOverviewScenario});
  scenarios.append({u"mailbox-search"_s,
                    window,
                    CaptureMode::kWINDOW,
                    {main_window},
                    false,
                    true,
                    MailboxSearchScenario});
  scenarios.append({u"mailbox-move-menu"_s,
                    window,
                    CaptureMode::kCOMPOSITE,
                    {main_window},
                    false,
                    true,
                    MailboxMoveMenuScenario});
}

}  // namespace GpgFrontend::Screenshot
