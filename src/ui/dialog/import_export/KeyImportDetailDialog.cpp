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
#include "core/model/GpgImportInformation.h"
#include "core/model/GpgKey.h"
#include "core/utils/GpgUtils.h"
#include "ui/function/AppearanceFont.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/UIStyle.h"

namespace GpgFrontend::UI {
namespace {

// GnuPG's import status bits (GPGME_IMPORT_*), which the rPGP engine follows.
constexpr int kImportNewKey = 1;
constexpr int kImportNewUid = 2;
constexpr int kImportNewSignature = 4;
constexpr int kImportNewSubkey = 8;
constexpr int kImportSecret = 16;

// NOLINTNEXTLINE(performance-enum-size)
enum class KeyImportChange {
  kUnchanged,  ///< nothing new
  kNewKey,     ///< the key was not there before
  kUpdated,    ///< the key was there, and gained something
};

/// Every change an import made to a key, in the words the report always used.
auto DescribeKeyImportStatus(int import_status) -> QString {
  QStringList parts;
  parts << ((import_status & kImportSecret) != 0
                ? QCoreApplication::translate(
                      "GpgFrontend::UI::KeyImportDetailDialog", "Private")
                : QCoreApplication::translate(
                      "GpgFrontend::UI::KeyImportDetailDialog", "Public"));
  if ((import_status & kImportNewKey) != 0) {
    parts << QCoreApplication::translate(
        "GpgFrontend::UI::KeyImportDetailDialog", "New Key");
  } else {
    if ((import_status & kImportNewUid) != 0) {
      parts << QCoreApplication::translate(
          "GpgFrontend::UI::KeyImportDetailDialog", "New UID");
    }
    if ((import_status & kImportNewSignature) != 0) {
      parts << QCoreApplication::translate(
          "GpgFrontend::UI::KeyImportDetailDialog", "New Signature");
    }
    if ((import_status & kImportNewSubkey) != 0) {
      parts << QCoreApplication::translate(
          "GpgFrontend::UI::KeyImportDetailDialog", "New Subkey");
    }
  }
  if (parts.size() == 1) {
    parts << QCoreApplication::translate(
        "GpgFrontend::UI::KeyImportDetailDialog", "Unchanged");
  }
  return parts.join(u", "_s);
}

auto KeyImportChangeOf(int import_status) -> KeyImportChange {
  if ((import_status & kImportNewKey) != 0) return KeyImportChange::kNewKey;
  if ((import_status &
       (kImportNewUid | kImportNewSignature | kImportNewSubkey)) != 0) {
    return KeyImportChange::kUpdated;
  }
  return KeyImportChange::kUnchanged;
}

}  // namespace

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

  this->create_header_box();
  mv_box->addWidget(header_box_);
  this->create_general_info_box();
  mv_box->addWidget(general_info_box_);
  this->create_keys_table();
  mv_box->addWidget(keys_table_);
  this->create_button_box();
  mv_box->addWidget(button_box_);

  this->setLayout(mv_box);
  this->setWindowTitle(tr("Key Import Details"));

  this->setMinimumSize(QSize(680, 420));
  this->adjustSize();

  this->setModal(true);

  this->show();
  this->raise();
  this->activateWindow();
}

void KeyImportDetailDialog::showEvent(QShowEvent* event) {
  GeneralDialog::showEvent(event);
  this->movePosition2CenterOfParent();
}

void KeyImportDetailDialog::create_header_box() {
  header_box_ = new QFrame(this);
  header_box_->setObjectName("importSummaryFrame");
  header_box_->setFrameShape(QFrame::StyledPanel);
  header_box_->setFrameShadow(QFrame::Plain);

  auto* header_layout = new QHBoxLayout(header_box_);
  header_layout->setContentsMargins(14, 12, 14, 12);
  header_layout->setSpacing(14);

  const auto imported_total = m_result_->imported + m_result_->secret_imported;
  // A new revocation changes a key as much as a new user ID does: an import
  // of only a revocation certificate is not "nothing to import".
  const auto updated_total = m_result_->new_user_ids + m_result_->new_sub_keys +
                             m_result_->new_signatures +
                             m_result_->new_revocations;

  QString icon_path = ":/icons/info.png";
  QString title;
  QString summary;

  // Plain variables in the count position: lupdate drops every string of a
  // file whose plural count is an expression.
  const int considered = m_result_->considered;
  if (m_result_->not_imported != 0) {
    icon_path = ":/icons/warning.png";
    title = tr("Import Completed with Issues");
    summary = tr("%1 of %n key(s) could not be imported.", nullptr, considered)
                  .arg(m_result_->not_imported);
  } else if (m_result_->check_limit_reached != 0) {
    icon_path = ":/icons/warning.png";
    title = tr("Import Completed with Issues");
    summary = tr("%1 of %n key(s) carried more signatures than are checked; "
                 "those past the limit were not imported.",
                 nullptr, considered)
                  .arg(m_result_->check_limit_reached);
  } else if (imported_total != 0 || updated_total != 0) {
    icon_path = ":/icons/check.png";
    title = tr("Import Successful");
    summary = tr("Successfully processed %n key(s).", nullptr, considered);
  } else {
    title = tr("Nothing to Import");
    summary = tr("All %n key(s) are already up to date.", nullptr, considered);
  }

  auto* icon_label = new QLabel(header_box_);
  icon_label->setPixmap(QPixmap(icon_path).scaled(40, 40, Qt::KeepAspectRatio,
                                                  Qt::SmoothTransformation));
  icon_label->setFixedSize(40, 40);

  auto* text_layout = new QVBoxLayout();
  text_layout->setSpacing(4);

  auto* title_label = new QLabel(title, header_box_);
  auto title_font = title_label->font();
  title_font.setPointSize(title_font.pointSize() + 2);
  title_font.setBold(true);
  title_label->setFont(title_font);

  auto* summary_label = new QLabel(summary, header_box_);
  summary_label->setWordWrap(true);

  text_layout->addWidget(title_label);
  text_layout->addWidget(summary_label);

  header_layout->addWidget(icon_label, 0, Qt::AlignTop);
  header_layout->addLayout(text_layout, 1);
}

