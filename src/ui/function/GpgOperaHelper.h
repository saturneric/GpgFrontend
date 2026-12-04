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

#include "ui/struct/GpgOperaResultContext.h"

namespace GpgFrontend::UI {

/**
 * @brief The object a waiting operation's start is queued to.
 *
 * Never null, which is the whole point: a queued call to a null receiver is
 * dropped without a word, so the operation would never run and the waiting
 * dialog would sit on it forever. Callers pass `qApp->activeWindow()`, and that
 * is null whenever no window of this application is active — on X11 that
 * includes the moment just after a modal dialog closes, which is exactly when a
 * deep restart asks to write a packaged profile back.
 *
 * @param parent the caller's parent widget, or nullptr
 * @return the parent when there is one, the application object otherwise
 */
auto GF_UI_EXPORT OperaStartContext(QWidget* parent) -> QObject*;

/**
 * @brief The result of an operation that stopped before it was analysed.
 *
 * Status -1, with the error recorded as data: a non-zero @p err is kept with
 * its exact code (cancelled, not supported or any other), whether or not a
 * result object came back. Only when there is no code at all is an
 * application error recorded instead, so it is never shown as the engine's.
 *
 * @param scope the single stage, or the combined operation when only the
 *        combined engine call is known to have failed
 * @param engine_details detail text from any result object that did come
 *        back, tagged by the stage whose result held it
 */
auto GF_UI_EXPORT MakeAbortedOpInfo(
    GpgOperation scope, GpgError err, const QString& engine,
    const QList<QPair<GpgOperation, QString>>& engine_details = {})
    -> GpgOpResultInfo;

class GpgOperaHelper : QObject {
  Q_OBJECT
 public:
  using GpgOperaFactory = std::function<OperaWaitingCb(
      QSharedPointer<GpgOperaContext>& context, int channel, int index)>;

  /**
   * @brief
   *
   * @tparam ResultType
   * @tparam AnalyseType
   * @tparam OperaFunc
   * @param context
   * @param channel
   * @param index
   * @param opera_func
   * @return OperaWaitingCb
   */
  template <typename ResultType, typename AnalyseType, typename OperaFunc>
  static auto BuildSimpleGpgFileOperasHelper(
      QSharedPointer<GpgOperaContext>& context, int channel, int index,
      OperaFunc opera_func) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @tparam ResultTypeA
   * @tparam AnalyseTypeA
   * @tparam ResultTypeB
   * @tparam AnalyseTypeB
   * @tparam OperaFunc
   * @param context
   * @param channel
   * @param index
   * @param opera_func
   * @return OperaWaitingCb
   */
  template <typename ResultTypeA, typename AnalyseTypeA, typename ResultTypeB,
            typename AnalyseTypeB, typename OperaFunc>
  static auto BuildComplexGpgFileOperasHelper(
      QSharedPointer<GpgOperaContext>& context, int channel, int index,
      OperaFunc opera_func) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @tparam ResultType
   * @tparam AnalyseType
   * @tparam OperaFunc
   * @param context
   * @param channel
   * @param index
   * @param opera_func
   * @return OperaWaitingCb
   */
  template <typename ResultType, typename AnalyseType, typename OperaFunc>
  static auto BuildSimpleGpgOperasHelper(
      QSharedPointer<GpgOperaContext>& context, int channel, int index,
      OperaFunc opera_func) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @tparam ResultTypeA
   * @tparam AnalyseTypeA
   * @tparam ResultTypeB
   * @tparam AnalyseTypeB
   * @tparam OperaFunc
   * @param context
   * @param channel
   * @param index
   * @param opera_func
   * @return OperaWaitingCb
   */
  template <typename ResultTypeA, typename AnalyseTypeA, typename ResultTypeB,
            typename AnalyseTypeB, typename OperaFunc>
  static auto BuildComplexGpgOperasHelper(
      QSharedPointer<GpgOperaContext>& context, int channel, int index,
      OperaFunc opera_func) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param base
   * @param category
   * @param channel
   * @param f
   */
  static void BuildOperas(const QSharedPointer<GpgOperaContextBasement>& base,
                          int category, int channel, const GpgOperaFactory& f);

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasEncrypt(QSharedPointer<GpgOperaContext>& context,
                                 int channel, int index) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasFileEncrypt(QSharedPointer<GpgOperaContext>& context,
                                     int channel, int index) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasDirectoryEncrypt(
      QSharedPointer<GpgOperaContext>& context, int channel, int index)
      -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasDecrypt(QSharedPointer<GpgOperaContext>& context,
                                 int channel, int index) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   */
  static auto BuildOperasFileDecrypt(QSharedPointer<GpgOperaContext>& context,
                                     int channel, int index) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasArchiveDecrypt(
      QSharedPointer<GpgOperaContext>& context, int channel, int index)
      -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasSign(QSharedPointer<GpgOperaContext>& context,
                              int channel, int index) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @return OperaWaitingCb
   */
  static auto BuildOperasFileSign(QSharedPointer<GpgOperaContext>& context,
                                  int channel, int index) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasVerify(QSharedPointer<GpgOperaContext>& context,
                                int channel, int index) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasFileVerify(QSharedPointer<GpgOperaContext>& context,
                                    int channel, int index) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasEncryptSign(QSharedPointer<GpgOperaContext>& context,
                                     int channel, int index) -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   */
  static auto BuildOperasFileEncryptSign(
      QSharedPointer<GpgOperaContext>& context, int channel, int index)
      -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasDirectoryEncryptSign(
      QSharedPointer<GpgOperaContext>& context, int channel, int index)
      -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasDecryptVerify(QSharedPointer<GpgOperaContext>& context,
                                       int channel, int index)
      -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasFileDecryptVerify(
      QSharedPointer<GpgOperaContext>& context, int channel, int index)
      -> OperaWaitingCb;

