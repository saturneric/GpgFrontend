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

#include "LuaPlacements.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QShortcut>
#include <QTimer>
#include <algorithm>
#include <memory>

#include "core/utils/RustUtils.h"
#include "ui/UISignalStation.h"
#include "ui/command/CommandRegistry.h"
#include "ui/lua/LuaHost.h"
#include "ui/widgets/KeyList.h"
#include "ui/widgets/PlainTextEditorPage.h"
#include "ui/widgets/StatusIndicatorBar.h"
#include "ui/widgets/StatusIndicatorInfo.h"
#include "ui/widgets/TextEdit.h"
#include "ui/widgets/TextEditTabWidget.h"

namespace GpgFrontend::UI::Lua {

namespace {

/// Where the ways to start a workspace are.
constexpr auto kWorkspaceAnchor = "main.menu.file.workspace";

/// Past this, "is it OpenPGP" is not worth reading a document to answer on
/// the GUI thread before a menu opens.
constexpr qsizetype kOpenPgpProbeCap = 16 * 1024 * 1024;

auto HasOpenPgpStructure(const QByteArray& bytes) -> bool {
  if (bytes.isEmpty() || bytes.size() > kOpenPgpProbeCap) return false;
  const auto json = InspectOpenPGPData(GFBuffer(bytes));
  const auto doc = QJsonDocument::fromJson(json).object();
  for (const auto& block : doc.value("blocks").toArray()) {
    if (!block.toObject().value("packets").toArray().isEmpty()) return true;
  }
  return !doc.value("packets").toArray().isEmpty();
}

/// One answer per document revision: menus open far more often than
/// documents change.
auto CachedHasOpenPgp(PlainTextEditorPage* page) -> bool {
  static QHash<qint64, QPair<int, bool>> cache;
  const auto id = TextEditTabWidget::DocumentIdOf(page);
  const auto revision = page->GetTextPage()->document()->revision();
  const auto it = cache.constFind(id);
  if (it != cache.constEnd() && it->first == revision) return it->second;
  const auto answer = HasOpenPgpStructure(page->DocumentBytes());
  // Documents come and go and their ids are never reused, so entries for
  // closed ones would pile up for the life of the process. A few dozen open
  // documents are the most anyone has; past that, start over.
  constexpr qsizetype kMaxCachedDocuments = 64;
  if (cache.size() >= kMaxCachedDocuments) cache.clear();
  cache.insert(id, {revision, answer});
  return answer;
}

auto Title(const QString& command) -> QString {
  const auto d = CommandRegistry::Instance().Describe(command);
  return d.has_value() ? CommandTitle(*d) : command;
}

auto Tooltip(const QString& command) -> QString {
  const auto d = CommandRegistry::Instance().Describe(command);
  return d.has_value() ? CommandDescription(*d) : QString();
}

auto Category(const QString& command) -> QString {
  const auto d = CommandRegistry::Instance().Describe(command);
  return d.has_value() ? CommandCategory(*d) : QString();
}

auto AttentionText(const QString& command) -> QString {
  const auto d = CommandRegistry::Instance().Describe(command);
  return d.has_value() ? CommandAttention(*d) : QString();
}

/// @p base with the Host's one attention mark, a dot in its top-right corner;
/// the dot alone when there is no icon.
auto WithBadge(const QIcon& base) -> QIcon {
  QIcon badged;
  for (const int size : {16, 24, 32, 48}) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    if (!base.isNull()) base.paint(&painter, pixmap.rect());
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor::fromRgb(kAttentionBadgeRgb));
    if (base.isNull()) {
      // Alone, the dot sits where an icon would: centred, not in a corner.
      const qreal d = size * 0.4;
      painter.drawEllipse(QRectF((size - d) / 2, (size - d) / 2, d, d));
    } else {
      const qreal d = size * 0.45;
      painter.drawEllipse(QRectF(size - d, 0, d, d));
    }
    painter.end();
    badged.addPixmap(pixmap);
  }
  return badged;
}

/**
 * @brief Show or clear the attention mark on @p action.
 *
 * Passive by design: a badge and a tooltip that says why, nothing that opens,
 * moves or takes focus. The application hides menu icons, so a badged entry
 * shows its icon regardless, and goes back to the application's default when
 * the badge clears.
 */
