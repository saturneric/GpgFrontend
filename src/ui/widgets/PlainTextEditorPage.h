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

#include "shell/present/InfoBoardReport.h"
#include "ui/function/TextDirection.h"

class Ui_PlainTextEditor;
class QActionGroup;

class QLabel;
class QSyntaxHighlighter;
class QToolButton;

namespace GpgFrontend::UI {

struct NativeWidgetEntry;
enum class NativeCloseAnswer;

/**
 * @brief Plain-text editor page used as one editor tab.
 *
 * PlainTextEditorPage represents one text editing page in the main window. It
 * owns a QPlainTextEdit-based editor, optional notification widgets, and a
 * small status area showing cursor position, character count, line-ending style
 * and encoding.
 *
 * If a file path is provided, the page waits in a loading state, with the
 * editor disabled, until LoadFileBytes() hands it the file's bytes, read
 * elsewhere.
 *
 * The page also applies editor appearance settings, uses a preferred monospace
 * font for each platform, and lightly formats OpenPGP cleartext signature
 * headers after loading.
 */
class GF_UI_EXPORT PlainTextEditorPage : public QWidget {
  Q_OBJECT

 public:
  /**
   * @brief Constructs a plain-text editor page.
   *
   * The page initializes the editor UI, status labels and appearance settings.
   * If @p file_path is empty, the page is immediately marked as ready. If a
   * file path is provided, the page starts in loading state until
   * LoadFileBytes() fills it.
   *
   * @param file_path File path associated with this editor page. May be empty
   *                  for a new unsaved page.
   * @param parent Parent widget.
   */
  explicit PlainTextEditorPage(QString file_path = {},
                               QWidget* parent = nullptr);

  ~PlainTextEditorPage() override;

  /**
   * @brief Returns the full plain text currently shown in the editor.
   *
   * @return Editor content as plain text.
   */
  auto GetPlainText() -> QString;

  /**
   * @brief Shows an additional notification widget below the editor.
   *
   * The widget is assigned a dynamic property named by @p className, so it can
   * later be found and closed by CloseNoteByClass().
   *
   * @param widget Notification widget to add to the page layout.
   * @param className Dynamic property name used to identify the widget group.
   */
  void ShowNotificationWidget(QWidget* widget, const char* className);

  /**
   * @brief The document's text, in the line-ending convention it came with.
   *
   * GetPlainText() returns what QPlainTextEdit stores, which is always bare
   * LF. This restores CRLF for a document that was loaded as CRLF, so callers
   * that write the document out, or hand it to something that reads exact
   * bytes, see the file rather than the editor's internal form.
   */
  [[nodiscard]] auto DocumentBytes() const -> QByteArray;

  /**
   * @brief How many line breaks in @p bytes are CRLF, and how many bare LF.
   *
   * The editor stores one kind of line break, so a document is written back
   * with the kind most of its lines had: a file with a stray LF among CRLF
   * lines keeps its CRLF, rather than having every line rewritten.
   */
  [[nodiscard]] static auto CountLineBreaks(const QByteArray& bytes)
      -> std::pair<qsizetype, qsizetype>;

  /**
   * @brief Mount a module's native document widget as the primary view.
   *
   * The Host talks to the view only
   * through its GFDocumentWidgetOps, keyed by @p instance, and never hands
   * it the page's own editor -- switching to the raw source is the page's
   * switcher, which the view may only ask for.
   *
   * @param widget_id the native widget registration to build one of
   */
  auto MountNativeView(const QString& widget_id) -> bool;

  /// The native instance mounted here, or 0.
  [[nodiscard]] auto NativeInstanceId() const -> quint64 {
    return native_instance_;
  }

  /**
   * @brief Let the mounted view check and normalise what is about to be
   *        written to a file. It may ask the user.
   *
   * @return the bytes to write, or nullopt when the user cancelled
   */
  auto PrimaryViewPrepareSave(const QByteArray& bytes)
      -> std::optional<QByteArray>;

  /// The default file suffix a mounted native view declared, or empty.
  [[nodiscard]] auto PrimaryViewDefaultSuffix() const -> QString;

