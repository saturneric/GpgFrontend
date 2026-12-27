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

#include "SmartCardControllerDialog.h"

#include "core/function/openpgp/CardTransport.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/support/SmartCardOpSupport.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/GpgUtils.h"
#include "ui/UISignalStation.h"
#include "ui/function/GpgErrorMessageBox.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/KeyDatabaseDisplayNames.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/UIStyle.h"
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgAdvancedOperator.h"
#include "core/function/gpg/GpgCommandExecutor.h"
#include "core/function/gpg/GpgContext.h"
#include "core/function/gpg/GpgErrorMap.h"
#include "core/function/gpg/GpgSmartCardManager.h"
#include "ui/dialog/MoveKeyToCardPicker.h"
#include "ui/dialog/key_generate/GenerateCardKeyDialog.h"
#include "ui/function/MoveKeyToCard.h"
#endif

//
#include "ui_SmartCardControllerDialog.h"

namespace GpgFrontend::UI {

namespace {

/// How often the inserted-card list is polled, in milliseconds.
constexpr int kCardPollIntervalMs = 3000;

#if GF_ENGINE_GNUPG
/// settle time before asking gpg for the refreshed card status, in
/// milliseconds; SCD FETCH does not update the key stubs synchronously
constexpr int kFetchSettleMs = 1000;
#endif

/// columns of the on-card key table
enum CardKeyColumn {
  kColumnSlot = 0,
  kColumnUsage,
  kColumnKey,
  kColumnStatus,
  kColumnType,
  kColumnAlgorithm,
  kColumnCreated,
  kColumnFingerprint,
  kColumnGrip,
  kCardKeyColumnCount,
};

const char* const kCardHowToUrl = "https://gnupg.org/howtos/card-howto/en/";

auto StateText(Shell::CardKeyState state) -> QString {
  switch (state) {
    case Shell::CardKeyState::kNOT_LINKED:
      return SmartCardControllerDialog::tr("Not linked");
    case Shell::CardKeyState::kLINKED:
      return SmartCardControllerDialog::tr("Linked");
    case Shell::CardKeyState::kOTHER_CARD:
      return SmartCardControllerDialog::tr("Linked to another card");
    case Shell::CardKeyState::kSECRET_HERE:
      return SmartCardControllerDialog::tr("Secret key on this computer");
    case Shell::CardKeyState::kNO_KEY:
      break;
  }
  return SmartCardControllerDialog::tr("No public key");
}

/// The key database whose GnuPG has the smart cards; empty for none.
auto KeyDatabaseWithCards() -> QString {
#if GF_ENGINE_GNUPG
  for (const auto& info : GetGpgKeyDatabaseInfos()) {
    const auto lease = TryAcquireEngineLease(info.channel);
    if (!lease) continue;
    auto& ctx = OpenPGPContext::GetInstance(info.channel);
    if (ctx.Engine() == OpenPGPEngine::kGNUPG &&
        GpgCtx(ctx).MayUseSmartCards()) {
      return KeyDatabaseDisplayName(info.id, info.name);
    }
  }
#endif
  return {};
}

}  // namespace

SmartCardControllerDialog::SmartCardControllerDialog(int channel,
                                                     QWidget* parent)
    : GeneralDialog("SmartCardControllerDialog", parent),
      ui_(QSharedPointer<Ui_SmartCardControllerDialog>::create()),
      channel_(channel),
      timer_(new QTimer(this)) {
  ui_->setupUi(this);

  init_texts();
  init_actions();
  init_connections();

  set_channel(channel);
  fill_key_databases();

  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return channel_; },
      [this](int channel) {
        set_channel(channel);
        fill_key_databases();
        poll();
      });
}

void SmartCardControllerDialog::showEvent(QShowEvent* event) {
  GeneralDialog::showEvent(event);
  if (timer_->isActive()) return;
  timer_->start(kCardPollIntervalMs);
  QTimer::singleShot(0, this, &SmartCardControllerDialog::poll);
}

void SmartCardControllerDialog::fill_key_databases() {
  const auto databases = GetGpgKeyDatabaseInfos();
  auto* box = ui_->keyDatabaseComboBox;
  const QSignalBlocker blocker(box);
  box->clear();
  // Each entry carries the database's id, not its channel: a reload of the
  // key databases while this is open gives every database a new channel.
  for (const auto& db : databases) {
    box->addItem(KeyDatabaseChoiceLabel(db.id, db.name, {},
                                        db.channel == DefaultChannelHandle()),
                 db.id);
  }
  box->setCurrentIndex(
      box->findData(LookupChannelHandle(channel_).database_id));

  // a single database needs no selector
  ui_->keyDatabaseLabel->setVisible(databases.size() > 1);
  box->setVisible(databases.size() > 1);
}

