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

#include <functional>

#include "core/module/Event.h"
#include "core/typedef/CoreTypedef.h"
#include "core/typedef/GpgTypedef.h"
#include "core/utils/IOUtils.h"
#include "shell/present/GpgOperaResult.h"
#include "shell/present/InfoBoardReport.h"
#include "shell/rules/FolderBatchRules.h"
#include "ui/command/CodecStage.h"
#include "ui/main_window/GeneralMainWindow.h"

namespace GpgFrontend {
class GpgPassphraseContext;
class GpgResultAnalyse;
class GpgVerifyResultAnalyse;
}  // namespace GpgFrontend

namespace GpgFrontend::UI {

class KeyList;
class TextEdit;
class FilePage;
class InfoBoardWidget;
class ProfileExportDialog;
class StatusDockPresenter;
class SettingsDialog;
class StatusIndicatorBar;
struct GpgOperaContext;
struct GpgOperaContextBasement;
struct KeyTable;

struct SafeOutputPath {
  QString final_path;
  QString temp_path;
};

/**
 * @brief
 *
 */
struct HostCommandHandlers;

class GF_UI_EXPORT MainWindow : public GeneralMainWindow {
  friend struct HostCommandHandlers;

  Q_OBJECT

 public:
  /**
   *
   */
  struct OperationMenu {
    using OperationType = unsigned int;

    static constexpr OperationType kNone = 0;
    static constexpr OperationType kEncrypt = 1 << 0;
    static constexpr OperationType kSign = 1 << 1;
    static constexpr OperationType kDecrypt = 1 << 2;
    static constexpr OperationType kVerify = 1 << 3;
    static constexpr OperationType kEncryptAndSign = 1 << 4;
    static constexpr OperationType kDecryptAndVerify = 1 << 5;
    static constexpr OperationType kSymmetricEncrypt = 1 << 6;
  };

  /**
   * @brief Which crypto operations a tab of this type can actually perform.
   *
   * "text" gets everything. A module tab gets exactly the operations whose
   * EDIT_TAB_TYPE_<TYPE>_OP_<OP> event some module is listening for, and never
   * symmetric encryption, which has no module event to route to at all.
   *
   * @p is_listening is injected so the rule can be exercised without a module
   * host behind it.
   */
  static auto OperationsMaskForTabType(
      const QString& type,
      const std::function<bool(const QString&)>& is_listening) -> unsigned int;

  /**
   * @brief Which operations the keys checked in the Key ToolBox allow.
   *
   * Nothing checked: no Encrypt (the Host's own would be symmetric, which is
   * its own entry). A key that cannot encrypt or sign takes that away, and
   * @p block_reason says why. When @p view_encrypts -- a document its module
   * keeps, which encrypts with a passphrase when nothing is checked -- an
   * empty selection still allows Encrypt; checked keys restrict it as usual.
   * @p channel, the keys' own, adds the user's nickname to the reason.
   */
  static auto OperationsMaskForCheckedKeys(const GpgAbstractKeyPtrList& keys,
                                           bool view_encrypts,
                                           QString* block_reason,
                                           int channel = -1) -> unsigned int;

  /**
   * @brief Whether Sym. Encrypt applies to the current tab under @p mask.
   *
   * A plain text tab encrypts its text and a file tab its selected files; a
   * module tab never qualifies, since it would only overwrite the raw document.
   */
  static auto SymmetricEncryptApplies(unsigned int mask, bool plain_text_page,
                                      bool file_page) -> bool;

  /**
   * @brief
   *
   */
  MainWindow();

  /**
   * @details ONLY Called from main()
   */
  void Init() noexcept;

  /**
   * @brief
   *
   * @return int
   */
  [[nodiscard]] auto GF_UI_EXPORT GetCurrentGpgContextChannel() const -> int;

  /**
   * @brief
   *
   */
  void ApplyAppearanceSettingsToOpenedWidgets();

 signals:

  /**
   * @brief
   */
  void SignalLoaded();

  /**
   * @brief
   */
  void SignalRestartApplication(int);

  /**
   * @brief
   */
  void SignalUIRefresh();

  /**
   * @brief
   */
  void SignalKeyDatabaseRefresh();

 public slots:

  /**
   * @brief
   */
  void SlotSetStatusBarText(const QString& text);

 protected:
  /**
   * @details Close event shows a save dialog, if there are unsaved documents on
   * exit.
   * @param event
   */
  void closeEvent(QCloseEvent* event) override;

 public slots:

  /**
   * @details Open a new tab for path
   */
  void SlotOpenFile(const QString& path);

  /**
   * @details encrypt the text of currently active textedit-page
   * with the currently checked keys
   */
  void SlotEncrypt();

