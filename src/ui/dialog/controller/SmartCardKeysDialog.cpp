/*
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

#include "SmartCardKeysDialog.h"

#include "core/function/openpgp/CardTransport.h"
#include "core/function/openpgp/SmartCardEngine.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "ui/UISignalStation.h"
#include "ui/function/GpgErrorMessageBox.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/UIStyle.h"

namespace GpgFrontend::UI {

namespace {

/// How often to look for a card while there is none, in milliseconds. One
/// that is there is not read again by itself: that would take it away from
/// other programs each time.
constexpr int kLookAgainMs = 3000;

enum KeyColumn { kColumnUse = 0, kColumnAlgorithm, kColumnKey, kColumnStatus };
constexpr int kKeyColumnCount = 4;

auto UseText(int slot) -> QString {
  switch (slot) {
    case 1:
      return SmartCardKeysDialog::tr("Sign");
    case 2:
      return SmartCardKeysDialog::tr("Decrypt");
    default:
      return SmartCardKeysDialog::tr("Authenticate");
  }
}

auto StateText(Shell::CardKeyState state) -> QString {
  switch (state) {
    case Shell::CardKeyState::kNOT_LINKED:
      return SmartCardKeysDialog::tr("Not linked");
    case Shell::CardKeyState::kLINKED:
      return SmartCardKeysDialog::tr("Linked");
    case Shell::CardKeyState::kOTHER_CARD:
      return SmartCardKeysDialog::tr("Linked to another card");
    case Shell::CardKeyState::kSECRET_HERE:
      return SmartCardKeysDialog::tr("Secret key on this computer");
    case Shell::CardKeyState::kNO_KEY:
      break;
  }
  return SmartCardKeysDialog::tr("No public key");
}

/// What to do next about the keys on a card, or nothing.
auto HintFor(const QList<Shell::CardKeyRow>& rows) -> QString {
  if (rows.isEmpty()) {
    return SmartCardKeysDialog::tr(
        "There are no keys on this card yet. They are put there with the "
        "GnuPG engine.");
  }
  if (Shell::CanLinkCard(rows)) {
    return SmartCardKeysDialog::tr(
        "Link the card to sign and decrypt with the keys on it.");
  }
  if (std::all_of(rows.begin(), rows.end(), [](const auto& row) {
        return row.state == Shell::CardKeyState::kNO_KEY;
      })) {
    return SmartCardKeysDialog::tr(
        "A card does not hold public keys. Import the public key first, then "
        "link the card.");
  }
  return {};
}

}  // namespace

SmartCardKeysDialog::SmartCardKeysDialog(QWidget* parent)
    : GeneralDialog("SmartCardKeysDialog", parent) {
  setWindowTitle(tr("Smart Cards"));
  resize(620, 420);

  auto* layout = new QVBoxLayout(this);
  layout->addLayout(CreateDialogHeader(
      u":/icons/smart-card.png"_s, tr("Smart Cards"),
      tr("The rPGP engine uses the keys on these cards."), this));

  // No card, or no reading it.
  notice_page_ = new QWidget(this);
  notice_page_->setObjectName(u"noCardPage"_s);
  auto* notice_layout = new QVBoxLayout(notice_page_);
  notice_title_ = new QLabel(notice_page_);
  notice_title_->setObjectName(u"noCardTitleLabel"_s);
  notice_title_->setAlignment(Qt::AlignCenter);
  auto title_font = notice_title_->font();
  title_font.setBold(true);
  title_font.setPointSizeF(font().pointSizeF() + 2);
  notice_title_->setFont(title_font);
  notice_text_ = new QLabel(notice_page_);
  notice_text_->setObjectName(u"noCardTextLabel"_s);
  notice_text_->setAlignment(Qt::AlignCenter);
  notice_text_->setWordWrap(true);
  SetLabelTextColor(notice_text_, MutedTextColor(palette()));
  notice_layout->addStretch();
  notice_layout->addWidget(notice_title_);
  notice_layout->addWidget(notice_text_);
  notice_layout->addStretch();

  card_page_ = new QWidget(this);
  card_page_->setObjectName(u"cardPage"_s);
  auto* card_layout = new QVBoxLayout(card_page_);
  card_layout->setContentsMargins(0, 0, 0, 0);
  card_box_ = new QComboBox(card_page_);
  card_box_->setObjectName(u"cardBox"_s);
  card_box_->setAccessibleName(tr("Smart card"));
  holder_label_ = new QLabel(card_page_);
  holder_label_->setObjectName(u"cardHolderLabel"_s);
  holder_label_->setTextFormat(Qt::PlainText);
  holder_label_->setFont(title_font);
  ident_label_ = new QLabel(card_page_);
  ident_label_->setObjectName(u"cardIdentLabel"_s);
  pin_label_ = new QLabel(card_page_);
  pin_label_->setObjectName(u"cardPinLabel"_s);
  url_label_ = new QLabel(card_page_);
  url_label_->setObjectName(u"cardUrlLabel"_s);
  for (auto* label : {ident_label_, url_label_}) {
    label->setTextFormat(Qt::PlainText);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse |
                                   Qt::TextSelectableByKeyboard);
    label->setWordWrap(true);
  }

  keys_table_ = new QTableWidget(0, kKeyColumnCount, card_page_);
  keys_table_->setObjectName(u"cardKeysTable"_s);
  keys_table_->setAccessibleName(tr("Keys on the card"));
  keys_table_->setHorizontalHeaderLabels(
      {tr("Use"), tr("Algorithm"), tr("Key"), tr("Status")});
  keys_table_->verticalHeader()->hide();
  keys_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  keys_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
  keys_table_->setSelectionMode(QAbstractItemView::SingleSelection);
  keys_table_->horizontalHeader()->setSectionResizeMode(
      QHeaderView::ResizeToContents);
  keys_table_->horizontalHeader()->setSectionResizeMode(kColumnKey,
                                                        QHeaderView::Stretch);
  UsePlainTableRows(keys_table_);
  keys_table_->setContextMenuPolicy(Qt::ActionsContextMenu);
  auto* copy_action = new QAction(tr("Copy Fingerprint"), keys_table_);
  connect(copy_action, &QAction::triggered, this, [this]() {
    const auto* item = keys_table_->item(keys_table_->currentRow(), kColumnUse);
    if (item == nullptr) return;
    QGuiApplication::clipboard()->setText(item->data(Qt::UserRole).toString());
  });
  keys_table_->addAction(copy_action);

  hint_label_ = new QLabel(card_page_);
  hint_label_->setObjectName(u"cardHintLabel"_s);
  hint_label_->setWordWrap(true);
  SetLabelTextColor(hint_label_, MutedTextColor(palette()));

  card_layout->addWidget(card_box_);
  card_layout->addWidget(holder_label_);
  card_layout->addWidget(ident_label_);
  card_layout->addWidget(pin_label_);
  card_layout->addWidget(url_label_);
  card_layout->addWidget(keys_table_, 1);
  card_layout->addWidget(hint_label_);

  pages_ = new QStackedWidget(this);
  pages_->setObjectName(u"detailStackedWidget"_s);
  pages_->addWidget(notice_page_);
  pages_->addWidget(card_page_);
  layout->addWidget(pages_, 1);

  auto* more_button = new QToolButton(this);
  more_button->setObjectName(u"overflowButton"_s);
  more_button->setText(u"⋯"_s);
  more_button->setToolTip(tr("More Actions"));
  more_button->setAccessibleName(tr("More Actions"));
  more_button->setPopupMode(QToolButton::InstantPopup);
  auto* more_menu = new QMenu(more_button);
  unlink_action_ = more_menu->addAction(tr("Unlink Card"), this,
                                        [this]() { unlink_selected(); });
  unlink_action_->setObjectName(u"unlinkAction"_s);
  if (CanChooseSmartCardEngine()) {
    more_menu->addSeparator();
    auto* use_gnupg =
        more_menu->addAction(tr("Use Smart Cards with GnuPG"), this,
                             [this]() { emit SignalUseGnuPG(); });
    use_gnupg->setObjectName(u"useGnuPGAction"_s);
  }
  more_button->setMenu(more_menu);

  refresh_button_ = new QPushButton(tr("Refresh"), this);
  refresh_button_->setObjectName(u"refreshButton"_s);
  link_button_ = new QPushButton(tr("Link Card"), this);
  link_button_->setObjectName(u"linkButton"_s);
  refresh_button_->setAutoDefault(false);
  link_button_->setDefault(true);
  auto* buttons = new QHBoxLayout();
  buttons->addWidget(more_button);
  buttons->addStretch();
  buttons->addWidget(refresh_button_);
  buttons->addWidget(link_button_);
  layout->addLayout(buttons);

  connect(card_box_, &QComboBox::currentIndexChanged, this,
          [this](int) { show_selected(); });
  connect(refresh_button_, &QPushButton::clicked, this,
          [this]() { refresh(false); });
  connect(link_button_, &QPushButton::clicked, this,
          [this]() { link_selected(); });

  timer_ = new QTimer(this);
  timer_->setInterval(kLookAgainMs);
  connect(timer_, &QTimer::timeout, this, [this]() {
    if (waiting_for_card_ && isActiveWindow()) refresh(true);
  });

  ShowCards({});
}

void SmartCardKeysDialog::showEvent(QShowEvent* event) {
  GeneralDialog::showEvent(event);
  if (timer_->isActive()) return;
  timer_->start();
  refresh(false);
}

void SmartCardKeysDialog::refresh(bool quiet) {
  if (reading_) return;

  const auto channels = Shell::SmartCardChannels();
  if (channels.isEmpty()) {
    cards_.clear();
    waiting_for_card_ = false;
    show_notice(tr("No Key Database for Smart Cards"),
                tr("Open a key database that uses the rPGP engine."));
    return;
  }

  reading_ = true;
  if (!quiet) {
    refresh_button_->setEnabled(false);
    show_notice(tr("Reading…"), tr("Leave the smart card in place."));
  }

  struct Answer {
    GFError err;
    QList<CardView> cards;
  };
  auto answer = std::make_shared<Answer>();
  const QPointer<SmartCardKeysDialog> self(this);
  RunGpgOperaAsync(
      channels.front(),
      [channels, answer](const DataObjectPtr&) -> GFError {
        auto& cards = SmartCardOperation::GetInstance(channels.front());
        QStringList serials;
        std::tie(answer->err, serials) = cards.List();
        for (const auto& serial : serials) {
          const auto [err, card] = cards.Read(serial);
          if (!err.Ok()) continue;
          answer->cards.append({card, Shell::DescribeCardKeys(card, channels)});
        }
        return {};
      },
      [self, answer](const GFError& err, const DataObjectPtr&) {
        if (self.isNull()) return;
        self->reading_ = false;
        self->refresh_button_->setEnabled(true);
        const auto& failure = err.Ok() ? answer->err : err;
        if (failure.Ok()) {
          self->ShowCards(answer->cards);
        } else {
          self->ShowFailure(failure);
        }
      },
      // Unnamed, as it looks again by itself: not counted among the
      // operations run.
      {}, {{OpenPGPEngine::kRPGP, u"0"_s}});
}

void SmartCardKeysDialog::ShowCards(const QList<CardView>& cards) {
  const auto shown = cards_.value(card_box_->currentIndex()).card.serial_number;
  cards_ = cards;
  waiting_for_card_ = cards.isEmpty();

  const QSignalBlocker blocker(card_box_);
  card_box_->clear();
  int current = 0;
  for (const auto& view : cards_) {
    if (view.card.serial_number == shown) current = card_box_->count();
    card_box_->addItem(CardIdent(view.card.serial_number));
  }
  card_box_->setCurrentIndex(cards_.isEmpty() ? -1 : current);
  card_box_->setVisible(cards_.size() > 1);

  if (cards_.isEmpty()) {
    const auto problem = CardTransportProblem();
    show_notice(tr("No Smart Card Found"),
                problem.isEmpty()
                    ? tr("Insert a smart card or plug in a security key.")
                    : problem);
    return;
  }
  show_selected();
}

void SmartCardKeysDialog::ShowFailure(const GFError& err) {
  cards_.clear();
  // It may have been read while it was put in, or another card comes.
  waiting_for_card_ = true;
  // Ended by the cancel of another operation: nothing is wrong with the card.
  if (err.Canceled()) return;
  show_notice(tr("The Smart Card Could Not Be Read"),
              DescribeGFError(err).second);
}

void SmartCardKeysDialog::show_notice(const QString& title,
                                      const QString& text) {
  notice_title_->setText(title);
  notice_text_->setText(text);
  pages_->setCurrentWidget(notice_page_);
  link_button_->setEnabled(false);
  unlink_action_->setEnabled(false);
}

void SmartCardKeysDialog::show_selected() {
  const auto index = card_box_->currentIndex();
  if (index < 0 || index >= cards_.size()) return;
  const auto& [card, rows] = cards_.at(index);

  holder_label_->setText(card.card_holder.isEmpty() ? tr("Unnamed Card")
                                                    : card.card_holder);
  const auto ident = CardIdent(card.serial_number);
  ident_label_->setText(card.manufacturer.isEmpty()
                            ? ident
                            : card.manufacturer + u" · "_s + ident);

  const auto tries = card.chv_retry.at(0);
  pin_label_->setVisible(tries >= 0);
  pin_label_->setText(tries == 0 ? tr("The PIN is blocked.")
                                 : tr("PIN tries left: %1").arg(tries));
  SetLabelTextColor(pin_label_, tries >= 0 && tries <= 1
                                    ? DangerColor(palette())
                                    : palette().color(QPalette::WindowText));

  const auto url = card.additional_card_infos.value(u"PUBKEY-URL"_s);
  url_label_->setVisible(!url.isEmpty());
  url_label_->setText(tr("Public key: %1").arg(url));

  fill_table(rows);
  const auto hint = HintFor(rows);
  hint_label_->setText(hint);
  hint_label_->setVisible(!hint.isEmpty());

  link_button_->setEnabled(Shell::CanLinkCard(rows));
  unlink_action_->setEnabled(Shell::CanUnlinkCard(rows));
  pages_->setCurrentWidget(card_page_);
}

void SmartCardKeysDialog::fill_table(const QList<Shell::CardKeyRow>& rows) {
  keys_table_->setRowCount(static_cast<int>(rows.size()));
  for (int i = 0; i < rows.size(); ++i) {
    const auto& row = rows.at(i);
    const bool known = row.state != Shell::CardKeyState::kNO_KEY;
    const auto fingerprint = BeautifyFingerprint(row.fingerprint);

    auto* use = new QTableWidgetItem(UseText(row.slot));
    use->setData(Qt::UserRole, row.fingerprint);
    auto* algorithm = new QTableWidgetItem(row.algorithm);
    auto* key = new QTableWidgetItem(known ? row.key_name : fingerprint);
    auto* status = new QTableWidgetItem(StateText(row.state));
    if (!known) SetItemTextTone(status, TextTone::kMUTED);

    auto tip = fingerprint;
    if (row.touch) {
      tip += u'\n' + tr("The card wants to be touched each time.");
    }
    keys_table_->setItem(i, kColumnUse, use);
    keys_table_->setItem(i, kColumnAlgorithm, algorithm);
    keys_table_->setItem(i, kColumnKey, key);
    keys_table_->setItem(i, kColumnStatus, status);
    for (auto* item : {use, algorithm, key, status}) item->setToolTip(tip);
  }
}

void SmartCardKeysDialog::link_selected() {
  change_selected(tr("Linking"), [](const auto& card, const auto& channels) {
    return std::get<0>(Shell::LinkCard(card, channels));
  });
}

void SmartCardKeysDialog::unlink_selected() {
  change_selected(tr("Unlinking"), Shell::UnlinkCard);
}

void SmartCardKeysDialog::change_selected(
    const QString& title,
    const std::function<GFError(const GpgOpenPGPCard&, const QList<int>&)>&
        change) {
  const auto channels = Shell::SmartCardChannels();
  const auto index = card_box_->currentIndex();
  if (channels.isEmpty() || index < 0 || index >= cards_.size()) return;

  const auto card = cards_.at(index).card;
  const QPointer<SmartCardKeysDialog> self(this);
  const auto err = GpgOperaHelper::RunOffGuiThread(
      this, title, channels.front(),
      [change, card, channels]() -> GFError { return change(card, channels); });

  // Some of the keys may have changed all the same, and whether this window is
  // still there makes no difference to them.
  emit UISignalStation::GetInstance() -> SignalKeyDatabaseRefresh();
  if (self.isNull()) return;
  if (!err.Ok()) RaiseFailureMessageBox(this, err);
  if (!self.isNull()) refresh(false);
}

}  // namespace GpgFrontend::UI
