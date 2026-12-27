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

#include "SettingsDialog.h"

#include "core/GFConstants.h"
#include "core/function/GlobalSettingStation.h"
#include "core/module/ModuleManager.h"
#include "core/utils/CommonUtils.h"
#include "ui/UIModuleManager.h"
#include "ui/dialog/settings/SettingsAdvanced.h"
#include "ui/dialog/settings/SettingsAppearance.h"
#include "ui/dialog/settings/SettingsGeneral.h"
#if GF_ENGINE_GNUPG
#include "ui/dialog/settings/SettingsGnuPG.h"
#endif
#include "ui/dialog/settings/SettingsKeyDatabases.h"
#include "ui/dialog/settings/SettingsKeyGeneration.h"
#include "ui/dialog/settings/SettingsNetwork.h"
#include "ui/dialog/settings/SettingsPageOrder.h"
#include "ui/dialog/settings/SettingsRpgp.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/ProfileController.h"
#include "ui/function/SmartCards.h"
#include "ui/lua/LuaMounts.h"
#include "ui/main_window/MainWindow.h"

namespace GpgFrontend::UI {

namespace {

/// Marks a row as a section header rather than a page.
constexpr int kSectionHeaderRole = Qt::UserRole + 1;

/// Widest the sidebar may get before rows start eliding, in pixels. Long
/// translated titles must not be able to push the whole dialog wide.
constexpr int kNavListMaxWidth = 220;

}  // namespace

SettingsDialog::SettingsDialog(QWidget* parent)
    : GeneralDialog(typeid(SettingsDialog).name(), parent) {
  // A flat tab bar stopped scaling once the dialog passed a handful of pages:
  // the ones that did not fit were only reachable through the bar's scroll
  // buttons. A sidebar shows every destination at once, groups related pages,
  // and leaves room to grow.
  nav_list_ = new QListWidget(this);
  nav_list_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  nav_list_->setTextElideMode(Qt::ElideRight);
  nav_list_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

  page_stack_ = new QStackedWidget(this);

  // Built without a parent: a page joins the dialog the first time it is
  // shown (see attach_page()), and the dialog deletes the rest when it goes.
  // A page that is not offered is parented further down instead.
  general_tab_ = new GeneralTab(nullptr);
  appearance_tab_ = new AppearanceTab(nullptr);
  network_tab_ = new NetworkTab(nullptr);
  key_dbs_tab_ = new KeyDatabasesTab(nullptr);
  key_gen_tab_ = new KeyGenerationTab(nullptr);
#if GF_ENGINE_GNUPG
  gnupg_tab_ = new GnuPGTab(nullptr);
#endif
  rpgp_tab_ = new RpgpTab(nullptr);
  advanced_tab_ = new AdvancedTab(nullptr);

  // Searching by page name alone only helps someone who already knows how the
  // pages are cut up. The keywords name the settings themselves, so typing what
  // you are looking for ("proxy", "pin") lands on the page that holds it.
  const QHash<QString, QString> section_titles{
      {"application", tr("Application")},
      {"keys_engines", tr("Keys & Engines")},
      {"features", tr("Features")},
      {"system", tr("System")}};

  // Named so the restart confirmation can tell the user which pages hold a
  // change that needs one.
  const auto general_title = tr("General");
  const auto appearance_title = tr("Appearance");
  const auto key_dbs_title = tr("Key Databases");
  const auto gnupg_title = tr("GnuPG");
  const auto advanced_title = tr("Advanced");

  // Every page is described first and only then handed to add_page. Module
  // pages register while their module activates, so they can only be collected
  // after the built-in ones -- and add_page emits a section header the first
  // time it sees a section, so an unsorted late arrival would show up under
  // whichever header came last. Ordering the whole set keeps each section
  // contiguous, which is the assumption add_page rests on.
  QList<SettingsPageDescriptor> descriptors{
      {general_tab_,
       general_title,
       "application",
       {tr("startup"), tr("confirm import"), tr("language"), tr("locale"),
        tr("translation"), tr("data"), tr("cache")}},
      {appearance_tab_,
       appearance_title,
       "application",
       {tr("theme"), tr("icon"), tr("font size"), tr("font family"),
        tr("toolbar"), tr("actions"), tr("text editor"), tr("status panel"),
        tr("arabic")}},
  };

  // Network settings are not available in a sandbox, so only add the page when
  // not sandboxed.
  if (!IsRunningInSandBox()) {
    descriptors.append({network_tab_,
                        tr("Network"),
                        "application",
                        {tr("proxy"), tr("socks"), tr("http"), tr("timeout"),
                         tr("connection")}});
  }

  descriptors.append({key_dbs_tab_,
                      key_dbs_title,
                      "keys_engines",
                      {tr("keyring"), tr("gpg home"), tr("database path"),
                       tr("engine"), tr("built-in"), tr("default")}});

  descriptors.append({key_gen_tab_,
                      tr("Key Generation"),
                      "keys_engines",
                      {tr("profile"), tr("algorithm"), tr("user id"),
                       tr("quick generate"), tr("pattern"), tr("new key")}});

#if GF_ENGINE_GNUPG
  if (GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG)) {
    descriptors.append(
        {gnupg_tab_,
         gnupg_title,
         "keys_engines",
         {tr("gpgme"), tr("gpgconf"), tr("binary path"), tr("custom install"),
          tr("password cache"), tr("reload"), tr("restart"), tr("gpg-agent"),
          tr("maintenance")}});
  }
#endif