  /**
   * @details encrypt and sign the text of currently active textedit-page
   * with the currently checked keys
   */
  void SlotEncryptSign();

  /**
   * @details Decrypt the text of the currently active tab. A module that
   * recognises its own encoding of a message decodes it first; the engine
   * asks for any passphrase it needs.
   */
  void SlotDecrypt();

  /**
   * @details Sign the text of currently active tab with the checked private
   * keys
   */
  void SlotSign();

  /**
   * @details Verify the text of currently active tab and show verify
   * information. If a signing key is not in the key list, offer to look it
   * up.
   */
  void SlotVerify();

  /**
   * @details decrypt and verify the text of currently active textedit-page
   * with the currently checked keys
   */
  void SlotDecryptVerify();

  /**
   * @details Open dialog for encrypting file.
   */
  void SlotFileEncrypt(const QStringList& paths, bool ascii,
                       const QStringList& outputs = {});

  /**
   * @brief Decrypt the files or archives at @p paths.
   *
   * @param paths the files to decrypt
   */
  void SlotFileDecrypt(const QStringList& paths,
                       const QStringList& outputs = {});

  /**
   * @brief Make a detached signature for each file in @p paths.
   *
   * @param paths the files to sign
   * @param ascii write ASCII-armored signatures
   */
  void SlotFileSign(const QStringList& paths, bool ascii,
                    const QStringList& outputs = {});

  /**
   * @brief Verify the signatures (or signed files) at @p paths.
   *
   * @param paths the signature or signed files
   */
  void SlotFileVerify(const QStringList& paths,
                      const QStringList& data_paths = {});

  /**
   * @brief Sign and encrypt the files or folders at @p paths.
   *
   * @param paths the files or folders
   * @param ascii write ASCII armor
   */
  void SlotFileEncryptSign(const QStringList& paths, bool ascii,
                           const QStringList& outputs = {});

  /**
   * @brief Decrypt the files at @p paths and verify their signatures.
   *
   * @param paths the files to decrypt and verify
   */
  void SlotFileDecryptVerify(const QStringList& paths,
                             const QStringList& outputs = {});

  /**
   * @brief
   *
   */
  void SlotCustomEncrypt(const QString& type);

  /**
   * @brief
   *
   * @param type
   */
  void SlotCustomDecrypt(const QString& type);

  /**
   * @brief
   *
   * @param type
   */
  void SlotCustomSign(const QString& type);

  /**
   * @brief
   *
   * @param type
   */
  void SlotCustomVerify(const QString& type);

  /**
   * @brief
   *
   * @param type
   */
  void SlotCustomEncryptSign(const QString& type);

  /**
   * @brief
   *
   * @param type
   */
  void SlotCustomDecryptVerify(const QString& type);

  /**
   * @details Remember how the application has to restart when the wizard
   * closes.
   * @param mode the restart code (kNonRestartCode for none)
   */
  void SlotSetRestartNeeded(int mode);

  /**
   * @brief
   *
   */
  void SlotGeneralEncrypt(bool);

  /**
   * @brief
   *
   */
  void SlotGeneralDecrypt(bool);

  /**
   * @brief
   *
   */
  void SlotGeneralSign(bool);

  /**
   * @brief
   *
   */
  void SlotGeneralVerify(bool);

  /**
   * @brief
   *
   */
  void SlotGeneralEncryptSign(bool);

  /**
   * @brief
   *
   */
  void SlotGeneralDecryptVerify(bool);

 private slots:

  /**
   * @brief
   *
   */
  void slot_refresh_current_file_view();

  /**
   * @details Show the details of the first of the first of selected keys
   */
  void slot_show_key_details();

  /**
   * @brief Open the note on the selected key.
   */
  void slot_show_key_notes();

  /**
   * @details Open find widget.
   */
  void slot_find();

  /**
   * @brief Open the setup wizard, application-modal.
   */
  void slot_start_wizard();

  /**
   * @details Show the startup wizard once, when it is turned on for startup
   * and the window is visible.
   */
  void slot_maybe_show_wizard();

  /**
   * @details Import keys from currently active tab to keylist if possible.
   */
  void slot_import_key_from_edit();

  /**
   * @details Append the public key of the selected key (the first one, with
   * several selected) to the currently active tab.
   */
  void slot_append_selected_keys();

  /**
   * @brief
   *
   */
  void slot_append_keys_create_datetime();

  /**
   * @brief
   *
   */
  void slot_append_keys_expire_datetime();

  /**
   * @brief
   *
   */
  void slot_append_keys_fingerprint();

  /**
   * @details Copy the mailaddress of selected key to clipboard.
   * Method for keylists contextmenu.
   */
  void slot_copy_mail_address_to_clipboard();

  /**
   * @details Copy the mailaddress of selected key to clipboard.
   * Method for keylists contextmenu.
   */
  void slot_copy_default_uid_to_clipboard();

