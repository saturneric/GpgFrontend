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

#include "core/function/gpg/GpgAdvancedOperator.h"
#include "core/function/gpg/GpgCommandExecutor.h"
#include "core/function/gpg/GpgErrorMap.h"
#include "core/function/gpg/GpgSmartCardManager.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/SmartCardEngine.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/GpgUtils.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/MoveKeyToCardPicker.h"
#include "ui/dialog/key_generate/GenerateCardKeyDialog.h"
#include "ui/function/GpgErrorMessageBox.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/MoveKeyToCard.h"
#include "ui/function/SmartCards.h"
#include "ui/function/UIStyle.h"

//
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui_SmartCardControllerDialog.h"

namespace GpgFrontend::UI {

namespace {

/// how often the inserted-card list is polled, in milliseconds
constexpr int kCardPollIntervalMs = 3000;

/// settle time before asking gpg for the refreshed card status, in
/// milliseconds; SCD FETCH does not update the key stubs synchronously
constexpr int kFetchSettleMs = 1000;

/// columns of the on-card key table
enum CardKeyColumn {
  kColumnSlot = 0,
  kColumnUsage,
  kColumnType,
  kColumnAlgorithm,
  kColumnCreated,
  kColumnFingerprint,
  kColumnGrip,
  kCardKeyColumnCount,
};

const char* const kCardHowToUrl = "https://gnupg.org/howtos/card-howto/en/";

/// What the card commands need of the channel's engine: they reach the card
/// through gpg-agent.
auto CardEngine() -> QList<EngineSupportIf> {
  return {{OpenPGPEngine::kGNUPG, kGpgMinimalSupportVersion}};
}

}  // namespace

SmartCardControllerDialog::SmartCardControllerDialog(QWidget* parent)
    : GeneralDialog("SmartCardControllerDialog", parent),
      ui_(QSharedPointer<Ui_SmartCardControllerDialog>::create()),
      channel_(UsableDefaultChannelHandle()),
      scd_version_supported_(
          GpgSmartCardManager::GetInstance(channel_).IsSCDVersionSupported()) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return channel_; },
      [this](int channel) { channel_ = channel; });

  ui_->setupUi(this);

  init_texts();
  init_actions();
  init_connections();

  // instant refresh
  slot_listen_smart_card_changes();

  timer_ = new QTimer(this);
  connect(timer_, &QTimer::timeout, this,
          &SmartCardControllerDialog::slot_listen_smart_card_changes);

  if (scd_version_supported_) {
    timer_->start(kCardPollIntervalMs);
  }
}

void SmartCardControllerDialog::init_texts() {
  setWindowTitle(tr("Smart Card Controller"));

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
      {tr("Slot"), tr("Usage"), tr("Type"), tr("Algorithm"), tr("Created"),
       tr("Fingerprint"), tr("Grip")});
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
                         [=]() { modify_key_pin("OPENPGP.1"); });
  access_menu->addAction(tr("Change Admin PIN"), this,
                         [=]() { modify_key_pin("OPENPGP.3"); });
  access_menu->addAction(tr("Change Reset Code"), this,
                         [=]() { modify_key_pin("OPENPGP.2"); });
  ui_->accessCodesButton->setMenu(access_menu);

  auto* overflow_menu = new QMenu(ui_->overflowButton);
  overflow_menu->addAction(tr("Restart All Gpg-Agents"), this, [=]() {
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
  });
  if (CanChooseSmartCardEngine()) {
    auto* use_rpgp = overflow_menu->addAction(
        tr("Use Smart Cards with the rPGP Engine"), this, [this]() {
          const QPointer<QWidget> owner(parentWidget());
          close();
          UseSmartCardsWith(owner, OpenPGPEngine::kRPGP);
        });
    use_rpgp->setObjectName(u"useRpgpAction"_s);
  }
  overflow_menu->addSeparator();
  overflow_menu->addAction(tr("Open GnuPG Smart Card HOWTO"), this, [=]() {
    QDesktopServices::openUrl(QUrl(QLatin1StringView(kCardHowToUrl)));
  });
  ui_->overflowButton->setMenu(overflow_menu);
}

