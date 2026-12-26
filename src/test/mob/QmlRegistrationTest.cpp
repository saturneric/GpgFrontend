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

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QSignalSpy>

#include "MobileTest.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/profile/ProfileSession.h"
#include "core/utils/GpgUtils.h"
#include "crypto/OperationQueue.h"
#include "crypto/PassphraseBroker.h"
#include "files/FileWorkspace.h"
#include "lifecycle/AppLifecycle.h"
#include "model/KeyCategoriesController.h"
#include "model/KeyDatabasesController.h"
#include "model/KeyListController.h"
#include "shell/KeyGenSettingsStore.h"
#include "shell/rules/KeyGenProfile.h"
#include "startup/InteractionBridge.h"
#include "startup/StartupController.h"

namespace GpgFrontend::Test::Mobile {

namespace {

/// @p name under @p root, by the item tree too: a Repeater's items are not
/// its QObject children.
auto FindItem(QObject* root, const QString& name) -> QObject* {
  if (auto* found = root->findChild<QObject*>(name)) return found;
  auto* item = qobject_cast<QQuickItem*>(root);
  if (item == nullptr) return nullptr;
  for (auto* child : item->childItems()) {
    if (child->objectName() == name) return child;
    if (auto* found = FindItem(child, name)) return found;
  }
  return nullptr;
}

}  // namespace

// The runner imports the same plugin the application does
// (Q_IMPORT_QML_PLUGIN); each type it registers has to be usable from QML.
TEST(QmlRegistrationTest, EveryTypeOfTheModuleResolves) {
  RunOnMainThread([]() {
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
      import QtQml
      import GpgFrontend.Mobile
      QtObject {
        property var filter: KeyFilterModel { onlySecret: true }
        property var crypto: TextCryptoController {}
        property var importer: KeyImportController {}
        property var packages: KeyPackageImportController {}
        property var actions: OutputActions {}
        property var keyActions: KeyActionsController {}
        property var profiles: KeyGenProfilesController {}
        property var categories: KeyCategoriesController {}
        property var notes: KeyNotesController {}
        property var otherApps: OtherAppsController {}
        property var keyDatabases: KeyDatabasesController
        property var phoneProfiles: ProfilesController {}
        property var files: FileWorkspace
        property var selection: WorkSelection
        property string kind: ContentKind.textKind("x")
        property string word: Wording.operationLabel("encrypt")
        property var settings: SettingsModel {}
        property var asked: PassphraseBroker.current
        property var startup: StartupController.state
        property var keys: KeyListController.keys
        property var current: InteractionBridge.current
        property bool suspended: AppLifecycle.suspended
        property int ready: StartupController.State.kREADY
        property var startupObject: StartupController
        property var bridgeObject: InteractionBridge
        property var lifecycleObject: AppLifecycle
        property var keysObject: KeyListController
        property var passphrasesObject: PassphraseBroker
        property var operationsObject: OperationQueue
        property var log: OperationQueue.log
      }
    )",
                      QUrl());
    std::unique_ptr<QObject> object(component.create());
    ASSERT_NE(object, nullptr) << component.errorString().toStdString();
    EXPECT_NE(object->property("filter").value<QObject*>(), nullptr);
    EXPECT_NE(object->property("keys").value<QObject*>(), nullptr);
    for (const auto* name : {"crypto", "importer", "actions", "keyActions",
                             "profiles", "categories", "otherApps",
                             "keyDatabases", "phoneProfiles", "files",
                             "settings", "log"}) {
      EXPECT_NE(object->property(name).value<QObject*>(), nullptr) << name;
    }
    EXPECT_EQ(object->property("suspended").toBool(), false);

    // The very objects the application made, not instances QML made itself:
    // a singleton with a default constructor is constructed by QML instead.
    using namespace GpgFrontend::Mobile;
    EXPECT_EQ(object->property("startupObject").value<QObject*>(),
              StartupController::create(nullptr, nullptr));
    EXPECT_EQ(object->property("bridgeObject").value<QObject*>(),
              InteractionBridge::create(nullptr, nullptr));
    EXPECT_EQ(object->property("lifecycleObject").value<QObject*>(),
              AppLifecycle::create(nullptr, nullptr));
    EXPECT_EQ(object->property("keysObject").value<QObject*>(),
              KeyListController::create(nullptr, nullptr));
    EXPECT_EQ(KeyListController::Instance(),
              KeyListController::create(nullptr, nullptr));
    EXPECT_EQ(object->property("passphrasesObject").value<QObject*>(),
              PassphraseBroker::create(nullptr, nullptr));
    EXPECT_EQ(object->property("files").value<QObject*>(),
              FileWorkspace::create(nullptr, nullptr));
    EXPECT_EQ(object->property("operationsObject").value<QObject*>(),
              OperationQueue::create(nullptr, nullptr));
    EXPECT_EQ(object->property("keyDatabases").value<QObject*>(),
              KeyDatabasesController::create(nullptr, nullptr));
  });
}

