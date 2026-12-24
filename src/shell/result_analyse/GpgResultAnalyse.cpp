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

#include "GpgResultAnalyse.h"

#include <algorithm>

#include "core/function/openpgp/OpenPGPContext.h"
#include "core/utils/GpgUtils.h"
#include "shell/present/KeyPresentation.h"

auto GpgFrontend::GpgResultAnalyse::GetResultReport() const -> QString {
  return *stream_.string();
}

auto GpgFrontend::GpgResultAnalyse::GetOpInfo() const -> GpgOpResultInfo {
  return op_info_;
}

auto GpgFrontend::GpgResultAnalyse::GetStatus() const -> int { return status_; }

void GpgFrontend::GpgResultAnalyse::setStatus(int m_status) {
  status_ = std::min(m_status, status_);
}

void GpgFrontend::GpgResultAnalyse::setOperation(GpgOperation op) {
  op_info_.op = op;
  op_info_.operation = GpgOperationName(op);
  op_info_.engine = EngineInfo();
}

void GpgFrontend::GpgResultAnalyse::recordEngineError(
    const GFError& err, const QString& engine_detail) {
  if (err.Ok()) return;

  GpgOpStageError e;
  e.scope = op_info_.op;
  e.error = err;
  e.codeText = DescribeGFError(err).second;
  if (!engine_detail.isEmpty())
    e.engineDetails.append({op_info_.op, engine_detail});
  op_info_.stageErrors.append(e);
}

void GpgFrontend::GpgResultAnalyse::writeHeader(const QString& title,
                                                const GFError& err,
                                                const QString& engine_detail) {
  stream_ << "# " << title << " (" << EngineInfo() << ") ";
  if (err.Ok()) {
    stream_ << "- " << tr("Success") << " " << Qt::endl;
    return;
  }

  stream_ << "- " << tr("Failed") << ": " << DescribeGFError(err).second
          << Qt::endl;
  if (!engine_detail.isEmpty()) {
    stream_ << "    - " << tr("Detail") << ": " << engine_detail << Qt::endl;
  }
  setStatus(-1);
}

void GpgFrontend::GpgResultAnalyse::writeNickname(
    QTextStream& stream, const GpgAbstractKeyPtr& key) const {
  const auto nickname = Shell::KeyNickname(GetChannel(), key.get());
  if (nickname.isEmpty()) return;
  stream << "- " << Shell::KeyNicknameTitle() << ": " << nickname << Qt::endl;
}

auto GpgFrontend::GpgResultAnalyse::failureReason(const GFError& err,
                                                  const QString& engine_detail)
    -> QString {
  return engine_detail.isEmpty() ? DescribeGFError(err).second : engine_detail;
}

void GpgFrontend::GpgResultAnalyse::Analyse() {
  if (!analysed_) {
    doAnalyse();
    op_info_.status = status_;
    // Every operation but a verification produces the output it is about.
    if (op_info_.op != GpgOperation::kVERIFY) op_info_.outputStatus = status_;
    op_info_.report = buffer_;
    analysed_ = true;
  }
}

auto GpgFrontend::GpgResultAnalyse::GetChannel() const -> int {
  return current_gpg_context_channel_;
}

auto GpgFrontend::DescribeOpenPGPEngine(int channel) -> QString {
  auto& ctx = OpenPGPContext::GetInstance(channel);
  auto version = ctx.EngineVersion();
  auto engine = ctx.Engine();

  return QString("%1 v%2")
      .arg(ConvertOpenPGPEngine2String(engine))
      .arg(version);
}

auto GpgFrontend::GpgResultAnalyse::EngineInfo() const -> QString {
  return DescribeOpenPGPEngine(current_gpg_context_channel_);
}
