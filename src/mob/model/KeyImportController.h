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

#include <QtQml/qqmlregistration.h>

#include <QObject>
#include <QUrl>
#include <QVariantMap>
#include <functional>
#include <optional>
#include <utility>

#include "core/model/GFBuffer.h"
#include "shell/rules/KeyBackupRules.h"

namespace GpgFrontend {
class GpgImportInformation;
}  // namespace GpgFrontend

namespace GpgFrontend::Mobile {

/**
 * @brief Import keys from text (a pasted armored key block) or from a picked
 * file.
 *
 * Runs the core's KeyImportExportOperation on the GPG task runner and
 * reports {considered, imported (new keys), updated (keys already here that
 * gained something: a user ID, a subkey, a signature or revocation),
 * unchanged, notImported, secretImported, secretAdded (keys already here
 * that gained their secret part), fingerprints}; or
 * {problem: "unreadable" | "too_large"} when a file could not be read, and an
 * empty map when what was read is no key data.
 *
 * An encrypted key backup (OpenKeychain's "Backup key") is opened first with
 * the code the person types in the platform's dialog, asked again after a
 * wrong one. It ends as {problem: "cancelled"} when they give up, or
 * {problem: "wrong_code" | "no_keys", message} with the words to show.
 */
class KeyImportController : public QObject {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(bool busy READ Busy NOTIFY SignalBusyChanged)
  Q_PROPERTY(QVariantMap result READ Result NOTIFY SignalResultChanged)

 public:
  explicit KeyImportController(QObject* parent = nullptr);

  [[nodiscard]] auto Busy() const -> bool;
  [[nodiscard]] auto Result() const -> QVariantMap;

  Q_INVOKABLE void importText(const QString& text);

  /// Import from @p url: a local file, or a document a picker returned.
  Q_INVOKABLE void importFile(const QUrl& url);

  /**
   * @brief Import what the clipboard holds as text, read only now, when the
   * person asked for it, and never handed to QML.
   *
   * @return false, importing nothing, when the clipboard holds no text (or
   * only white space); what text there is goes through importText()'s path
   * and reports as it does.
   */
  Q_INVOKABLE bool importClipboard();

  /**
   * @brief What an import reported, as result says it, and whether it
   * brought anything new here (a key, an update, a secret part).
   *
   * Shared with the key package import, so both say the same.
   */
  static auto DescribeImport(const GpgImportInformation& info)
      -> std::pair<QVariantMap, bool>;

 signals:
  void SignalBusyChanged();
  void SignalResultChanged();
  /// The import ended; @p imported when a key was added or updated, so the
  /// key list is read again.
  void SignalFinished(bool imported);

 private:
  bool busy_ = false;
  QVariantMap result_;

  /// What was read, or why nothing was (a task's return code).
  struct Read {
    std::optional<GFBuffer> block;
    int problem = 0;
  };
  static constexpr int kUnreadable = -1;
  static constexpr int kTooLarge = -2;
  /// What was read is an encrypted key backup: its code is asked first.
  static constexpr int kKeyBackup = -3;

  /// Tries at a backup's code before giving up.
  static constexpr int kKeyBackupCodeTries = 3;

  void run(std::function<Read()> read);

  /// Ask for @p backup's code, then open it; @p tries already failed.
  void ask_backup_code(int channel, const Shell::KeyBackup& backup,
                       const GFBuffer& data, int tries);

  /// Open @p backup with @p code on the GPG runner and import what it holds.
  void open_backup(int channel, const Shell::KeyBackup& backup,
                   const GFBuffer& data, const GFBuffer& code, int tries);

  /// The import ended with @p result: report it and stop being busy.
  void finish(const QVariantMap& result, bool imported);
};

}  // namespace GpgFrontend::Mobile
