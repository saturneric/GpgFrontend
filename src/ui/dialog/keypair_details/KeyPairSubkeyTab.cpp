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

#include "KeyPairSubkeyTab.h"

#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgSmartCardManager.h"
#endif
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/SmartCardEngine.h"
#include "core/function/openpgp/support/KeyGenerationOpSupport.h"
#include "core/function/openpgp/support/KeyImportExportOpSupport.h"
#include "core/function/openpgp/support/KeyManagementOpSupport.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "shell/present/KeyPresentation.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/ADSKsPicker.h"
#include "ui/dialog/RevocationOptionsDialog.h"
#include "ui/dialog/key_generate/SubkeyGenerateDialog.h"
#include "ui/dialog/keypair_details/KeySetExpireDateDialog.h"
#include "ui/function/DateTimeText.h"
#include "ui/function/ExportKey.h"
#include "ui/function/GpgErrorMessageBox.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/UIStyle.h"
#if GF_ENGINE_GNUPG
#include "ui/function/MoveKeyToCard.h"
#endif
#include "ui/widgets/CopyableLabel.h"

namespace {

/// Room the list keeps even for a key with fewer keys, so it never shrinks
/// to a sliver under the header.
constexpr int kMinVisibleSubkeyRows = 4;

/// Past this many keys the list scrolls instead of growing the dialog.
constexpr int kMaxVisibleSubkeyRows = 5;

/// How visible the details of one key stay while several are selected.
constexpr qreal kFadedDetailOpacity = 0.4;

/// A v6 fingerprint takes two lines; every key reserves both, so switching
/// between keys never changes the height of the detail box.
constexpr int kFingerprintLines = 2;

}  // namespace

namespace GpgFrontend::UI {

namespace {

/// A key as the keyring holds it now, and where the subkeys asked for are.
struct CurrentSubkeys {
  GpgKeyPtr key;
  QList<int> positions;
};

/**
 * @brief Look up @p fingerprints in the key @p key_fpr as it is now, on the
 * GPG runner just before the change.
 *
 * Not from the cache, and not from the tab's own copy of the key: that may
 * be older than the keyring (the refresh after the last delete can still be
 * on its way), and a position taken from it names another subkey once one
 * before it has gone. The engines delete and revoke by position.
 *
 * @return nullopt when the key or one of the subkeys is no longer there
 */
auto LookUpCurrentSubkeys(int channel, const QString& key_fpr,
                          const QStringList& fingerprints)
    -> std::optional<CurrentSubkeys> {
  auto key = GpgKeyRepository::GetInstance(channel).GetKeyPtr(key_fpr, false);
  if (key == nullptr) return std::nullopt;
  auto positions = Shell::SubkeyPositions(*key, fingerprints);
  if (!positions) return std::nullopt;
  return CurrentSubkeys{std::move(key), *std::move(positions)};
}

}  // namespace

KeyPairSubkeyTab::KeyPairSubkeyTab(int channel, GpgKeyPtr key, QWidget* parent)
    : QWidget(parent),
      current_gpg_context_channel_(channel),
      key_(std::move(key)) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return current_gpg_context_channel_; },
      [this](int channel) { current_gpg_context_channel_ = channel; });

  assert(key_ != nullptr);

  auto engine =
      OpenPGPContext::GetInstance(current_gpg_context_channel_).Engine();
  engine_ = engine;

  add_subkey_supported_ = IsOpSupported<GenerateSubKeyTag>(channel);
  add_adsk_supported_ = IsOpSupported<AddADSKOpTag>(channel);
  set_expire_supported_ = IsOpSupported<SetExpireOpTag>(channel);
  export_subkey_supported_ = IsOpSupported<ExportSubkeyOpTag>(channel);
  delete_subkey_supported_ = IsOpSupported<DeleteSubKeyOpTag>(channel);
  revoke_subkey_supported_ = IsOpSupported<RevokeSubKeyOpTag>(channel);
  modify_subkey_passphrase_supported_ =
      IsOpSupported<ModifySubkeyPassphraseOpTag>(channel);
  // KEYTOCARD only moves keys held by gpg-agent, so this is a GnuPG-only op and
  // additionally needs a scdaemon new enough to talk to the card. While cards
  // are the rPGP engine's, our agents see none.
#if GF_ENGINE_GNUPG
  move_to_card_supported_ =
      engine_ == OpenPGPEngine::kGNUPG &&
      SmartCardEngine() == OpenPGPEngine::kGNUPG &&
      GpgSmartCardManager::GetInstance(channel).IsSCDVersionSupported();
