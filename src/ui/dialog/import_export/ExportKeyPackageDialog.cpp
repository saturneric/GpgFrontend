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

#include "ExportKeyPackageDialog.h"

#include <QFileDialog>

#include "core/function/KeyPackageOperator.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "plat/common/PlatformClipboard.h"
#include "ui/dialog/MetaListDialog.h"
#include "ui/dialog/SecretPrompt.h"
#include "ui/dialog/import_export/KeyPackageImportSummary.h"
#include "ui/function/FilePanelPath.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/UIStyle.h"
#include "ui/widgets/MetaListPanel.h"
#include "ui/widgets/SecretEntryPanel.h"

namespace GpgFrontend::UI {

namespace {

auto StepIndex(KeyPackageExportStep step) -> int {
  return static_cast<int>(step);
}

/// Rows the key table shows before it scrolls. A longer selection scrolls
/// rather than stretching the wizard, so every step keeps the size of the
/// first.
constexpr int kKeyTableVisibleRows = 5;

/// How often a new name is tried when a folder of that name is already there.
/// The names are random, so a second try practically always succeeds.
constexpr int kNameAttempts = 8;

/// The end of a long path is the part that names the folder.
void ShowPath(QLineEdit* edit, const QString& path) {
  const auto native = QDir::toNativeSeparators(path);
  edit->setText(native);
  edit->setToolTip(native);
  edit->setCursorPosition(static_cast<int>(native.size()));
}

/// How long a copied package key stays on the clipboard (marked for
/// clipboard managers, cleared afterwards if it is still there).
constexpr std::chrono::seconds kKeyClipboardExpiry{60};

auto WarningLabel(QWidget* parent) -> QLabel* {
  auto* label = new QLabel(parent);
  label->setWordWrap(true);
  SetLabelTextColor(label, WarningColor(parent->palette()));
  label->hide();
  return label;
}

/// A column under a radio button or check box, lined up with its text rather
/// than its indicator.
auto IndentedColumn(QWidget* parent) -> QVBoxLayout* {
  auto* column = new QVBoxLayout();
  const auto* style = parent->style();
  column->setContentsMargins(
      style->pixelMetric(QStyle::PM_IndicatorWidth) +
          style->pixelMetric(QStyle::PM_CheckBoxLabelSpacing),
      0, 0, 0);
  column->setSpacing(4);
  return column;
}

}  // namespace

ExportKeyPackageDialog::ExportKeyPackageDialog(int channel,
                                               GpgAbstractKeyPtrList keys,
                                               Preset preset, QWidget* parent)
    : GeneralWizard(typeid(ExportKeyPackageDialog).name(), tr("Export"),
                    parent),
      current_gpg_context_channel_(channel),
      keys_(std::move(keys)) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return current_gpg_context_channel_; },
      [this](int channel) { current_gpg_context_channel_ = channel; });

  setAttribute(Qt::WA_DeleteOnClose);
  setWindowTitle(tr("Export As Key Package"));

  // The version decides whether the keys can go to gfpipe. Under GnuPG a
  // version 4 key is told by its fingerprint alone; only a longer one is
  // exported once and parsed.
  auto& repository =
      GpgKeyRepository::GetInstance(current_gpg_context_channel_);
  for (const auto& key : keys_) {
    if (key == nullptr) continue;
    const auto version = key->KeyType() == GpgAbstractKeyType::kGPG_KEY
                             ? repository.GetKeyVersion(key->Fingerprint())
                             : 0;
    // A private key counts only when its secret would come along: a card
    // key or a stub exports to a backup that cannot sign or decrypt.
    const auto exportable = KeyPackageOperator::HasExportableSecret(*key);
    entries_.append(
        {key->Name(), key->Email(), key->ID(), exportable, version});
    if (exportable) with_private_++;
  }

  name_ = KeyPackageOperator::GetInstance(current_gpg_context_channel_)
              .GenerateKeyPackageName();
  bundled_gfpipe_ = KeyPackageOperator::BundledGfPipe();

  build_keys_page(preset);
  build_purpose_page();
  build_pin_page();
  build_save_page();

  for (auto* box : {only_private_box_, include_private_box_, legacy_box_,
                    remove_passphrase_box_, protect_public_box_}) {
    connect(box, &QCheckBox::toggled, this,
            &ExportKeyPackageDialog::slot_state_changed);
  }
  connect(use_group_, &QButtonGroup::idToggled, this, [this](int, bool on) {
    if (on) slot_state_changed();
  });
  connect(entry_, &SecretEntryPanel::SignalStateChanged, this,
          &ExportKeyPackageDialog::slot_state_changed);
  connect(location_button_, &QPushButton::clicked, this,
          &ExportKeyPackageDialog::slot_choose_location);
  connect(this, &QWizard::currentIdChanged, this,
          &ExportKeyPackageDialog::slot_page_changed);

  set_location(GetDefaultUserFilePath());
}