// Every page of the application loads.
TEST(QmlRegistrationTest, EveryPageLoads) {
  RunOnMainThread([]() {
    QQmlEngine engine;
    const QStringList pages = {"SplashPage",
                               "ErrorPage",
                               "MainPage",
                               "KeysPage",
                               "KeyDetailPage",
                               "TextPage",
                               "PinSheet",
                               "ConfirmSheet",
                               "PassphraseSheet",
                               "KeyToolbox",
                               "StatusSheet",
                               "SheetHost",
                               "ImportSheet",
                               "FilesPage",
                               "SettingsPage",
                               "OtherAppsPage",
                               "GenerateSheet",
                               "AboutPage",
                               "FileDetailsSheet",
                               "DetachedVerifySheet",
                               "StatusLine",
                               "KeyFacts",
                               "SubkeySheet",
                               "AddSubkeySheet",
                               "RevokeSubkeySheet",
                               "ValiditySheet",
                               "KeyAlgoChooser",
                               "UidSheet",
                               "AddUidSheet",
                               "CategorySheet",
                               "KeyDatabaseSheet",
                               "ProfileSheet",
                               "OperationMenu",
                               "CategoryListSheet",
                               "SelectedKeysSheet",
                               "GeneratedKeySheet",
                               "ResultCard",
                               "KeyCategoriesSheet",
                               "KeyPickerSheet",
                               "CategoryKeysPage",
                               "KeyGroupPage",
                               "MemberListPage",
                               "KeyNewCategory",
                               "KeyGroupSheet",
                               "FactsPage",
                               "TranslatorsPage",
                               "ProfilesPage",
                               "KeyCategoriesPage",
                               "KeyGenProfilesPage",
                               "KeyGenProfileEditPage"};
    for (const auto& name : pages) {
      QQmlComponent component(&engine, "GpgFrontend.Mobile", name);
      std::unique_ptr<QObject> object(component.create());
      EXPECT_NE(object, nullptr) << name.toStdString() << ": "
                                 << component.errorString().toStdString();
    }
  });
}

