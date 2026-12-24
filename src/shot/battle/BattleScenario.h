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

#pragma once

#include <QJsonArray>
#include <QList>
#include <QPointer>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <cstdint>
#include <functional>
#include <optional>

#include "shot/ScreenshotScenario.h"

/**
 * @file BattleScenario.h
 * @brief A battle scenario runs one use case end to end and checks its
 *        outcome, where a screenshot scenario stops at a state worth showing.
 *
 * It runs in the same process and on the same wait primitives as the
 * screenshot scenarios, and reaches the UI the same way: exported classes,
 * object names and plain Qt.
 */

namespace GpgFrontend::Screenshot {

/// The engine a battle scenario runs on. Each has its own demo database.
enum class BattleEngine : std::uint8_t { kGNUPG, kRPGP };

auto BattleEngineName(BattleEngine engine) -> QString;
auto ParseBattleEngine(const QString& text) -> std::optional<BattleEngine>;

/**
 * @brief The demo keys a scenario uses on one engine.
 */
struct BattleKeys {
  /// The demo database to seed and switch to; empty for the built-in one.
  QString demo_database;
  /// Its name in the Key ToolBox's database menu; empty for the built-in.
  QString database_name;
  /// A key with its secret part, without a passphrase.
  QString own_email;
  /// A public key only.
  QString peer_email;
};

auto BattleKeysFor(BattleEngine engine) -> BattleKeys;

/**
 * @brief What a scenario expects a window to be, and what it does there.
 *
 * Matched against every real window that shows: by class (QObject::inherits)
 * and, when set, by a pattern over its title and, for a message box, its
 * text. The first expectation that matches and still has uses left handles
 * the window.
 */
struct BattleExpectation {
  QString label;
  QString class_name;
  /// Matched against "<title>\n<message box text>"; empty matches anything.
  QRegularExpression text;
  /// Runs from a zero timer once the window shows, inside the nested loop
  /// of a dialog run with exec().
  std::function<void(QWidget*)> handler;
  /// How often it must match; it fails the run if it matched fewer times.
  int times = 1;
  int hits = 0;
};

/**
 * @brief The context of one battle run: the screenshot context's waits and
 *        failure record, plus the checks and the windows the run expects.
 */
class BattleContext : public ScenarioContext {
 public:
  BattleContext(Options options, BattleEngine engine, int timeout_ms);

  [[nodiscard]] auto Engine() const -> BattleEngine;
  [[nodiscard]] auto Keys() const -> const BattleKeys&;

  /**
   * @brief Expect a window and say what to do with it.
   *
   * Register it before the step that shows the window.
   */
  void Expect(BattleExpectation expectation);

  /**
   * @brief Hand @p window to the first expectation that matches it.
   *
   * @return whether one did; when none does, the window is unexpected
   */
  auto Respond(QWidget* window) -> bool;

  /// Labels of the expectations that matched fewer times than they had to.
  [[nodiscard]] auto UnmetExpectations() const -> QStringList;

  /**
   * @brief Record a check; a false one fails the run.
   *
   * @return @p ok
   */
  auto Check(bool ok, const QString& label, const QString& detail = {}) -> bool;

  /// One step reached, recorded so a failure shows how far the run got.
  void Step(const QString& label);

  [[nodiscard]] auto Checks() const -> const QJsonArray&;
  [[nodiscard]] auto Steps() const -> const QJsonArray&;

  /// The stage running, from 1: a scenario of several stages runs each in a
  /// process of its own, on the profile the first one made.
  [[nodiscard]] auto Stage() const -> int;
  void SetStage(int stage);

  /// The code of the restart the application asked for, if it did.
  [[nodiscard]] auto RestartRequested() const -> std::optional<int>;
  void SetRestartRequested(int code);

 private:
  BattleEngine engine_;
  BattleKeys keys_;
  int stage_ = 1;
  std::optional<int> restart_requested_;
  QList<BattleExpectation> expectations_;
  QJsonArray checks_;
  QJsonArray steps_;
};

struct BattleScenario {
  QString name;
  /// "smoke" or "full", plus what it needs ("needs:net").
  QStringList tags;
  QList<BattleEngine> engines{BattleEngine::kGNUPG, BattleEngine::kRPGP};
  /// Class names of top-level windows the run may show without expecting
  /// them one by one: the main window, waiting dialogs and so on.
  QStringList allowed_windows;
  std::function<bool(BattleContext&)> run;
  /// Shown by --battle-list. Self-tests are not.
  bool listed = true;
  /// The stages after the first (run), each in a new process on the same
  /// profile, to check what has to survive a restart.
  QList<std::function<bool(BattleContext&)>> next_stages;

  /// How many processes the scenario takes.
  [[nodiscard]] auto StageCount() const -> int;
  /// The function of stage @p stage (from 1); null when there is none.
  [[nodiscard]] auto StageRun(int stage) const
      -> std::function<bool(BattleContext&)>;
};

/**
 * @brief The windows every battle run may show.
 */
auto BattleBaseWindows() -> QStringList;

auto BattleScenarios() -> const QList<BattleScenario>&;

auto FindBattleScenario(const QString& name) -> const BattleScenario*;

/**
 * @brief One line per listed scenario: name, tags, engines; tab separated.
 */
auto BattleListText() -> QString;

// Registration, one function per battle/ file.
void RegisterTextBattles(QList<BattleScenario>& scenarios);
void RegisterKeyBattles(QList<BattleScenario>& scenarios);
void RegisterKeyNoteBattles(QList<BattleScenario>& scenarios);
void RegisterKeyEditBattles(QList<BattleScenario>& scenarios);
void RegisterKeyMgmtBattles(QList<BattleScenario>& scenarios);
void RegisterKeyGenBattles(QList<BattleScenario>& scenarios);
void RegisterGroupBattles(QList<BattleScenario>& scenarios);
void RegisterKeyDbBattles(QList<BattleScenario>& scenarios);
void RegisterWorkspaceBattles(QList<BattleScenario>& scenarios);
void RegisterAppToolBattles(QList<BattleScenario>& scenarios);
void RegisterModuleBattles(QList<BattleScenario>& scenarios);
void RegisterKeyPackageBattles(QList<BattleScenario>& scenarios);
void RegisterPassphraseBattles(QList<BattleScenario>& scenarios);
void RegisterProfileBattles(QList<BattleScenario>& scenarios);
void RegisterInteropBattles(QList<BattleScenario>& scenarios);
void RegisterFileBattles(QList<BattleScenario>& scenarios);
void RegisterNoteBattles(QList<BattleScenario>& scenarios);
void RegisterAppBattles(QList<BattleScenario>& scenarios);
void RegisterNetworkBattles(QList<BattleScenario>& scenarios);
void RegisterSelfTestBattles(QList<BattleScenario>& scenarios);

}  // namespace GpgFrontend::Screenshot