  if (GetGSS().IsEngineSupported(OpenPGPEngine::kRPGP)) {
    descriptors.append(
        {rpgp_tab_, tr("rPGP"), "keys_engines", {tr("rust"), tr("engine")}});
  }

  descriptors.append({advanced_tab_,
                      advanced_title,
                      "system",
                      {tr("security level"), tr("PIN"), tr("keychain"),
                       tr("log level"), tr("ring buffer"), tr("ENV.ini")}});

  descriptors.append(collect_module_pages());

  for (const auto& descriptor :
       OrderSettingsPageDescriptors(descriptors, SettingsSectionOrder())) {
    // A module naming a section we do not know still gets a header, using its
    // own key, rather than being folded into somebody else's group.
    add_page(descriptor.page, descriptor.title,
             section_titles.value(descriptor.section_id, descriptor.section_id),
             descriptor.keywords);
  }

  // A page not offered (Network in a sandbox, an engine this build lacks) is
  // never put into the stack. Parented here so it does not outlive the dialog,
  // and kept out of sight; it is neither applied nor reloaded (see
  // is_offered()).
  for (auto* tab :
       std::initializer_list<QWidget*>{general_tab_, appearance_tab_,
                                       network_tab_, key_dbs_tab_, key_gen_tab_,
#if GF_ENGINE_GNUPG
                                       gnupg_tab_,
#endif
                                       rpgp_tab_, advanced_tab_}) {
    if (is_offered(tab)) continue;
    tab->setParent(this);
    tab->hide();
  }

  // Sized once every row exists, so the sidebar is exactly as wide as its
  // widest title -- up to a cap, past which titles elide rather than widen the
  // dialog.
  nav_list_->setFixedWidth(
      std::min(nav_list_->sizeHintForColumn(0) + (2 * nav_list_->frameWidth()) +
                   nav_list_->verticalScrollBar()->sizeHint().width(),
               kNavListMaxWidth));

  search_edit_ = new QLineEdit(this);
  search_edit_->setClearButtonEnabled(true);
  search_edit_->setPlaceholderText(tr("Search settings…"));

  // The selected tab used to say which page you were on; without a tab bar the
  // heading carries that.
  page_title_label_ = new QLabel(this);
  auto title_font = page_title_label_->font();
  title_font.setBold(true);
  page_title_label_->setFont(title_font);

