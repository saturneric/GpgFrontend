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

#include "FileTreeView.h"

#include "core/utils/AsyncUtils.h"
#include "core/utils/IOUtils.h"
#include "sdk/GFSDKUI.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/FileSystemItemNameDialog.h"
#include "ui/function/FileSystemItemRules.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/UIStyle.h"
#include "ui/lua/LuaPlacements.h"
#include "ui/widgets/FileTreeItemDelegate.h"

namespace GpgFrontend::UI {

namespace {

// How long row changes are collected before the view reacts to them. Long
// enough to swallow the burst a batch file operation produces, short enough
// that a directory populating in the background still feels live.
constexpr int kRowsRefreshCoalesceMs = 50;

/// A warning that names files: shown as plain text, so a name that looks
/// like markup is shown as the name it is rather than rendered.
auto WarnAboutFiles(QWidget* parent, const QString& title, const QString& text,
                    QMessageBox::StandardButtons buttons = QMessageBox::Ok,
                    QMessageBox::StandardButton default_button =
                        QMessageBox::NoButton) -> QMessageBox::StandardButton {
  QMessageBox box(QMessageBox::Warning, title, text, buttons, parent);
  box.setTextFormat(Qt::PlainText);
  if (default_button != QMessageBox::NoButton) {
    box.setDefaultButton(default_button);
  }
  return static_cast<QMessageBox::StandardButton>(box.exec());
}

void NotifyStatus(const QString& text, int timeout = 3000) {
  emit UISignalStation::GetInstance() -> SignalRefreshStatusBar(text, timeout);
}

}  // namespace

FileTreeView::FileTreeView(QWidget* parent)
    : QTreeView(parent), dir_model_(new QFileSystemModel(this)) {
  dir_model_->setReadOnly(false);
  dir_model_->setFilter(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot);
  dir_model_->setRootPath(QDir::homePath());
  current_path_ = dir_model_->rootPath();

  this->setModel(dir_model_);

  InitViewStyle();

  this->setColumnWidth(0, 320);
  this->sortByColumn(0, Qt::AscendingOrder);
  this->setSortingEnabled(true);

  slot_create_popup_menu();
  this->setContextMenuPolicy(Qt::CustomContextMenu);
  this->setSelectionMode(QAbstractItemView::SingleSelection);

  connect(this, &QWidget::customContextMenuRequested, this,
          &FileTreeView::slot_show_custom_context_menu);
  connect(this, &QTreeView::doubleClicked, this,
          &FileTreeView::slot_file_tree_view_item_double_clicked);
  connect(dir_model_, &QFileSystemModel::layoutChanged, this,
          &FileTreeView::slot_adjust_column_widths);
  connect(dir_model_, &QFileSystemModel::dataChanged, this,
          &FileTreeView::slot_adjust_column_widths);

  // The model fills a directory in asynchronously, so both the filter and the
  // placeholder have to be re-evaluated as rows arrive. The re-evaluation is
  // deferred rather than run inline — see schedule_rows_refresh().
  const auto refresh_rows = [this]() {
    visible_item_count_ = -1;
    schedule_rows_refresh();
  };
  connect(dir_model_, &QFileSystemModel::directoryLoaded, this, refresh_rows);
  connect(dir_model_, &QFileSystemModel::rowsInserted, this, refresh_rows);
  connect(dir_model_, &QFileSystemModel::rowsRemoved, this, refresh_rows);
  connect(dir_model_, &QFileSystemModel::layoutChanged, this,
          [this]() { visible_item_count_ = -1; });
  connect(dir_model_, &QFileSystemModel::modelReset, this,
          [this]() { visible_item_count_ = -1; });
}

void FileTreeView::schedule_rows_refresh() {
  if (rows_refresh_timer_ == nullptr) {
    rows_refresh_timer_ = new QTimer(this);
    rows_refresh_timer_->setSingleShot(true);
    rows_refresh_timer_->setInterval(kRowsRefreshCoalesceMs);

    connect(rows_refresh_timer_, &QTimer::timeout, this, [this]() {
      apply_name_filter();
      emit SignalItemCountChanged();
    });
  }

  // Restarting on every row event would starve the refresh for as long as the
  // burst lasts, so a running timer is left to fire on its own schedule.
  if (!rows_refresh_timer_->isActive()) rows_refresh_timer_->start();
}

void FileTreeView::InitViewStyle() {
  setProperty("gfFileTreeView", true);

  setItemDelegate(new FileTreeItemDelegate(this));

  setRootIsDecorated(true);
  setItemsExpandable(true);
  setExpandsOnDoubleClick(false);

  // Rows are separated by their own height and by hover and selection drawn by
  // the platform style; banding on top of that only adds noise.
  setAlternatingRowColors(false);
  setUniformRowHeights(true);
  setAnimated(false);
  setSortingEnabled(true);
  sortByColumn(0, Qt::AscendingOrder);

  setSelectionBehavior(QAbstractItemView::SelectRows);
  setSelectionMode(QAbstractItemView::SingleSelection);
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  setContextMenuPolicy(Qt::CustomContextMenu);

  setDragEnabled(true);
  setAcceptDrops(true);
  viewport()->setAcceptDrops(true);
  setDropIndicatorShown(true);

  setDragDropMode(QAbstractItemView::DragDrop);
  setDefaultDropAction(Qt::MoveAction);
  setDragDropOverwriteMode(false);

  setAllColumnsShowFocus(true);
  setMouseTracking(true);
  setIconSize(QSize(20, 20));
  setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
  setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

  header()->setStretchLastSection(false);
  header()->setHighlightSections(false);
  header()->setSectionsClickable(true);
  header()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

  // The header labels the columns, it does not compete with them.
  auto header_font = header()->font();
  header_font.setBold(false);
  header()->setFont(header_font);

  setColumnWidth(0, 360);
  setColumnWidth(1, 90);
  setColumnWidth(2, 120);
  setColumnWidth(3, 160);

  header()->setSectionResizeMode(0, QHeaderView::Interactive);
  header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
  header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
  header()->setSectionResizeMode(3, QHeaderView::Stretch);

  // The icon and its OpenPGP badge already say what kind of file this is.
  setColumnHidden(2, true);

  setStyleSheet(R"(
QTreeView[gfFileTreeView="true"] {
  outline: 0;
}
)");

  style()->unpolish(this);
  style()->polish(this);
}

void FileTreeView::SetTypeColumnVisible(bool on) { setColumnHidden(2, !on); }

void FileTreeView::setRootIndex(const QModelIndex& index) {
  visible_item_count_ = -1;
  QTreeView::setRootIndex(index);
}

auto FileTreeView::CanEnterFolder(const QFileInfo& info) -> bool {
  return info.exists() && info.isDir() && info.isReadable() &&
         info.isExecutable();
}

auto FileTreeView::GetVisibleItemCount() const -> int {
  if (dir_model_ == nullptr) return 0;

  // Counted once per change, not per paint: every repaint asks, and a big
  // folder made that a walk over every row each time.
  if (visible_item_count_ >= 0) return visible_item_count_;

  const auto root = rootIndex();
  const auto rows = dir_model_->rowCount(root);

  auto visible = 0;
  for (int row = 0; row < rows; ++row) {
    if (!isRowHidden(row, root)) ++visible;
  }

  visible_item_count_ = visible;
  return visible;
}

void FileTreeView::SlotSetNameFilter(const QString& text) {
  name_filter_ = text.trimmed();
  apply_name_filter();
  emit SignalItemCountChanged();
}

void FileTreeView::apply_name_filter() {
  if (dir_model_ == nullptr) return;

  // Hiding rows in the view rather than filtering the model keeps every index
  // the view hands out an index of dir_model_, which the whole class relies
  // on. QFileSystemModel's own name filters also only take effect once the
  // directory is repopulated, which is not the case while typing.
  const auto root = rootIndex();
  const auto rows = dir_model_->rowCount(root);

  for (int row = 0; row < rows; ++row) {
    const auto index = dir_model_->index(row, 0, root);
    if (!index.isValid()) continue;

    // Folders are filtered like files: a filter that visibly leaves every
    // folder in place reads as a filter that does not work. Leaving the
    // folder is still possible through the up button and the path bar.
    const bool visible =
        name_filter_.isEmpty() ||
        dir_model_->fileName(index).contains(name_filter_, Qt::CaseInsensitive);

    setRowHidden(row, root, !visible);
  }

  visible_item_count_ = -1;
  viewport()->update();
}

void FileTreeView::paintEvent(QPaintEvent* event) {
  QTreeView::paintEvent(event);

  if (dir_model_ == nullptr) return;
  if (GetVisibleItemCount() > 0) return;

  // The model fetches directory contents in the background, so an empty root
  // means "nothing yet" just as often as it means "nothing at all".
  if (dir_model_->canFetchMore(rootIndex())) return;

  const QFileInfo info(current_path_);
  const bool readable = current_path_.isEmpty() || CanEnterFolder(info);

  const bool filtered = readable && !name_filter_.isEmpty() &&
                        dir_model_->rowCount(rootIndex()) > 0;

  QString message;
  QString icon_name;
  if (!readable) {
    message = tr("This folder cannot be opened");
    icon_name = u"dialog-warning"_s;
  } else if (filtered) {
    message = tr("No file matches \"%1\"").arg(name_filter_);
    icon_name = u"edit-find"_s;
  } else {
    message = tr("This folder is empty");
    icon_name = u"folder"_s;
  }

  QPainter painter(viewport());
  painter.setRenderHint(QPainter::Antialiasing, true);

  const auto icon = QIcon::fromTheme(icon_name, QIcon(":/icons/folder.png"));

  constexpr int kIconSide = 48;
  constexpr int kIconTextGap = 12;

  const auto text_height = fontMetrics().height();
  const auto block_height = kIconSide + kIconTextGap + text_height;
  const auto top = viewport()->rect().center().y() - (block_height / 2);

  const auto pixmap = icon.pixmap(kIconSide, kIconSide, QIcon::Disabled);
  painter.setOpacity(0.45);
  painter.drawPixmap(viewport()->rect().center().x() - (kIconSide / 2), top,
                     pixmap);
  painter.setOpacity(1.0);

  painter.setPen(MutedTextColor(palette()));
  painter.drawText(
      QRect(viewport()->rect().left(), top + kIconSide + kIconTextGap,
            viewport()->rect().width(), text_height),
      Qt::AlignHCenter | Qt::AlignTop, message);
}

void FileTreeView::selectionChanged(const QItemSelection& selected,
                                    const QItemSelection& deselected) {
  QTreeView::selectionChanged(selected, deselected);
  sync_selected_paths_from_selection();
}

void FileTreeView::SlotGoPath(const QString& target_path) {
  if (target_path.isEmpty()) {
    current_path_.clear();
    dir_model_->setRootPath("");
    setRootIndex(dir_model_->index(""));
    slot_adjust_column_widths();
    emit SignalPathChanged(current_path_);
    return;
  }

  const QFileInfo file_info(target_path);

  if (!CanEnterFolder(file_info)) {
    LOG_W() << "invalid or inaccessible path:" << target_path;
    return;
  }

  current_path_ = file_info.absoluteFilePath();
  dir_model_->setRootPath(current_path_);
  setRootIndex(dir_model_->index(current_path_));
  clearSelection();

  slot_adjust_column_widths();
  emit SignalPathChanged(current_path_);
}
void FileTreeView::slot_file_tree_view_item_double_clicked(
    const QModelIndex& index) {
  if (!index.isValid()) return;

  const QFileInfo file_info(dir_model_->fileInfo(index).absoluteFilePath());

  if (file_info.isFile()) {
    if (file_info.isReadable()) {
      emit SignalOpenFile(file_info.absoluteFilePath());
    } else {
      QMessageBox::warning(this, tr("Unable to Open File"),
                           tr("The file cannot be read."));
    }
    return;
  }

  if (file_info.isDir()) {
    if (CanEnterFolder(file_info)) {
      SlotGoPath(file_info.absoluteFilePath());
    } else {
      QMessageBox::warning(
          this, tr("Unable to Open Folder"),
          tr("The folder cannot be opened. Please check permissions."));
    }
  }
}

void FileTreeView::SlotUpLevel() {
  if (current_path_.isEmpty()) {
    LOG_D() << "current path is empty, ignoring ...";
    return;
  }

  QFileInfo info(current_path_);
  QString target_path = info.absoluteFilePath();
  QDir parent_dir(target_path);

  target_path.clear();
  if (parent_dir.cdUp()) {
    target_path = parent_dir.absolutePath();
  }

  this->SlotGoPath(target_path);
}

auto FileTreeView::GetCurrentPath() -> QString { return current_path_; }

void FileTreeView::SlotShowSystemFile(bool on) {
  auto filters = on ? dir_model_->filter() | QDir::System
                    : dir_model_->filter() & ~QDir::System;
  dir_model_->setFilter(filters);
  dir_model_->setRootPath(current_path_);
}

void FileTreeView::SlotShowHiddenFile(bool on) {
  auto filters = on ? dir_model_->filter() | QDir::Hidden
                    : dir_model_->filter() & ~QDir::Hidden;
  dir_model_->setFilter(filters);
  dir_model_->setRootPath(current_path_);
}

auto FileTreeView::GetSelectedPaths() -> QStringList { return selected_paths_; }

auto FileTreeView::SlotDeleteSelectedItem() -> void {
  const auto paths = GetSelectedPaths();
  if (paths.isEmpty()) return;

  const auto ret = WarnAboutFiles(
      this, tr("Move to Trash"),
      paths.size() == 1
          ? tr("Move \"%1\" to Trash?").arg(QFileInfo(paths.front()).fileName())
          : tr("Move %n selected item(s) to Trash?", "",
               static_cast<int>(paths.size())),
      QMessageBox::Ok | QMessageBox::Cancel, QMessageBox::Cancel);

  if (ret == QMessageBox::Cancel) return;

  QStringList failed_paths;
  QStringList trashed_paths;

  for (const auto& path : paths) {
    if (path.isEmpty() || !QFileInfo::exists(path)) continue;

    if (QFile::moveToTrash(path)) {
      trashed_paths.append(path);
    } else {
      failed_paths.append(path);
    }
  }

  SlotGoPath(current_path_);

  if (!failed_paths.isEmpty()) {
    WarnAboutFiles(this, tr("Unable to Move to Trash"),
                   failed_paths.size() == 1
                       ? tr("The item \"%1\" could not be moved to Trash.")
                             .arg(QFileInfo(failed_paths.front()).fileName())
                       : tr("%n item(s) could not be moved to Trash.", "",
                            static_cast<int>(failed_paths.size())));
  }

  if (!trashed_paths.isEmpty()) {
    NotifyStatus(tr("Moved %n item(s) to Trash.", "",
                    static_cast<int>(trashed_paths.size())));
  }
}

void FileTreeView::SlotMkdir() {
  clearSelection();
  setCurrentIndex(rootIndex());
  SlotMkdirBelowAtSelectedItem();
}

void FileTreeView::SlotMkdirBelowAtSelectedItem() {
  const auto target_dir = current_target_directory_path();
  if (target_dir.isEmpty()) return;

  FileSystemItemNameDialog dialog(FileSystemItemNameDialog::ItemType::kFOLDER,
                                  target_dir, this);

  if (dialog.exec() != QDialog::Accepted) return;

  const auto new_name = dialog.GetName();

  const auto parent_index = dir_model_->index(target_dir);
  if (!parent_index.isValid()) {
    QMessageBox::warning(this, tr("Unable to Create Folder"),
                         tr("The target folder is not available."));
    return;
  }

  const auto new_index = dir_model_->mkdir(parent_index, new_name);
  if (!new_index.isValid()) {
    QMessageBox::warning(
        this, tr("Unable to Create Folder"),
        tr("The folder could not be created. Please check permissions."));
    return;
  }

  setCurrentIndex(new_index);
  selectionModel()->select(new_index, QItemSelectionModel::ClearAndSelect |
                                          QItemSelectionModel::Rows);
  scrollTo(new_index, QAbstractItemView::PositionAtCenter);
  NotifyStatus(tr("Created folder: %1").arg(new_name));
}

void FileTreeView::SlotTouch() {
  clearSelection();
  setCurrentIndex(rootIndex());
  SlotTouchBelowAtSelectedItem();
}

void FileTreeView::SlotTouchBelowAtSelectedItem() {
  const auto target_dir = current_target_directory_path();
  if (target_dir.isEmpty()) return;

  FileSystemItemNameDialog dialog(FileSystemItemNameDialog::ItemType::kFILE,
                                  target_dir, this);

  if (dialog.exec() != QDialog::Accepted) return;

  QFile new_file(dialog.GetPath());
  if (!new_file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
    QMessageBox::warning(
        this, tr("Unable to Create File"),
        tr("The file could not be created. Please check permissions."));
    return;
  }

  new_file.close();

  const auto index = dir_model_->index(dialog.GetPath());
  if (index.isValid()) {
    setCurrentIndex(index);
    selectionModel()->select(
        index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    scrollTo(index, QAbstractItemView::PositionAtCenter);
  }
  NotifyStatus(
      tr("Created file: %1").arg(QFileInfo(dialog.GetPath()).fileName()));
}

void FileTreeView::keyPressEvent(QKeyEvent* event) {
  if (event->key() == Qt::Key_Backspace) {
    SlotUpLevel();
    event->accept();
    return;
  }

  if (event->key() == Qt::Key_F2) {
    SlotRenameSelectedItem();
    event->accept();
    return;
  }

  if (event->key() == Qt::Key_Delete) {
    SlotDeleteSelectedItem();
    event->accept();
    return;
  }

  if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) &&
      currentIndex().isValid()) {
    slot_file_tree_view_item_double_clicked(currentIndex());
    event->accept();
    return;
  }