void ApplyAttention(QAction* action, const PlacedAction& placed, bool on) {
  const auto key = "gf_lua_attention";
  if (action->property(key).toBool() == on) return;
  action->setProperty(key, on);

  const auto& command = placed.info.command;
  const QIcon base =
      placed.info.icon.isEmpty() ? QIcon() : QIcon(placed.info.icon);
  const auto title = Title(command);
  auto tip = Tooltip(command);

  if (on) {
    const auto why = AttentionText(command);
    if (!why.isEmpty()) tip = why;
  }
  action->setToolTip(tip);
  action->setStatusTip(tip);
  action->setIcon(on ? WithBadge(base) : base);
  action->setText(title);
  action->setIconVisibleInMenu(
      on || !QCoreApplication::testAttribute(Qt::AA_DontShowIconsInMenus));
}

/// A Host action standing for one module action. Holds ids, not pointers.
auto MakeAction(const PlacedAction& placed, QObject* parent,
                const ContextFn& ctx) -> QAction* {
  auto* action = new QAction(Title(placed.info.command), parent);
  action->setToolTip(Tooltip(placed.info.command));
  action->setStatusTip(Tooltip(placed.info.command));
  if (!placed.info.icon.isEmpty()) action->setIcon(QIcon(placed.info.icon));
  action->setProperty("gf_lua_action", placed.info.id);

  QPointer<LuaModuleRuntime> runtime = placed.runtime;
  const auto id = placed.info.id;
  QObject::connect(action, &QAction::triggered, action, [runtime, id, ctx]() {
    if (runtime.isNull()) return;  // its module is gone: nothing to run
    runtime->Trigger(id, ctx());
  });
  return action;
}

void Refresh(QAction* action, const PlacedAction& placed,
             const UiContext& ctx) {
  if (placed.runtime.isNull()) {
    action->setVisible(false);
    ApplyAttention(action, placed, false);
    return;
  }
  const auto st = placed.runtime->Evaluate(placed.info.id, ctx);
  action->setVisible(st.visible);
  action->setEnabled(st.enabled);
  action->setCheckable(st.has_checked);
  if (st.has_checked) action->setChecked(st.checked);
  ApplyAttention(action, placed, st.attention);
}

/// The window a menu's shortcuts belong to: past any menus it sits in.
auto ShortcutWindow(QMenu* menu) -> QWidget* {
  QWidget* w = menu->parentWidget();
  while (w != nullptr && qobject_cast<QMenu*>(w->window()) != nullptr) {
    w = w->window()->parentWidget();
  }
  return w == nullptr ? nullptr : w->window();
}

/// Whether @p seq already does something in @p window.
auto ShortcutTaken(QWidget* window, const QKeySequence& seq) -> bool {
  const auto actions = window->findChildren<QAction*>();
  const auto by_action =
      std::any_of(actions.begin(), actions.end(), [&seq](QAction* a) {
        // A module entry in a menu only shows its sequence: not a claim on
        // it.
        if (a->shortcutContext() == Qt::WidgetShortcut &&
            a->property("gf_lua_action").isValid()) {
          return false;
        }
        return a->shortcuts().contains(seq);
      });
  if (by_action) return true;

  // The Host binds some keys without an action (the file browser's path bar
  // takes Ctrl+L), and two bindings of one key in a window run neither.
  const auto shortcuts = window->findChildren<QShortcut*>();
  return std::any_of(shortcuts.begin(), shortcuts.end(), [&seq](QShortcut* s) {
    return s->isEnabled() && s->keys().contains(seq);
  });
}

/// The window-wide action that carries a module entry's key. A binding the
/// Host makes after the check above (a file browser opened later brings its
/// own) shares the key, and Qt then runs neither: the module's gives way.
class ModuleShortcutAction : public QAction {
 public:
  using QAction::QAction;

 protected:
  auto event(QEvent* e) -> bool override {
    if (e->type() == QEvent::Shortcut &&
        static_cast<QShortcutEvent*>(e)->isAmbiguous()) {
      LOG_W() << "module action" << property("gf_lua_shortcut").toString()
              << "gives up shortcut" << shortcut().toString()
              << "which the window also uses";
      setShortcut(QKeySequence());
      return true;
    }
    return QAction::event(e);
  }
};

