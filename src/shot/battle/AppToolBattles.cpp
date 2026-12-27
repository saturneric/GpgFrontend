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

#include <QAbstractSpinBox>
#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QWizard>

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/SmartCardEngine.h"
#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/battle/prim/Adapt.h"
#include "shot/battle/prim/App.h"
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Ui.h"
#include "test/SoftSmartCard.h"
#include "ui/main_window/MainWindow.h"

/**
 * @file AppToolBattles.cpp
 * @brief The application's own tools from its menus: the wizard, About and
 *        the log, Settings' data and key generation profiles, forgetting
 *        passphrases, and the smart card controller.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::By;
using Prim::Op;
using Prim::Want;

constexpr auto kWizardClass = "GpgFrontend::UI::Wizard";
constexpr auto kAboutClass = "GpgFrontend::UI::AboutDialog";
constexpr auto kLogViewClass = "GpgFrontend::UI::LogViewDialog";
constexpr auto kKeyGenTab = "GpgFrontend::UI::KeyGenerationTab";
const auto kProfileName = u"Battle Profile"_s;

/// The QAction of @p root whose plain label starts with @p label.
auto ActionLabelled(QWidget* root, const QString& label) -> QAction* {
  for (auto* action :
       root != nullptr ? root->findChildren<QAction*>() : QList<QAction*>{}) {
    if (Prim::PlainText(action->text()).startsWith(label)) return action;
  }
  return nullptr;
}

/// Show the tab labelled @p label of the first tab widget below @p root.
auto ShowInnerTab(BattleContext& ctx, QWidget* root, const QString& label)
    -> QWidget* {
  for (auto* tabs : root != nullptr ? root->findChildren<QTabWidget*>()
                                    : QList<QTabWidget*>{}) {
    for (int i = 0; i < tabs->count(); ++i) {
      if (Prim::PlainText(tabs->tabText(i)) == label) {
        tabs->setCurrentIndex(i);
        ctx.Step(u"tab-"_s + label);
        return tabs->widget(i);
      }
    }
  }
  Prim::Expect(ctx, false, u"tab-shown"_s, label);
  return nullptr;
}

/**
 * @brief Help > Open Wizard, through its pages to Finish with "Don't show
 *        this setup wizard again" unticked: the wizard is to show at the
 *        next start, and update checks stay off.
 */
auto WizardFirstRun(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto* window = Prim::Opens(
      ctx,
      [&]() { Prim::Trigger(ctx, b.Action(u"start_wizard"_s), u"wizard"_s); },
      kWizardClass, u"wizard-shown"_s);
  auto* wizard = qobject_cast<QWizard*>(window);
  if (!b.Expect(wizard != nullptr, u"wizard-is-a-wizard"_s)) return false;
  QStringList titles;
  for (int page = 0; page < 3 && b.Ok(); ++page) {
    titles.append(wizard->currentPage()->title());
    if (page < 2) {
      Prim::Click(ctx, wizard->button(QWizard::NextButton), u"wizard-next"_s);
    }
  }
  b.Expect(titles == QStringList{u"Welcome to GpgFrontend"_s,
                                 u"Choose a guide"_s, u"Ready to use"_s},
           u"wizard-pages"_s, titles.join(u" | "_s));
  Prim::Tick(ctx,
             Prim::Find<QAbstractButton>(
                 wizard, By::Text(u"Don't show this setup wizard again"_s)),
             false, u"show-wizard-again"_s);
  Prim::Click(ctx, wizard->button(QWizard::FinishButton), u"wizard-finish"_s);
  Prim::WaitFor(
      ctx, [&]() { return Prim::NoneShown(kWizardClass); }, u"wizard-closed"_s);
  auto settings = GetSettings();
  b.Expect(SettingItems::kShowWizard.Read(settings),
           u"wizard-shows-next-time"_s);
  b.Expect(SettingItems::kProhibitUpdateCheck.Read(settings),
           u"update-checks-stay-off"_s);
  b.Expect(!ctx.RestartRequested().has_value() || *ctx.RestartRequested() == 0,
           u"no-restart-asked"_s);
  return b.Ok();
}