auto ExportKeyPackageDialog::PackageName() const -> QString { return name_; }

void ExportKeyPackageDialog::SetPackageName(const QString& name) {
  if (name.isEmpty()) return;
  name_ = name;
  slot_state_changed();
}

auto ExportKeyPackageDialog::add_page(KeyPackageExportStep step)
    -> GeneralWizardPage* {
  // Numbered for a PIN, the first choice; slot_state_changed() renumbers them
  // when the purpose changes.
  const auto protection = KeyPackageProtection::kPIN_FILE;
  auto* page = AddStep(KeyPackageExportStepNumber(step, protection),
                       KeyPackageExportStepCount(protection),
                       KeyPackageExportStepTitle(step), StepIndex(step));
  pages_.at(StepIndex(step)) = page;
  return page;
}

auto ExportKeyPackageDialog::nextId() const -> int {
  // QWizard asks while the pages are still being added; choice() reads them
  // all, and the save page is built last.
  if (mechanism_label_ == nullptr) return GeneralWizard::nextId();
  const auto next =
      NextKeyPackageExportStep(static_cast<KeyPackageExportStep>(currentId()),
                               KeyPackageEffectiveProtection(choice()));
  return next ? StepIndex(*next) : -1;
}

void ExportKeyPackageDialog::build_keys_page(Preset preset) {
  auto* page = add_page(KeyPackageExportStep::kKeys);
  auto* layout = PageLayout(page);
  AddLead(layout,
          tr("Check which keys go into the package, and whether their private "
             "keys go with them."),
          page);

  contents_summary_ = new QLabel(page);
  contents_summary_->setWordWrap(true);
  layout->addWidget(contents_summary_);

  // Two independent questions. The first narrows the set of keys; the second
  // decides what of each key is written. Neither is offered where it could
  // only empty the set or change nothing.
  KeyPackageExportChoice initial;
  initial.selected = static_cast<int>(entries_.size());
  initial.with_private = with_private_;

  only_private_box_ =
      new QCheckBox(tr("Only export keys with a private key"), page);
  only_private_box_->setEnabled(CanFilterToPrivateKeys(initial));
  only_private_box_->setChecked(preset.only_with_private &&
                                only_private_box_->isEnabled());
  layout->addWidget(only_private_box_);

  include_private_box_ = new QCheckBox(tr("Include private keys"), page);
  include_private_box_->setEnabled(CanIncludePrivateKeys(initial));
  include_private_box_->setChecked(preset.include_private &&
                                   include_private_box_->isEnabled());
  layout->addWidget(include_private_box_);

  // Beside the box it explains, and only while it is ticked. Not a warning:
  // a private key keeps its passphrase in the package. Taking it away is the
  // risk, and that is warned about where it is offered.
  private_note_label_ = CreateDetailLabel(
      tr("Private keys keep their passphrase. Without it, nobody can use "
         "them."),
      page);
  private_note_label_->setWordWrap(true);
  private_note_label_->hide();
  include_private_box_->setAccessibleDescription(private_note_label_->text());
  layout->addWidget(private_note_label_);

  limits_label_ =
      CreateDetailLabel(DescribeKeyPackageContentLimits(initial), page);
  limits_label_->setWordWrap(true);
  limits_label_->setVisible(!limits_label_->text().isEmpty());
  layout->addWidget(limits_label_);

  // A table rather than a list: two keys can share a name, and the email and
  // key ID beside it are what tell them apart before anything is written.
  keys_model_ = new QStandardItemModel(this);
  keys_model_->setHorizontalHeaderLabels(KeyPackageKeyColumns());

  keys_table_ = new QTableView(page);
  keys_table_->setModel(keys_model_);
  keys_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  keys_table_->setSelectionMode(QAbstractItemView::NoSelection);
  keys_table_->setFocusPolicy(Qt::TabFocus);
  keys_table_->setShowGrid(false);
  keys_table_->setWordWrap(false);
  keys_table_->setTextElideMode(Qt::ElideRight);
  keys_table_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  keys_table_->verticalHeader()->hide();
  keys_table_->horizontalHeader()->setHighlightSections(false);
  keys_table_->horizontalHeader()->setStretchLastSection(true);
  keys_table_->setAccessibleName(tr("Keys to export"));
  refresh_key_table(initial);

  // Name and email share what is left; the ID and the outcome take what they
  // need, so neither is ever elided.
  auto* header = keys_table_->horizontalHeader();
  header->setSectionResizeMode(0, QHeaderView::Stretch);
  header->setSectionResizeMode(1, QHeaderView::Stretch);
  header->setSectionResizeMode(2, QHeaderView::ResizeToContents);
  header->setSectionResizeMode(3, QHeaderView::ResizeToContents);

  const auto visible_rows =
      std::clamp(static_cast<int>(entries_.size()), 1, kKeyTableVisibleRows);
  keys_table_->setFixedHeight(
      header->sizeHint().height() +
      (visible_rows * keys_table_->verticalHeader()->defaultSectionSize()) +
      (2 * keys_table_->frameWidth()));

  layout->addSpacing(4);
  layout->addWidget(keys_table_);

  layout->addStretch(1);

  page->complete = [this]() {
    return CanAdvanceKeyPackageExport(KeyPackageExportStep::kKeys, choice());
  };
}