// Expert Mode and the profile editor, on the engine's real algorithms.
TEST(QmlRegistrationTest, ExpertChoicesComeFromTheEngine) {
  const auto before = LoadKeyGenSettings();
  RunOnMainThread([]() {
    QQmlEngine engine;
    const auto find = [](QObject* root, const char* name) {
      return root->findChild<QObject*>(QString::fromLatin1(name));
    };

    // Expert Mode starts from the chosen profile, its subkey included.
    QQmlComponent sheet_type(&engine, "GpgFrontend.Mobile", "GenerateSheet");
    std::unique_ptr<QObject> sheet(sheet_type.create());
    ASSERT_NE(sheet, nullptr) << sheet_type.errorString().toStdString();
    auto* expert = find(sheet.get(), "generateExpert");
    ASSERT_NE(expert, nullptr);
    QMetaObject::invokeMethod(expert, "toggle");
    QMetaObject::invokeMethod(expert, "toggled");
    auto* primary = find(sheet.get(), "primaryChooser");
    ASSERT_NE(primary, nullptr);
    EXPECT_FALSE(primary->property("algos").toList().isEmpty());
    EXPECT_TRUE(primary->property("complete").toBool());
    // The recommended profile, NIST P-384, which needs no curve warning.
    auto* curve_warning = find(sheet.get(), "generateCurveWarning");
    ASSERT_NE(curve_warning, nullptr);
    EXPECT_TRUE(curve_warning->property("text").toString().isEmpty());
    EXPECT_EQ(primary->property("algo").toMap().value("id").toString(),
              "nistp384");
    auto* subkey = find(sheet.get(), "subkeyChooser");
    EXPECT_EQ(subkey->property("algo").toMap().value("id").toString(),
              "nistp384");
    // A subkey for nothing is not made: every usage taken away, it is not
    // complete, and says why.
    EXPECT_TRUE(subkey->property("complete").toBool());
    const auto usage = subkey->property("usage");
    subkey->setProperty("usage", QVariantMap{{"encrypt", false},
                                             {"sign", false},
                                             {"authenticate", false}});
    EXPECT_FALSE(subkey->property("complete").toBool());
    EXPECT_TRUE(subkey->property("usageMissing").toBool());
    subkey->setProperty("usage", usage);
    EXPECT_TRUE(subkey->property("complete").toBool());

    // Another profile, chosen in Expert Mode, fills the choices in again.
    auto* profile = find(sheet.get(), "generateProfile");
    ASSERT_NE(profile, nullptr);
    const auto offered = profile->property("model").toList();
    int rsa = -1;
    for (int i = 0; i < offered.size(); ++i) {
      if (offered.at(i).toMap().value("name").toString().startsWith(
              "RSA-3072")) {
        rsa = i;
      }
    }
    ASSERT_GE(rsa, 0);
    profile->setProperty("currentIndex", rsa);
    QMetaObject::invokeMethod(profile, "activated", Q_ARG(int, rsa));
    EXPECT_EQ(primary->property("algo").toMap().value("id").toString(),
              "rsa3072");

    // A new profile, saved from the editor as the desktop's would be.
    QQmlComponent editor_type(&engine, "GpgFrontend.Mobile",
                              "KeyGenProfileEditPage");
    std::unique_ptr<QObject> editor(
        editor_type.createWithInitialProperties({{"index", -1}}));
    ASSERT_NE(editor, nullptr) << editor_type.errorString().toStdString();
    // Nothing chosen yet: the list starts above the 256-bit curves. One of
    // them, chosen, is warned about.
    auto* start = find(editor.get(), "profilePrimary");
    ASSERT_NE(start, nullptr);
    EXPECT_TRUE(start->property("complete").toBool());
    EXPECT_TRUE(start->property("warning").toString().isEmpty())
        << start->property("algo").toMap().value("id").toString().toStdString();
    const auto started = start->property("algo");
    start->setProperty("algo",
                       QVariantMap{{"id", "ed25519"}, {"type", "EdDSA"}});
    EXPECT_FALSE(start->property("warning").toString().isEmpty());
    start->setProperty("algo", started);
    find(editor.get(), "profileName")->setProperty("text", "QML Test Profile");
    QSignalSpy saved(editor.get(), SIGNAL(saved()));
    QMetaObject::invokeMethod(editor.get(), "save");
    EXPECT_EQ(saved.count(), 1);
    bool listed = false;
    for (const auto& p : LoadStoredKeyGenProfiles().profiles) {
      listed |= p.name == "QML Test Profile" && p.has_s_key;
    }
    EXPECT_TRUE(listed);
  });
  StoreKeyGenSettings(before);
}

