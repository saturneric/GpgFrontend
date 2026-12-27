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

#include <array>

#include "core/function/SettingItem.h"

/**
 * @file SettingCatalog.h
 * @brief Every application setting, once.
 *
 * Read a setting through its entry here -- `SettingItems::kDefaultEngine
 * .Read(settings)` -- rather than by spelling its key. The key, the default,
 * and every policy that used to be a string list somewhere else live in one
 * row, so renaming a key, changing a default or deciding whether a setting
 * travels is one edit that every reader sees.
 *
 * Titles are marked for translation with a literal context on purpose: a
 * context held in a constant makes lupdate skip the call without a word.
 */

namespace GpgFrontend::SettingItems {

// Spelled out rather than pulled in with `using enum`: this is built as C++17.
constexpr auto kENGINE = SettingGroup::kENGINE;
constexpr auto kRPGP = SettingGroup::kRPGP;
constexpr auto kBEHAVIOUR = SettingGroup::kBEHAVIOUR;
constexpr auto kAPPEARANCE = SettingGroup::kAPPEARANCE;
constexpr auto kDIAGNOSTICS = SettingGroup::kDIAGNOSTICS;
constexpr auto kSECURITY = SettingGroup::kSECURITY;
constexpr auto kNETWORK = SettingGroup::kNETWORK;
constexpr auto kWORKSPACE = SettingGroup::kWORKSPACE;
constexpr auto kLAYOUT = SettingGroup::kLAYOUT;

constexpr auto kNoRestart = SettingRestart::kNONE;
constexpr auto kUIRestart = SettingRestart::kUI;
constexpr auto kCoreRestart = SettingRestart::kCORE;

constexpr auto kProfile = SettingLocality::kPROFILE;
constexpr auto kMachine = SettingLocality::kMACHINE;

// ------------------------------------------------- OpenPGP engine and GnuPG

inline constexpr StringSetting kDefaultEngine{
    {.key = "basic/default_engine",
     .group = kENGINE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Default OpenPGP engine"),
     .restart = kCoreRestart,
     .inheritable = true},
    "GNUPG"};

/// The engine that uses smart cards, GNUPG or RPGP: read it through
/// SmartCardEngine(), which knows whether there is a choice at all.
inline constexpr StringSetting kSmartCardEngine{
    {.key = "engine/smart_card_engine",
     .group = kENGINE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Engine that uses smart cards"),
     .inheritable = true},
    "GNUPG"};

inline constexpr BoolSetting kUseCustomGnuPGInstallPath{
    {.key = "gnupg/use_custom_gnupg_install_path",
     .group = kENGINE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Use a custom GnuPG installation"),
     .restart = kCoreRestart,
     .locality = kMachine,
     .inheritable = true},
    false};

inline constexpr StringSetting kCustomGnuPGInstallPath{
    {.key = "gnupg/custom_gnupg_install_path",
     .group = kENGINE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Custom GnuPG installation"),
     .restart = kCoreRestart,
     .locality = kMachine,
     .inheritable = true},
    ""};

inline constexpr BoolSetting kEnableGpgmeDebugLog{
    {.key = "gnupg/enable_gpgme_debug_log",
     .group = kENGINE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "GPGME debug log"),
     .restart = kCoreRestart,
     .inheritable = true},
    false};

inline constexpr BoolSetting kKillAllGnuPGDaemonAtClose{
    {.key = "gnupg/kill_all_gnupg_daemon_at_close",
     .group = kENGINE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Stop GnuPG daemons on exit"),
     .inheritable = true},
    true};

inline constexpr BoolSetting kNonAsciiAtFileOperation{
    {.key = "gnupg/non_ascii_at_file_operation",
     .group = kENGINE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Binary output for file operations"),
     .inheritable = true},
    true};

/// How many files of a batch are encrypted, decrypted, signed or verified at
/// once; 0 lets the application choose from the number of cores, 1 is one at
/// a time. GnuPG decrypts and signs one at a time whatever is chosen.
inline constexpr IntSetting kParallelFileOperations{
    {.key = "general/parallel_file_operations",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Files processed at the same time"),
     .inheritable = true},
    0};