void SmartCardControllerDialog::init_connections() {
  connect(ui_->currentCardComboBox, &QComboBox::currentTextChanged, this,
          [=](const QString& serial_number) {
            select_smart_card_by_serial_number(serial_number);
          });

  connect(ui_->refreshButton, &QPushButton::clicked, this,
          [=](bool) { slot_refresh(); });

  connect(ui_->fetchButton, &QPushButton::clicked, this,
          [=](bool) { slot_fetch_smart_card_keys(); });

  connect(ui_->generateKeysButton, &QPushButton::clicked, this, [=](bool) {
    auto serial_number = ui_->currentCardComboBox->currentText();
    auto* d = new GenerateCardKeyDialog(channel_, serial_number, this);
    // A failure is reported by the generation dialog itself.
    connect(d, &GenerateCardKeyDialog::finished, this, [=](int ret) {
      if (ret == QDialog::Accepted) fetch_smart_card_info(serial_number);
    });
  });

  connect(ui_->moveKeyToCardButton, &QPushButton::clicked, this,
          [=](bool) { slot_move_key_to_card(); });
}

void SmartCardControllerDialog::select_smart_card_by_serial_number(
    const QString& serial_number) {
  if (serial_number.isEmpty()) {
    reset_status();
    return;
  }

  load_card(serial_number, true);
}

void SmartCardControllerDialog::fetch_smart_card_info(
    const QString& serial_number) {
  if (!has_card_) return;

  load_card(serial_number, false);
}

void SmartCardControllerDialog::load_card(const QString& serial_number,
                                          bool select) {
  // On the GPG runner: selecting the card and reading it (SCD LEARN --force)
  // are round trips to the card, which take seconds on a slow reader. The
  // controllers stay off until it is read; a newer load supersedes this one.
  const auto generation = ++load_generation_;
  slot_disable_controllers(true);

  struct Loaded {
    GpgError err = GPG_ERR_NO_ERROR;
    QString status;
    QSharedPointer<GpgOpenPGPCard> info;
  };
  auto loaded = std::make_shared<Loaded>();
  const QPointer<SmartCardControllerDialog> self(this);
  RunGpgOperaAsync(
      channel_,
      [channel = channel_, serial_number, select,
       loaded](const DataObjectPtr&) -> GFError {
        auto& manager = GpgSmartCardManager::GetInstance(channel);
        if (select) {
          std::tie(loaded->err, loaded->status) =
              manager.SelectCardBySerialNumber(serial_number);
          if (loaded->err != GPG_ERR_NO_ERROR) return {};
        }
        loaded->info = manager.FetchCardInfoBySerialNumber(serial_number);
        return {};
      },
      [self, generation, serial_number, loaded](const GFError& err,
                                                const DataObjectPtr&) {
        if (self.isNull() || generation != self->load_generation_) return;

        if (!err.Ok()) {
          self->reset_status();
          return;
        }

        if (loaded->err != GPG_ERR_NO_ERROR) {
          LOG_E() << "select card by serial number failed, err:"
                  << CheckGpgError(loaded->err) << "status:" << loaded->status;
          self->reset_status();
          RaiseFailureMessageBox(self, loaded->err, loaded->status);
          return;
        }

        if (loaded->info == nullptr) {
          LOG_E() << "card info is nullptr, serial number:" << serial_number;
          self->reset_status();
          return;
        }

        LOG_D() << "loaded smart card by serial number: " << serial_number;
        self->card_info_ = *loaded->info;
        self->has_card_ = true;
        self->render_card_info();
        self->slot_disable_controllers(false);
      },
      // Unnamed, as the poll that starts it: not counted among the
      // operations run.
      {}, CardEngine());
}

auto SmartCardControllerDialog::run_card_command(
    const QString& title, const std::function<void(int channel)>& work,
    GFError* err) -> bool {
  // The poll stays off meanwhile. The waiting dialog does not keep it off by
  // itself: it is held back for a moment, and for as long as pinentry has the
  // focus, and the poll then saw no other dialog over this one.
  const QPointer<SmartCardControllerDialog> self(this);
  busy_ = true;
  const auto ran = GpgOperaHelper::RunOffGuiThread(
      this, title, channel_, [work, channel = channel_]() -> GFError {
        work(channel);
        return {};
      });
  if (self.isNull()) return false;
  busy_ = false;
  if (err != nullptr) *err = ran;
  return true;
}

void SmartCardControllerDialog::render_card_info() {
  if (!has_card_) return;

  ui_->detailStackedWidget->setCurrentWidget(ui_->detailPage);

  render_identity();
  render_status();
  render_card_keys();
  render_capabilities();
}