  QTreeView::keyPressEvent(event);
}

void FileTreeView::SlotOpenSelectedItemBySystemApplication() {
  if (selected_paths_.size() != 1) return;

  const auto selected_path = selected_paths_.front();
  if (!QFileInfo::exists(selected_path)) return;

  QDesktopServices::openUrl(QUrl::fromLocalFile(selected_path));
}

void FileTreeView::SlotRenameSelectedItem() {
  if (selected_paths_.size() != 1) return;

  const auto selected_path = selected_paths_.front();
  const QFileInfo file_info(selected_path);
  const auto old_name = file_info.fileName();

  // the dialog applies the same name rules the create path uses, and will not
  // hand back a name that cannot be used.
  FileSystemItemNameDialog dialog(selected_path, this);
  if (dialog.exec() != QDialog::Accepted) return;

  const auto new_name = dialog.GetName();
  const auto new_name_path = dialog.GetPath();

  if (!QDir().rename(file_info.absoluteFilePath(), new_name_path)) {
    QMessageBox::warning(this, tr("Unable to Rename"),
                         tr("The file or folder could not be renamed."));
    return;
  }

  refresh_current_path_and_select_paths({new_name_path});

  NotifyStatus(tr(R"(Renamed "%1" to "%2".)").arg(old_name, new_name));
}

