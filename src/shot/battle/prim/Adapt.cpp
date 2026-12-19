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

#include "shot/battle/prim/Adapt.h"

#include <QDialogButtonBox>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>

namespace GpgFrontend::Screenshot::Prim {

namespace {

/// Every action of @p actions and of the menus below them, depth first.
void Collect(const QList<QAction*>& actions, QList<QAction*>& out) {
  for (auto* action : actions) {
    if (action == nullptr || out.contains(action)) continue;
    out.append(action);
    if (action->menu() != nullptr) Collect(action->menu()->actions(), out);
  }
}

auto Matches(const QAction* action, const QString& label) -> bool {
  return !action->isSeparator() &&
         (action->objectName() == label || SameLabel(action->text(), label));
}

}  // namespace

auto TraitsFor(BattleEngine engine) -> EngineTraits {
  if (engine == BattleEngine::kGNUPG) {
    return {.asks_passphrase_on_export = true,
            .reprompts_wrong_passphrase = true,
            .prompts_through_pinentry = true,
            .has_owner_trust = true,
            .revokes_certifications = true};
  }
  return {};
}

auto ExpiryBase(BattleContext& ctx) -> QDateTime {
  return ctx.Engine() == BattleEngine::kGNUPG ? ctx.GetOptions().clock
                                              : QDateTime::currentDateTime();
}

auto PlainText(const QString& text) -> QString {
  auto plain = text;
  // "&&" is a literal ampersand; any other "&" marks a mnemonic.
  plain.replace(u"&&"_s, QString(QChar(0xE000)));
  plain.remove(u'&');
  plain.replace(QChar(0xE000), u'&');
  return plain.trimmed();
}

auto SameLabel(const QString& shown, const QString& wanted) -> bool {
  static const auto kEllipsis = QString(QChar(0x2026));
  const auto strip = [](QString text) {
    text = PlainText(text);
    if (text.endsWith(u"..."_s)) text.chop(3);
    if (text.endsWith(kEllipsis)) text.chop(1);
    return text.trimmed();
  };
  return !wanted.isEmpty() && strip(shown) == strip(wanted);
}

auto AcceptButtonOf(QWidget* dialog) -> QAbstractButton* {
  if (dialog == nullptr) return nullptr;
  for (auto* box : dialog->findChildren<QDialogButtonBox*>()) {
    if (auto* ok = box->button(QDialogButtonBox::Ok); ok != nullptr) {
      return ok;
    }
  }
  for (auto* button : dialog->findChildren<QPushButton*>()) {
    if (button->isVisible() && button->isDefault()) return button;
  }
  return nullptr;
}

auto MenuBarActions(QWidget* window) -> QList<QAction*> {
  QList<QAction*> out;
  auto* main = qobject_cast<QMainWindow*>(window);
  if (main != nullptr && main->menuBar() != nullptr) {
    Collect(main->menuBar()->actions(), out);
  }
  return out;
}

auto ActionAtPath(const QList<QAction*>& actions, const QStringList& path)
    -> QAction* {
  if (path.isEmpty()) return nullptr;
  auto level = actions;
  QAction* found = nullptr;
  for (const auto& label : path) {
    found = nullptr;
    for (auto* action : level) {
      if (action != nullptr && Matches(action, label)) {
        found = action;
        break;
      }
    }
    if (found == nullptr) break;
    level =
        found->menu() != nullptr ? found->menu()->actions() : QList<QAction*>{};
  }
  if (found != nullptr) return found;

  QList<QAction*> all;
  Collect(actions, all);
  for (auto* action : all) {
    if (Matches(action, path.last())) return action;
  }
  return nullptr;
}

auto ActionLabels(const QList<QAction*>& actions) -> QStringList {
  QStringList labels;
  for (const auto* action : actions) {
    if (action != nullptr && !action->isSeparator()) {
      labels.append(PlainText(action->text()));
    }
  }
  return labels;
}

}  // namespace GpgFrontend::Screenshot::Prim