/// Where a batch puts the results of the files it found inside a folder: 0
/// beside each file, 1 in a new folder beside the folder that mirrors its
/// tree. A file chosen itself always has its result beside it.
inline constexpr IntSetting kFolderBatchResults{
    {.key = "general/folder_batch_results",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Results of a folder's files"),
     .inheritable = true},
    0};

/// What the desktop packs a folder into before encrypting it: "tar", or
/// "zip" as the phone writes by default. Either is unpacked whatever this
/// says; older versions unpack only a tar.
inline constexpr StringSetting kDesktopFolderArchiveFormat{
    {.key = "general/folder_archive_format",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Archive for encrypted folders"),
     .inheritable = true},
    "tar"};

inline constexpr BoolSetting kForbidAllGnuPGConnection{
    {.key = "network/forbid_all_gnupg_connection",
     .group = kENGINE,
     .title =
         QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Keep GnuPG offline"),
     .inheritable = true},
    false};

inline constexpr BoolSetting kClearGpgPasswordCache{
    {.key = "basic/clear_gpg_password_cache",
     .group = kENGINE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Forget cached passphrases on exit"),
     .inheritable = true},
    true};

// ----------------------------------------------------------------- rPGP

inline constexpr Int64Setting kPasswordCacheTtl{
    {.key = "engine/password_cache_ttl",
     .group = kRPGP,
     .title =
         QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Passphrase cache time"),
     .inheritable = true},
    600};

inline constexpr Int64Setting kPasswordCacheMaxTtl{
    {.key = "engine/password_cache_max_ttl",
     .group = kRPGP,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Longest passphrase cache time"),
     .inheritable = true},
    7200};

inline constexpr IntSetting kPassphrasePromptTimeout{
    {.key = "engine/passphrase_prompt_timeout",
     .group = kRPGP,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Passphrase prompt timeout"),
     .inheritable = true},
    60};

inline constexpr IntSetting kPassphraseRequesterGraceMs{
    {.key = "engine/passphrase_requester_grace_ms",
     .group = kRPGP,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Passphrase requester grace period"),
     .inheritable = true},
    5000};

inline constexpr StringSetting kArgon2S2kProfile{
    {.key = "engine/argon2_s2k_profile",
     .group = kRPGP,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Argon2 key derivation strength"),
     .inheritable = true},
    "high_memory"};

// ------------------------------------------------------- everyday behaviour

inline constexpr BoolSetting kConfirmImportKeys{
    {.key = "basic/confirm_import_keys",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Confirm before importing keys"),
     .inheritable = true},
    true};

inline constexpr BoolSetting kSingleRecipientMode{
    {.key = "basic/single_recipient_mode",
     .group = kBEHAVIOUR,
     .title =
         QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Single recipient mode"),
     .inheritable = true},
    false};

inline constexpr BoolSetting kConfirmMultipleRecipients{
    {.key = "basic/confirm_multiple_recipients",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Confirm encrypting to several recipients"),
     .inheritable = true},
    false};

inline constexpr BoolSetting kRememberCheckedKeys{
    {.key = "basic/remember_checked_keys",
     .group = kBEHAVIOUR,
     .title =
         QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Remember checked keys"),
     .inheritable = true},
    false};