void ExportKeyPackageDialog::build_purpose_page() {
  auto* page = add_page(KeyPackageExportStep::kPurpose);
  auto* layout = PageLayout(page);
  AddLead(layout, tr("What do you want to do with these keys?"), page);

  use_group_ = new QButtonGroup(this);

  // One option per purpose, with what it means right under it. What each
  // needs is asked on the next step.
  const auto add_option = [&](KeyPackageProtection use, const QString& text,
                              const QString& object_name) {
    auto* radio = new QRadioButton(text, page);
    radio->setObjectName(object_name);
    use_group_->addButton(radio, static_cast<int>(use));
    auto* column = IndentedColumn(page);
    auto* detail =
        CreateDetailLabel(DescribeKeyPackageProtectionOption(use), page);
    detail->setWordWrap(true);
    radio->setAccessibleDescription(detail->text());
    column->addWidget(detail);
    layout->addWidget(radio);
    layout->addLayout(column);
    return std::tuple{radio, column, detail};
  };

  auto [move_radio, move_column, move_detail] =
      add_option(KeyPackageProtection::kPIN_FILE,
                 tr("Move them to another device"), u"moveUseRadio"_s);
  move_radio_ = move_radio;
  move_detail_ = move_detail;

  layout->addSpacing(8);

  auto [scripts_radio, scripts_column, scripts_detail] =
      add_option(KeyPackageProtection::kPLAIN,
                 tr("Use them with git, scripts or CI"), u"scriptsUseRadio"_s);
  scripts_radio_ = scripts_radio;
  scripts_detail_ = scripts_detail;
  scripts_unavailable_label_ = WarningLabel(page);
  scripts_column->addWidget(scripts_unavailable_label_);

  // No step of their own: what git and scripts need is said, and offered,
  // under their choice, and the next step is saving.
  scripts_options_ = new QWidget(page);
  auto* scripts_layout = new QVBoxLayout(scripts_options_);
  scripts_layout->setContentsMargins(0, 4, 0, 0);
  scripts_layout->setSpacing(4);

  // gfpipe is what git and scripts run, so it always goes with this purpose.
  gfpipe_about_ = CreateDetailLabel(
      bundled_gfpipe_.isEmpty()
          ? tr("This installation does not include gfpipe, the command line "
               "tool that reads the folder. Get it from a full GpgFrontend "
               "installation.")
          : tr("gfpipe is saved in the folder too: a small command line tool "
               "that works like gpg. git and scripts run it from there."),
      scripts_options_);
  // Named for the manual's screenshots, which need gfpipe in the folder.
  gfpipe_about_->setObjectName(bundled_gfpipe_.isEmpty() ? u"gfpipeMissing"_s
                                                         : u"gfpipeNote"_s);
  gfpipe_about_->setWordWrap(true);
  scripts_layout->addWidget(gfpipe_about_);

  remove_passphrase_box_ = new QCheckBox(
      tr("Remove the passphrase from the private keys"), scripts_options_);
  scripts_layout->addWidget(remove_passphrase_box_);
  remove_passphrase_warning_ = WarningLabel(scripts_options_);
  remove_passphrase_warning_->setText(
      tr("Anyone who can read the folder can then decrypt your messages and "
         "sign as you. If you keep it, gfpipe asks for it and can save it "
         "in that computer's key store. The keys in GpgFrontend keep their "
         "passphrase."));
  remove_passphrase_box_->setAccessibleDescription(
      remove_passphrase_warning_->text());
  auto* warning_column = IndentedColumn(scripts_options_);
  warning_column->addWidget(remove_passphrase_warning_);
  scripts_layout->addLayout(warning_column);
  scripts_column->addWidget(scripts_options_);

  // Public keys need no protection, so none is the default; who wants it
  // anyway gets the purpose's own: a PIN, or a key in the folder.
  layout->addSpacing(8);
  protect_public_box_ = new QCheckBox(page);
  protect_public_box_->setObjectName(u"protectPublicBox"_s);
  layout->addWidget(protect_public_box_);

  move_radio_->setChecked(true);

  layout->addStretch(1);

  page->complete = [this]() {
    return CanAdvanceKeyPackageExport(KeyPackageExportStep::kPurpose, choice());
  };
}