#endif

  create_subkey_list();
  create_subkey_opera_menu();

  list_box_ = new QGroupBox(tr("List of the primary key and subkey(s)"));
  detail_box_ = new QGroupBox(tr("Detail of Selected Primary Key/Subkey"));

  auto* uid_buttons_layout = new QHBoxLayout();

  // An own key with its primary secret, as the phone decides it.
  const bool own =
      Shell::CheckOwnKeyChange(key_.get()) == Shell::OwnKeyChange::kAllowed;

  const bool can_add_subkey = own && add_subkey_supported_;

  const bool can_add_adsk = own && add_adsk_supported_;

  // Everything that adds a key sits behind one button, as in the profile
  // manager: side by side they read as unrelated things.
  auto* add_menu = new QMenu(this);
  add_subkey_act_ = add_menu->addAction(tr("New Subkey..."));
  // Named for the manual's screenshots, which open it.
  add_subkey_act_->setObjectName(u"newSubkeyAction"_s);
  add_subkey_act_->setEnabled(can_add_subkey);
  auto* add_adsk_act = add_menu->addAction(tr("Add ADSK(s)..."));
  add_adsk_act->setEnabled(can_add_adsk);

  auto* add_button = new QPushButton(tr("Add"));
  // Named for the manual's screenshots, which point at it.
  add_button->setObjectName(u"newSubkeyButton"_s);
  add_button->setMenu(add_menu);
  // Always there, so the row keeps its shape; disabled for a key nothing can
  // be added to (public, or its primary secret held elsewhere).
  add_button->setEnabled(can_add_subkey || can_add_adsk);

  // What acts on the selected keys: the menu a right-click opens, behind an
  // overflow glyph only as wide as one.
  subkey_actions_button_ = new QPushButton(u"\u22EF"_s);
  subkey_actions_button_->setObjectName(u"subkeyActionsButton"_s);
  subkey_actions_button_->setToolTip(tr("Actions for the selected keys"));
  subkey_actions_button_->setFixedWidth(
      subkey_actions_button_->sizeHint().height() * 3 / 2);
  subkey_actions_button_->setEnabled(false);
  if (subkey_opera_menu_->isEmpty()) subkey_actions_button_->hide();

  // The one action wanted most often, a button of its own beside Add; the
  // menu holds the rest.
  export_subkey_button_ = new QPushButton(tr("Export..."));
  // Named for the manual's screenshots, which point at it.
  export_subkey_button_->setObjectName(u"exportSubkeyButton"_s);
  export_subkey_button_->setEnabled(false);

  uid_buttons_layout->addWidget(add_button);
  uid_buttons_layout->addWidget(export_subkey_button_);
  uid_buttons_layout->addWidget(subkey_actions_button_);
  uid_buttons_layout->addStretch();

  auto* base_layout = new QVBoxLayout();

  auto* subkey_list_layout = new QGridLayout();
  subkey_list_layout->addWidget(subkey_list_, 0, 0);
  subkey_list_layout->addLayout(uid_buttons_layout, 1, 0);
  subkey_list_layout->setContentsMargins(0, 10, 0, 0);

  auto* subkey_detail_layout = new QGridLayout();

  key_type_var_label_ = new QLabel();
  key_id_var_label_ = new CopyableLabel();
  key_size_var_label_ = new QLabel();
  expire_var_label_ = new QLabel();
  revoke_var_label_ = new QLabel();
  algorithm_var_label_ = new QLabel();
  algorithm_detail_var_label_ = new QLabel();
  created_var_label_ = new QLabel();
  usage_var_label_ = new QLabel();
  master_key_exist_var_label_ = new QLabel();
  fingerprint_var_label_ = new CopyableLabel();
  card_key_label_ = new QLabel();

  // Values stay on one line (the fingerprint breaks at a fixed place), so a
  // longer value for another key cannot wrap and change the box's height.
  fingerprint_var_label_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
  fingerprint_var_label_->setMinimumHeight(
      kFingerprintLines * fingerprint_var_label_->fontMetrics().lineSpacing());

  auto add_title_label = [](const QString& text) {
    auto* label = new QLabel(text + ": ");
    label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    return label;
  };

  int detail_row = 0;

  subkey_detail_layout->addWidget(add_title_label(tr("Key ID")), detail_row, 0);
  subkey_detail_layout->addWidget(key_id_var_label_, detail_row, 1, 1, 2);
  ++detail_row;

  subkey_detail_layout->addWidget(add_title_label(tr("Key Type")), detail_row,
                                  0);
  subkey_detail_layout->addWidget(key_type_var_label_, detail_row, 1, 1, 2);
  ++detail_row;

  subkey_detail_layout->addWidget(add_title_label(tr("Algorithm")), detail_row,
                                  0);
  subkey_detail_layout->addWidget(algorithm_var_label_, detail_row, 1, 1, 2);
  ++detail_row;

  subkey_detail_layout->addWidget(add_title_label(tr("Algorithm Detail")),
                                  detail_row, 0);
  subkey_detail_layout->addWidget(algorithm_detail_var_label_, detail_row, 1, 1,
                                  2);
  ++detail_row;

  subkey_detail_layout->addWidget(add_title_label(tr("Key Size")), detail_row,
                                  0);
  subkey_detail_layout->addWidget(key_size_var_label_, detail_row, 1, 1, 2);
  ++detail_row;

  subkey_detail_layout->addWidget(add_title_label(tr("Usage")), detail_row, 0);
  subkey_detail_layout->addWidget(usage_var_label_, detail_row, 1, 1, 2);
  ++detail_row;

  if (set_expire_supported_) {
    expire_title_label_ = add_title_label(tr("Expires On (Local Time)"));
    subkey_detail_layout->addWidget(expire_title_label_, detail_row, 0);
    subkey_detail_layout->addWidget(expire_var_label_, detail_row, 1, 1, 2);
    ++detail_row;
  }

  subkey_detail_layout->addWidget(
      add_title_label(tr("Create Date (Local Time)")), detail_row, 0);
  subkey_detail_layout->addWidget(created_var_label_, detail_row, 1, 1, 2);
  ++detail_row;

  subkey_detail_layout->addWidget(add_title_label(tr("Existence")), detail_row,
                                  0);
  subkey_detail_layout->addWidget(master_key_exist_var_label_, detail_row, 1, 1,
                                  2);
  ++detail_row;

  subkey_detail_layout->addWidget(add_title_label(tr("Revoked")), detail_row,
                                  0);
  subkey_detail_layout->addWidget(revoke_var_label_, detail_row, 1, 1, 2);
  ++detail_row;

  subkey_detail_layout->addWidget(add_title_label(tr("Key in Smart Card")),
                                  detail_row, 0);
  subkey_detail_layout->addWidget(card_key_label_, detail_row, 1, 1, 2);
  ++detail_row;

  subkey_detail_layout->addWidget(add_title_label(tr("Fingerprint")),
                                  detail_row, 0);
  subkey_detail_layout->addWidget(fingerprint_var_label_, detail_row, 1, 1, 2);
  ++detail_row;

  // A key the key database finds in other key pairs too: what is done to
  // it here (revoke, delete, expire) does not reach those, and a signature it
  // made cannot say which key pair signed.
  shared_title_label_ = add_title_label(tr("Also Part Of"));
  shared_var_label_ = new QLabel();
  shared_var_label_->setTextFormat(Qt::PlainText);
  shared_var_label_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  shared_var_label_->setToolTip(
      tr("Other key pairs in this key database carry this same key. A "
         "signature made with it cannot say which key pair signed, and "
         "changes made here do not reach the other key pairs."));
  subkey_detail_layout->addWidget(shared_title_label_, detail_row, 0);
  subkey_detail_layout->addWidget(shared_var_label_, detail_row, 1, 1, 2);
  shared_title_label_->hide();
  shared_var_label_->hide();
  ++detail_row;

  // Spare width goes to the values, never to the titles, so the values start
  // at the same place whichever key is selected.
  subkey_detail_layout->setColumnStretch(1, 1);

  connect(export_subkey_button_, &QPushButton::clicked, this,
          &KeyPairSubkeyTab::slot_export_subkey);
  connect(subkey_actions_button_, &QPushButton::clicked, this, [this]() {
    update_subkey_actions();
    subkey_opera_menu_->exec(subkey_actions_button_->mapToGlobal(
        QPoint(0, subkey_actions_button_->height())));
  });

  list_box_->setLayout(subkey_list_layout);
  list_box_->setContentsMargins(0, 12, 0, 0);

  detail_box_->setLayout(subkey_detail_layout);
  // Several keys selected: the table already lists them, so the details of
  // one fade out rather than being repeated in another form. A fade, since
  // disabling alone leaves the coloured values as bright as before.
  detail_fade_ = new QGraphicsOpacityEffect(detail_box_);
  detail_fade_->setOpacity(kFadedDetailOpacity);
  detail_fade_->setEnabled(false);
  detail_box_->setGraphicsEffect(detail_fade_);

  base_layout->addWidget(list_box_);
  base_layout->addWidget(detail_box_);
  base_layout->addStretch();

  connect(add_subkey_act_, &QAction::triggered, this,
          &KeyPairSubkeyTab::slot_add_subkey);
  connect(add_adsk_act, &QAction::triggered, this,
          &KeyPairSubkeyTab::slot_add_adsk);
  connect(subkey_list_, &QTableWidget::itemSelectionChanged, this,
          &KeyPairSubkeyTab::slot_refresh_subkey_detail);

  // key database refresh signal
  connect(UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyDatabaseRefreshDone, this,
          &KeyPairSubkeyTab::slot_refresh_key_info);
  connect(UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyDatabaseRefreshDone, this,
          &KeyPairSubkeyTab::slot_refresh_subkey_list);

  base_layout->setContentsMargins(0, 0, 0, 0);

  setLayout(base_layout);
  setAttribute(Qt::WA_DeleteOnClose, true);

  slot_refresh_subkey_list();

  // set up signal
  connect(this, &KeyPairSubkeyTab::SignalKeyDatabaseRefresh,
          UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyDatabaseRefresh);
}