  auto* title_separator = new QFrame(this);
  title_separator->setFrameShape(QFrame::HLine);
  title_separator->setFrameShadow(QFrame::Sunken);

  auto* page_layout = new QVBoxLayout();
  page_layout->setContentsMargins(0, 0, 0, 0);
  page_layout->addWidget(page_title_label_);
  page_layout->addWidget(title_separator);
  page_layout->addWidget(page_stack_);

  auto* content_layout = new QHBoxLayout();
  content_layout->setContentsMargins(0, 0, 0, 0);
  content_layout->addWidget(nav_list_);
  content_layout->addLayout(page_layout, 1);

  auto* main_layout = new QVBoxLayout();
  main_layout->addWidget(search_edit_);
  main_layout->addLayout(content_layout, 1);

  connect(nav_list_, &QListWidget::currentRowChanged, this, [this](int row) {
    if (row < 0) return;
    const auto index = nav_list_->item(row)->data(Qt::UserRole).toInt();
    attach_page(index);
    page_stack_->setCurrentIndex(index);
    page_title_label_->setText(pages_.at(index).title);
  });

  connect(search_edit_, &QLineEdit::textChanged, this,
          &SettingsDialog::filter_pages);
  search_edit_->installEventFilter(this);

  select_first_visible_page();

#ifdef Q_OS_MACOS
  // Applied on close, from finished. Deleting on close would not survive
  // that: the flush of posted events in SlotAccept() delivers the delete the
  // close posted, so the dialog was destroyed inside its own finished signal,
  // before the main window's handler, the one that restarts, was called. It
  // deletes itself once SlotAccept() is done instead.
  setAttribute(Qt::WA_DeleteOnClose, false);
  connect(this, &QDialog::finished, this, &SettingsDialog::SlotAccept);
  setWindowTitle(tr("Preferences"));
#else
  button_box_ =
      new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  connect(button_box_, &QDialogButtonBox::accepted, this,
          &SettingsDialog::SlotAccept);
  connect(button_box_, &QDialogButtonBox::rejected, this,
          &SettingsDialog::reject);
  main_layout->addWidget(button_box_);
  main_layout->stretch(0);
  setWindowTitle(tr("Settings"));
#endif

  setLayout(main_layout);

  // Each tab announces a needed restart as the user edits, not when settings
  // are applied -- so by the time OK is pressed we already know whether to ask
  // for confirmation, and which pages to name when we do.
  const auto declare = [this](int mode, const QString& page) {
    return [this, mode, page]() { declare_restart(mode, page); };
  };

  // restart ui
  connect(general_tab_, &GeneralTab::SignalRestartNeeded, this,
          declare(kRestartCode, general_title));

  // restart core and ui
  connect(general_tab_, &GeneralTab::SignalDeepRestartNeeded, this,
          declare(kDeepRestartCode, general_title));

  // restart core and ui
  connect(appearance_tab_, &AppearanceTab::SignalRestartNeeded, this,
          declare(kRestartCode, appearance_title));

  // Applied live when OK is pressed: the key databases are opened again in
  // the running process, with nothing to restart and nothing to confirm.
  const auto runtime_apply = [this]() {
    if (!suppress_restart_declaration_) runtime_apply_needed_ = true;
  };
  connect(key_dbs_tab_, &KeyDatabasesTab::SignalRuntimeApplyNeeded, this,
          runtime_apply);
#if GF_ENGINE_GNUPG
  connect(gnupg_tab_, &GnuPGTab::SignalRuntimeApplyNeeded, this, runtime_apply);

  connect(gnupg_tab_, &GnuPGTab::SignalDeepRestartNeeded, this,
          declare(kDeepRestartCode, gnupg_title));
#endif

