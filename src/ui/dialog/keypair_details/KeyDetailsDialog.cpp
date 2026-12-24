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

#include "KeyDetailsDialog.h"

#include "core/function/gpg/GpgAttributeHelper.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/GpgUtils.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/keypair_details/KeyPairDetailTab.h"
#include "ui/dialog/keypair_details/KeyPairNotesTab.h"
#include "ui/dialog/keypair_details/KeyPairOperaTab.h"
#include "ui/dialog/keypair_details/KeyPairPhotosTab.h"
#include "ui/dialog/keypair_details/KeyPairSubkeyTab.h"
#include "ui/dialog/keypair_details/KeyPairUIDTab.h"
#include "ui/function/KeyDatabaseDisplayNames.h"
#include "ui/function/KeyDatabaseRefresh.h"

namespace {
// Only a guard against a degenerate size hint: the tab pages themselves decide
// how big the dialog opens.
constexpr int kMinDialogWidth = 480;
constexpr int kMinDialogHeight = 400;

// Versioned: the slimmer pages make every size saved before them too big,
// and a saved size wins over the hint, so the old entries must not be read.
constexpr auto kDialogStateName = "KeyDetailsDialog.v2";
}  // namespace

namespace GpgFrontend::UI {

KeyDetailsDialog::KeyDetailsDialog(int channel, const GpgKeyPtr& key,
                                   QWidget* parent, KeyDetailsPage page)
    : GeneralDialog(kDialogStateName, parent),
      current_gpg_context_channel_(channel) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return current_gpg_context_channel_; },
      [this](int channel) {
        current_gpg_context_channel_ = channel;
        // Followed through a rename too, which keeps the id but not the name.
        update_title();
      });

  tab_widget_ = new QTabWidget();
  tab_widget_->addTab(
      new KeyPairDetailTab(current_gpg_context_channel_, key, tab_widget_),
      tr("KeyPair"));

  if (!key->IsRevoked()) {
    auto* uid_tab =
        new KeyPairUIDTab(current_gpg_context_channel_, key, tab_widget_);
    tab_widget_->addTab(uid_tab, tr("UIDs"));

    // Added after the UIDs once the photo attributes are read.
    load_photo_tab(key, uid_tab);

    tab_widget_->addTab(
        new KeyPairSubkeyTab(current_gpg_context_channel_, key, tab_widget_),
        tr("Keychain"));
    tab_widget_->addTab(
        new KeyPairOperaTab(current_gpg_context_channel_, key, tab_widget_),
        tr("Operations"));
  }

  // For a revoked key too: whose it was is still worth knowing.
  auto* notes_tab =
      new KeyPairNotesTab(current_gpg_context_channel_, key, tab_widget_);
  tab_widget_->addTab(notes_tab, tr("Notes"));
  if (page == KeyDetailsPage::kNOTES) tab_widget_->setCurrentWidget(notes_tab);

  QString m_key_id = key->ID();
  connect(UISignalStation::GetInstance(), &UISignalStation::SignalKeyRevoked,
          this, [this, m_key_id](const QString& key_id) {
            if (key_id == m_key_id) this->close();
          });

  auto* main_layout = new QVBoxLayout;
  main_layout->addWidget(tab_widget_);

#ifdef Q_OS_MACOS
  setAttribute(Qt::WA_LayoutUsesWidgetRect);
#endif

  this->setAttribute(Qt::WA_DeleteOnClose, true);
  this->setLayout(main_layout);
  update_title();
  this->setModal(true);

  // Commit the size before the native window is mapped. Relying on the size
  // hint alone maps the window smaller than the tab pages need, and the
  // correction lands after the first frame is already on screen. A saved
  // geometry still wins: GeneralDialog restores it right before the map.
  this->ensurePolished();
  main_layout->activate();
  this->resize(sizeHint().expandedTo(QSize(kMinDialogWidth, kMinDialogHeight)));

  this->show();
  this->raise();
  this->activateWindow();

  // Ready to type, without a click into the box first.
  if (page == KeyDetailsPage::kNOTES) notes_tab->setFocus();
}

void KeyDetailsDialog::load_photo_tab(const GpgKeyPtr& key, QWidget* after) {
  // Read on the GPG runner: it is a gpg run (--list-keys with the attribute
  // stream), which used to block the window from showing, and its nested
  // event loop ran in the middle of this dialog's constructor. GnuPG only:
  // another engine is told apart before anything is queued.
  const auto channel = current_gpg_context_channel_;
  const auto fpr = key->Fingerprint();
  auto attrs = std::make_shared<QList<GpgAttrInfo>>();
  const QPointer<KeyDetailsDialog> self(this);
  const QPointer<QWidget> anchor(after);
  RunGpgOperaAsync(
      channel,
      [=](const DataObjectPtr&) -> GFError {
        *attrs = GpgAttributeHelper::GetInstance(channel).GetAttributes(fpr);
        return {};
      },
      [=](const GFError& err, const DataObjectPtr&) {
        if (self.isNull() || anchor.isNull() || !err.Ok()) return;

        const auto has_photos = std::any_of(
            attrs->begin(), attrs->end(),
            [](const GpgAttrInfo& info) { return info.ext == "jpg"; });
        if (!has_photos) return;

        auto* tabs = self->tab_widget_;
        tabs->insertTab(tabs->indexOf(anchor) + 1,
                        new KeyPairPhotosTab(self->current_gpg_context_channel_,
                                             key, *attrs, tabs),
                        tr("Photo IDs"));
      },
      "key_photo_attributes",
      {{OpenPGPEngine::kGNUPG, kGpgMinimalSupportVersion}});
}

void KeyDetailsDialog::update_title() {
  const auto info = LookupChannelHandle(current_gpg_context_channel_);

  // A context built outside any Runtime (a test, say) has no name or id to
  // show, and the title is then just what the dialog is.
  if (info.name.isEmpty()) {
    setWindowTitle(tr("Key Details"));
    return;
  }

  setWindowTitle(QString("%1 (%2)")
                     .arg(tr("Key Details"))
                     .arg(KeyDatabaseDisplayName(info.database_id, info.name)));
}

}  // namespace GpgFrontend::UI