  /**
   * @details Copy the mailaddress of selected key to clipboard.
   * Method for keylists contextmenu.
   */
  void slot_copy_key_id_to_clipboard();

  /**
   * @details Open key management dialog.
   */
  void slot_open_key_management();

  /**
   * @brief
   *
   */
  void slot_default_file_tab();

  /**
   * @details Open File Opera Tab
   */
  void slot_open_file_tab();

  /**
   * @details Open settings-dialog.
   */
  void slot_open_settings_dialog();

  /**
   * @brief Open the settings dialog and return it, so a caller can preselect a
   * page. The dialog is not modal and shows itself; it owns its own lifetime.
   */
  SettingsDialog* open_settings_dialog();

  /**
   * @details Replace double linebreaks by single linebreaks in currently active
   * tab.
   */
  void slot_clean_double_line_breaks();

  /**
   * @details Disable tab related actions, if number of tabs is 0.
   * @param index the current tab index, -1 when no tab is open
   */
  void slot_switch_menu_control_mode(int index);

  /**
   * @brief Runs the operation a mounted tab view asked for.
   *
   * Triggers the Operations menu's own entry, and only while it is enabled,
   * so a request from inside a document is the menu bar's operation, under
   * the menu bar's conditions, rather than a second way to start one.
   */
  void slot_page_requested_crypto_operation(const QString& operation);

  /// Re-evaluates the crypto menu after the open document changed kind.
  void slot_page_crypto_operations_changed();

  /// Which operations the CURRENT document admits of, as a menu mask.
  /// All of them when no view has an opinion, so silence never disables
  /// anything.
  [[nodiscard]] auto current_page_state_mask() const -> unsigned int;

  /**
   * @details Point the View menu's direction submenu at the tab it applies to.
   *
   * Fills the placeholder with the current page's own three mode actions rather
   * than with copies of them, so this menu and the editor's context menu are
   * the same objects and cannot drift apart. Empties and disables it when the
   * current tab is not a text page.
   */
  void sync_text_direction_action();

  /// Tells the Status Panel whether the current tab asked for it compact.
  void sync_status_dock_context();

  /**
   * @details
   */
  void slot_set_owner_trust_level_of_key();

  /**
   * @brief Offer to look up the keys of signatures that could not be checked,
   * when a module answers such a search.
   *
   * @param fprs fingerprints of the missing signing keys
   */
  void slot_verifying_unknown_signature_helper(const QStringList& fprs);

  /**
   * @brief Post analysed results to the Status Panel as one report.
   *
   * @param opera_results the results, as snapshotted after the wait
   * @param context what the call site knows beyond them: every expected
   *        input, and what became of each output
   */
  void slot_result_analyse_show_helper(
      const QList<GpgOperaResult>& opera_results,
      const InfoBoardBatchContext& context = {});

  /**
   * @brief
   *
   * @param status
   * @param text
   */
  void slot_refresh_info_board(int status, const QString& text);

  /**
   * @brief Refresh the Info Board from a module operation result. When the
   * params carry a structured `result_cards` payload, it is decoded into cards
   * and rendered with the rich card layout; otherwise this falls back to the
   * plain-text `result`/`result_status` path.
   *
   * @param params the module event callback params
   */
  void slot_refresh_info_board_from_module(const Module::Event::Params& params);

  /**
   * @brief Put the first usable output into the current document.
   *
   * @param results the operation's results
   * @param page the tab the operation's input came from, which is where its
   *        output goes: not whichever tab is current when it finishes
   * @param context when given, receives what became of each result's output
   *        (applied, withheld, not produced, or could not be applied)
   */
  void slot_gpg_opera_buffer_show_helper(
      const QList<GpgOperaResult>& results, const QPointer<QWidget>& page,
      InfoBoardBatchContext* context = nullptr);

  /**
   * @details refresh and enable specify crypto-menu actions.
   */
  void slot_update_crypto_operations_menu(unsigned int mask);

  /**
   * @brief Enable the crypto actions that the checked keys and the current tab
   * allow, and explain a blocked Encrypt in its tooltip.
   *
   * @param mask the operations to consider
   */
  void slot_update_operations_menu_by_checked_keys(unsigned int mask);

  /**
   * @brief
   *
   * @param event
   */
  void slot_popup_menu_by_key_list(QContextMenuEvent* event, KeyTable*);

  /**
   * @brief Rebuild the "Add To Category" submenu for the current selection.
   *
   * @param channel active key database channel
   * @param current_tab_id object name of the key table the menu opened over
   */
  void populate_key_category_menu(int channel, const QString& current_tab_id);

  /**
   * @brief
   *
   */
  void slot_open_file_tab_with_directory();