/**
 * @brief Help > About shows each of its tabs, and Help > Show Application
 *        Log counts its entries.
 */
auto AboutAndLogs(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto* about = Prim::Opens(
      ctx, [&]() { Prim::Trigger(ctx, b.Action(u"about"_s), u"about"_s); },
      kAboutClass, u"about-shown"_s);
  auto* tabs = about != nullptr ? about->findChild<QTabWidget*>() : nullptr;
  QStringList shown;
  for (int i = 0; tabs != nullptr && i < tabs->count(); ++i) {
    tabs->setCurrentIndex(i);
    if (tabs->currentWidget()->isVisible()) {
      shown.append(Prim::PlainText(tabs->tabText(i)));
    }
  }
  for (const auto& tab :
       {u"About"_s, u"Build Information"_s, u"Translators"_s, u"Status"_s}) {
    b.Expect(shown.contains(tab), u"about-tab-"_s + tab, shown.join(u", "_s));
  }
  Prim::Close(ctx, about, u"about-closed"_s);

  auto* log = Prim::Opens(
      ctx,
      [&]() {
        Prim::Trigger(ctx, b.Action(u"show_log_view"_s), u"show-log"_s);
      },
      kLogViewClass, u"log-shown"_s);
  Prim::WaitFor(
      ctx,
      [&]() {
        // Battle runs keep no log in memory, so only the count is there.
        return Prim::LabelsText(log).contains(
            QRegularExpression(u"\\b(\\d+|No) entries"_s));
      },
      u"log-counts-entries"_s, [&]() { return Prim::LabelsText(log); });
  Prim::Close(ctx, log, u"log-closed"_s);
  return b.Ok();
}

/**
 * @brief Settings > General > Clear All Data Objects, past its question:
 *        nothing is left.
 */
auto ClearDataObjects(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto settings = b.OpenSettings("GpgFrontend::UI::GeneralTab");
  auto* clear = Prim::Await<QPushButton>(
      ctx, settings.Page(), By::Name(u"clearAllDataObjectsButton"_s),
      u"clear-offered"_s);
  Prim::OnMessageBox(ctx, u"clear-asked"_s, u"clear all data objects"_s,
                     QMessageBox::Yes);
  Prim::Click(ctx, clear, u"clear-data-objects"_s);
  Prim::WaitFor(
      ctx,
      [&]() {
        return clear->text().contains(
            QRegularExpression(u"Total Size: 0(\\.0+)? bytes"_s));
      },
      u"data-objects-cleared"_s, [&]() { return clear->text(); });
  settings.Ok();
  return b.Ok();
}

/// The name field of a key generation profile form: no placeholder, and
/// not the inside of a spin box or combo box.
auto ProfileNameField(QWidget* form) -> QLineEdit* {
  for (auto* edit : form->findChildren<QLineEdit*>()) {
    auto* parent = edit->parentWidget();
    if (edit->placeholderText().isEmpty() &&
        qobject_cast<QAbstractSpinBox*>(parent) == nullptr &&
        qobject_cast<QComboBox*>(parent) == nullptr) {
      return edit;
    }
  }
  return nullptr;
}

/// Settings > Key Generation > Profiles, open: its table.
auto ProfilesTable(BattleContext& ctx, Prim::SettingsDialog& settings)
    -> QTableWidget* {
  auto* profiles = ShowInnerTab(ctx, settings.Page(), u"Profiles"_s);
  return profiles != nullptr ? profiles->findChild<QTableWidget*>() : nullptr;
}

/**
 * @brief A new key generation profile, kept after OK; deleting it, kept
 *        after OK too.
 */
