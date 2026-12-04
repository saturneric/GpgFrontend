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

#include "GpgOperaHelper.h"

#include "core/function/GFBufferFactory.h"
#include "core/function/openpgp/FileCryptoOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/result_analyse/GpgDecryptResultAnalyse.h"
#include "core/function/result_analyse/GpgEncryptResultAnalyse.h"
#include "core/function/result_analyse/GpgResultAnalyse.h"
#include "core/function/result_analyse/GpgSignResultAnalyse.h"
#include "core/function/result_analyse/GpgVerifyResultAnalyse.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgSignResult.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/GpgUtils.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/WaitingDialog.h"

namespace {

using HashCallback = std::function<void(const QString&)>;

// Crypto operations that complete quickly should not flash a waiting dialog.
// Defer presenting the dialog until the operation has been running this long.
constexpr int kWaitingDialogShowDelayMs = 200;  // 200 ms

// When the dialog is due but another application currently holds focus, poll at
// this interval until focus returns before presenting it (see below).
constexpr int kWaitingDialogFocusRecheckMs = 150;  // 150 ms

// True when a modal dialog other than `dialog` (and other than the context the
// waiting dialog is meant to cover) is currently on top. The waiting dialog's
// parent window, and any ancestor of it, are the expected modal context the
// progress window should appear over; a *different* modal dialog is something
// the operation popped up mid-flight that needs the user's input — the
// passphrase prompt, or a module's own input dialog (e.g. one asking for
// message headers). Presenting the (also modal) waiting
// window now would stack above it and block its input.
auto ForeignModalDialogIsActive(GpgFrontend::UI::WaitingDialog* dialog)
    -> bool {
  auto* active_modal = QApplication::activeModalWidget();
  if (active_modal == nullptr || active_modal == dialog) return false;

  auto* parent = dialog->parentWidget();
  if (parent == nullptr) return true;

  return active_modal != parent->window() &&
         !active_modal->isAncestorOf(parent);
}

// Create a single-shot timer (owned by the dialog) that shows the dialog only
// after kWaitingDialogShowDelayMs has elapsed. If the operation finishes first,
// the caller stops the timer and the dialog is never shown.
//
// Two conditions defer the show (re-checked shortly after):
//   1. Another application holds focus: mapping the modal waiting window then
//      makes the window manager switch focus to GpgFrontend, interrupting
//      passphrase entry in GnuPG's external pinentry (a separate process).
//      QApplication::activeWindow() is null exactly when no GpgFrontend window
//      is active, i.e. another app (pinentry) owns focus.
//   2. A foreign modal dialog is up (passphrase prompt, a module's input dialog
//      such as a message header editor): the waiting window would stack above
//      it and block its input. See ForeignModalDialogIsActive().
auto StartDeferredShowTimer(GpgFrontend::UI::WaitingDialog* dialog) -> QTimer* {
  auto* timer = new QTimer(dialog);
  timer->setSingleShot(true);
  QObject::connect(timer, &QTimer::timeout, dialog, [dialog, timer]() {
    if (QApplication::activeWindow() == nullptr ||
        ForeignModalDialogIsActive(dialog)) {
      timer->start(kWaitingDialogFocusRecheckMs);
      return;
    }
    dialog->show();
  });
  timer->start(kWaitingDialogShowDelayMs);
  return timer;
}

// Progress state of a running batch. Heap-owned and shared with every
// completion handler on purpose: the waiting dialog is cancelable, so
// WaitForMultipleOperas can return while operations are still queued, and those
// handlers must not write into a stack frame that is already gone.
struct BatchProgress {
  explicit BatchProgress(qsizetype total_count)
      : total(total_count), remaining(total_count) {}

  const qsizetype total;
  qsizetype remaining;

  // Set once the batch has stopped being waited on — after a cancellation
  // there can still be queued operations that were never started, and starting
  // them would write into output paths the caller has already cleaned up.
  bool abandoned = false;
};

// Nested batches are not supported: the outer one is still driving a nested
// event loop, and the two sets of per-file callbacks would interleave. The
// waiting dialog is modal, but it is only presented after a delay, so the main
// window stays clickable in the meantime.
bool batch_in_progress = false;

class BatchInProgressMarker {
 public:
  BatchInProgressMarker() { batch_in_progress = true; }
  ~BatchInProgressMarker() { batch_in_progress = false; }