auto FileTreeView::GetMousePointGlobal(const QPoint& point) -> QPoint {
  return this->viewport()->mapToGlobal(point);
}

void FileTreeView::slot_create_popup_menu() {
  popup_menu_ = new QMenu(this);
  // Without this, Qt silently discards every action tooltip set below.
  popup_menu_->setToolTipsVisible(true);

  action_open_file_ =
      new QAction(QIcon::fromTheme(u"document-open"_s), tr("Open"), this);
  action_open_file_->setToolTip(
      tr("Open the file in a GpgFrontend editor tab (Enter)."));
  connect(action_open_file_, &QAction::triggered, this, [this](bool) {
    for (const auto& path : GetSelectedPaths()) emit SignalOpenFile(path);
  });

  action_open_with_system_default_application_ =
      new QAction(QIcon::fromTheme(u"system-run"_s),
                  tr("Open with Default Application"), this);
  action_open_with_system_default_application_->setToolTip(
      tr("Hand the item to the application your system uses for it."));
  connect(action_open_with_system_default_application_, &QAction::triggered,
          this, &FileTreeView::SlotOpenSelectedItemBySystemApplication);

  action_rename_file_ =
      new QAction(QIcon::fromTheme(u"edit-rename"_s), tr("Rename"), this);
  action_rename_file_->setToolTip(tr("Give the item a new name (F2)."));
  connect(action_rename_file_, &QAction::triggered, this,
          &FileTreeView::SlotRenameSelectedItem);

  action_delete_file_ =
      new QAction(QIcon::fromTheme(u"user-trash"_s), tr("Move to Trash"), this);
  action_delete_file_->setToolTip(
      tr("Move the selected items to the system Trash, where they can still "
         "be recovered (Delete)."));
  connect(action_delete_file_, &QAction::triggered, this,
          &FileTreeView::SlotDeleteSelectedItem);

  action_calculate_hash_ = new QAction(
      QIcon::fromTheme(u"document-properties"_s), tr("Calculate Hash"), this);
  action_calculate_hash_->setToolTip(
      tr("Compute checksums of the file and show them on the information "
         "board, to compare it against a published value."));
  connect(action_calculate_hash_, &QAction::triggered, this,
          &FileTreeView::slot_calculate_hash);

  action_make_directory_ =
      new QAction(QIcon::fromTheme(u"folder-new"_s), tr("Folder"), this);
  action_make_directory_->setToolTip(
      tr("Create a new folder inside the selected folder."));
  connect(action_make_directory_, &QAction::triggered, this,
          &FileTreeView::SlotMkdirBelowAtSelectedItem);

  action_create_empty_file_ =
      new QAction(QIcon::fromTheme(u"document-new"_s), tr("Empty File"), this);
  action_create_empty_file_->setToolTip(
      tr("Create an empty file inside the selected folder."));
  connect(action_create_empty_file_, &QAction::triggered, this,
          &FileTreeView::SlotTouchBelowAtSelectedItem);

  action_compress_files_ = new QAction(QIcon::fromTheme(u"archive-insert"_s),
                                       tr("Compress..."), this);
  action_compress_files_->setVisible(false);

  action_copy_path_ =
      new QAction(QIcon::fromTheme(u"edit-copy"_s), tr("Copy Path"), this);
  action_copy_path_->setToolTip(
      tr("Copy the full path of the selected items to the clipboard."));
  connect(action_copy_path_, &QAction::triggered, this,
          &FileTreeView::SlotCopyPath);

  action_refresh_ =
      new QAction(QIcon::fromTheme(u"view-refresh"_s), tr("Refresh"), this);
  action_refresh_->setToolTip(tr("Read this folder from disk again."));
  connect(action_refresh_, &QAction::triggered, this,
          &FileTreeView::SlotRefresh);

  new_item_action_menu_ = new QMenu(tr("New"), this);
  new_item_action_menu_->setToolTipsVisible(true);
  new_item_action_menu_->setToolTip(
      tr("Create a new item in the current folder."));
  new_item_action_menu_->setIcon(QIcon::fromTheme(u"list-add"_s));
  new_item_action_menu_->addAction(action_create_empty_file_);
  new_item_action_menu_->addAction(action_make_directory_);

  popup_menu_->addAction(action_open_file_);
  popup_menu_->addAction(action_open_with_system_default_application_);
  popup_menu_->addSeparator();

  popup_menu_->addMenu(new_item_action_menu_);
  popup_menu_->addSeparator();

  popup_menu_->addAction(action_rename_file_);
  popup_menu_->addAction(action_delete_file_);
  popup_menu_->addAction(action_copy_path_);
  popup_menu_->addSeparator();

  popup_menu_->addAction(action_refresh_);
  popup_menu_->addAction(action_compress_files_);
  popup_menu_->addAction(action_calculate_hash_);

  // What modules offer for a file, after the Host's own entries. Asked when
  // the menu opens, by which time the right-clicked row is the selection.
  Lua::LuaPlacements::AttachMenu(u"file.context"_s, popup_menu_,
                                 [this]() { return file_context(); });
}