  // the advanced knobs are only read while the process starts, so applying
  // them means relaunching -- a deep restart, which does exactly that
  connect(advanced_tab_, &AdvancedTab::SignalDeepRestartNeeded, this,
          declare(kDeepRestartCode, advanced_title));

  // announce main window
  connect(this, &SettingsDialog::SignalRestartNeeded,
          qobject_cast<MainWindow*>(parent), &MainWindow::SlotSetRestartNeeded);

  this->show();
  this->raise();
  this->activateWindow();

  // After the pages exist, including the module-contributed ones, so a module
  // told "the dialog is open" can find its own page in it.
  Module::TriggerEvent("SETTINGS_DIALOG_OPENED");
}

SettingsDialog::~SettingsDialog() { qDeleteAll(pending_pages_); }

auto SettingsDialog::eventFilter(QObject* watched, QEvent* event) -> bool {
  if (watched == search_edit_ && event->type() == QEvent::KeyPress) {
    auto* key_event = static_cast<QKeyEvent*>(event);
    switch (key_event->key()) {
      case Qt::Key_Return:
      case Qt::Key_Enter:
        // Swallowed: QLineEdit would ignore it and the dialog's default button
        // would fire, saving and closing on someone who was only searching.
        // Moving into the list is what pressing Enter on a search means here.
        nav_list_->setFocus();
        return true;
      case Qt::Key_Up:
      case Qt::Key_Down:
        // Let the list do the stepping, so it skips the section headers, while
        // the text stays where the user left it.
        QCoreApplication::sendEvent(nav_list_, event);
        return true;
      default:
        break;
    }
  }
  return GeneralDialog::eventFilter(watched, event);
}

auto SettingsDialog::collect_module_pages() -> QList<SettingsPageDescriptor> {
  QList<SettingsPageDescriptor> descriptors;

  // Pages module UI scripts mounted: typed, so nothing is found by name.
  for (const auto& info : Lua::BuildNativeSettingsPages()) {
    native_pages_.append(info.page);
    module_page_titles_.insert(info.page, info.title);
    connect(info.page, &Lua::NativeSettingsPage::SignalRestartNeeded, this,
            &SettingsDialog::slot_module_restart_needed);
    descriptors.append({info.page, info.title, info.section, info.keywords});
  }

  return descriptors;
}

void SettingsDialog::slot_module_restart_needed(int mode) {
  declare_restart(mode,
                  module_page_titles_.value(qobject_cast<QWidget*>(sender())));
}

void SettingsDialog::add_page(QWidget* page, const QString& title,
                              const QString& section,
                              const QStringList& keywords) {
  // Emit the section header only when its first available page arrives: with
  // pages conditional on the sandbox and on engine support, a section can end
  // up with nothing under it, and an empty header would be noise.
  const auto section_present = std::any_of(
      pages_.cbegin(), pages_.cend(),
      [&section](const SettingsPage& p) { return p.section == section; });
  if (!section_present) {
    auto* header = new QListWidgetItem(section, nav_list_);
    header->setData(kSectionHeaderRole, true);
    // No flags at all: the row is neither selectable nor focusable, so both the
    // mouse and the arrow keys step straight over it.
    header->setFlags(Qt::NoItemFlags);
    auto header_font = header->font();
    header_font.setBold(true);
    header->setFont(header_font);
  }

  // Wrap each page in a scroll area so its content never dictates a minimum
  // dialog width; the user can shrink the window and the page scrolls instead.
  // The page itself goes in when it is first shown (see attach_page()).
  auto* area = new QScrollArea(page_stack_);
  area->setWidgetResizable(true);
  area->setFrameShape(QFrame::NoFrame);

  const auto index = page_stack_->addWidget(area);
  pending_pages_.insert(index, page);
  pages_.append(SettingsPage{page, title, section, keywords});

  auto* item = new QListWidgetItem(title, nav_list_);
  item->setData(Qt::UserRole, index);
  item->setToolTip(title);
  nav_row_of_page_.insert(page, nav_list_->row(item));
}