  /**
   * @brief Offer Save to a mounted view whose document the Host persists.
   *
   * The view may take it -- keep a message as a draft on a server, say --
   * and do it itself. A view persisting its own document is asked through
   * ModuleSaveRequested() instead.
   *
   * @return true when the view took it; false, the Host saves to a file
   */
  auto PrimaryViewTakeSave() -> bool;

  /// What the mounted view keeps beside a recovered document; empty: none.
  [[nodiscard]] auto PrimaryViewRecoveryState() const -> QByteArray;
  /// Hands a recovered document's view state back to the mounted view.
  void PrimaryViewRestoreRecoveryState(const QByteArray& state);

  /**
   * @brief Offers an exported public key to the mounted view.
   *
   * A structured document has somewhere better to put a key than the middle
   * of its own bytes, so the view is asked first. Returns 0 (not handled) when
   * there is no view or it declares no such member, which is the caller's
   * signal to fall back to appending the armor as text.
   *
   * @return the view's add-content result: 0 not handled, 1 done, 2 refused
   */
  auto AttachPublicKeyToPrimaryView(const QByteArray& key, const QString& name)
      -> int;

  /**
   * @brief Offers text to the mounted view rather than to the document.
   *
   * Same contract as AttachPublicKeyToPrimaryView().
   */
  auto AppendTextToPrimaryView(const QString& text) -> int;

  /**
   * @brief Hands a verification result to the mounted view, if it takes one.
   *
   * Optional half of the page/view contract. The host performs the one
   * verification there is; a structured view is what renders it, and this is
   * how the answer reaches it.
   *
   * @return true when a view took the result.
   */
  auto ApplyVerificationToPrimaryView(const QByteArray& payload) -> bool;

  /**
   * @brief Which crypto operations the mounted view says apply right now.
   *
   * An empty list means the view has no opinion -- either there is none, or
   * it declares no such member -- and the caller should fall back to whatever
   * the tab type alone allows. @p has_opinion distinguishes that from a view
   * that answered "none of them".
   */
  auto PrimaryViewCryptoOperations(bool& has_opinion) const -> QStringList;

  /**
   * @brief The mounted primary view, or nullptr when the tab has none.
   */
  [[nodiscard]] auto PrimaryView() const -> QWidget*;

  /**
   * @brief Whether this tab asks for a compact Status Panel while current.
   *
   * False unless the document view mounted on it opted in explicitly (the
   * editor anchor's compact_status); having a view at all is not enough.
   */
  [[nodiscard]] auto PrefersCompactStatusDock() const -> bool {
    return prefers_compact_status_dock_;
  }
  void SetPrefersCompactStatusDock(bool prefers) {
    prefers_compact_status_dock_ = prefers;
  }

  /**
   * @brief Asks the primary view to reserialize itself into the document.
   *
   * A no-op when there is no primary view, when it has no edits the document
   * lacks (PrimaryViewIsDirty()), or when its native entry gives no
   * document.save hook. Callers use this before reading the document for a
   * save or a crypto operation, so the bytes they read are never stale.
   */
  void FlushPrimaryView();

  /**
   * @brief Whether the document and the primary view are copying content
   *        between them right now.
   *
   * The document's signals during that copy describe the copy, not an edit:
   * listeners use this to ignore them.
   */
  [[nodiscard]] auto IsSyncingPrimaryView() const -> bool;