// Settings names the language in use, the system's until one is chosen.
TEST(QmlRegistrationTest, SettingsNamesTheLanguage) {
  RunOnMainThread([]() {
    QQmlEngine engine;
    QQmlComponent page_type(&engine, "GpgFrontend.Mobile", "SettingsPage");
    std::unique_ptr<QObject> page(page_type.create());
    ASSERT_NE(page, nullptr) << page_type.errorString().toStdString();
    auto* row = FindItem(page.get(), "language");
    ASSERT_NE(row, nullptr);
    EXPECT_EQ(row->property("valueText").toString(),
              page->property("languageName").toString());
    EXPECT_FALSE(row->property("valueText").toString().isEmpty());
  });
}

// An on-off setting is one control for TalkBack: the row is checkable and
// checked as the setting is, rather than a plain button with a nameless
// switch read after it.
TEST(QmlRegistrationTest, AnOnOffSettingIsOneCheckableRow) {
  RunOnMainThread([]() {
    QQmlEngine engine;
    QQmlComponent page_type(&engine, "GpgFrontend.Mobile", "SettingsPage");
    std::unique_ptr<QObject> page(page_type.create());
    ASSERT_NE(page, nullptr) << page_type.errorString().toStdString();
    int switches = 0;
    for (int i = 0;; ++i) {
      auto* row = FindItem(page.get(), QStringLiteral("setting_%1").arg(i));
      if (row == nullptr) break;
      const bool on_off = row->property("type").toString() == "bool";
      EXPECT_EQ(row->property("checkable").toBool(), on_off)
          << row->property("text").toString().toStdString();
      if (!on_off) continue;
      ++switches;
      EXPECT_EQ(row->property("checked").toBool(),
                row->property("value").toBool())
          << row->property("text").toString().toStdString();
    }
    EXPECT_GT(switches, 0);
  });
}

// Settings names the key database in use, and its sheet offers the others
// and a new one by name.
TEST(QmlRegistrationTest, KeyDatabaseSheetOffersTheDatabases) {
  const auto current =
      LookupChannelHandle(UsableDefaultChannelHandle()).database_id;
  RunOnMainThread([&current]() {
    QQmlEngine engine;
    const auto find = FindItem;

    QQmlComponent page_type(&engine, "GpgFrontend.Mobile", "SettingsPage");
    std::unique_ptr<QObject> page(page_type.create());
    ASSERT_NE(page, nullptr) << page_type.errorString().toStdString();
    auto* row = find(page.get(), "keyDatabase");
    ASSERT_NE(row, nullptr);
    QString name;
    for (const auto& info : GetGpgKeyDatabaseInfos()) {
      if (info.id == current) name = KeyDatabaseDisplayName(info.id, info.name);
    }
    ASSERT_FALSE(name.isEmpty());
    EXPECT_EQ(row->property("valueText").toString(), name);

    // And on the Keys tab, where it is switched most.
    QQmlComponent keys_type(&engine, "GpgFrontend.Mobile", "KeysPage");
    std::unique_ptr<QObject> keys(keys_type.create());
    ASSERT_NE(keys, nullptr) << keys_type.errorString().toStdString();
    auto* header = keys->property("header").value<QObject*>();
    ASSERT_NE(header, nullptr);
    auto* button = find(header, "keyDatabaseButton");
    ASSERT_NE(button, nullptr);
    EXPECT_EQ(button->property("text").toString(), name);

    // A pop-up, so not among the page's children: made on its own here.
    QQmlComponent sheet_type(&engine);
    sheet_type.setData(R"(
      import QtQuick
      import GpgFrontend.Mobile
      KeyDatabaseSheet {
        databases: KeyDatabasesController
        switcher: KeyDatabaseSwitchSheet { databases: KeyDatabasesController }
      }
    )",
                       QUrl());
    std::unique_ptr<QObject> sheet(sheet_type.create());
    ASSERT_NE(sheet, nullptr) << sheet_type.errorString().toStdString();
    QMetaObject::invokeMethod(sheet.get(), "begin");
    // Its items are in its body, not among its own children.
    auto* body = sheet->property("body").value<QObject*>();
    ASSERT_NE(body, nullptr);
    auto* choice = find(body, "keyDatabase_" + name);
    ASSERT_NE(choice, nullptr);
    EXPECT_TRUE(choice->property("checked").toBool());

    // Naming one starts from a free name, and a bad one is refused there.
    QMetaObject::invokeMethod(sheet.get(), "beginNew");
    EXPECT_TRUE(sheet->property("naming").toBool());
    auto* field = find(body, "keyDatabaseName");
    ASSERT_NE(field, nullptr);
    EXPECT_TRUE(field->property("text").toString().startsWith("Key DB "));
    field->setProperty("text", name);
    QMetaObject::invokeMethod(sheet.get(), "create");
    EXPECT_FALSE(find(body, "keyDatabaseProblem")
                     ->property("text")
                     .toString()
                     .isEmpty());
    EXPECT_FALSE(sheet->property("busy").toBool());
    // A refused name starts no switch: the choice stays, nothing runs.
    auto* switcher = sheet->property("switcher").value<QObject*>();
    ASSERT_NE(switcher, nullptr);
    EXPECT_FALSE(switcher->property("switching").toBool());
    EXPECT_TRUE(sheet->property("naming").toBool());
  });
  EXPECT_EQ(LookupChannelHandle(UsableDefaultChannelHandle()).database_id,
            current);
}