/// The phone's remembered signing key, a fingerprint. Remembering it never
/// turns signing on: whether an encryption is signed is chosen each session.
inline constexpr StringSetting kPreferredSigner{
    {.key = "mobile/preferred_signer",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Preferred signing key")},
    ""};

/// Retired with the phone's old operation buttons: its PGP button's menu now
/// offers every operation. Nothing reads or offers it; kept in the catalog
/// only because a profile may still carry it.
inline constexpr StateSetting kShowEncryptSign{
    .key = "mobile/show_encrypt_sign",
    .group = kBEHAVIOUR,
    .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Encrypt & Sign")};

/// Other applications -- mail applications -- may ask the phone for OpenPGP
/// operations (its OpenPGP API), each once the person has allowed it. Stays on
/// the device: the applications it names are this one's.
inline constexpr BoolSetting kOpenPgpApi{
    {.key = "mobile/openpgp_api",
     .group = kSECURITY,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Other apps"),
     .description = QT_TRANSLATE_NOOP(
         "GpgFrontend::SettingItem",
         "Let apps you allow, such as mail apps, use your keys."),
     .locality = kMachine},
    true};

/// The applications allowed to use the phone's OpenPGP API: a JSON array of
/// {package, cert, label, allowed}, cert the SHA-256 of the signing
/// certificate it was allowed with.
inline constexpr StateSetting kOpenPgpApiApps{
    .key = "mobile/openpgp_api_apps",
    .group = kSECURITY,
    .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Allowed apps"),
    .locality = kMachine};

/// Retired with the phone's old operation buttons, like kShowEncryptSign.
inline constexpr StateSetting kShowDecryptVerify{
    .key = "mobile/show_decrypt_verify",
    .group = kBEHAVIOUR,
    .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Decrypt & Verify")};

/// The phone's operation menus offer encrypting with a passphrase too.
inline constexpr BoolSetting kShowSymmetricEncrypt{
    {.key = "mobile/show_symmetric_encrypt",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Encrypt with a passphrase"),
     .description = QT_TRANSLATE_NOOP(
         "GpgFrontend::SettingItem",
         "Offer encrypting to a passphrase instead of to keys.")},
    false};

/// Retired with the phone's old Encrypt button, like kShowEncryptSign. It held
/// what that button did: "encrypt", "encrypt_sign" or "symmetric".
inline constexpr StateSetting kDefaultEncryptOperation{
    .key = "mobile/default_encrypt_operation",
    .group = kBEHAVIOUR,
    .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Encrypt button")};

/// Retired with the phone's old Decrypt button, like kShowEncryptSign. It held
/// what that button did: "decrypt" or "decrypt_verify".
inline constexpr StateSetting kDefaultDecryptOperation{
    .key = "mobile/default_decrypt_operation",
    .group = kBEHAVIOUR,
    .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Decrypt button")};

/// What the phone packs a folder into before encrypting it: "zip" (opens on
/// any phone) or "tar" (as the desktop packs one).
inline constexpr StringSetting kFolderArchiveFormat{
    {.key = "mobile/folder_archive_format",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Folder archive"),
     .description = QT_TRANSLATE_NOOP(
         "GpgFrontend::SettingItem",
         "What an encrypted folder is packed into: ZIP opens on any phone.")},
    "zip"};

/// Whether the phone keeps its Text page out of screenshots, screen
/// recordings and the recent-apps preview while it is shown. Decrypted text
/// and passphrase prompts are kept out whatever this says.
inline constexpr BoolSetting kProtectTextScreen{
    {.key = "mobile/protect_text_screen",
     .group = kSECURITY,
     .title =
         QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Protect the Text page"),
     .description = QT_TRANSLATE_NOOP(
         "GpgFrontend::SettingItem",
         "Keep it out of screenshots, screen recordings and recent apps.")},
    true};

/// How long the phone may be in the background before decrypted text on its
/// Text page is cleared, in seconds: 0 at once, -1 never. Text the person
/// typed is never cleared.
inline constexpr IntSetting kClearTextInBackground{
    {.key = "mobile/clear_text_in_background",
     .group = kSECURITY,
     .title =
         QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Clear decrypted text"),
     .description = QT_TRANSLATE_NOOP(
         "GpgFrontend::SettingItem",
         "After how long in the background decrypted text is cleared.")},
    300};

/// Whether the files the phone's Files page made or received stay after the
/// application ends, in the profile's own storage. Off, they go with it.
inline constexpr BoolSetting kKeepFiles{
    {.key = "mobile/keep_files",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Keep files after closing"),
     .description = QT_TRANSLATE_NOOP(
         "GpgFrontend::SettingItem",
         "Files made or received stay in the app's private storage, decrypted "
         "ones too, until you remove them.")},
    true};

/// The typeface of the phone's text editor: "system", "mono", "sans" or
/// "serif". Only the editor's: the rest of the app keeps the system's.
inline constexpr StringSetting kEditorFont{
    {.key = "mobile/editor_font",
     .group = kAPPEARANCE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Font"),
     .description = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                      "The typeface of the text editor.")},
    "system"};

/// The size of the phone editor's text, before the system's own text
/// scaling, which applies on top of it.
inline constexpr IntSetting kEditorFontSize{
    {.key = "mobile/editor_font_size",
     .group = kAPPEARANCE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Text size"),
     .description = QT_TRANSLATE_NOOP(
         "GpgFrontend::SettingItem",
         "The size of the text in the editor. The system's text size "
         "applies on top of it.")},
    16};

/// Which way the lines of the phone's text editor run: "auto" (each
/// paragraph by its first letters, OpenPGP text always left to right),
/// "ltr" or "rtl".
inline constexpr StringSetting kEditorDirection{
    {.key = "mobile/editor_direction",
     .group = kAPPEARANCE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Text direction"),
     .description = QT_TRANSLATE_NOOP(
         "GpgFrontend::SettingItem",
         "Which way lines run. Automatic follows each paragraph's own "
         "letters; OpenPGP text always runs left to right.")},
    "auto"};

/// Where the lines of the phone's text editor start: "auto" (as each
/// paragraph runs), "left" or "right".
inline constexpr StringSetting kEditorAlignment{
    {.key = "mobile/editor_alignment",
     .group = kAPPEARANCE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Alignment"),
     .description = QT_TRANSLATE_NOOP(
         "GpgFrontend::SettingItem",
         "Which side lines start at. Automatic follows the text direction.")},
    "auto"};

inline constexpr BoolSetting kUndoableOperations{
    {.key = "basic/undoable_operations",
     .group = kBEHAVIOUR,
     .title =
         QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Undoable operations"),
     .inheritable = true},
    false};

inline constexpr BoolSetting kRestoreTextEditorPage{
    {.key = "basic/restore_text_editor_page",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Restore text editor pages"),
     .inheritable = true},
    true};

/// "file_panel", "text_editor", or the full id of a module's entry on
/// File > Workspace, such as "com.bktus.gpgfrontend.module.email.mailbox".
inline constexpr StringSetting kDefaultWorkspaceAs{
    {.key = "basic/default_workspace_as",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Default workspace view"),
     .inheritable = true},
    "file_panel"};

inline constexpr StringSetting kFilePanelDefaultPathMode{
    {.key = "basic/file_panel_default_path_mode",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "File panel starting folder"),
     .inheritable = true,
     .legacy_key = "basic/home_path_as_file_panel_default_path"},
    ""};

inline constexpr BoolSetting kShowTypeColumn{
    {.key = "file_panel/show_type_column",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Show the file type column"),
     .inheritable = true},
    false};

inline constexpr IntSetting kExpiringSoonDays{
    {.key = "keys/expiring_soon_days",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Days before a key counts as expiring soon"),
     .inheritable = true},
    30};

/// GnuPG's auto-key-retrieve: while verifying, it may download a signer's
/// missing key. The key was network/auto_import_missing_key, which an older
/// Settings window stored as true without asking; the new name leaves that
/// value unread, so every profile starts with this off.
inline constexpr BoolSetting kFetchMissingKeys{
    {.key = "network/fetch_missing_keys",
     .group = kBEHAVIOUR,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Fetch missing keys automatically"),
     // A permission to use the network, given on this computer: a profile
     // package must not give it on another one.
     .locality = kMachine,
     .inheritable = true},
    false};

inline constexpr StringSetting kModuleLoadingPolicy{
    {.key = "basic/module_loading_policy",
     .group = kBEHAVIOUR,
     .title =
         QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Which modules to load"),
     .restart = kCoreRestart,
     // Lets native code run, so it is a decision made on this computer and
     // never one a profile package makes for whoever opens it.
     .locality = kMachine,
     .inheritable = true},
    "only_integrated"};

// -------------------------------------------------- language and appearance

inline constexpr StringSetting kLanguage{
    {.key = "basic/lang",
     .group = kAPPEARANCE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Language"),
     .restart = kUIRestart,
     .inheritable = true},
    ""};

inline constexpr StringSetting kTheme{
    {.key = "appearance/theme",
     .group = kAPPEARANCE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Theme"),
     .restart = kUIRestart,
     .inheritable = true},
    ""};

inline constexpr BoolSetting kShowWizard{
    {.key = "wizard/show_wizard",
     .group = kAPPEARANCE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Show the first-run wizard"),
     .inheritable = true},
    true};

// ------------------------------------------------------------- diagnostics

inline constexpr IntSetting kLogLevel{
    {.key = "advanced/log_level",
     .group = kDIAGNOSTICS,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Log level"),
     .restart = kCoreRestart,
     .inheritable = true,
     .deployment_key = "LogLevel"},
    3};  // GFLogLevel::kCRITICAL: an unset level must not mean debug

inline constexpr IntSetting kLogRingBufferCapacity{
    {.key = "advanced/log_ring_buffer_capacity",
     .group = kDIAGNOSTICS,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Log lines kept in memory"),
     .restart = kCoreRestart,
     .deployment_key = "LogRingBufferCapacity"},
    1024};

/// The log ring buffer's bounds, whichever layer the capacity comes from. The
/// floor keeps a crash report useful; the ceiling keeps the buffer from
/// dominating memory, since every entry is held in RAM.
inline constexpr int kMinLogRingBufferCapacity = 128;
inline constexpr int kMaxLogRingBufferCapacity = 65536;

// ---------------------------------------------------------------- security

inline constexpr IntSetting kSecureLevel{
    {.key = "advanced/secure_level",
     .group = kSECURITY,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Secure level"),
     .restart = kCoreRestart,
     .deployment_key = "SecureLevel"},
    0};

inline constexpr StringSetting kAppKeyProtection{
    {.key = "advanced/app_key_protection",
     .group = kSECURITY,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Application key protection"),
     .restart = kCoreRestart,
     .locality = kMachine,
     .deployment_key = "AppKeyProtection"},
    ""};

/// Superseded by kAppKeyProtection and still read so an older profile
/// resolves the same way; never written.
inline constexpr StringSetting kOSSecretStore{
    {.key = "advanced/os_secret_store",
     .group = kSECURITY,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "System credential store (legacy)"),
     .restart = kCoreRestart,
     .locality = kMachine,
     .deployment_key = "OSSecretStore"},
    ""};

// ----------------------------------------------------------------- network

inline constexpr BoolSetting kProhibitUpdateCheck{
    {.key = "network/prohibit_update_check",
     .group = kNETWORK,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem",
                                "Never check for updates"),
     // Whether to use the network is decided on this computer; a package
     // leaves it at the default, which does not check.
     .locality = kMachine},
    // On until the user chose otherwise: the setup wizard asks, and the update
    // module reads a key that was never stored the same way.
    true};

inline constexpr BoolSetting kProxyEnable{
    {.key = "proxy/enable",
     .group = kNETWORK,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Use a proxy"),
     // A proxy names this computer's network, like its credentials do.
     .locality = kMachine},
    false};

inline constexpr StringSetting kProxyType{
    {.key = "proxy/proxy_type",
     .group = kNETWORK,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Proxy type"),
     .locality = kMachine},
    ""};

inline constexpr StringSetting kProxyHost{
    {.key = "proxy/proxy_host",
     .group = kNETWORK,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Proxy host"),
     .locality = kMachine},
    ""};

inline constexpr IntSetting kProxyPort{
    {.key = "proxy/port",
     .group = kNETWORK,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Proxy port"),
     .locality = kMachine},
    0};

inline constexpr StringSetting kProxyUsername{
    {.key = "proxy/username",
     .group = kNETWORK,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Proxy user name"),
     // A credential does not travel in an exported profile package.
     .locality = kMachine,
     .secret = true},
    ""};

/// Read only to move a password an older version left here, in plain text,
/// into the encrypted settings objects (UI::StoredProxyPassword()).
inline constexpr StringSetting kProxyPassword{
    {.key = "proxy/password",
     .group = kNETWORK,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Proxy password"),
     // A credential does not travel in an exported profile package.
     .locality = kMachine,
     .secret = true},
    ""};

// --------------------------------------------------------------- workspace

inline constexpr StringSetting kWorkspacePath{
    {.key = "workspace/path",
     .group = kWORKSPACE,
     .title = QT_TRANSLATE_NOOP("GpgFrontend::SettingItem", "Workspace folder"),
     .locality = kMachine},
    ""};

// ------------------------------------------------------------------ layout

inline constexpr StateSetting kKeyTabOrder{.key = "keys/key_tab_order",
                                           .group = kLAYOUT};
inline constexpr StateSetting kKeyMgmtTabOrder{.key = "keys/keymgmt_tab_order",
                                               .group = kLAYOUT};
inline constexpr StateSetting kToolboxTabOrder{.key = "keys/toolbox_tab_order",
                                               .group = kLAYOUT};
inline constexpr StateSetting kKeyGroupManageTabOrder{
    .key = "keys/keygroup_manage_tab_order", .group = kLAYOUT};
inline constexpr StateSetting kGlobalColumnsFilter{
    .key = "keys/global_columns_filter", .group = kLAYOUT};
inline constexpr StateSetting kToolboxColumnsFilter{
    .key = "keys/toolbox_columns_filter", .group = kLAYOUT};
inline constexpr StateSetting kCustomCategoryOrder{
    .key = "keys/custom_category_order", .group = kLAYOUT};
/// Retired: the phone's last operation that needed keys, once offered as
/// "Again". Kept only so the phone removes what an earlier version stored
/// (the fingerprints it was done with); nothing reads it.
inline constexpr StateSetting kLastOperation{.key = "mobile/last_operation",
                                             .group = kLAYOUT};

/// Every entry above. A setting missing from here is invisible to every
/// policy that walks the catalog, so a new entry is added in both places;
/// SettingCatalogTest checks that each key appears once.
inline constexpr std::array<const SettingMeta *, 69> kAll = {
    &kDefaultEngine,
    &kSmartCardEngine,
    &kUseCustomGnuPGInstallPath,
    &kCustomGnuPGInstallPath,
    &kEnableGpgmeDebugLog,
    &kKillAllGnuPGDaemonAtClose,
    &kNonAsciiAtFileOperation,
    &kParallelFileOperations,
    &kFolderBatchResults,
    &kDesktopFolderArchiveFormat,
    &kForbidAllGnuPGConnection,
    &kClearGpgPasswordCache,
    &kPasswordCacheTtl,
    &kPasswordCacheMaxTtl,
    &kPassphrasePromptTimeout,
    &kPassphraseRequesterGraceMs,
    &kArgon2S2kProfile,
    &kConfirmImportKeys,
    &kSingleRecipientMode,
    &kConfirmMultipleRecipients,
    &kRememberCheckedKeys,
    &kPreferredSigner,
    &kShowEncryptSign,
    &kShowDecryptVerify,
    &kOpenPgpApi,
    &kOpenPgpApiApps,
    &kShowSymmetricEncrypt,
    &kDefaultEncryptOperation,
    &kDefaultDecryptOperation,
    &kFolderArchiveFormat,
    &kProtectTextScreen,
    &kClearTextInBackground,
    &kKeepFiles,
    &kUndoableOperations,
    &kRestoreTextEditorPage,
    &kDefaultWorkspaceAs,
    &kFilePanelDefaultPathMode,
    &kShowTypeColumn,
    &kExpiringSoonDays,
    &kFetchMissingKeys,
    &kModuleLoadingPolicy,
    &kLanguage,
    &kTheme,
    &kShowWizard,
    &kLogLevel,
    &kLogRingBufferCapacity,
    &kSecureLevel,
    &kAppKeyProtection,
    &kOSSecretStore,
    &kProhibitUpdateCheck,
    &kProxyEnable,
    &kProxyType,
    &kProxyHost,
    &kProxyPort,
    &kProxyUsername,
    &kProxyPassword,
    &kWorkspacePath,
    &kKeyTabOrder,
    &kKeyMgmtTabOrder,
    &kToolboxTabOrder,
    &kKeyGroupManageTabOrder,
    &kGlobalColumnsFilter,
    &kToolboxColumnsFilter,
    &kCustomCategoryOrder,
    &kLastOperation,
    &kEditorFont,
    &kEditorFontSize,
    &kEditorDirection,
    &kEditorAlignment,
};

}  // namespace GpgFrontend::SettingItems

