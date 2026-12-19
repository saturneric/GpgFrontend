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

#pragma once

#include <QAction>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTableView>
#include <QTableWidget>
#include <QWidget>
#include <cstdint>

#include "shot/battle/prim/Battle.h"

/**
 * @file Keys.h
 * @brief The user's moves on keys: in Key Management and in a key's details.
 */

namespace GpgFrontend::Screenshot::Prim {

/**
 * @brief The KeyPair Management window, on the engine's database.
 */
class KeyMgmt {
 public:
  KeyMgmt(Battle& battle, QWidget* window, QTableView* table);

  [[nodiscard]] auto Window() const -> QWidget* { return window_; }
  [[nodiscard]] auto Table() const -> QTableView* { return table_; }
  [[nodiscard]] auto IsOpen() const -> bool { return table_ != nullptr; }

  auto Select(const QString& email) -> bool;
  /// The entry at @p path of the key list's context menu ("Export",
  /// "Export Private Key...").
  auto PopupEntry(const QStringList& path) -> QAction*;
  /// Select @p email and trigger the context menu entry at @p path.
  auto Act(const QString& email, const QStringList& path) -> bool;
  /// The window's action named @p object_name.
  auto Action(const QString& object_name) -> QAction*;

  /// Wait until @p email is listed here.
  auto Listed(const QString& email, const QString& label) -> bool;
  /// Delete @p email after its confirmation; it is gone here, from the main
  /// window and from the database.
  auto Delete(const QString& email) -> bool;
  [[nodiscard]] auto TypeOf(const QString& email) const -> QString;

  // --- Moves ----------------------------------------------------------------

  /// Tick exactly @p emails in this list.
  auto Tick(const QStringList& emails) -> bool;
  /// Trigger this window's menu bar entry at @p path.
  auto Menu(const QStringList& path) -> bool;
  /// Export @p email's secret key to @p path past its warning: the file
  /// holds a private key block.
  auto ExportPrivate(const QString& email, const QString& path) -> bool;
  /// Copy @p email's public key block: the clipboard holds it, and nothing
  /// secret.
  auto CopyPublicKey(const QString& email) -> bool;
  /// Delete the keys of @p emails, ticked, after one confirmation: each is
  /// gone here and from the database.
  auto DeleteChecked(const QStringList& emails) -> bool;
  /**
   * @brief Extend the expiry of the keys of @p emails, ticked, to @p days
   *        from now: the private ones get it, the others keep theirs.
   */
  auto ExtendExpiryChecked(const QStringList& emails, int days) -> bool;
  /// Certify every user ID of @p email with the own key, from the
  /// Operations menu.
  auto CertifyKey(const QString& email) -> bool;
  /// Set @p email's owner trust to @p level, as the list offers it
  /// ("Marginal", "Full"...): the database has it.
  auto SetOwnerTrust(const QString& email, const QString& level) -> bool;
  /// A new category @p name from the rail's "+" button: the rail lists it,
  /// and shows what it showed before.
  auto NewCategory(const QString& name) -> bool;
  /// Put @p email into category @p name: that category's tab lists it, and
  /// stays shown.
  auto AddToCategory(const QString& email, const QString& name) -> bool;
  /// Show category @p name; its key table.
  auto ShowCategory(const QString& name) -> QTableView*;

  auto Close() -> bool;

 private:
  Battle* battle_;
  QWidget* window_;
  QTableView* table_;
};

/**
 * @brief Key Group Management, for one key group.
 */
class KeyGroup {
 public:
  KeyGroup(Battle& battle, QWidget* dialog, QString name);

  [[nodiscard]] auto Dialog() const -> QWidget* { return dialog_; }
  [[nodiscard]] auto IsOpen() const -> bool { return dialog_ != nullptr; }

  /// Tick @p email under Available and Add: the group has it.
  auto Add(const QString& email) -> bool;
  /// Tick @p email among the members and Remove: the group no longer has
  /// it.
  auto Remove(const QString& email) -> bool;
  auto Close() -> bool;

 private:
  Battle* battle_;
  QWidget* dialog_;
  QString name_;
};

/// The tabs of a key's details.
enum class DetailsTab : std::uint8_t {
  kKEY_PAIR,
  kUIDS,
  kKEYCHAIN,
  kOPERATIONS
};

/**
 * @brief The key details of one key.
 */
class KeyDetails {
 public:
  KeyDetails(Battle& battle, QWidget* dialog, QString email);

  [[nodiscard]] auto Dialog() const -> QWidget* { return dialog_; }
  [[nodiscard]] auto IsOpen() const -> bool { return dialog_ != nullptr; }

  /// Show @p tab, and return it.
  auto Show(DetailsTab tab) -> QWidget*;
  /// The push button of @p tab labelled @p text, enabled.
  auto Button(DetailsTab tab, const QString& text) -> QPushButton*;
  /// The action of @p tab labelled @p text, enabled.
  auto TabAction(DetailsTab tab, const QString& text) -> QAction*;
  /// The texts of @p tab's labels.
  auto Labels(DetailsTab tab) -> QString;
  /// The list of user IDs (index 0) or of their certifications (index 1).
  auto UidTable(int index) -> QTableWidget*;
  /// The list of the key and its subkeys.
  auto KeychainTable() -> QTableWidget*;

  // --- Moves ----------------------------------------------------------------

  /// New UID: the form closes once it reports, and the user ID is listed.
  auto AddUid(const QString& name, const QString& email) -> bool;
  /// Certify User ID with the own key: the certification is listed.
  auto CertifyUid(const QString& certifier) -> bool;
  /// Modify the primary key's expiry to @p days from now: the new year
  /// shows.
  auto SetExpiry(int days) -> bool;
  /// New Subkey with the dialog's defaults and @p passphrase: one more row.
  auto AddSubkey(const QString& passphrase) -> bool;
  /// Generate a revocation certificate to @p path: the file holds it, and
  /// the key is not revoked by that alone.
  auto GenerateRevocation(const QString& path) -> bool;
  /// Import the revocation certificate at @p path: the key is revoked.
  auto ImportRevocation(const QString& path) -> bool;
  /// Export the secret part of subkey @p row alone to @p path.
  auto ExportSubkey(int row, const QString& path) -> bool;
  /// Set subkey @p row to expire @p days from now: the database has it.
  auto SubkeyExpiry(int row, int days) -> bool;
  /// Revoke subkey @p row: the database marks it revoked.
  auto RevokeSubkey(int row) -> bool;
  /// Delete subkey @p row: it is gone from the list and the database.
  auto DeleteSubkey(int row) -> bool;
  /// Make the user ID of @p email the primary one: the database has it.
  auto SetPrimaryUid(const QString& email) -> bool;
  /// Delete the user ID of @p email: it is gone from the list and the
  /// database.
  auto DeleteUid(const QString& email) -> bool;

  /// Modify Password from @p old_passphrase to @p new_passphrase.
  auto ChangePassphrase(const QString& old_passphrase,
                        const QString& new_passphrase) -> bool;

  auto Close() -> bool;

 private:
  Battle* battle_;
  QWidget* dialog_;
  QString email_;

  /// The Key ID shown in keychain row @p row, the row selected.
  auto pick_subkey(int row) -> QString;
  /// The facts of subkey @p id, as the database holds them now.
  auto subkey_facts(const QString& id) const -> SubkeyFacts;
  /// Select the user ID row of @p email.
  auto pick_uid(const QString& email) -> bool;
};

}  // namespace GpgFrontend::Screenshot::Prim
