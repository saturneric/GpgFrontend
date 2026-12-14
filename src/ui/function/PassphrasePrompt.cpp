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

#include "ui/function/PassphrasePrompt.h"

#include "core/function/CoreSignalStation.h"
#include "core/function/openpgp/PassphraseService.h"
#include "core/model/GpgPassphraseContext.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/ModuleManager.h"
#include "ui/dialog/PassphraseDialog.h"

namespace GpgFrontend::UI {

namespace {

bool g_handler_installed = false;

void ShowPassphraseDialog(const QSharedPointer<GpgPassphraseContext>& c) {
  // Parent to the modal dialog on top when there is one -- typically the
  // (also modal) waiting dialog of a running operation. A sibling of it can
  // end up below it in Qt's modal stack and then refuses input, which reads
  // as a frozen prompt; a modal child always stays above.
  QWidget* parent_widget = QApplication::activeModalWidget();
  if (parent_widget == nullptr) parent_widget = QApplication::activeWindow();

  // On the heap, behind a guard: that waiting dialog deletes itself on close,
  // and it may be another operation's, which can finish while this prompt is
  // up. A parent deletes its children, and a prompt on this stack was then
  // destroyed a second time when exec() returned.
  QPointer<PassphraseDialog> const dialog =
      new PassphraseDialog(c, parent_widget);

  // Declining answers with nothing: an explicit cancellation, so the engine
  // reports that rather than a generic failure. So does a prompt that went
  // with its parent.
  std::optional<GFBuffer> answer;
  const auto result = dialog->exec();
  if (!dialog.isNull()) {
    if (result == QDialog::Accepted) answer = dialog->Passphrase();
    dialog->Clear();  // Clear the passphrase from memory as soon as possible
    delete dialog.data();
  }

  AnswerPassphraseRequest(c, answer);
}

}  // namespace

SerialPromptQueue::SerialPromptQueue(ShowFn show) : show_(std::move(show)) {}

void SerialPromptQueue::Request(
    const QSharedPointer<GpgPassphraseContext>& context) {
  waiting_.append(context);
  // The prompt shown now runs a modal loop, which delivers this request: it
  // waits, and the loop below shows it once that prompt closed.
  if (showing_) return;

  showing_ = true;
  while (!waiting_.isEmpty()) show_(waiting_.takeFirst());
  showing_ = false;
}

void SerialPromptQueue::Drop(
    const QSharedPointer<GpgPassphraseContext>& context) {
  waiting_.removeAll(context);
}

auto SerialPromptQueue::Waiting() const -> qsizetype { return waiting_.size(); }

void InstallPassphrasePromptHandler() {
  if (g_handler_installed) return;
  g_handler_installed = true;

  // One prompt at a time: the operations of a batch run at once.
  static SerialPromptQueue queue(ShowPassphraseDialog);

  QObject::connect(
      CoreSignalStation::GetInstance(),
      &CoreSignalStation::SignalNeedUserInputPassphrase,
      QApplication::instance(),
      [](const QSharedPointer<GpgPassphraseContext>& c) {
        if (!c) return;

        // The unit test runner shares this process and goes through
        // PreInitGpgFrontendUI(), so this handler is live there too. A test has
        // nobody to type into a modal prompt; leave the request unanswered
        // instead, and let a test that cares about passphrases answer it by
        // handling the same signal itself.
        if (Module::RetrieveRTValueTypedOrDefault<>(
                Module::kGRTCoreNamespace, Module::kCoreStateUnitTestMode, 0) ==
            1) {
          LOG_W() << "passphrase requested in unit test mode; no prompt shown";
          return;
        }

        queue.Request(c);
      });

  // A request the service gave up on while it waited is not shown later. One
  // already shown closes itself (PassphraseDialog).
  QObject::connect(
      CoreSignalStation::GetInstance(),
      &CoreSignalStation::SignalCloseUserInputPassphrase,
      QApplication::instance(),
      [](const QSharedPointer<GpgPassphraseContext>& c) { queue.Drop(c); });
}

auto PromptNewSymmetricPassphrase(int channel, const QString& info,
                                  QWidget* parent) -> std::optional<GFBuffer> {
  auto context = QSharedPointer<GpgPassphraseContext>::create(channel, nullptr);
  context->SetPassphraseInfo(info);
  context->SetAskForNew(true);
  context->SetShouldConfirm(true);

  PassphraseDialog dialog(context, parent);

  std::optional<GFBuffer> answer;
  if (dialog.exec() == QDialog::Accepted) answer = dialog.Passphrase();

  dialog.Clear();  // Clear the passphrase from memory as soon as possible
  if (answer && answer->Empty()) return std::nullopt;
  return answer;
}

}  // namespace GpgFrontend::UI
