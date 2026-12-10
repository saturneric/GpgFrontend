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

#include "core/typedef/GpgTypedef.h"
#include "ui/dialog/GeneralDialog.h"
#include "ui/widgets/KeyCategoryRail.h"

namespace GpgFrontend::UI {

class KeyTreeView;

/**
 * @brief The built-in categories a key picker offers, as the Key ToolBox names
 * them. Those that could never differ from all keys for the picker are left
 * out: a signer is always a key of one's own, and no picker lists key groups.
 *
 * @param signing true for the signing picker
 */
auto GF_UI_EXPORT KeysPickerBuiltinCategories(bool signing)
    -> QList<KeyCategoryEntry>;

/**
 * @brief Whether a key belongs in a picker's category.
 *
 * @param id the category: "default" (every key the picker offers), a built-in
 * one, or a user-defined one ("cat:...")
 * @param key the primary key
 * @param members the key IDs filed under @p id, for a user-defined one
 */
auto GF_UI_EXPORT KeysPickerCategoryAccepts(const QString& id,
                                            const GpgAbstractKey* key,
                                            const QSet<QString>& members)
    -> bool;

/**
 * @brief What the encryption picker's answer makes of the recipients already
 * confirmed.
 */
struct GF_UI_EXPORT PickedRecipients {
  /// The recipients to encrypt to, in the confirmed order.
  GpgAbstractKeyPtrList keys;
  /// A recipient was left out or added in the picker: ask again.
  bool changed = false;
};

/**
 * @brief Put the picker's answer back into the full recipient list.
 *
 * Only the keys in @p asked were shown in the picker; every other recipient,
 * key groups included, stays as confirmed. A key of @p asked becomes the
 * subkeys picked for it, or stays itself (the engine chooses its subkey) when
 * only the key was picked. A key with nothing picked is left out.
 *
 * @param confirmed the recipients the person confirmed
 * @param asked the recipients shown in the picker
 * @param picked the picker's answer (KeysPicker::GetKeys())
 */
auto GF_UI_EXPORT MergePickedRecipients(const GpgAbstractKeyPtrList& confirmed,
                                        const GpgAbstractKeyPtrList& asked,
                                        const GpgAbstractKeyPtrList& picked)
    -> PickedRecipients;

/**
 * @brief A picker's answer with one rule applied: a key ticked together with
 * one of its own subkeys means that subkey, and only it is used.
 *
 * The same rule MergePickedRecipients() follows for Encrypt. One entry per
 * key, in the order picked; a key with several subkeys ticked keeps them all.
 */
auto GF_UI_EXPORT PreferPickedSubkeys(const GpgAbstractKeyPtrList& picked)
    -> GpgAbstractKeyPtrList;

/// The primary fingerprint of the key a picked entry belongs to; empty for an
/// entry that is not a key (a group).
auto GF_UI_EXPORT PickedKeyOwner(const GpgAbstractKeyPtr& picked) -> QString;

/**
 * @brief What to hand an operation for a picked entry: the key's own
 * fingerprint, or the chosen subkey's followed by `!`, which pins it. Empty
 * for an entry that is not a key (a group).
 */
auto GF_UI_EXPORT PickedKeySpec(const GpgAbstractKeyPtr& picked) -> QString;

/**
 * @brief Whether the signing picker offers this row: a key that can sign, or
 * a subkey that UsableSigningSubkeys() would count -- live, able to sign,
 * and with its secret here. A subkey that cannot sign now is not pinned.
 */
auto GF_UI_EXPORT SigningPickerOffers(const GpgAbstractKey* k) -> bool;

/// SigningPickerOffers() for encryption: a key that can encrypt and is not
/// revoked, or a subkey UsableEncryptionSubkeys() would count.
auto GF_UI_EXPORT EncryptionPickerOffers(const GpgAbstractKey* k) -> bool;

/**
 * @brief Dialog to pick key(s) or a particular subkey for one purpose.
 *
 * Expanding a key lets the user pin a specific subkey; the chosen subkey is
 * carried to the engine through the `<fpr>!` armor-block marker. What may be
 * picked, and every word shown, comes from the subclass, so its translations
 * stay its own. The key categories are offered beside the keys, as in the Key
 * ToolBox; what is checked stays checked across them.
 */
class KeysPicker : public GeneralDialog {
  Q_OBJECT

 public:
  /// The words a picker shows, already translated.
  struct Texts {
    QString window_title;
    QString heading;
    QString description;
    QString confirm;
    QString cancel;
    QString none_selected_title;
    QString none_selected;
  };

  using Filter = std::function<bool(const GpgAbstractKey*)>;

  /**
   * @param restrict_keys when non-empty, only these keys (and their subkeys)
   * are shown: used when the user has already checked specific keys in the key
   * toolbox before triggering the operation.
   * @param row_filter whether a key or subkey row may be offered at all
   * @param key_filter whether a primary key qualifies; subkeys pass on
   * @p row_filter alone
   * @param categories the built-in categories offered
   */
  KeysPicker(const QString& name, int channel,
             const GpgAbstractKeyPtrList& restrict_keys, const Texts& texts,
             const Filter& row_filter, const Filter& key_filter,
             const QList<KeyCategoryEntry>& categories, QWidget* parent);

  /// The checked keys and subkeys, each pinned with its `!` marker.
  [[nodiscard]] auto GetKeys() const -> GpgAbstractKeyPtrList;

  /// Check the rows of these keys, as already chosen: a key with a subkey
  /// pinned (as GetKeys() gives it) checks that subkey's row.
  void SetCheckedKeys(const GpgAbstractKeyPtrList& keys);

 private slots:
  void update_confirm_button_state();

  /// Show the keys of the category chosen in the rail.
  void slot_category_changed(const QString& id);

  /// Mark the categories holding checked keys.
  void update_category_marks();

 protected:
  void showEvent(QShowEvent* event) override;

 private:
  int channel_;
  /// Which keys may be offered at all, whatever the category.
  Filter base_filter_;
  KeyTreeView* tree_view_;
  KeyCategoryRail* rail_ = nullptr;
  QPushButton* confirm_btn_ = nullptr;

  /// The key IDs filed under a user-defined category, empty for a built-in.
  [[nodiscard]] auto category_members(const QString& id) const -> QSet<QString>;
};

/// Recipient key(s) or encryption subkey(s). Revoked, expired and disabled
/// subkeys are not offered.
class EncryptionKeysPicker : public KeysPicker {
  Q_OBJECT

 public:
  EncryptionKeysPicker(int channel, const GpgAbstractKeyPtrList& restrict_keys,
                       QWidget* parent = nullptr);
};

/// Private key(s) or signing subkey(s).
class SigningKeysPicker : public KeysPicker {
  Q_OBJECT

 public:
  explicit SigningKeysPicker(int channel, QWidget* parent = nullptr);

  SigningKeysPicker(int channel, const GpgAbstractKeyPtrList& restrict_keys,
                    QWidget* parent = nullptr);
};

}  // namespace GpgFrontend::UI