  /**
   * @brief Open a `.gfp` in a new window, as a temporary profile.
   *
   * Temporary in the sense that nothing is added to this computer: it is
   * unpacked, used, and on closing the user says whether the changes go back
   * into the file. Profiles this computer keeps are the profile manager's job.
   */
  void slot_open_profile_package();

  /**
   * @brief Open every package the system has handed over since last asked.
   *
   * macOS reuses a running instance rather than starting a second one, so a
   * double-clicked package reaches this process as an event instead of some new
   * process's command line. Draining rather than taking one, because several
   * can be selected at once and because the connection is made after the window
   * exists, by which time some may already be waiting.
   */
  void slot_drain_pending_documents();

  /**
   * @brief Write the profile this window is using into a single file.
   *
   * Only ever this window's profile: its key is already resident here, while
   * another profile's is on disk behind whatever protects it, and a key sealed
   * by this computer's keychain could not be opened by a file carried
   * elsewhere. Exporting a different profile means opening it first.
   */
  void slot_export_profile();

  /**
   * @brief Pack this profile as the accepted Export Profile @p dialog says.
   */
  void export_profile(const ProfileExportDialog* dialog);

  /**
   * @brief Rebuild the recently-opened submenu from what is on disk.
   *
   * Rebuilt on the way open rather than kept up to date: each process stamps
   * its own profile's marker, so another window opening a profile is a change
   * this one is never told about.
   */
  void slot_refresh_recent_profiles();

 private:
  /**
   * @brief Register the Host's own commands, bound to this window.
   *
   * Before the actions are created, because the catalogued menu entries
   * invoke through the registry rather than connecting to a slot directly.
   */
  void register_host_commands();

  /// Invoke a Host command on the active document, as a menu entry does.
  void invoke_host_command(const char* id);

  /// The same, with the arguments given rather than derived: for a host
  /// command whose arguments are not the current-document target.
  void invoke_host_command(const char* id, const QCborMap& args);

  /**
   * @brief Open one package in a new window, wherever the request came from.
   *
   * Shared by the Profiles menu and by the documents the system hands over, so
   * that opening one from the menu and double-clicking it cannot drift apart.
   *
   * @param path the package
   */
  void open_profile_package_path(const QString& path);

  /**
   * @brief Act on a profile file the user opened from the file panel.
   *
   * Separate from open_profile_package_path() because the two requests do not
   * say the same thing: a document handed over by the system, or picked in the
   * profile chooser, is already an instruction to open it, while a
   * double-click in the file browser is only a way of pointing at a file — so
   * this one asks whether it is to be opened or imported.
   *
   * @param path the package
   */
  void handle_profile_package_from_file_view(const QString& path);

  TextEdit* edit_{};          ///< Tabwidget holding the edit-windows
  QMenu* file_menu_{};        ///<  Submenu for file-operations
  QMenu* edit_menu_{};        ///<  Submenu for text-operations
  QMenu* crypt_menu_{};       ///<  Submenu for crypt-operations
  QMenu* advance_menu_{};     ///<  Submenu for help-operations
  QMenu* help_menu_{};        ///<  Submenu for help-operations
  QMenu* key_menu_{};         ///<  Submenu for key-operations
  QMenu* view_menu_{};        ///<  Submenu for view operations
  QMenu* import_key_menu_{};  ///<  Submenu for import operations
  QMenu* workspace_menu_{};   ///<
  QMenu* open_menu_{};

  /// Everything that opens, makes or produces a profile. Its own menu because
  /// a profile is the whole of what a window is looking at, not a file it has
  /// open.
  QMenu* profile_menu_{};
  QMenu* recent_profile_menu_{};

  /// Opens the profile chooser. Distinct from workspace_menu_ above, which
  /// chooses which *view* opens at startup and has nothing to do with profiles.
  QAction* open_profile_act_{};
  QAction* open_package_act_{};
  QAction* new_profile_act_{};
  QAction* new_temp_profile_act_{};
  QAction* import_profile_act_{};
  QAction* export_profile_act_{};

  QToolBar* crypt_tool_bar_{};  ///<  Toolbar holding crypt actions
  QToolBar* file_tool_bar_{};   ///<  Toolbar holding file actions
  QToolBar* edit_tool_bar_{};   ///<  Toolbar holding edit actions
  QToolBar*
      special_edit_tool_bar_{};  ///<  Toolbar holding special edit actions
  QToolBar* key_tool_bar_{};     ///<  Toolbar holding key operations
  QToolButton*
      import_button_{};  ///<  Tool button for import dropdown menu in toolbar
  QToolButton* generate_button_{};   ///<
  QToolButton* open_button_{};       ///<
  QToolButton* workspace_button_{};  ///<