// The profiles page marks the open profile, and its sheet checks what is
// typed before anything is asked of the core.
TEST(QmlRegistrationTest, ProfilesPageChecksWhatIsTyped) {
  const auto open_id = ProfileSession::Instance().Profile().Id();
  RunOnMainThread([&open_id]() {
    QQmlEngine engine;
    QQmlComponent page_type(&engine, "GpgFrontend.Mobile", "ProfilesPage");
    std::unique_ptr<QObject> page(page_type.create());
    ASSERT_NE(page, nullptr) << page_type.errorString().toStdString();
    auto* row = FindItem(page.get(), "profile_" + open_id);
    ASSERT_NE(row, nullptr);
    EXPECT_TRUE(row->property("selected").toBool());

    auto* sheet = page->property("sheet").value<QObject*>();
    ASSERT_NE(sheet, nullptr);
    auto* body = sheet->property("body").value<QObject*>();
    ASSERT_NE(body, nullptr);
    QSignalSpy accepted(sheet, SIGNAL(accepted(QString)));
    const auto problem = [&]() {
      return FindItem(body, "profileProblem")->property("text").toString();
    };

    // An export's passphrase: long enough, and the same twice.
    QMetaObject::invokeMethod(sheet, "begin", Q_ARG(QVariant, "export"),
                              Q_ARG(QVariant, QVariant()));
    FindItem(body, "profileSecret")->setProperty("text", "short");
    FindItem(body, "profileConfirm")->setProperty("text", "short");
    QMetaObject::invokeMethod(sheet, "submit");
    EXPECT_FALSE(problem().isEmpty());
    FindItem(body, "profileSecret")->setProperty("text", "long enough one");
    FindItem(body, "profileConfirm")->setProperty("text", "long enough two");
    QMetaObject::invokeMethod(sheet, "submit");
    EXPECT_FALSE(problem().isEmpty());
    EXPECT_EQ(accepted.count(), 0);
    FindItem(body, "profileConfirm")->setProperty("text", "long enough one");
    QMetaObject::invokeMethod(sheet, "submit");
    ASSERT_EQ(accepted.count(), 1);
    EXPECT_EQ(accepted.front().front().toString(), "long enough one");
    // Not kept in the sheet once taken.
    EXPECT_TRUE(
        FindItem(body, "profileSecret")->property("text").toString().isEmpty());

    // A new profile's name may not be one there is.
    QMetaObject::invokeMethod(sheet, "begin", Q_ARG(QVariant, "create"),
                              Q_ARG(QVariant, QVariant()));
    FindItem(body, "profileName")
        ->setProperty("text", row->property("text").toString());
    QMetaObject::invokeMethod(sheet, "submit");
    EXPECT_FALSE(problem().isEmpty());
    EXPECT_EQ(accepted.count(), 1);

    // An import's name: offered, held to the same rule, taken as typed.
    QMetaObject::invokeMethod(sheet, "askName", Q_ARG(QVariant, "Imported (2)"),
                              Q_ARG(QVariant, QString()));
    EXPECT_EQ(FindItem(body, "profileName")->property("text").toString(),
              "Imported (2)");
    EXPECT_TRUE(sheet->property("naming").toBool());
    FindItem(body, "profileName")
        ->setProperty("text", row->property("text").toString());
    QMetaObject::invokeMethod(sheet, "submit");
    EXPECT_FALSE(problem().isEmpty());
    EXPECT_EQ(accepted.count(), 1);
    FindItem(body, "profileName")->setProperty("text", "Imported (2)");
    QMetaObject::invokeMethod(sheet, "submit");
    ASSERT_EQ(accepted.count(), 2);
    EXPECT_EQ(accepted.back().front().toString(), "Imported (2)");
  });
}

