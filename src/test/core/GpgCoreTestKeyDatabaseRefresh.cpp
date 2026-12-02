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

#include "GFCoreTest.h"
#include "core/GFCoreInit.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/KeyDatabaseRefresh.h"
#include "core/model/SettingsObject.h"
#include "core/struct/settings_object/KeyDatabaseListSO.h"

namespace GpgFrontend::Test {

// A refresh is asked for from an interface and answered on it: the callback
// runs once the caches are flushed, on the receiver's thread.
TEST_F(GFCoreTest, KeyDatabaseRefreshReportsDoneOnTheReceiversThread) {
  QEventLoop loop;
  QObject receiver;
  int calls = 0;
  Qt::HANDLE thread = nullptr;

  RefreshKeyDatabases(&receiver, [&]() {
    ++calls;
    thread = QThread::currentThreadId();
    loop.quit();
  });

  QTimer::singleShot(10000, &loop, &QEventLoop::quit);
  loop.exec();

  EXPECT_EQ(calls, 1);
  EXPECT_EQ(thread, QThread::currentThreadId());
}

namespace {

auto MakeKeyDatabaseInfo(const QString& id, const QString& name)
    -> KeyDatabaseInfo {
  KeyDatabaseInfo info;
  info.id = id;
  info.name = name;
  info.path = "/nowhere/" + name;
  return info;
}

auto MakeKeyDatabaseItem(const QString& id, const QString& name,
                         const QString& path) -> KeyDatabaseItemSO {
  KeyDatabaseItemSO item;
  item.id = id;
  item.name = name;
  item.path = path;
  item.backend_type = "rpgp";
  item.kind = KeyDatabaseKind::kEXTERNAL;
  return item;
}

auto StoredKeyDatabaseList() -> KeyDatabaseListSO {
  return KeyDatabaseListSO(SettingsObject(kKeyDatabaseListObject));
}

void StoreKeyDatabaseList(KeyDatabaseListSO list) {
  SettingsObject so(kKeyDatabaseListObject);
  so.Store(list.ToJson());
}

}  // namespace

// A default that does not open at startup is stood in for by the built-in
// database first, then by the others in their order; it is not tried again.
TEST(KeyDatabaseFallbackTest, TheBuiltInDatabaseStandsInFirst) {
  const QList<KeyDatabaseInfo> key_dbs{
      MakeKeyDatabaseInfo("a", "first"),
      MakeKeyDatabaseInfo(kDefaultKeyDatabaseId, "builtin"),
      MakeKeyDatabaseInfo("b", "chosen"),
      MakeKeyDatabaseInfo("c", "last"),
  };
  EXPECT_EQ(KeyDatabaseFallbackOrder(key_dbs, 2), (QList<int>{1, 0, 3}));
}

TEST(KeyDatabaseFallbackTest, WithoutTheBuiltInDatabaseTheListOrderHolds) {
  const QList<KeyDatabaseInfo> key_dbs{
      MakeKeyDatabaseInfo("a", "first"),
      MakeKeyDatabaseInfo("b", "chosen"),
      MakeKeyDatabaseInfo("c", "last"),
  };
  EXPECT_EQ(KeyDatabaseFallbackOrder(key_dbs, 1), (QList<int>{0, 2}));
  EXPECT_TRUE(KeyDatabaseFallbackOrder({MakeKeyDatabaseInfo("a", "only")}, 0)
                  .isEmpty());
}

// The settings dialog saves the new configuration before it is applied. When
// the new default then does not open, the Runtime in use stays the old one,
// and the stored configuration has to follow it, or the next start opens what
// would not open here. A folder the apply moved stays moved.
TEST_F(GFCoreTest, AFailedApplyPutsTheKeyDatabaseConfigurationBack) {
  auto settings = GetSettings();
  const auto original = CaptureKeyDatabaseConfiguration();
  ASSERT_TRUE(original.valid);
  const auto put_back = qScopeGuard([&]() {
    StoreKeyDatabaseList(KeyDatabaseListSO(original.list));
    auto s = GetSettings();
    SettingItems::kDefaultEngine.Write(s, original.default_engine);
  });

  auto before = KeyDatabaseListSO(original.list);
  before.key_databases.append(
      MakeKeyDatabaseItem("restore-test-moved", "Old", "/nowhere/old"));
  before.key_databases.append(
      MakeKeyDatabaseItem("restore-test-other", "Other", "/nowhere/other"));
  StoreKeyDatabaseList(before);
  SettingItems::kDefaultEngine.Write(settings, "GNUPG");

  const auto in_use = CaptureKeyDatabaseConfiguration();
  ASSERT_TRUE(in_use.valid);

  // What the dialog saves: a new default, a rename whose folder moved, and
  // another engine for the built-in database.
  auto changed = StoredKeyDatabaseList();
  changed.default_database_id = "restore-test-other";
  for (auto& item : changed.key_databases) {
    if (item.id == "restore-test-moved") {
      item.name = "New";
      item.path = "/nowhere/new";
    }
    if (item.id == "restore-test-other") item.path = "/nowhere/repointed";
  }
  StoreKeyDatabaseList(changed);
  SettingItems::kDefaultEngine.Write(settings, "RPGP");

  KeyDatabaseMove move;
  move.database_id = "restore-test-moved";
  EXPECT_TRUE(RestoreKeyDatabaseConfiguration(in_use, {move}));

  const auto restored = StoredKeyDatabaseList();
  EXPECT_EQ(restored.default_database_id,
            KeyDatabaseListSO(in_use.list).default_database_id);
  EXPECT_EQ(SettingItems::kDefaultEngine.Read(GetSettings()), QString("GNUPG"));

  int seen = 0;
  for (const auto& item : restored.key_databases) {
    if (item.id == "restore-test-moved") {
      ++seen;
      EXPECT_EQ(item.name, "New");
      EXPECT_EQ(item.path, "/nowhere/new");
    }
    if (item.id == "restore-test-other") {
      ++seen;
      EXPECT_EQ(item.path, "/nowhere/other");
    }
  }
  EXPECT_EQ(seen, 2);
}

TEST_F(GFCoreTest, NothingIsPutBackFromAConfigurationThatWasNotRead) {
  const auto before = StoredKeyDatabaseList().ToJson();
  EXPECT_FALSE(RestoreKeyDatabaseConfiguration(KeyDatabaseConfiguration{}, {}));
  EXPECT_EQ(StoredKeyDatabaseList().ToJson(), before);
}

}  // namespace GpgFrontend::Test
