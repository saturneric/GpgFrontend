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

#include <QByteArray>
#include <QDateTime>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QTableView>
#include <cstdint>
#include <functional>
#include <optional>

#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/battle/prim/Adapt.h"

class QAction;

namespace GpgFrontend::UI {
class MainWindow;
}  // namespace GpgFrontend::UI

/**
 * @file Battle.h
 * @brief The user's moves on the main window: the editor, the Key ToolBox,
 *        the operations, keys coming in, and the windows opened from there.
 *
 * Each move is one task as the User Manual names it. It is built from the
 * atoms of Ui.h, adapts to the engine through its traits, and checks its own
 * outcome: an operation checks its status and what it left in the editor or
 * the file, an import checks the key is listed and in the database.
 */

namespace GpgFrontend::Screenshot::Prim {

class KeyMgmt;
class KeyDetails;
class KeyGroup;
class SettingsDialog;

/// One key of a key pair, primary or subkey, as the database holds it.
struct SubkeyFacts {
  QString id;
  bool revoked = false;
  QDateTime expires;
};

/// Where a key to import comes from, as the Import Key menu offers it.
enum class From : std::uint8_t { kEDITOR, kCLIPBOARD, kFILE };

/// The operations of the Operations menu.
enum class Op : std::uint8_t {
  kENCRYPT,
  kDECRYPT,
  kSIGN,
  kVERIFY,
  kENCRYPT_SIGN,
  kDECRYPT_VERIFY,
};

auto OpName(Op op) -> QString;

/// What an operation must end with.
enum class Want : std::uint8_t {
  kOK,      ///< success, and the output it makes
  kNOT_OK,  ///< anything but success, and the input left as it was
  /// Verifying a good signature whose signer is not in the database: not a
  /// success, and the signed text is shown without its signature.
  kSIGNER_MISSING,
  /// The person backs out of a question the operation asks: it posts
  /// nothing, and the input is left as it was.
  kCANCELLED,
};

/**
 * @brief A key pair from the fixtures, with what it takes to use it.
 */
struct FixtureKey {
  QString email;
  /// Relative to --fixtures.
  QString file;
  /// Empty when it has none or only its public part is there.
  QString passphrase;
};

/// Peggy's protected key pair, from scripts/battle/gen_fixtures.sh.
auto Peggy() -> FixtureKey;
/// Grace's public key, on the mock key server and in no database a run
/// starts with.
auto Grace() -> FixtureKey;

/**
 * @brief A battle run on the main window, opened on the engine's database.
 *
 * The constructor opens it; the moves do nothing once a step has failed, so
 * a scenario reads as its steps and returns Ok().
 */
class Battle {
 public:
  explicit Battle(BattleContext& ctx, const QString& text = {});

  [[nodiscard]] auto Ctx() const -> BattleContext& { return ctx_; }
  [[nodiscard]] auto Window() const -> UI::MainWindow* { return window_; }
  [[nodiscard]] auto Ok() const -> bool;
  [[nodiscard]] auto Traits() const -> const EngineTraits& { return traits_; }
  [[nodiscard]] auto Engine() const -> BattleEngine { return ctx_.Engine(); }
  /// The engine's key pair with its secret part, without a passphrase.
  [[nodiscard]] auto Own() const -> QString;
  /// The engine's public key.
  [[nodiscard]] auto Peer() const -> QString;

  /// Record a check of the scenario's own.
  auto Expect(bool ok, const QString& label, const QString& detail = {})
      -> bool;

  /// The main window's menu bar entry at @p path, as Prim::MenuEntry.
  auto MenuEntry(const QStringList& path) -> QAction*;
  /// Trigger the main window's menu bar entry at @p path.
  auto Menu(const QStringList& path) -> bool;
  /// The main window's action named @p object_name; null after recording
  /// that it is missing.
  auto Action(const QString& object_name) -> QAction*;
  /// The main window's action a module placed as @p lua_id (its
  /// gf_lua_action, or the end of it after a dot), brought up to date as
  /// opening its menu does; null after recording that it is missing.
  auto ModuleAction(const QString& lua_id) -> QAction*;
  /// Whether a module placed @p lua_id now, as ModuleAction matches it.
  [[nodiscard]] auto HasModuleAction(const QString& lua_id) const -> bool;

  // --- The editor ---------------------------------------------------------

