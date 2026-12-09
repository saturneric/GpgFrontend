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

#pragma once

#include "core/GFCoreLog.h"
#include "ui/dialog/GeneralDialog.h"

namespace GpgFrontend::UI {

/**
 * @brief One log entry, to find it again in a later snapshot of the ring
 * buffer, where its position moves once the buffer is full.
 */
struct LogViewMark {
  QDateTime timestamp;
  QString text;  ///< the entry as the view shows it
};

/**
 * @brief Where the entries after @p mark start in @p logs.
 *
 * @param logs a snapshot of the log ring buffer, oldest first
 * @param mark an entry seen before; nullopt for none
 * @return the index after the newest entry matching @p mark; 0 when there is
 * no mark or it is no longer in @p logs (every entry is then newer)
 */
auto GF_UI_EXPORT LogEntriesAfter(const QList<GFLogEntry>& logs,
                                  const std::optional<LogViewMark>& mark)
    -> qsizetype;

/// The line a log entry is shown as.
auto GF_UI_EXPORT LogViewLine(const GFLogEntry& entry) -> QString;

class LogViewDialog : public GeneralDialog {
  Q_OBJECT
 public:
  /**
   * @brief Construct a new Log View Dialog object
   *
   * @param parent
   */
  explicit LogViewDialog(QWidget* parent = nullptr);

  /**
   * @brief Destroy the Log View Dialog object
   *
   */
  ~LogViewDialog() override = default;

 public slots:
  void ReloadLogs();

 protected:
  void changeEvent(QEvent* event) override;

 private slots:
  void slot_copy_to_clipboard();
  void slot_save_to_file();
  void slot_clear_view();
  void slot_auto_refresh_toggled(bool checked);

 private:
  /**
   * @brief
   *
   */
  void init_ui();

  void update_status_label(qsizetype total);

  /// @brief Show the entries in @p logs from @p from on that pass the filter.
  void append_entries(const QList<GFLogEntry>& logs, qsizetype from,
                      const QString& filter);

 private:
  GFLogManager& lm_ = GFLogManager::Instance();
  QPlainTextEdit* log_text_edit_ = nullptr;
  QLineEdit* filter_edit_ = nullptr;
  QLabel* status_label_ = nullptr;
  QSyntaxHighlighter* highlighter_ = nullptr;
  /// The newest entry shown; nullopt when the view has to be filled anew.
  std::optional<LogViewMark> last_shown_;
  /// The newest entry when Clear View was pressed: it and older stay hidden.
  std::optional<LogViewMark> cleared_at_;

  QPushButton* refresh_button_ = nullptr;
  QPushButton* copy_button_ = nullptr;
  QPushButton* save_button_ = nullptr;
  QPushButton* clear_button_ = nullptr;
  QPushButton* close_button_ = nullptr;

  QCheckBox* auto_refresh_checkbox_ = nullptr;
  QTimer* auto_refresh_timer_ = nullptr;
};
}  // namespace GpgFrontend::UI