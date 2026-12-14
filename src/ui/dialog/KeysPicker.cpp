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

#include "KeysPicker.h"

#include <variant>

#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/KeyCategoryRepository.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgSubKey.h"
#include "shell/present/KeyStatus.h"
#include "shell/rules/KeyCategoryRules.h"
#include "shell/rules/RecipientRules.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/UIStyle.h"
#include "ui/widgets/KeyTreeView.h"

namespace GpgFrontend::UI {

namespace {

auto CollectFingerprints(const GpgAbstractKeyPtrList& keys) -> QSet<QString> {
  QSet<QString> ret;
  for (const auto& k : keys) {
    if (k == nullptr) continue;
    ret.insert(k->Fingerprint());
  }
  return ret;
}

auto IsKeyOrSubkey(const GpgAbstractKey* k) -> bool {
  return k->KeyType() == GpgAbstractKeyType::kGPG_KEY ||
         k->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY;
}

/// The category showing every key the picker offers, as the Key ToolBox's
/// first tab.
constexpr auto kDefaultCategory = "default";

/// The fingerprint of the key a picked entry belongs to, and whether the
/// entry is that key itself rather than one of its subkeys.
struct PickOwner {
  QString fpr;
  bool whole_key = false;
  /// The chosen subkey's fingerprint, when it is not the key itself.
  QString part;
};

auto OwnerOfPick(const GpgAbstractKeyPtr& k) -> PickOwner {
  if (k == nullptr) return {};

  if (const auto s_key = qSharedPointerDynamicCast<GpgSubKey>(k);
      s_key != nullptr) {
    const auto owner = s_key->Convert2GpgKey();
    if (owner == nullptr) return {};
    const bool whole = s_key->Fingerprint() == owner->Fingerprint();
    return {owner->Fingerprint(), whole,
            whole ? QString() : s_key->Fingerprint()};
  }

  if (k->KeyType() != GpgAbstractKeyType::kGPG_KEY) return {};

  // A picked row comes back as its key with the chosen part marked; the
  // primary marked, or nothing, is the key itself.
  const auto key = qSharedPointerDynamicCast<GpgKey>(k);
  if (key == nullptr) return {k->Fingerprint(), true};
  for (const auto& s_key : key->SubKeys()) {
    if (!s_key.IsMarked()) continue;
    const bool whole = s_key.Fingerprint() == key->Fingerprint();
    return {key->Fingerprint(), whole, whole ? QString() : s_key.Fingerprint()};
  }
  return {key->Fingerprint(), true, {}};
}

}  // namespace

auto PreferPickedSubkeys(const GpgAbstractKeyPtrList& picked)
    -> GpgAbstractKeyPtrList {
  // In the order picked: a key by its fingerprint, anything else (a group)
  // as it is.
  QList<std::variant<QString, GpgAbstractKeyPtr>> order;
  QHash<QString, GpgAbstractKeyPtrList> pinned;
  QHash<QString, GpgAbstractKeyPtr> whole;
  for (const auto& k : picked) {
    if (k == nullptr) continue;
    const auto owner = OwnerOfPick(k);
    if (owner.fpr.isEmpty()) {
      order.push_back(k);
      continue;
    }
    if (!pinned.contains(owner.fpr) && !whole.contains(owner.fpr)) {
      order.push_back(owner.fpr);
    }
    if (owner.whole_key) {
      if (!whole.contains(owner.fpr)) whole.insert(owner.fpr, k);
    } else {
      pinned[owner.fpr].push_back(k);
    }
  }

  GpgAbstractKeyPtrList ret;
  for (const auto& slot : order) {
    if (const auto* k = std::get_if<GpgAbstractKeyPtr>(&slot)) {
      ret.push_back(*k);
      continue;
    }
    const auto& fpr = std::get<QString>(slot);
    if (pinned.contains(fpr)) {
      ret.append(pinned.value(fpr));
    } else {
      ret.push_back(whole.value(fpr));
    }
  }
  return ret;
}

auto PickedKeyOwner(const GpgAbstractKeyPtr& picked) -> QString {
  return OwnerOfPick(picked).fpr;
}

auto PickedKeySpec(const GpgAbstractKeyPtr& picked) -> QString {
  const auto owner = OwnerOfPick(picked);
  if (owner.fpr.isEmpty()) return {};
  return owner.whole_key ? owner.fpr : owner.part + QLatin1Char('!');
}

auto SigningPickerOffers(const GpgAbstractKey* k) -> bool {
  if (k == nullptr) return false;
  // The rule the phone and the "which subkey?" question use: a subkey that
  // is revoked, expired, or has no secret here would only fail at signing.
  if (k->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY) {
    const auto* s_key = dynamic_cast<const GpgSubKey*>(k);
    return s_key != nullptr && IsUsableSigningSubkey(*s_key);
  }
  return k->IsHasSignCap();
}

auto EncryptionPickerOffers(const GpgAbstractKey* k) -> bool {
  if (k == nullptr) return false;
  if (k->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY) {
    const auto* s_key = dynamic_cast<const GpgSubKey*>(k);
    return s_key != nullptr && IsUsableEncryptionSubkey(*s_key);
  }
  return k->IsHasEncrCap() && !k->IsRevoked();
}

auto MergePickedRecipients(const GpgAbstractKeyPtrList& confirmed,
                           const GpgAbstractKeyPtrList& asked,
                           const GpgAbstractKeyPtrList& picked)
    -> PickedRecipients {
  QSet<QString> asked_fprs;
  for (const auto& k : asked) {
    if (k != nullptr && k->KeyType() == GpgAbstractKeyType::kGPG_KEY) {
      asked_fprs.insert(k->Fingerprint());
    }
  }

  // The picker's answer by key: the subkeys pinned, or the key itself.
  QHash<QString, GpgAbstractKeyPtrList> pinned;
  QHash<QString, GpgAbstractKeyPtr> whole;
  QStringList picked_order;
  for (const auto& k : picked) {
    const auto owner = OwnerOfPick(k);
    if (owner.fpr.isEmpty()) continue;
    if (!picked_order.contains(owner.fpr)) picked_order << owner.fpr;
    if (owner.whole_key) {
      whole.insert(owner.fpr, k);
    } else {
      pinned[owner.fpr].push_back(k);
    }
  }

  PickedRecipients ret;
  QSet<QString> placed;
  for (const auto& k : confirmed) {
    if (k == nullptr) continue;
    if (k->KeyType() != GpgAbstractKeyType::kGPG_KEY ||
        !asked_fprs.contains(k->Fingerprint())) {
      // Not shown in the picker (a group, a key with one usable subkey, a
      // subkey already pinned): kept as confirmed.
      ret.keys.push_back(k);
      continue;
    }

    const auto fpr = k->Fingerprint();
    if (placed.contains(fpr)) continue;
    placed.insert(fpr);

    // A pinned subkey wins over the key also being ticked: that would
    // encrypt to the key twice.
    if (pinned.contains(fpr)) {
      ret.keys.append(pinned.value(fpr));
    } else if (whole.contains(fpr)) {
      // The key as confirmed, unpinned: its engine picks the subkey.
      ret.keys.push_back(k);
    } else {
      ret.changed = true;
    }
  }

  // The picker only shows the asked keys; anything else is a new recipient.
  for (const auto& fpr : picked_order) {
    if (placed.contains(fpr)) continue;
    placed.insert(fpr);
    ret.changed = true;
    if (pinned.contains(fpr)) {
      ret.keys.append(pinned.value(fpr));
    } else {
      ret.keys.push_back(whole.value(fpr));
    }
  }
  return ret;
}

auto KeysPickerBuiltinCategories(bool signing) -> QList<KeyCategoryEntry> {
  QList<KeyCategoryEntry> entries{
      {kDefaultCategory,
       QCoreApplication::translate("GpgFrontend::UI::KeysPicker", "Default")}};

  // Every signer has a private key: "Only Public Key" would always be empty
  // and "Has Private Key" the same as the default.
  if (signing) return entries;

  entries << KeyCategoryEntry{"only_public_key",
                              QCoreApplication::translate(
                                  "GpgFrontend::UI::KeysPicker",
                                  "Only Public Key")}
          << KeyCategoryEntry{
                 "has_private_key",
                 QCoreApplication::translate("GpgFrontend::UI::KeysPicker",
                                             "Has Private Key")};
  return entries;
}

auto KeysPickerCategoryAccepts(const QString& id, const GpgAbstractKey* key,
                               const QSet<QString>& members) -> bool {
  if (key == nullptr) return false;
  // The picker's own filter has already left out what cannot be used.
  if (id.isEmpty() || id == QLatin1String(kDefaultCategory)) return true;
  if (IsCustomCategoryId(id)) return members.contains(key->ID());
  return MatchesBuiltinKeyCategory(id, key).value_or(false);
}

KeysPicker::KeysPicker(const QString& name, int channel,
                       const GpgAbstractKeyPtrList& restrict_keys,
                       const Texts& texts, const Filter& row_filter,
                       const Filter& key_filter,
                       const QList<KeyCategoryEntry>& categories,
                       QWidget* parent)
    : GeneralDialog(name, parent),
      channel_(channel),
      base_filter_([row_filter, key_filter,
                    allowed = CollectFingerprints(restrict_keys)](
                       const GpgAbstractKey* k) -> bool {
        if (k == nullptr || !k->IsGood()) return false;
        // Subkey rows are only reached when their primary key already
        // passed this filter, so restricting at the primary level is
        // enough.
        if (k->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY) {
          return row_filter(k);
        }
        if (!key_filter(k)) return false;
        return allowed.isEmpty() || allowed.contains(k->Fingerprint());
      }),
      tree_view_(new KeyTreeView(
          channel,
          [row_filter](GpgAbstractKey* k) -> bool {
            return k != nullptr && IsKeyOrSubkey(k) && row_filter(k);
          },
          base_filter_)),
      rail_(new KeyCategoryRail(channel, this)) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return channel_; },
      [this](int channel) {
        channel_ = channel;
        rail_->SetChannel(channel);
      });

  // The categories as the Key ToolBox shows and orders them, always shown so
  // every picker looks the same, even one with the default category alone.
  connect(rail_, &KeyCategoryRail::SignalCategoryChanged, this,
          &KeysPicker::slot_category_changed);
  rail_->SetBuiltinCategories(categories, SettingItems::kToolboxTabOrder.key);

  // A category no key is in says so, rather than showing a blank list.
  tree_view_->SetEmptyStateEnabled(true);

  setWindowTitle(texts.window_title);
  setModal(true);
  setMinimumSize(560, 420);
  resize(700, 500);

  auto* title_label = new QLabel(texts.heading);
  auto title_font = title_label->font();
  title_font.setBold(true);
  title_label->setFont(title_font);

  auto* desc_label = new QLabel(texts.description);
  desc_label->setWordWrap(true);

  // Muted, not the disabled text colour, which all but disappears in a dark
  // palette.
  SetLabelTextColor(desc_label, MutedTextColor(palette()));

  auto* button_box = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

  confirm_btn_ = button_box->button(QDialogButtonBox::Ok);
  confirm_btn_->setText(texts.confirm);
  confirm_btn_->setEnabled(false);

  button_box->button(QDialogButtonBox::Cancel)->setText(texts.cancel);

  connect(button_box, &QDialogButtonBox::accepted, this, [this, texts]() {
    if (tree_view_ == nullptr || tree_view_->GetAllCheckedKeys().isEmpty()) {
      QMessageBox::information(this, texts.none_selected_title,
                               texts.none_selected);
      return;
    }
    accept();
  });

  connect(button_box, &QDialogButtonBox::rejected, this, &QDialog::reject);

  connect(tree_view_, &KeyTreeView::SignalKeysChecked, this,
          &KeysPicker::update_confirm_button_state);
  connect(tree_view_, &KeyTreeView::SignalKeysChecked, this,
          &KeysPicker::update_category_marks);

  auto* keys_layout = new QHBoxLayout();
  keys_layout->setContentsMargins(0, 0, 0, 0);
  keys_layout->setSpacing(4);
  keys_layout->addWidget(rail_);
  keys_layout->addWidget(tree_view_, 1);

  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(10, 10, 10, 10);
  layout->setSpacing(8);

  layout->addWidget(title_label);
  layout->addWidget(desc_label);
  layout->addLayout(keys_layout, 1);
  layout->addWidget(button_box);

  setAttribute(Qt::WA_DeleteOnClose, false);

  update_confirm_button_state();
  update_category_marks();
}