void SmartCardControllerDialog::set_channel(int channel) {
  channel_ = channel;
  can_link_ = IsOpSupported<LinkSmartCardOpTag>(channel);
  can_fill_ = IsOpSupported<FillSmartCardOpTag>(channel);

  ui_->linkButton->setVisible(can_link_);
  unlink_action_->setVisible(can_link_);
  ui_->generateKeysButton->setVisible(can_fill_);
  ui_->moveKeyToCardButton->setVisible(can_fill_);
  ui_->fetchButton->setVisible(can_fill_);
  for (auto* action : fill_actions_) action->setVisible(can_fill_);

  // What is still being read is another database's.
  ++generation_;
  reading_ = false;
  serial_numbers_.reset();
  show_notice(tr("Reading…"), {tr("Leave the smart card in place.")});
}

void SmartCardControllerDialog::init_texts() {
  setWindowTitle(tr("Smart Card Controller"));

  ui_->keyDatabaseLabel->setText(tr("Key Database"));
  ui_->smartCardLabel->setText(tr("Card"));

  ui_->identityGroup->setTitle(tr("Identity"));
  ui_->readerKeyLabel->setText(tr("Reader"));
  ui_->serialKeyLabel->setText(tr("Serial Number"));
  ui_->manufacturerKeyLabel->setText(tr("Manufacturer"));
  ui_->cardKeyLabel->setText(tr("Card"));
  ui_->appKeyLabel->setText(tr("Application"));
  ui_->languageKeyLabel->setText(tr("Language"));
  ui_->sexKeyLabel->setText(tr("Sex"));

  ui_->accessGroup->setTitle(tr("Access & Status"));
  ui_->sigCounterKeyLabel->setText(tr("Signature Counter"));
  ui_->chv1KeyLabel->setText(tr("CHV1 Cached"));
  ui_->kdfKeyLabel->setText(tr("KDF Status"));

  ui_->cardKeysGroup->setTitle(tr("Keys on Card"));
  ui_->cardKeysTable->setColumnCount(kCardKeyColumnCount);
  ui_->cardKeysTable->setHorizontalHeaderLabels(
      {tr("Slot"), tr("Usage"), tr("Key"), tr("Status"), tr("Type"),
       tr("Algorithm"), tr("Created"), tr("Fingerprint"), tr("Grip")});
  ui_->cardKeysTable->verticalHeader()->hide();
  ui_->cardKeysTable->horizontalHeader()->setSectionResizeMode(
      QHeaderView::ResizeToContents);
  ui_->cardKeysTable->horizontalHeader()->setSectionResizeMode(
      kColumnFingerprint, QHeaderView::Stretch);

  ui_->capabilitiesGroup->setTitle(tr("Extended Capabilities"));
  ui_->kiKeyLabel->setText(tr("Key Info (ki)"));
  ui_->aacKeyLabel->setText(tr("Additional Auth (aac)"));
  ui_->btKeyLabel->setText(tr("Biometric Terminal (bt)"));
  ui_->kdfSupportedKeyLabel->setText(tr("KDF Supported"));
  ui_->statusIndicatorKeyLabel->setText(tr("Status Indicator"));

  ui_->additionalInfoGroup->setTitle(tr("Additional Info"));

  ui_->currentCardComboBox->setPlaceholderText(tr("No card detected"));

  ui_->linkButton->setText(tr("Link Card"));
  ui_->cardholderButton->setText(tr("Cardholder"));
  ui_->accessCodesButton->setText(tr("Access Codes"));
  ui_->generateKeysButton->setText(tr("Generate Card Keys"));
  ui_->moveKeyToCardButton->setText(tr("Move Key to Card"));
  ui_->fetchButton->setText(tr("Fetch"));
  ui_->refreshButton->setText(tr("Refresh"));
  ui_->overflowButton->setToolTip(tr("More Actions"));

  auto title_font = ui_->cardHolderLabel->font();
  title_font.setBold(true);
  title_font.setPointSizeF(font().pointSizeF() + 2);
  ui_->cardHolderLabel->setFont(title_font);

  auto notice_font = ui_->noCardTitleLabel->font();
  notice_font.setBold(true);
  notice_font.setPointSizeF(font().pointSizeF() + 2);
  ui_->noCardTitleLabel->setFont(notice_font);
}