auto FileTreeView::file_context() -> Lua::UiContext {
  return Lua::LuaPlacements::FileContext(
      popup_paths_.has_value() ? *popup_paths_ : GetSelectedPaths());
}

void FileTreeView::exec_popup_menu(const QPoint& point) {
  // A chosen entry runs before exec() returns, so it still sees these.
  popup_paths_ = GetSelectedPaths();
  popup_menu_->exec(GetMousePointGlobal(point));
  popup_paths_.reset();
}

void FileTreeView::slot_show_custom_context_menu(const QPoint& point) {
  const auto index = indexAt(point);

  if (index.isValid()) {
    if (!selectionModel()->isSelected(index)) {
      selectionModel()->select(index, QItemSelectionModel::ClearAndSelect |
                                          QItemSelectionModel::Rows);
      setCurrentIndex(index);
    }
  } else {
    clearSelection();
  }

  const auto select_paths = GetSelectedPaths();

  QFileInfo file_info;
  bool has_target = false;

  if (index.isValid()) {
    file_info = dir_model_->fileInfo(index);
    has_target = file_info.exists();
  } else if (select_paths.size() == 1) {
    file_info = QFileInfo(select_paths.front());
    has_target = file_info.exists();
  }

  action_open_file_->setEnabled(false);
  action_open_with_system_default_application_->setEnabled(false);
  action_rename_file_->setEnabled(false);
  action_delete_file_->setEnabled(false);
  action_calculate_hash_->setEnabled(false);
  action_make_directory_->setEnabled(false);
  action_create_empty_file_->setEnabled(false);
  action_copy_path_->setEnabled(false);
  action_refresh_->setEnabled(true);

  const QFileInfo current_dir_info(current_path_);
  const bool current_dir_writable = current_dir_info.exists() &&
                                    current_dir_info.isDir() &&
                                    current_dir_info.isWritable();

  if (!has_target) {
    action_make_directory_->setEnabled(current_dir_writable);
    action_create_empty_file_->setEnabled(current_dir_writable);
    action_refresh_->setEnabled(true);
    exec_popup_menu(point);
    return;
  }

  const bool single_selection = select_paths.size() <= 1;

  // SlotRenameSelectedItem() needs exactly one selected path, so anything
  // looser leaves the action enabled but inert.
  const bool exactly_one_selection = select_paths.size() == 1;

  action_copy_path_->setEnabled(!select_paths.isEmpty());
  action_open_file_->setEnabled(file_info.isFile() && file_info.isReadable());
  action_open_with_system_default_application_->setEnabled(file_info.exists() &&
                                                           single_selection);
  action_rename_file_->setEnabled(
      exactly_one_selection && file_info.exists() &&
      QFileInfo(file_info.absolutePath()).isWritable());
  action_delete_file_->setEnabled(
      !select_paths.isEmpty() &&
      std::all_of(
          select_paths.cbegin(), select_paths.cend(), [](const QString& path) {
            const QFileInfo info(path);
            return info.exists() && QFileInfo(info.absolutePath()).isWritable();
          }));

  const bool target_dir_writable =
      file_info.isDir() && file_info.exists() && file_info.isWritable();

  action_make_directory_->setEnabled(target_dir_writable);
  action_create_empty_file_->setEnabled(target_dir_writable);

  action_calculate_hash_->setEnabled(file_info.isFile() &&
                                     file_info.isReadable());

  exec_popup_menu(point);
}

