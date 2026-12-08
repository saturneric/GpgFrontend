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

#include "core/typedef/GpgTypedef.h"
#include "ui/dialog/GeneralWizard.h"
#include "ui/dialog/import_export/KeyPackageExportSummary.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QStandardItemModel;
class QTableView;

namespace GpgFrontend::UI {

class MetaListPanel;
class SecretEntryPanel;

/**
 * @brief Export keys as a key package: which keys, what they are for, a PIN
 * when they are moved to another device, and where they are saved. Four
 * steps with a PIN, three for git, scripts or CI.
 *
 * Everything goes into one new folder with a random name: the package and
 * its key file. Moving the keys to another device seals the key file with a
 * PIN; using them with git and scripts saves a plain key and gfpipe, which
 * reads it by itself. The user only picks where the folder
 * goes.
 *
 * A GeneralWizard, matching Export Profile. The pages live for the wizard's
 * lifetime, so Back and Continue never lose what was typed or ticked, and a
 * failed export leaves everything in place for another try.
 */
class ExportKeyPackageDialog : public GeneralWizard {
  Q_OBJECT
  /// The generated folder name. Settable so the manual's screenshots show the
  /// same name every time.
  Q_PROPERTY(QString packageName READ PackageName WRITE SetPackageName)

 public:
  /**
   * @brief How the content options start.
   */
  struct Preset {
    bool include_private = false;
    bool only_with_private = false;
  };

  /**
   * @brief Construct the wizard.
   *
   * @param channel the key database channel the keys come from
   * @param keys the keys to offer
   * @param preset how the content options start
   * @param parent parent widget
   */
  ExportKeyPackageDialog(int channel, GpgAbstractKeyPtrList keys, Preset preset,
                         QWidget* parent);

  /**
   * @brief Refuse to close while the files are being written.
   *
   * @param result
   */
  void done(int result) override;

  /// @brief The new folder's name, and its files'.
  [[nodiscard]] auto PackageName() const -> QString;

  /// @brief Use another name for the new folder and its files.
  void SetPackageName(const QString& name);

 protected:
  /// @brief Recolour the left-out keys when the palette changes.
  void changeEvent(QEvent* event) override;

  /// @brief After the purpose, the PIN when it needs one, else saving.
  [[nodiscard]] auto nextId() const -> int override;

 private slots:
  void slot_choose_location();
  void slot_state_changed();
  void slot_page_changed(int id);

 private:
  int current_gpg_context_channel_;
  GpgAbstractKeyPtrList keys_;
  QList<KeyPackageKeyEntry> entries_;
  int with_private_ = 0;

  std::array<GeneralWizardPage*, kKeyPackageExportPageCount> pages_{};

  // Keys
  QLabel* contents_summary_{};
  QCheckBox* only_private_box_{};
  QCheckBox* include_private_box_{};
  QLabel* private_note_label_{};  ///< private keys keep their passphrase
  QLabel* limits_label_{};
  QStandardItemModel* keys_model_{};
  QTableView* keys_table_{};

  // Purpose
  QButtonGroup* use_group_{};
  QRadioButton* move_radio_{};
  QRadioButton* scripts_radio_{};
  /// What each purpose means, said again for a package of public keys only.
  QLabel* move_detail_{};
  QLabel* scripts_detail_{};
  QLabel* scripts_unavailable_label_{};
  /// Public keys only: protect them anyway, as the purpose would.
  QCheckBox* protect_public_box_{};

  // PIN
  SecretEntryPanel* entry_{};
  QCheckBox* legacy_box_{};

  /// Under the scripts choice: gfpipe, and the passphrases.
  QWidget* scripts_options_{};
  QLabel* gfpipe_about_{};  ///< gfpipe goes with git and scripts
  QCheckBox* remove_passphrase_box_{};
  QLabel* remove_passphrase_warning_{};

  // Save
  QLineEdit* location_edit_{};
  QPushButton* location_button_{};
  QLabel* problem_label_{};
  MetaListPanel* review_{};
  QLabel* mechanism_label_{};

  QString name_;
  QString location_;
  bool location_writable_ = false;
  /// The gfpipe this installation carries; empty when it has none.
  QString bundled_gfpipe_;

  bool exporting_ = false;
  bool exported_ = false;
  /// The new folder or the key file could not be made owner-only (a file
  /// system without permissions): anyone who can read the folder can open it.
  bool readable_by_others_ = false;
  /// Keys the export could not read, and so left out of the package.
  int left_out_ = 0;

  /// @brief Step 1: the keys, a one-line count, and the two content options.
  void build_keys_page(Preset preset);

  /// @brief Step 2: moving the keys to another device, or using them with
  /// git, scripts or CI, with what that needs under it.
  void build_purpose_page();

  /// @brief Step 3, for moving the keys: the PIN, and the older format.
  void build_pin_page();

  /// @brief The last step: where the new folder goes, and everything it will
  /// hold.
  void build_save_page();

  /// @brief Refill the key table for the current choice.
  void refresh_key_table(const KeyPackageExportChoice& choice);

  /// @brief A page for a step, titled and registered under the step's id.
  auto add_page(KeyPackageExportStep step) -> GeneralWizardPage*;

  /// @brief What has been chosen so far, for the pure rules.
  [[nodiscard]] auto choice() const -> KeyPackageExportChoice;

  /// @brief Where every file goes for the current choice.
  [[nodiscard]] auto export_files() const -> KeyPackageExportFiles;

  /// @brief Set the folder the new folder is made in.
  void set_location(const QString& location);

  /// @brief Pick a new name while a folder of that name is already there.
  void make_name_unique();

  /// @brief Make the folder and write every file into it; the wizard closes
  /// only once they exist.
  void start_export();

  /// @brief Show how the export went, and close on success. A failure removes
  /// the folder made for it.
  void finish_export(bool success, const QString& error,
                     const GFBuffer& plain_key,
                     const KeyPackageExportFiles& files);

  /// @brief Keep the buttons from starting a second export.
  void set_busy(bool busy);
};

}  // namespace GpgFrontend::UI