auto KeyGenProfile(BattleContext& ctx) -> bool {
  Battle b(ctx);
  {
    auto settings = b.OpenSettings(kKeyGenTab);
    auto* table = ProfilesTable(ctx, settings);
    Prim::OnForm(ctx, u"new-profile-form"_s,
                 u"GpgFrontend::UI::KeyGenProfileEditDialog"_s,
                 [&ctx](QWidget* form) {
                   Prim::Type(ctx, ProfileNameField(form), kProfileName,
                              u"profile-name"_s);
                 });
    Prim::Trigger(ctx, ActionLabelled(settings.Page(), u"New"_s),
                  u"new-profile"_s);
    Prim::WaitFor(
        ctx, [&]() { return Prim::RowHolding(table, kProfileName) >= 0; },
        u"profile-listed"_s, [&]() { return Prim::ViewText(table); });
    settings.Ok();
  }
  {
    auto settings = b.OpenSettings(kKeyGenTab);
    auto* table = ProfilesTable(ctx, settings);
    const auto row = Prim::RowHolding(table, kProfileName);
    if (!b.Expect(row >= 0, u"profile-kept"_s, Prim::ViewText(table))) {
      return false;
    }
    table->selectRow(row);
    Prim::OnMessageBox(ctx, u"delete-asked"_s, u"Delete the profile"_s,
                       QMessageBox::Yes);
    Prim::Trigger(ctx, ActionLabelled(settings.Page(), u"Delete"_s),
                  u"delete-profile"_s);
    Prim::WaitFor(
        ctx, [&]() { return Prim::RowHolding(table, kProfileName) < 0; },
        u"profile-gone"_s);
    settings.Ok();
  }
  auto settings = b.OpenSettings(kKeyGenTab);
  auto* table = ProfilesTable(ctx, settings);
  b.Expect(Prim::RowHolding(table, kProfileName) < 0,
           u"profile-deletion-kept"_s, Prim::ViewText(table));
  settings.Cancel();
  return b.Ok();
}

/// How many passphrase prompts GnuPG's agent has shown in this run.
auto PinentryAsked() -> int { return ReadPinentryLog().asked; }

/**
 * @brief Keys > Forget Cached Passphrases: signing with a protected key
 *        asks for its passphrase again.
 */
auto ForgetCached(BattleContext& ctx) -> bool {
  const auto peggy = Prim::Peggy();
  Battle b(ctx, u"Signed twice.\n"_s);
  b.ImportAndTick(peggy);
  b.Answer(u"first-passphrase"_s, {peggy.passphrase});
  b.Do(Op::kSIGN);

  Prim::Trigger(ctx, b.Action(u"forget_cached_passphrases"_s),
                u"forget-passphrases"_s);
  const auto message = b.Window()->statusBar()->currentMessage();
  b.Expect(message == u"Cached passphrases forgotten."_s,
           u"passphrases-forgotten"_s, message);

  const auto asked = PinentryAsked();
  b.SetText(u"Signed twice.\n"_s);
  // rPGP's own prompt is an expected window: the run fails unless it comes.
  b.Answer(u"asked-again"_s, {peggy.passphrase});
  b.Do(Op::kSIGN);
  if (b.Traits().prompts_through_pinentry) {
    b.Expect(PinentryAsked() > asked, u"agent-asked-again"_s,
             u"%1 then %2"_s.arg(asked).arg(PinentryAsked()));
  }
  return b.Ok();
}

/**
 * @brief Advanced > Open Smart Card Controller with no card: it says none
 *        was found.
 */