void FileTreeView::slot_calculate_hash() {
  if (GetSelectedPaths().empty()) return;
  auto selected_path = GetSelectedPaths().front();

  // A large image takes long to hash: Cancel stops it before the next read,
  // and a stopped hash reports nothing.
  auto stop = std::make_shared<std::atomic_bool>(false);
  GpgOperaHelper::WaitForOpera(
      this->parentWidget(), tr("Calculating"),
      [=](const OperaWaitingHd& hd) {
        RunOperaAsync(
            [=](const DataObjectPtr& data_object) {
              // Hash the file once and carry the structured fields across the
              // async boundary; the card and the report text are both derived
              // from them, so the Info Board never parses formatted text.
              data_object->Swap(
                  {CalculateFileHashInfo(selected_path, stop.get())});
              return 0;
            },
            [hd, selected_path](int rtn, const DataObjectPtr& data_object) {
              hd();
              using HashFields = QList<QPair<QString, QString>>;
              if (rtn < 0 || !data_object->Check<HashFields>()) {
                return;
              }
              auto fields = ExtractParams<HashFields>(data_object, 0);
              if (fields.isEmpty()) return;

              InfoBoardCard card;
              card.title = tr("File Hash Information");
              card.status = InfoBoardStatus::kINFO_ERROR_OK;
              // Digests: shown in the monospaced face.
              for (const auto& field : fields) {
                card.AddField(field.first, field.second,
                              {{}, true, InfoBoardFieldGroup::kDETAIL});
              }
              card.kind = InfoBoardCardKind::kFILE_HASH;
              card.source = {
                  InfoBoardSource::kFILE, u"file:0:"_s + selected_path,
                  QFileInfo(selected_path).fileName(), selected_path};

              QList<InfoBoardCard> cards;
              cards.append(card);

              emit UISignalStation::GetInstance()
                  -> SignalRefreshInfoBoardCards(
                      FormatFileHashInfo(fields),
                      InfoBoardStatus::kINFO_ERROR_OK, cards, card.title, {},
                      {}, {});
            },
            "calculate_file_hash");
      },
      [stop]() { *stop = true; });
}