  /**
   * @brief The mounted view persists the document itself
   *        (persistence = "module").
   *
   * The page then holds no raw source and runs no Host crypto on it; the
   * recovery cache holds only what the view's Save() hands over. Saving,
   * closing, Find and Encrypt are the view's, through the Module* calls
   * below.
   */
  void SetModulePersisted(bool persisted);
  [[nodiscard]] auto IsModulePersisted() const -> bool {
    return module_persisted_;
  }
  /// The view opens @p path itself. false: it refused.
  auto ModuleOpenPath(const QString& path) -> bool;
  /// The view saves. false: it did not take the request.
  auto ModuleSaveRequested(bool save_as) -> bool;
  /// Whether the tab may close now (the view may have asked the user).
  auto ModuleCloseRequested() -> NativeCloseAnswer;
  void ModuleFindRequested();
  /// Encrypt, handed to the view. false: it has no such op, or declined.
  auto ModuleEncryptRequested() -> bool;
  /// Decrypt, handed to the view. false: it has no such op, or declined.
  auto ModuleDecryptRequested() -> bool;
  /// The view's own tooltip for the toolbar action of @p op, if it has one.
  [[nodiscard]] auto ModuleCryptoTip(uint32_t op) const
      -> std::optional<QString>;
  /// false while the view says Save and Save As mean nothing yet.
  [[nodiscard]] auto ModuleSaveAllowed() const -> bool;
  /// The user chose save (@p save) or discard in the Host's own dialog; the
  /// view carries it out without asking. nullopt: the view does not take a
  /// decision, ModuleCloseRequested() asks.
  auto ModuleCloseDecided(bool save) -> std::optional<NativeCloseAnswer>;
  /// Whether ModuleCloseDecided() would be taken at all.
  [[nodiscard]] auto ModuleTakesCloseDecision() const -> bool;
  /// Quitting, with unsaved tabs kept for the next start: the view brings
  /// its recovery copy up to date and the page takes it in. true: the tab is
  /// cached and need not be asked about; false: ask as for any close.
  auto ModulePrepareRecovery() -> bool;
  /// Whether ModulePrepareRecovery() would be taken at all.
  [[nodiscard]] auto ModuleKeepsRecovery() const -> bool;

  /**
   * @brief The module that persisted this document is not running, and the
   *        page holds the last copy its view handed over.
   *
   * That copy is the module's own record, not text for the user: it is kept
   * hidden and read-only, never saved by the Host, and goes into the
   * recovery cache like any unsaved tab. Mounting the module's view again
   * hands it back.
   */
  [[nodiscard]] auto AwaitsModule() const -> bool { return awaiting_module_; }

  /**
   * @brief Hold the document as a module's record until its view returns.
   *
   * Used when the view is withdrawn, and when a tab comes back from the
   * recovery cache before its module is running.
   */
  void HoldForModule();

  /**
   * @brief A name the mounted view suggests for saving this tab, if any.
   *
   * Only the view knows what its content is called -- a message has a subject,
   * a tab title does not. Empty when there is no view, when it does not offer
   * one, or when it has nothing to suggest; the caller then keeps its own
   * guess. The name is already safe to use as a single path component.
   */
  [[nodiscard]] auto PrimaryViewSuggestedFileName() const -> QString;

  /// The key the module's view would sign this document with (fingerprint,
  /// or a subkey's followed by "!"), or empty when it has none to suggest.
  [[nodiscard]] auto PrimaryViewPreferredSigner() const -> QString;

  /// A QFileDialog filter for this tab's content type, or empty for the
  /// host's default.
  [[nodiscard]] auto PrimaryViewFileTypeFilter() const -> QString;

  /**
   * @brief Whether the primary view holds edits it has not written back yet.
   *
   * Only meaningful between an edit and the flush that follows it; the
   * document's own modified flag is what the rest of the application consults,
   * and the view marks that eagerly.
   *
   * @return false when there is no primary view or it declares no IsDirty().
   */
  [[nodiscard]] auto PrimaryViewIsDirty() const -> bool;

  /**
   * @brief Hands the document's current bytes to the primary view.
   *
   * Used when content arrives from outside the view -- a file being opened, or
   * the result of a crypto operation. A no-op without a primary view.
   */
  void ReloadPrimaryView();

  /**
   * @brief Closes notification widgets with a matching dynamic property.
   *
   * Every child widget whose @p className property is true will be closed.
   *
   * @param className Dynamic property name used to identify widgets to close.
   */
  void CloseNoteByClass(const char* className);

  /**
   * @brief Returns whether file loading has completed.
   *
   * New pages without an associated file path are considered ready immediately.
   *
   * @return true if the editor is ready for normal editing, otherwise false.
   */
  [[nodiscard]] auto ReadDone() const -> bool;

  /**
   * @brief Clears editor content and resets editor state.
   *
   * Undo and redo history is discarded first, so the content cannot be
   * restored, and the document is marked unmodified. See WipeTextDocument()
   * for what clearing a QTextDocument does and does not achieve.
   */
  void Clear();

  /**
   * @brief Wipes the content this page is holding.
   *
   * Called explicitly when the tab is closed and when the window is closing,
   * rather than relying on closeEvent reaching an already removed, hidden and
   * unparented widget. Idempotent, so the belt-and-braces call from closeEvent
   * costs nothing.
   */
  void WipeContent();