void SmartCardControllerDialog::init_actions() {
  auto* cardholder_menu = new QMenu(ui_->cardholderButton);
  cardholder_menu->addAction(tr("Change Name"), this,
                             [=]() { modify_key_attribute("DISP-NAME"); });
  cardholder_menu->addAction(tr("Change Language"), this,
                             [=]() { modify_key_attribute("DISP-LANG"); });
  cardholder_menu->addAction(tr("Change Sex"), this,
                             [=]() { modify_key_attribute("DISP-SEX"); });
  cardholder_menu->addAction(tr("Change Login Data"), this,
                             [=]() { modify_key_attribute("LOGIN-DATA"); });
  cardholder_menu->addAction(tr("Change Public Key URL"), this,
                             [=]() { modify_key_attribute("PUBKEY-URL"); });
  ui_->cardholderButton->setMenu(cardholder_menu);

  auto* access_menu = new QMenu(ui_->accessCodesButton);
  access_menu->addAction(tr("Change PIN"), this,
                         [=]() { modify_key_pin(CardCode::kPIN); });
  access_menu->addAction(tr("Change Admin PIN"), this,
                         [=]() { modify_key_pin(CardCode::kADMIN_PIN); });
  access_menu->addAction(tr("Change Reset Code"), this,
                         [=]() { modify_key_pin(CardCode::kRESET_CODE); });
  ui_->accessCodesButton->setMenu(access_menu);

  auto* overflow_menu = new QMenu(ui_->overflowButton);
  unlink_action_ = overflow_menu->addAction(tr("Unlink Card"), this,
                                            [=]() { link_card(false); });
  unlink_action_->setObjectName(u"unlinkAction"_s);
#if GF_ENGINE_GNUPG
  fill_actions_ = {
      overflow_menu->addAction(tr("Restart All Gpg-Agents"), this,
                               [=]() { restart_gpg_agents(); }),
      overflow_menu->addSeparator(),
      overflow_menu->addAction(tr("Open GnuPG Smart Card HOWTO"), this, [=]() {
        QDesktopServices::openUrl(QUrl(QLatin1StringView(kCardHowToUrl)));
      })};
#endif
  ui_->overflowButton->setMenu(overflow_menu);
}

void SmartCardControllerDialog::init_connections() {
  connect(timer_, &QTimer::timeout, this, [=]() {
    // An engine that has to be linked reads the card itself, which resets it
    // for every other program: only while there is none.
    if (can_link_ && (has_card_ || !isActiveWindow())) return;
    poll();
  });

  connect(ui_->keyDatabaseComboBox, &QComboBox::currentIndexChanged, this,
          [=](int index) {
            const auto channel = ResolveDatabaseHandle(
                ui_->keyDatabaseComboBox->itemData(index).toString());
            if (channel < 0) return;  // gone since the list was filled
            set_channel(channel);
            poll();
          });

  connect(ui_->currentCardComboBox, &QComboBox::currentTextChanged, this,
          [=]() { load_card(); });

  connect(ui_->refreshButton, &QPushButton::clicked, this, [=]() {
    serial_numbers_.reset();
    poll();
  });

  connect(ui_->linkButton, &QPushButton::clicked, this,
          [=]() { link_card(true); });

#if GF_ENGINE_GNUPG
  connect(ui_->fetchButton, &QPushButton::clicked, this,
          [=]() { fetch_card_keys(); });

  connect(ui_->generateKeysButton, &QPushButton::clicked, this, [=]() {
    auto* d = new GenerateCardKeyDialog(
        channel_, ui_->currentCardComboBox->currentText(), this);
    // A failure is reported by the generation dialog itself.
    connect(d, &GenerateCardKeyDialog::finished, this, [=](int ret) {
      if (ret == QDialog::Accepted) load_card();
    });
  });

  connect(ui_->moveKeyToCardButton, &QPushButton::clicked, this,
          [=]() { move_key_to_card(); });
#endif
}

void SmartCardControllerDialog::poll() {
  // Polled on a timer, also while a reload has the channel retired or after
  // its database is gone; asking it then would rebuild what was reclaimed.
  if (IsRetiredChannelHandle(channel_)) return;

  // Not while another dialog is up over this one (a PIN prompt, an
  // operation's wait, whose nested event loop runs this timer too), nor while
  // one of this dialog's card commands runs (see run_card_command()), nor
  // while an earlier poll is still out: the card is busy with that, and a poll
  // then switched cards under it and raised its errors twice.
  if (reading_ || busy_) return;
  if (auto* modal = QApplication::activeModalWidget();
      modal != nullptr && modal != this) {
    return;
  }

  // On the GPG runner: reaching the card takes seconds on a slow reader.
  reading_ = true;
  auto serial_numbers = std::make_shared<QStringList>();
  const QPointer<SmartCardControllerDialog> self(this);
  RunGpgOperaAsync(
      channel_,
      [channel = channel_, serial_numbers](const DataObjectPtr&) -> GFError {
        GFError err;
        std::tie(err, *serial_numbers) =
            SmartCardOperation::GetInstance(channel).List();
        return err;
      },
      [self, generation = ++generation_, serial_numbers](const GFError& err,
                                                         const DataObjectPtr&) {
        if (self.isNull() || generation != self->generation_) return;
        self->reading_ = false;
        // A card command started meanwhile has the card now.
        if (self->busy_) return;
        self->apply_serial_numbers(err, *serial_numbers);
      },
      // Unnamed: it runs every few seconds, and is not counted among the
      // operations run.
      {}, GetOpSupportRequirements<ListSmartCardsOpTag>());
}

