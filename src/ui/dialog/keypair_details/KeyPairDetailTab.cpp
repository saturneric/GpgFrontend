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

#include "KeyPairDetailTab.h"

#include "core/function/GlobalSettingStation.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/support/KeyManagementOpSupport.h"
#include "core/model/GpgKey.h"
#include "core/utils/CommonUtils.h"
#include "shell/present/KeyPresentation.h"
#include "ui/UISignalStation.h"
#include "ui/function/DateTimeText.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/UIStyle.h"
#include "ui/widgets/CopyableLabel.h"

namespace {
constexpr int kNoticeIconSize = 16;

/// A v6 fingerprint takes two lines; a v4 one reserves the same height.
constexpr int kFingerprintLines = 2;
}  // namespace

namespace GpgFrontend::UI {
KeyPairDetailTab::KeyPairDetailTab(int channel, GpgKeyPtr key, QWidget* parent)
    : QWidget(parent),
      current_gpg_context_channel_(channel),
      key_(std::move(key)) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return current_gpg_context_channel_; },
      [this](int channel) { current_gpg_context_channel_ = channel; });

  assert(key_->IsGood());

  owner_trust_supported_ =
      IsOpSupported<SetOwnerTrustLevelOpTag>(current_gpg_context_channel_);

  expire_supported_ =
      IsOpSupported<SetExpireOpTag>(current_gpg_context_channel_);

  // GPGME has no key version field, so GpgKey::KeyVersion() only answers for
  // rPGP-backed keys; the repository derives it for the others. It still
  // reports 0 for a version we cannot name, in which case the row stays out.
  key_version_ = GpgKeyRepository::GetInstance(current_gpg_context_channel_)
                     .GetKeyVersion(key_->Fingerprint());
  key_version_supported_ = key_version_ > 0;

  owner_box_ = new QGroupBox(tr("Owner"));
  key_box_ = new QGroupBox(tr("Primary Key"));
  fingerprint_box_ = new QGroupBox(tr("Fingerprint"));
  // Named for the manual's screenshots, which crop to these boxes.
  owner_box_->setObjectName(u"ownerBox"_s);
  key_box_->setObjectName(u"primaryKeyBox"_s);
  fingerprint_box_->setObjectName(u"fingerprintBox"_s);

  // Plain text: a user ID is whatever the key's author wrote, and as rich
  // text it could pose as another name or pull in a remote image.
  name_var_label_ = new QLabel();
  name_var_label_->setTextFormat(Qt::PlainText);
  name_var_label_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  email_var_label_ = new QLabel();
  email_var_label_->setTextFormat(Qt::PlainText);
  email_var_label_->setTextInteractionFlags(Qt::TextSelectableByMouse);

  comment_var_label_ = new QLabel();
  comment_var_label_->setTextFormat(Qt::PlainText);
  comment_var_label_->setWordWrap(true);
  comment_var_label_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  nickname_title_label_ = new QLabel(Shell::KeyNicknameTitle() + ": ");
  nickname_var_label_ = new QLabel();
  nickname_var_label_->setObjectName(u"keyNicknameValue"_s);
  nickname_var_label_->setWordWrap(true);
  // The user's own words: never read as markup.
  nickname_var_label_->setTextFormat(Qt::PlainText);
  nickname_var_label_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  // Beside its title, whichever way the nickname itself runs.
  nickname_var_label_->setAlignment(
      Qt::AlignAbsolute | Qt::AlignVCenter |
      QStyle::visualAlignment(layoutDirection(), Qt::AlignLeft));
  key_id_var_label_ = new CopyableLabel();

  usage_var_label_ = new QLabel();
  usage_var_label_->setWordWrap(true);

  owner_trust_var_label_ = new QLabel();
  key_size_var_label_ = new QLabel();
  expire_var_label_ = new QLabel();
  created_var_label_ = new QLabel();
  last_update_var_label_ = new QLabel();
  algorithm_var_label_ = new QLabel();
  algorithm_detail_var_label_ = new QLabel();
  algorithm_detail_var_label_->setObjectName(u"algorithmDetailValue"_s);
  key_version_var_label_ = new QLabel();
  primary_key_exist_var_label_ = new QLabel();
  primary_key_exist_var_label_->setObjectName(u"primaryKeyExistenceValue"_s);

  auto* mvbox = new QVBoxLayout();
  auto* vbox_kd = new QGridLayout();
  auto* vbox_od = new QGridLayout();

  expire_var_label_->setWordWrap(true);
  created_var_label_->setWordWrap(true);
  last_update_var_label_->setWordWrap(true);

  vbox_od->addWidget(new QLabel(tr("Name") + ": "), 0, 0);
  vbox_od->addWidget(new QLabel(tr("Email Address") + ": "), 1, 0);
  vbox_od->addWidget(new QLabel(tr("Comment") + ": "), 2, 0);
  vbox_od->addWidget(name_var_label_, 0, 1);
  vbox_od->addWidget(email_var_label_, 1, 1);
  vbox_od->addWidget(comment_var_label_, 2, 1);
  vbox_od->addWidget(nickname_title_label_, 3, 0);
  vbox_od->addWidget(nickname_var_label_, 3, 1);

  auto add_title_label = [](const QString& text) -> QLabel* {
    auto* label = new QLabel(text + ": ");
    label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    return label;
  };

  int key_row = 0;

  vbox_kd->addWidget(add_title_label(tr("Key ID")), key_row, 0);
  vbox_kd->addWidget(key_id_var_label_, key_row, 1, 1, 2);
  ++key_row;

  vbox_kd->addWidget(add_title_label(tr("Algorithm")), key_row, 0);
  vbox_kd->addWidget(algorithm_var_label_, key_row, 1, 1, 2);
  ++key_row;

  vbox_kd->addWidget(add_title_label(tr("Algorithm Detail")), key_row, 0);
  vbox_kd->addWidget(algorithm_detail_var_label_, key_row, 1, 1, 2);
  ++key_row;

  if (key_version_supported_) {
    key_version_title_label_ = add_title_label(tr("Key Format Version"));
    vbox_kd->addWidget(key_version_title_label_, key_row, 0);
    vbox_kd->addWidget(key_version_var_label_, key_row, 1, 1, 2);
    ++key_row;
  } else {
    key_version_var_label_->hide();
  }

  vbox_kd->addWidget(add_title_label(tr("Key Size")), key_row, 0);
  vbox_kd->addWidget(key_size_var_label_, key_row, 1, 1, 2);
  ++key_row;

  vbox_kd->addWidget(add_title_label(tr("Usage")), key_row, 0);
  vbox_kd->addWidget(usage_var_label_, key_row, 1, 1, 2);
  ++key_row;

  if (owner_trust_supported_) {
    owner_trust_title_label_ = add_title_label(tr("Owner Trust Level"));
    vbox_kd->addWidget(owner_trust_title_label_, key_row, 0);
    vbox_kd->addWidget(owner_trust_var_label_, key_row, 1, 1, 2);
    ++key_row;
  } else {
    owner_trust_var_label_->hide();
  }

  vbox_kd->addWidget(add_title_label(tr("Create Date (Local Time)")), key_row,
                     0);
  vbox_kd->addWidget(created_var_label_, key_row, 1, 1, 2);
  ++key_row;

  if (expire_supported_) {
    expire_title_label_ = add_title_label(tr("Expires on (Local Time)"));
    vbox_kd->addWidget(expire_title_label_, key_row, 0);
    vbox_kd->addWidget(expire_var_label_, key_row, 1, 1, 2);
    ++key_row;
  } else {
    expire_var_label_->hide();
  }

  vbox_kd->addWidget(add_title_label(tr("Last Update (Local Time)")), key_row,
                     0);
  vbox_kd->addWidget(last_update_var_label_, key_row, 1, 1, 2);
  ++key_row;

  vbox_kd->addWidget(add_title_label(tr("Primary Key Existence")), key_row, 0);
  vbox_kd->addWidget(primary_key_exist_var_label_, key_row, 1, 1, 2);
  ++key_row;

  owner_box_->setLayout(vbox_od);
  mvbox->addWidget(owner_box_);
  key_box_->setLayout(vbox_kd);
  mvbox->addWidget(key_box_);

  fingerprint_var_label_ = new CopyableLabel();
  // The long v6 fingerprint breaks at a fixed place instead of wrapping, and
  // its two lines are reserved for every key, so the box never changes height.
  fingerprint_var_label_->setAlignment(Qt::AlignCenter);
  fingerprint_var_label_->setMinimumHeight(
      kFingerprintLines * fingerprint_var_label_->fontMetrics().lineSpacing());
  auto* hbox_fp = new QHBoxLayout();

  hbox_fp->addStretch();
  hbox_fp->addWidget(fingerprint_var_label_);
  hbox_fp->addStretch();

  fingerprint_box_->setLayout(hbox_fp);
  mvbox->addWidget(fingerprint_box_);

  // A plain line right under the fingerprint: a small icon and a sentence, no
  // box. The space under it is the page's slack, so the line coming and going
  // never resizes the dialog.
  notice_frame_ = new QWidget();
  exp_label_ = new QLabel();
  icon_label_ = new QLabel();
  icon_label_->setFixedSize(kNoticeIconSize, kNoticeIconSize);
  exp_label_->setWordWrap(true);
  exp_label_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
  exp_label_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  auto* exp_box = new QHBoxLayout(notice_frame_);
  exp_box->setContentsMargins(4, 6, 4, 0);
  exp_box->setSpacing(6);
  exp_box->addWidget(icon_label_, 0, Qt::AlignTop);
  exp_box->addWidget(exp_label_, 1);
  notice_frame_->hide();
  mvbox->addWidget(notice_frame_);
  mvbox->addStretch();
  mvbox->setContentsMargins(0, 0, 0, 0);

  // when key database updated
  connect(UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyDatabaseRefreshDone, this,
          &KeyPairDetailTab::slot_refresh_key);
  connect(UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyNotesChanged, this,
          &KeyPairDetailTab::slot_refresh_nickname);

  setAttribute(Qt::WA_DeleteOnClose, true);
  // The layout first: it is what parents the notice line, which the refresh
  // may show. Shown while still parentless, it would flash up as a window of
  // its own.
  setLayout(mvbox);
  slot_refresh_key_info();
}

