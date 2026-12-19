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

#include "shot/battle/prim/Files.h"

#include <QAction>
#include <QDir>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QMenu>
#include <QToolButton>
#include <QTreeView>

#include "shot/battle/prim/Ui.h"
#include "ui/main_window/MainWindow.h"

namespace GpgFrontend::Screenshot::Prim {

namespace {

constexpr auto kFilePageClass = "GpgFrontend::UI::FilePage";
constexpr auto kNameDialogClass = "GpgFrontend::UI::FileSystemItemNameDialog";

auto SamePath(const QString& a, const QString& b) -> bool {
  return QDir::cleanPath(QFileInfo(a).absoluteFilePath()) ==
         QDir::cleanPath(QFileInfo(b).absoluteFilePath());
}

}  // namespace

auto RunHasOwnTrash() -> bool {
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
  return false;
#else
  // The XDG Trash, under XDG_DATA_HOME, which battle runs point into their
  // own folder.
  return true;
#endif
}

FilePanel::FilePanel(Battle& b, QWidget* page, QTreeView* tree)
    : b_(&b), page_(page), tree_(tree) {}

auto FilePanel::Open(Battle& b, const QString& folder) -> FilePanel {
  auto& ctx = b.Ctx();
  QWidget* page = nullptr;
  QTreeView* tree = nullptr;
  if (!Live(ctx)) return {b, nullptr, nullptr};
  OnFileDialog(ctx, u"open-directory"_s, u"Open File"_s, folder);
  Trigger(ctx, b.Action(u"open_directory_in_file_panel"_s),
          u"open-directory"_s);
  WaitFor(
      ctx,
      [&]() {
        for (auto* candidate : b.Window()->findChildren<QWidget*>()) {
          if (!candidate->inherits(kFilePageClass) || !candidate->isVisible()) {
            continue;
          }
          auto* view = candidate->findChild<QTreeView*>(u"treeView"_s);
          auto* fs = view != nullptr
                         ? qobject_cast<QFileSystemModel*>(view->model())
                         : nullptr;
          if (fs != nullptr &&
              SamePath(fs->filePath(view->rootIndex()), folder)) {
            page = candidate;
            tree = view;
            return true;
          }
        }
        return false;
      },
      u"file-panel-on-folder"_s, [&]() { return folder; });
  return {b, page, tree};
}

auto FilePanel::model() const -> QFileSystemModel* {
  return tree_ != nullptr ? qobject_cast<QFileSystemModel*>(tree_->model())
                          : nullptr;
}

auto FilePanel::Folder() const -> QString {
  auto* fs = model();
  return fs != nullptr ? fs->filePath(tree_->rootIndex()) : QString();
}

auto FilePanel::path_of(const QString& name) const -> QString {
  return QDir(Folder()).filePath(name);
}

auto FilePanel::Lists(const QString& name) const -> bool {
  auto* fs = model();
  if (fs == nullptr) return false;
  const auto root = tree_->rootIndex();
  for (int row = 0; row < fs->rowCount(root); ++row) {
    if (fs->fileName(fs->index(row, 0, root)) == name) return true;
  }
  return false;
}

auto FilePanel::wait_listed(const QString& name, bool listed,
                            const QString& label) -> bool {
  return WaitFor(
      ctx(),
      [&]() {
        return Lists(name) == listed &&
               QFileInfo::exists(path_of(name)) == listed;
      },
      label,
      [&]() {
        return u"%1 listed=%2 on-disk=%3"_s.arg(name)
            .arg(Lists(name))
            .arg(QFileInfo::exists(path_of(name)));
      });
}

auto FilePanel::Select(const QStringList& names) -> bool {
  if (!Live(ctx()) || !IsOpen()) return false;
  for (const auto& name : names) {
    if (!wait_listed(name, true, u"listed-"_s + name)) return false;
  }
  auto* selection = tree_->selectionModel();
  selection->clearSelection();
  for (const auto& name : names) {
    const auto index = model()->index(path_of(name));
    selection->select(index,
                      QItemSelectionModel::Select | QItemSelectionModel::Rows);
    selection->setCurrentIndex(index, QItemSelectionModel::NoUpdate);
  }
  ctx().Step(u"selected"_s);
  return Expect(ctx(), selection->selectedRows().size() == names.size(),
                u"items-selected"_s, names.join(u", "_s));
}

auto FilePanel::ContextMenu(const QStringList& path, const QString& label)
    -> bool {
  if (!Live(ctx()) || !IsOpen()) return false;
  // The tree's own menu, which it opens at the pointer: its entries act on
  // the selection, as they do once a right click has made it.
  QMenu* menu = nullptr;
  for (auto* candidate :
       tree_->findChildren<QMenu*>(QString(), Qt::FindDirectChildrenOnly)) {
    // The context menu, not its New submenu, which is a child too.
    if (menu == nullptr ||
        candidate->actions().size() > menu->actions().size()) {
      menu = candidate;
    }
  }
  if (menu == nullptr) return Expect(ctx(), false, label + u"-menu"_s);
  emit menu->aboutToShow();
  auto* entry = MenuEntryIn(ctx(), menu->actions(), path, label);
  return Trigger(ctx(), entry, label);
}

void FilePanel::on_name_dialog(const QString& name, const QString& label) {
  OnForm(ctx(), label, QString::fromLatin1(kNameDialogClass),
         [this, name, label](QWidget* dialog) {
           Type(ctx(), dialog->findChild<QLineEdit*>(), name,
                label + u"-name"_s);
         });
}

auto FilePanel::OpenInEditor(const QString& name) -> bool {
  const auto tabs = b_->TabCount();
  return Select({name}) && ContextMenu({u"Open"_s}, u"open-in-editor"_s) &&
         WaitFor(
             ctx(), [&]() { return b_->TabCount() == tabs + 1; },
             u"opened-in-editor"_s, [&]() { return name; });
}

auto FilePanel::NewFolder(const QString& name) -> bool {
  if (!Live(ctx()) || !IsOpen()) return false;
  // Nothing selected: the new folder goes into the one shown.
  tree_->clearSelection();
  tree_->setCurrentIndex(tree_->rootIndex());
  on_name_dialog(name, u"new-folder"_s);
  return ContextMenu({u"New"_s, u"Folder"_s}, u"new-folder"_s) &&
         wait_listed(name, true, u"folder-made"_s) &&
         Expect(ctx(), QFileInfo(path_of(name)).isDir(), u"made-a-folder"_s);
}

auto FilePanel::Rename(const QString& from, const QString& to) -> bool {
  if (!Select({from})) return false;
  on_name_dialog(to, u"rename"_s);
  return ContextMenu({u"Rename"_s}, u"rename"_s) &&
         wait_listed(to, true, u"renamed-listed"_s) &&
         wait_listed(from, false, u"old-name-gone"_s);
}

auto FilePanel::Trash(const QString& name) -> bool {
  if (!Select({name})) return false;
  const auto own = RunHasOwnTrash();
  OnMessageBox(ctx(), u"trash-warned"_s,
               u"Move \"%1\" to Trash"_s.arg(QRegularExpression::escape(name)),
               own ? QMessageBox::Ok : QMessageBox::Cancel);
  if (!ContextMenu({u"Move to Trash"_s}, u"move-to-trash"_s)) return false;
  if (own) return wait_listed(name, false, u"trashed"_s);
  // Cancelled: nothing is moved.
  return Expect(ctx(), Lists(name) && QFileInfo::exists(path_of(name)),
                u"trash-cancelled-kept"_s, name);
}

auto FilePanel::EachFileInside(bool on) -> bool {
  if (!Live(ctx()) || !IsOpen()) return false;
  auto* options = page_->findChild<QToolButton*>(u"optionsButton"_s);
  auto* menu = options != nullptr ? options->menu() : nullptr;
  if (menu == nullptr) return Expect(ctx(), false, u"file-options-menu"_s);
  auto* entry =
      MenuEntryIn(ctx(), menu->actions(), {u"Encrypt Folders File by File"_s},
                  u"each-file-inside"_s);
  if (entry == nullptr) return false;
  if (entry->isChecked() != on) entry->trigger();
  return Expect(ctx(), entry->isChecked() == on, u"each-file-inside-set"_s);
}

}  // namespace GpgFrontend::Screenshot::Prim