void SettingsDialog::attach_page(int index) {
  auto* page = pending_pages_.take(index);
  if (page == nullptr) return;
  qobject_cast<QScrollArea*>(page_stack_->widget(index))->setWidget(page);
}

void SettingsDialog::adopt_pending_pages() {
  // Still pending: should the dialog stay open (a declined restart), showing
  // one of these pages moves it into its scroll area as usual.
  for (auto* page : std::as_const(pending_pages_)) {
    if (page->parentWidget() == this) continue;
    page->setParent(this);
    page->hide();
  }
}

void SettingsDialog::filter_pages(const QString& text) {
  const auto needle = text.trimmed();

  // Walking backwards lets a header be hidden as soon as we know none of the
  // rows below it survived -- the rows of a section always follow its header.
  auto section_has_match = false;
  for (auto row = nav_list_->count() - 1; row >= 0; --row) {
    auto* item = nav_list_->item(row);

    if (item->data(kSectionHeaderRole).toBool()) {
      item->setHidden(!needle.isEmpty() && !section_has_match);
      section_has_match = false;
      continue;
    }

    const auto& page = pages_.at(item->data(Qt::UserRole).toInt());
    const auto matches =
        needle.isEmpty() || page.title.contains(needle, Qt::CaseInsensitive) ||
        std::any_of(page.keywords.cbegin(), page.keywords.cend(),
                    [&needle](const QString& keyword) {
                      return keyword.contains(needle, Qt::CaseInsensitive);
                    });

    item->setHidden(!matches);
    if (matches) section_has_match = true;
  }

  // Only the list is filtered -- every page stays alive in the stack, so edits
  // made on a page that is now hidden are still applied on OK. But the stack
  // must not keep showing a page the user can no longer see a row for.
  auto* current = nav_list_->currentItem();
  if (current == nullptr || current->isHidden()) select_first_visible_page();
}

void SettingsDialog::select_first_visible_page() {
  for (auto row = 0; row < nav_list_->count(); ++row) {
    auto* item = nav_list_->item(row);
    if (item->isHidden() || item->data(kSectionHeaderRole).toBool()) continue;
    nav_list_->setCurrentRow(row);
    return;
  }
}

void SettingsDialog::showEvent(QShowEvent* event) {
  GeneralDialog::showEvent(event);

  // If the window state has not been restored, move the dialog to the center of
  // the parent window (if it has one) or the screen.
  if (!isRectRestored()) {
    movePosition2CenterOfParent();
  }
}

void SettingsDialog::declare_restart(int mode, const QString& page) {
  // Reverting reloads every tab, which fires the very change signals that got
  // us here. Without this guard a cancelled restart would immediately re-arm
  // itself and the user would be asked again on the next OK.
  if (suppress_restart_declaration_) return;

  // Keep the deepest request: a shallow UI reload must not mask a pending core
  // restart declared by another page.
  restart_mode_ = std::max(restart_mode_, mode);
  if (!restart_pages_.contains(page)) restart_pages_ << page;
}

auto SettingsDialog::confirm_restart() -> bool {
  const auto deep = restart_mode_ >= kDeepRestartCode;

  QMessageBox box(this);
  box.setIcon(QMessageBox::Question);
  box.setWindowTitle(tr("Restart Required"));
  box.setText(deep ? tr("Some of your changes only take effect after "
                        "GpgFrontend restarts.")
                   : tr("Some of your changes only take effect after the "
                        "interface reloads."));
  box.setInformativeText(
      tr("Pages with changes that need this: %1.\n\nChoose Cancel to discard "
         "everything you changed in this dialog and keep the current settings.")
          .arg(restart_pages_.join(u", "_s)));

  auto* save_button =
      box.addButton(deep ? tr("Save and Restart") : tr("Save and Reload"),
                    QMessageBox::AcceptRole);
  box.addButton(QMessageBox::Cancel);
  box.setDefaultButton(save_button);
  box.exec();

  return box.clickedButton() == save_button;
}