void ExportKeyPackageDialog::build_pin_page() {
  auto* page = add_page(KeyPackageExportStep::kPin);
  auto* layout = PageLayout(page);
  AddLead(layout,
          tr("Choose a PIN for the key file. You need it to import the keys, "
             "and it cannot be recovered."),
          page);

  auto texts = DefaultSecretPromptTexts(SecretPromptSubject::kKeyPackage,
                                        SecretPromptMode::kSET);
  // The lead says what the PIN is for; the row under the fields is kept for
  // what goes wrong and for the generator's notice.
  texts.hint = {};

  SecretEntryPanel::Config config;
  config.ask_current = false;
  config.ask_new = true;
  config.offer_generation = true;
  config.defer_validation = true;
  config.compact = true;
  config.texts = texts;
  entry_ = new SecretEntryPanel(config, page);
  entry_->setAccessibleName(tr("PIN to protect the key file"));
  layout->addWidget(entry_);

  layout->addSpacing(8);
  legacy_box_ = new QCheckBox(
      tr("Use the older format, for older GpgFrontend versions"), page);
  layout->addWidget(legacy_box_);

  layout->addStretch(1);

  page->complete = [this]() {
    return CanAdvanceKeyPackageExport(KeyPackageExportStep::kPin, choice());
  };
}

void ExportKeyPackageDialog::build_save_page() {
  auto* page = add_page(KeyPackageExportStep::kSave);
  auto* layout = PageLayout(page);
  AddLead(layout,
          tr("Choose where to save. A new folder is made there for these "
             "files."),
          page);

  // A read-only field with Browse beside it: the platform's own shape for
  // "a folder, and the button that picks it".
  auto* row = new QHBoxLayout();
  row->setSpacing(6);
  auto* label = new QLabel(tr("Save in"), page);
  location_edit_ = new QLineEdit(page);
  location_edit_->setReadOnly(true);
  location_edit_->setPlaceholderText(tr("No location chosen yet"));
  // Named for the manual's screenshots.
  location_edit_->setObjectName(u"packageLocationEdit"_s);
  label->setBuddy(location_edit_);
  location_button_ = new QPushButton(tr("Browse..."), page);
  location_button_->setAutoDefault(false);
  location_button_->setAccessibleName(tr("Choose where to save the folder"));
  row->addWidget(label);
  row->addWidget(location_edit_, 1);
  row->addWidget(location_button_);
  layout->addLayout(row);

  problem_label_ = WarningLabel(page);
  layout->addWidget(problem_label_);

  // What is about to happen, right above the button with no undo: what goes
  // in, and the folder with every file it will hold.
  layout->addSpacing(4);
  review_ = new MetaListPanel(page);
  layout->addWidget(review_);

  // How the files are sealed, as one quiet line under a hairline: true and
  // worth checking, but not something to fill in.
  auto* rule = new QFrame(page);
  rule->setFrameShape(QFrame::HLine);
  rule->setFrameShadow(QFrame::Sunken);
  layout->addSpacing(4);
  layout->addWidget(rule);

  auto* lock = new QLabel(page);
  lock->setPixmap(QIcon(u":/icons/lock.png"_s).pixmap(16, 16));
  lock->setAlignment(Qt::AlignTop);

  mechanism_label_ = CreateDetailLabel({}, page);
  mechanism_label_->setWordWrap(true);

  auto* mechanism_row = new QHBoxLayout();
  mechanism_row->setSpacing(8);
  mechanism_row->addWidget(lock, 0, Qt::AlignTop);
  mechanism_row->addWidget(mechanism_label_, 1);
  layout->addLayout(mechanism_row);

  layout->addStretch(1);

  page->complete = [this]() {
    return !exporting_ &&
           CanAdvanceKeyPackageExport(KeyPackageExportStep::kSave, choice());
  };

  // QWizard asks this page before it closes. The files are written behind a
  // waiting dialog first, and the wizard only closes once they exist, so a
  // failure leaves every choice where it was for another try.
  page->validate = [this]() {
    if (exported_) return true;
    if (!exporting_ &&
        CanAdvanceKeyPackageExport(KeyPackageExportStep::kSave, choice())) {
      start_export();
    }
    return false;
  };
}