auto SmartCardEmpty(BattleContext& ctx) -> bool {
  Battle b(ctx);
  Prim::OnWindow(
      ctx, u"smart-card-controller"_s,
      u"GpgFrontend::UI::SmartCardControllerDialog"_s, [&ctx](QWidget* dialog) {
        auto* title = dialog->findChild<QLabel*>(u"noCardTitleLabel"_s);
        auto* stack =
            dialog->findChild<QStackedWidget*>(u"detailStackedWidget"_s);
        Prim::WaitFor(
            ctx,
            [&]() {
              return title != nullptr && stack != nullptr &&
                     stack->currentWidget()->objectName() == u"noCardPage"_s &&
                     title->text() == u"No OpenPGP Smart Card Found"_s;
            },
            u"no-card-said"_s,
            [&]() {
              return stack != nullptr ? stack->currentWidget()->objectName()
                                      : QString();
            });
        qobject_cast<QDialog*>(dialog)->reject();
      });
  Prim::Trigger(ctx, b.Action(u"smart_card_controller_open"_s),
                u"smart-card-controller"_s);
  return b.Ok();
}

/**
 * @brief Smart cards handed to the rPGP engine from the controller's menu,
 *        and back: each time the other engine's window opens, and finds no
 *        card.
 */
auto SmartCardSwitchEngine(BattleContext& ctx) -> bool {
  Battle b(ctx);
  const auto choose = [&ctx](QWidget* window, const QString& action) {
    auto* entry = window->findChild<QAction*>(action);
    if (Prim::Expect(ctx, entry != nullptr, action)) entry->trigger();
  };
  Prim::OnWindow(ctx, u"smart-card-controller"_s,
                 u"GpgFrontend::UI::SmartCardControllerDialog"_s,
                 [&](QWidget* window) { choose(window, u"useRpgpAction"_s); });
  QSharedPointer<bool> given_back;
  const auto handed_over = Prim::OnWindow(
      ctx, u"smart-card-keys"_s, u"GpgFrontend::UI::SmartCardKeysDialog"_s,
      [&](QWidget* window) {
        auto* title = window->findChild<QLabel*>(u"noCardTitleLabel"_s);
        const auto said = [title]() {
          return title != nullptr ? title->text() : QString();
        };
        Prim::WaitFor(
            ctx, [&]() { return said() == u"No Smart Card Found"_s; },
            u"no-card-said"_s, said);
        given_back = Prim::OnWindow(
            ctx, u"smart-card-controller-again"_s,
            u"GpgFrontend::UI::SmartCardControllerDialog"_s,
            [](QWidget* again) { qobject_cast<QDialog*>(again)->reject(); });
        choose(window, u"useGnuPGAction"_s);
      });
  Prim::Trigger(ctx, b.Action(u"smart_card_controller_open"_s),
                u"smart-card-controller"_s);
  Prim::WaitFor(
      ctx,
      [&]() { return *handed_over && given_back != nullptr && *given_back; },
      u"cards-given-back"_s);
  return b.Ok();
}

constexpr auto kCardWindow = "GpgFrontend::UI::SmartCardKeysDialog";
constexpr auto kCardPrompt = "GpgFrontend::UI::SmartCardPromptDialog";
const auto kCardText = u"Signed with a smart card.\n"_s;

/// A reader with a card that signs and decrypts, for the rPGP engine.
class CardInReader {
 public:
  CardInReader() {
    card_->HoldSecrets();
    SetSmartCardEngine(OpenPGPEngine::kRPGP);
    RegisterCardTransport(std::make_unique<Test::SoftTransport>(card_));
  }
  ~CardInReader() { RegisterCardTransport(nullptr); }
  CardInReader(const CardInReader&) = delete;
  auto operator=(const CardInReader&) -> CardInReader& = delete;
  CardInReader(CardInReader&&) = delete;
  auto operator=(CardInReader&&) -> CardInReader& = delete;

  auto operator->() const -> Test::SoftCard* { return card_.get(); }

 private:
  std::shared_ptr<Test::SoftCard> card_ = std::make_shared<Test::SoftCard>();
};