auto SettingsDialog::is_offered(QWidget* page) const -> bool {
  return nav_row_of_page_.contains(page);
}

void SettingsDialog::revert_all_tabs() {
  suppress_restart_declaration_ = true;

  // Every tab reloads its controls straight from the settings store, so
  // whatever the user typed is dropped and nothing was ever written.
  general_tab_->SetSettings();
  appearance_tab_->SetSettings();
  if (is_offered(network_tab_)) network_tab_->SetSettings();
  key_dbs_tab_->SetSettings();
  key_gen_tab_->SetSettings();
#if GF_ENGINE_GNUPG
  if (is_offered(gnupg_tab_)) gnupg_tab_->SetSettings();
#endif
  if (is_offered(rpgp_tab_)) rpgp_tab_->SetSettings();
  advanced_tab_->SetSettings();

  for (const auto& page : native_pages_) {
    if (!page.isNull()) page->Load();
  }

  restart_mode_ = kNonRestartCode;
  restart_pages_.clear();
  runtime_apply_needed_ = false;

  suppress_restart_declaration_ = false;
}

auto SettingsDialog::confirm_operations_left_running(
    const QStringList& running) -> bool {
  const auto ret = QMessageBox::question(
      this, tr("Operations Still Running"),
      tr("Some key databases you changed or removed still have operations "
         "running:") +
          "\n\n" + running.join("\n") + "\n\n" +
          tr("They will finish against the key database as it was before. "
             "Apply the changes now?"),
      QMessageBox::Apply | QMessageBox::Cancel, QMessageBox::Cancel);
  return ret == QMessageBox::Apply;
}