void KeyPairSubkeyTab::create_subkey_list() {
  subkey_list_ = new QTableWidget(this);
  UsePlainTableRows(subkey_list_);

  // Only what tells the keys apart; the rest is in the detail box below.
  subkey_list_->setColumnCount(4);

  // The Key ID is never cut short; the three short columns share the rest
  // evenly, none left lopsided.
  subkey_list_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  subkey_list_->horizontalHeader()->setSectionResizeMode(
      0, QHeaderView::ResizeToContents);
  // Sized to its rows, not to the scroll area's default, which left most of
  // the list empty and made the whole dialog tall.
  subkey_list_->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
  subkey_list_->verticalHeader()->hide();
  subkey_list_->setShowGrid(false);
  subkey_list_->setSelectionBehavior(QAbstractItemView::SelectRows);
  // Ctrl/Shift-click picks several keys for the batch actions.
  subkey_list_->setSelectionMode(QAbstractItemView::ExtendedSelection);
  subkey_list_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  subkey_list_->setFocusPolicy(Qt::NoFocus);
  subkey_list_->setAlternatingRowColors(true);

  QStringList labels;
  labels << tr("Key ID") << tr("Key Type") << tr("Algorithm") << tr("Usage");

  subkey_list_->setHorizontalHeaderLabels(labels);
}
void KeyPairSubkeyTab::slot_refresh_subkey_list() {
  int row = 0;

  // Kept across the refresh an action ends with, so the keys it acted on
  // stay selected.
  QStringList kept_selection;
  for (const auto& s_key : selected_subkeys()) {
    kept_selection.append(s_key.Fingerprint());
  }

  this->buffered_subkeys_.clear();
  for (auto& s_key : key_->SubKeys()) {
    this->buffered_subkeys_.push_back(std::move(s_key));
  }

  subkey_list_->setRowCount(buffered_subkeys_.size());

  for (const auto& s_key : buffered_subkeys_) {
    auto* tmp0 = new QTableWidgetItem(s_key.ID());
    tmp0->setTextAlignment(Qt::AlignCenter);
    subkey_list_->setItem(row, 0, tmp0);

    // The primary is the key pair's own fingerprint, not whichever key
    // carries the certify flag: a v4 primary may lack it.
    auto type = is_primary(s_key) ? tr("Primary Key") : tr("Subkey");
    if (s_key.IsADSK()) type = tr("ADSK");

    auto* tmp1 = new QTableWidgetItem(type);
    tmp1->setTextAlignment(Qt::AlignCenter);
    subkey_list_->setItem(row, 1, tmp1);

    auto* tmp2 = new QTableWidgetItem(s_key.Algo());
    tmp2->setTextAlignment(Qt::AlignCenter);
    subkey_list_->setItem(row, 2, tmp2);

    auto* tmp3 = new QTableWidgetItem(
        Shell::CapabilityLetters(Shell::KeyCapabilitiesOf(&s_key)));
    tmp3->setTextAlignment(Qt::AlignCenter);
    subkey_list_->setItem(row, 3, tmp3);

    if (row == 0) {
      for (auto i = 0; i < subkey_list_->columnCount(); i++) {
        auto* item = subkey_list_->item(row, i);
        if (item == nullptr) continue;

        auto font = item->font();
        font.setBold(true);
        subkey_list_->item(row, i)->setFont(font);
      }
    }

    if (s_key.IsExpired() || s_key.IsRevoked()) {
      for (auto i = 0; i < subkey_list_->columnCount(); i++) {
        auto* item = subkey_list_->item(row, i);
        if (item == nullptr) continue;

        auto font = item->font();
        font.setStrikeOut(true);
        subkey_list_->item(row, i)->setFont(font);
      }
    }

    if (!s_key.IsPrivateKey()) {
      for (auto i = 0; i < subkey_list_->columnCount(); i++) {
        auto* item = subkey_list_->item(row, i);
        if (item == nullptr) continue;

        auto font = item->font();
        font.setWeight(QFont::ExtraLight);
        font.setItalic(true);
        subkey_list_->item(row, i)->setFont(font);
      }
    }

    row++;
  }

  // AdjustToContents grows the list with every key, from a floor of a few
  // rows; past a few more it scrolls.
  subkey_list_->ensurePolished();
  const auto height_for_rows = [this](int rows) {
    return subkey_list_->horizontalHeader()->sizeHint().height() +
           (rows * subkey_list_->verticalHeader()->defaultSectionSize()) +
           (2 * subkey_list_->frameWidth());
  };
  subkey_list_->setMinimumHeight(height_for_rows(kMinVisibleSubkeyRows));
  subkey_list_->setMaximumHeight(subkey_list_->rowCount() >
                                         kMaxVisibleSubkeyRows
                                     ? height_for_rows(kMaxVisibleSubkeyRows)
                                     : QWIDGETSIZE_MAX);

  if (subkey_list_->rowCount() == 0) return;
  select_subkeys(kept_selection);
  // The same rows selected again signal no change, yet the keys in them
  // may have changed: show them as they are now.
  slot_refresh_subkey_detail();
}

