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

#include "SettingsAppearance.h"

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/model/SettingsObject.h"
#include "core/utils/MemoryUtils.h"
#include "ui/function/AppearanceFont.h"
#include "ui/function/TextDirection.h"
#include "ui/struct/settings_object/AppearanceSO.h"
#include "ui_AppearanceSettings.h"

namespace GpgFrontend::UI {

namespace {

/// The one place the toolbar's crypto actions are enumerated on this page: it
/// pairs each operation bit with the check box that offers it, so a new
/// operation is a single row here instead of an edit in three parallel lists.
/// The order matches the grid in the .ui file.
struct ToolBarOperaEntry {
  GpgOperation opera;
  QCheckBox* Ui_AppearanceSettings::* box;
};

constexpr std::array<ToolBarOperaEntry, 7> kToolBarOperas{{
    {kENCRYPT, &Ui_AppearanceSettings::encrCheckBox},
    {kDECRYPT, &Ui_AppearanceSettings::decrCheckBox},
    {kSIGN, &Ui_AppearanceSettings::signCheckBox},
    {kVERIFY, &Ui_AppearanceSettings::verifyCheckBox},
    {kENCRYPT_SIGN, &Ui_AppearanceSettings::encrSignCheckBox},
    {kDECRYPT_VERIFY, &Ui_AppearanceSettings::decrVerifyCheckBox},
    {kSYMMETRIC_ENCRYPT, &Ui_AppearanceSettings::symmetricEncrCheckBox},
}};

/// The grid rows whose actions share one toolbar button, with the picker for
/// the one a click runs; kNONE pads the shorter family.
struct ToolBarDefaultEntry {
  QComboBox* Ui_AppearanceSettings::* combo;
  std::array<GpgOperation, 3> operas;
};

constexpr std::array<ToolBarDefaultEntry, 2> kToolBarDefaults{{
    // No Sym. Encrypt: it is never a default (kNeverDefaultOperas).
    {&Ui_AppearanceSettings::encrDefaultComboBox,
     {kENCRYPT, kENCRYPT_SIGN, kNONE}},
    {&Ui_AppearanceSettings::decrDefaultComboBox,
     {kDECRYPT, kDECRYPT_VERIFY, kNONE}},
}};

auto OperaBox(Ui_AppearanceSettings* ui, GpgOperation opera) -> QCheckBox* {
  for (const auto& entry : kToolBarOperas) {
    if (entry.opera == opera) return ui->*entry.box;
  }
  return nullptr;
}

/// Offer only the row's ticked actions, keeping @p preferred selected while it
/// is one of them. A picker is hidden while there is nothing to choose
/// between, and the "On click" line with it once no row has a choice: that is
/// the default setup, which so looks exactly as it did before.
void RefreshDefaultPicker(Ui_AppearanceSettings* ui,
                          const ToolBarDefaultEntry& entry, int preferred) {
  auto* combo = ui->*entry.combo;
  const QSignalBlocker blocker(combo);
  combo->clear();
  for (const auto opera : entry.operas) {
    if (opera == kNONE || !OperaBox(ui, opera)->isChecked()) continue;
    combo->addItem(OperaBox(ui, opera)->text(), static_cast<int>(opera));
    if ((preferred & opera) != 0) combo->setCurrentIndex(combo->count() - 1);
  }

  combo->setHidden(combo->count() < 2);

  bool any_choice = false;
  for (const auto& e : kToolBarDefaults) {
    any_choice = any_choice || !(ui->*e.combo)->isHidden();
  }
  ui->toolbarDefaultsLabel->setHidden(!any_choice);
}

// A count larger than the rows leaves zeroed entries whose null member
// pointer the page would dereference.
constexpr auto EveryToolBarRowIsFilled() -> bool {
  for (const auto& e : kToolBarOperas) {
    if (e.box == nullptr) return false;
  }
  return true;
}
static_assert(EveryToolBarRowIsFilled(),
              "kToolBarOperas has more slots than rows");

/// The stored family as a font the combo boxes can select, falling back to the
/// bundled monospaced family when nothing was ever chosen. That fallback has
/// to match what the surfaces actually render with, or the page misreports the
/// state it is there to show.
auto FamilyOrBundledDefault(const QString& family) -> QFont {
  if (family.isEmpty()) return DefaultMonospaceFont();
  return {family};
}

/// The inverse of FamilyOrBundledDefault(): the bundled family is stored as
/// "unset" rather than as its own name. Otherwise the first OK press pins the
/// user to today's bundled family by name, and a later change of which font
/// ships would leave them on the not-installed fallback path instead of
/// following the new default. Someone who picks it deliberately gets the same
/// rendering either way, so nothing is lost.
auto FamilyOrUnset(const QFont& font) -> QString {
  const auto family = font.family();
  if (family.compare(BundledMonospaceFamily(), Qt::CaseInsensitive) == 0) {
    return {};
  }
  return family;
}

}  // namespace

AppearanceTab::AppearanceTab(QWidget* parent)
    : QWidget(parent), ui_(SecureCreateSharedObject<Ui_AppearanceSettings>()) {
  ui_->setupUi(this);

  ui_->themeBox->setTitle(tr("Theme"));
  ui_->themaLabel->setText(tr("Theme"));

  ui_->toolbarBox->setTitle(tr("Toolbar"));

  ui_->toolbarIconSizeLabel->setText(tr("Icon Size"));
  ui_->smallRadioButton->setText(tr("small"));
  ui_->mediumRadioButton->setText(tr("medium"));
  ui_->largeRadioButton->setText(tr("large"));

  ui_->toolbarIconStyleLabel->setText(tr("Icon Style"));
  ui_->justTextRadioButton->setText(tr("just text"));
  ui_->justIconRadioButton->setText(tr("just icons"));
  ui_->textAndIconsRadioButton->setText(tr("text and icons"));

  ui_->toolbarOperasLabel->setText(tr("Actions"));

  // The actions of one row share a toolbar button; its picker chooses the one
  // a click runs, and the rest stay in the button's right-click list.
  ui_->toolbarDefaultsLabel->setText(tr("On click"));
  ui_->toolbarDefaultsLabel->setToolTip(
      tr("What a click on the Encrypt and Decrypt toolbar buttons does. The "
         "other ticked actions of the row stay in the list shown on "
         "right-click."));
  for (const auto& entry : kToolBarDefaults) {
    auto* combo = ui_.get()->*entry.combo;
    combo->setToolTip(ui_->toolbarDefaultsLabel->toolTip());
    for (const auto opera : entry.operas) {
      if (opera == kNONE) continue;
      connect(OperaBox(ui_.get(), opera), &QCheckBox::toggled, this,
              [this, entry, combo]() {
                RefreshDefaultPicker(ui_.get(), entry,
                                     combo->currentData().toInt());
              });
    }
  }

  ui_->textEditorBox->setTitle(tr("Text Editor"));
  ui_->textEditorFontLabel->setText(tr("Font Family"));
  ui_->fontSizeTextEditorLabel->setText(tr("Font Size"));
  ui_->textEditorTabSizeLabel->setText(tr("Tab Size"));

  ui_->showAllFontsCheckBox->setText(tr("Show all fonts"));
  ui_->showAllFontsCheckBox->setToolTip(
      tr("Also offer proportional fonts for both surfaces below. They line up "
         "best with a monospaced one, but scripts such as Arabic are only "
         "shaped correctly by a font that covers them, and the monospaced font "
         "shipped with GpgFrontend covers Latin, Greek and Cyrillic only."));

  ui_->fontSizeBox->setTitle(tr("Status Panel"));
  ui_->infoBoardFontLabel->setText(tr("Font Family"));
  ui_->fontSizeInformationBoardLabel->setText(tr("Font Size"));

  // Both surfaces default to the monospaced set, which keeps the aligned
  // operation output of the status panel intact. It is only a default: a
  // monospaced family that covers the user's script may not exist at all, so
  // the checkbox widens both combos rather than the editor's alone.
  connect(ui_->showAllFontsCheckBox, &QCheckBox::toggled, this,
          [this](bool checked) { apply_font_filters(checked); });

  icon_size_group_ = new QButtonGroup(this);
  icon_size_group_->addButton(ui_->smallRadioButton, 1);
  icon_size_group_->addButton(ui_->mediumRadioButton, 2);
  icon_size_group_->addButton(ui_->largeRadioButton, 3);

  icon_style_group_ = new QButtonGroup(this);
  icon_style_group_->addButton(ui_->justTextRadioButton, 1);
  icon_style_group_->addButton(ui_->justIconRadioButton, 2);
  icon_style_group_->addButton(ui_->textAndIconsRadioButton, 3);

  // The ranges the stored values are read in, so the page cannot save one
  // that is read back as the default.
  ui_->fontSizeInformationBoardSpinBox->setRange(AppearanceSO::kMinFontSize,
                                                 AppearanceSO::kMaxFontSize);
  ui_->textEditorFontSizeSpinBox->setRange(AppearanceSO::kMinFontSize,
                                           AppearanceSO::kMaxFontSize);
  ui_->textEditorTabSizeSpinBox->setRange(AppearanceSO::kMinTabSize,
                                          AppearanceSO::kMaxTabSize);

  SetSettings();

  connect(ui_->themeComboBox, &QComboBox::currentIndexChanged, this,
          &AppearanceTab::SignalRestartNeeded);
}

void AppearanceTab::apply_font_filters(bool show_all_fonts) {
  const auto filters =
      show_all_fonts ? QFontComboBox::AllFonts : QFontComboBox::MonospacedFonts;

  // Reapplying each family afterwards: narrowing the filter drops the current
  // entry from the list, and the combo would otherwise silently settle on
  // whatever is left.
  for (auto* box : {ui_->textEditorFontComboBox, ui_->infoBoardFontComboBox}) {
    const auto current = box->currentFont();
    box->setFontFilters(filters);
    box->setCurrentFont(current);
  }
}

void AppearanceTab::SetSettings() {
  const auto appearance = AppearanceSO(SettingsObject(AppearanceSO::kName));

  // A stored value the page has no choice for ticks none, and OK keeps it.
  const auto check_only = [](QButtonGroup* group, QAbstractButton* button) {
    if (button != nullptr) {
      button->setChecked(true);
      return;
    }
    group->setExclusive(false);
    for (auto* each : group->buttons()) each->setChecked(false);
    group->setExclusive(true);
  };

  QAbstractButton* icon_size_button = nullptr;
  switch (appearance.tool_bar_icon_width) {
    case 12:
      icon_size_button = ui_->smallRadioButton;
      break;
    case 24:
      icon_size_button = ui_->mediumRadioButton;
      break;
    case 32:
      icon_size_button = ui_->largeRadioButton;
      break;
    default:
      break;
  }
  check_only(icon_size_group_, icon_size_button);

  QAbstractButton* icon_style_button = nullptr;
  switch (appearance.tool_bar_button_style) {
    case Qt::ToolButtonTextOnly:
      icon_style_button = ui_->justTextRadioButton;
      break;
    case Qt::ToolButtonIconOnly:
      icon_style_button = ui_->justIconRadioButton;
      break;
    case Qt::ToolButtonTextUnderIcon:
      icon_style_button = ui_->textAndIconsRadioButton;
      break;
    default:
      break;
  }
  check_only(icon_style_group_, icon_style_button);

  ui_->fontSizeInformationBoardSpinBox->setValue(
      appearance.info_board_font_size);

  // A family the user picked while "show all fonts" was on is not in the
  // monospaced list, so the filter has to be widened before it can be
  // selected — otherwise the combo lands on something else and the next OK
  // would quietly overwrite their choice. Either surface having a proportional
  // family is enough, since one checkbox governs both.
  const auto info_board_font =
      FamilyOrBundledDefault(appearance.info_board_font_family);
  const auto text_editor_font =
      FamilyOrBundledDefault(appearance.text_editor_font_family);

  const auto show_all_fonts =
      !QFontDatabase::isFixedPitch(text_editor_font.family()) ||
      !QFontDatabase::isFixedPitch(info_board_font.family());

  ui_->showAllFontsCheckBox->setChecked(show_all_fonts);
  apply_font_filters(show_all_fonts);

  ui_->infoBoardFontComboBox->setCurrentFont(info_board_font);
  ui_->textEditorFontComboBox->setCurrentFont(text_editor_font);

  ui_->textEditorFontSizeSpinBox->setValue(appearance.text_editor_font_size);
  ui_->textEditorTabSizeSpinBox->setValue(appearance.text_editor_tab_size);

  // Refilled, not appended to: every revert added the styles once more. Its
  // signals stay quiet, as loading is no change of the user's.
  const QSignalBlocker theme_blocker(ui_->themeComboBox);
  ui_->themeComboBox->clear();
  for (const auto& s : QStyleFactory::keys()) {
    ui_->themeComboBox->addItem(s.toLower());
  }

  auto settings = GetSettings();
  auto theme = SettingItems::kTheme.Read(settings);

  auto target_theme_index = ui_->themeComboBox->findText(theme);
  if (theme.isEmpty() || target_theme_index == -1) {
    ui_->themeComboBox->setCurrentIndex(
        ui_->themeComboBox->findText(QApplication::style()->name()));
  } else {
    ui_->themeComboBox->setCurrentIndex(target_theme_index);
  }

  for (const auto& entry : kToolBarOperas) {
    (ui_.get()->*entry.box)
        ->setChecked((appearance.tool_bar_crypto_operas_type & entry.opera) !=
                     0);
  }

  for (const auto& entry : kToolBarDefaults) {
    RefreshDefaultPicker(ui_.get(), entry,
                         appearance.tool_bar_crypto_default_operas);
  }
}

void AppearanceTab::ApplySettings() {
  SettingsObject general_settings_state(AppearanceSO::kName);
  AppearanceSO appearance(general_settings_state);

  // Nothing ticked: the stored value had no choice here, and stays.
  switch (icon_size_group_->checkedId()) {
    case 1:
      appearance.tool_bar_icon_width = appearance.tool_bar_icon_height = 12;
      break;
    case 2:
      appearance.tool_bar_icon_width = appearance.tool_bar_icon_height = 24;
      break;
    case 3:
      appearance.tool_bar_icon_width = appearance.tool_bar_icon_height = 32;
      break;
    default:
      break;
  }

  switch (icon_style_group_->checkedId()) {
    case 1:
      appearance.tool_bar_button_style = Qt::ToolButtonTextOnly;
      break;
    case 2:
      appearance.tool_bar_button_style = Qt::ToolButtonIconOnly;
      break;
    case 3:
      appearance.tool_bar_button_style = Qt::ToolButtonTextUnderIcon;
      break;
    default:
      break;
  }

  appearance.info_board_font_size =
      ui_->fontSizeInformationBoardSpinBox->value();
  appearance.info_board_font_family =
      FamilyOrUnset(ui_->infoBoardFontComboBox->currentFont());
  appearance.text_editor_font_family =
      FamilyOrUnset(ui_->textEditorFontComboBox->currentFont());
  appearance.text_editor_font_size = ui_->textEditorFontSizeSpinBox->value();
  appearance.text_editor_tab_size = ui_->textEditorTabSizeSpinBox->value();

  appearance.tool_bar_crypto_operas_type = kNONE;
  for (const auto& entry : kToolBarOperas) {
    appearance.tool_bar_crypto_operas_type |=
        (ui_.get()->*entry.box)->isChecked() ? entry.opera : kNONE;
  }

  appearance.tool_bar_crypto_default_operas = kNONE;
  for (const auto& entry : kToolBarDefaults) {
    appearance.tool_bar_crypto_default_operas |=
        (ui_.get()->*entry.combo)->currentData().toInt();
  }

  general_settings_state.Store(appearance.ToJson());

  auto settings = GetSettings();
  SettingItems::kTheme.Write(settings, ui_->themeComboBox->currentText());
}

}  // namespace GpgFrontend::UI