/// The Smart Cards window with the card in it, handed to @p use, then closed.
void InCardWindow(Battle& b, const QString& label,
                  const std::function<void(QWidget*)>& use) {
  auto& ctx = b.Ctx();
  const auto came = Prim::OnWindow(
      ctx, label, QString::fromLatin1(kCardWindow), [&](QWidget* window) {
        const auto* pages =
            window->findChild<QStackedWidget*>(u"detailStackedWidget"_s);
        Prim::WaitFor(
            ctx,
            [&]() {
              return pages->currentWidget()->objectName() == u"cardPage"_s;
            },
            label + u"-read"_s);
        use(window);
        qobject_cast<QDialog*>(window)->reject();
      });
  Prim::Trigger(ctx, b.Action(u"smart_card_controller_open"_s), label);
  Prim::WaitFor(ctx, [&]() { return *came; }, label + u"-closed"_s);
}

/// Import the card's public key and link the card, as a person does it.
auto LinkCardKey(Battle& b) -> bool {
  const auto email = QString::fromLatin1(Test::SoftCard::kEmail);
  b.Import(QByteArray(Test::SoftCard::kPublicKey), email);
  b.Expect(b.TypeOf(email) == u"pub"_s, u"public-before"_s, b.TypeOf(email));
  InCardWindow(b, u"link-card"_s, [&b](QWidget* window) {
    auto* unlink = window->findChild<QAction*>(u"unlinkAction"_s);
    b.Expect(!unlink->isEnabled(), u"not-linked-yet"_s);
    Prim::Click(b.Ctx(), window, By::Name(u"linkButton"_s), u"link"_s);
    Prim::WaitFor(b.Ctx(), [&]() { return unlink->isEnabled(); }, u"linked"_s);
  });
  Prim::WaitFor(
      b.Ctx(), [&]() { return b.TypeOf(email) != u"pub"_s; }, u"secret-after"_s,
      [&]() { return b.TypeOf(email); });
  return b.Tick({email});
}

/**
 * @brief A card is linked, signs and decrypts with one PIN, and is unlinked:
 *        then its key is a public one again.
 */
auto SmartCardLinkAndUse(BattleContext& ctx) -> bool {
  const CardInReader card;
  Battle b(ctx, kCardText);
  LinkCardKey(b);
  b.Answer(u"card-pin"_s, {QString::fromLatin1(Test::SoftCard::kPin)});
  b.Do(Op::kSIGN);
  b.Do(Op::kVERIFY);
  b.SetText(kCardText);
  b.Do(Op::kENCRYPT);
  b.Do(Op::kDECRYPT);
  b.Expect(
      card->resets == card->connections, u"card-let-go"_s,
      u"%1 of %2"_s.arg(card->resets.load()).arg(card->connections.load()));

  const auto email = QString::fromLatin1(Test::SoftCard::kEmail);
  InCardWindow(b, u"unlink-card"_s, [&b](QWidget* window) {
    window->findChild<QAction*>(u"unlinkAction"_s)->trigger();
    auto* link = window->findChild<QPushButton*>(u"linkButton"_s);
    Prim::WaitFor(b.Ctx(), [&]() { return link->isEnabled(); }, u"unlinked"_s);
  });
  Prim::WaitFor(
      ctx, [&]() { return b.TypeOf(email) == u"pub"_s; }, u"public-again"_s,
      [&]() { return b.TypeOf(email); });
  return b.Ok();
}

/// A wrong PIN costs one try and is not kept; the right one then works.
auto SmartCardWrongPin(BattleContext& ctx) -> bool {
  const CardInReader card;
  Battle b(ctx, kCardText);
  LinkCardKey(b);
  b.Answer(u"wrong-pin"_s, {u"654321"_s});
  b.Do(Op::kSIGN, Want::kNOT_OK);
  b.Expect(card->tries == 2, u"one-try-used"_s,
           QString::number(card->tries.load()));
  b.Answer(u"right-pin"_s, {QString::fromLatin1(Test::SoftCard::kPin)});
  b.Do(Op::kSIGN);
  b.Expect(card->pins_shown == 2, u"shown-twice"_s,
           QString::number(card->pins_shown.load()));
  return b.Ok();
}