// A key group's page and a category's page share their frame: each still
// names its own menu, list and add button, and only the group's picker is
// limited to keys one can encrypt to.
TEST(QmlRegistrationTest, MemberPagesKeepTheirOwnParts) {
  RunOnMainThread([]() {
    QQmlEngine engine;
    const auto load = [&engine](const char* name) {
      QQmlComponent type(&engine, "GpgFrontend.Mobile", name);
      std::unique_ptr<QObject> page(type.create());
      EXPECT_NE(page, nullptr) << type.errorString().toStdString();
      return page;
    };

    const auto group = load("KeyGroupPage");
    ASSERT_NE(group, nullptr);
    EXPECT_NE(FindItem(group.get(), "groupMenu"), nullptr);
    EXPECT_NE(FindItem(group.get(), "groupMembers"), nullptr);
    EXPECT_NE(FindItem(group.get(), "addGroupMembers"), nullptr);
    auto* group_picker = group->property("picker").value<QObject*>();
    ASSERT_NE(group_picker, nullptr);
    EXPECT_TRUE(group_picker->property("onlyEncryptCapable").toBool());
    auto* group_delete = group->property("confirmDelete").value<QObject*>();
    ASSERT_NE(group_delete, nullptr);
    EXPECT_TRUE(group_delete->property("destructive").toBool());
    // The person's note on the group, in the words for a group.
    auto* note_box = FindItem(group.get(), "groupNoteBox");
    ASSERT_NE(note_box, nullptr);
    EXPECT_TRUE(note_box->property("onGroup").toBool());

    const auto category = load("CategoryKeysPage");
    ASSERT_NE(category, nullptr);
    category->setProperty("category",
                          QVariantMap{{"id", "c1"}, {"name", "Work"}});
    EXPECT_EQ(category->property("title").toString(), "Work");
    EXPECT_NE(FindItem(category.get(), "categoryMenu"), nullptr);
    EXPECT_NE(FindItem(category.get(), "categoryKeys"), nullptr);
    EXPECT_NE(FindItem(category.get(), "categoryAddKeys"), nullptr);
    auto* category_picker = category->property("picker").value<QObject*>();
    ASSERT_NE(category_picker, nullptr);
    EXPECT_FALSE(category_picker->property("onlyEncryptCapable").toBool());
    EXPECT_EQ(category_picker->property("actionText").toString(), "Add");
  });
}

