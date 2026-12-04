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

#include "KeyImportDetailDialog.h"

#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/model/GpgImportInformation.h"
#include "core/model/GpgKey.h"
#include "core/utils/GpgUtils.h"
#include "shell/present/KeyImportStatus.h"
#include "shell/present/KeyPresentation.h"
#include "ui/function/AppearanceFont.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/ShowKeyDetails.h"
#include "ui/function/UIStyle.h"

namespace GpgFrontend::UI {
KeyImportDetailDialog::KeyImportDetailDialog(
    int channel, QSharedPointer<GpgImportInformation> result, QWidget* parent)
    : GeneralDialog(typeid(KeyImportDetailDialog).name(), parent),
      current_gpg_context_channel_(channel),
      m_result_(std::move(result)) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return current_gpg_context_channel_; },
      [this](int channel) { current_gpg_context_channel_ = channel; });

  this->setAttribute(Qt::WA_DeleteOnClose);

  // If no key for import found, just show a message
  if (m_result_ == nullptr || m_result_->considered == 0) {
    QMessageBox::information(parent, tr("Key Import Details"),
                             tr("No keys found to import"));

    // Not close(): that saved the geometry of a window never shown.
    this->deleteLater();
    return;
  }

  auto* mv_box = new QVBoxLayout();
  mv_box->setContentsMargins(16, 16, 16, 12);
  mv_box->setSpacing(12);

  mv_box->addLayout(this->create_header());
  mv_box->addWidget(this->create_counts_row());
  this->create_keys_table();
  mv_box->addWidget(keys_table_, 1);
  this->create_button_box();
  mv_box->addWidget(button_box_);

  this->setLayout(mv_box);
  this->setWindowTitle(tr("Key Import Details"));

  // A report is read and dismissed: Enter closes it, and the table does not
  // open with a focus frame around its first cell.
  auto* ok_button = button_box_->button(QDialogButtonBox::Ok);
  ok_button->setDefault(true);
  ok_button->setFocus();

  // Only a width: the height follows the rows, so one key is not a short
  // table under a tall empty one.
  this->setMinimumWidth(560);
  this->adjustSize();

  this->setModal(true);

  this->show();
  this->raise();
  this->activateWindow();
}

namespace {

/**
 * @brief The other key pairs of @p channel that carry a key of the
 * key pair @p fpr too, as "UID (key ID)".
 *
 * Such a key cannot say which of them made a signature, and a revocation
 * in one does not reach the other, so an import that brings one in says so.
 */
auto OtherKeyPairsSharingAKey(int channel, const QString& fpr) -> QStringList {
  auto& repository = GpgKeyRepository::GetInstance(channel);
  auto key = repository.GetKeyPtr(fpr);
  if (key == nullptr) return {};

  QStringList others;
  for (const auto& s_key : key->SubKeys()) {
    if (s_key.IsADSK()) continue;
    for (const auto& owner :
         repository.KeyPairsSharingKey(s_key.Fingerprint())) {
      if (owner->Fingerprint() == fpr) continue;
      const auto name = QString("%1 (%2)").arg(owner->UID(), owner->ID());
      if (!others.contains(name)) others << name;
    }
  }
  return others;
}

}  // namespace

void KeyImportDetailDialog::showEvent(QShowEvent* event) {
  GeneralDialog::showEvent(event);
  this->movePosition2CenterOfParent();
}

auto KeyImportDetailDialog::create_header() -> QLayout* {
  QString icon_path = ":/icons/stamp_info.png";
  QString title;
  QString summary;

  // Plain variables in the count position: lupdate drops every string of a
  // file whose plural count is an expression.
  const int considered = m_result_->considered;
  switch (Shell::KeyImportOutcomeOf(*m_result_)) {
    case Shell::KeyImportOutcome::kSomeNotImported:
      // Red only when nothing got in; some keys imported is a warning.
      icon_path = m_result_->not_imported >= considered
                      ? ":/icons/stamp_failed.png"
                      : ":/icons/stamp_warning.png";
      title = tr("Import Completed with Issues");
      summary =
          tr("%1 of %n key(s) could not be imported.", nullptr, considered)
              .arg(m_result_->not_imported);
      break;
    case Shell::KeyImportOutcome::kCheckLimitReached:
      icon_path = ":/icons/stamp_warning.png";
      title = tr("Import Completed with Issues");
      summary = tr("%1 of %n key(s) carried more signatures than are checked; "
                   "those past the limit were not imported.",
                   nullptr, considered)
                    .arg(m_result_->check_limit_reached);
      break;
    case Shell::KeyImportOutcome::kChanged:
      icon_path = ":/icons/stamp_success.png";
      title = tr("Import Successful");
      summary = tr("Successfully processed %n key(s).", nullptr, considered);
      break;
    case Shell::KeyImportOutcome::kNothingNew:
      title = tr("Nothing to Import");
      summary =
          tr("All %n key(s) are already up to date.", nullptr, considered);
      break;
  }

  int sharing = 0;
  for (const auto& imp_key : m_result_->imported_keys) {
    if (!OtherKeyPairsSharingAKey(current_gpg_context_channel_, imp_key.fpr)
             .isEmpty()) {
      sharing++;
    }
  }
  if (sharing != 0) {
    if (icon_path != ":/icons/stamp_failed.png") {
      icon_path = ":/icons/stamp_warning.png";
    }
    summary += " " + tr("%1 of them carry a key that another key pair in "
                        "this key database carries too. A signature made "
                        "with such a key cannot say which key pair signed; "
                        "the table names the others.")
                         .arg(sharing);
  }

  return CreateDialogHeader(icon_path, title, summary, this);
}