  /**
   * @brief
   *
   * @param context
   * @param channel
   * @param index
   * @return OperaWaitingCb
   */
  static auto BuildOperasArchiveDecryptVerify(
      QSharedPointer<GpgOperaContext>& context, int channel, int index)
      -> OperaWaitingCb;

  /**
   * @brief Run a single operation behind a modal waiting dialog.
   *
   * A null parent is allowed: the operation still starts, and the dialog is
   * simply parentless. Callers pass `qApp->activeWindow()`, which is null
   * whenever no window of this application is active.
   *
   * @param parent parent widget, or nullptr
   * @param title dialog title
   * @param opera operation to run
   * @param cancel_channel if >= 0, show a Cancel button that cancels the GPG
   *        operation running on this channel; pass -1 (default) for a
   *        non-cancelable operation
   */
  static void WaitForOpera(QWidget* parent, const QString& title,
                           const OperaWaitingCb& opera,
                           int cancel_channel = -1);

  /**
   * @brief Run @p work on the GPG runner behind a waiting dialog, and return
   * its error once it is done.
   *
   * For key operations that only exist as synchronous calls. Called on the
   * GUI thread, they froze it, and a waiting dialog started around them never
   * painted. The GPG runner is also where engine work is serialised.
   *
   * @param parent the window that asked; see WaitForOpera()
   * @param title dialog title
   * @param channel the key database @p work operates on
   * @param work the operation; runs on the GPG runner, never on this thread
   * @return what @p work returned, or an error when it could not run
   */
  static auto RunOffGuiThread(QWidget* parent, const QString& title,
                              int channel,
                              const std::function<GpgError()>& work)
      -> GpgError;

  /**
   * @brief Run multiple operations behind a modal waiting dialog.
   *
   * Only one batch runs at a time. While one is running, a second call runs
   * nothing: it puts a "still running" message in the status bar and returns
   * at once, and the caller cannot tell this from a finished batch. Callers
   * that stage output must therefore not treat a return as "the operations
   * ran".
   *
   * @param parent parent widget
   * @param title dialog title
   * @param operas operations to run
   * @param cancel_channel if >= 0, show a Cancel button that cancels the GPG
   *        operations running on this channel (the in-flight one is aborted and
   *        any still queued are skipped); pass -1 (default) for non-cancelable
   */
  static void WaitForMultipleOperas(QWidget* parent, const QString& title,
                                    const QList<OperaWaitingCb>& operas,
                                    int cancel_channel = -1);
};

}  // namespace GpgFrontend::UI