// A category made from a key's page or its categories sheet takes that key
// in; one made afterwards, or after the sheet was put away, does not.
TEST(QmlRegistrationTest, ANewCategoryFromAKeyTakesTheKey) {
  RunOnMainThread([]() {
    QQmlEngine engine;
    QQmlComponent type(&engine, "GpgFrontend.Mobile", "KeyNewCategory");
    std::unique_ptr<QObject> maker(type.create());
    ASSERT_NE(maker, nullptr) << type.errorString().toStdString();
    GpgFrontend::Mobile::KeyCategoriesController categories;
    maker->setProperty("categories", QVariant::fromValue(
                                         static_cast<QObject*>(&categories)));

    const auto key = QStringLiteral("0123456789ABCDEF");
    QMetaObject::invokeMethod(maker.get(), "begin", Q_ARG(QVariant, key));
    EXPECT_TRUE(maker->property("pending").toBool());
    QString first;
    QObject::connect(
        &categories,
        &GpgFrontend::Mobile::KeyCategoriesController::SignalAdded,
        [&first](const QString& id) {
          if (first.isEmpty()) first = id;
        });
    ASSERT_EQ(categories.add("From A Key", categories.suggestColor()), "");
    ASSERT_FALSE(first.isEmpty());
    EXPECT_TRUE(categories.categoriesOf(key).contains(first));
    EXPECT_FALSE(maker->property("pending").toBool());

    // The next one is made with nothing in it.
    QString second;
    QObject::connect(
        &categories,
        &GpgFrontend::Mobile::KeyCategoriesController::SignalAdded,
        [&second, &first](const QString& id) {
          if (id != first) second = id;
        });
    ASSERT_EQ(categories.add("Not A Key's", categories.suggestColor()), "");
    ASSERT_FALSE(second.isEmpty());
    EXPECT_FALSE(categories.categoriesOf(key).contains(second));
    categories.remove(first);
    categories.remove(second);
  });
}

// A tick the store did not take shows what is stored again, and says so:
// never a tick for a membership that is not there.
TEST(QmlRegistrationTest, ACategoryTickNotStoredIsTakenBack) {
  RunOnMainThread([]() {
    QQmlEngine engine;
    GpgFrontend::Mobile::KeyCategoriesController categories;
    QString made;
    QObject::connect(&categories,
                     &GpgFrontend::Mobile::KeyCategoriesController::SignalAdded,
                     [&made](const QString& id) {
                       if (made.isEmpty()) made = id;
                     });
    ASSERT_EQ(categories.add("Not Stored", categories.suggestColor()), "");
    ASSERT_FALSE(made.isEmpty());

    QQmlComponent type(&engine, "GpgFrontend.Mobile", "KeyCategoriesSheet");
    std::unique_ptr<QObject> sheet(type.create());
    ASSERT_NE(sheet, nullptr) << type.errorString().toStdString();
    sheet->setProperty("categories",
                       QVariant::fromValue(static_cast<QObject*>(&categories)));
    // A key the store takes into no category: one without a key ID.
    QMetaObject::invokeMethod(
        sheet.get(), "begin",
        Q_ARG(QVariant, QVariantMap({{"keyId", ""}, {"name", "Nobody"}})));
    auto* body = sheet->property("body").value<QObject*>();
    ASSERT_NE(body, nullptr);
    auto* choice = FindItem(body, "keyCategoryChoice_" + made);
    ASSERT_NE(choice, nullptr);
    EXPECT_FALSE(choice->property("checked").toBool());

    // Tapped, as a tap does it: flipped, then told.
    QMetaObject::invokeMethod(choice, "toggle");
    QMetaObject::invokeMethod(choice, "toggled");
    EXPECT_FALSE(choice->property("checked").toBool());
    auto* problem = FindItem(body, "keyCategoriesProblem");
    ASSERT_NE(problem, nullptr);
    EXPECT_FALSE(problem->property("text").toString().isEmpty());
    categories.remove(made);
  });
}

}  // namespace GpgFrontend::Test::Mobile