void SmartCardControllerDialog::apply_serial_numbers(
    const GFError& err, const QStringList& serial_numbers) {
  // Ended by the cancel of another operation: nothing is wrong with the card.
  if (err.Canceled()) return;
  if (err.Ok() && serial_numbers_ == serial_numbers) return;
  serial_numbers_ = err.Ok() ? std::optional(serial_numbers) : std::nullopt;

  {
    // Filled quietly; the card is read once, below.
    auto* box = ui_->currentCardComboBox;
    const QSignalBlocker blocker(box);
    const auto shown = box->currentText();
    box->clear();
    box->addItems(serial_numbers);
    if (!serial_numbers.isEmpty()) {
      box->setCurrentIndex(std::max(0, box->findText(shown)));
    }
  }

  if (serial_numbers.isEmpty()) {
    ShowNoCard(err);
    return;
  }
  load_card();
}

void SmartCardControllerDialog::load_card() {
  const auto serial_number = ui_->currentCardComboBox->currentText();
  if (serial_number.isEmpty()) return;

  // On the GPG runner, as poll(). The controllers stay off until the card is
  // read; a newer load supersedes this one.
  reading_ = true;
  update_actions();

  struct Loaded {
    GpgOpenPGPCard card;
    QList<Shell::CardKeyRow> keys;
  };
  auto loaded = std::make_shared<Loaded>();
  const QPointer<SmartCardControllerDialog> self(this);
  RunGpgOperaAsync(
      channel_,
      [channel = channel_, serial_number,
       loaded](const DataObjectPtr&) -> GFError {
        GFError err;
        std::tie(err, loaded->card) =
            SmartCardOperation::GetInstance(channel).Read(serial_number);
        if (err.Ok()) {
          loaded->keys = Shell::DescribeCardKeys(loaded->card, {channel});
        }
        return err;
      },
      [self, generation = ++generation_, loaded](const GFError& err,
                                                 const DataObjectPtr&) {
        if (self.isNull() || generation != self->generation_) return;
        self->reading_ = false;
        if (err.Ok()) {
          self->ShowCard(loaded->card, loaded->keys);
          return;
        }
        // Read again with the next poll: it may have been put in just now.
        self->serial_numbers_.reset();
        if (err.Canceled()) {
          self->update_actions();
        } else {
          self->ShowNoCard(err);
        }
      },
      {}, GetOpSupportRequirements<ReadSmartCardOpTag>());
}

auto SmartCardControllerDialog::run_card_command(
    const QString& title, const std::function<GFError(int channel)>& work,
    GFError* err) -> bool {
  // The poll stays off meanwhile. The waiting dialog does not keep it off by
  // itself: it is held back for a moment, and for as long as pinentry has the
  // focus, and the poll then saw no other dialog over this one.
  const QPointer<SmartCardControllerDialog> self(this);
  busy_ = true;
  const auto ran = GpgOperaHelper::RunOffGuiThread(
      this, title, channel_,
      [work, channel = channel_]() { return work(channel); });
  if (self.isNull()) return false;
  busy_ = false;
  *err = ran;
  return true;
}

void SmartCardControllerDialog::ShowCard(const GpgOpenPGPCard& card,
                                         const QList<Shell::CardKeyRow>& keys) {
  card_info_ = card;
  card_keys_ = keys;
  has_card_ = true;

  render_identity();
  render_status();
  render_card_keys();
  render_capabilities();
  update_actions();
  ui_->detailStackedWidget->setCurrentWidget(ui_->detailPage);
}

void SmartCardControllerDialog::render_identity() {
  const auto& card = card_info_;

  ui_->cardHolderLabel->setText(card.card_holder.isEmpty() ? tr("Unnamed Card")
                                                           : card.card_holder);

  // Not every engine knows these.
  ui_->identityFormLayout->setRowVisible(ui_->readerValueLabel,
                                         !card.reader.isEmpty());
  ui_->identityFormLayout->setRowVisible(ui_->cardValueLabel,
                                         !card.card_type.isEmpty());
  ui_->readerValueLabel->setText(card.reader);
  ui_->serialValueLabel->setText(card.serial_number);

  auto manufacturer =
      card.manufacturer.isEmpty() ? tr("Unknown") : card.manufacturer;
  ui_->manufacturerValueLabel->setText(
      QString("%1 (0x%2)")
          .arg(manufacturer,
               QString("%1").arg(card.manufacturer_id, 4, 16, QChar('0'))));

  ui_->cardValueLabel->setText(
      tr("%1, version %2").arg(card.card_type).arg(card.card_version));
  ui_->appValueLabel->setText(
      tr("%1, version %2").arg(card.app_type).arg(card.app_version));

  ui_->languageValueLabel->setText(
      card.display_language.isEmpty() ? tr("Not set") : card.display_language);
  const auto sex = [&card, this]() -> QString {
    switch (card.holder_sex) {
      case GpgCardHolderSex::kNotSet:
        return tr("Not set");
      case GpgCardHolderSex::kMale:
        return tr("Male");
      case GpgCardHolderSex::kFemale:
        return tr("Female");
      case GpgCardHolderSex::kUnknown:
        break;
    }
    return tr("Unknown");
  };
  ui_->sexValueLabel->setText(sex());

  SetChip(ui_->statusChipLabel, tr("● Ready"), AccentColor(palette(), true));
  SetChip(ui_->manufacturerChipLabel, manufacturer,
          palette().color(QPalette::Link));
}