auto KeysPicker::GetKeys() const -> GpgAbstractKeyPtrList {
  if (tree_view_ == nullptr) return {};

  const auto keys = tree_view_->GetAllCheckedKeys();
  GpgAbstractKeyPtrList ret;
  auto& getter = AbstractKeyRepository::GetInstance(channel_);

  for (const auto& k : keys) {
    if (k == nullptr || !IsKeyOrSubkey(k.get())) continue;
    // A chosen subkey is looked up with `!`, which marks it in the key that
    // comes back; the key itself is looked up plainly. Marked, its primary
    // is what gpgme 2 signs with, exactly, and on most keys that one only
    // certifies.
    auto key = getter.GetKey(PickedKeySpec(k));
    if (key != nullptr) ret.push_back(key);
  }

  return ret;
}

void KeysPicker::SetCheckedKeys(const GpgAbstractKeyPtrList& keys) {
  if (tree_view_ == nullptr || tree_view_->model() == nullptr) return;

  // By key: the key itself, or the subkeys chosen in it.
  QSet<QString> whole;
  QHash<QString, QSet<QString>> parts;
  for (const auto& k : keys) {
    const auto owner = OwnerOfPick(k);
    if (owner.fpr.isEmpty()) continue;
    if (owner.whole_key) {
      whole.insert(owner.fpr);
    } else {
      parts[owner.fpr].insert(owner.part);
    }
  }
  if (whole.isEmpty() && parts.isEmpty()) return;

  // The primary key rows are the top level of the tree, their subkeys the
  // rows under them.
  auto* model = tree_view_->model();
  for (int row = 0; row < model->rowCount(); ++row) {
    const auto index = model->index(row, 0);
    const auto key = tree_view_->GetKeyByIndex(index);
    if (key == nullptr || key->KeyType() != GpgAbstractKeyType::kGPG_KEY) {
      continue;
    }
    const auto fpr = key->Fingerprint();
    if (whole.contains(fpr)) {
      model->setData(index, Qt::Checked, Qt::CheckStateRole);
    }
    if (!parts.contains(fpr)) continue;
    for (int child = 0; child < model->rowCount(index); ++child) {
      const auto sub_index = model->index(child, 0, index);
      const auto sub = tree_view_->GetKeyByIndex(sub_index);
      if (sub != nullptr && parts.value(fpr).contains(sub->Fingerprint())) {
        model->setData(sub_index, Qt::Checked, Qt::CheckStateRole);
      }
    }
  }
}