void KeyImportDetailDialog::create_general_info_box() {
  general_info_box_ = new QGroupBox(tr("Summary"), this);

  auto* layout = new QGridLayout(general_info_box_);
  layout->setHorizontalSpacing(28);
  layout->setVerticalSpacing(10);

  struct StatEntry {
    QString label;
    int value;
    QColor color;
  };

  // From the palette, so the figures stay legible in a dark theme.
  const auto good = AccentColor(palette(), true);
  const auto info = palette().color(QPalette::Link);
  const auto plain = MutedTextColor(palette());
  const auto bad = DangerColor(palette());

  const QList<StatEntry> entries = {
      {tr("Considered"), m_result_->considered, plain},
      {tr("Imported"), m_result_->imported, good},
      {tr("Unchanged"), m_result_->unchanged, plain},
      {tr("Not Imported"), m_result_->not_imported, bad},
      {tr("Private Keys Read"), m_result_->secret_read, info},
      {tr("Private Keys Imported"), m_result_->secret_imported, good},
      {tr("Private Keys Unchanged"), m_result_->secret_unchanged, plain},
      {tr("New Revocations"), m_result_->new_revocations, bad},
      {tr("Signature Check Limit Reached"), m_result_->check_limit_reached,
       bad},
  };

  static const int kColumns = 4;
  int col = 0;
  int row = 0;
  for (const auto& entry : entries) {
    if (entry.value == 0 && entry.label != tr("Considered")) continue;

    auto* cell = new QWidget(general_info_box_);
    auto* cell_layout = new QVBoxLayout(cell);
    cell_layout->setContentsMargins(0, 0, 0, 0);
    cell_layout->setSpacing(2);

    auto* value_label = new QLabel(QString::number(entry.value), cell);
    auto value_font = value_label->font();
    value_font.setPointSize(value_font.pointSize() + 4);
    value_font.setBold(true);
    value_label->setFont(value_font);
    SetLabelTextColor(value_label, entry.color);

    auto* caption_label = new QLabel(entry.label, cell);
    SetLabelTextColor(caption_label, MutedTextColor(palette()));

    cell_layout->addWidget(value_label);
    cell_layout->addWidget(caption_label);

    layout->addWidget(cell, row, col);
    col++;
    if (col >= kColumns) {
      col = 0;
      row++;
    }
  }
}

void KeyImportDetailDialog::create_keys_table() {
  keys_table_ = new QTableWidget(this);
  keys_table_->setRowCount(0);
  keys_table_->setColumnCount(4);
  keys_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  keys_table_->setSelectionMode(QAbstractItemView::SingleSelection);
  keys_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
  keys_table_->setAlternatingRowColors(true);

  QStringList header_labels;
  header_labels << tr("Name") << tr("Email") << tr("Status")
                << tr("Fingerprint");
  keys_table_->verticalHeader()->hide();

  keys_table_->setHorizontalHeaderLabels(header_labels);

  const auto monospace_font = DefaultMonospaceFont();

  int row = 0;
  for (const auto& imp_key : m_result_->imported_keys) {
    auto key = AbstractKeyRepository::GetInstance(current_gpg_context_channel_)
                   .GetKey(imp_key.fpr);
    // A key that failed is listed too, even when nothing of it is here: the
    // table is where the user looks for which one and why.
    const auto failed = gpgme_err_code(imp_key.error) != GPG_ERR_NO_ERROR;
    if (key == nullptr && !failed) continue;

    keys_table_->setRowCount(row + 1);

    keys_table_->setItem(
        row, 0, new QTableWidgetItem(key != nullptr ? key->Name() : QString{}));
    keys_table_->setItem(
        row, 1,
        new QTableWidgetItem(key != nullptr ? key->Email() : QString{}));

    auto* status_item =
        new QTableWidgetItem(get_status_string(imp_key.import_status));
    status_item->setForeground(get_status_color(imp_key.import_status));

    if (failed) {
      const auto reason = DescribeGpgErrCode(imp_key.error).second;
      status_item->setText(tr("Not Imported"));
      status_item->setForeground(DangerColor(palette()));
      status_item->setToolTip(Qt::convertFromPlainText(reason));
    }

    keys_table_->setItem(row, 2, status_item);

    auto* fpr_item = new QTableWidgetItem(imp_key.fpr);
    fpr_item->setFont(monospace_font);
    keys_table_->setItem(row, 3, fpr_item);

    row++;
  }

  keys_table_->horizontalHeader()->setSectionResizeMode(
      0, QHeaderView::ResizeToContents);
  keys_table_->horizontalHeader()->setSectionResizeMode(1,
                                                        QHeaderView::Stretch);
  keys_table_->horizontalHeader()->setSectionResizeMode(
      2, QHeaderView::ResizeToContents);
  keys_table_->horizontalHeader()->setSectionResizeMode(
      3, QHeaderView::ResizeToContents);
}

auto KeyImportDetailDialog::get_status_string(int key_status) -> QString {
  return DescribeKeyImportStatus(key_status);
}

auto KeyImportDetailDialog::get_status_color(int key_status) const -> QColor {
  switch (KeyImportChangeOf(key_status)) {
    case KeyImportChange::kUnchanged:
      return MutedTextColor(palette());
    case KeyImportChange::kNewKey:
      return AccentColor(palette(), true);
    case KeyImportChange::kUpdated:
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