void SmartCardControllerDialog::render_status() {
  const auto& card = card_info_;

  // the retry counters are the numbers a user actually needs at a glance, an
  // exhausted counter means the card is one step from being bricked
  const std::array<QLabel*, 3> chips = {
      ui_->pinChipLabel, ui_->resetCodeChipLabel, ui_->adminPinChipLabel};
  const std::array<QString, 3> names = {tr("PIN"), tr("Reset Code"),
                                        tr("Admin PIN")};

  for (auto i = 0U; i < chips.size(); ++i) {
    const auto retry = card.chv_retry.at(i);
    const auto max_len = card.chv_max_len.at(i);
    if (retry < 0) {
      SetChip(chips.at(i), tr("%1 n/a").arg(names.at(i)),
              AccentColor(palette(), false));
      // Not the counts of a card shown before.
      chips.at(i)->setToolTip({});
      continue;
    }
    SetChip(chips.at(i), tr("%1 %2 left").arg(names.at(i)).arg(retry),
            AccentColor(palette(), retry > 0));
    chips.at(i)->setToolTip(
        tr("%1 retries left, maximum length %2").arg(retry).arg(max_len));
  }

  const auto enabled = tr("Enabled");
  const auto disabled = tr("Disabled");
  ui_->uifChipLabel->setText(
      tr("User Interaction Flag — Sign: %1 · Encrypt: %2 · Authenticate: %3")
          .arg(card.uif.sign ? enabled : disabled,
               card.uif.encrypt ? enabled : disabled,
               card.uif.auth ? enabled : disabled));

  ui_->sigCounterValueLabel->setText(QString::number(card.sig_counter));
  ui_->chv1ValueLabel->setText(card.chv1_cached > 0 ? tr("Yes") : tr("No"));

  QString kdf;
  switch (card.kdf_do_enabled) {
    case 0:
      kdf = tr("Not enabled");
      break;
    case 1:
      kdf = tr("Enabled (no protection)");
      break;
    case 2:
      kdf = tr("Enabled with salt protection");
      break;
    default:
      kdf = tr("Unknown");
      break;
  }
  ui_->kdfValueLabel->setText(kdf);
}

void SmartCardControllerDialog::render_card_keys() {
  const auto& keys = card_info_.card_keys_info;
  auto* table = ui_->cardKeysTable;

  table->setVisible(!keys.isEmpty());
  table->clearContents();
  table->setRowCount(static_cast<int>(keys.size()));

  auto row = 0;
  bool has_grips = false;
  for (auto it = keys.begin(); it != keys.end(); ++it, ++row) {
    const auto& info = it.value();
    has_grips = has_grips || !info.grip.isEmpty();

    const auto known =
        std::find_if(card_keys_.begin(), card_keys_.end(),
                     [&](const auto& key) { return key.slot == it.key(); });
    const bool has_key = known != card_keys_.end();

    const std::array<QString, kCardKeyColumnCount> values = {
        QString::number(it.key()),
        info.usage,
        has_key ? known->key_name : QString(),
        has_key ? StateText(known->state) : QString(),
        info.key_type,
        info.algo,
        info.created.isValid() ? info.created.toString(Qt::ISODate) : tr("N/A"),
        info.fingerprint,
        info.grip};

    for (auto column = 0; column < kCardKeyColumnCount; ++column) {
      auto* item = new QTableWidgetItem(values.at(column));
      item->setToolTip(Qt::convertFromPlainText(values.at(column)));
      table->setItem(row, column, item);
    }
  }
  table->setColumnHidden(kColumnGrip, !has_grips);

  // What to do next, or nothing.
  QString hint;
  if (card_keys_.isEmpty()) {
    hint = can_fill_ ? tr("There are no keys on this card yet.")
                     : tr("There are no keys on this card yet. They are put "
                          "there with a GnuPG key database.");
  } else if (can_link_ && Shell::CanLinkCard(card_keys_)) {
    hint = tr("Link the card to sign and decrypt with the keys on it.");
  } else if (can_link_ && std::all_of(card_keys_.begin(), card_keys_.end(),
                                      [](const auto& key) {
                                        return key.state ==
                                               Shell::CardKeyState::kNO_KEY;
                                      })) {
    hint =
        tr("A card does not hold public keys. Import the public key first, "
           "then link the card.");
  }
  ui_->noCardKeysLabel->setText(hint);
  ui_->noCardKeysLabel->setVisible(!hint.isEmpty());
}