void SettingsDialog::SlotAccept() {
  // Not twice: a second OK from inside one of the questions below, or a
  // finished() arriving while one is up, would apply over the first.
  if (accepting_) return;
  accepting_ = true;
  const auto accepting = qScopeGuard([this]() { accepting_ = false; });

  // Before anything below can ask a question on behalf of a page.
  adopt_pending_pages();

  // A temporary profile does not outlive its process, and a deep restart is a
  // new process -- so applying would quietly destroy everything in it. Refused
  // before anything is written, for the same reason the question below is.
  if (restart_mode_ >= kDeepRestartCode && IsTemporaryProfileSession()) {
    ShowTemporaryProfileRestartRefusal(this, restart_pages_);
#ifndef Q_OS_MACOS
    return;
#else
    // Already closing; see below. Nothing that needs the restart is kept.
    revert_all_tabs();
#endif
  }

  // Ask before anything is written. Tabs declare their restart while the user
  // edits, so the answer is already known here -- which is what makes a clean
  // "cancel discards everything" possible.
  if (restart_mode_ != kNonRestartCode && !confirm_restart()) {
    revert_all_tabs();
#ifndef Q_OS_MACOS
    // Stay open on the reverted values so the user can adjust. On macOS this
    // runs from QDialog::finished, where the dialog is already going away and
    // there is nothing left to hold open -- falling through simply rewrites the
    // unchanged originals and skips the restart.
    return;
#endif
  }

  // Applying never stops work already running; it finishes on the database it
  // was started on. Said before anything is written when that database is one
  // this change removes or points elsewhere, since its result then lands
  // somewhere the user is no longer looking.
  if (runtime_apply_needed_ && restart_mode_ < kDeepRestartCode) {
    const auto running = key_dbs_tab_->OperationsLeftRunning();
    if (!running.isEmpty() && !confirm_operations_left_running(running)) {
#ifndef Q_OS_MACOS
      return;
#else
      // Already closing (see above): declining keeps everything as it was,
      // the key database changes included.
      revert_all_tabs();
#endif
    }
  }

  // Noted before the renamed paths are saved: from then until each folder
  // has moved, the stored list names folders that are not there yet.
  auto moves = key_dbs_tab_->TakePendingMoves();
  NotePendingKeyDatabaseMoves(moves);

  // What the key databases in use were built from, put back should the new
  // configuration not open (see ApplyKeyDatabaseChanges() below).
  if ((runtime_apply_needed_ && restart_mode_ < kDeepRestartCode) ||
      !moves.isEmpty()) {
    MarkKeyDatabaseRestorePoint();
  }

  general_tab_->ApplySettings();
  appearance_tab_->ApplySettings();
  // Network settings are not offered in a sandbox, and are not applied there.
  if (is_offered(network_tab_)) network_tab_->ApplySettings();

  // A list the user declined to overwrite, or one that could not be saved,
  // names no renamed folder, so none is moved.
  if (!key_dbs_tab_->ApplySettings()) {
    for (const auto& move : moves)
      ForgetPendingKeyDatabaseMove(move.database_id);
    moves.clear();
  }
  key_gen_tab_->ApplySettings();

  // The GnuPG page declares a deep restart when edited but its ApplySettings()
  // was never wired up, so those changes were dropped on OK and the restart
  // applied nothing. Guarded like the tab itself, which is only shown when the
  // engine is supported.
#if GF_ENGINE_GNUPG
  if (is_offered(gnupg_tab_)) gnupg_tab_->ApplySettings();
#endif

  if (is_offered(rpgp_tab_)) rpgp_tab_->ApplySettings();

  advanced_tab_->ApplySettings();

  // Applied synchronously, before the flush below: these pages are destroyed
  // with the dialog a few lines further down, so anything queued would run
  // against a page that no longer exists.
  for (const auto& page : native_pages_) {
    if (!page.isNull()) page->Apply();
  }

  emit SignalAppearanceChanged();

  // Before the key databases are opened again, which starts agents too. A
  // restart does it by itself.
  if (key_dbs_tab_->ApplySmartCardChoice() &&
      restart_mode_ < kDeepRestartCode) {
    ApplySmartCardEngineChange(isVisible() ? this : parentWidget());
  }

  // After every page has written, so the Runtime is built from all of it. A
  // deep restart pending anyway rebuilds everything, so it is not done twice
  // -- except for folder moves: the renamed paths are already saved, and
  // nothing after the restart would move the folders to them. The restart
  // waits for the apply (see MainWindow's settings dialog handler).
  if (runtime_apply_needed_ || !moves.isEmpty()) {
    if (restart_mode_ < kDeepRestartCode || !moves.isEmpty()) {
      // Over the main window: this dialog closes right after.
      ApplyKeyDatabaseChanges(moves, parentWidget());
    }
  }

  // Every page has written by now, so this is the first moment at which
  // "the settings changed" is true of all of them rather than of some.
  Module::TriggerEvent(
      "SETTINGS_CHANGED",
      {{"restart_required",
        GFBuffer{QString::number(restart_mode_ != kNonRestartCode ? 1 : 0)}}});

  // Only what is already posted is delivered: a full processEvents() here let
  // user input in, so OK could be pressed again, or the dialog closed, while
  // this was still applying.
  QCoreApplication::sendPostedEvents(nullptr, 0);

  if (restart_mode_ != kNonRestartCode) {
    emit SignalRestartNeeded(restart_mode_);
  }

  // On macOS this runs from QDialog::finished, once the dialog has closed:
  // closing it a second time from there crashed inside Qt.
#ifndef Q_OS_MACOS
  close();
#endif

  Module::TriggerEvent("SETTINGS_DIALOG_CLOSED");

#ifdef Q_OS_MACOS
  // Later, so the rest of finished still reaches a live dialog (see the
  // constructor).
  deleteLater();
#endif
}

auto SettingsDialog::SystemDefaultLanguageName() -> QString {
  return tr("System Default");
}

}  // namespace GpgFrontend::UI