namespace GpgFrontend {

/**
 * @brief The catalog entry for a key.
 *
 * @param key a settings key, group included
 * @return the entry, or null for a key the catalog does not describe -- a
 * module's own settings, window geometry, anything written under a computed
 * key
 */
inline auto FindSetting(const QString &key) -> const SettingMeta * {
  for (const auto *meta : SettingItems::kAll) {
    if (key == QLatin1StringView(meta->key)) return meta;
  }
  return nullptr;
}

/// Every catalog entry in @p group, in catalog order.
inline auto SettingsInGroup(SettingGroup group) -> QList<const SettingMeta *> {
  QList<const SettingMeta *> out;
  for (const auto *meta : SettingItems::kAll) {
    if (meta->group == group) out.append(meta);
  }
  return out;
}

/// The groups a new profile can start with, in catalog order: those with at
/// least one inheritable entry.
inline auto InheritableSettingGroups() -> QList<SettingGroup> {
  QList<SettingGroup> out;
  for (const auto *meta : SettingItems::kAll) {
    if (!meta->inheritable) continue;
    if (!out.contains(meta->group)) out.append(meta->group);
  }
  return out;
}

/// What to call a group, translated.
inline auto SettingGroupTitle(SettingGroup group) -> QString {
  switch (group) {
    case SettingGroup::kENGINE:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "OpenPGP engine and GnuPG");
    case SettingGroup::kRPGP:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "rPGP passphrase handling");
    case SettingGroup::kBEHAVIOUR:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "Everyday behaviour");
    case SettingGroup::kAPPEARANCE:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "Language and appearance");
    case SettingGroup::kDIAGNOSTICS:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "Diagnostics");
    case SettingGroup::kSECURITY:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "Key protection");
    case SettingGroup::kNETWORK:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "Network and proxy");
    case SettingGroup::kWORKSPACE:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "Workspace");
    case SettingGroup::kLAYOUT:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "Remembered layout");
  }
  return {};
}

