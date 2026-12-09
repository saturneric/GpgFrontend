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

#include <QList>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <memory>

#include "core/function/KeyPackageOperator.h"
#include "core/model/GFBuffer.h"
#include "shell/rules/KeyPackageImportRules.h"

namespace GpgFrontend::Mobile {

/**
 * @brief Import the keys in a key package, in the desktop wizard's three
 * steps: the files, the PIN, then which of the keys inside.
 *
 * A key package is two files and a PIN: the package holds the keys, the key
 * file the passphrase that opens it, and the PIN opens the key file. A plain
 * version 3 package opens with its key instead, typed in or read from the
 * .gfkey file the export wrote. A phone's picker hands out documents, not
 * folders, so nothing is looked for beside the package: the person picks
 * both files together (choose()), and they are told apart by
 * Shell::SortKeyPackagePicks(). Each picked document is copied into the
 * cache first, as the package code reads paths, and removed with reset().
 *
 * open() opens the package off this thread (deliberately slow, Argon2id);
 * a wrong PIN is reported by SignalOpenFailed with retryPin, so the sheet
 * asks again where it was typed. The keys inside are then listed, each
 * saying what importing it would change here, and importSelected() imports
 * the ticked ones. The opened key data is held only until the files or the
 * PIN change, the import ends or reset() is called.
 */
class KeyPackageImportController : public QObject {
  Q_OBJECT
  QML_ELEMENT

  /// Files are being read, or the package opened or imported.
  Q_PROPERTY(bool busy READ Busy NOTIFY SignalBusyChanged)
  /// The chosen package's and key file's names; empty when none.
  Q_PROPERTY(QString packageName READ PackageName NOTIFY SignalChanged)
  Q_PROPERTY(QString keyFileName READ KeyFileName NOTIFY SignalChanged)
  /// The package opens with a PIN and its key file (not a plain key).
  Q_PROPERTY(bool needsKeyFile READ NeedsKeyFile NOTIFY SignalChanged)
  /// The package takes a PIN or a key; false for one of public keys only,
  /// which opens with nothing and skips that step.
  Q_PROPERTY(bool needsUnlock READ NeedsUnlock NOTIFY SignalChanged)
  /// A plain package's key file was picked: it opens the package.
  Q_PROPERTY(bool plainKeyPicked READ PlainKeyPicked NOTIFY SignalChanged)
  /// What keeps the files step from being left, in words; empty when
  /// nothing does, or only a file not chosen yet.
  Q_PROPERTY(QString problem READ Problem NOTIFY SignalChanged)
  /// The files are chosen and readable: the package may be opened.
  Q_PROPERTY(bool filesReady READ FilesReady NOTIFY SignalChanged)
  /// The package is open and its keys listed.
  Q_PROPERTY(bool opened READ Opened NOTIFY SignalChanged)
  /// [{fpr, name, email, id, status, alreadyPresent, selected}], one per
  /// key in the package.
  Q_PROPERTY(QVariantList keys READ Keys NOTIFY SignalChanged)
  Q_PROPERTY(int selectedCount READ SelectedCount NOTIFY SignalChanged)
  /// "2 of 3 keys ticked."
  Q_PROPERTY(QString selectionText READ SelectionText NOTIFY SignalChanged)
  /// Says how many keys in the opened package could not be read, and so
  /// are not listed; empty when every key was read.
  Q_PROPERTY(QString unreadableText READ UnreadableText NOTIFY SignalChanged)
  /// Some private key in the package has no passphrase of its own.
  Q_PROPERTY(bool unprotected READ Unprotected NOTIFY SignalChanged)
  /// What the import reported, as KeyImportController::Result() does.
  Q_PROPERTY(QVariantMap result READ Result NOTIFY SignalResultChanged)

 public:
  explicit KeyPackageImportController(QObject* parent = nullptr);
  ~KeyPackageImportController() override;

  [[nodiscard]] auto Busy() const -> bool;
  [[nodiscard]] auto PackageName() const -> QString;
  [[nodiscard]] auto KeyFileName() const -> QString;
  [[nodiscard]] auto NeedsKeyFile() const -> bool;
  [[nodiscard]] auto NeedsUnlock() const -> bool;
  [[nodiscard]] auto PlainKeyPicked() const -> bool;
  [[nodiscard]] auto Problem() const -> QString;
  [[nodiscard]] auto FilesReady() const -> bool;
  [[nodiscard]] auto Opened() const -> bool;
  [[nodiscard]] auto Keys() const -> QVariantList;
  [[nodiscard]] auto SelectedCount() const -> int;
  [[nodiscard]] auto SelectionText() const -> QString;
  [[nodiscard]] auto UnreadableText() const -> QString;
  [[nodiscard]] auto Unprotected() const -> bool;
  [[nodiscard]] auto Result() const -> QVariantMap;

  /**
   * @brief Take the files a picker returned: the package and its key file,
   * picked together, or either alone.
   *
   * A key file alone goes with the package already chosen. Picks that
   * cannot be told apart change nothing and are named by problem.
   */
  Q_INVOKABLE void choose(const QList<QUrl>& urls);

  /**
   * @brief Open the package: with @p secret as the PIN, or as a plain
   * package's key (empty: the picked .gfkey file's). A package of public
   * keys only ignores @p secret.
   *
   * Reported by SignalOpened, or SignalOpenFailed.
   */
  Q_INVOKABLE void open(const QString& secret);

  /// Tick or untick the key @p fpr.
  Q_INVOKABLE void setSelected(const QString& fpr, bool selected);

  /// Tick or untick every key.
  Q_INVOKABLE void selectAll(bool selected);

  /// Import the ticked keys. Reported by SignalFinished.
  Q_INVOKABLE void importSelected();

  /// Let go of the opened package, keeping the files: Back from the keys
  /// to the PIN, which is asked for again.
  Q_INVOKABLE void closePackage();

  /// Forget everything: the files (their copies removed), the opened
  /// package, the result.
  Q_INVOKABLE void reset();

  /// Remove every copy left in the cache by an earlier run; called once at
  /// start.
  static void RemoveLeftFiles();

 signals:
  void SignalChanged();
  void SignalBusyChanged();
  void SignalResultChanged();
  /// The package opened: its keys are listed.
  void SignalOpened();
  /// The package did not open. @p retryPin: the PIN (or the key) is wrong,
  /// and typing it again may work.
  void SignalOpenFailed(const QString& message, bool retryPin);
  /// The import ended; @p imported when a key was added or updated.
  /// @p error says why nothing was, empty when the import ran.
  void SignalFinished(bool imported, const QString& error);

 private:
  struct Picked;

  std::shared_ptr<Picked> package_;
  std::shared_ptr<Picked> key_file_;  ///< the PIN-sealed one
  std::shared_ptr<Picked> plain_key_;
  /// Picks that could not be told apart, or could not be read.
  QString pick_problem_;

  GFBuffer key_data_;
  QList<Shell::KeyPackageImportKey> found_;
  QStringList selected_;  ///< fingerprints, in the package's order
  QString unreadable_;    ///< keys the package holds that nobody can read
  bool unprotected_ = false;
  bool opened_ = false;

  bool busy_ = false;
  QVariantMap result_;
  /// Bumped by every pick and reset(): a copy finishing late for picks
  /// since replaced is dropped.
  int generation_ = 0;

  [[nodiscard]] auto choice() const -> Shell::KeyPackageImportChoice;
  void take(const QList<std::shared_ptr<Picked>>& picks);
  void drop_opened();
  void set_busy(bool busy);
};

}  // namespace GpgFrontend::Mobile