void SmartCardControllerDialog::render_identity() {
  const auto& card = card_info_;

  ui_->cardHolderLabel->setText(card.card_holder.isEmpty() ? tr("Unnamed Card")
                                                           : card.card_holder);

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

  ui_->cardKeysTable->setVisible(!keys.isEmpty());
  ui_->noCardKeysLabel->setVisible(keys.isEmpty());
  ui_->noCardKeysLabel->setText(tr("No key information available."));

  ui_->cardKeysTable->clearContents();
  ui_->cardKeysTable->setRowCount(static_cast<int>(keys.size()));

  auto row = 0;
  for (auto it = keys.begin(); it != keys.end(); ++it, ++row) {
    const auto& info = it.value();

    const std::array<QString, kCardKeyColumnCount> values = {
        QString::number(it.key()),
        info.usage,
        info.key_type,
        info.algo,
        info.created.isValid() ? info.created.toString(Qt::ISODate) : tr("N/A"),
        info.fingerprint,
        info.grip};

    for (auto column = 0; column < kCardKeyColumnCount; ++column) {
      auto* item = new QTableWidgetItem(values.at(column));
      item->setToolTip(values.at(column));
      ui_->cardKeysTable->setItem(row, column, item);
    }
  }
}

void SmartCardControllerDialog::render_capabilities() {
  const auto& card = card_info_;

  const auto yes = tr("Yes");
  const auto no = tr("No");
  ui_->kiValueLabel->setText(card.ext_cap.ki ? yes : no);
  ui_->aacValueLabel->setText(card.ext_cap.aac ? yes : no);
  ui_->btValueLabel->setText(card.ext_cap.bt ? yes : no);
  ui_->kdfSupportedValueLabel->setText(card.ext_cap.kdf ? yes : no);
  ui_->statusIndicatorValueLabel->setText(
      QString::number(card.ext_cap.status_indicator));

  // the additional infos are card specific, so the rows are rebuilt every time
  auto* form = ui_->additionalInfoFormLayout;
  while (form->rowCount() > 0) form->removeRow(0);

  const auto& infos = card.additional_card_infos;
  ui_->additionalInfoGroup->setVisible(!infos.isEmpty());

  for (auto it = infos.begin(); it != infos.end(); ++it) {
    auto* value = new QLabel(it.value(), ui_->additionalInfoGroup);
    value->setWordWrap(true);
    value->setTextInteractionFlags(Qt::TextSelectableByMouse);
    form->addRow(new QLabel(it.key(), ui_->additionalInfoGroup), value);
  }
}

void SmartCardControllerDialog::slot_refresh() {
  scd_version_supported_ =
      GpgSmartCardManager::GetInstance(channel_).IsSCDVersionSupported();
  if (scd_version_supported_ && !timer_->isActive()) {
    timer_->start(kCardPollIntervalMs);
  }
  fetch_smart_card_info(ui_->currentCardComboBox->currentText());
}

void SmartCardControllerDialog::reset_status() {
  has_card_ = false;
  card_info_ = GpgOpenPGPCard();

  slot_disable_controllers(true);
  ui_->detailStackedWidget->setCurrentWidget(ui_->noCardPage);

  ui_->statusChipLabel->clear();
  ui_->manufacturerChipLabel->clear();

  ui_->noCardTitleLabel->setText(tr("No OpenPGP Smart Card Found"));

  // the label holds a link, so Qt renders the whole text as rich text and the
  // paragraphs have to be markup rather than newlines
  const QStringList paragraphs = {
      tr("No OpenPGP-compatible smart card has been detected.").toHtmlEscaped(),
      tr("An OpenPGP Smart Card is a physical device that securely "
         "stores your private cryptographic keys and can be used for "
         "digital signing, encryption, and authentication. Popular "
         "examples include YubiKey, Nitrokey, and other "
         "GnuPG-compatible tokens.")
          .toHtmlEscaped(),
      tr("Make sure your card is inserted and properly recognized by "
         "the system. You can also try reconnecting the card or "
         "restarting the application.")
          .toHtmlEscaped(),
      QString(R"(<a href="%1">%2</a>)")
          .arg(QLatin1StringView(kCardHowToUrl),
               tr("Read the GnuPG Smart Card HOWTO").toHtmlEscaped()),
  };

  ui_->noCardBodyLabel->setText("<p>" + paragraphs.join("</p><p>") + "</p>");

  // only relevant when the installed scdaemon is actually too old, showing it
  // unconditionally sends users chasing a version they already have
  ui_->noCardNoticeLabel->setVisible(!scd_version_supported_);
  ui_->noCardNoticeLabel->setText(
      tr("Note: Smart card support of GpgFrontend requires GnuPG version "
         "2.3.0 or later."));
}