void KeysPicker::update_confirm_button_state() {
  if (confirm_btn_ == nullptr || tree_view_ == nullptr) return;
  confirm_btn_->setEnabled(!tree_view_->GetAllCheckedKeys().isEmpty());
}

auto KeysPicker::category_members(const QString& id) const -> QSet<QString> {
  if (!IsCustomCategoryId(id)) return {};
  const auto ids = KeyCategoryRepository::GetInstance(channel_).KeyIdsOf(id);
  return {ids.begin(), ids.end()};
}

void KeysPicker::slot_category_changed(const QString& id) {
  // Only the rows change: what is checked lives in the model, so keys checked
  // in another category stay checked.
  tree_view_->SetKeyFilter(
      [base = base_filter_, id,
       members = category_members(id)](const GpgAbstractKey* k) -> bool {
        if (!base(k)) return false;
        // A subkey row is reached only through its primary key, which the
        // category already decided on.
        if (k->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY) return true;
        return KeysPickerCategoryAccepts(id, k, members);
      });
  tree_view_->expandAll();
}

void KeysPicker::update_category_marks() {
  if (rail_ == nullptr || tree_view_ == nullptr) return;

  // A checked subkey counts for the key it belongs to.
  GpgAbstractKeyPtrList primaries;
  for (const auto& k : tree_view_->GetAllCheckedKeys()) {
    if (k == nullptr) continue;
    if (k->KeyType() != GpgAbstractKeyType::kGPG_SUBKEY) {
      primaries.push_back(k);
      continue;
    }
    if (const auto* s = dynamic_cast<const GpgSubKey*>(k.get()); s != nullptr) {
      if (auto primary = s->Convert2GpgKey(); primary != nullptr) {
        primaries.push_back(primary);
      }
    }
  }

  QSet<QString> marked;
  if (!primaries.isEmpty()) {
    for (const auto& id : rail_->Ids()) {
      const auto members = category_members(id);
      for (const auto& k : primaries) {
        if (KeysPickerCategoryAccepts(id, k.get(), members)) {
          marked.insert(id);
          break;
        }
      }
    }
  }
  rail_->SetMarked(marked);
}