void SmartCardControllerDialog::render_capabilities() {
  const auto& card = card_info_;

  const auto yes = tr("Yes");
  const auto no = tr("No");
  ui_->kiValueLabel->setText(card.ext_cap.ki ? yes : no);
  ui_->aacValueLabel->setText(card.ext_cap.aac ? yes : no);
  ui_->btValueLabel->setText(card.ext_cap.bt ? yes : no);
  ui_->kdfSupportedValueLabel->setText(card.ext_cap.kdf ? yes : no);
  ui_->capabilitiesFormLayout->setRowVisible(
      ui_->statusIndicatorValueLabel, card.ext_cap.status_indicator >= 0);
  ui_->statusIndicatorValueLabel->setText(
      QString::number(card.ext_cap.status_indicator));

  // the additional infos are card specific, so the rows are rebuilt every time
  auto* form = ui_->additionalInfoFormLayout;
  while (form->rowCount() > 0) form->removeRow(0);

  const auto& infos = card.additional_card_infos;
  ui_->additionalInfoGroup->setVisible(!infos.isEmpty());

  for (auto it = infos.begin(); it != infos.end(); ++it) {
    auto* value = new QLabel(it.value(), ui_->additionalInfoGroup);
    // What is written on a card is text, whatever it looks like.
    value->setTextFormat(Qt::PlainText);
    value->setWordWrap(true);
    value->setTextInteractionFlags(Qt::TextSelectableByMouse);
    form->addRow(new QLabel(it.key(), ui_->additionalInfoGroup), value);
  }
}

void SmartCardControllerDialog::show_notice(const QString& title,
                                            const QStringList& paragraphs) {
  has_card_ = false;
  card_info_ = {};
  card_keys_.clear();
  update_actions();

  ui_->statusChipLabel->clear();
  ui_->manufacturerChipLabel->clear();
  ui_->noCardTitleLabel->setText(title);
  // One of them may hold a link, so the label shows rich text.
  ui_->noCardBodyLabel->setText("<p>" + paragraphs.join("</p><p>") + "</p>");
  ui_->noCardNoticeLabel->hide();
  ui_->detailStackedWidget->setCurrentWidget(ui_->noCardPage);
}

void SmartCardControllerDialog::ShowNoCard(const GFError& err) {
  if (err.code == GFErrorCode::kCARD_DISABLED) {
    show_notice(tr("Smart Cards Are Used by Another Key Database"),
                {tr("Only one GnuPG key database can use smart cards. Here "
                    "this is \"%1\".")
                     .arg(KeyDatabaseWithCards())
                     .toHtmlEscaped()});
    return;
  }

  // An old card daemon finds no card, and says why below.
  const bool too_old = can_fill_ && err.code == GFErrorCode::kNOT_SUPPORTED;
  if (!err.Ok() && !too_old && err.code != GFErrorCode::kNO_CARD) {
    show_notice(tr("The Smart Card Could Not Be Read"),
                {DescribeGFError(err).second.toHtmlEscaped()});
    return;
  }

  // Nor does an engine that cannot reach the readers.
  const auto problem = can_link_ ? CardTransportProblem() : QString();
  QStringList paragraphs = {
      tr("No OpenPGP-compatible smart card has been detected.").toHtmlEscaped(),
      tr("An OpenPGP Smart Card is a physical device that securely "
         "stores your private cryptographic keys and can be used for "
         "digital signing, encryption, and authentication. Popular "
         "examples include YubiKey, Nitrokey, and other "
         "GnuPG-compatible tokens.")
          .toHtmlEscaped(),
      problem.isEmpty()
          ? tr("Make sure your card is inserted and properly recognized by "
               "the system. You can also try reconnecting the card or "
               "restarting the application.")
                .toHtmlEscaped()
          : problem.toHtmlEscaped()};
  if (can_fill_) {
    paragraphs.append(
        QString(R"(<a href="%1">%2</a>)")
            .arg(QLatin1StringView(kCardHowToUrl),
                 tr("Read the GnuPG Smart Card HOWTO").toHtmlEscaped()));
  }
  show_notice(tr("No OpenPGP Smart Card Found"), paragraphs);

  // only relevant when the installed scdaemon is actually too old, showing it
  // unconditionally sends users chasing a version they already have
  ui_->noCardNoticeLabel->setVisible(too_old);
  ui_->noCardNoticeLabel->setText(
      tr("Note: Smart card support of GpgFrontend requires GnuPG version "
         "2.3.0 or later."));
}