  /// Tool buttons grouping the variants of one crypto operation.
  QList<QPointer<QToolButton>> crypt_family_buttons_;

  QDockWidget* key_list_dock_{};  ///<  Encrypt Dock
  QDockWidget* info_board_dock_{};
  StatusDockPresenter* status_dock_presenter_{};  ///< Expanded / Collapsed

  QAction* new_tab_act_{};               ///<  Action to create new tab
  QAction* switch_tab_up_act_{};    ///<  Ctrl+Tab: most recently used order
  QAction* switch_tab_down_act_{};  ///<  Ctrl+Shift+Tab: back again
  QAction* next_tab_act_{};         ///<  Ctrl+PgDown: next tab, left to right
  QAction* previous_tab_act_{};     ///<  Ctrl+PgUp: previous tab
  QAction* show_open_tabs_act_{};   ///<  the searchable list of open tabs
  QAction* full_screen_act_{};      ///<  enters or leaves full screen
  QAction* browser_file_act_{};          ///<  Action to open file browser
  QAction* browser_dir_act_{};           ///<  Action to open file browser
  QAction* browser_act_{};               ///<  Action to open file browser
  QAction* save_act_{};                  ///<  Action to save file
  QAction* save_as_act_{};               ///<  Action to save file as
  QAction* print_act_{};                 ///<  Action to print
  QAction* close_tab_act_{};             ///<  Action to print
  QAction* close_all_tabs_act_{};        ///<  Action to close every tab
  QAction* quit_act_{};                  ///<  Action to quit application
  QAction* sym_encrypt_act_{};           ///<  Action to symmetric encrypt text
  QAction* encrypt_act_{};               ///<  Action to encrypt text
  QAction* encrypt_sign_act_{};          ///<  Action to encrypt and sign text
  QAction* decrypt_verify_act_{};        ///<  Action to encrypt and sign text
  QAction* decrypt_act_{};               ///<  Action to decrypt text
  QAction* sign_act_{};                  ///<  Action to sign text
  QAction* verify_act_{};                ///<  Action to verify text
  QAction* import_key_from_edit_act_{};  ///<  Action to import key from edit
  QAction* clean_double_line_breaks_act_{};  ///<  Action to remove double
  QAction* generate_key_pair_act_{};
  QAction* quick_generate_key_act_{};

  QAction* module_controller_open_act_{};      ///<
  QAction* smart_card_controller_open_act_{};  ///<

  QAction* append_selected_keys_act_{};  ///< Action to append selected keys
                                         ///< to edit
  QAction* append_key_fingerprint_to_editor_act_{};  ///<
  QAction* append_key_create_date_to_editor_act_{};  ///<
  QAction* append_key_expire_date_to_editor_act_{};  ///<

  QAction* copy_mail_address_to_clipboard_act_{};  ///< Action to copy mail to
                                                   ///< clipboard
  QAction* copy_key_id_to_clipboard_act_{};        ///<
  QAction* copy_key_default_uid_to_clipboard_act_{};  ///<

  QMenu* add_key_2_category_menu_{};       ///< Submenu: add key to category
  QAction* set_owner_trust_of_key_act_{};  ///<

  QAction* open_key_management_act_{};  ///< Action to open key management
  QAction* forget_passphrases_act_{};   ///< Forget every cached passphrase
  QAction* copy_act_{};                 ///< Action to copy text
  QAction* quote_act_{};                ///< Action to quote text
  QAction* cut_act_{};                  ///< Action to cut text
  QAction* paste_act_{};                ///< Action to paste text
  QAction* select_all_act_{};           ///< Action to select whole text
  QAction* find_act_{};                 ///< Action to find text
  QAction* undo_act_{};                 ///< Action to undo last action
  QAction* redo_act_{};                 ///< Action to redo last action
  QAction* zoom_in_act_{};              ///< Action to zoom in
  QAction* zoom_out_act_{};             ///< Action to zoom out
  QMenu* text_direction_menu_{};        ///< View menu placeholder showing the
                                        ///< current tab's direction actions
  QAction* about_act_{};                ///< Action to open about dialog
  QAction* open_settings_act_{};        ///< Action to open settings dialog
  QAction* show_key_details_act_{};     ///< Action to open key-details dialog
  QAction* key_notes_act_{};            ///< Action to open a key's note
  QAction* start_wizard_act_{};         ///< Action to open the wizard
  QAction* import_key_from_file_act_{};       ///<
  QAction* import_key_from_clipboard_act_{};  ///<
  QAction* show_log_view_act_{};              ///<

  StatusIndicatorBar* status_indicator_bar_ =
      nullptr;  ///< profile, engine and portable/installed, bottom right

  QMap<int, QString> engine_versions_;    ///< engine version per channel, once
                                          ///< known; fetched off the GUI thread
  quint64 engine_status_generation_ = 0;  ///< newest engine status request