void KeyPairSubkeyTab::select_subkeys(const QStringList& fprs) {
  QItemSelection selection;
  for (int i = 0; i < static_cast<int>(buffered_subkeys_.size()); ++i) {
    if (fprs.contains(buffered_subkeys_[i].Fingerprint())) {
      selection.select(
          subkey_list_->model()->index(i, 0),
          subkey_list_->model()->index(i, subkey_list_->columnCount() - 1));
    }
  }
  if (selection.isEmpty()) {
    subkey_list_->selectRow(0);
    return;
  }
  subkey_list_->selectionModel()->select(selection,
                                         QItemSelectionModel::ClearAndSelect);
}

void KeyPairSubkeyTab::slot_add_subkey() {
  new SubkeyGenerateDialog(current_gpg_context_channel_, key_, this);
}

void KeyPairSubkeyTab::slot_add_adsk() {
  QStringList except_key_ids;
  except_key_ids.append(key_->ID());
  for (const auto& s_key : key_->SubKeys()) {
    except_key_ids.append(s_key.ID());
  }

  new ADSKsPicker(
      current_gpg_context_channel_, key_,
      [=](const GpgAbstractKey* key) {
        return !except_key_ids.contains(key->ID());
      },
      this);
}

void KeyPairSubkeyTab::slot_refresh_subkey_detail() {
  update_subkey_actions();

  const auto count = static_cast<int>(selected_subkeys().size());
  const bool several = count > 1;
  detail_box_->setTitle(several ? tr("%n Keys Selected", nullptr, count)
                                : tr("Detail of Selected Primary Key/Subkey"));
  detail_box_->setEnabled(!several);
  detail_fade_->setEnabled(several);

  const auto& s_key = get_selected_subkey();

  key_id_var_label_->SetValue(s_key.ID());
  key_size_var_label_->setText(QString::number(s_key.KeyLength()));

  algorithm_var_label_->setText(s_key.PublicKeyAlgo());
  algorithm_detail_var_label_->setText(s_key.Algo());
  created_var_label_->setText(LongDateTimeText(s_key.CreationTime()));

  usage_var_label_->setText(
      Shell::CapabilityLetters(Shell::KeyCapabilitiesOf(&s_key)));

  // Show the situation that secret key not exists.
  master_key_exist_var_label_->setText(
      s_key.IsPrivateKey() ? tr("Exists") : tr("Does not exist"));

  // Show the situation if key in a smart card.
  auto smart_card_info = s_key.IsCardKey() ? tr("Yes") : tr("No");
  if (s_key.IsCardKey() && !s_key.SmartCardSerialNumber().isEmpty()) {
    smart_card_info += " ";
    smart_card_info += "(" + s_key.SmartCardSerialNumber() + ")";
  }
  card_key_label_->setText(smart_card_info);

  // A public key has no secret to miss: muted, not flagged.
  SetLabelTextTone(master_key_exist_var_label_,
                   s_key.IsPrivateKey()   ? TextTone::kPOSITIVE
                   : key_->IsPrivateKey() ? TextTone::kWARNING
                                          : TextTone::kMUTED);

  SetLabelTextTone(card_key_label_,
                   s_key.IsCardKey() ? TextTone::kPOSITIVE : TextTone::kNORMAL);

  if (set_expire_supported_) {
    const auto expires = Shell::ExpiryOrNull(&s_key);

    expire_var_label_->setText(expires.isNull() ? tr("Never Expires")
                                                : LongDateTimeText(expires));

    SetLabelTextTone(expire_var_label_,
                     !expires.isNull() && expires < QDateTime::currentDateTime()
                         ? TextTone::kDANGER
                         : TextTone::kPOSITIVE);
  } else {
    expire_var_label_->clear();
  }

  fingerprint_var_label_->SetValue(FingerprintDisplayText(s_key.Fingerprint()),
                                   s_key.Fingerprint());

  const auto others = other_key_pairs(s_key);
  QStringList other_names;
  for (const auto& other : others) {
    other_names << QString("%1 (%2)").arg(other->UID(), other->ID());
  }
  shared_var_label_->setText(other_names.join("\n"));
  shared_title_label_->setVisible(!others.isEmpty());
  shared_var_label_->setVisible(!others.isEmpty());

  key_type_var_label_->setText(is_primary(s_key) ? tr("Primary Key")
                               : s_key.IsADSK()  ? tr("ADSK")
                                                 : tr("Subkey"));

  revoke_var_label_->setText(s_key.IsRevoked() ? tr("Yes") : tr("No"));
  SetLabelTextTone(revoke_var_label_,
                   s_key.IsRevoked() ? TextTone::kDANGER : TextTone::kPOSITIVE);
}