  /**
   * @brief Reapplies editor appearance settings.
   *
   * This reloads the preferred monospace font and configured editor font size,
   * then updates the tab stop width.
   */
  void ApplyAppearanceSettings();

  /**
   * @brief Overrides the direction this page lays its text out in.
   *
   * The mode is not stored: it is a view choice for this tab and this session.
   * Every tab opens in kTEXT_DIRECTION_AUTO, which is the mode that lets each
   * paragraph follow its own content; the explicit modes are the override.
   *
   * Also moves the check mark in the menu returned by
   * TextDirectionMenuAction(), so a change made anywhere shows up everywhere
   * that menu is shown.
   *
   * @param mode Direction mode to apply.
   */
  void SetTextDirectionMode(TextDirectionMode mode);

  /**
   * @brief Returns the action opening this page's text direction submenu.
   *
   * The page owns the three mode actions, and this is how anything else shows
   * them. The main window puts these very actions in its View menu rather than
   * building a second set, so the two menus cannot disagree and each label is
   * translated once.
   *
   * @return Menu action owned by this page; never null.
   */
  [[nodiscard]] auto TextDirectionMenuAction() const -> QAction*;

 public slots:
  /**
   * @brief Returns the file path associated with this editor page.
   *
   * @return Full file path, or an empty string for an unsaved page.
   */
  QString GetFilePath();  // NOLINT

  /**
   * @brief Marks the document as saved and refreshes the editor status.
   *
   * This clears the modified flag and updates the status label tooltip and
   * modified marker.
   */
  void NotifyFileSaved();

  /**
   * @brief Returns the underlying text editor widget.
   *
   * @return Pointer to the QPlainTextEdit used by this page.
   */
  QPlainTextEdit* GetTextPage();  // NOLINT

  /**
   * @brief Updates the file path associated with this editor page.
   *
   * @param filePath New full file path.
   */
  void SetFilePath(const QString& filePath);

  /**
   * @brief Fills the document from raw file bytes, keeping their line endings.
   *
   * QPlainTextEdit always stores line breaks as bare LF, so the convention the
   * bytes arrived with is recorded here rather than lost. DocumentBytes() and
   * saving then reproduce it.
   *
   * Use this instead of setting the text directly whenever the exact bytes
   * matter: a signed message verifies over the octets it arrived as, and a
   * caller that normalises line endings on the way in has already broken it.
   */
  void SetContentFromBytes(const QByteArray& bytes);

  /**
   * @brief Fills a page opened on a file with that file's bytes, read
   * elsewhere, and ends its loading state.
   *
   * The document comes out clean, with no undo history, and the page becomes
   * editable. Bytes that arrive after the page was filled some other way
   * (SetContentFromBytes(), SetOperationResultBytes()) are dropped.
   */
  void LoadFileBytes(const QByteArray& bytes);

  /**
   * @brief Fills the document with the bytes an in-app operation produced.
   *
   * The other half of SetContentFromBytes(): same byte-exact handling of line
   * endings, different history. These bytes are a decryption, a signature, a
   * ciphertext -- they exist nowhere but in this document, so the page comes
   * out MODIFIED rather than matching a file on disk.
   *
   * Named rather than a flag on SetContentFromBytes() because the two differ
   * in what the document then is, not in a setting: one has a file behind it
   * and one does not.
   */
  void SetOperationResultBytes(const QByteArray& bytes);

 signals:
  /**
   * @brief Emitted when the direction mode chosen for this page changes.
   *
   * Fires on an actual change of mode, not on every edit: under
   * kTEXT_DIRECTION_AUTO the paragraphs re-resolve themselves during layout,
   * with nothing for anyone to be told about.
   */
  void SignalTextDirectionModeChanged();

  /**
   * @brief Emitted when the mounted view asks for a crypto operation.
   *
   * The view says which of the operations the host already routes per tab
   * type the user asked for -- "encrypt", "decrypt", "sign", "verify",
   * "encrypt_sign" or "decrypt_verify" -- and nothing more. Performing it
   * stays entirely with the host, so an operation reached from inside a
   * message and one reached from the menu bar are the same code path.
   */
  void SignalCryptoOperationRequested(const QString& operation);