  KeyList* m_key_list_{};          ///<
  InfoBoardWidget* info_board_{};  ///<
  QMap<QString, QPointer<QAction>> buffered_actions_;

  QMenu* popup_menu_;

  int restart_mode_{0};                  ///<
  bool show_wizard_on_startup_ = false;  ///<
  bool wizard_checked_ = false;          ///<
  unsigned int operations_menu_mask_ = ~0;
  /// What the CURRENT TAB's type can do, kept apart from the mask above
  /// because that one is overwritten wholesale whenever the key list changes.
  unsigned int tab_type_menu_mask_ = ~0;

  /**
   * @details Create actions for the main-menu and the context-menu of the
   * keylist.
   */
  void create_actions();

  /**
   * @details create the menu of the main-window.
   */
  void create_menus();

  /**
   * @details Create edit-, crypt- and key-toolbars.
   */
  void create_tool_bars();

  /**
   * @details Create statusbar of mainwindow.
   */
  void create_status_bar();

  /**
   * @details Create keylist- and attachment-dockwindows.
   */
  void create_dock_windows();

  /**
   * @details Load settings from ini-file.
   */
  void restore_settings();

  /**
   * @brief Create a action object
   *
   * @param id
   * @param name
   * @param icon
   * @param too_tip
   * @return QAction*
   */
  auto create_action(const QString& id, const QString& name,
                     const QString& icon, const QString& too_tip,
                     const QList<QKeySequence>& shortcuts = {}) -> QAction*;

  /**
   * @brief Check a module operation's reply for an error.
   *
   * @param p the reply: "ret" is the module's return code ("0" success, "-2"
   *        the module has already told the user), "err" an error message
   * @return true when the operation failed (the caller stops there), false
   *         when it succeeded
   */
  auto handle_module_error(Module::Event::Params p) -> bool;

  /// Routes a crypto action to the file, text or module-owned flavour of the
  /// current tab. Nothing happens when there is no tab. @p operation is its
  /// name ("decrypt"), which a module's page must say applies.
  void dispatch_general_op(
      const char* operation, const std::function<void(FilePage*)>& on_file,
      const std::function<void()>& on_text,
      const std::function<void(const QString&)>& on_custom);

  /// The module event id a tab of @p type is sent for one operation, spelled
  /// from the same table that decides which menu entries are enabled.
  /// @param operation one OperationMenu bit, symmetric encryption excluded
  static auto custom_op_event_id(const QString& type,
                                 OperationMenu::OperationType operation)
      -> QString;

  /// The tab a custom operation runs on, or nullptr after telling the user why
  /// it cannot: no tab, or no module listening for @p event_id.
  auto custom_op_page(const QString& event_id, const QString& unsupported)
      -> QPointer<QWidget>;

  /// Sends @p params, plus the current channel, to the module listening for
  /// @p event_id, behind a waiting dialog. @p on_result handles a successful
  /// answer before the Info Board shows it; @p on_error, if given, a failed
  /// one.
  void run_custom_op(
      const QString& event_id, const QString& waiting_title,
      Module::Event::Params params,
      const std::function<void(Module::Event::Params&)>& on_result,
      const std::function<void()>& on_error = {});

  /// The usual answer to a custom operation: its output replaces the page.
  auto apply_custom_op_data(const QPointer<QWidget>& page)
      -> std::function<void(Module::Event::Params&)>;

  /**
   * @brief
   *
   * @param paths
   * @return true
   * @return false
   */
  auto check_read_file_paths_helper(const QStringList& paths) -> bool;

  /**
   * @brief Runs @p op on what @p page has selected, as the menu bar asks.
   *
   * A folder is worked on file by file for every operation but encrypting,
   * which packs it into one archive unless the page encrypts folders file by
   * file (FilePage::IsEachFileInside()).
   *
   * @param page the file page
   * @param op encrypt, decrypt, sign, verify, or one of the combined two
   */
  void run_file_selection(FilePage* page, GpgOperation op);

  /**
   * @brief Does @p op to each file of @p paths, folders with all the files
   * inside them, as one batch.
   *
   * Looks through the selection off the GUI thread, asks once, then runs the
   * files. Results go beside their files, or in a folder beside each folder
   * (SettingItems::kFolderBatchResults).
   *
   * @param paths the chosen files and folders
   * @param op encrypt, decrypt, sign, verify, or one of the combined two
   * @param ascii armored output when encrypting or signing
   */
  void exec_selection_batch_helper(const QStringList& paths, GpgOperation op,
                                   bool ascii);

