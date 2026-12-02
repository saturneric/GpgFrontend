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

#include "ui/function/GpgErrorMessageBox.h"

#include "core/function/gpg/GpgErrorCodes.h"
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgErrorMap.h"
#endif
#include "core/utils/GpgUtils.h"
#include "shell/present/KeyPresentation.h"

namespace GpgFrontend::UI {

namespace {

void ShowSuccess(QWidget* parent) {
  QMessageBox::information(
      parent, QCoreApplication::translate("GpgFrontend::UI", "Success"),
      QCoreApplication::translate("GpgFrontend::UI",
                                  "Operation completed successfully."));
}

/// @p lead, when given, says first in plain words what went wrong; the
/// code and source below it are for a report.
void ShowFailure(QWidget* parent, qint64 code, const GpgErrorDesc& desc,
                 const QString& msg, const QString& lead = {}) {
  QMessageBox::critical(
      parent, QCoreApplication::translate("GpgFrontend::UI", "Failure"),
      (lead.isEmpty() ? QCoreApplication::translate("GpgFrontend::UI",
                                                    "Gpg Operation failed.")
                      : lead) +
          "\n\n" +
          QCoreApplication::translate("GpgFrontend::UI", "Error code: %1")
              .arg(code) +
          "\n\n\n" +
          QCoreApplication::translate("GpgFrontend::UI", "Source:  %1")
              .arg(desc.first) +
          "\n" +
          QCoreApplication::translate("GpgFrontend::UI", "Description: %1")
              .arg(desc.second) +
          "\n" +
          QCoreApplication::translate("GpgFrontend::UI", "Error Message: %1")
              .arg(msg));
}

}  // namespace

#if GF_ENGINE_GNUPG
void RaiseMessageBox(QWidget* parent, GpgError err) {
  GpgErrorCode err_code = CheckGpgError2ErrCode(err);

  if (err_code == GPG_ERR_NO_ERROR) {
    ShowSuccess(parent);
  } else {
    RaiseFailureMessageBox(parent, err);
  }
}

void RaiseFailureMessageBox(QWidget* parent, GpgError err, const QString& msg) {
  ShowFailure(parent, CheckGpgError2ErrCode(err), DescribeGpgErrCode(err), msg);
}
#endif

void RaiseMessageBox(QWidget* parent, const GFError& err) {
  if (err.Ok()) {
    ShowSuccess(parent);
  } else {
    RaiseFailureMessageBox(parent, err);
  }
}

void RaiseFailureMessageBox(QWidget* parent, const GFError& err,
                            const QString& msg) {
  // As the phone says it. Its "failed" words are the engine's description,
  // shown below anyway.
  const auto people = Shell::DescribeErrorForPeople(err);
  ShowFailure(parent, GnuPGErrorValueOf(err) & kGnuPGCodeMask,
              DescribeGFError(err), msg,
              people.reason == u"failed"_s ? QString{} : people.text);
}

}  // namespace GpgFrontend::UI