  [[nodiscard]] auto Text() const -> QString;
  auto SetText(const QString& text) -> bool;
  auto TextHas(const QString& needle, const QString& label) -> bool;
  auto TextLacks(const QString& needle, const QString& label) -> bool;
  /// The text selected in the current tab.
  [[nodiscard]] auto SelectedText() const -> QString;
  /// Type @p text at the end of the current tab, as a person does: the
  /// document is then modified.
  auto TypeText(const QString& text) -> bool;
  /// The current tab's document, also where a module's view hides the
  /// editor that holds it.
  [[nodiscard]] auto DocumentText() const -> QString;
  /// The editor's open tabs.
  [[nodiscard]] auto TabCount() const -> int;
  /// File > New Text Editor: one tab more, current and empty.
  auto NewTab() -> bool;
  /// File > Close Tab; what it asks is the caller's to answer.
  auto CloseTab() -> bool;
  /// Wait until the edits typed are in the recovery cache, as the editor
  /// saves them after a pause in typing.
  auto TabsCached() -> bool;
  /// Wait until one of the editor's tabs holds @p needle.
  auto TabHolds(const QString& needle, const QString& label) -> bool;

  // --- The Key ToolBox ----------------------------------------------------

  [[nodiscard]] auto KeyList() const -> QTableView*;
  /// Tick exactly the keys of @p emails.
  auto Tick(const QStringList& emails) -> bool;
  auto TickNone() -> bool;
  auto Select(const QString& email) -> bool;
  /// Wait until @p email is listed, and check it is in the database too.
  auto Listed(const QString& email, const QString& label) -> bool;
  /// Wait until @p email is gone, and check it is gone from the database.
  auto Gone(const QString& email, const QString& label) -> bool;
  /// The Type column of @p email's row: pub, pub/sec, pub/sec# and so on.
  [[nodiscard]] auto TypeOf(const QString& email) const -> QString;
  /// Whether the database the main window shows holds a key of @p email.
  [[nodiscard]] auto InDatabase(const QString& email) const -> bool;
  /// The databases the key list's database menu offers.
  [[nodiscard]] auto DatabaseEntries() const -> QList<QAction*>;
  /// Whether the key list's database menu offers @p name.
  [[nodiscard]] auto DatabaseOffered(const QString& name) const -> bool;
  /// Switch the key list to database @p name; @p only_there is a key no
  /// other database has, so the wait sees the list refilled. Empty: the
  /// database is new, and the list empties.
  auto SwitchDatabase(const QString& name, const QString& only_there) -> bool;

  /// Show the key list's category of @p id ("default", "key_group" or a
  /// custom one); its table.
  auto ShowCategory(const QString& id) -> QTableView*;

  // --- Key groups ---------------------------------------------------------

  /**
   * @brief Tick @p members and make them a new key group named @p name: the
   *        Key Group tab lists it, and the database has exactly them in it.
   */
  auto NewGroup(const QString& name, const QStringList& members) -> bool;
  /// Tick the key group @p name alone, on the Key Group tab.
  auto TickGroup(const QString& name) -> bool;
  /// The emails of the keys in key group @p name, as the database holds it.
  [[nodiscard]] auto GroupMembersOf(const QString& name) const -> QStringList;
  /// Key Group Management for @p name, from its Show Key Details.
  auto OpenGroup(const QString& name) -> KeyGroup;

  // --- Keys coming in -----------------------------------------------------

  /// Import @p data and wait for @p email to arrive.
  auto Import(const QByteArray& data, const QString& email) -> bool;
  auto Import(const FixtureKey& key) -> bool;
  /// Import @p key and tick it alone.
  auto ImportAndTick(const FixtureKey& key) -> bool;

  /**
   * @brief Import @p data as a person brings it @p from: it put in the
   *        editor, on the clipboard or in a file, then the Import Key menu's
   *        entry. The report says it went in, and @p email is listed.
   */
  auto ImportFrom(From from, const QByteArray& data, const QString& email)
      -> bool;
  /// Import @p data, which holds no key, @p from: the app says it found
  /// none, and the key list is as it was.
  auto ImportNothing(From from, const QByteArray& data) -> bool;

  /// The fingerprint of @p email's key in the database; empty without one.
  [[nodiscard]] auto FingerprintOf(const QString& email) const -> QString;
  /// When @p email's key expires, as the database says; invalid if never.
  [[nodiscard]] auto ExpiryOf(const QString& email) const -> QDateTime;
  /// The owner trust the database holds for @p email's key, as the key
  /// list names it; empty where the engine keeps none.
  [[nodiscard]] auto OwnerTrustOf(const QString& email) const -> QString;
  /// The primary key and the subkeys of @p email's key pair, primary first.
  [[nodiscard]] auto SubkeysOf(const QString& email) const
      -> QList<SubkeyFacts>;
  /// The emails of @p email's user IDs.
  [[nodiscard]] auto UidEmailsOf(const QString& email) const -> QStringList;
  /// The email of the primary user ID of the key pair holding @p email.
  [[nodiscard]] auto PrimaryEmailOf(const QString& email) const -> QString;
  [[nodiscard]] auto IsRevoked(const QString& email) const -> bool;
  /// Whether @p email's key pair can both sign and encrypt.
  [[nodiscard]] auto CanSignAndEncrypt(const QString& email) const -> bool;
  /// The OpenPGP version of @p email's key (4, 6); 0 without one.
  [[nodiscard]] auto KeyVersionOf(const QString& email) const -> int;