  /// Emitted when the mounted view's answer about applicable operations
  /// changed, or a file read started, ended or failed (see ReadDone()), so
  /// whoever drives a menu from it can ask again.
  void SignalCryptoOperationsChanged();

  /// A module-persisted document was saved by its view.
  void SignalModuleSaved(const QString& path, const QString& title);

  /// The mounted view finished a crypto operation of its own, analysed and
  /// with its output's fate, as the Host's own operations report theirs.
  void SignalModuleResult(const QList<GpgOperaResult>& results,
                          const InfoBoardBatchContext& context);

  /**
   * @brief A mounted view reported an edit -- every time, not only the first.
   *
   * The document's own modified flag changes once; a view keeps editing after
   * that, and the recovery cache has to hear about each change to keep up.
   */
  void SignalPrimaryViewEdited();

 protected:
  QSharedPointer<Ui_PlainTextEditor> ui_;  ///< Generated editor page UI object.

  /**
   * @brief Clears editor content before the page is closed.
   *
   * @param event Close event.
   */
  void closeEvent(QCloseEvent* event) override;

  /**
   * @brief Repaints the dimmed armor in the new theme's grey.
   *
   * @param event Change event.
   */
  void changeEvent(QEvent* event) override;

 private slots:
  /**
   * @brief Marks the document modified because the primary view was edited.
   *
   * Deliberately does not reserialize: the flag has to be correct immediately
   * so that closing the tab prompts to save, while writing the document back
   * is deferred until something actually needs to read it.
   */
  void slot_primary_view_modified();

  /**
   * @brief Dims the armor of a clear-signed file: the signed message header
   * and the signature block show in a smaller, muted font.
   *
   * Done by a highlighter, not by formatting the document: it is no edit, so
   * the file opens unmodified with nothing to undo, and its grey is read when
   * painted, so it follows a theme change. Set up once, for a file read with
   * all three armor lines in it.
   */
  void slot_format_gpg_header();

  /**
   * @brief Computes SHA-256 of the current editor content and updates the
   * footer label. The abbreviated hash is shown as text; the full hash is in
   * the tooltip.
   */
  void slot_update_sha256();

 private:
  friend class NativeDocumentPort;

  quint64 native_instance_ = 0;  ///< the native view's instance, or 0
  std::unique_ptr<class NativeDocumentPort> native_port_;

  /// For a native view: the raw source is read-only until the user unlocks
  /// it, and unlocking asks the view first -- signed bytes, say, must not be
  /// edited by accident. The row lives in the page's own switcher.
  QToolButton* source_unlock_ = nullptr;
  bool source_unlocked_ = false;
  bool prefers_compact_status_dock_ = false;
  bool module_persisted_ = false;
  /// See AwaitsModule().
  bool awaiting_module_ = false;
  /// Says why the document is not shown, while awaiting_module_.
  QLabel* awaiting_module_label_ = nullptr;
  /// Pulls a module-persisted view's record into the document a few seconds
  /// after an edit, so a withdrawn module leaves a recent copy behind: once
  /// it is gone it can no longer be asked.
  QTimer* module_snapshot_timer_ = nullptr;
  /// The document-to-view reload of the mounted view; dropped with the view.
  QMetaObject::Connection primary_view_reload_;
  void refresh_source_lock();
  void module_saved(const QString& path, const QString& title);
  /// The view's entry, while it persists the document itself.
  [[nodiscard]] auto module_document() const
      -> std::optional<NativeWidgetEntry>;

  /**
   * @brief Mounts a module-supplied widget as this page's primary view.
   *
   * The page keeps owning the text document, which stays the canonical content
   * of the tab: saving, crash recovery, the unsaved-changes prompt and
   * CurPlainText() all keep reading it. The mounted widget is shown above the
   * editor and a switcher lets the user move between it ("Message") and the
   * raw document ("Raw Source").
   *
   * Ownership of @p view passes to the page. Mounting a second view is
   * rejected; a page has one primary view for its whole life. Reached only
   * through MountNativeView().
   *
   * @param view Fresh, unparented widget. Must not be nullptr.
   * @return true when the view was mounted.
   */
  auto mount_primary_view(QWidget* view) -> bool;
  void set_source_unlocked(bool on);