void SmartCardControllerDialog::update_actions() {
  // refresh and the overflow menu stay reachable, the user has to be able to
  // rescan and restart the agents precisely when no card is detected
  const bool ready = has_card_ && !reading_;
  for (auto* button :
       {ui_->cardholderButton, ui_->accessCodesButton, ui_->generateKeysButton,
        ui_->moveKeyToCardButton, ui_->fetchButton}) {
    button->setEnabled(ready);
  }
  ui_->linkButton->setEnabled(ready && Shell::CanLinkCard(card_keys_));
  unlink_action_->setEnabled(ready && Shell::CanUnlinkCard(card_keys_));
}

void SmartCardControllerDialog::link_card(bool link) {
  GFError err;
  const bool still_open = run_card_command(
      link ? tr("Linking") : tr("Unlinking"),
      [card = card_info_, link](int channel) {
        return link ? std::get<0>(Shell::LinkCard(card, {channel}))
                    : Shell::UnlinkCard(card, {channel});
      },
      &err);

  // Some of the keys may have changed all the same, and whether this window is
  // still there makes no difference to them.
  emit UISignalStation::GetInstance() -> SignalKeyDatabaseRefresh();
  if (!still_open) return;
  const QPointer<SmartCardControllerDialog> self(this);
  if (!err.Ok()) RaiseFailureMessageBox(this, err);
  if (!self.isNull()) load_card();
}

#if GF_ENGINE_GNUPG
void SmartCardControllerDialog::restart_gpg_agents() {
  // Off the GUI thread: restarting the agents waits on gpgconf, once per
  // key database, and froze the window meanwhile.
  auto restarted = std::make_shared<bool>(true);
  GpgOperaHelper::WaitForOpera(
      this, tr("Restarting"), [restarted](const OperaWaitingHd& hd) {
        RunOperaAsync(
            [restarted](const DataObjectPtr&) -> GFOperaStatus {
              for (const auto& info : GetGpgKeyDatabaseInfos()) {
                // The Runtime in use only: a replaced one's channels are on
                // their way out.
                const auto channel = info.channel;
                const auto lease = TryAcquireEngineLease(channel);
                if (!lease) continue;
                // GnuPG-only; skip non-GnuPG channels (e.g. rPGP)
                if (OpenPGPContext::GetInstance(channel).Engine() !=
                    OpenPGPEngine::kGNUPG) {
                  continue;
                }
                if (!GpgAdvancedOperator::GetInstance(channel)
                         .RestartGpgComponents()) {
                  *restarted = false;
                  break;
                }
              }
              return 0;
            },
            [hd](GFOperaStatus, const DataObjectPtr&) { hd(); },
            "restart_gpg_agents");
      });
  const bool ret = *restarted;

  if (ret) {
    QMessageBox::information(
        this, tr("Successful Operation"),
        tr("Restart all the GnuPG's components successfully"));
  } else {
    QMessageBox::critical(
        this, tr("Failed Operation"),
        tr("Failed to restart all or one of the GnuPG's component(s)"));
  }
}

void SmartCardControllerDialog::fetch_card_keys() {
  const auto serial_number = ui_->currentCardComboBox->currentText();
  ui_->fetchButton->setDisabled(true);

  // On the GPG runner: the card-edit run fetches the key from the card's URL.
  GFError err;
  if (!run_card_command(
          tr("Fetch"),
          [=](int channel) {
            return FromGpgError(
                GpgSmartCardManager::GetInstance(channel).Fetch(serial_number));
          },
          &err)) {
    return;
  }

  if (!err.Ok()) {
    // re-enable before bailing out, otherwise one failed fetch kills the
    // button for the rest of the dialog's life
    update_actions();
    RaiseFailureMessageBox(this, err);
    return;
  }

  QTimer::singleShot(kFetchSettleMs, this, [=]() {
    auto exit_code = std::make_shared<int>(-1);
    GFError err;
    if (!run_card_command(
            tr("Fetch"),
            [exit_code](int channel) -> GFError {
              const auto [code, out, error_out] =
                  GpgCommandExecutor::GetInstance(channel).GpgExecuteSync(
                      {{}, {"--card-status"}});
              *exit_code = code;
              return {};
            },
            &err)) {
      return;
    }

    LOG_D() << "gpg --card--status exit code: " << *exit_code;
    if (err.Ok() && *exit_code == 0) {
      emit UISignalStation::GetInstance() -> SignalKeyDatabaseRefresh();
    }
    load_card();
  });
}