void SmartCardControllerDialog::slot_listen_smart_card_changes() {
  if (!scd_version_supported_) {
    LOG_D() << "scd version is not suppored";
    reset_status();
    return;
  }

  // Polled on a timer, also while a reload has the channel retired or after
  // its database is gone; asking it then would rebuild what was reclaimed.
  if (IsRetiredChannelHandle(channel_)) return;

  // Not while another dialog is up over this one (a PIN prompt, an
  // operation's wait, whose nested event loop runs this timer too), nor while
  // one of this dialog's card commands runs (see run_card_command()), nor
  // while an earlier poll is still out: the card is busy with that, and a poll
  // then switched cards under it and raised its errors twice.
  if (polling_ || busy_) return;
  if (auto* modal = QApplication::activeModalWidget();
      modal != nullptr && modal != this) {
    return;
  }

  // On the GPG runner: two round trips to gpg-agent and the card daemon,
  // which take seconds on a slow reader.
  polling_ = true;
  auto serial_numbers = std::make_shared<QStringList>();
  const QPointer<SmartCardControllerDialog> self(this);
  RunGpgOperaAsync(
      channel_,
      [channel = channel_, serial_numbers](const DataObjectPtr&) -> GFError {
        *serial_numbers =
            GpgSmartCardManager::GetInstance(channel).GetSerialNumbers();
        return {};
      },
      [self, serial_numbers](const GFError& err, const DataObjectPtr&) {
        if (self.isNull()) return;
        self->polling_ = false;
        // A card command started meanwhile has the card now.
        if (self->busy_) return;
        // Refused reads as no card, as a failed read always did.
        if (!err.Ok()) serial_numbers->clear();
        self->apply_serial_numbers(*serial_numbers);
      },
      // Unnamed: it runs every few seconds, and is not counted among the
      // operations run.
      {}, CardEngine());
}

void SmartCardControllerDialog::apply_serial_numbers(
    const QStringList& serial_numbers) {
  const auto hash = QCryptographicHash::hash(serial_numbers.join(' ').toUtf8(),
                                             QCryptographicHash::Sha1)
                        .toHex();
  // check and skip
  if (cached_status_hash_ == hash) return;
  // Kept for "no card" too: otherwise a card put back in hashed as it did
  // before it was taken out, and was never shown again.
  cached_status_hash_ = hash;

  {
    // Filled quietly; the card is selected once, below. Each insert and the
    // index change selected it again, asking the card (and failing) twice.
    const QSignalBlocker blocker(ui_->currentCardComboBox);
    ui_->currentCardComboBox->clear();
    int index = 0;
    for (const auto& serial_number : serial_numbers) {
      ui_->currentCardComboBox->insertItem(index++, serial_number);
    }
    if (!serial_numbers.isEmpty()) ui_->currentCardComboBox->setCurrentIndex(0);
  }

  if (serial_numbers.isEmpty()) {
    LOG_D() << "no inserted and supported smart card found.";
    reset_status();
    return;
  }

  select_smart_card_by_serial_number(ui_->currentCardComboBox->currentText());
}

void SmartCardControllerDialog::slot_disable_controllers(bool disable) {
  ui_->cardholderButton->setDisabled(disable);
  ui_->accessCodesButton->setDisabled(disable);
  ui_->generateKeysButton->setDisabled(disable);
  ui_->moveKeyToCardButton->setDisabled(disable);
  ui_->fetchButton->setDisabled(disable);

  // refresh and the overflow menu stay reachable, the user has to be able to
  // rescan and restart the agents precisely when no card is detected
}

void SmartCardControllerDialog::slot_fetch_smart_card_keys() {
  const auto serial_number = ui_->currentCardComboBox->currentText();
  ui_->fetchButton->setDisabled(true);

  // On the GPG runner: the card-edit run fetches the key from the card's URL.
  auto err = std::make_shared<GpgError>(GPG_ERR_NO_ERROR);
  GFError ran;
  if (!run_card_command(
          tr("Fetch"),
          [=](int channel) {
            *err =
                GpgSmartCardManager::GetInstance(channel).Fetch(serial_number);
          },
          &ran)) {
    return;
  }

  if (!ran.Ok() || *err != GPG_ERR_NO_ERROR) {
    // re-enable before bailing out, otherwise one failed fetch kills the
    // button for the rest of the dialog's life
    ui_->fetchButton->setDisabled(false);
    if (!ran.Ok()) {
      RaiseFailureMessageBox(this, ran);
    } else {
      RaiseFailureMessageBox(this, *err);
    }
    return;
  }

  QTimer::singleShot(kFetchSettleMs, this, [=]() {
    auto exit_code = std::make_shared<int>(-1);
    GFError ran;
    if (!run_card_command(
            tr("Fetch"),
            [exit_code](int channel) {
              const auto [code, out, error_out] =
                  GpgCommandExecutor::GetInstance(channel).GpgExecuteSync(
                      {{}, {"--card-status"}});
              *exit_code = code;
            },
            &ran)) {
      return;
    }

    ui_->fetchButton->setDisabled(false);
    LOG_D() << "gpg --card--status exit code: " << *exit_code;
    if (!ran.Ok() || *exit_code != 0) return;
    emit UISignalStation::GetInstance() -> SignalKeyDatabaseRefresh();
  });
}

