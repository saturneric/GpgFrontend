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

#include "shot/battle/BattleScenario.h"

#include <QJsonObject>
#include <QMessageBox>
#include <QTimer>

namespace GpgFrontend::Screenshot {

namespace {

/// What an expectation's pattern is matched against. A message box's title
/// is not part of it on macOS, where Qt drops it: match a box by its text.
auto WindowText(QWidget* window) -> QString {
  auto text = window->windowTitle();
  if (auto* box = qobject_cast<QMessageBox*>(window); box != nullptr) {
    text += QLatin1Char('\n') + box->text();
  }
  return text;
}

}  // namespace

auto BattleEngineName(BattleEngine engine) -> QString {
  return engine == BattleEngine::kRPGP ? u"rpgp"_s : u"gnupg"_s;
}

auto ParseBattleEngine(const QString& text) -> std::optional<BattleEngine> {
  if (text == "gnupg"_L1) return BattleEngine::kGNUPG;
  if (text == "rpgp"_L1) return BattleEngine::kRPGP;
  return std::nullopt;
}

auto BattleKeysFor(BattleEngine engine) -> BattleKeys {
  // The built-in database is GnuPG's: Alice has her secret key there. The
  // rPGP one is the demo "lab" database: Ivan has his, Judy is public only.
  if (engine == BattleEngine::kRPGP) {
    return {u"lab"_s, u"Lab"_s, u"ivan@example.net"_s, u"judy@example.net"_s};
  }
  return {{}, {}, u"alice@example.com"_s, u"bob@example.com"_s};
}

BattleContext::BattleContext(Options options, BattleEngine engine,
                             int timeout_ms)
    : ScenarioContext(std::move(options), {}, timeout_ms),
      engine_(engine),
      keys_(BattleKeysFor(engine)) {}

auto BattleContext::Engine() const -> BattleEngine { return engine_; }

auto BattleContext::Keys() const -> const BattleKeys& { return keys_; }

void BattleContext::Expect(BattleExpectation expectation) {
  expectations_.append(std::move(expectation));
}

auto BattleContext::Respond(QWidget* window) -> bool {
  const auto text = WindowText(window);
  for (auto& e : expectations_) {
    if (e.hits >= e.times) continue;
    if (!e.class_name.isEmpty() &&
        !window->inherits(e.class_name.toLatin1().constData())) {
      continue;
    }
    if (!e.text.pattern().isEmpty() && !e.text.match(text).hasMatch()) {
      continue;
    }
    ++e.hits;
    Step(u"window:"_s + e.label);
    // A dialog run with exec() is only shown here; its own loop starts
    // after the Show event, and the handler has to run inside it.
    if (e.handler) {
      const QPointer<QWidget> guard(window);
      QTimer::singleShot(0, window, [guard, handler = e.handler]() {
        if (!guard.isNull()) handler(guard.data());
      });
    }
    return true;
  }
  return false;
}

auto BattleContext::UnmetExpectations() const -> QStringList {
  QStringList unmet;
  for (const auto& e : expectations_) {
    if (e.hits < e.times) {
      unmet.append(u"%1 (%2/%3)"_s.arg(e.label).arg(e.hits).arg(e.times));
    }
  }
  return unmet;
}

auto BattleContext::Check(bool ok, const QString& label, const QString& detail)
    -> bool {
  QJsonObject check{{"label", label}, {"ok", ok}};
  if (!detail.isEmpty()) check.insert("detail", detail);
  checks_.append(check);
  if (!ok) {
    Fail(kEXIT_CHECK_FAILED, u"check-failed"_s,
         detail.isEmpty() ? label : label + u": "_s + detail);
  }
  return ok;
}

void BattleContext::Step(const QString& label) { steps_.append(label); }

auto BattleContext::Checks() const -> const QJsonArray& { return checks_; }

auto BattleContext::Steps() const -> const QJsonArray& { return steps_; }

auto BattleContext::Stage() const -> int { return stage_; }

void BattleContext::SetStage(int stage) { stage_ = stage; }

auto BattleContext::RestartRequested() const -> std::optional<int> {
  return restart_requested_;
}

void BattleContext::SetRestartRequested(int code) { restart_requested_ = code; }

auto BattleScenario::StageCount() const -> int {
  return 1 + static_cast<int>(next_stages.size());
}

auto BattleScenario::StageRun(int stage) const
    -> std::function<bool(BattleContext&)> {
  if (stage == 1) return run;
  if (stage < 1 || stage > StageCount()) return {};
  return next_stages.at(stage - 2);
}

auto BattleBaseWindows() -> QStringList {
  return {u"GpgFrontend::UI::MainWindow"_s,
          u"GpgFrontend::UI::WaitingDialog"_s};
}

auto BattleScenarios() -> const QList<BattleScenario>& {
  static const QList<BattleScenario> kScenarios = [] {
    QList<BattleScenario> scenarios;
    RegisterTextBattles(scenarios);
    RegisterKeyBattles(scenarios);
    RegisterKeyNoteBattles(scenarios);
    RegisterKeyEditBattles(scenarios);
    RegisterKeyMgmtBattles(scenarios);
    RegisterKeyGenBattles(scenarios);
    RegisterGroupBattles(scenarios);
    RegisterKeyDbBattles(scenarios);
    RegisterWorkspaceBattles(scenarios);
    RegisterAppToolBattles(scenarios);
    RegisterModuleBattles(scenarios);
    RegisterKeyPackageBattles(scenarios);
    RegisterPassphraseBattles(scenarios);
    RegisterProfileBattles(scenarios);
    RegisterFileBattles(scenarios);
    RegisterNoteBattles(scenarios);
    RegisterInteropBattles(scenarios);
    RegisterAppBattles(scenarios);
    RegisterNetworkBattles(scenarios);
    RegisterSelfTestBattles(scenarios);
    return scenarios;
  }();
  return kScenarios;
}

auto FindBattleScenario(const QString& name) -> const BattleScenario* {
  for (const auto& s : BattleScenarios()) {
    if (s.name == name) return &s;
  }
  return nullptr;
}

auto BattleListText() -> QString {
  QString text;
  for (const auto& s : BattleScenarios()) {
    if (!s.listed) continue;
    QStringList engines;
    for (const auto engine : s.engines)
      engines.append(BattleEngineName(engine));
    text += s.name + QLatin1Char('\t') + s.tags.join(u',') + QLatin1Char('\t') +
            engines.join(u',') + QLatin1Char('\t') +
            QString::number(s.StageCount()) + QLatin1Char('\n');
  }
  return text;
}

}  // namespace GpgFrontend::Screenshot