void SmartCardControllerDialog::move_key_to_card() {
  // let the user check the (sub)key to move in the key-tree picker; only parts
  // that can actually be stored on a card show up
  const QPointer<SmartCardControllerDialog> self(this);
  MoveKeyToCardPicker picker(channel_, this);
  if (picker.exec() != QDialog::Accepted) return;

  const auto key = picker.GetSelectedKey();
  const auto subkey_index = picker.GetSelectedSubKeyIndex();
  if (key == nullptr || subkey_index < 0) return;

  // The poll stays off while the key moves (see run_card_command()): the
  // move selects the card first and only then sends KEYTOCARD, and a poll in
  // between could switch the card daemon to another card.
  busy_ = true;
  const auto moved =
      MoveKeyToCardInteractive(this, channel_, key, subkey_index,
                               ui_->currentCardComboBox->currentText());
  if (self.isNull()) return;
  busy_ = false;

  if (moved) load_card();
}
#endif

namespace {

/// The longest cardholder name the OpenPGP card holds, in bytes.
constexpr int kMaxIsoNameBytes = 39;

auto AskIsoDisplayName(QWidget* parent, bool* ok) -> QString {
  QString surname = QInputDialog::getText(
      parent, SmartCardControllerDialog::tr("Cardholder's Surname"),
      SmartCardControllerDialog::tr("Please enter your surname (e.g., Lee):"),
      QLineEdit::Normal, "", ok);
  if (!*ok || surname.trimmed().isEmpty()) return {};

  QString given_name = QInputDialog::getText(
      parent, SmartCardControllerDialog::tr("Cardholder's Given Name"),
      SmartCardControllerDialog::tr(
          "Please enter your given name (e.g., Chris):"),
      QLineEdit::Normal, "", ok);
  if (!*ok || given_name.trimmed().isEmpty()) return {};

  QString iso_name = surname.trimmed() + "<<" + given_name.trimmed();
  iso_name.replace(" ", "<");

  // The card counts bytes: a name with accents is longer than its letters.
  if (iso_name.toUtf8().size() > kMaxIsoNameBytes) {
    QMessageBox::warning(parent, SmartCardControllerDialog::tr("Too Long"),
                         SmartCardControllerDialog::tr(
                             "Combined name too long (max 39 characters)."));
    *ok = false;
    return {};
  }

  return iso_name;
}

}  // namespace

void SmartCardControllerDialog::modify_key_attribute(const QString& attr) {
  QString value;
  bool ok = false;

  if (attr == "DISP-SEX") {
    QStringList options;
    // ISO/IEC 5218, all four codes the card takes.
    options << "1 - " + tr("Male") << "2 - " + tr("Female")
            << "0 - " + tr("Not known") << "9 - " + tr("Not applicable");

    const QString selected = QInputDialog::getItem(
        this, tr("Modify Card Attribute"),
        tr("Select sex to store in '%1'").arg(attr) + ": ", options, 0, false,
        &ok);

    if (!ok || selected.isEmpty()) return;

    value = selected.left(1);
  } else if (attr == "DISP-NAME") {
    value = AskIsoDisplayName(this, &ok);
    if (!ok || value.trimmed().isEmpty()) {
      LOG_D() << "user canceled or empty input.";
      return;
    }
  } else {
    value = QInputDialog::getText(
        this, tr("Modify Card Attribute"),
        tr("Enter new value for attribute '%1'").arg(attr) + ": ",
        QLineEdit::Normal, "", &ok);

    if (!ok || value.isEmpty()) {
      LOG_D() << "user canceled or empty input.";
      return;
    }
  }

  change_card(tr("Modify Card Attribute"),
              tr("Attribute operation completed successfully."),
              [=](SmartCardOperation& cards, const QString& serial) {
                return cards.SetAttribute(serial, attr, value);
              });
}

void SmartCardControllerDialog::modify_key_pin(CardCode code) {
  change_card(tr("Access Codes"), tr("PIN operation completed successfully."),
              [=](SmartCardOperation& cards, const QString& serial) {
                return cards.ChangeCode(serial, code);
              });
}

void SmartCardControllerDialog::change_card(
    const QString& title, const QString& done,
    const std::function<std::tuple<GFError, QString>(
        SmartCardOperation& cards, const QString& serial)>& change) {
  // On the GPG runner: it returns only once the user was asked for the old
  // code and the new one twice, and the whole application stopped meanwhile.
  auto detail = std::make_shared<QString>();
  GFError err;
  if (!run_card_command(
          title,
          [=, serial = ui_->currentCardComboBox->currentText()](int channel) {
            GFError changed;
            std::tie(changed, *detail) =
                change(SmartCardOperation::GetInstance(channel), serial);
            return changed;
          },
          &err)) {
    return;
  }

  const QPointer<SmartCardControllerDialog> self(this);
  if (err.Ok()) {
    QMessageBox::information(this, tr("Success"), done);
  } else if (!err.Canceled()) {
    RaiseFailureMessageBox(this, err, *detail);
  }
  // Also after a wrong PIN: it cost a try.
  if (!self.isNull() && !err.Canceled()) load_card();
}

}  // namespace GpgFrontend::UI