auto KeyImportDetailDialog::create_counts_row() -> QWidget* {
  auto* row = new QWidget(this);
  auto* layout = new QGridLayout(row);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setHorizontalSpacing(32);
  layout->setVerticalSpacing(10);

  // From the palette, so the figures stay legible in a dark theme.
  const auto color_of = [this](Shell::KeyImportCountTone tone) -> QColor {
    switch (tone) {
      case Shell::KeyImportCountTone::kGood:
        return AccentColor(palette(), true);
      case Shell::KeyImportCountTone::kInfo:
        return palette().color(QPalette::Link);
      case Shell::KeyImportCountTone::kBad:
        return DangerColor(palette());
      case Shell::KeyImportCountTone::kNeutral:
        break;
    }
    return palette().color(QPalette::WindowText);
  };

  // Packed to the left: a grid whose every column stretches set two figures
  // at opposite ends of the dialog.
  static const int kColumns = 6;
  int index = 0;
  for (const auto& count : Shell::KeyImportCounts(*m_result_)) {
    auto* cell = new QWidget(row);
    auto* cell_layout = new QVBoxLayout(cell);
    cell_layout->setContentsMargins(0, 0, 0, 0);
    cell_layout->setSpacing(0);

    auto* value_label = new QLabel(QLocale().toString(count.value), cell);
    auto value_font = value_label->font();
    value_font.setPointSizeF(value_font.pointSizeF() * 1.5);
    value_font.setBold(true);
    value_label->setFont(value_font);
    SetLabelTextColor(value_label, color_of(count.tone));

    auto* caption_label = new QLabel(count.label, cell);
    SetLabelTextColor(caption_label, MutedTextColor(palette()));

    cell_layout->addWidget(value_label);
    cell_layout->addWidget(caption_label);

    layout->addWidget(cell, index / kColumns, index % kColumns,
                      Qt::AlignLeft | Qt::AlignTop);
    index++;
  }
  layout->setColumnStretch(kColumns, 1);

  return row;
}

void KeyImportDetailDialog::create_keys_table() {
  keys_table_ = new QTableWidget(this);
  keys_table_->setRowCount(0);
  keys_table_->setColumnCount(4);
  keys_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  keys_table_->setSelectionMode(QAbstractItemView::SingleSelection);
  keys_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
  keys_table_->setAlternatingRowColors(true);
  keys_table_->setShowGrid(false);
  keys_table_->setWordWrap(false);
  keys_table_->setTextElideMode(Qt::ElideRight);
  keys_table_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
  keys_table_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  keys_table_->setContextMenuPolicy(Qt::CustomContextMenu);
  keys_table_->setAccessibleName(tr("Imported keys"));
  keys_table_->verticalHeader()->hide();

  // The key ID rather than the fingerprint: a v6 fingerprint alone is 64
  // digits and took the width the name and status needed. The whole of it is
  // in each row's tooltip, and copied from its menu.
  keys_table_->setHorizontalHeaderLabels(
      {tr("Name"), tr("Email"), tr("Key ID"), tr("Status")});
  keys_table_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft |
                                                       Qt::AlignVCenter);
  keys_table_->horizontalHeader()->setHighlightSections(false);

  const auto monospace_font = DefaultMonospaceFont();

  int row = 0;
  for (const auto& imp_key : m_result_->imported_keys) {
    auto key = AbstractKeyRepository::GetInstance(current_gpg_context_channel_)
                   .GetKey(imp_key.fpr);
    // A key that failed is listed too, even when nothing of it is here: the
    // table is where the user looks for which one and why.
    const auto failed = !imp_key.error.Ok();
    if (key == nullptr && !failed) continue;

    keys_table_->setRowCount(row + 1);

    const auto fpr_tip =
        imp_key.fpr.isEmpty()
            ? QString{}
            : tr("Fingerprint: %1").arg(Shell::FormatFingerprint(imp_key.fpr));

    auto* name_item =
        new QTableWidgetItem(key != nullptr ? key->Name() : QString{});
    name_item->setData(Qt::UserRole, imp_key.fpr);
    name_item->setToolTip(fpr_tip);
    keys_table_->setItem(row, 0, name_item);

    auto* email_item =
        new QTableWidgetItem(key != nullptr ? key->Email() : QString{});
    email_item->setToolTip(fpr_tip);
    keys_table_->setItem(row, 1, email_item);

    auto* id_item = new QTableWidgetItem(
        key != nullptr ? key->ID() : Shell::KeyIdOfFingerprint(imp_key.fpr));
    id_item->setFont(monospace_font);
    id_item->setToolTip(fpr_tip);
    keys_table_->setItem(row, 2, id_item);

    auto* status_item =
        new QTableWidgetItem(get_status_string(imp_key.import_status));
    status_item->setForeground(get_status_color(imp_key.import_status));

    if (failed) {
      const auto reason = DescribeGFError(imp_key.error).second;
      status_item->setText(tr("Not Imported"));
      status_item->setForeground(DangerColor(palette()));
      status_item->setToolTip(Qt::convertFromPlainText(reason));
    }

    const auto others =
        OtherKeyPairsSharingAKey(current_gpg_context_channel_, imp_key.fpr);
    if (!failed && !others.isEmpty()) {
      status_item->setText(status_item->text() + ", " + tr("Shares a Key"));
      status_item->setForeground(WarningColor(palette()));
      // As plain text: the user IDs are whatever their authors wrote.
      status_item->setToolTip(Qt::convertFromPlainText(
          tr("A key of this key pair is also part of:") + "\n" +
          others.join("\n")));
    }
    keys_table_->setItem(row, 3, status_item);

    row++;
  }

  fit_columns();

  // As tall as its rows, at least three of them, so the dialog opens fitted
  // to the import and grows with the window after that.
  keys_table_->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
  keys_table_->setMinimumHeight(
      keys_table_->horizontalHeader()->sizeHint().height() +
      (3 * keys_table_->verticalHeader()->defaultSectionSize()) +
      (2 * keys_table_->frameWidth()));

  connect(keys_table_, &QTableWidget::cellActivated, this,
          [this](int row, int) { show_key_details(row); });
  connect(keys_table_, &QTableWidget::customContextMenuRequested, this,
          &KeyImportDetailDialog::show_row_menu);
}