/// One line on what a group covers, translated: what a person reads before
/// deciding whether a new profile should start with it.
inline auto SettingGroupDescription(SettingGroup group) -> QString {
  switch (group) {
    case SettingGroup::kENGINE:
      return QCoreApplication::translate(
          "GpgFrontend::SettingItem",
          "Which engine runs, which GnuPG it uses, and how GnuPG behaves.");
    case SettingGroup::kRPGP:
      return QCoreApplication::translate(
          "GpgFrontend::SettingItem",
          "How long passphrases are kept and how keys are derived.");
    case SettingGroup::kBEHAVIOUR:
      return QCoreApplication::translate(
          "GpgFrontend::SettingItem",
          "Confirmations, recipients, the editor and the file panel.");
    case SettingGroup::kAPPEARANCE:
      return QCoreApplication::translate(
          "GpgFrontend::SettingItem",
          "Language, theme and the first-run wizard.");
    case SettingGroup::kDIAGNOSTICS:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "How much is written to the log.");
    case SettingGroup::kSECURITY:
      return QCoreApplication::translate(
          "GpgFrontend::SettingItem",
          "How this profile's own key is protected.");
    case SettingGroup::kNETWORK:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "Update checks and the proxy.");
    case SettingGroup::kWORKSPACE:
      return QCoreApplication::translate("GpgFrontend::SettingItem",
                                         "Where files are kept.");
    case SettingGroup::kLAYOUT:
      return QCoreApplication::translate(
          "GpgFrontend::SettingItem",
          "Remembered tab orders and column choices.");
  }
  return {};
}

}  // namespace GpgFrontend