void SmartCardControllerDialog::slot_move_key_to_card() {
  const auto serial = ui_->currentCardComboBox->currentText();
  if (serial.isEmpty()) {
    QMessageBox::information(this, tr("No Card"),
                             tr("No smart card is currently selected."));
    return;
  }

  // moving a key to a card is a GnuPG-only operation; rpgp databases can't
  if (MoveKeyToCardPicker::SupportedDatabases().isEmpty()) {
    QMessageBox::information(
        this, tr("Not Supported"),
        tr("Moving a key to a smart card is only supported for GnuPG key "
           "databases. The rpgp engine is not supported for this feature."));
    return;
  }

  // let the user pick the database and check the (sub)key to move from the
  // key-tree picker; only parts that can actually be stored on a card show up
  MoveKeyToCardPicker picker(this);
  if (picker.exec() != QDialog::Accepted) return;

  const auto key = picker.GetSelectedKey();
  const auto subkey_index = picker.GetSelectedSubKeyIndex();
  const auto ring_channel = picker.GetSelectedChannel();
  if (key == nullptr || subkey_index < 0) return;

  // The poll stays off while the key moves (see run_card_command()): the
  // move selects the card first and only then sends KEYTOCARD, and a poll in
  // between could switch the card daemon to another card.
  const QPointer<SmartCardControllerDialog> self(this);
  busy_ = true;
  const auto moved =
      MoveKeyToCardInteractive(this, ring_channel, key, subkey_index, serial);
  if (self.isNull()) return;
  busy_ = false;

  if (moved) fetch_smart_card_info(serial);
}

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

  // On the GPG runner: the card asks for the Admin PIN through pinentry, and
  // the whole application stopped meanwhile.
  auto result = std::make_shared<std::tuple<GpgError, QString>>(
      GPG_ERR_NO_ERROR, QString{});
  GFError ran;
  if (!run_card_command(
          tr("Modify Card Attribute"),
          [=](int channel) {
            *result = GpgSmartCardManager::GetInstance(channel).ModifyAttr(
                attr, value);
          },
          &ran)) {
    return;
  }
  if (!ran.Ok()) {
    RaiseFailureMessageBox(this, ran);
    return;
  }

  const auto& [err, status] = *result;
  if (err != GPG_ERR_NO_ERROR) {
    LOG_D() << "SCD SETATTR command failed for attr:" << attr
            << ", err:" << CheckGpgError(err);
    RaiseFailureMessageBox(this, err, status);
    return;
  }
  QMessageBox::information(this, tr("Success"),
                           tr("Attribute operation completed successfully."));
  fetch_smart_card_info(ui_->currentCardComboBox->currentText());
}

void SmartCardControllerDialog::modify_key_pin(const QString& pinref) {
  // On the GPG runner: SCD PASSWD returns only once pinentry has asked for
  // the old code and the new one twice, and the whole application stopped
  // meanwhile.
  auto result = std::make_shared<std::tuple<GpgError, QString>>(
      GPG_ERR_NO_ERROR, QString{});
  GFError ran;
  if (!run_card_command(
          tr("Access Codes"),
          [=](int channel) {
            *result =
                GpgSmartCardManager::GetInstance(channel).ModifyPin(pinref);
          },
          &ran)) {
    return;
  }
  if (!ran.Ok()) {
    RaiseFailureMessageBox(this, ran);
    return;
  }

  const auto& [err, status] = *result;
  if (err != GPG_ERR_NO_ERROR) {
    RaiseFailureMessageBox(this, err, status);
    return;
  }

  QMessageBox::information(this, tr("Success"),
                           tr("PIN operation completed successfully."));
  fetch_smart_card_info(ui_->currentCardComboBox->currentText());
}

}  // namespace GpgFrontend::UI