void ExportKeyPackageDialog::slot_page_changed(int id) {
  // Queued: QWizard settles focus on its own buttons after announcing the new
  // page, and this has to land after that.
  QTimer::singleShot(0, this, [this, id]() {
    if (currentId() != id) return;

    switch (static_cast<KeyPackageExportStep>(id)) {
      case KeyPackageExportStep::kKeys:
        if (only_private_box_->isEnabled()) {
          only_private_box_->setFocus();
        } else if (include_private_box_->isEnabled()) {
          include_private_box_->setFocus();
        }
        break;
      case KeyPackageExportStep::kPurpose:
        if (auto* checked = use_group_->checkedButton()) checked->setFocus();
        break;
      case KeyPackageExportStep::kPin:
        if (!entry_->Acceptable()) entry_->FocusFirstField();
        break;
      case KeyPackageExportStep::kSave:
        if (auto* finish = button(QWizard::FinishButton);
            finish != nullptr && finish->isEnabled()) {
          finish->setFocus();
        } else {
          location_button_->setFocus();
        }
        break;
    }
  });
}

void ExportKeyPackageDialog::refresh_key_table(
    const KeyPackageExportChoice& choice) {
  const auto rows = BuildKeyPackageKeyRows(entries_, choice);
  // The muted text colour rather than the disabled one, which all but
  // disappears in a dark palette.
  const auto dimmed = MutedTextColor(palette());

  keys_model_->setRowCount(static_cast<int>(rows.size()));
  for (int r = 0; r < rows.size(); ++r) {
    const auto& row = rows.at(r);
    const std::array cells = {row.name, row.email, row.id, row.exported};
    for (int c = 0; c < static_cast<int>(cells.size()); ++c) {
      auto* item = new QStandardItem(cells.at(c));
      // As plain text: a user ID is whatever its author wrote.
      item->setToolTip(Qt::convertFromPlainText(cells.at(c)));
      // Left out, but still listed: greyed rather than removed.
      if (row.left_out) item->setForeground(dimmed);
      keys_model_->setItem(r, c, item);
    }
  }
}

auto ExportKeyPackageDialog::choice() const -> KeyPackageExportChoice {
  KeyPackageExportChoice choice;
  choice.selected = static_cast<int>(entries_.size());
  choice.with_private = with_private_;
  choice.only_with_private = only_private_box_->isChecked();
  choice.include_private = include_private_box_->isChecked();
  choice.v5_kept = CountKeyPackageV5Keys(entries_, choice);
  choice.protection = scripts_radio_->isChecked()
                          ? KeyPackageProtection::kPLAIN
                          : KeyPackageProtection::kPIN_FILE;
  choice.protect_public = protect_public_box_->isChecked();
  choice.pin_acceptable = entry_->Acceptable();
  choice.legacy_format = legacy_box_->isChecked();
  choice.for_gfpipe = !bundled_gfpipe_.isEmpty();
  choice.remove_passphrase = remove_passphrase_box_->isChecked();
  choice.name = name_;
  choice.location = location_;
  choice.location_writable = location_writable_;
  return choice;
}

auto ExportKeyPackageDialog::export_files() const -> KeyPackageExportFiles {
  return KeyPackageExportLayout(choice(),
                                QFileInfo(bundled_gfpipe_).fileName());
}