void KeyPairSubkeyTab::create_subkey_opera_menu() {
  subkey_opera_menu_ = new QMenu(this);
  edit_subkey_act_ = new QAction(tr("Set Expiry..."), this);
  connect(edit_subkey_act_, &QAction::triggered, this,
          &KeyPairSubkeyTab::slot_edit_subkey);

  delete_subkey_act_ = new QAction(tr("Delete..."), this);
  connect(delete_subkey_act_, &QAction::triggered, this,
          &KeyPairSubkeyTab::slot_delete_subkey);

  revoke_subkey_act_ = new QAction(tr("Revoke..."), this);
  connect(revoke_subkey_act_, &QAction::triggered, this,
          &KeyPairSubkeyTab::slot_revoke_subkey);

  modify_subkey_passphrase_act_ = new QAction(tr("Change Passphrase"), this);
  connect(modify_subkey_passphrase_act_, &QAction::triggered, this,
          &KeyPairSubkeyTab::slot_modify_subkey_passphrase);

  move_to_card_act_ = new QAction(tr("Move to Card"), this);
  connect(move_to_card_act_, &QAction::triggered, this,
          &KeyPairSubkeyTab::slot_move_subkey_to_card);

  if (set_expire_supported_) {
    subkey_opera_menu_->addAction(edit_subkey_act_);
  }

  if (modify_subkey_passphrase_supported_) {
    subkey_opera_menu_->addAction(modify_subkey_passphrase_act_);
  }

  if (move_to_card_supported_) {
    subkey_opera_menu_->addAction(move_to_card_act_);
  }

  // What cannot be undone comes last, set apart.
  if ((revoke_subkey_supported_ || delete_subkey_supported_) &&
      !subkey_opera_menu_->isEmpty()) {
    subkey_opera_menu_->addSeparator();
  }

  if (revoke_subkey_supported_) {
    subkey_opera_menu_->addAction(revoke_subkey_act_);
  }

  if (delete_subkey_supported_) {
    subkey_opera_menu_->addAction(delete_subkey_act_);
  }
}

void KeyPairSubkeyTab::slot_edit_subkey() {
  if (!set_expire_supported_) return;

  QStringList fprs;
  for (const auto& s_key : selected_subkeys()) {
    if (!is_primary(s_key)) fprs.append(s_key.Fingerprint());
  }
  if (fprs.isEmpty()) return;

  auto* dialog = new KeySetExpireDateDialog(current_gpg_context_channel_, key_,
                                            fprs, this);
  dialog->show();
}

void KeyPairSubkeyTab::contextMenuEvent(QContextMenuEvent* event) {
  if (selected_subkeys().isEmpty() || subkey_opera_menu_->isEmpty()) return;
  update_subkey_actions();
  subkey_opera_menu_->exec(event->globalPos());
}

auto KeyPairSubkeyTab::selected_subkeys() const -> QList<GpgSubKey> {
  QList<GpgSubKey> selected;
  for (int row = 0; row < subkey_list_->rowCount() &&
                    row < static_cast<int>(buffered_subkeys_.size());
       ++row) {
    auto* item = subkey_list_->item(row, 0);
    if (item != nullptr && item->isSelected()) {
      selected.append(buffered_subkeys_[row]);
    }
  }
  return selected;
}