void KeyPairDetailTab::slot_refresh_key_info() {
  // Whether the primary key's secret is here. A public key has none to
  // miss, so it is not flagged as if something were wrong with it.
  if (!key_->IsPrivateKey()) {
    primary_key_exist_var_label_->setText(tr("Public key only"));
    SetLabelTextTone(primary_key_exist_var_label_, TextTone::kMUTED);
  } else if (const auto secret = Shell::KeySecretStateOf(key_.get());
             secret.primary_on_card) {
    primary_key_exist_var_label_->setText(tr("On a smart card"));
    SetLabelTextTone(primary_key_exist_var_label_, TextTone::kPOSITIVE);
  } else if (secret.primary_secret) {
    primary_key_exist_var_label_->setText(tr("Exists"));
    SetLabelTextTone(primary_key_exist_var_label_, TextTone::kPOSITIVE);
  } else {
    primary_key_exist_var_label_->setText(tr("Does not exist"));
    SetLabelTextTone(primary_key_exist_var_label_, TextTone::kWARNING);
  }

  name_var_label_->setText(key_->Name());
  email_var_label_->setText(key_->Email());

  comment_var_label_->setText(key_->Comment());
  slot_refresh_nickname();
  key_id_var_label_->SetValue(key_->ID());

  // What the key can do whoever holds its secrets: the key's own getters ask
  // whether this device can, so someone else's key read encrypt-only.
  usage_var_label_->setText(
      Shell::CapabilityWords(Shell::KeyCapabilitiesOf(key_.get()))
          .join(u", "_s));
  if (owner_trust_supported_) {
    owner_trust_var_label_->setText(key_->OwnerTrust());
  } else {
    owner_trust_var_label_->clear();
  }

  if (key_version_supported_) {
    key_version_var_label_->setText(QString("v%1").arg(key_version_));
  } else {
    key_version_var_label_->clear();
  }

  QString key_size_val;
  QString key_expire_val;
  QString key_create_time_val;
  QString key_algo_val;
  QString key_algo_detail_val;
  QString key_last_update_val;

  key_size_val = QString::number(key_->PrimaryKeyLength());

  if (expire_supported_) {
    const auto expires = Shell::ExpiryOrNull(key_.get());
    expire_var_label_->setText(expires.isNull() ? tr("Never Expire")
                                                : LongDateTimeText(expires));
    SetLabelTextTone(expire_var_label_, key_->IsExpired()
                                            ? TextTone::kDANGER
                                            : TextTone::kPOSITIVE);
  } else {
    expire_var_label_->clear();
  }

  key_algo_val = key_->PublicKeyAlgo();
  key_algo_detail_val = key_->Algo();

  created_var_label_->setText(LongDateTimeText(key_->CreationTime()));

  if (key_->LastUpdateTime().toSecsSinceEpoch() == 0) {
    last_update_var_label_->setText(tr("No Data"));
  } else {
    last_update_var_label_->setText(LongDateTimeText(key_->LastUpdateTime()));
  }

  key_size_var_label_->setText(key_size_val);
  algorithm_var_label_->setText(key_algo_val);
  algorithm_detail_var_label_->setText(key_algo_detail_val);
  fingerprint_var_label_->SetValue(FingerprintDisplayText(key_->Fingerprint()),
                                   key_->Fingerprint());

  // The worst first: a revoked key is finished, an expired one can be
  // extended, and one without its primary secret here works as it should.
  if (key_->IsRevoked()) {
    slot_refresh_notice(":/icons/error.png",
                        tr("This key has been revoked and must not be used "
                           "any more."),
                        TextTone::kDANGER);
  } else if (key_->IsExpired()) {
    slot_refresh_notice(":/icons/warning.png", tr("This key has expired."),
                        TextTone::kWARNING);
  } else if (const auto change = Shell::CheckOwnKeyChange(key_.get());
             change == Shell::OwnKeyChange::kPrimaryOnCard ||
             change == Shell::OwnKeyChange::kCardsElsewhere) {
    slot_refresh_notice(":/icons/info.png", Shell::DescribeOwnKeyChange(change),
                        TextTone::kMUTED);
  } else if (change == Shell::OwnKeyChange::kPrimaryOffline) {
    slot_refresh_notice(
        ":/icons/info.png",
        tr("The primary key's secret is not on this device. The subkeys can "
           "still sign and decrypt, but this key cannot certify or be "
           "changed."),
        TextTone::kMUTED);
  } else {
    slot_refresh_notice({}, {}, TextTone::kNORMAL);
  }
}