void KeysPicker::showEvent(QShowEvent* event) {
  GeneralDialog::showEvent(event);
  if (!isRectRestored()) movePosition2CenterOfParent();
}

EncryptionKeysPicker::EncryptionKeysPicker(
    int channel, const GpgAbstractKeyPtrList& restrict_keys, QWidget* parent)
    : KeysPicker(
          "EncryptionKeysPicker", channel, restrict_keys,
          {tr("Select Encryption Key(s)"),
           tr("Choose Encryption Key(s) or Subkey(s)"),
           tr("Select the recipient key(s) or specific encryption subkey(s) to "
              "use for this operation. Expand a key to choose a particular "
              "subkey."),
           tr("Confirm"), tr("Cancel"), tr("No Key Selected"),
           tr("Please select at least one encryption key or subkey.")},
          &EncryptionPickerOffers,
          [](const GpgAbstractKey* k) { return k->IsHasEncrCap(); },
          KeysPickerBuiltinCategories(false), parent) {}

SigningKeysPicker::SigningKeysPicker(int channel, QWidget* parent)
    : SigningKeysPicker(channel, {}, parent) {}

SigningKeysPicker::SigningKeysPicker(int channel,
                                     const GpgAbstractKeyPtrList& restrict_keys,
                                     QWidget* parent)
    : KeysPicker(
          "SigningKeysPicker", channel, restrict_keys,
          {tr("Select Signing Key(s)"),
           tr("Choose Signing Key(s) or Subkey(s)"),
           tr("Select the private key(s) or specific signing subkey(s) to use "
              "for this operation. Expand a key to choose a particular "
              "subkey."),
           tr("Confirm"), tr("Cancel"), tr("No Key Selected"),
           tr("Please select at least one signing key or subkey.")},
          &SigningPickerOffers,
          [](const GpgAbstractKey* k) {
            return k->IsPrivateKey() && k->IsHasSignCap();
          },
          KeysPickerBuiltinCategories(true), parent) {}

}  // namespace GpgFrontend::UI