/**
 * @brief The card is not in the reader: the operation asks for it and goes on
 *        once it is there. Refused, it ends, and a job of three files does so
 *        after one prompt.
 */
auto SmartCardAskedFor(BattleContext& ctx) -> bool {
  const CardInReader card;
  Battle b(ctx, kCardText);
  LinkCardKey(b);

  card->present = false;
  b.Answer(u"card-pin"_s, {QString::fromLatin1(Test::SoftCard::kPin)});
  Prim::OnWindow(ctx, u"insert-card"_s, QString::fromLatin1(kCardPrompt),
                 [&card](QWidget*) { card->present = true; });
  b.Do(Op::kSIGN);
  b.Expect(Prim::NoneShown(kCardPrompt), u"prompt-gone"_s);

  card->present = false;
  int refused = 0;
  const auto refuse = [&](const QString& label) {
    Prim::OnWindow(ctx, label, QString::fromLatin1(kCardPrompt),
                   [&refused](QWidget* prompt) {
                     ++refused;
                     qobject_cast<QDialog*>(prompt)->reject();
                   });
  };
  refuse(u"refuse-card"_s);
  b.SetText(kCardText);
  b.Do(Op::kSIGN, Want::kNOT_OK);

  QStringList plain;
  QStringList signatures;
  for (const auto& name : {u"one.txt"_s, u"two.txt"_s, u"three.txt"_s}) {
    plain.append(b.WriteFile(name, name.toUtf8()));
    signatures.append(plain.last() + u".asc"_s);
  }
  refuse(u"refuse-card-for-files"_s);
  b.DoFiles(Op::kSIGN, plain, signatures, true, Want::kNOT_OK);
  b.Expect(refused == 2, u"asked-once-per-job"_s, QString::number(refused));
  return b.Ok();
}

}  // namespace

void RegisterAppToolBattles(QList<BattleScenario>& scenarios) {
  const auto windows = BattleBaseWindows();
  auto with = [&windows](const char* name) {
    auto list = windows;
    list.append(QString::fromLatin1(name));
    return list;
  };
  // The application's tools are the same whichever engine the database runs
  // on; those that differ run on both.
  scenarios.append({u"wizard-first-run"_s,
                    {u"smoke"_s},
                    {BattleEngine::kRPGP},
                    with(kWizardClass),
                    WizardFirstRun});
  auto about_windows = with(kAboutClass);
  about_windows.append(QString::fromLatin1(kLogViewClass));
  scenarios.append({u"about-and-logs"_s,
                    {u"smoke"_s},
                    {BattleEngine::kRPGP},
                    about_windows,
                    AboutAndLogs});
  scenarios.append({u"settings-clear-data-objects"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    with(Prim::kSettingsDialogClass),
                    ClearDataObjects});
  scenarios.append({u"settings-keygen-profile"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    with(Prim::kSettingsDialogClass),
                    KeyGenProfile});
  scenarios.append({u"passphrase-forget-cached"_s,
                    {u"full"_s, u"needs:pinentry"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    ForgetCached});
  scenarios.append({u"smartcard-controller-empty"_s,
                    {u"full"_s},
                    {BattleEngine::kGNUPG},
                    windows,
                    SmartCardEmpty});
  scenarios.append({u"smartcard-switch-engine"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    SmartCardSwitchEngine});
  scenarios.append({u"smartcard-link-and-use"_s,
                    {u"smoke"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    SmartCardLinkAndUse});
  scenarios.append({u"smartcard-wrong-pin"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    SmartCardWrongPin});
  scenarios.append({u"smartcard-asked-for"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    SmartCardAskedFor});
}

}  // namespace GpgFrontend::Screenshot