  // --- Operations ---------------------------------------------------------

  /**
   * @brief Run @p op on the editor's text and check it ends as @p want.
   *
   * Success also checks the output's shape: a message after encrypting, the
   * text again after decrypting what this run encrypted, a signature beside
   * the text after signing, the signed text after verifying what this run
   * signed. Failure checks the text did not change.
   * Encrypt & Sign picks @p signer (by default the own key) when asked.
   */
  auto Do(Op op, Want want = Want::kOK, const QString& signer = {}) -> bool;

  /// What the last operation posted.
  [[nodiscard]] auto LastStatus() const -> std::optional<BattleStatus> {
    return status_;
  }

  /// Encrypt with no key ticked: to @p passphrase.
  auto SymmetricEncrypt(const QString& passphrase) -> bool;
  /// Decrypt with @p passphrase, if the engine asks for it.
  auto SymmetricDecrypt(const QString& passphrase) -> bool;

  /**
   * @brief Run @p op on files, each of @p in to the one of @p out at the same
   *        place, and check the status and the outputs' shape.
   */
  auto DoFiles(Op op, const QStringList& in, const QStringList& out,
               bool ascii = true, Want want = Want::kOK,
               const QString& signer = {}) -> bool;

  /**
   * @brief Trigger the operation action @p object_name ("encrypt",
   *        "verify" and so on) on what the current tab holds, and check its
   *        status ends as @p want.
   */
  auto DoAction(const QString& object_name, Want want = Want::kOK) -> bool;
  /// DoAction for @p action, which a module may have placed.
  auto DoAction(QAction* action, const QString& label, Want want = Want::kOK)
      -> bool;

  /// The passphrase prompts the next move brings; see OnPassphrases.
  void Answer(const QString& label, const QStringList& answers);

  // --- Files --------------------------------------------------------------

  [[nodiscard]] auto Fixture(const QString& name) const -> QByteArray;
  auto WriteFile(const QString& name, const QByteArray& data) -> QString;
  /// A path for @p name in the run's files folder, for a move to write.
  [[nodiscard]] auto NewPath(const QString& name) const -> QString;
  [[nodiscard]] auto ReadFile(const QString& path) const -> QByteArray;
  auto FileIs(const QString& path, const QByteArray& want, const QString& label)
      -> bool;
  auto FileStarts(const QString& path, const QByteArray& head,
                  const QString& label) -> bool;
  /// A new folder @p name in the run's files folder holding @p files, each
  /// a path inside it and its bytes; its path.
  auto WriteFolder(const QString& name, const QMap<QString, QByteArray>& files)
      -> QString;
  /// Check the folder at @p path holds exactly @p files, as WriteFolder
  /// takes them.
  auto FolderIs(const QString& path, const QMap<QString, QByteArray>& files,
                const QString& label) -> bool;
  /// Wait until the file at @p path holds @p needle.
  auto FileHas(const QString& path, const QByteArray& needle,
               const QString& label) -> bool;

  // --- Windows opened from here -------------------------------------------

  /// Key Management on the engine's database, with @p listed_email listed.
  auto OpenKeyMgmt(const QString& listed_email) -> KeyMgmt;
  /// The key details of @p email, from the Key ToolBox.
  auto OpenDetails(const QString& email) -> KeyDetails;
  /// The settings dialog on its page of @p page_class, or on the page it
  /// opens with when that is null.
  auto OpenSettings(const char* page_class = nullptr) -> SettingsDialog;

 private:
  BattleContext& ctx_;
  EngineTraits traits_;
  UI::MainWindow* window_ = nullptr;
  std::optional<BattleStatus> status_;
  /// The text this run last encrypted, which a decryption must give back.
  QString sealed_plain_;
  /// The text this run last signed, which a verification shows.
  QString signed_plain_;

  /// Put @p data where @p from takes it; the menu entry that imports it.
  auto bring(From from, const QByteArray& data) -> QAction*;
  auto run(const std::function<void()>& act, const QString& label)
      -> std::optional<BattleStatus>;
  auto status_is(Want want, const QString& label) -> bool;
  /// Run @p act, which the person backs out of, and check it posted no
  /// status.
  auto cancelled(const std::function<void()>& act, const QString& label)
      -> bool;
};

}  // namespace GpgFrontend::Screenshot::Prim
