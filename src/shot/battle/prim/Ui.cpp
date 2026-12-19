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

#include "shot/battle/prim/Ui.h"

#include <QApplication>
#include <QClipboard>
#include <QCoreApplication>
#include <QDialog>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QHeaderView>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QTabWidget>
#include <QTimer>

#include "shot/battle/BattleSteps.h"
#include "shot/battle/prim/Adapt.h"
#include "shot/scenarios/ScenarioHelpers.h"

namespace GpgFrontend::Screenshot::Prim {

namespace {

/// Why @p widget cannot be acted on, or empty when it can.
auto Unusable(const QWidget* widget) -> QString {
  if (widget == nullptr) return u"missing"_s;
  if (!widget->isEnabled()) return u"disabled"_s;
  return {};
}

auto TextOf(const QObject* object) -> QString {
  if (const auto* button = qobject_cast<const QAbstractButton*>(object)) {
    return button->text();
  }
  if (const auto* label = qobject_cast<const QLabel*>(object)) {
    return label->text();
  }
  if (const auto* action = qobject_cast<const QAction*>(object)) {
    return action->text();
  }
  if (const auto* edit = qobject_cast<const QLineEdit*>(object)) {
    return edit->text();
  }
  return object->property("text").toString();
}

}  // namespace

auto Live(const BattleContext& ctx) -> bool {
  return !ctx.GetFailure().has_value();
}

auto Ok(const BattleContext& ctx) -> bool { return Live(ctx); }

auto By::Matches(const QObject* object) const -> bool {
  if (object == nullptr) return false;
  switch (kind) {
    case Kind::kNAME:
      return object->objectName() == value;
    case Kind::kTEXT:
      return SameLabel(TextOf(object), value);
    case Kind::kPLACEHOLDER: {
      const auto* edit = qobject_cast<const QLineEdit*>(object);
      return edit != nullptr && edit->placeholderText() == value;
    }
    case Kind::kCLASS:
      return object->inherits(value.toLatin1().constData());
  }
  return false;
}

auto By::Describe() const -> QString {
  switch (kind) {
    case Kind::kNAME:
      return u"name=%1"_s.arg(value);
    case Kind::kTEXT:
      return u"text=%1"_s.arg(value);
    case Kind::kPLACEHOLDER:
      return u"placeholder=%1"_s.arg(value);
    case Kind::kCLASS:
      return u"class=%1"_s.arg(value);
  }
  return value;
}

auto WaitFor(BattleContext& ctx, const std::function<bool()>& predicate,
             const QString& label, const std::function<QString()>& describe)
    -> bool {
  if (!Live(ctx)) return false;
  return ctx.WaitUntil({}, predicate, {}, label, describe);
}

auto Within(BattleContext& ctx, int ms, const std::function<bool()>& predicate)
    -> bool {
  if (!Live(ctx)) return false;
  QElapsedTimer elapsed;
  elapsed.start();
  while (!predicate()) {
    if (elapsed.hasExpired(ms)) return false;
    QEventLoop loop;
    QTimer::singleShot(20, &loop, &QEventLoop::quit);
    loop.exec();
  }
  return true;
}

auto Expect(BattleContext& ctx, bool ok, const QString& label,
            const QString& detail) -> bool {
  if (!Live(ctx)) return false;
  return ctx.Check(ok, label, detail);
}

auto Click(BattleContext& ctx, QAbstractButton* button, const QString& label)
    -> bool {
  if (!Live(ctx)) return false;
  if (const auto why = Unusable(button); !why.isEmpty()) {
    return ctx.Check(false, label, why);
  }
  button->click();
  ctx.Step(label);
  return Live(ctx);
}

auto Click(BattleContext& ctx, QWidget* root, const By& by,
           const QString& label) -> bool {
  if (!Live(ctx)) return false;
  auto* button = Find<QAbstractButton>(root, by);
  if (button == nullptr) return ctx.Check(false, label, by.Describe());
  return Click(ctx, button, label);
}

auto Trigger(BattleContext& ctx, QAction* action, const QString& label)
    -> bool {
  if (!Live(ctx)) return false;
  if (action == nullptr) return ctx.Check(false, label, u"missing"_s);
  if (!action->isEnabled()) {
    return ctx.Check(
        false, label,
        u"disabled: %1 %2"_s.arg(PlainText(action->text()), action->toolTip()));
  }
  action->trigger();
  ctx.Step(label);
  return Live(ctx);
}

auto Type(BattleContext& ctx, QLineEdit* edit, const QString& text,
          const QString& label) -> bool {
  if (!Live(ctx)) return false;
  if (const auto why = Unusable(edit); !why.isEmpty()) {
    return ctx.Check(false, label, why);
  }
  // setText() emits textChanged, as typing does; textEdited is the user's
  // own, and some forms validate on it.
  edit->setText(text);
  emit edit->textEdited(text);
  emit edit->editingFinished();
  ctx.Step(label);
  return Live(ctx);
}

auto Choose(BattleContext& ctx, QComboBox* combo, const QString& entry,
            const QString& label) -> bool {
  if (!Live(ctx)) return false;
  if (const auto why = Unusable(combo); !why.isEmpty()) {
    return ctx.Check(false, label, why);
  }
  auto index = combo->findData(entry);
  if (index < 0) {
    for (int i = 0; i < combo->count() && index < 0; ++i) {
      if (SameLabel(combo->itemText(i), entry)) index = i;
    }
  }
  if (index < 0) {
    QStringList offered;
    for (int i = 0; i < combo->count(); ++i) offered << combo->itemText(i);
    return ctx.Check(false, label,
                     u"%1 not in: %2"_s.arg(entry, offered.join(u" | "_s)));
  }
  combo->setCurrentIndex(index);
  ctx.Step(label);
  return Live(ctx);
}

auto Tick(BattleContext& ctx, QAbstractButton* box, bool on,
          const QString& label) -> bool {
  if (!Live(ctx)) return false;
  if (const auto why = Unusable(box); !why.isEmpty()) {
    return ctx.Check(false, label, why);
  }
  if (box->isChecked() != on) box->click();
  return ctx.Check(box->isChecked() == on, label,
                   PlainText(box->text()) + (on ? u" on"_s : u" off"_s));
}

auto MenuEntryIn(BattleContext& ctx, const QList<QAction*>& actions,
                 const QStringList& path, const QString& where) -> QAction* {
  if (!Live(ctx)) return nullptr;
  auto* action = ActionAtPath(actions, path);
  if (action == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"menu-entry-missing"_s,
             u"%1: %2 in %3"_s.arg(where, path.join(u" > "_s),
                                   ActionLabels(actions).join(u" | "_s)));
  }
  return action;
}

