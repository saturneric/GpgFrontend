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

#include <algorithm>
#include <thread>
#include <vector>

#include "GFCoreTest.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/GlobalRegisterTableTreeModel.h"
#include "core/module/ModuleManager.h"
#include "core/utils/BuildInfoUtils.h"

namespace GpgFrontend::Test {

using Module::GlobalRegisterTableTreeModel;

namespace {

/**
 * @brief Find the row of a child node by its displayed key.
 */
auto FindChild(const GlobalRegisterTableTreeModel& model,
               const QModelIndex& parent, const QString& name) -> QModelIndex {
  for (auto row = 0; row < model.rowCount(parent); ++row) {
    const auto index = model.index(row, 0, parent);
    if (index.data(Qt::DisplayRole).toString() == name) return index;
  }
  return {};
}

/**
 * @brief Walk a dotted path from the model root.
 */
auto Resolve(const GlobalRegisterTableTreeModel& model, const QString& path)
    -> QModelIndex {
  QModelIndex index;
  for (const auto& segment : path.split('.')) {
    index = FindChild(model, index, segment);
    if (!index.isValid()) return {};
  }
  return index;
}

auto ValueAt(const GlobalRegisterTableTreeModel& model,
             const QModelIndex& index, int column) -> QVariant {
  return model.index(index.row(), column, model.parent(index))
      .data(Qt::DisplayRole);
}

constexpr int kColumnType = 1;
constexpr int kColumnValueType = 2;
constexpr int kColumnValue = 3;
constexpr int kColumnVersion = 4;

}  // namespace

TEST_F(GFCoreTest, GRTTreeModelExposesLeavesAndNamespaces) {
  Module::UpsertRTValue("test.grt.model", "alpha", QString("hello"));

  GlobalRegisterTableTreeModel model(Module::ModuleManager::GetInstance().GRT(),
                                     nullptr);
  model.Refresh();

  const auto ns = Resolve(model, "test.grt.model");
  ASSERT_TRUE(ns.isValid());
  EXPECT_EQ(ValueAt(model, ns, kColumnType).toString(), QString("Namespace"));

  // namespaces carry no value at all, they used to render as "<EMPTY>"
  EXPECT_TRUE(ValueAt(model, ns, kColumnValue).toString().isEmpty());
  EXPECT_TRUE(ValueAt(model, ns, kColumnValueType).toString().isEmpty());

  const auto leaf = Resolve(model, "test.grt.model.alpha");
  ASSERT_TRUE(leaf.isValid());
  EXPECT_EQ(ValueAt(model, leaf, kColumnType).toString(), QString("Leaf"));
  EXPECT_EQ(ValueAt(model, leaf, kColumnValue).toString(), QString("hello"));
  EXPECT_EQ(leaf.data(Module::kGRTPathRole).toString(),
            QString("test.grt.model.alpha"));
}

TEST_F(GFCoreTest, GRTTreeModelHumanisesValueTypes) {
  Module::UpsertRTValue("test.grt.types", "text", QString("v"));
  Module::UpsertRTValue("test.grt.types", "number", 42);
  Module::UpsertRTValue("test.grt.types", "flag", true);
  Module::UpsertRTValue("test.grt.types", "real", 1.5);

  GlobalRegisterTableTreeModel model(Module::ModuleManager::GetInstance().GRT(),
                                     nullptr);
  model.Refresh();

  const auto type_of = [&](const QString& key) -> QString {
    const auto index = Resolve(model, "test.grt.types." + key);
    EXPECT_TRUE(index.isValid());
    return ValueAt(model, index, kColumnValueType).toString();
  };

  EXPECT_EQ(type_of("text"), QString("String"));
  EXPECT_EQ(type_of("number"), QString("Integer"));
  EXPECT_EQ(type_of("flag"), QString("Boolean"));
  EXPECT_EQ(type_of("real"), QString("Number"));
}

TEST_F(GFCoreTest, GRTTreeModelRefreshPicksUpNewValuesAndVersions) {
  Module::UpsertRTValue("test.grt.refresh", "counter", 1);

  GlobalRegisterTableTreeModel model(Module::ModuleManager::GetInstance().GRT(),
                                     nullptr);
  model.Refresh();

  auto leaf = Resolve(model, "test.grt.refresh.counter");
  ASSERT_TRUE(leaf.isValid());
  EXPECT_EQ(ValueAt(model, leaf, kColumnValue).toInt(), 1);
  const auto first_version = ValueAt(model, leaf, kColumnVersion).toInt();

  // a value published after the snapshot is only visible after a refresh
  Module::UpsertRTValue("test.grt.refresh", "counter", 2);
  Module::UpsertRTValue("test.grt.refresh", "fresh", QString("new"));
  model.Refresh();

  leaf = Resolve(model, "test.grt.refresh.counter");
  ASSERT_TRUE(leaf.isValid());
  EXPECT_EQ(ValueAt(model, leaf, kColumnValue).toInt(), 2);
  EXPECT_EQ(ValueAt(model, leaf, kColumnVersion).toInt(), first_version + 1);

  EXPECT_TRUE(Resolve(model, "test.grt.refresh.fresh").isValid());
}

TEST_F(GFCoreTest, GRTRemoveDropsTheSubtreeAndPrunesEmptyParents) {
  Module::UpsertRTValue("test.grt.remove", "gone.a", QString("a"));
  Module::UpsertRTValue("test.grt.remove", "gone.b.c", 1);
  Module::UpsertRTValue("test.grt.remove", "kept", true);

  EXPECT_TRUE(Module::RemoveRTValue("test.grt.remove", "gone"));
  EXPECT_FALSE(Module::ModuleManager::GetInstance()
                   .RetrieveRTValue("test.grt.remove", "gone.a")
                   .has_value());
  EXPECT_FALSE(Module::ModuleManager::GetInstance()
                   .RetrieveRTValue("test.grt.remove", "gone.b.c")
                   .has_value());
  EXPECT_TRUE(Module::ListRTChildKeys("test.grt.remove", "gone").empty());
  EXPECT_EQ(
      Module::RetrieveRTValueTypedOrDefault("test.grt.remove", "kept", false),
      true);

  // nothing there is not a removal
  EXPECT_FALSE(Module::RemoveRTValue("test.grt.remove", "gone"));

  // the last leaf takes its now-empty namespaces with it
  EXPECT_TRUE(Module::RemoveRTValue("test.grt.remove", "kept"));
  EXPECT_FALSE(Module::ListRTChildKeys("test", "grt").contains("remove"));
}

TEST_F(GFCoreTest, GRTRemoveKeepsALeafThatHasChildren) {
  // a value may be published at a path other values sit under
  Module::UpsertRTValue("test.grt.parent", "node", QString("value"));
  Module::UpsertRTValue("test.grt.parent", "node.child", 1);

  EXPECT_TRUE(Module::RemoveRTValue("test.grt.parent", "node.child"));
  EXPECT_EQ(Module::RetrieveRTValueTypedOrDefault("test.grt.parent", "node",
                                                  QString{}),
            QString("value"));
}

// An empty key names the namespace for every method, not only for removal:
// it used to be a child called "" for the others, so listing the namespace's
// keys through it found nothing.
TEST_F(GFCoreTest, GRTAnEmptyKeyNamesTheNamespaceEverywhere) {
  Module::UpsertRTValue("test.grt.empty_key", "a", 1);
  Module::UpsertRTValue("test.grt.empty_key", "b", 2);

  auto keys = Module::ListRTChildKeys("test.grt.empty_key", {});
  std::sort(keys.begin(), keys.end());
  EXPECT_EQ(keys, (QList<QString>{"a", "b"}));
  EXPECT_EQ(Module::ListRTChildKeys("test.grt.empty_key", {}),
            Module::ListRTChildKeys("test.grt", "empty_key"));

  // A value under the empty key is the namespace node's own value.
  Module::UpsertRTValue("test.grt.empty_key", {}, QString("ns"));
  EXPECT_EQ(
      Module::RetrieveRTValueTypedOrDefault("test.grt", "empty_key", QString{}),
      QString("ns"));
  EXPECT_EQ(Module::RetrieveRTValueTypedOrDefault("test.grt.empty_key", {},
                                                  QString{}),
            QString("ns"));
  EXPECT_FALSE(
      Module::ListRTChildKeys("test.grt.empty_key", {}).contains(QString{}));

  EXPECT_TRUE(Module::RemoveRTValue("test.grt.empty_key", {}));
  EXPECT_TRUE(Module::ListRTChildKeys("test.grt.empty_key", {}).empty());
  EXPECT_FALSE(Module::ListRTChildKeys("test.grt", {}).contains("empty_key"));
}

TEST_F(GFCoreTest, GRTTreeModelDropsRemovedRowsOnRefresh) {
  Module::UpsertRTValue("test.grt.model_remove", "leaf", 1);

  GlobalRegisterTableTreeModel model(Module::ModuleManager::GetInstance().GRT(),
                                     nullptr);
  model.Refresh();
  ASSERT_TRUE(Resolve(model, "test.grt.model_remove.leaf").isValid());

  Module::RemoveRTValue("test.grt.model_remove", "leaf");
  model.Refresh();
  EXPECT_FALSE(Resolve(model, "test.grt.model_remove.leaf").isValid());
  EXPECT_FALSE(Resolve(model, "test.grt.model_remove").isValid());
}

TEST_F(GFCoreTest, GRTIncrementLosesNoCountUnderConcurrency) {
  constexpr int kThreads = 8;
  constexpr int kPerThread = 500;

  std::vector<std::thread> threads;
  threads.reserve(kThreads);
  for (int t = 0; t < kThreads; ++t) {
    threads.emplace_back([]() {
      for (int i = 0; i < kPerThread; ++i) {
        Module::IncrementRTValue("test.grt.counter", "hits");
      }
    });
  }
  for (auto& thread : threads) thread.join();

  EXPECT_EQ(Module::RetrieveRTValueTypedOrDefault<qint64>("test.grt.counter",
                                                          "hits", 0),
            static_cast<qint64>(kThreads * kPerThread));
}

TEST_F(GFCoreTest, GRTIncrementContinuesFromAnIntAndRendersAsInteger) {
  Module::UpsertRTValue("test.grt.counter", "from_int", 41);
  EXPECT_EQ(Module::IncrementRTValue("test.grt.counter", "from_int"), 42);
  EXPECT_EQ(Module::IncrementRTValue("test.grt.counter", "by_five", 5), 5);

  GlobalRegisterTableTreeModel model(Module::ModuleManager::GetInstance().GRT(),
                                     nullptr);
  model.Refresh();
  const auto leaf = Resolve(model, "test.grt.counter.from_int");
  ASSERT_TRUE(leaf.isValid());
  EXPECT_EQ(ValueAt(model, leaf, kColumnValueType).toString(),
            QString("Integer"));
  EXPECT_EQ(ValueAt(model, leaf, kColumnValue).toLongLong(), 42);
}

TEST_F(GFCoreTest, GRTListenPublishReportsSuccessAndFires) {
  QObject receiver;
  int calls = 0;
  QString seen;
  // it used to report a made subscription as a failure
  EXPECT_TRUE(Module::ModuleManager::GetInstance().ListenRTPublish(
      &receiver, "test.grt.listen", "value",
      [&](const Module::Namespace&, const Module::Key&, int,
          const std::any& value) {
        ++calls;
        seen = std::any_cast<QString>(value);
      }));

  Module::UpsertRTValue("test.grt.listen", "value", QString("heard"));
  Module::UpsertRTValue("test.grt.listen", "other", QString("not heard"));
  EXPECT_EQ(calls, 1);
  EXPECT_EQ(seen, QString("heard"));

  EXPECT_FALSE(Module::ModuleManager::GetInstance().ListenRTPublish(
      nullptr, "test.grt.listen", "value", {}));
}

TEST_F(GFCoreTest, GRTSegmentFoldsAnIdIntoOneLowerCaseSegment) {
  EXPECT_EQ(Module::GRTSegment("Com.Example.Mod"), QString("com/example/mod"));
  EXPECT_EQ(Module::GRTCommandKey("org.gpgfrontend.x", "owner"),
            QString("commands.org/gpgfrontend/x.owner"));
  EXPECT_EQ(Module::GRTEventStatKey("TAB_CREATED", "fired"),
            QString("stats.events.tab_created.fired"));
}

// The key database list has an engine-neutral name now, and keeps its old
// GnuPG one for modules that still read it: both hold the same entries.
TEST_F(GFCoreTest, GRTPublishesTheKeyDatabasesUnderBothNames) {
  EXPECT_EQ(Module::GRTKeyDatabaseListKeys(3),
            (std::array<QString, 2>{"keydb.list.3", "gpgme.ctx.list.3"}));

  PublishRuntimeToRegisterTable();
  const auto [list, legacy] = Module::GRTKeyDatabaseListKeys();
  const auto channels = Module::ListRTChildKeys("core", list);
  EXPECT_EQ(channels, Module::ListRTChildKeys("core", legacy));
  for (const auto& channel : channels) {
    for (const auto* field :
         {"channel", "database_id", "database_name", "database_path"}) {
      const auto suffix = "." + channel + "." + field;
      const auto value = Module::ModuleManager::GetInstance().RetrieveRTValue(
          "core", list + suffix);
      const auto old = Module::ModuleManager::GetInstance().RetrieveRTValue(
          "core", legacy + suffix);
      ASSERT_EQ(value.has_value(), old.has_value()) << field;
    }
    EXPECT_EQ(
        Module::RetrieveRTValueTypedOrDefault(
            "core", list + "." + channel + ".database_path", QString{}),
        Module::RetrieveRTValueTypedOrDefault(
            "core", legacy + "." + channel + ".database_path", QString{}));
  }
}

TEST_F(GFCoreTest, GRTPublishesTheSupportedEngines) {
  // GFCoreInit ran for this test process; whatever it found usable is there
  for (const auto& [engine, name] :
       {std::pair{OpenPGPEngine::kGNUPG, QString("gnupg")},
        std::pair{OpenPGPEngine::kRPGP, QString("rpgp")}}) {
    const auto published = Module::RetrieveRTValueTyped<bool>(
        Module::kGRTCoreNamespace, Module::GRTEngineKey(name, "supported"));
    if (GetGSS().IsEngineSupported(engine)) {
      ASSERT_TRUE(published.has_value()) << name.toStdString();
      EXPECT_TRUE(*published) << name.toStdString();
    } else {
      EXPECT_FALSE(published.value_or(false)) << name.toStdString();
    }
  }
  if (GetGSS().IsEngineSupported(OpenPGPEngine::kRPGP)) {
    // The engine ships with the app and reports the app's numeric version
    // (X.Y.Z): it is compared as one, so it never carries the prerelease.
    EXPECT_EQ(Module::RetrieveRTValueTypedOrDefault(
                  Module::kGRTCoreNamespace,
                  Module::GRTEngineKey("rpgp", "version"), QString{}),
              GetProjectVersionCore().mid(1));
  }
}

}  // namespace GpgFrontend::Test