auto KeyPairSubkeyTab::is_primary(const GpgSubKey& s_key) const -> bool {
  return s_key.Fingerprint() == key_->Fingerprint();
}

auto KeyPairSubkeyTab::subkey_index(const GpgSubKey& s_key) const -> int {
  int index = 0;
  for (const auto& sk : key_->SubKeys()) {
    if (sk.Fingerprint() == s_key.Fingerprint()) return index;
    index++;
  }
  return -1;
}

void KeyPairSubkeyTab::update_subkey_actions() {
  const auto selected = selected_subkeys();
  const auto all = [&](const auto& pred) {
    return !selected.isEmpty() &&
           std::all_of(selected.begin(), selected.end(), pred);
  };
  const auto primary_fpr = key_->Fingerprint();
  // The batch actions act on subkeys only; the primary has its own in the
  // Operations tab.
  const bool only_subkeys = all([&](const GpgSubKey& s_key) {
    return s_key.Fingerprint() != primary_fpr;
  });
  // Every change but an export re-signs with the primary key's secret; the
  // subkey's own secret is not needed (or need not be here) for its expiry,
  // revocation or deletion.
  const bool editable =
      Shell::CheckOwnKeyChange(key_.get()) == Shell::OwnKeyChange::kAllowed;
  const bool one = selected.size() == 1;

  // What is on a smart card cannot be read out of it. GnuPG writes a stub for
  // it all the same; the rPGP engine refuses.
  const bool stubs_exported = engine_ == OpenPGPEngine::kGNUPG;
  const bool can_export = export_subkey_supported_ && key_->IsPrivateKey() &&
                          only_subkeys && all([&](const GpgSubKey& s_key) {
                            return s_key.IsPrivateKey() && !s_key.IsADSK() &&
                                   (stubs_exported || !s_key.IsCardKey());
                          });
  const bool can_edit_expire =
      set_expire_supported_ && editable && only_subkeys &&
      all([](const GpgSubKey& s_key) { return !s_key.IsRevoked(); });
  const bool can_revoke =
      revoke_subkey_supported_ && editable && only_subkeys &&
      all([](const GpgSubKey& s_key) { return !s_key.IsRevoked(); });
  const bool can_delete = delete_subkey_supported_ && editable && only_subkeys;
  // An ADSK has no secret material of ours to re-protect.
  const bool can_modify_passphrase =
      modify_subkey_passphrase_supported_ && editable && one && only_subkeys &&
      all([](const GpgSubKey& s_key) {
        return s_key.IsPrivateKey() && !s_key.IsADSK() && !s_key.IsRevoked() &&
               !s_key.IsCardKey();
      });
  // Only a usable private key that isn't already a card stub can be moved;
  // the primary key too.
  const bool can_move_to_card =
      move_to_card_supported_ && editable && one &&
      all([](const GpgSubKey& s_key) {
        return s_key.IsPrivateKey() && !s_key.IsADSK() && !s_key.IsCardKey() &&
               !s_key.IsRevoked() && !s_key.IsExpired();
      });

  // Why Export is unavailable, where that is not plain from the selection.
  QString export_note;
  if (!export_subkey_supported_) {
    export_note = tr(
        "Exporting subkeys is not supported by the current OpenPGP backend.");
  }
  export_subkey_button_->setEnabled(can_export);
  export_subkey_button_->setToolTip(export_note);
  edit_subkey_act_->setEnabled(can_edit_expire);
  revoke_subkey_act_->setEnabled(can_revoke);
  delete_subkey_act_->setEnabled(can_delete);
  modify_subkey_passphrase_act_->setEnabled(can_modify_passphrase);
  move_to_card_act_->setEnabled(can_move_to_card);
  subkey_actions_button_->setEnabled(can_edit_expire || can_revoke ||
                                     can_delete || can_modify_passphrase ||
                                     can_move_to_card);
}

auto KeyPairSubkeyTab::get_selected_subkey() -> const GpgSubKey& {
  int row = 0;

  for (int i = 0; i < subkey_list_->rowCount(); i++) {
    if (subkey_list_->item(row, 0)->isSelected()) break;
    row++;
  }

  // this should rarely happen, but just in case, return the first subkey to
  // avoid crash
  if (row >= buffered_subkeys_.size()) {
    return buffered_subkeys_.first();
  }

  return buffered_subkeys_[row];
}

void KeyPairSubkeyTab::slot_refresh_key_info() {
  auto refreshed_key =
      GpgKeyRepository::GetInstance(current_gpg_context_channel_)
          .GetKeyPtr(key_->ID());

  if (refreshed_key == nullptr || !refreshed_key->IsGood()) {
    LOG_W() << "failed to refresh subkey tab, key id:" << key_->ID();
    return;
  }

  key_ = refreshed_key;
}