/// Owns a menu's module actions for one anchor.
class MenuBinder : public QObject {
 public:
  MenuBinder(QString anchor, QMenu* menu, ContextFn ctx)
      : QObject(menu),
        anchor_(std::move(anchor)),
        menu_(menu),
        ctx_(std::move(ctx)) {
    connect(
        &LuaHost::Instance(), &LuaHost::SignalChanged, this,
        [this]() { Rebuild(); }, Qt::QueuedConnection);
    connect(menu_, &QMenu::aboutToShow, this, [this]() { RefreshAll(); });
    // Badges shown on an entry before its menu was ever opened: a menu bar
    // item says nothing, but its entry is current when the menu opens on a
    // platform that does not deliver aboutToShow.
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalCommandStateChanged, this,
            [this](const QString& id) {
              for (const auto& p : placed_) {
                if (p.info.command == id) {
                  RefreshAll();
                  return;
                }
              }
            });
    Rebuild();
  }

  ~MenuBinder() override { DropShortcuts(); }

 private:
  void DropShortcuts() {
    for (auto& a : shortcuts_) delete a.data();
    shortcuts_.clear();
  }

  /**
   * @brief Give @p placed its key sequence, unless something already has it.
   *
   * The menu entry only shows the sequence; a window-wide action carries it,
   * so the key works without the menu ever opening -- and Trigger() decides
   * afresh whether the action applies, so a stale menu state never blocks it.
   */
  void BindShortcut(const PlacedAction& placed, QAction* shown) {
    if (placed.info.shortcut.isEmpty()) return;
    auto* window = ShortcutWindow(menu_);
    if (window == nullptr) return;
    const QKeySequence seq(placed.info.shortcut, QKeySequence::PortableText);
    if (ShortcutTaken(window, seq)) {
      LOG_W() << "module action" << placed.info.id << "asked for shortcut"
              << placed.info.shortcut << "which is already in use; dropped";
      return;
    }
    shown->setShortcut(seq);
    shown->setShortcutContext(Qt::WidgetShortcut);

    auto* key = new ModuleShortcutAction(window);
    key->setShortcut(seq);
    key->setShortcutContext(Qt::WindowShortcut);
    key->setProperty("gf_lua_shortcut", placed.info.id);
    QPointer<LuaModuleRuntime> runtime = placed.runtime;
    const auto id = placed.info.id;
    const auto ctx = ctx_;
    connect(key, &QAction::triggered, key, [runtime, id, ctx]() {
      if (runtime.isNull()) return;
      runtime->Trigger(id, ctx());
    });
    window->addAction(key);
    shortcuts_.append(key);
  }

  void Rebuild() {
    for (auto& a : actions_) delete a.data();
    actions_.clear();
    DropShortcuts();
    delete separator_.data();

    placed_ = LuaHost::Instance().ActionsOn(anchor_);
    if (placed_.isEmpty()) return;
    separator_ = menu_->addSeparator();
    for (const auto& p : placed_) {
      auto* action = MakeAction(p, menu_, ctx_);
      menu_->addAction(action);
      actions_.append(action);
      BindShortcut(p, action);
    }
    RefreshAll();
  }

  void RefreshAll() {
    const auto ctx = ctx_();
    for (int i = 0; i < actions_.size() && i < placed_.size(); ++i) {
      if (!actions_[i].isNull()) Refresh(actions_[i], placed_[i], ctx);
    }
  }

  QString anchor_;
  QMenu* menu_;
  ContextFn ctx_;
  QList<PlacedAction> placed_;
  QList<QPointer<QAction>> actions_;
  QList<QPointer<QAction>> shortcuts_;  ///< owned by the window, not the menu
  QPointer<QAction> separator_;
};

/// Keeps a status strip's attention segment current for some anchors.
class AttentionBinder : public QObject {
 public:
  AttentionBinder(QStringList anchors, StatusIndicatorBar* bar, ContextFn ctx)
      : QObject(bar),
        anchors_(std::move(anchors)),
        bar_(bar),
        ctx_(std::move(ctx)) {
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalCommandStateChanged, this,
            [this](const QString& /*id*/) { Refresh(); });
    connect(
        &LuaHost::Instance(), &LuaHost::SignalChanged, this,
        [this]() { Refresh(); }, Qt::QueuedConnection);
    connect(bar_, &StatusIndicatorBar::SignalAttentionClicked, this,
            [this]() { Open(); });
    if (auto* window = bar_->window(); window != bar_) {
      window->installEventFilter(this);
    }
    Refresh();
  }

 protected:
  auto eventFilter(QObject* watched, QEvent* event) -> bool override {
    if (event->type() == QEvent::WindowActivate) Refresh();
    return QObject::eventFilter(watched, event);
  }

 private:
  void Refresh() {
    items_ = LuaPlacements::AttentionOn(anchors_, ctx_());
    QStringList texts;
    for (const auto& item : items_) texts.append(item.text);
    bar_->SetAttention(DescribeAttentionIndicator(texts));
  }

  void Open() {
    Refresh();  // asked afresh: the click may come long after the badge
    if (items_.size() == 1) {
      Run(items_.front());
      return;
    }
    if (items_.isEmpty()) return;

    auto* menu = new QMenu(bar_);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    for (const auto& item : items_) {
      auto* action = menu->addAction(Title(item.command));
      action->setToolTip(item.text);
      connect(action, &QAction::triggered, this, [this, item]() { Run(item); });
    }
    auto* anchor = bar_->AttentionSegment();
    const auto below = anchor->mapToGlobal(QPoint(0, 0));
    menu->popup(QPoint(below.x(), below.y() - menu->sizeHint().height()));
  }

  void Run(const AttentionItem& item) {
    if (item.runtime.isNull()) return;  // its module is gone: nothing to run
    item.runtime->Trigger(item.action_id, ctx_());
  }

  QStringList anchors_;
  StatusIndicatorBar* bar_;
  ContextFn ctx_;
  QList<AttentionItem> items_;
};

}  // namespace