  /**
   * @brief Shows what a folder batch found and asks to start it.
   *
   * @param scan what the selection holds for the operation
   * @param op the operation
   * @param where where the results of files found in a folder go
   * @return nothing when declined; otherwise whether outputs already there
   * are replaced (true) or their files skipped (false)
   */
  auto confirm_folder_batch_helper(const Shell::FolderBatchScan& scan,
                                   GpgOperation op,
                                   Shell::FolderBatchOutput where)
      -> std::optional<bool>;

  /**
   * @brief
   *
   * @param paths
   * @return true
   * @return false
   */
  auto check_write_file_paths_helper(const QStringList& paths,
                                     bool ask_to_replace = true) -> bool;

  /// Gives each input a staged output in @p contexts, archives in category 1
  /// and single files in 0. False, with the staging removed, when an output
  /// path cannot be written.
  /// With @p outputs, input i goes to outputs[i], and what is there already
  /// is replaced without asking: the caller asked once for all of them.
  auto stage_file_outputs(const QStringList& paths, GpgOperation op,
                          GpgOperaContextBasement& contexts,
                          QList<SafeOutputPath>& safe_outputs,
                          const QStringList& outputs = {}) -> bool;

  /**
   * @brief Check that @p keys is not empty and every key passes
   * @p capability_check, telling the user when not.
   *
   * @param keys the checked keys
   * @param capability_check what each key must be able to do
   * @param capability_err_string the message shown for a key that fails
   * @return @p keys when all pass, otherwise an empty list
   */
  auto check_keys_helper(
      const GpgAbstractKeyPtrList& keys,
      const std::function<bool(const GpgAbstractKeyPtr&)>& capability_check,
      const QString& capability_err_string) -> GpgAbstractKeyPtrList;

  /**
   * @brief check_keys_helper for encryption recipients, naming the recipient
   * that cannot be encrypted to and why (e.g. its subkey expired on a date).
   *
   * @param keys the checked recipients
   * @return the keys, or empty after telling the user what is wrong
   */
  auto check_encrypt_keys_helper(const GpgAbstractKeyPtrList& keys)
      -> GpgAbstractKeyPtrList;

  /**
   * @brief Warn before encrypting to a mix of post-quantum and classical
   * recipients. Allowed, but the post-quantum protection does not hold for
   * such a message.
   *
   * @param keys the checked recipients
   * @return false if the user cancelled
   */
  auto confirm_recipient_mix_helper(const GpgAbstractKeyPtrList& keys) -> bool;

  /**
   * @brief Whether the key list still shows the key database @p channel.
   *
   * An operation takes its keys from one database and must run on that one.
   * The key databases can be reloaded while a prompt is open, moving the key
   * list to another channel; the operation is then not started, and the user
   * is told why.
   *
   * @param channel the channel the operation's keys were taken from
   * @return false, after saying so, when the key list has moved on
   */
  auto same_key_database_helper(int channel) -> bool;

  /**
   * @brief The key a module's view says @p page would be signed with, when it
   * names one that can sign in @p channel.
   *
   * @return that key alone, or an empty list
   */
  auto preferred_signer_helper(QWidget* page, int channel)
      -> GpgAbstractKeyPtrList;

  /**
   * @brief For the rPGP engine, let the user pin a specific encryption subkey
   * per recipient when a recipient exposes more than one usable (non-revoked)
   * encryption subkey. Mirrors the signing-key picker ambiguity gate.
   *
   * When no choice is needed (single usable encryption subkey, or a non-rPGP
   * engine), @p keys is returned unchanged and the engine auto-selects a valid
   * subkey.
   *
   * @param keys the validated recipient keys.
   * @param canceled set to true when the user dismissed the picker.
   * @return the (possibly subkey-pinned) recipient keys.
   */
  auto resolve_encrypt_recipients_helper(const GpgAbstractKeyPtrList& keys,
                                         bool& canceled)
      -> GpgAbstractKeyPtrList;

  /**
   * @brief The checked keys that can sign, telling the user which were left
   * out and why.
   *
   * @param keys the keys checked in the key list.
   * @param canceled set to true when the user declined to go on without the
   * keys left out.
   * @return the usable signing keys, possibly none.
   */
  auto usable_sign_keys_helper(const GpgAbstractKeyPtrList& keys,
                               bool& canceled) -> GpgAbstractKeyPtrList;

  /**
   * @brief Let the user pick the signing key(s) or a specific signing subkey
   * when none was given or a key has more than one usable signing subkey.
   *
   * Otherwise @p keys is returned unchanged and the engine auto-selects the
   * signing subkey.
   *
   * @param channel the key database the keys come from.
   * @param keys the sign-capable keys checked in the key list.
   * @param canceled set to true when the user dismissed the picker.
   * @return the (possibly subkey-pinned) signing keys.
   */
  auto resolve_sign_keys_helper(int channel, const GpgAbstractKeyPtrList& keys,
                                bool& canceled) -> GpgAbstractKeyPtrList;