void KeyPairSubkeyTab::slot_export_subkey() {
  if (!export_subkey_supported_) return;

  const auto selected = selected_subkeys();
  if (selected.isEmpty()) return;

  QStringList ids;
  for (const auto& s_key : selected) ids.append(s_key.ID());
  const auto count = static_cast<int>(selected.size());

  const auto ret = QMessageBox::question(
      this, tr("Export Subkeys"),
      "<h3>" +
          (count == 1 ? tr("Export the private subkey without the primary key?")
                      : tr("Export %n private subkeys without the primary key?",
                           nullptr, count)) +
          "</h3><b>" + tr("Key ID") + ":</b> " + ids.join(", ") +
          "<br /><br />" +
          tr("The primary key's secret is left out: whoever holds the file "
             "can sign and decrypt with the exported subkeys, but cannot "
             "certify or change this key. Handle the file with care."),
      QMessageBox::Cancel | QMessageBox::Yes, QMessageBox::Cancel);
  if (ret != QMessageBox::Yes) return;

  // Off the GUI thread, like the other key exports: it may wait on
  // gpg-agent's passphrase prompt, and the window must not freeze meanwhile.
  (new ExportKey(this))
      ->ExecSubkeys(current_gpg_context_channel_, key_, selected);
}

void KeyPairSubkeyTab::slot_delete_subkey() {
  if (!delete_subkey_supported_) return;

  const auto selected = selected_subkeys();
  if (selected.isEmpty()) return;

  QStringList fingerprints;
  QStringList ids;
  QString shared;
  for (const auto& s_key : selected) {
    const auto index = subkey_index(s_key);
    if (index <= 0) {
      QMessageBox::critical(
          this, tr("Illegal Operation"),
          tr("Cannot delete the primary key or an invalid subkey."));
      return;
    }
    fingerprints.append(s_key.Fingerprint());
    ids.append(s_key.ID());
    shared += shared_key_notice(s_key, tr("Deleting it here removes it from "
                                          "this key pair only; it stays in "
                                          "those."));
  }
  const auto count = static_cast<int>(selected.size());

  const auto message =
      (count == 1 ? tr("<h3>You are about to delete the subkey:</h3><br />"
                       "<b>KeyID:</b> %1<br /><br />"
                       "This action is irreversible. Please confirm.")
                  : tr("<h3>You are about to delete %n subkeys:</h3><br />"
                       "<b>KeyID:</b> %1<br /><br />"
                       "This action is irreversible. Please confirm.",
                       nullptr, count))
          .arg(ids.join(", ")) +
      shared;

  int ret = QMessageBox::warning(
      this, tr("Delete Subkey Confirmation"), message,
      QMessageBox::Cancel | QMessageBox::Yes, QMessageBox::Cancel);

  if (ret != QMessageBox::Yes) return;

  const auto channel = current_gpg_context_channel_;
  const auto key_fpr = key_->Fingerprint();
  auto deleted = std::make_shared<int>(0);
  // The wait runs a nested event loop: the dialog may close in it.
  const QPointer<KeyPairSubkeyTab> self = this;
  const auto err = GpgOperaHelper::RunOffGuiThread(
      this, tr("Deleting Subkey"), channel, [=]() {
        auto current = LookUpCurrentSubkeys(channel, key_fpr, fingerprints);
        if (!current) return GFError::Application(GFErrorCode::kNOT_FOUND);
        // Highest first: each engine finds a subkey by its position in the
        // key as it is now, and deleting one moves every later subkey up.
        auto indices = current->positions;
        std::sort(indices.begin(), indices.end(), std::greater<>());
        for (const auto index : indices) {
          auto err =
              KeyManagementOperation::GetInstance(channel).DeleteSubkeySync(
                  current->key, index);
          if (!err.Ok()) return err;
          ++*deleted;
        }
        return GFError{};
      });
  if (self.isNull()) {
    if (*deleted > 0)
      emit UISignalStation::GetInstance() -> SignalKeyDatabaseRefresh();
    return;
  }

  if (!err.Ok()) {
    if (*deleted > 0) emit SignalKeyDatabaseRefresh();
    if (err.Canceled()) return;
    QMessageBox::critical(this, tr("Operation Failed"),
                          tr("The selected subkey could not be deleted. "
                             "Please check your permissions or try again.") +
                              "\n\n" + DescribeGFError(err).second);
    return;
  }

  QMessageBox::information(
      this, tr("Operation Successful"),
      count == 1 ? tr("The subkey with KeyID %1 has been successfully deleted.")
                       .arg(ids.front())
                 : tr("%n subkeys have been deleted.", nullptr, count));

  emit SignalKeyDatabaseRefresh();
}

void KeyPairSubkeyTab::slot_modify_subkey_passphrase() {
  if (!modify_subkey_passphrase_supported_) return;

  const auto& s_key = get_selected_subkey();
  if (!s_key.IsPrivateKey() || s_key.IsADSK()) return;

  // GnuPG changes a subkey's passphrase through gpg-agent's own prompt, not
  // through GpgFrontend's passphrase dialog: say so, so the other look is
  // expected.
  if (engine_ == OpenPGPEngine::kGNUPG) {
    QMessageBox::information(
        this, tr("Change Passphrase"),
        tr("GnuPG will ask for the old and the new passphrase in its own "
           "window."));
  }

  // See KeyPairOperaTab::slot_modify_password(): the tab may be gone by the
  // time the answer comes.
  QPointer<KeyPairSubkeyTab> self = this;
  KeyManagementOperation::GetInstance(current_gpg_context_channel_)
      .ModifySubkeyPassword(key_, s_key.Fingerprint(),
                            [self](GFError err, const DataObjectPtr&) {
                              if (self.isNull()) return;
                              RaiseMessageBox(self, err);
                              if (err.Ok()) {
                                emit self->SignalKeyDatabaseRefresh();
                              }
                            });
}

