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

#include "SettingsAdvanced.h"

#include <QStandardItemModel>

#include "core/GFCoreLog.h"
#include "core/function/GFBufferFactory.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/SystemSecretStore.h"
#include "core/profile/ProfileLoader.h"
#include "core/profile/ProfileSession.h"
#include "core/utils/CommonUtils.h"
#include "shell/present/SecurityDisplayNames.h"
#include "ui/dialog/AppKeyPinDialog.h"

namespace GpgFrontend::UI {

namespace {

/// The memory-hardening level at which weekly key rotation is on.
constexpr int kRotationSecureLevel = 3;

/// Ring buffer bounds, the same startup applies to every layer.
constexpr int kMinRingCapacity = SettingItems::kMinLogRingBufferCapacity;
constexpr int kMaxRingCapacity = SettingItems::kMaxLogRingBufferCapacity;

/**
 * @brief Make a tooltip word-wrap instead of rendering as one long line.
 *
 * Qt only wraps a tooltip it recognises as rich text, so the text is placed in
 * a paragraph. The markup is added here rather than inside tr() so translators
 * never have to carry it, and the text is escaped in case a translation
 * contains characters that would otherwise be read as markup.
 *
 * Line breaks are translated to markup as well, since rich text would collapse
 * them into single spaces and run separate paragraphs together. Escaping has to
 * happen first, or the breaks inserted here would themselves be escaped.
 *
 * @param text plain tooltip text
 * @return rich-text tooltip that wraps
 */
auto WrappingToolTip(const QString& text) -> QString {
  return u"<p>%1</p>"_s.arg(
      text.toHtmlEscaped().replace(QLatin1Char('\n'), "<br/>"_L1));
}

}  // namespace

AdvancedTab::AdvancedTab(QWidget* parent) : QWidget(parent) {
  env_locked_keys_ = qApp->property(kAppPropEnvLockedKeys).toStringList();

  auto* security_box = new QGroupBox(tr("Security"), this);
  auto* security_form = new QFormLayout(security_box);

  // Levels mirror what the core actually does: 1 wipes freed memory, 2 adds
  // locked pages, 3 additionally rotates the data-object keys every week. This
  // is memory and key hygiene only -- how the key file is protected at rest is
  // the separate control below.
  secure_level_combo_ = new QComboBox(security_box);
  // Tier names are shared with the status readout via SecureLevelDisplayName;
  // pair each with a brief note on what it adds, since the tier word alone does
  // not say what the level actually does. The notes are cumulative -- each
  // level keeps everything the ones below it do.
  const auto level_hint = [](int level) -> QString {
    switch (level) {
      case 1:
        return tr("wipe freed memory");
      case 2:
        return tr("also lock memory pages");
      case 3:
        return tr("also rotate keys weekly");
      default:
        return tr("no extra hardening");
    }
  };
  for (int level = 0; level <= 3; ++level) {
    secure_level_combo_->addItem(
        u"%1 (%2)"_s.arg(SecureLevelDisplayName(level), level_hint(level)),
        level);
  }
  secure_level_combo_->setToolTip(WrappingToolTip(
      tr("How aggressively the application protects your secrets. "
         "Higher levels cost some performance.")));
  security_form->addRow(tr("Secure Level:"), secure_level_combo_);

  // One at-rest protection, chosen from three mutually exclusive backends, with
  // an explicit default. This replaces the old keychain checkbox and the
  // never-selectable level-3 PIN item.
  protection_combo_ = new QComboBox(security_box);
  protection_combo_->addItem(tr("No extra protection (default)"),
                             AppKeyProtectionToString(AppKeyProtection::kNONE));
  protection_combo_->addItem(
      tr("System keychain"),
      AppKeyProtectionToString(AppKeyProtection::kKEYCHAIN));
  protection_combo_->addItem(tr("PIN at startup"),
                             AppKeyProtectionToString(AppKeyProtection::kPIN));
  protection_combo_->setToolTip(WrappingToolTip(
      tr("How the application key file is protected on disk. The system "
         "keychain keeps a secret on this computer and never asks you for a "
         "password; a PIN is asked for each time the application starts.")));

  change_pin_button_ = new QPushButton(tr("Change PIN…"), security_box);
  auto* protection_row = new QHBoxLayout();
  protection_row->setContentsMargins(0, 0, 0, 0);
  protection_row->addWidget(protection_combo_, 1);
  protection_row->addWidget(change_pin_button_);
  security_form->addRow(tr("Application Key Protection:"), protection_row);

  protection_advice_label_ = new QLabel(
      tr("Weekly key rotation offers little protection while the application "
         "key itself is stored unprotected on disk. Consider using the system "
         "keychain or a PIN."),
      security_box);
  protection_advice_label_->setWordWrap(true);
  protection_advice_label_->setVisible(false);
  security_form->addRow(protection_advice_label_);

  auto* diagnostics_box = new QGroupBox(tr("Diagnostics"), this);
  auto* diagnostics_form = new QFormLayout(diagnostics_box);

  log_level_combo_ = new QComboBox(diagnostics_box);
  // Trace is listed because it is now a level the command line can set. Left
  // out, SettingsAdvanced would find no matching item for a profile running at
  // trace and quietly write Debug back over it on the next save.
  log_level_combo_->addItem(tr("Trace"), static_cast<int>(GFLogLevel::kTRACE));
  log_level_combo_->addItem(tr("Debug"), static_cast<int>(GFLogLevel::kDEBUG));
  log_level_combo_->addItem(tr("Info"), static_cast<int>(GFLogLevel::kINFO));
  log_level_combo_->addItem(tr("Warning"),
                            static_cast<int>(GFLogLevel::kWARNING));
  log_level_combo_->addItem(tr("Error"),
                            static_cast<int>(GFLogLevel::kCRITICAL));
  log_level_combo_->addItem(tr("Fatal"), static_cast<int>(GFLogLevel::kFATAL));
  log_level_combo_->setToolTip(WrappingToolTip(
      tr("The least severe message that still gets written to the log. Trace "
         "is the most detailed and writes the most to disk; it adds detailed "
         "per-item output from modules that Debug leaves out.")));
  diagnostics_form->addRow(tr("Log Level:"), log_level_combo_);

  ring_capacity_spin_ = new QSpinBox(diagnostics_box);
  ring_capacity_spin_->setRange(kMinRingCapacity, kMaxRingCapacity);
  ring_capacity_spin_->setSuffix(tr(" entries"));
  ring_capacity_spin_->setToolTip(WrappingToolTip(
      tr("How many recent log messages are kept in memory for crash reports "
         "and the log viewer. Larger values use more memory.")));
  diagnostics_form->addRow(tr("Log Ring Buffer:"), ring_capacity_spin_);

  auto* restart_note = new QLabel(
      tr("These settings are read once while the application starts, so a "
         "change only takes effect after a restart."),
      this);
  restart_note->setWordWrap(true);

  env_notice_label_ = new QLabel(
      tr("Some settings on this page are fixed by this profile's deployment "
         "overrides, kept in its profile.json, and cannot be changed here. "
         "Edit that file to change them."),
      this);
  env_notice_label_->setWordWrap(true);
  env_notice_label_->setVisible(false);

  auto* layout = new QVBoxLayout(this);
  layout->addWidget(security_box);
  layout->addWidget(diagnostics_box);
  layout->addWidget(restart_note);
  layout->addWidget(env_notice_label_);
  layout->addStretch(1);
  setLayout(layout);

  SetSettings();

  // Only announce a restart when a value actually moved, so opening and closing
  // the dialog untouched never nags the user.
  const auto declare_restart = [this]() { emit SignalDeepRestartNeeded(); };
  connect(secure_level_combo_, &QComboBox::currentIndexChanged, this,
          declare_restart);
  connect(secure_level_combo_, &QComboBox::currentIndexChanged, this,
          [this]() { refresh_protection_advice(); });
  connect(protection_combo_, &QComboBox::currentIndexChanged, this,
          declare_restart);
  // The advice tracks the pending selection, but the Change PIN button does
  // not: it re-keys the key file as it is on disk right now, so it stays tied
  // to the applied protection (set in SetSettings and after a successful
  // transition). Enabling it just because "PIN" is selected but not yet applied
  // would offer to change a PIN that does not exist, and the current-PIN check
  // could never pass.
  connect(protection_combo_, &QComboBox::currentIndexChanged, this,
          [this]() { refresh_protection_advice(); });

  // Probe the store the moment the user picks the keychain, rather than letting
  // them restart only to find out it never worked. This is the first point at
  // which a probe, and any unlock prompt it triggers, is something they asked
  // for -- opening the dialog must never do it on its own.
  connect(protection_combo_, &QComboBox::activated, this,
          [this](int index) {
            const auto chosen = AppKeyProtectionFromString(
                protection_combo_->itemData(index).toString());
            if (chosen != AppKeyProtection::kKEYCHAIN) return;

            auto* store = GetSystemSecretStore();
            if (store != nullptr && store->IsAvailable()) return;

            QMessageBox box(
                QMessageBox::Warning, tr("System Keychain Unavailable"),
                tr("The system credential store could not be used, so the "
                   "application key cannot be protected with it.") +
                    "\n" +
                    tr("On Linux this needs a running secret service, such as "
                       "GNOME Keyring or KWallet, and it must be unlocked."),
                QMessageBox::Ok, this);

            // Two different failures reach this point: no backend loaded at
            // all, or one that loaded and then refused the probe. The second is
            // the more confusing of the two -- the menu item was enabled -- so
            // it is the one that most needs the platform's own message.
            const auto detail = SystemSecretStoreReason();
            if (!detail.isEmpty()) box.setDetailedText(detail);

            box.exec();

            const auto none = protection_combo_->findData(
                AppKeyProtectionToString(AppKeyProtection::kNONE));
            if (none != -1) protection_combo_->setCurrentIndex(none);
          });

  // Leaving the rotation tier needs no warning: the keys earlier weeks wrote
  // with are loaded for reading whatever the level, so nothing saved while
  // rotation was on is lost by turning it off.

  connect(change_pin_button_, &QPushButton::clicked, this,
          [this]() { change_pin(); });
  connect(log_level_combo_, &QComboBox::currentIndexChanged, this,
          declare_restart);
  connect(ring_capacity_spin_, &QSpinBox::valueChanged, this, declare_restart);
}

auto AdvancedTab::lock_if_pinned(QWidget* widget, const QString& user_key)
    -> bool {
  if (!env_locked_keys_.contains(user_key)) return false;

  widget->setEnabled(false);
  widget->setToolTip(WrappingToolTip(
      tr("Fixed by this profile's profile.json and cannot be changed here.")));
  env_notice_label_->setVisible(true);
  return true;
}

void AdvancedTab::SetSettings() {
  // Read the resolved values off qApp rather than the settings store: those are
  // what the running process actually used, deployment overrides included.
  const auto secure_level = SecureLevelFromApp();
  const auto log_level = qApp->property(kAppPropLogLevel).toInt();
  const auto ring_capacity =
      qApp->property(kAppPropLogRingBufferCapacity).toInt();

  const auto select = [](QComboBox* combo, int value) {
    const auto index = combo->findData(value);
    if (index != -1) combo->setCurrentIndex(index);
  };

  // Loading what is already in effect is not a change: unblocked, a revert
  // announced a restart for values that had just been put back.
  const QSignalBlocker block_level(secure_level_combo_);
  const QSignalBlocker block_protection(protection_combo_);
  const QSignalBlocker block_log(log_level_combo_);
  const QSignalBlocker block_ring(ring_capacity_spin_);

  const auto protection = qApp->property(kAppPropAppKeyProtection).toString();
  const auto protection_index = protection_combo_->findData(protection);
  if (protection_index != -1) {
    protection_combo_->setCurrentIndex(protection_index);
  }

  select(secure_level_combo_, secure_level);
  select(log_level_combo_, log_level);
  ring_capacity_spin_->setValue(
      qBound(kMinRingCapacity,
             ring_capacity > 0 ? ring_capacity
                               : SettingItems::kLogRingBufferCapacity.Default(),
             kMaxRingCapacity));

  // What the controls showed, so ApplySettings() stores only what the user
  // moved. The resolved values include a `--log-level` given for this run and
  // defaults nobody chose; written back on an unrelated OK they would turn a
  // one-off flag into the profile's setting and freeze today's defaults.
  shown_secure_level_ = secure_level_combo_->currentData().toInt();
  shown_log_level_ = log_level_combo_->currentData().toInt();
  shown_ring_capacity_ = ring_capacity_spin_->value();

  change_pin_button_->setEnabled(AppKeyProtectionFromString(protection) ==
                                 AppKeyProtection::kPIN);

  configure_protection_items();
  refresh_protection_advice();

  lock_if_pinned(secure_level_combo_, SettingItems::kSecureLevel.key);
  lock_if_pinned(log_level_combo_, SettingItems::kLogLevel.key);
  lock_if_pinned(ring_capacity_spin_, SettingItems::kLogRingBufferCapacity.key);

  if (lock_if_pinned(protection_combo_, SettingItems::kAppKeyProtection.key)) {
    change_pin_button_->setEnabled(false);
  }
}

void AdvancedTab::configure_protection_items() {
  // Enable or disable individual items rather than the whole combo, so the
  // reason a mode is unavailable is attached to that mode. Portable mode allows
  // only "none" and "pin"; a keychain secret cannot follow the directory to
  // another computer.
  auto* model = qobject_cast<QStandardItemModel*>(protection_combo_->model());
  if (model == nullptr) return;

  const auto set_item = [&](AppKeyProtection mode, bool enabled,
                            const QString& reason) {
    const auto index =
        protection_combo_->findData(AppKeyProtectionToString(mode));
    if (index == -1) return;
    auto* item = model->item(index);
    item->setEnabled(enabled);
    item->setToolTip(enabled ? QString() : WrappingToolTip(reason));
  };

  const auto& profile = ProfileSession::Instance().Profile();

  // A packaged profile has exactly one secret, and it is not this tab's to
  // change: the passphrase that opens the file also protects the key inside
  // it, and the copy running here is deleted when the window closes. A PIN set
  // here would be forgotten at that point, and turning protection off would
  // leave the key plaintext in a folder that exists only because the file was
  // opened. Change it by exporting the profile again with a new passphrase.
  if (profile.Kind() == ProfileKind::kPACKAGED) {
    const auto reason =
        tr("This profile was opened from a file, and the passphrase that "
           "opens that file also protects its key. To change it, export the "
           "profile again with a new passphrase.");

    protection_combo_->setEnabled(false);
    protection_combo_->setToolTip(WrappingToolTip(reason));
    change_pin_button_->setEnabled(false);
    change_pin_button_->setToolTip(WrappingToolTip(reason));
    return;
  }

  // A temporary profile's key is made fresh, held only in memory and destroyed
  // with the window, so there is nothing on disk for any of these to protect.
  if (profile.Kind() == ProfileKind::kEPHEMERAL) {
    const auto reason =
        tr("This is a temporary profile. Its key is held in memory only and "
           "is destroyed when the window closes, so there is nothing to "
           "protect.");

    protection_combo_->setEnabled(false);
    protection_combo_->setToolTip(WrappingToolTip(reason));
    change_pin_button_->setEnabled(false);
    change_pin_button_->setToolTip(WrappingToolTip(reason));
    return;
  }

  if (!profile.AllowsSystemKeychain()) {
    // A packaged profile returned above, so this is the portable case.
    set_item(AppKeyProtection::kKEYCHAIN, false,
             tr("Not available in portable mode: a portable installation "
                "must not depend on secrets stored on one particular "
                "computer."));
  } else if (GetSystemSecretStore() == nullptr) {
    // A null check only, never IsAvailable(): probing writes to the store and
    // can raise an unlock prompt, which merely opening this dialog must not do.
    // A store that exists but is locked is caught when the user selects it.
    auto reason =
        tr("No system credential store is available on this computer. On "
           "Linux this needs a running secret service, such as GNOME "
           "Keyring or KWallet, and the libsecret client library "
           "(libsecret-1-0 on Debian and Ubuntu, libsecret on Fedora).");

    // The technical detail says which of those is actually missing. It is not
    // translated: it is a library name and the loader's own message, and it is
    // meant to be read back verbatim in a bug report.
    const auto detail = SystemSecretStoreUnavailableReason();
    if (!detail.isEmpty()) reason += "\n\n" + detail;

    set_item(AppKeyProtection::kKEYCHAIN, false, reason);
  } else {
    set_item(AppKeyProtection::kKEYCHAIN, true, {});
  }
}

void AdvancedTab::refresh_protection_advice() {
  const auto level = secure_level_combo_->currentData().toInt();
  const auto protection =
      AppKeyProtectionFromString(protection_combo_->currentData().toString());
  protection_advice_label_->setVisible(level >= kRotationSecureLevel &&
                                       protection == AppKeyProtection::kNONE);
}

void AdvancedTab::ApplySettings() {
  auto settings = GetSettings();

  // Never write back a value the deployment overrides own: storing it would
  // make the user setting disagree with what actually takes effect, and the
  // disagreement would only surface later, if the override were ever removed.
  const auto store = [this, &settings](const QString& user_key,
                                       const QVariant& value) {
    if (env_locked_keys_.contains(user_key)) return;
    settings.setValue(user_key, value);
  };

  // Only what the user moved; see SetSettings().
  const auto store_changed = [&store](const QString& user_key, int value,
                                      int& shown) {
    if (value == shown) return;
    store(user_key, value);
    shown = value;
  };

  store_changed(SettingItems::kSecureLevel.key,
                secure_level_combo_->currentData().toInt(),
                shown_secure_level_);
  store_changed(SettingItems::kLogLevel.key,
                log_level_combo_->currentData().toInt(), shown_log_level_);
  store_changed(SettingItems::kLogRingBufferCapacity.key,
                ring_capacity_spin_->value(), shown_ring_capacity_);

  // Record the protection only once the key file actually carries it, so the
  // stored setting can never disagree with the file on disk -- and on disk at
  // once, not whenever the store gets round to it: the key file has already
  // changed, and a crash before the setting follows leaves the next start
  // asking for the wrong secret.
  if (apply_app_key_protection()) {
    store(SettingItems::kAppKeyProtection.key,
          protection_combo_->currentData().toString());
  }
  settings.sync();
}

auto AdvancedTab::apply_app_key_protection() -> bool {
  const auto to =
      AppKeyProtectionFromString(protection_combo_->currentData().toString());
  const auto from = ProfileLoader::AppKeyProtectionFromApp();
  if (to == from) return true;

  auto& mgr = ProfileSession::Instance().Keys();

  const auto revert = [this, from]() {
    const auto index =
        protection_combo_->findData(AppKeyProtectionToString(from));
    if (index != -1) {
      QSignalBlocker block(protection_combo_);
      protection_combo_->setCurrentIndex(index);
    }
    change_pin_button_->setEnabled(from == AppKeyProtection::kPIN);
    refresh_protection_advice();
  };

  // Leaving PIN protection needs the PIN, as changing it does: otherwise
  // anyone at an unlocked machine could strip the protection in two clicks.
  if (from == AppKeyProtection::kPIN) {
    // Not the startup wording: cancelling here does not quit.
    AppKeyPinDialog verify(AppKeyPinDialog::Mode::kUNLOCK,
                           AppKeyConfirmPinTexts(), this);
    bool verified = false;
    while (verify.exec() == QDialog::Accepted) {
      const auto stored = mgr.ReadStoredKey();
      if (stored &&
          ProfileSecureKeyManager::UnsealKey(verify.Pin(), {}, *stored)) {
        verified = true;
        break;
      }
      verify.SetErrorText(tr("The current PIN is not correct."));
      verify.Clear();
    }
    if (!verified) {
      revert();
      return false;
    }
  }

  GFBuffer pin;
  if (to == AppKeyProtection::kPIN) {
    AppKeyPinDialog dialog(AppKeyPinDialog::Mode::kSET, this);
    if (dialog.exec() != QDialog::Accepted) {
      revert();
      return false;
    }
    pin = dialog.Pin();
  }

  const auto result = ProfileSecureKeyManager::ChangeProtection(
      mgr.KeySink(), GetSystemSecretStore(), mgr.RootKey(), from, to, pin,
      ProfileLoader::CurrentWrapAccount());

  if (!result.Ok()) {
    if (result.status == AppKeyProtectionStatus::kSTORE_UNAVAILABLE) {
      QMessageBox::warning(
          this, tr("System Keychain Unavailable"),
          tr("The application key could not be protected with the system "
             "keychain, so it has been left exactly as it was."));
    } else {
      QMessageBox::critical(
          this, tr("Application Key Error"),
          tr("The application key could not be re-protected: %1.")
                  .arg(result.detail) +
              "\n" +
              tr("It has been left exactly as it was, so nothing has been "
                 "lost."));
    }
    revert();
    return false;
  }

  // Keep the resolved property honest: SetSettings() and the dialog's revert
  // path both read it, and it is what the file on disk now actually says.
  ProfileLoader::SetAppKeyProtectionInApp(to);
  change_pin_button_->setEnabled(to == AppKeyProtection::kPIN);
  return true;
}

void AdvancedTab::change_pin() {
  auto& mgr = ProfileSession::Instance().Keys();

  AppKeyPinDialog dialog(AppKeyPinDialog::Mode::kCHANGE, this);
  while (dialog.exec() == QDialog::Accepted) {
    // Verify the current PIN before re-keying, so someone at an unlocked
    // machine cannot silently change it.
    //
    // Read through the storage, not from KeyPath(): a packaged session holds
    // the secure area in memory, where the path is empty and reading it fails
    // for a reason that has nothing to do with the PIN -- which is what this
    // used to report, in a loop, to a user typing the right one.
    auto stored = mgr.ReadStoredKey();
    if (!stored ||
        !ProfileSecureKeyManager::UnsealKey(dialog.CurrentPin(), {}, *stored)) {
      dialog.SetErrorText(tr("The current PIN is not correct."));
      dialog.Clear();
      continue;
    }

    const auto result = ProfileSecureKeyManager::ChangeProtection(
        mgr.KeySink(), GetSystemSecretStore(), mgr.RootKey(),
        AppKeyProtection::kPIN, AppKeyProtection::kPIN, dialog.Pin(),
        ProfileLoader::CurrentWrapAccount());

    if (result.Ok()) {
      QMessageBox::information(this, tr("PIN Changed"),
                               tr("The application PIN has been changed."));
      return;
    }

    QMessageBox::critical(
        this, tr("Application Key Error"),
        tr("The PIN could not be changed: %1.").arg(result.detail) + "\n" +
            tr("It has been left exactly as it was, so nothing has been "
               "lost."));
    return;
  }
}

}  // namespace GpgFrontend::UI