auto MenuEntry(BattleContext& ctx, QWidget* window, const QStringList& path)
    -> QAction* {
  if (!Live(ctx)) return nullptr;
  // The top level of the bar, searched first by label, then everything below.
  QList<QAction*> top;
  if (auto* main = qobject_cast<QMainWindow*>(window);
      main != nullptr && main->menuBar() != nullptr) {
    top = main->menuBar()->actions();
  }
  auto* action = ActionAtPath(top, path);
  if (action == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"menu-entry-missing"_s,
             u"menu bar: %1 in %2"_s.arg(
                 path.join(u" > "_s),
                 ActionLabels(MenuBarActions(window)).join(u" | "_s)));
  }
  return action;
}

auto Menu(BattleContext& ctx, QWidget* window, const QStringList& path)
    -> bool {
  return Trigger(ctx, MenuEntry(ctx, window, path),
                 u"menu:"_s + path.join(u'>'));
}

auto Tab(BattleContext& ctx, QWidget* dialog, const char* tab_class)
    -> QWidget* {
  if (!Live(ctx) || dialog == nullptr) return nullptr;
  auto* tab = ShowTab(ctx, dialog, tab_class);
  if (tab != nullptr && !WaitFor(
                            ctx, [tab]() { return tab->isVisible(); },
                            u"tab-shown:"_s + QString::fromLatin1(tab_class))) {
    return nullptr;
  }
  return tab;
}

auto Opens(BattleContext& ctx, const std::function<void()>& act,
           const char* class_name, const QString& label) -> QWidget* {
  if (!Live(ctx)) return nullptr;
  auto* window = WaitForTopLevel(ctx, act, class_name, label);
  if (window != nullptr) ctx.Step(label);
  return window;
}

auto Close(BattleContext& ctx, QWidget* window, const QString& label) -> bool {
  if (!Live(ctx)) return false;
  const QPointer<QWidget> guard(window);
  const bool deletes =
      window != nullptr && window->testAttribute(Qt::WA_DeleteOnClose);
  return ctx.WaitUntil(
      [&]() {
        if (guard != nullptr) guard->close();
      },
      [&]() {
        // A window that deletes itself on close goes only when the event
        // loop it was closed from gets back to its deferred deletions; a
        // scenario runs in nested loops, which never do. Until then the
        // window is still there to be found, and reopened.
        if (deletes && guard != nullptr && !guard->isVisible()) {
          QCoreApplication::sendPostedEvents(guard, QEvent::DeferredDelete);
        }
        return deletes ? guard == nullptr
                       : guard == nullptr || !guard->isVisible();
      },
      {}, label);
}

void OnMessageBox(BattleContext& ctx, const QString& label,
                  const QString& pattern, QMessageBox::StandardButton button,
                  int times) {
  if (!Live(ctx)) return;
  ExpectMessageBox(ctx, label, pattern, button, times);
}