void ExportKeyPackageDialog::make_name_unique() {
  if (location_.isEmpty()) return;
  const QDir parent(location_);
  for (int i = 0; i < kNameAttempts && parent.exists(name_); ++i) {
    name_ = KeyPackageOperator::GetInstance(current_gpg_context_channel_)
                .GenerateKeyPackageName();
  }
}

void ExportKeyPackageDialog::set_location(const QString& location) {
  location_ = location;
  const QFileInfo info(location_);
  location_writable_ = info.isDir() && info.isWritable();
  make_name_unique();
  slot_state_changed();
}

void ExportKeyPackageDialog::slot_choose_location() {
  const auto chosen = QFileDialog::getExistingDirectory(
      this, tr("Choose Where to Save"),
      location_.isEmpty() ? GetDefaultUserFilePath() : location_);
  if (chosen.isEmpty()) return;

  set_location(chosen);
  if (auto* finish = button(QWizard::FinishButton);
      finish != nullptr && finish->isEnabled()) {
    finish->setFocus();
  }
}

void ExportKeyPackageDialog::slot_state_changed() {
  // Every page's widgets are read here; the save page is built last.
  if (mechanism_label_ == nullptr) return;

  auto current = choice();

  // A version 5 key brought back in by the filter takes the scripts option
  // away; the PIN is what is left.
  const auto scripts_allowed = CanUseKeyPackageWithScripts(current);
  if (!scripts_allowed && scripts_radio_->isChecked()) {
    const QSignalBlocker block(use_group_);
    move_radio_->setChecked(true);
    current = choice();
  }

  // Keys
  contents_summary_->setText(DescribeKeyPackageContents(current));
  private_note_label_->setVisible(KeyPackageIncludesPrivate(current));
  refresh_key_table(current);

  // Purpose, and what it needs. Four steps with a PIN, three without; a
  // package of public keys only needs no PIN for either purpose.
  const auto protection = KeyPackageEffectiveProtection(current);
  for (int i = 0; i < kKeyPackageExportPageCount; ++i) {
    const auto step = static_cast<KeyPackageExportStep>(i);
    pages_.at(i)->setSubTitle(
        StepSubTitle(KeyPackageExportStepNumber(step, protection),
                     KeyPackageExportStepCount(protection)));
  }
  const auto public_only = protection == KeyPackageProtection::kPUBLIC_ONLY;
  for (const auto& [radio, detail, use] :
       {std::tuple{move_radio_, move_detail_, KeyPackageProtection::kPIN_FILE},
        std::tuple{scripts_radio_, scripts_detail_,
                   KeyPackageProtection::kPLAIN}}) {
    detail->setText(DescribeKeyPackageProtectionOption(use, public_only));
    radio->setAccessibleDescription(detail->text());
  }
  // Only a package of public keys has the choice; private keys are always
  // protected.
  protect_public_box_->setVisible(!KeyPackageIncludesPrivate(current));
  protect_public_box_->setText(
      current.protection == KeyPackageProtection::kPLAIN
          ? tr("Protect the package with a key anyway")
          : tr("Protect the package with a PIN anyway"));
  const auto plain = current.protection == KeyPackageProtection::kPLAIN;
  scripts_options_->setEnabled(plain);
  scripts_options_->setVisible(scripts_allowed);
  scripts_radio_->setEnabled(scripts_allowed);
  scripts_unavailable_label_->setText(
      DescribeKeyPackageScriptsUnavailable(current));
  scripts_unavailable_label_->setVisible(!scripts_allowed);
  remove_passphrase_box_->setEnabled(KeyPackageIncludesPrivate(current));
  remove_passphrase_warning_->setVisible(KeyPackageRemovesPassphrase(current));

  // Save
  ShowPath(location_edit_, location_);
  QString problem;
  for (const auto p :
       KeyPackageExportProblems(KeyPackageExportStep::kSave, current)) {
    // An empty location already says so in its own field.
    if (p == KeyPackageExportProblem::kLocationNotWritable) {
      problem = DescribeKeyPackageExportProblem(p);
      break;
    }
  }
  problem_label_->setText(problem);
  problem_label_->setVisible(!problem.isEmpty());
  location_edit_->setAccessibleDescription(problem);

  review_->SetRows(BuildKeyPackageReviewRows(current, export_files()));
  mechanism_label_->setText(DescribeKeyPackageProtection(current));

  for (auto* page : pages_) emit page->completeChanged();
}