void KeyPairSubkeyTab::slot_move_subkey_to_card() {
  if (!move_to_card_supported_) return;

  const auto& s_key = get_selected_subkey();

  // the interactive helper indexes key_->SubKeys(), where the primary is 0
  int index = 0;
  for (const auto& sk : key_->SubKeys()) {
    if (sk.Fingerprint() == s_key.Fingerprint()) break;
    index++;
  }

#if GF_ENGINE_GNUPG
  // no card is pre-selected here, so the helper asks the user which card
  if (MoveKeyToCardInteractive(this, current_gpg_context_channel_, key_, index,
                               QString())) {
    emit SignalKeyDatabaseRefresh();
  }
#endif
}

void KeyPairSubkeyTab::slot_revoke_subkey() {
  if (!revoke_subkey_supported_) return;

  const auto selected = selected_subkeys();
  if (selected.isEmpty()) return;

  QStringList fingerprints;
  QStringList ids;
  QString shared;
  for (const auto& s_key : selected) {
    const auto index = subkey_index(s_key);
    if (index <= 0) {
      QMessageBox::critical(
          this, tr("Illegal Operation"),
          tr("Cannot revoke the primary key or an invalid subkey."));
      return;
    }
    fingerprints.append(s_key.Fingerprint());
    ids.append(s_key.ID());
    shared += shared_key_notice(
        s_key, tr("Revoking it here revokes it for this key pair only; those "
                  "key pairs keep using it until it is revoked in each of "
                  "them."));
  }
  const auto count = static_cast<int>(selected.size());

  const auto message =
      (count == 1 ? tr("<h3>Revoke Subkey Confirmation</h3><br />"
                       "<b>KeyID:</b> %1<br /><br />"
                       "Revoking a subkey will make it permanently unusable. "
                       "This action is <b>irreversible</b>.<br />"
                       "Are you sure you want to revoke this subkey?")
                  : tr("<h3>Revoke Subkey Confirmation</h3><br />"
                       "<b>KeyID:</b> %1<br /><br />"
                       "Revoking these %n subkeys will make them permanently "
                       "unusable. This action is <b>irreversible</b>.<br />"
                       "Are you sure you want to revoke them?",
                       nullptr, count))
          .arg(ids.join(", ")) +
      shared;

  int ret = QMessageBox::warning(this, tr("Revoke Subkey"), message,
                                 QMessageBox::Cancel | QMessageBox::Yes,
                                 QMessageBox::Cancel);

  if (ret != QMessageBox::Yes) return;

  auto* revocation_options_dialog =
      new RevocationOptionsDialog(Shell::RevocationTarget::kSubkey, this);

  connect(revocation_options_dialog,
          &RevocationOptionsDialog::SignalRevokeOptionAccepted, this,
          [key_fpr = key_->Fingerprint(), fingerprints, count,
           channel = current_gpg_context_channel_,
           this](int code, const QString& text) {
            auto revoked = std::make_shared<int>(0);
            // The wait runs a nested event loop: the dialog may close in it.
            const QPointer<KeyPairSubkeyTab> self = this;
            const auto err = GpgOperaHelper::RunOffGuiThread(
                this, tr("Revoking Subkey"), channel, [=]() {
                  // A revocation removes nothing, so the positions looked up
                  // once stay valid for each of them.
                  const auto current =
                      LookUpCurrentSubkeys(channel, key_fpr, fingerprints);
                  if (!current) {
                    return GFError::Application(GFErrorCode::kNOT_FOUND);
                  }
                  for (const auto index : current->positions) {
                    auto err =
                        KeyManagementOperation::GetInstance(channel)
                            .RevokeSubkeySync(current->key, index, code, text);
                    if (!err.Ok()) return err;
                    ++*revoked;
                  }
                  return GFError{};
                });
            if (self.isNull()) {
              if (*revoked > 0) {
                emit UISignalStation::GetInstance()
                    -> SignalKeyDatabaseRefresh();
              }
              return;
            }
            if (!err.Ok()) {
              if (*revoked > 0) emit SignalKeyDatabaseRefresh();
              if (err.Canceled()) return;
              QMessageBox::critical(
                  this, tr("Revocation Failed"),
                  tr("Failed to revoke the subkey. Please try again.") +
                      "\n\n" + DescribeGFError(err).second);
            } else {
              QMessageBox::information(
                  this, tr("Revocation Successful"),
                  count == 1
                      ? tr("The subkey has been successfully revoked.")
                      : tr("%n subkeys have been revoked.", nullptr, count));
              emit SignalKeyDatabaseRefresh();
            }
          });

  revocation_options_dialog->show();
}

auto KeyPairSubkeyTab::other_key_pairs(const GpgSubKey& s_key)
    -> GpgKeyPtrList {
  auto others = GpgKeyPtrList{};
  if (s_key.IsADSK()) return others;
  for (const auto& owner :
       GpgKeyRepository::GetInstance(current_gpg_context_channel_)
           .KeyPairsSharingKey(s_key.Fingerprint())) {
    if (owner->Fingerprint() != key_->Fingerprint()) others.append(owner);
  }
  return others;
}

auto KeyPairSubkeyTab::shared_key_notice(const GpgSubKey& s_key,
                                         const QString& consequence)
    -> QString {
  const auto others = other_key_pairs(s_key);
  if (others.isEmpty()) return {};

  QString list;
  for (const auto& other : others) {
    list += QString("<li>%1 (%2)</li>")
                .arg(other->UID().toHtmlEscaped(), other->ID());
  }
  return "<br /><br />" +
         tr("<b>This key is also part of other key pairs:</b>") + "<ul>" +
         list + "</ul>" + consequence.toHtmlEscaped();
}

}  // namespace GpgFrontend::UI