void KeyPairDetailTab::slot_refresh_nickname() {
  // Written in the Notes tab beside this one. No row while there is none.
  const auto nickname =
      Shell::KeyNickname(current_gpg_context_channel_, key_.get());
  nickname_var_label_->setText(nickname);
  nickname_title_label_->setVisible(!nickname.isEmpty());
  nickname_var_label_->setVisible(!nickname.isEmpty());
}

void KeyPairDetailTab::slot_refresh_key() {
  // refresh the key
  auto refreshed_key =
      GpgKeyRepository::GetInstance(current_gpg_context_channel_)
          .GetKeyPtr(key_->ID());
  // The key may have been deleted while its details are open; keep showing
  // the last state rather than dereferencing nothing.
  if (refreshed_key == nullptr || !refreshed_key->IsGood()) return;

  std::swap(this->key_, refreshed_key);
  this->slot_refresh_key_info();
}

void KeyPairDetailTab::slot_refresh_notice(const QString& icon,
                                           const QString& info, TextTone tone) {
  if (info.isEmpty()) {
    notice_frame_->hide();
    return;
  }

  icon_label_->setPixmap(
      QIcon(icon).pixmap(QSize(kNoticeIconSize, kNoticeIconSize)));
  exp_label_->setText(info);
  SetLabelTextTone(exp_label_, tone);
  notice_frame_->show();
}
}  // namespace GpgFrontend::UI