  BatchInProgressMarker(const BatchInProgressMarker&) = delete;
  auto operator=(const BatchInProgressMarker&)
      -> BatchInProgressMarker& = delete;
};

void StartFileHashComputation(const QString& path, HashCallback callback) {
  auto hash_holder = GpgFrontend::SecureCreateSharedObject<QString>();
  GpgFrontend::Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(GpgFrontend::Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(
          u"ComputeFileSha256"_s,
          [path, hash_holder](const GpgFrontend::DataObjectPtr&) -> int {
            QFile file(path);
            if (!file.open(QIODevice::ReadOnly)) return 0;

            constexpr auto kBufferSize = static_cast<const qint64>(64 * 1024);
            const auto result = GpgFrontend::GFBufferFactory::ToSha256(
                [&file](const GpgFrontend::GFBufferFactory::Sha256Chunk& update)
                    -> void {
                  while (!file.atEnd()) {
                    const QByteArray chunk = file.read(kBufferSize);
                    if (chunk.isEmpty()) break;
                    update(chunk.constData(),
                           static_cast<size_t>(chunk.size()));
                  }
                });

            if (result) *hash_holder = result->ConvertToQByteArray().toHex();
            return 0;
          },
          [hash_holder, callback = std::move(callback)](
              int, const GpgFrontend::DataObjectPtr&) {
            if (callback) callback(*hash_holder);
          },
          nullptr);
}

}  // namespace

namespace GpgFrontend::UI {

auto MakeAbortedOpInfo(
    GpgOperation scope, GpgError err, const QString& engine,
    const QList<QPair<GpgOperation, QString>>& engine_details)
    -> GpgOpResultInfo {
  GpgOpResultInfo info;
  info.status = -1;
  info.op = scope;
  info.operation = GpgOperationName(scope);
  info.engine = engine;

  GpgOpStageError e;
  e.scope = scope;
  e.engineDetails = engine_details;

  const auto code = gpg_err_code(err);
  if (code == GPG_ERR_USER_1) {
    // GpgFrontend's own marker for a task that failed before the engine
    // answered: the code is kept, but it is not the engine's message.
    e.origin = GpgErrorOrigin::kAPPLICATION;
    e.code = code;
    e.codeText = QCoreApplication::translate(
        "GpgFrontend::UI::GpgOperaHelper",
        "The operation stopped before the engine returned a result.");
  } else if (code != GPG_ERR_NO_ERROR) {
    e.origin = GpgErrorOrigin::kENGINE;
    e.code = code;
    e.codeText = DescribeGpgErrCode(err).second;
  } else {
    // No code at all, and no usable result: nothing the engine said explains
    // it, so this is recorded as GpgFrontend's own finding.
    e.origin = GpgErrorOrigin::kAPPLICATION;
    e.code = GPG_ERR_GENERAL;
    e.codeText =
        QCoreApplication::translate("GpgFrontend::UI::GpgOperaHelper",
                                    "The engine returned no usable result.");
  }
  info.stageErrors.append(e);

  // The headings keep the context they were always translated in; each is
  // spelled out in full, which is all lupdate can read.
  if (code == GPG_ERR_NOT_SUPPORTED) {
    info.report =
        "# " + QCoreApplication::translate("GpgFrontend::UI::GpgOperaHelper",
                                           "Operation Not Supported");
  } else if (code == GPG_ERR_CANCELED) {
    info.report =
        "# " + QCoreApplication::translate("GpgFrontend::UI::GpgOperaHelper",
                                           "Operation Cancelled");
  } else {
    info.report =
        "# " + QCoreApplication::translate("GpgFrontend::UI::GpgOperaHelper",
                                           "Critical Error");
  }
  return info;
}

namespace {

/**
 * @brief Keeps the window that started an operation from acting while it runs.
 *
 * The waiting dialog is modal, but only once it is shown: not for its first
 * moments, and never while an external pinentry holds focus. Until then the
 * initiating window took clicks and could be closed, so a second Finish made
 * a second key, and a closed dialog was deleted under the nested loop still
 * running inside it. Input and close requests to that window, or to a window
 * containing it, are swallowed; other windows, a passphrase prompt among them,
 * are untouched.
 */
class InitiatorBusyGuard : public QObject {
 public:
  explicit InitiatorBusyGuard(QWidget* initiator)
      : window_(initiator != nullptr ? initiator->window() : nullptr) {
    if (window_ != nullptr) qApp->installEventFilter(this);
  }
  ~InitiatorBusyGuard() override {
    if (window_ != nullptr) qApp->removeEventFilter(this);
  }

  InitiatorBusyGuard(const InitiatorBusyGuard&) = delete;
  auto operator=(const InitiatorBusyGuard&) -> InitiatorBusyGuard& = delete;

 protected:
  auto eventFilter(QObject* watched, QEvent* event) -> bool override {
    if (window_.isNull() || !watched->isWidgetType()) return false;
    auto* widget = static_cast<QWidget*>(watched);

    switch (event->type()) {
      case QEvent::Close:
        if (widget->isWindow() &&
            (widget == window_ || widget->isAncestorOf(window_))) {
          event->ignore();
          return true;
        }
        return false;
      case QEvent::MouseButtonPress:
      case QEvent::MouseButtonRelease:
      case QEvent::MouseButtonDblClick:
      case QEvent::KeyPress:
      case QEvent::KeyRelease:
      case QEvent::ShortcutOverride:
      case QEvent::Shortcut:
      case QEvent::Wheel:
        return widget->window() == window_;
      default:
        return false;
    }
  }