void LuaPlacements::AttachMenu(const QString& anchor, QMenu* menu,
                               ContextFn ctx) {
  if (menu == nullptr) return;
  new MenuBinder(anchor, menu, std::move(ctx));
}

auto LuaPlacements::AttentionOn(const QStringList& anchors,
                                const UiContext& ctx) -> QList<AttentionItem> {
  QList<AttentionItem> items;
  QSet<QString> seen;
  for (const auto& anchor : anchors) {
    for (const auto& p : LuaHost::Instance().ActionsOn(anchor)) {
      if (p.runtime.isNull() || seen.contains(p.info.command)) continue;
      if (!p.runtime->Evaluate(p.info.id, ctx).attention) continue;
      seen.insert(p.info.command);
      auto text = AttentionText(p.info.command);
      if (text.isEmpty()) text = Title(p.info.command);
      items.append({p.runtime, p.info.id, p.info.command, text});
    }
  }
  return items;
}

void LuaPlacements::AttachAttention(const QStringList& anchors,
                                    StatusIndicatorBar* bar, ContextFn ctx) {
  if (bar == nullptr) return;
  new AttentionBinder(anchors, bar, std::move(ctx));
}

void LuaPlacements::PopulateMenu(const QString& anchor, QMenu* menu,
                                 const ContextFn& ctx) {
  const auto placed = LuaHost::Instance().ActionsOn(anchor);
  if (menu == nullptr || placed.isEmpty()) return;
  const auto now = ctx();
  menu->addSeparator();
  for (const auto& p : placed) {
    auto* action = MakeAction(p, menu, ctx);
    Refresh(action, p, now);
    menu->addAction(action);
  }
}

void LuaPlacements::BuildButtons(const QString& anchor, QBoxLayout* layout,
                                 ContextFn ctx) {
  const auto placed = LuaHost::Instance().ActionsOn(anchor);
  if (layout == nullptr || placed.isEmpty()) return;
  const auto now = ctx();

  // One button per category; a category with several actions is a button
  // with a menu, the way the key details dialog always showed them. An action
  // without a category is a button of its own: grouped, they all sat behind
  // a button titled after whichever came first.
  QMap<QString, QList<PlacedAction>> by_category;
  QStringList order;
  QSet<QString> uncategorized;
  for (const auto& p : placed) {
    auto category = Category(p.info.command);
    if (category.isEmpty()) {
      category = QChar(u'\0') + p.info.id;  // no category text starts so
      uncategorized.insert(category);
    }
    if (!by_category.contains(category)) order.append(category);
    by_category[category].append(p);
  }

  for (const auto& category : order) {
    const auto& group = by_category[category];
    auto* button = new QPushButton();
    if (uncategorized.contains(category)) {
      auto* action = MakeAction(group.first(), button, ctx);
      Refresh(action, group.first(), now);
      button->setText(action->text());
      button->setToolTip(action->toolTip());
      button->setEnabled(action->isEnabled());
      // Hidden or left alone, never shown: the button has no parent yet,
      // and showing a parentless widget opens it as a window of its own.
      if (!action->isVisible()) button->hide();
      QObject::connect(button, &QPushButton::clicked, action,
                       &QAction::trigger);
    } else {
      button->setText(category);
      auto* menu = new QMenu(button);
      bool any = false;
      for (const auto& p : group) {
        auto* action = MakeAction(p, menu, ctx);
        Refresh(action, p, now);
        any = any || action->isVisible();
        menu->addAction(action);
      }
      button->setMenu(menu);
      if (!any) button->hide();
      QObject::connect(menu, &QMenu::aboutToShow, menu, [menu, group, ctx]() {
        const auto fresh = ctx();
        const auto actions = menu->actions();
        for (int i = 0; i < actions.size() && i < group.size(); ++i) {
          Refresh(actions[i], group[i], fresh);
        }
      });
    }
    layout->addWidget(button);
  }
}