void OnMessageBoxButton(BattleContext& ctx, const QString& label,
                        const QString& pattern, const QString& button_text) {
  if (!Live(ctx)) return;
  ctx.Expect({label, u"QMessageBox"_s, QRegularExpression(pattern),
              [&ctx, label, button_text](QWidget* w) {
                QStringList shown;
                for (auto* button : w->findChildren<QAbstractButton*>()) {
                  if (SameLabel(button->text(), button_text)) {
                    button->click();
                    return;
                  }
                  shown << PlainText(button->text());
                }
                ctx.Check(
                    false, label + u"-button"_s,
                    button_text + u" not among: "_s + shown.join(u", "_s));
                w->close();
              }});
}

auto OnDone(BattleContext& ctx, const QString& label, const QString& pattern)
    -> QSharedPointer<QString> {
  auto text = QSharedPointer<QString>::create();
  if (!Live(ctx)) return text;
  ctx.Expect({label, u"QMessageBox"_s, QRegularExpression(pattern),
              [text](QWidget* w) {
                auto* box = qobject_cast<QMessageBox*>(w);
                if (box == nullptr) return;
                *text = box->text().isEmpty() ? u" "_s : box->text();
                auto* ok = box->button(QMessageBox::Ok);
                if (ok == nullptr && !box->buttons().isEmpty()) {
                  ok = qobject_cast<QPushButton*>(box->buttons().first());
                }
                if (ok != nullptr) ok->click();
              }});
  return text;
}

auto Came(BattleContext& ctx, const QSharedPointer<QString>& done,
          const QString& label) -> bool {
  return WaitFor(ctx, [done]() { return !done->isEmpty(); }, label);
}

auto OnWindow(BattleContext& ctx, const QString& label,
              const QString& class_name,
              const std::function<void(QWidget*)>& fill, const QString& pattern)
    -> QSharedPointer<bool> {
  auto came = QSharedPointer<bool>::create(false);
  if (!Live(ctx)) return came;
  ctx.Expect({label, class_name, QRegularExpression(pattern),
              [came, fill](QWidget* w) {
                *came = true;
                if (fill) fill(w);
              }});
  return came;
}

auto OnForm(BattleContext& ctx, const QString& label, const QString& class_name,
            const std::function<void(QWidget*)>& fill) -> QSharedPointer<bool> {
  return OnWindow(ctx, label, class_name, [fill](QWidget* form) {
    if (fill) fill(form);
    if (auto* ok = AcceptButtonOf(form); ok != nullptr && ok->isEnabled()) {
      ok->click();
    } else if (auto* dialog = qobject_cast<QDialog*>(form)) {
      dialog->accept();
    }
  });
}

void OnFileDialog(BattleContext& ctx, const QString& label,
                  const QString& title, const QString& path) {
  if (!Live(ctx)) return;
  ExpectFileDialog(ctx, label, title, path);
}

void OnPassphrases(BattleContext& ctx, const QString& label,
                   const QStringList& answers) {
  if (!Live(ctx)) return;
  AnswerPassphrases(ctx, label, answers);
}

auto LabelsText(QWidget* root) -> QString {
  QStringList texts;
  for (auto* label :
       root != nullptr ? root->findChildren<QLabel*>() : QList<QLabel*>{}) {
    texts.append(label->text());
  }
  return texts.join(u'\n');
}

auto ViewText(QAbstractItemView* view) -> QString {
  auto* model = view != nullptr ? view->model() : nullptr;
  QStringList cells;
  for (int row = 0; model != nullptr && row < model->rowCount(); ++row) {
    for (int col = 0; col < model->columnCount(); ++col) {
      cells.append(model->index(row, col).data().toString());
    }
  }
  return cells.join(u'\n');
}

auto RowHolding(QAbstractItemView* view, const QString& needle) -> int {
  auto* model = view != nullptr ? view->model() : nullptr;
  for (int row = 0; model != nullptr && row < model->rowCount(); ++row) {
    for (int col = 0; col < model->columnCount(); ++col) {
      if (model->index(row, col).data().toString().contains(needle)) {
        return row;
      }
    }
  }
  return -1;
}

auto CellUnder(QTableView* view, int row, const QString& header) -> QString {
  auto* model = view != nullptr ? view->model() : nullptr;
  if (model == nullptr || row < 0 || row >= model->rowCount()) return {};
  for (int col = 0; col < model->columnCount(); ++col) {
    if (SameLabel(model->headerData(col, Qt::Horizontal).toString(), header)) {
      return model->index(row, col).data().toString();
    }
  }
  return {};
}

auto Clipboard() -> QString {
  auto* clipboard = QApplication::clipboard();
  return clipboard != nullptr ? clipboard->text() : QString();
}

auto NoneShown(const char* class_name) -> bool {
  const auto windows = QApplication::topLevelWidgets();
  return std::none_of(windows.begin(), windows.end(), [&](QWidget* w) {
    return w->inherits(class_name) && w->isVisible();
  });
}

}  // namespace GpgFrontend::Screenshot::Prim