  /// The native view's module was withdrawn: drop its view, and show the
  /// source, or hold a module-persisted document (HoldForModule()).
  void withdraw_native_view();

  /// Show or collapse the status row under the editor.
  void set_status_row_visible(bool visible);

  QString full_file_path_;  ///< File path associated with this editor page.
  /// Dims a clear-signed file's armor; see slot_format_gpg_header().
  QSyntaxHighlighter* armor_highlighter_{};
  bool read_done_ = false;  ///< Whether asynchronous file loading has finished.
  size_t read_bytes_ = 0;   ///< Number of file bytes inserted into the editor.
  /// Whether the document is written with CRLF line endings: true when the
  /// bytes it came from had more CRLF than bare LF line breaks.
  bool is_crlf_ = false;
  QTimer* sha256_timer_ = nullptr;  ///< Debounce timer for SHA-256 updates.
  TextDirectionMode text_direction_mode_ =
      kTEXT_DIRECTION_AUTO;               ///< Configured direction mode.
  QMenu* text_direction_menu_ = nullptr;  ///< Submenu holding the mode actions.
  QPointer<QWidget> primary_view_;        ///< Module-supplied view, or null.
  QWidget* view_switcher_ = nullptr;      ///< Message / Raw Source selector.
  /// Set while content is being moved between the view and the document, in
  /// either direction. Both handlers bail out on it, which is what stops a
  /// write in one direction bouncing straight back as a write in the other.
  bool primary_view_syncing_ = false;
  /// Document revision as of the last sync. A contentsChanged carrying this
  /// revision is the echo of our own write, not an external edit -- the check
  /// that catches what the flag above misses when the signal is queued.
  int source_generation_ = -1;
  QActionGroup* text_direction_group_ =
      nullptr;  ///< Makes the three mode actions exclusive.

  /**
   * @brief Builds the Message / Raw Source selector shown above both views.
   */
  void build_view_switcher();

  /**
   * @brief Shows either the mounted view or the raw document.
   *
   * Switching away from the mounted view flushes it first, so what the user
   * reads as "Raw Source" is never behind the structured view.
   *
   * @param primary true for the mounted view, false for the editor.
   */
  void show_primary_view(bool primary);

  /**
   * @brief Applies the configured mode to the editor.
   */
  void apply_text_direction();

  /**
   * @brief Builds the text direction submenu and attaches it to the editor.
   *
   * The actions are added to the editor widget as well, which is what puts them
   * in its context menu: PlainTextEditor appends whatever actions it carries to
   * the standard menu.
   */
  void build_text_direction_menu();

  /**
   * @brief Initializes editor styling, status labels and page stylesheet.
   *
   * This configures the QPlainTextEdit, chooses a platform-preferred monospace
   * font, applies the configured editor font size, initializes status labels,
   * and installs the page stylesheet.
   */
  void init_editor_style();

  /**
   * @brief Updates cursor position, character count, line ending and encoding.
   *
   * The status label also shows a modified marker when the document has unsaved
   * changes.
   */
  void update_status_bar();

  /**
   * @brief Enables or disables loading mode.
   *
   * In loading mode, the loading label is shown and the editor is disabled and
   * read-only. In normal mode, the loading label is hidden and editing is
   * enabled.
   *
   * @param loading true to enter loading mode, false to leave it.
   * @param message Optional loading message.
   */
  void set_loading_state(bool loading, const QString& message = {});

  /**
   * @brief End a file read the page no longer waits for: it was filled some
   * other way meanwhile. Nothing when the read is done already.
   */
  void supersede_file_read();

  /**
   * @brief Updates the editor modified-state hint shown to the user.
   *
   * @param modified true if the document has unsaved changes, otherwise false.
   */
  void set_editor_modified(bool modified);

  /**
   * @brief Puts raw bytes into the document, remembering their line endings.
   *
   * The ONLY place is_crlf_ is decided. Recorded before the text goes in,
   * because once it is in the document the evidence is gone: the editor
   * stores bare LF either way, and a caller that wrote through the
   * QPlainTextEdit directly silently threw the convention away -- which is
   * what made a freshly signed message stop verifying.
   */
  void load_bytes_into_editor(const QByteArray& bytes);
};

}  // namespace GpgFrontend::UI