auto LuaPlacements::FileContext(const QStringList& paths) -> UiContext {
  UiContext ctx;
  // One regular file, or nothing: a folder, or several items at once, is
  // not what a file action works on.
  if (paths.size() != 1) return ctx;
  const QFileInfo info(paths.front());
  if (!info.isFile() || !info.isReadable()) return ctx;
  ctx.file = UiFile{info.absoluteFilePath(), info.fileName(), info.size()};
  return ctx;
}

auto LuaPlacements::Workspaces() -> QList<WorkspaceItem> {
  QList<WorkspaceItem> items;
  for (const auto& p : LuaHost::Instance().ActionsOn(kWorkspaceAnchor)) {
    if (p.runtime.isNull() || p.info.disabled) continue;
    items.append({p.info.id, Title(p.info.command), p.info.icon});
  }
  return items;
}

void LuaPlacements::OpenWorkspace(const QString& id, QObject* owner,
                                  ContextFn ctx, std::function<void()> fallback,
                                  int wait_ms) {
  // Lives until the workspace opened or the wait is over; owned by @p owner,
  // so nothing runs once that is gone.
  auto* waiter = new QObject(owner);
  auto done = std::make_shared<bool>(false);
  const auto finish = [waiter, done]() {
    *done = true;
    waiter->deleteLater();
  };

  const auto try_open = [id, ctx = std::move(ctx), done, finish]() {
    if (*done) return;
    for (const auto& p : LuaHost::Instance().ActionsOn(kWorkspaceAnchor)) {
      if (p.info.id != id || p.runtime.isNull() || p.info.disabled) continue;
      finish();
      p.runtime->Trigger(id, ctx());
      return;
    }
  };

  QObject::connect(&LuaHost::Instance(), &LuaHost::SignalChanged, waiter,
                   try_open, Qt::QueuedConnection);
  QTimer::singleShot(wait_ms, waiter,
                     [done, finish, fallback = std::move(fallback)]() {
                       if (*done) return;
                       finish();
                       if (fallback) fallback();
                     });
  // Not from inside the caller: at startup that is the editor's constructor,
  // before the window that shows what the module opens is complete.
  QTimer::singleShot(0, waiter, try_open);
}

auto LuaPlacements::EditorContext(TextEdit* edit) -> UiContext {
  return PageContext(edit == nullptr ? nullptr : edit->CurTextPage());
}

void LuaPlacements::Notify(const QString& event, PlainTextEditorPage* page) {
  LuaHost::Instance().Deliver(event, PageContext(page),
                              TextEditTabWidget::DocumentIdOf(page));
}

auto LuaPlacements::KeyListContext(KeyList* list) -> UiContext {
  UiContext ctx;
  if (list == nullptr) return ctx;
  const auto channel = list->GetCurrentGpgContextChannel();
  // The keys the Host's own key actions act on: the checked ones when any
  // are checked, else the selection -- so "refresh" on a key list with ten
  // keys checked refreshes those ten, whichever row was right-clicked.
  auto keys = list->GetCheckedKeys();
  if (keys.isEmpty()) keys = list->GetSelectedKeys();
  for (const auto& key : keys) {
    if (key == nullptr) continue;
    // A key group has no fingerprint of its own to act on; say it is there
    // rather than pretend the rest is the whole target.
    if (key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP) {
      ctx.has_key_group = true;
      continue;
    }
    if (key->KeyType() != GpgAbstractKeyType::kGPG_KEY) continue;
    ctx.keys.push_back(gf::cmd::KeyRef{channel, key->ID(), key->Fingerprint(),
                                       key->IsPrivateKey()});
  }
  if (ctx.keys.size() == 1) ctx.key = ctx.keys.front();
  return ctx;
}

auto LuaPlacements::PageContext(PlainTextEditorPage* page) -> UiContext {
  UiContext ctx;
  if (page == nullptr) return ctx;

  QPointer<PlainTextEditorPage> guarded(page);
  ctx.document = UiDocument{
      TextEditTabWidget::DocumentIdOf(page), page->property("type").toString(),
      page->GetTextPage()->document()->isModified(), [guarded]() {
        return !guarded.isNull() && CachedHasOpenPgp(guarded.data());
      }};
  ctx.has_selection = page->GetTextPage()->textCursor().hasSelection();
  return ctx;
}

}  // namespace GpgFrontend::UI::Lua
