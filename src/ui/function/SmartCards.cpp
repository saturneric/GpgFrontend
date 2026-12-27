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

#include "SmartCards.h"

#include "core/function/CoreSignalStation.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/openpgp/CardPromptService.h"
#include "core/function/openpgp/SmartCardEngine.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/ModuleManager.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/CommonUtils.h"
#include "ui/dialog/SmartCardPromptDialog.h"
#include "ui/dialog/controller/SmartCardKeysDialog.h"
#include "ui/function/GpgOperaHelper.h"
#if GF_ENGINE_GNUPG
#include "ui/dialog/controller/SmartCardControllerDialog.h"
#endif

namespace GpgFrontend::UI {

namespace {

/// The prompt shown now. It is one at a time, as one operation at a time uses
/// a card. Never one that was closed: that is deleted a moment later.
QPointer<SmartCardPromptDialog> g_prompt;

/// What is asked for now, kNONE once it is there or the user has answered.
CardPrompt g_asked = CardPrompt::kNONE;
QString g_asked_serial;

void ShowCardPrompt(CardPrompt prompt, const QString& serial);

auto NewPromptDialog() -> SmartCardPromptDialog* {
  // Over the modal dialog on top, as the passphrase prompt: beside it, it
  // would take no input.
  auto* parent = QApplication::activeModalWidget();
  if (parent == nullptr) parent = QApplication::activeWindow();
  auto* dialog = new SmartCardPromptDialog(parent);
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  QObject::connect(dialog, &QDialog::finished, dialog, [dialog]() {
    if (g_prompt != dialog) return;
    g_prompt.clear();
    g_asked = CardPrompt::kNONE;
  });
  // It goes with the dialog below it. The operation still waits then, so it is
  // asked again over what is left.
  QObject::connect(dialog, &QObject::destroyed, qApp, []() {
    QTimer::singleShot(0, qApp, []() {
      if (!g_prompt.isNull() || g_asked == CardPrompt::kNONE) return;
      ShowCardPrompt(g_asked, g_asked_serial);
    });
  });
  return dialog;
}

void ShowCardPrompt(CardPrompt prompt, const QString& serial) {
  if (!SmartCardPromptDialog::Asks(prompt)) {
    g_asked = CardPrompt::kNONE;
    const auto shown = std::exchange(g_prompt, nullptr);
    // Not through reject(), which would cancel what just went on.
    if (!shown.isNull()) shown->done(QDialog::Accepted);
    return;
  }
  g_asked = prompt;
  g_asked_serial = serial;
  if (g_prompt.isNull()) g_prompt = NewPromptDialog();
  g_prompt->SetPrompt(prompt, serial);
  g_prompt->show();
  g_prompt->raise();
  g_prompt->activateWindow();
}

}  // namespace

auto AreSmartCardsOffered() -> bool {
  return !IsRunningInSandBox() &&
         (GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG) ||
          GetGSS().IsEngineSupported(OpenPGPEngine::kRPGP));
}

void OpenSmartCards(QWidget* parent) {
#if GF_ENGINE_GNUPG
  if (SmartCardEngine() == OpenPGPEngine::kGNUPG) {
    (new SmartCardControllerDialog(parent))->exec();
    return;
  }
#endif
  auto* dialog = new SmartCardKeysDialog(parent);
  const QPointer<QWidget> owner(parent);
  QObject::connect(dialog, &SmartCardKeysDialog::SignalUseGnuPG, dialog,
                   [dialog, owner]() {
                     dialog->close();
                     UseSmartCardsWith(owner, OpenPGPEngine::kGNUPG);
                   });
  dialog->exec();
}

auto ApplySmartCardEngineChange(QWidget* parent) -> bool {
  auto applied = std::make_shared<bool>(false);
  const QPointer<QWidget> owner(parent);
  GpgOperaHelper::WaitForOpera(
      parent,
      QCoreApplication::translate("GpgFrontend::UI::SmartCards",
                                  "Restarting GnuPG"),
      [applied](const OperaWaitingHd& hd) {
        RunOperaAsync(
            [applied](const DataObjectPtr&) -> GFOperaStatus {
              *applied = ApplySmartCardEngine();
              return 0;
            },
            [hd](GFOperaStatus, const DataObjectPtr&) { hd(); },
            "apply_smart_card_engine");
      });
  if (!*applied) {
    QMessageBox::warning(
        owner,
        QCoreApplication::translate("GpgFrontend::UI::SmartCards",
                                    "Smart Cards"),
        QCoreApplication::translate(
            "GpgFrontend::UI::SmartCards",
            "GnuPG could not be restarted, so it may keep the smart card to "
            "itself until you restart GpgFrontend."));
  }
  return *applied;
}

void UseSmartCardsWith(QWidget* parent, OpenPGPEngine engine) {
  const QPointer<QWidget> owner(parent);
  // Once the window that asked for it is closed.
  QTimer::singleShot(0, qApp, [owner, engine]() {
    SetSmartCardEngine(engine);
    ApplySmartCardEngineChange(owner);
    OpenSmartCards(owner);
  });
}

void InstallSmartCardPromptHandler() {
  static bool installed = false;
  if (std::exchange(installed, true)) return;

  QObject::connect(
      CoreSignalStation::GetInstance(), &CoreSignalStation::SignalCardPrompt,
      QApplication::instance(),
      [](CardPrompt prompt, int /*channel*/, const QString& serial) {
        ShowCardPrompt(prompt, serial);
      });

  // The unit test runner shares this process, and has nobody to insert a
  // card: an operation that finds none ends there at once.
  CardPromptService::SetAnswered(
      Module::RetrieveRTValueTypedOrDefault<>(
          Module::kGRTCoreNamespace, Module::kCoreStateUnitTestMode, 0) != 1);
}

}  // namespace GpgFrontend::UI