void KeyImportDetailDialog::fit_columns() {
  auto* header = keys_table_->horizontalHeader();

  // Interactive, all of them: ResizeToContents and Stretch, which this used,
  // cannot be dragged. The last, the status, takes what width is left.
  header->setSectionResizeMode(QHeaderView::Interactive);
  header->setStretchLastSection(true);
  keys_table_->resizeColumnsToContents();

  const auto widest = keys_table_->fontMetrics().averageCharWidth() * 30;
  for (const auto col : {0, 1}) {
    if (header->sectionSize(col) > widest) header->resizeSection(col, widest);
  }
}

auto KeyImportDetailDialog::fingerprint_of_row(int row) const -> QString {
  const auto* item = keys_table_->item(row, 0);
  return item != nullptr ? item->data(Qt::UserRole).toString() : QString{};
}

void KeyImportDetailDialog::show_key_details(int row) {
  const auto fpr = fingerprint_of_row(row);
  if (fpr.isEmpty()) return;
  auto key = AbstractKeyRepository::GetInstance(current_gpg_context_channel_)
                 .GetKey(fpr);
  if (key == nullptr) return;
  ShowKeyDetails(this, current_gpg_context_channel_, key);
}

void KeyImportDetailDialog::show_row_menu(const QPoint& pos) {
  const auto row = keys_table_->rowAt(pos.y());
  if (row < 0) return;
  const auto fpr = fingerprint_of_row(row);

  const auto has_key = !fpr.isEmpty() && AbstractKeyRepository::GetInstance(
                                             current_gpg_context_channel_)
                                                 .GetKey(fpr) != nullptr;

  QMenu menu(this);
  auto* details = menu.addAction(tr("Show Key Details"), this,
                                 [this, row]() { show_key_details(row); });
  details->setEnabled(has_key);
  auto* copy = menu.addAction(tr("Copy Fingerprint"), this, [fpr]() {
    QGuiApplication::clipboard()->setText(fpr);
  });
  copy->setEnabled(!fpr.isEmpty());

  menu.exec(keys_table_->viewport()->mapToGlobal(pos));
}

auto KeyImportDetailDialog::get_status_string(int key_status) -> QString {
  return Shell::DescribeKeyImportStatus(key_status);
}

auto KeyImportDetailDialog::get_status_color(int key_status) const -> QColor {
  switch (Shell::KeyImportChangeOf(key_status)) {
    case Shell::KeyImportChange::kUnchanged:
      return MutedTextColor(palette());
    case Shell::KeyImportChange::kNewKey:
      return AccentColor(palette(), true);
    case Shell::KeyImportChange::kUpdated:
      return palette().color(QPalette::Link);
  }
  return MutedTextColor(palette());
}

void KeyImportDetailDialog::create_button_box() {
  button_box_ = new QDialogButtonBox(QDialogButtonBox::Ok);
  connect(button_box_, &QDialogButtonBox::accepted, this,
          &KeyImportDetailDialog::close);
}
}  // namespace GpgFrontend::UI