void ExportKeyPackageDialog::start_export() {
  make_name_unique();
  const auto current = choice();
  const auto files = export_files();

  // A folder of its own, made now: nothing in it can be replaced, and a
  // failure can take it away again without touching anything else.
  if (!QDir(location_).mkdir(name_)) {
    finish_export(false,
                  tr("The folder %1 could not be made.")
                      .arg(QDir::toNativeSeparators(files.folder)),
                  {}, {});
    return;
  }
  // Refused on a file system without permissions (FAT on a USB stick): the
  // export goes on, and the user is told the folder is readable by others.
  readable_by_others_ = !QFile::setPermissions(
      files.folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);

  // Filtered into a copy: the list the wizard was handed stays whole, so a
  // retry after a failure, or a change of mind on the first step, starts from
  // every key again.
  GpgAbstractKeyPtrList keys;
  for (const auto& key : keys_) {
    if (key != nullptr &&
        KeyPackageKeepsKey(KeyPackageOperator::HasExportableSecret(*key),
                           current)) {
      keys.push_back(key);
    }
  }
  const auto secret = KeyPackageIncludesPrivate(current);
  const auto pin = entry_->Secret();
  const auto channel = current_gpg_context_channel_;

  set_busy(true);

  // What the export reported. WaitForOpera() returns only once it has; the
  // wizard is finished after that, because while the operation runs it
  // refuses to close.
  struct Outcome {
    bool reported = false;
    bool success = false;
    QString error;
    GFBuffer plain_key;
    KeyPackageExportFiles files;
    bool key_not_owner_only = false;
  };
  auto outcome = QSharedPointer<Outcome>::create();
  outcome->files = files;
  const QPointer<ExportKeyPackageDialog> self(this);

  if (KeyPackageWritesLegacy(current)) {
    GpgOperaHelper::WaitForOpera(
        this, tr("Exporting"), [=](const OperaWaitingHd& op_hd) {
          KeyPackageOperator::GetInstance(channel).GenerateKeyPackage(
              files.package, files.key, keys, pin, secret,
              [=](int err, const DataObjectPtr& data_object) {
                outcome->reported = true;
                outcome->success = err >= 0;
                if (err < 0 && data_object != nullptr &&
                    data_object->Check<QString>()) {
                  outcome->error = ExtractParams<QString>(data_object, 0);
                }
                op_hd();
              });
        });
  } else {
    KeyPackageV3Request request;
    request.package_path = files.package;
    request.key_path = files.key;
    request.keys = keys;
    request.secret = secret;
    request.remove_passphrase = KeyPackageRemovesPassphrase(current);
    request.protection = KeyPackageEffectiveProtection(current);
    if (request.protection == KeyPackageProtection::kPIN_FILE) {
      request.pin = pin;
    }
    if (!files.gfpipe.isEmpty()) request.gfpipe_program = bundled_gfpipe_;

    GpgOperaHelper::WaitForOpera(
        this, tr("Exporting"), [=](const OperaWaitingHd& op_hd) {
          KeyPackageOperator::GetInstance(channel).GenerateKeyPackageV3(
              request, [=](const KeyPackageV3Written& written) {
                outcome->reported = true;
                outcome->success = written.error.isEmpty();
                outcome->error = written.error;
                outcome->plain_key = written.plain_key;
                outcome->files.gfpipe = written.gfpipe_path;
                outcome->key_not_owner_only = written.key_not_owner_only;
                op_hd();
              });
        });
  }

  if (self == nullptr) return;
  if (outcome->key_not_owner_only) readable_by_others_ = true;
  finish_export(outcome->reported && outcome->success, outcome->error,
                outcome->plain_key, outcome->files);
}