  /**
   * @brief When the user opted in (basic/confirm_multiple_recipients), ask
   * before encrypting to more than one recipient, listing them all.
   *
   * @param keys the checked recipients.
   * @return false when the user declined.
   */
  auto confirm_recipients_helper(const GpgAbstractKeyPtrList& keys) -> bool;

  /**
   * @brief Append why an action is unavailable to its tooltip, or restore the
   * plain tooltip when reason is empty.
   *
   * @param act the action
   * @param reason one sentence, or empty
   */
  void set_action_block_reason(QAction* act, const QString& reason);

  /**
   * @brief Show what an action does in the current tab, when the tab's view
   * gives it its own meaning, or restore its usual tooltip on nullopt.
   *
   * @param act the action
   * @param tip the view's tooltip for it, or nullopt
   */
  void set_action_context_tip(QAction* act, const std::optional<QString>& tip);

  /**
   * @brief Run the prepared operations behind a waiting dialog and show their
   * results.
   *
   * @param task the dialog title
   * @param contexts the operations and where their results go
   * @return true when there was at least one result and every one succeeded
   */
  auto exec_operas_helper(
      const QString& task,
      const QSharedPointer<GpgOperaContextBasement>& contexts) -> bool;

  /**
   * @brief Offer @p text to the modules' decoders (see CodecStage), behind the
   * usual waiting dialog, and wait for the answer.
   *
   * A decoder may run a memory-hard derivation, so the stage runs off the
   * GUI thread; the dialog is deferred, so in the common case none appears.
   */
  auto exec_decoder_stage_helper(const QString& text) -> CodecStageResult;

  /**
   * @brief Decrypt (or decrypt-verify) the OpenPGP message a decoder
   * recovered, reporting the decoder's card ahead of the OpenPGP result.
   *
   * @return true if every operation succeeded.
   */
  auto exec_decoded_decrypt_helper(
      const QString& task,
      const QSharedPointer<GpgOperaContextBasement>& contexts,
      const CodecStageResult& decoded) -> bool;

  /**
   * @brief Show a decoder's or an encoder's failure: one card, one message,
   * and no OpenPGP operation after it.
   */
  void show_codec_failure_helper(const QString& operation,
                                 const CodecStageResult& failed);

  /**
   * @brief Encrypt (and optionally sign) the current tab's text as binary
   * OpenPGP, then replace the tab's content with what encoder @p encoder
   * makes of it. The Host's key selection applies: the checked keys, or a
   * passphrase when none are checked and it is not signing.
   *
   * @param encoder a kOutputEncoder command
   * @param sign also sign; requires a recipient key
   */
  void exec_encoded_encrypt_helper(const QString& encoder, bool sign);

  /**
   * @brief Resolve the checked keys into encryption recipients for @p contexts.
   *
   * No checked key means symmetric encryption: @p contexts gets no keys and the
   * answer is true.
   *
   * @param contexts receives the recipients in its keys field
   * @return false when a checked key cannot encrypt or the user cancelled
   */
  auto encrypt_operation_key_validate(
      const QSharedPointer<GpgOperaContextBasement>& contexts) -> bool;

  /**
   * @brief
   *
   * @param contexts
   * @return true
   * @return false
   */
  auto sign_operation_key_validate(
      const QSharedPointer<GpgOperaContextBasement>& contexts) -> bool;

  /**
   * @brief
   *
   */
  auto check_and_notify_invalid_key_dbs() -> void;

  /**
   * @brief Slot to show log view
   *
   */
  auto slot_show_log_view() -> void;

  /**
   * @brief
   *
   */
  void slot_update_engine_status();

  /**
   * @brief
   *
   */
  void apply_default_layout();

  /**
   * @brief
   *
   */
  void apply_tool_bar_appearance();

  /**
   * @brief Commit every staged output to its final path, stopping at the
   * first one that cannot be committed.
   *
   * @param outputs
   * @param committed receives the final paths that were already committed
   *        before a failure; those are in place and cannot be rolled back
   * @param failed_index receives the index of the output that failed
   * @param failed_step receives which step of its commit failed
   * @return true if every output was committed
   */
  auto commit_safe_output_files(const QList<SafeOutputPath>& outputs,
                                QStringList& committed,
                                qsizetype* failed_index = nullptr,
                                SafeOutputCommitStep* failed_step = nullptr)
      -> bool;

  /**
   * @brief
   *
   * @param task
   * @param contexts
   * @param safe_outputs
   */
  void exec_file_operas_helper(
      const QString& task,
      const QSharedPointer<GpgOperaContextBasement>& contexts,
      const QList<SafeOutputPath>& safe_outputs);
};

}  // namespace GpgFrontend::UI