 private:
  QPointer<QWidget> window_;
};

}  // namespace

auto OperaStartContext(QWidget* parent) -> QObject* {
  return parent != nullptr ? static_cast<QObject*>(parent)
                           : static_cast<QObject*>(qApp);
}

void GpgOperaHelper::BuildOperas(
    const QSharedPointer<GpgOperaContextBasement>& base, int category,
    int channel, const GpgOperaFactory& f) {
  assert(base != nullptr);

  auto context = GetGpgOperaContextFromBasement(base, category);
  if (context == nullptr) return;

  if (!context->paths.isEmpty()) {
    assert(context->paths.size() == context->o_paths.size());

    for (int i = 0; i < context->paths.size(); i++) {
      context->base->operas.push_back(f(context, channel, i));
    }
  }

  if (!context->buffers.isEmpty()) {
    for (int i = 0; i < context->buffers.size(); i++) {
      context->base->operas.push_back(f(context, channel, i));
    }
  }
}

template <typename AnalyseType>
void HandleExtraLogicIfNeeded(const QSharedPointer<GpgOperaContext>&,
                              const AnalyseType&, GpgOpResultInfo&) {}

template <>
void HandleExtraLogicIfNeeded<GpgVerifyResultAnalyse>(
    const QSharedPointer<GpgOperaContext>& context,
    const GpgVerifyResultAnalyse& analyse, GpgOpResultInfo&) {
  context->base->unknown_fprs.append(analyse.GetUnknownSignatures());
}

template <>
void HandleExtraLogicIfNeeded<GpgEncryptResultAnalyse>(
    const QSharedPointer<GpgOperaContext>& context,
    const GpgEncryptResultAnalyse& analyse, GpgOpResultInfo& info) {
  // No keys: encrypted to a passphrase, not to recipients. The analyser
  // cannot tell (a GnuPG result names no recipients either), so the summary
  // it wrote is put right here.
  if (context->base->keys.isEmpty()) {
    if (info.status > 0) {
      info.description = QCoreApplication::translate(
          "GpgFrontend::GpgEncryptResultAnalyse",
          "Your data has been encrypted with a passphrase. Anyone who has "
          "the passphrase can decrypt and read it.");
    }
    return;
  }

  // Nothing was encrypted to anyone.
  if (info.status < 0) return;

  // Resolve an encryption (sub)key ID back to a recipient UID and the matching
  // (sub)key fingerprint among the selected recipient keys.
  auto resolve = [&](const QString& key_id, QString& uid, QString& fpr) {
    for (const auto& key : context->base->keys) {
      auto gpg_key = qSharedPointerDynamicCast<GpgKey>(key);
      if (gpg_key == nullptr) continue;
      for (const auto& sub : gpg_key->SubKeys()) {
        if (sub.ID().compare(key_id, Qt::CaseInsensitive) == 0) {
          uid = gpg_key->UID();
          fpr = sub.Fingerprint();
          return;
        }
      }
      if (gpg_key->ID().compare(key_id, Qt::CaseInsensitive) == 0) {
        uid = gpg_key->UID();
        fpr = gpg_key->Fingerprint();
        return;
      }
    }
  };

  // The rPGP engine reports the subkeys it actually encrypted to; show them
  // verbatim so the key ID and algorithm match the produced ciphertext.
  const auto engine_recipients = analyse.GetResult().Recipients();
  if (!engine_recipients.isEmpty()) {
    for (const auto& er : engine_recipients) {
      GpgRecipientInfo ri;
      ri.keyId = er.keyid;
      ri.pubkeyAlgo = er.pubkey_algo;
      ri.keyFound = true;
      resolve(er.keyid, ri.uid, ri.fingerprint);
      info.recipients.append(ri);
    }
    return;
  }

  // The GnuPG engine does not report which subkey was used, so we cannot show
  // the real encryption-subkey algorithm. Fall back to the primary key and mark
  // the algorithm so the UI does not present it as the subkey actually used.
  // A key the engine rejected received nothing: it is not a recipient.
  auto result = analyse.GetResult();
  const auto invalid = result.InvalidRecipients();
  const auto rejected = [&invalid](const GpgAbstractKeyPtr& key) {
    return std::any_of(invalid.cbegin(), invalid.cend(), [&key](const auto& r) {
      const auto& id = std::get<0>(r);
      if (id.isEmpty()) return false;
      // An engine names it by fingerprint or by key ID.
      return key->Fingerprint().compare(id, Qt::CaseInsensitive) == 0 ||
             key->Fingerprint().endsWith(id, Qt::CaseInsensitive) ||
             key->ID().compare(id, Qt::CaseInsensitive) == 0;
    });
  };
  for (const auto& key : context->base->keys) {
    if (key == nullptr || rejected(key)) continue;
    GpgRecipientInfo ri;
    ri.uid = key->UID();
    ri.fingerprint = key->Fingerprint();
    ri.keyId = key->ID();
    ri.pubkeyAlgo = key->PublicKeyAlgo();
    ri.keyFound = true;
    ri.algoIsPrimaryKey = qSharedPointerDynamicCast<GpgKey>(key) != nullptr;
    info.recipients.append(ri);
  }
}

template <typename ResultType, typename AnalyseType, typename OperaFunc>
auto GpgOperaHelper::BuildSimpleGpgFileOperasHelper(
    QSharedPointer<GpgOperaContext>& context, int channel, int index,
    OperaFunc opera_func) -> OperaWaitingCb {
  const auto& path = context->paths[index];
  const auto& o_path = context->o_paths[index];
  // Held by raw reference and written from the completion callback, which can
  // run after WaitForMultipleOperas returns (the waiting dialog is cancelable).
  // What keeps it valid is the strong context->base the callback captures, so
  // that reference must stay strong — making it weak would turn a cancelled
  // operation into a write into freed secure memory.
  auto& opera_results = context->base->opera_results;

  auto input_hash = SecureCreateSharedObject<QString>();

  // Start hash computation with callback
  StartFileHashComputation(
      path, [input_hash](const QString& hash) { *input_hash = hash; });

  return [=, &opera_results](const OperaWaitingHd& op_hd) {
    opera_func(
        path, o_path,
        [=, &opera_results](GpgError err, const DataObjectPtr& data_obj) {
          op_hd();

          // Stopped before it could be analysed: cancelled, not supported, or
          // no usable result. The error is kept as recorded either way.
          if (CheckGpgError(err) == GPG_ERR_NOT_SUPPORTED ||
              CheckGpgError(err) == GPG_ERR_CANCELED ||
              CheckGpgError(err) == GPG_ERR_USER_1 || data_obj == nullptr ||
              !data_obj->Check<ResultType>()) {
            // Named like a finished one: a verify of a combined file has its
            // input in o_path, and the report listed it with no name.
            const auto& source = path.isEmpty() ? o_path : path;
            QList<QPair<GpgOperation, QString>> details;
            if (data_obj != nullptr && data_obj->Check<ResultType>()) {
              auto result = ExtractParams<ResultType>(data_obj, 0);
              if (!result.ErrorDetail().isEmpty()) {
                details.append({AnalyseType::kOperation, result.ErrorDetail()});
              }
            }
            auto aborted = GpgOperaResult{
                MakeAbortedOpInfo(AnalyseType::kOperation, err,
                                  DescribeOpenPGPEngine(channel), details),
                QFileInfo(source).fileName()};
            aborted.input_index = index;
            aborted.source_path = source;
            aborted.staged_output_path = o_path;
            opera_results.append(aborted);
            return;
          }

          auto result = ExtractParams<ResultType>(data_obj, 0);
          auto result_analyse = AnalyseType(channel, err, result);
          result_analyse.Analyse();

          auto opera_result = GpgOperaResult{
              result_analyse.GetOpInfo(),
              QFileInfo(path.isEmpty() ? o_path : path).fileName()};
          opera_result.op_info.inputHash = *input_hash;
          opera_result.input_index = index;
          opera_result.source_path = path.isEmpty() ? o_path : path;
          opera_result.staged_output_path = o_path;
          HandleExtraLogicIfNeeded<AnalyseType>(context, result_analyse,
                                                opera_result.op_info);

          opera_results.append(opera_result);
        });
  };
}

template <typename ResultTypeA, typename AnalyseTypeA, typename ResultTypeB,
          typename AnalyseTypeB, typename OperaFunc>
auto GpgOperaHelper::BuildComplexGpgFileOperasHelper(
    QSharedPointer<GpgOperaContext>& context, int channel, int index,
    OperaFunc opera_func) -> OperaWaitingCb {
  const auto& path = context->paths[index];
  const auto& o_path = context->o_paths[index];
  // Held by raw reference and written from the completion callback, which can
  // run after WaitForMultipleOperas returns (the waiting dialog is cancelable).
  // What keeps it valid is the strong context->base the callback captures, so
  // that reference must stay strong — making it weak would turn a cancelled
  // operation into a write into freed secure memory.
  auto& opera_results = context->base->opera_results;

  auto input_hash = SecureCreateSharedObject<QString>();

  // Start hash computation with callback
  StartFileHashComputation(
      path, [input_hash](const QString& hash) { *input_hash = hash; });

  return [=, &opera_results](const OperaWaitingHd& op_hd) {
    opera_func(
        path, o_path,
        [=, &opera_results](GpgError err, const DataObjectPtr& data_obj) {
          op_hd();

          // Stopped before it could be analysed: cancelled, not supported, or
          // no usable result. The error is kept as recorded either way.
          if (CheckGpgError(err) == GPG_ERR_NOT_SUPPORTED ||
              CheckGpgError(err) == GPG_ERR_CANCELED ||
              CheckGpgError(err) == GPG_ERR_USER_1 || data_obj == nullptr ||
              !data_obj->Check<ResultTypeA, ResultTypeB>()) {
            // Named like a finished one: a verify of a combined file has its
            // input in o_path, and the report listed it with no name.
            const auto& source = path.isEmpty() ? o_path : path;
            QList<QPair<GpgOperation, QString>> details;
            if (data_obj != nullptr &&
                data_obj->Check<ResultTypeA, ResultTypeB>()) {
              auto stage_a = ExtractParams<ResultTypeA>(data_obj, 0);
              auto stage_b = ExtractParams<ResultTypeB>(data_obj, 1);
              if (!stage_a.ErrorDetail().isEmpty()) {
                details.append(
                    {AnalyseTypeA::kOperation, stage_a.ErrorDetail()});
              }
              if (!stage_b.ErrorDetail().isEmpty()) {
                details.append(
                    {AnalyseTypeB::kOperation, stage_b.ErrorDetail()});
              }
            }
            auto aborted = GpgOperaResult{
                MakeAbortedOpInfo(
                    CombineGpgOperations(AnalyseTypeA::kOperation,
                                         AnalyseTypeB::kOperation),
                    err, DescribeOpenPGPEngine(channel), details),
                QFileInfo(source).fileName()};
            aborted.input_index = index;
            aborted.source_path = source;
            aborted.staged_output_path = o_path;
            opera_results.append(aborted);
            return;
          }

          auto result_1 = ExtractParams<ResultTypeA>(data_obj, 0);
          auto result_2 = ExtractParams<ResultTypeB>(data_obj, 1);

          auto result_analyse_1 = AnalyseTypeA(channel, err, result_1);
          result_analyse_1.Analyse();

          auto result_analyse_2 = AnalyseTypeB(channel, err, result_2);
          result_analyse_2.Analyse();

          auto info = result_analyse_1.GetOpInfo();
          HandleExtraLogicIfNeeded<AnalyseTypeA>(context, result_analyse_1,
                                                 info);
          info.Merge(result_analyse_2.GetOpInfo());
          HandleExtraLogicIfNeeded<AnalyseTypeB>(context, result_analyse_2,
                                                 info);
          info.inputHash = *input_hash;
          // Both analysers saw the one engine call's error; it is one failure
          // of the combined call, not one per stage.
          info.CollapseSharedCallError(
              gpg_err_code(err),
              CombineGpgOperations(AnalyseTypeA::kOperation,
                                   AnalyseTypeB::kOperation));

          auto opera_result = GpgOperaResult{
              std::move(info),
              QFileInfo(path.isEmpty() ? o_path : path).fileName()};
          opera_result.input_index = index;
          opera_result.source_path = path.isEmpty() ? o_path : path;
          opera_result.staged_output_path = o_path;
          opera_results.append(opera_result);
        });
  };
}

template <typename ResultType, typename AnalyseType, typename OperaFunc>
auto GpgOperaHelper::BuildSimpleGpgOperasHelper(
    QSharedPointer<GpgOperaContext>& context, int channel, int index,
    OperaFunc opera_func) -> OperaWaitingCb {
  const auto& buffer = context->buffers[index];
  // Held by raw reference and written from the completion callback, which can
  // run after WaitForMultipleOperas returns (the waiting dialog is cancelable).
  // What keeps it valid is the strong context->base the callback captures, so
  // that reference must stay strong — making it weak would turn a cancelled
  // operation into a write into freed secure memory.
  auto& opera_results = context->base->opera_results;

  const auto hash_result = GFBufferFactory::ToSha256(buffer);
  const QString input_hash =
      hash_result ? hash_result->ConvertToQByteArray().toHex() : QString();

  return [=, &opera_results](const OperaWaitingHd& op_hd) {
    opera_func(buffer, [=, &opera_results](GpgError err,
                                           const DataObjectPtr& data_obj) {
      // stop waiting
      op_hd();

      // Stopped before it could be analysed: cancelled, not supported, or no
      // usable result. The error is kept as recorded either way.
      if (CheckGpgError(err) == GPG_ERR_NOT_SUPPORTED ||
          CheckGpgError(err) == GPG_ERR_CANCELED ||
          CheckGpgError(err) == GPG_ERR_USER_1 || data_obj == nullptr ||
          !data_obj->Check<ResultType, GFBuffer>()) {
        QList<QPair<GpgOperation, QString>> details;
        if (data_obj != nullptr && data_obj->Check<ResultType, GFBuffer>()) {
          auto result = ExtractParams<ResultType>(data_obj, 0);
          if (!result.ErrorDetail().isEmpty()) {
            details.append({AnalyseType::kOperation, result.ErrorDetail()});
          }
        }
        auto aborted = GpgOperaResult{
            MakeAbortedOpInfo(AnalyseType::kOperation, err,
                              DescribeOpenPGPEngine(channel), details)};
        aborted.input_index = index;
        opera_results.append(aborted);
        return;
      }

      auto result = ExtractParams<ResultType>(data_obj, 0);

      auto result_analyse = AnalyseType(channel, err, result);
      result_analyse.Analyse();

      auto opera_result = GpgOperaResult{result_analyse.GetOpInfo()};
      opera_result.op_info.inputHash = input_hash;
      opera_result.input_index = index;
      HandleExtraLogicIfNeeded<AnalyseType>(context, result_analyse,
                                            opera_result.op_info);

      auto o_buffer = ExtractParams<GFBuffer>(data_obj, 1);
      opera_result.o_buffer = o_buffer;

      opera_results.append(opera_result);
    });
  };
}

template <typename ResultTypeA, typename AnalyseTypeA, typename ResultTypeB,
          typename AnalyseTypeB, typename OperaFunc>
auto GpgOperaHelper::BuildComplexGpgOperasHelper(
    QSharedPointer<GpgOperaContext>& context, int channel, int index,
    OperaFunc opera_func) -> OperaWaitingCb {
  const auto& buffer = context->buffers[index];
  // Held by raw reference and written from the completion callback, which can
  // run after WaitForMultipleOperas returns (the waiting dialog is cancelable).
  // What keeps it valid is the strong context->base the callback captures, so
  // that reference must stay strong — making it weak would turn a cancelled
  // operation into a write into freed secure memory.
  auto& opera_results = context->base->opera_results;

  const auto hash_result = GFBufferFactory::ToSha256(buffer);
  const QString input_hash =
      hash_result ? hash_result->ConvertToQByteArray().toHex() : QString();

  return [=, &opera_results](const OperaWaitingHd& op_hd) {
    opera_func(buffer, [=, &opera_results](GpgError err,
                                           const DataObjectPtr& data_obj) {
      // stop waiting
      op_hd();

      // Stopped before it could be analysed: cancelled, not supported, or no
      // usable result. The error is kept as recorded either way.
      if (CheckGpgError(err) == GPG_ERR_NOT_SUPPORTED ||
          CheckGpgError(err) == GPG_ERR_CANCELED ||
          CheckGpgError(err) == GPG_ERR_USER_1 || data_obj == nullptr ||
          !data_obj->Check<ResultTypeA, ResultTypeB, GFBuffer>()) {
        QList<QPair<GpgOperation, QString>> details;
        if (data_obj != nullptr &&
            data_obj->Check<ResultTypeA, ResultTypeB, GFBuffer>()) {
          auto stage_a = ExtractParams<ResultTypeA>(data_obj, 0);
          auto stage_b = ExtractParams<ResultTypeB>(data_obj, 1);
          if (!stage_a.ErrorDetail().isEmpty()) {
            details.append({AnalyseTypeA::kOperation, stage_a.ErrorDetail()});
          }
          if (!stage_b.ErrorDetail().isEmpty()) {
            details.append({AnalyseTypeB::kOperation, stage_b.ErrorDetail()});
          }
        }
        auto aborted = GpgOperaResult{
            MakeAbortedOpInfo(CombineGpgOperations(AnalyseTypeA::kOperation,
                                                   AnalyseTypeB::kOperation),
                              err, DescribeOpenPGPEngine(channel), details)};
        aborted.input_index = index;
        opera_results.append(aborted);
        return;
      }

      auto result_1 = ExtractParams<ResultTypeA>(data_obj, 0);
      auto result_2 = ExtractParams<ResultTypeB>(data_obj, 1);

      auto result_analyse_1 = AnalyseTypeA(channel, err, result_1);
      result_analyse_1.Analyse();

      auto result_analyse_2 = AnalyseTypeB(channel, err, result_2);
      result_analyse_2.Analyse();

      auto info = result_analyse_1.GetOpInfo();
      HandleExtraLogicIfNeeded<AnalyseTypeA>(context, result_analyse_1, info);
      info.Merge(result_analyse_2.GetOpInfo());
      HandleExtraLogicIfNeeded<AnalyseTypeB>(context, result_analyse_2, info);
      info.inputHash = input_hash;
      // Both analysers saw the one engine call's error; it is one failure of
      // the combined call, not one per stage.
      info.CollapseSharedCallError(
          gpg_err_code(err), CombineGpgOperations(AnalyseTypeA::kOperation,
                                                  AnalyseTypeB::kOperation));

      auto opera_result = GpgOperaResult{std::move(info)};
      opera_result.input_index = index;

      auto o_buffer = ExtractParams<GFBuffer>(data_obj, 2);
      opera_result.o_buffer = o_buffer;

      opera_results.append(opera_result);
    });
  };
}

template <typename EncryptFuncSymmetric, typename EncryptFuncKeys>
auto BuildOperasFileEncryptHelper(QSharedPointer<GpgOperaContext>& context,
                                  int channel, int index,
                                  EncryptFuncSymmetric encrypt_symmetric,
                                  EncryptFuncKeys encrypt_with_keys)
    -> OperaWaitingCb {
  if (context->base->keys.isEmpty()) {
    return GpgOperaHelper::BuildSimpleGpgFileOperasHelper<
        GpgEncryptResult, GpgEncryptResultAnalyse>(
        context, channel, index,
        [=](const QString& path, const QString& o_path, const auto& callback) {
          encrypt_symmetric(path, o_path, callback);
        });
  }

  return GpgOperaHelper::BuildSimpleGpgFileOperasHelper<
      GpgEncryptResult, GpgEncryptResultAnalyse>(
      context, channel, index,
      [=](const QString& path, const QString& o_path, const auto& callback) {
        encrypt_with_keys(path, o_path, callback);
      });
}

template <typename EncryptFuncSymmetric, typename EncryptFuncKeys>
auto BuildOperasEncryptHelper(QSharedPointer<GpgOperaContext>& context,
                              int channel, int index,
                              EncryptFuncSymmetric encrypt_symmetric,
                              EncryptFuncKeys encrypt_with_keys)
    -> OperaWaitingCb {
  if (context->base->keys.isEmpty()) {
    return GpgOperaHelper::BuildSimpleGpgOperasHelper<GpgEncryptResult,
                                                      GpgEncryptResultAnalyse>(
        context, channel, index,
        [=](const GFBuffer& buffer, const auto& callback) {
          encrypt_symmetric(buffer, callback);
        });
  }

  return GpgOperaHelper::BuildSimpleGpgOperasHelper<GpgEncryptResult,
                                                    GpgEncryptResultAnalyse>(
      context, channel, index,
      [=](const GFBuffer& buffer, const auto& callback) {
        encrypt_with_keys(buffer, callback);
      });
}

auto GpgOperaHelper::BuildOperasFileEncrypt(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildOperasFileEncryptHelper(
      context, channel, index,
      [context, channel](const QString& path, const QString& o_path,
                         const auto& callback) {
        FileCryptoOperation::GetInstance(channel).EncryptFileSymmetric(
            path, context->base->ascii, o_path,
            context->base->symmetric_passphrase, callback);
      },
      [context, channel](const QString& path, const QString& o_path,
                         const auto& callback) {
        FileCryptoOperation::GetInstance(channel).EncryptFile(
            context->base->keys, path, context->base->ascii, o_path, callback);
      });
}

auto GpgOperaHelper::BuildOperasDirectoryEncrypt(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildOperasFileEncryptHelper(
      context, channel, index,
      [context, channel](const QString& path, const QString& o_path,
                         const auto& callback) {
        FileCryptoOperation::GetInstance(channel).EncryptDirectorySymmetric(
            path, context->base->ascii, o_path,
            context->base->symmetric_passphrase, callback);
      },
      [context, channel](const QString& path, const QString& o_path,
                         const auto& callback) {
        FileCryptoOperation::GetInstance(channel).EncryptDirectory(
            context->base->keys, path, context->base->ascii, o_path, callback);
      });
}

auto GpgOperaHelper::BuildOperasFileDecrypt(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildSimpleGpgFileOperasHelper<GpgDecryptResult,
                                        GpgDecryptResultAnalyse>(
      context, channel, index,
      [channel](const QString& path, const QString& o_path,
                const auto& callback) {
        FileCryptoOperation::GetInstance(channel).DecryptFile(path, o_path,
                                                              callback);
      });
}

auto GpgOperaHelper::BuildOperasArchiveDecrypt(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildSimpleGpgFileOperasHelper<GpgDecryptResult,
                                        GpgDecryptResultAnalyse>(
      context, channel, index,
      [channel](const QString& path, const QString& o_path,
                const auto& callback) {
        FileCryptoOperation::GetInstance(channel).DecryptArchive(path, o_path,
                                                                 callback);
      });
}

auto GpgOperaHelper::BuildOperasFileSign(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildSimpleGpgFileOperasHelper<GpgSignResult, GpgSignResultAnalyse>(
      context, channel, index,
      [channel, context](const QString& path, const QString& o_path,
                         const auto& callback) {
        FileCryptoOperation::GetInstance(channel).SignFile(
            context->base->keys, path, context->base->ascii, o_path, callback);
      });
}

auto GpgOperaHelper::BuildOperasFileVerify(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildSimpleGpgFileOperasHelper<GpgVerifyResult,
                                        GpgVerifyResultAnalyse>(
      context, channel, index,
      [channel](const QString& path, const QString& o_path,
                const auto& callback) {
        FileCryptoOperation::GetInstance(channel).VerifyFile(o_path, path,
                                                             callback);
      });
}

auto GpgOperaHelper::BuildOperasFileEncryptSign(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildComplexGpgFileOperasHelper<GpgEncryptResult,
                                         GpgEncryptResultAnalyse, GpgSignResult,
                                         GpgSignResultAnalyse>(
      context, channel, index,
      [channel, context](const QString& path, const QString& o_path,
                         const auto& callback) {
        FileCryptoOperation::GetInstance(channel).EncryptSignFile(
            context->base->keys, context->base->singer_keys, path,
            context->base->ascii, o_path, callback);
      });
}

auto GpgOperaHelper::BuildOperasDirectoryEncryptSign(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildComplexGpgFileOperasHelper<GpgEncryptResult,
                                         GpgEncryptResultAnalyse, GpgSignResult,
                                         GpgSignResultAnalyse>(
      context, channel, index,
      [channel, context](const QString& path, const QString& o_path,
                         const auto& callback) {
        FileCryptoOperation::GetInstance(channel).EncryptSignDirectory(
            context->base->keys, context->base->singer_keys, path,
            context->base->ascii, o_path, callback);
      });
}

auto GpgOperaHelper::BuildOperasFileDecryptVerify(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildComplexGpgFileOperasHelper<
      GpgDecryptResult, GpgDecryptResultAnalyse, GpgVerifyResult,
      GpgVerifyResultAnalyse>(
      context, channel, index,
      [channel](const QString& path, const QString& o_path,
                const auto& callback) {
        FileCryptoOperation::GetInstance(channel).DecryptVerifyFile(
            path, o_path, callback);
      });
}

auto GpgOperaHelper::BuildOperasArchiveDecryptVerify(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildComplexGpgFileOperasHelper<
      GpgDecryptResult, GpgDecryptResultAnalyse, GpgVerifyResult,
      GpgVerifyResultAnalyse>(
      context, channel, index,
      [channel](const QString& path, const QString& o_path,
                const auto& callback) {
        FileCryptoOperation::GetInstance(channel).DecryptVerifyArchive(
            path, o_path, callback);
      });
}

void GpgOperaHelper::WaitForMultipleOperas(QWidget* parent,
                                           const QString& title,
                                           const QList<OperaWaitingCb>& operas,
                                           int cancel_channel) {
  if (operas.isEmpty()) return;

  if (batch_in_progress) {
    LOG_W() << "a batch operation is already running, ignoring request:"
            << title;

    // Refusing without saying so would look like the action did nothing.
    emit UISignalStation::GetInstance() -> SignalRefreshStatusBar(
        tr("Another operation is still running. Please wait for it to finish."),
        3000);
    return;
  }
  const BatchInProgressMarker marker;

  // A cancel affects this batch only: clear any leftover request for the
  // channel now, and one made during the batch once it is over, so it cannot
  // skip later work on the channel. Only cancelable batches carry a channel.
  const GpgOperationCancelScope cancel_scope(cancel_channel);

  // A cancelable dialog cannot be closed by the user: Escape and the window's
  // close only request cancellation, and the dialog finishes once every
  // operation has reported. The callers clean up the staged output right after
  // this returns, and an operation still running would keep writing into it.
  const InitiatorBusyGuard busy(parent);
  QEventLoop looper;
  QPointer<WaitingDialog> const dialog =
      new WaitingDialog(title, operas.size() > 1, parent, cancel_channel >= 0);
  if (cancel_channel < 0) dialog->SetUserClosable(false);
  connect(dialog, &QDialog::finished, &looper, &QEventLoop::quit);
  connect(dialog, &QObject::destroyed, &looper, &QEventLoop::quit);
  if (cancel_channel >= 0) {
    connect(dialog, &WaitingDialog::SignalCancelRequested, dialog,
            [cancel_channel]() { RequestCancelGpgOperation(cancel_channel); });
  }

  // Only present the dialog if the batch runs longer than the threshold.
  QPointer<QTimer> const show_timer = StartDeferredShowTimer(dialog);

  auto progress = QSharedPointer<BatchProgress>::create(operas.size());

  for (const auto& opera : operas) {
    QMetaObject::invokeMethod(
        OperaStartContext(parent),
        [=]() {
          if (progress->abandoned) return;

          opera([dialog, show_timer, progress]() {
            if (progress->remaining <= 0) return;

            const auto done = progress->total - --progress->remaining;
            if (dialog != nullptr) {
              emit dialog->SignalUpdateValue(
                  static_cast<int>(done * 100 / progress->total));
            }

            // Deliberately no processEvents() here. Spinning the event loop
            // from inside a completion handler nests every other handler
            // underneath this one and delivers unrelated UI work — file-system
            // model updates above all — re-entrantly, in the middle of a
            // running operation. The handlers are queued to this thread
            // anyway, so the loop below dispatches them on a clean stack.
            if (progress->remaining > 0) return;

            if (show_timer) show_timer->stop();
            if (dialog != nullptr) dialog->SlotFinish();
          });
        },
        Qt::QueuedConnection);
  }

  looper.exec();

  progress->abandoned = true;
}

auto GpgOperaHelper::BuildOperasEncrypt(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildOperasEncryptHelper(
      context, channel, index,
      [context, channel](const GFBuffer& buffer, const auto& callback) {
        MessageCryptoOperation::GetInstance(channel).EncryptSymmetric(
            buffer, context->base->ascii, callback);
      },
      [context, channel](const GFBuffer& buffer, const auto& callback) {
        MessageCryptoOperation::GetInstance(channel).Encrypt(
            context->base->keys, buffer, context->base->ascii, callback);
      });
}

auto GpgOperaHelper::BuildOperasDecrypt(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildSimpleGpgOperasHelper<GpgDecryptResult, GpgDecryptResultAnalyse>(
      context, channel, index,
      [channel](const GFBuffer& buffer, const auto& callback) {
        MessageCryptoOperation::GetInstance(channel).Decrypt(buffer, callback);
      });
}

auto GpgOperaHelper::BuildOperasSign(QSharedPointer<GpgOperaContext>& context,
                                     int channel, int index) -> OperaWaitingCb {
  return BuildSimpleGpgOperasHelper<GpgSignResult, GpgSignResultAnalyse>(
      context, channel, index,
      [channel, context](const GFBuffer& buffer, const auto& callback) {
        MessageCryptoOperation::GetInstance(channel).Sign(
            context->base->keys, buffer, GPGME_SIG_MODE_CLEAR,
            context->base->ascii, callback);
      });
}

auto GpgOperaHelper::BuildOperasVerify(QSharedPointer<GpgOperaContext>& context,
                                       int channel, int index)
    -> OperaWaitingCb {
  return BuildSimpleGpgOperasHelper<GpgVerifyResult, GpgVerifyResultAnalyse>(
      context, channel, index,
      [channel, context](const GFBuffer& buffer, const auto& callback) {
        MessageCryptoOperation::GetInstance(channel).Verify(buffer, GFBuffer(),
                                                            callback);
      });
}

auto GpgOperaHelper::BuildOperasEncryptSign(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildComplexGpgOperasHelper<GpgEncryptResult, GpgEncryptResultAnalyse,
                                     GpgSignResult, GpgSignResultAnalyse>(
      context, channel, index,
      [channel, context](const GFBuffer& buffer, const auto& callback) {
        MessageCryptoOperation::GetInstance(channel).EncryptSign(
            context->base->keys, context->base->singer_keys, buffer,
            context->base->ascii, callback);
      });
}

auto GpgOperaHelper::BuildOperasDecryptVerify(
    QSharedPointer<GpgOperaContext>& context, int channel, int index)
    -> OperaWaitingCb {
  return BuildComplexGpgOperasHelper<GpgDecryptResult, GpgDecryptResultAnalyse,
                                     GpgVerifyResult, GpgVerifyResultAnalyse>(
      context, channel, index,
      [channel](const GFBuffer& buffer, const auto& callback) {
        MessageCryptoOperation::GetInstance(channel).DecryptVerify(buffer,
                                                                   callback);
      });
}

auto GpgOperaHelper::RunOffGuiThread(QWidget* parent, const QString& title,
                                     int channel,
                                     const std::function<GpgError()>& work)
    -> GpgError {
  auto outcome = std::make_shared<GpgError>(GPG_ERR_GENERAL);
  WaitForOpera(parent, title, [=](const OperaWaitingHd& hd) {
    RunGpgOperaAsync(
        channel, [work](const DataObjectPtr&) -> GpgError { return work(); },
        [outcome, hd](GpgError err, const DataObjectPtr&) {
          *outcome = err;
          hd();
        },
        "ui_key_operation",
        {{OpenPGPEngine::kGNUPG, "2.2.0"}, {OpenPGPEngine::kRPGP, "0.1.0"}});
  });
  return *outcome;
}

void GpgOperaHelper::WaitForOpera(QWidget* parent, const QString& title,
                                  const OperaWaitingCb& opera,
                                  int cancel_channel) {
  // A cancel affects this operation only: clear any leftover request for the
  // channel now, and one made while it runs once it is over, so it cannot skip
  // later work on the channel. Only cancelable operations carry a channel.
  const GpgOperationCancelScope cancel_scope(cancel_channel);

  // A cancelable dialog cannot be closed by the user: Escape and the window's
  // close only request cancellation, and the dialog finishes once the
  // operation has reported.
  const InitiatorBusyGuard busy(parent);
  QEventLoop looper;
  QPointer<WaitingDialog> const dialog =
      new WaitingDialog(title, false, parent, cancel_channel >= 0);
  // Not cancelable means not closable either: Escape used to close it and
  // end the wait while the operation was still running.
  if (cancel_channel < 0) dialog->SetUserClosable(false);

  QObject::connect(dialog, &QDialog::finished, &looper, &QEventLoop::quit);

  // A dialog that dies with its parent never reports finished, and the loop
  // below would have nothing left to wait for.
  QObject::connect(dialog, &QObject::destroyed, &looper, &QEventLoop::quit);

  if (cancel_channel >= 0) {
    QObject::connect(
        dialog, &WaitingDialog::SignalCancelRequested, dialog,
        [cancel_channel]() { RequestCancelGpgOperation(cancel_channel); });
  }

  // Only present the dialog if the operation runs longer than the threshold.
  QPointer<QTimer> const show_timer = StartDeferredShowTimer(dialog);

  QMetaObject::invokeMethod(
      OperaStartContext(parent),
      [=]() {
        opera([dialog, show_timer]() {
          if (show_timer) show_timer->stop();
          if (dialog) dialog->SlotFinish();
        });
      },
      Qt::QueuedConnection);

  looper.exec();
}
}  // namespace GpgFrontend::UI