void ExportKeyPackageDialog::finish_export(bool success, const QString& error,
                                           const GFBuffer& plain_key,
                                           const KeyPackageExportFiles& files) {
  set_busy(false);

  if (!success) {
    // Made for this export and holding nothing else: a half-written package
    // is not left behind.
    if (!files.folder.isEmpty()) QDir(files.folder).removeRecursively();
    slot_state_changed();

    QMessageBox box(QMessageBox::Critical, tr("Export Failed"),
                    tr("The key package could not be written."),
                    QMessageBox::Ok, this);
    box.setInformativeText(
        tr("Check that the folder you chose still exists and can be written "
           "to, then try again. Your choices are kept."));
    if (!error.isEmpty()) box.setDetailedText(error);
    box.exec();
    return;
  }

  exported_ = true;
  entry_->Clear();

  // The wizard closes first, so the result is not read over a form that
  // looks as if it were still waiting for input. The dialog belongs to the
  // window the wizard was opened from, and is shown once the wizard is gone:
  // it deletes itself on close.
  const QPointer<QWidget> owner = parentWidget();
  const auto plain = !plain_key.Empty();
  const auto with_gfpipe = !files.gfpipe.isEmpty();
  // Public keys only: no key file, and nothing in the folder is secret.
  const auto public_only = files.key.isEmpty();
  const auto title = tr("Key Package Exported");
  const auto subtitle = with_gfpipe
                            ? tr("gfpipe is ready to use in the new folder.")
                            : tr("Everything is saved in a new folder.");
  const auto git_command = u"git config --global gpg.program \"%1\""_s.arg(
      QDir::toNativeSeparators(files.gfpipe));
  const auto note =
      public_only && with_gfpipe
          ? tr("Run gfpipe from this folder as you would run gpg, to check "
               "signatures and encrypt. To check signed commits with git: %1. "
               "The folder holds public keys only.")
                .arg(git_command)
      : public_only
          ? tr("The package holds public keys only. Share it as it is: it "
               "opens without a PIN.")
      : with_gfpipe
          ? tr("Run gfpipe from this folder as you would run gpg. To sign "
               "with git: %1. Anyone who can read this folder can use your "
               "keys.")
                .arg(git_command)
      : plain
          ? tr("Anyone who can read this folder can use your keys. For a CI "
               "secret or the GFPIPE_KEY variable, copy the key.")
          : tr("Move the folder to the other device, or send the package and "
               "its key file separately. Tell the PIN another way. Delete the "
               "folder once the keys are imported.");
  const auto rows = BuildKeyPackageExportDoneRows(files, plain);

  // What the user must know about the result beyond the usual.
  QStringList warnings;
  // Only the key file says so when the package has a PIN: without its key
  // file and PIN the folder opens nothing.
  if (readable_by_others_ && !public_only && (plain || with_gfpipe)) {
    warnings << tr(
        "This folder's file system cannot limit who may read it: "
        "anyone who can read the folder can open the key file.");
  }
  if (KeyPackageTooLargeToImport(QFileInfo(files.package).size())) {
    warnings << tr(
        "This package is larger than GpgFrontend imports. Export "
        "fewer keys at a time to move them to another device.");
  }
  const auto done_text = tr("Done");
  const auto folder_text = tr("Show Folder");
  const auto copy_text = tr("Copy Key");
  const auto folder = files.folder;

  accept();

  QTimer::singleShot(0, qApp, [=]() {
    // Shown until the user is done with it: copying the key comes back here.
    for (;;) {
      MetaListDialog done(title, subtitle, owner);
      done.AddSection({}, rows);
      done.AddNote(note, plain);
      for (const auto& warning : warnings) done.AddNote(warning, true);
      done.AddButton(done_text, QDialogButtonBox::AcceptRole);
      const auto show_folder =
          done.AddButton(folder_text, QDialogButtonBox::ActionRole);
      const auto copy_key =
          plain ? done.AddButton(copy_text, QDialogButtonBox::ActionRole) : -1;
      done.exec();

      const auto picked = done.Choice();
      if (picked == show_folder) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
      } else if (copy_key >= 0 && picked == copy_key) {
        CopySensitiveText(plain_key.ConvertToQString(), kKeyClipboardExpiry);
        continue;
      }
      break;
    }
  });
}

void ExportKeyPackageDialog::set_busy(bool busy) {
  exporting_ = busy;
  for (const auto which :
       {QWizard::BackButton, QWizard::FinishButton, QWizard::CancelButton}) {
    if (auto* b = button(which)) b->setEnabled(!busy);
  }
  if (!busy) {
    emit pages_.at(StepIndex(KeyPackageExportStep::kSave))->completeChanged();
  }
}

void ExportKeyPackageDialog::changeEvent(QEvent* event) {
  GeneralWizard::changeEvent(event);
  // choice() reads every page, so wait until the last one is built.
  if (event->type() == QEvent::PaletteChange && mechanism_label_ != nullptr) {
    refresh_key_table(choice());
  }
}

void ExportKeyPackageDialog::done(int result) {
  if (exporting_) return;
  GeneralWizard::done(result);
}

}  // namespace GpgFrontend::UI