void FileTreeView::mousePressEvent(QMouseEvent* event) {
  auto pos = event->position().toPoint();

  if (!indexAt(pos).isValid() && event->button() == Qt::LeftButton) {
    clearSelection();
    setCurrentIndex(QModelIndex());
  }

  QTreeView::mousePressEvent(event);
}

void FileTreeView::slot_adjust_column_widths() {
  if (dir_model_ == nullptr) return;

  for (int i = 1; i < dir_model_->columnCount(); ++i) {
    if (isColumnHidden(i)) continue;
    resizeColumnToContents(i);
  }

  if (columnWidth(0) < 280) {
    setColumnWidth(0, 320);
  }
}

void FileTreeView::SlotSwitchBatchMode(bool batch) {
  setSelectionMode(batch ? QAbstractItemView::ExtendedSelection
                         : QAbstractItemView::SingleSelection);
  selectionModel()->clearSelection();

  setToolTip(batch ? tr("Batch mode is enabled. Use Ctrl or Shift to select "
                        "multiple items.")
                   : QString());
}

void FileTreeView::SetPath(const QString& target_path) {
  LOG_D() << "try to open target path:" << target_path;

  const QFileInfo input_info(target_path);

  QString effective_path;
  QString file_to_select;

  if (input_info.exists()) {
    if (input_info.isFile()) {
      effective_path = input_info.absolutePath();
      file_to_select = input_info.absoluteFilePath();
    } else {
      effective_path = input_info.absoluteFilePath();
    }
  } else {
    effective_path = QDir::currentPath();
  }

  LOG_D() << "effective path:" << effective_path;

  const QFileInfo effective_info(effective_path);
  if (!effective_info.exists() || !effective_info.isDir()) {
    LOG_W() << "invalid path, fallback to current dir.";
    effective_path = QDir::currentPath();
  }

  dir_model_->setRootPath(effective_path);
  current_path_ = dir_model_->rootPath();

  const auto root_index = dir_model_->index(current_path_);
  if (!root_index.isValid()) {
    LOG_W() << "invalid root index:" << current_path_;
    return;
  }

  setRootIndex(root_index);
  emit SignalPathChanged(current_path_);

  if (!file_to_select.isEmpty()) {
    QPointer<FileTreeView> self(this);
    QTimer::singleShot(200, this, [self, file_to_select]() {
      if (self == nullptr) return;

      const auto index = self->dir_model_->index(file_to_select);
      if (!index.isValid()) return;

      self->setCurrentIndex(index);
      self->scrollTo(index, QAbstractItemView::PositionAtCenter);
      self->selectionModel()->select(
          index,
          QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    });
  }
}

auto FileTreeView::current_target_directory_path() const -> QString {
  auto index = currentIndex();

  if (!index.isValid()) {
    return current_path_;
  }

  const auto info = dir_model_->fileInfo(index);
  if (info.isDir()) {
    return info.absoluteFilePath();
  }

  return info.absolutePath();
}

namespace {

/// Files carried by content, from a drag started in this application: a
/// message dragged out of the Mailbox, say. From anywhere else, nothing.
auto CarriesNamedFiles(const QDropEvent* event) -> bool {
  return event->source() != nullptr &&
         event->mimeData()->hasFormat(QStringLiteral(GF_UI_MIME_NAMED_FILES));
}

}  // namespace

void FileTreeView::dragEnterEvent(QDragEnterEvent* event) {
  if (CarriesNamedFiles(event)) {
    event->setDropAction(Qt::CopyAction);
    event->accept();
    return;
  }
  if (!event->mimeData()->hasUrls()) {
    event->ignore();
    return;
  }

  if (event->source() == this) {
    event->setDropAction(Qt::MoveAction);
  } else {
    event->setDropAction(Qt::CopyAction);
  }

  event->accept();
}

void FileTreeView::dragMoveEvent(QDragMoveEvent* event) {
  if (!event->mimeData()->hasUrls() && !CarriesNamedFiles(event)) {
    event->ignore();
    return;
  }

  auto pos = event->position().toPoint();

  const auto target_dir = get_drop_target_directory(pos);

  if (target_dir.isEmpty() || !QFileInfo(target_dir).isWritable()) {
    event->ignore();
    return;
  }

  event->setDropAction(event->source() == this ? Qt::MoveAction
                                               : Qt::CopyAction);
  event->accept();
}

auto FileTreeView::get_drop_target_directory(const QPoint& pos) const
    -> QString {
  const auto index = indexAt(pos);

  if (!index.isValid()) {
    return current_path_;
  }

  const auto info = dir_model_->fileInfo(index);

  if (info.isDir()) {
    return info.absoluteFilePath();
  }

  if (info.isFile()) {
    return info.absolutePath();
  }

  return current_path_;
}

auto FileTreeView::move_path_to_directory(const QString& source_path,
                                          const QString& target_dir) -> bool {
  const QFileInfo source_info(source_path);
  const QFileInfo target_info(target_dir);

  if (!source_info.exists() || !target_info.exists() || !target_info.isDir()) {
    return false;
  }

  if (!target_info.isWritable()) {
    return false;
  }

  if (IsMoveIntoItselfOrChild(source_path, target_dir, source_info.isDir())) {
    return false;
  }

  const auto source_abs_path = source_info.absoluteFilePath();
  const auto target_path =
      QDir(target_dir).absoluteFilePath(source_info.fileName());

  if (QDir::cleanPath(source_abs_path) == QDir::cleanPath(target_path)) {
    return true;
  }

  if (QFileInfo::exists(target_path)) {
    WarnAboutFiles(
        this, tr("Move Failed"),
        tr("A file or folder named \"%1\" already exists in the target folder.")
            .arg(source_info.fileName()));
    return false;
  }

  if (!QDir().rename(source_abs_path, target_path)) {
    WarnAboutFiles(
        this, tr("Move Failed"),
        tr("Unable to move \"%1\".\n\nThe target may be on another volume, or "
           "you may not have sufficient permissions.")
            .arg(source_info.fileName()));
    return false;
  }

  return true;
}

void FileTreeView::dropEvent(QDropEvent* event) {
  if (!event->mimeData()->hasUrls() && CarriesNamedFiles(event)) {
    drop_named_files(event);
    return;
  }
  if (!event->mimeData()->hasUrls()) {
    event->ignore();
    return;
  }

  const bool internal_drag = event->source() == this;
  const auto operation = internal_drag ? Qt::MoveAction : Qt::CopyAction;
  auto pos = event->position().toPoint();

  const auto target_dir = get_drop_target_directory(pos);
  if (target_dir.isEmpty()) {
    event->ignore();
    return;
  }

  const QFileInfo target_info(target_dir);
  if (!target_info.exists() || !target_info.isDir() ||
      !target_info.isWritable()) {
    QMessageBox::warning(this,
                         internal_drag ? tr("Move Failed") : tr("Copy Failed"),
                         tr("The target folder is not writable."));
    event->ignore();
    return;
  }

  QStringList source_paths;
  for (const auto& url : event->mimeData()->urls()) {
    if (!url.isLocalFile()) continue;

    const auto path = url.toLocalFile();
    if (path.isEmpty()) continue;

    source_paths.append(path);
  }

  source_paths.removeDuplicates();

  if (source_paths.isEmpty()) {
    event->ignore();
    return;
  }

  if (IsSameDirectoryOperation(source_paths, target_dir)) {
    NotifyStatus(tr("The source and target folder are the same."), 2000);
    event->ignore();
    return;
  }

  for (const auto& source_path : source_paths) {
    const QFileInfo source_info(source_path);

    if (!source_info.exists()) {
      continue;
    }

    // dropping an item on itself, or into its own subtree, changes nothing on
    // disk. That is almost always a drag being let go of rather than aimed, so
    // it gets a status line instead of a dialog to dismiss.
    if ((internal_drag || source_info.isDir()) &&
        IsMoveIntoItselfOrChild(source_path, target_dir, source_info.isDir())) {
      const auto dropped_on_itself =
          QDir::cleanPath(QFileInfo(target_dir).absoluteFilePath()) ==
          QDir::cleanPath(source_info.absoluteFilePath());

      NotifyStatus(
          dropped_on_itself
              ? tr("The source and target folder are the same.")
              : tr("Cannot put \"%1\" into itself or one of its subfolders.")
                    .arg(source_info.fileName()),
          2000);
      event->ignore();
      return;
    }
  }

  QMessageBox box(this);
  box.setIcon(QMessageBox::Question);

  const auto source_count = static_cast<int>(source_paths.size());
  if (internal_drag) {
    box.setWindowTitle(tr("Move Items"));
    box.setText(
        source_paths.size() == 1
            ? tr(R"(Move "%1" to "%2"?)")
                  .arg(QFileInfo(source_paths.front()).fileName(), target_dir)
            : tr("Move %n item(s) to \"%1\"?", "", source_count)
                  .arg(target_dir));
  } else {
    box.setWindowTitle(tr("Copy Items"));
    box.setText(
        source_paths.size() == 1
            ? tr(R"(Copy "%1" to "%2"?)")
                  .arg(QFileInfo(source_paths.front()).fileName(), target_dir)
            : tr("Copy %n item(s) to \"%1\"?", "", source_count)
                  .arg(target_dir));
  }

  auto* confirm_button = box.addButton(internal_drag ? tr("Move") : tr("Copy"),
                                       QMessageBox::AcceptRole);
  box.addButton(QMessageBox::Cancel);
  box.exec();

  if (box.clickedButton() != confirm_button) {
    event->ignore();
    return;
  }

  QStringList result_paths;
  bool all_ok = true;

  if (internal_drag) {
    for (const auto& source_path : source_paths) {
      if (!move_path_to_directory(source_path, target_dir)) {
        all_ok = false;
        continue;
      }
      result_paths.append(
          QDir(target_dir).absoluteFilePath(QFileInfo(source_path).fileName()));
    }
  } else {
    // Off the GUI thread: a large folder used to be copied inside dropEvent,
    // with the window frozen until it was done.
    // A folder dropped by mistake can be large: Cancel stops the copy before
    // the next file.
    struct CopyOutcome {
      QStringList copied;
      QStringList errors;
      std::atomic_bool stop{false};
    };
    auto outcome = std::make_shared<CopyOutcome>();
    GpgOperaHelper::WaitForOpera(
        this, tr("Copying"),
        [outcome, source_paths, target_dir](const OperaWaitingHd& hd) {
          RunOperaAsync(
              [outcome, source_paths,
               target_dir](const DataObjectPtr&) -> GFOperaStatus {
                for (const auto& source_path : source_paths) {
                  if (CopyIntoDirectory(source_path, target_dir,
                                        outcome->errors, 0, &outcome->stop)) {
                    outcome->copied.append(
                        QDir(target_dir)
                            .absoluteFilePath(
                                QFileInfo(source_path).fileName()));
                  }
                }
                return 0;
              },
              [hd](GFOperaStatus, const DataObjectPtr&) { hd(); },
              "file_panel_copy");
        },
        [outcome]() { outcome->stop = true; });
    result_paths = outcome->copied;
    if (outcome->stop) {
      outcome->errors.prepend(
          tr("The copy was stopped. What was copied stays in the folder."));
    }
    all_ok = outcome->errors.isEmpty();
    if (!all_ok) {
      // One report for the whole drop, naming what went wrong; it used to be
      // a dialog per failure, or nothing at all.
      auto shown = outcome->errors.mid(0, 10);
      if (outcome->errors.size() > shown.size()) {
        const auto more =
            static_cast<int>(outcome->errors.size() - shown.size());
        shown.append(tr("... and %n more.", "", more));
      }
      WarnAboutFiles(this, tr("Copy Partially Completed"),
                     shown.join(QChar::LineFeed));
    }
  }

  refresh_current_path_and_select_paths(result_paths);

  event->setDropAction(operation);
  event->accept();

  if (!result_paths.isEmpty()) {
    const auto moved = static_cast<int>(result_paths.size());
    NotifyStatus(internal_drag ? tr("Moved %n item(s).", "", moved)
                               : tr("Copied %n item(s).", "", moved));
  }

  if (!all_ok && internal_drag) {
    QMessageBox::warning(
        this, tr("Move Partially Completed"),
        tr("Some items could not be moved. Please check permissions or "
           "whether the target is on another volume."));
  }
}

void FileTreeView::drop_named_files(QDropEvent* event) {
  const auto target_dir =
      get_drop_target_directory(event->position().toPoint());
  const QFileInfo target_info(target_dir);
  if (target_dir.isEmpty() || !target_info.isDir() ||
      !target_info.isWritable()) {
    QMessageBox::warning(this, tr("Copy Failed"),
                         tr("The target folder is not writable."));
    event->ignore();
    return;
  }

  const auto files = DecodeNamedFiles(
      event->mimeData()->data(QStringLiteral(GF_UI_MIME_NAMED_FILES)));
  if (files.isEmpty()) {
    event->ignore();
    return;
  }

  // Dropped on purpose, and nothing is replaced: a taken name gets a number.
  QStringList written;
  QStringList errors;
  for (const auto& file : files) {
    const auto path = WriteNamedFile(file, target_dir, errors);
    if (!path.isEmpty()) written.append(path);
  }
  if (!errors.isEmpty()) {
    WarnAboutFiles(this, tr("Copy Partially Completed"),
                   errors.join(QChar::LineFeed));
  }

  refresh_current_path_and_select_paths(written);
  event->setDropAction(Qt::CopyAction);
  event->accept();
  if (!written.isEmpty()) {
    NotifyStatus(tr("Saved %n file(s).", "", static_cast<int>(written.size())));
  }
}

void FileTreeView::SlotCopyPath() {
  const auto paths = GetSelectedPaths();
  if (paths.isEmpty()) return;

  QGuiApplication::clipboard()->setText(paths.join(QChar::LineFeed));

  const auto count = static_cast<int>(paths.size());
  emit UISignalStation::GetInstance() -> SignalRefreshStatusBar(
      count == 1 ? tr("Path copied to clipboard.")
                 : tr("%n path(s) copied to clipboard.", "", count),
      2000);
}

void FileTreeView::SlotRefresh() {
  if (current_path_.isEmpty()) {
    dir_model_->setRootPath(QString());
    setRootIndex(dir_model_->index(QString()));
    slot_adjust_column_widths();

    emit UISignalStation::GetInstance()
        -> SignalRefreshStatusBar(tr("File list refreshed."), 1500);
    return;
  }

  const QFileInfo info(current_path_);
  if (!CanEnterFolder(info)) {
    QMessageBox::warning(
        this, tr("Unable to Refresh"),
        tr("The current folder no longer exists or cannot be opened."));

    SlotGoPath(QDir::homePath());
    return;
  }

  SlotGoPath(current_path_);

  emit UISignalStation::GetInstance()
      -> SignalRefreshStatusBar(tr("File list refreshed."), 1500);
}

void FileTreeView::sync_selected_paths_from_selection() {
  selected_paths_.clear();

  if (selectionModel() == nullptr || dir_model_ == nullptr) {
    emit_selected_changed();
    return;
  }

  const auto rows = selectionModel()->selectedRows(0);
  selected_paths_.reserve(rows.size());

  for (const auto& index : rows) {
    if (!index.isValid()) continue;

    const auto path = dir_model_->filePath(index);
    if (path.isEmpty() || path == current_path_) continue;

    selected_paths_.append(path);
  }

  emit_selected_changed();
}

void FileTreeView::emit_selected_changed() {
  // A copy, not the member: the connection is direct, so receivers would
  // otherwise hold a reference to selected_paths_ — the very list this function
  // clears and refills. A re-entrant sync (the model is repopulated while a
  // receiver iterates) would then pull the container out from under them.
  const auto paths = selected_paths_;
  emit SignalSelectedChanged(paths);
}

void FileTreeView::refresh_current_path_and_select_paths(
    const QStringList& paths) {
  SlotGoPath(current_path_);

  QPointer<FileTreeView> self(this);

  QTimer::singleShot(200, this, [self, paths]() {
    if (self == nullptr) return;
    if (self->dir_model_ == nullptr || self->selectionModel() == nullptr) {
      return;
    }

    self->selectionModel()->clearSelection();

    QModelIndex first_valid_index;

    for (const auto& path : paths) {
      if (path.isEmpty()) continue;

      const auto index = self->dir_model_->index(path);
      if (!index.isValid()) continue;

      if (!first_valid_index.isValid()) {
        first_valid_index = index;
      }

      self->selectionModel()->select(
          index, QItemSelectionModel::Select | QItemSelectionModel::Rows);
    }

    if (first_valid_index.isValid()) {
      self->setCurrentIndex(first_valid_index);
      self->scrollTo(first_valid_index, QAbstractItemView::PositionAtCenter);
    } else {
      self->setCurrentIndex(QModelIndex());
    }

    self->sync_selected_paths_from_selection();
  });
}

}  // namespace GpgFrontend::UI
