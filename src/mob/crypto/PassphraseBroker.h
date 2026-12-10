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

#pragma once

#include <QtQml/qqmlregistration.h>

#include <QObject>
#include <QPointer>
#include <QSharedPointer>
#include <QTimer>
#include <QVariantMap>
#include <deque>
#include <memory>
#include <optional>
#include <vector>

#include "core/model/GFBuffer.h"
#include "crypto/OperationLog.h"

class QQmlEngine;
class QJSEngine;

namespace GpgFrontend {
class GpgPassphraseContext;
class SecureWindowScope;
}  // namespace GpgFrontend

namespace GpgFrontend::Mobile {

/**
 * @brief Answers the core's passphrase requests from the passphrase sheet.
 *
 * The mobile counterpart of the desktop's prompt handler: the core asks with
 * SignalNeedUserInputPassphrase, from the worker running the operation, and
 * blocks that worker until SignalUserInputPassphraseReady carries the same
 * request back. Here the request waits in a queue while the sheet is shown;
 * the interface thread never blocks. A request the core withdraws (its
 * requester timed out) leaves the queue unanswered.
 *
 * While a request is shown the window is kept out of screenshots and the
 * recent-apps preview (SecureWindowScope).
 *
 * Where the platform has a dialog of its own for a secret (Android), a plain
 * request is asked there rather than on the sheet: its field takes the
 * system's paste and password managers' autofill. A key whose passphrase the
 * person saved for biometric unlock is opened with a biometric check first;
 * "Unlock with biometrics next time" saves one, once the operation it
 * answered has succeeded with it. A saved passphrase whose operation fails as
 * a wrong passphrase is forgotten.
 */
class PassphraseBroker : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON

  /// {key, keyId, info, retry, askForNew, confirm, timeout (seconds, 0:
  /// none), operationId and operation (the OperationQueue's running one;
  /// 0 and empty when none runs), native (asked by the platform's dialog or
  /// a biometric check, not the sheet)}; empty when nothing is asked.
  Q_PROPERTY(QVariantMap current READ Current NOTIFY SignalCurrentChanged)

 public:
  // No default constructor: QML would make its own singleton (see
  // InteractionBridge).
  explicit PassphraseBroker(QObject* parent);
  ~PassphraseBroker() override;

  static void SetInstance(PassphraseBroker* instance);
  static auto create(QQmlEngine*, QJSEngine*) -> PassphraseBroker*;

  [[nodiscard]] auto Current() const -> QVariantMap;

  /// Answer the request on screen with @p passphrase.
  Q_INVOKABLE void submit(const QString& passphrase);

  /// Decline the request on screen; the operation ends as cancelled.
  Q_INVOKABLE void cancel();

  /// How many prompts the person has declined so far with cancel(), counted
  /// over every broker and never reset. Only a cancel() while a prompt is
  /// pending counts, also the one a prompt's own timeout makes: unanswered,
  /// it ends as cancelled, as an operation's prompt does. Prompts declined
  /// for the person (suspend, Close()) do not count.
  /// A caller compares the count before and after an engine call that only
  /// says "no" to tell a person's refusal from a failure.
  [[nodiscard]] static auto Declined() -> int;

  /// The application went to the background (@p suspended) or came back.
  /// Prompts are not declined for it: the person may have left to fetch the
  /// passphrase. What was typed is wiped; a prompt nobody answers ends at its
  /// timeout, wherever the application is.
  void SetSuspended(bool suspended);

  /// Why @p passphrase (typed again as @p confirmation when a new one is
  /// chosen) cannot be sent yet, in the desktop's words; empty when it can
  /// (Shell::CheckPassphraseEntry).
  [[nodiscard]] Q_INVOKABLE QString entryProblem(const QString& passphrase,
                                                 const QString& confirmation,
                                                 bool confirm) const;

  /// Decline every pending request.
  void CancelAll();

  /// Decline every pending request and every later one (quitting).
  void Close();

  /// The operation @p id ended in @p phase; @p reason is its report's
  /// (ResultPresenter's "reason"). Saves a passphrase it was to save, or
  /// forgets a saved one that turned out wrong.
  void OperationEnded(int id, OperationPhase phase, const QString& reason);

 signals:
  void SignalCurrentChanged();
  /// Whatever shows the passphrase being typed should clear it.
  void SignalWipeInput();
  /// Something to tell the person in passing (a snackbar).
  void SignalNotice(const QString& text);

 private:
  std::deque<QSharedPointer<GpgPassphraseContext>> pending_;
  std::unique_ptr<SecureWindowScope> secure_;
  bool suspended_ = false;
  /// The request on screen ends as cancelled at its timeout, as the desktop's
  /// prompt does -- before the core stops waiting and withdraws it, which
  /// would read as a failure rather than as nobody answering.
  QTimer* countdown_;
  QSharedPointer<GpgPassphraseContext> counting_for_;
  bool closed_ = false;

  /// How the request at the front is asked.
  enum class Showing : std::uint8_t { kNONE, kSHEET, kNATIVE, kBIOMETRIC };
  Showing showing_ = Showing::kNONE;
  /// The request the front's asking was set up for.
  QSharedPointer<GpgPassphraseContext> shown_for_;

  /// A passphrase taken from the vault, and the operation it answered.
  struct VaultAnswer {
    int operation = 0;
    QString entry;
  };
  std::vector<VaultAnswer> vault_answers_;

  /// A passphrase to save once the operation it answered has succeeded.
  struct PendingSave {
    int operation = 0;
    QString entry;
    QString key;  ///< whose, for the biometric check's words
    GFBuffer secret;
  };
  std::vector<PendingSave> pending_saves_;

  void on_need(const QSharedPointer<GpgPassphraseContext>& context);
  void on_close(const QSharedPointer<GpgPassphraseContext>& context);
  void answer_front(const std::optional<GFBuffer>& passphrase);
  void update_secure_window();

  /// Ask the request now at the front, if it is not asked yet.
  void present_front();
  /// Forget what was to be saved for @p operation that a new answer for
  /// @p entry shows did not work.
  void drop_superseded_saves(int operation, const QString& entry);
  /// Ask @p context by typing: the platform's dialog or the sheet.
  void ask_typed(const QSharedPointer<GpgPassphraseContext>& context,
                 const QString& error);
  /// Take away a dialog or a check still showing.
  void withdraw();
  /// The vault entry for @p context's key; empty when it may have none.
  [[nodiscard]] static auto entry_for(
      const QSharedPointer<GpgPassphraseContext>& context) -> QString;
};

}  // namespace GpgFrontend::Mobile
