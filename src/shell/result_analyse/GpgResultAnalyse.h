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

#include "GFShellExport.h"
#include "GpgOpResultInfo.h"

namespace GpgFrontend {

/**
 * @brief Engine name and version of a channel's context, e.g. "GPG v2.4.1".
 *
 * What GpgResultAnalyse::EngineInfo() reports, for results built without an
 * analyser.
 */
auto GF_SHELL_EXPORT DescribeOpenPGPEngine(int channel) -> QString;

/**
 * @brief Abstract base class for accumulating a formatted report of an OpenPGP
 * operation result.
 *
 * Subclasses implement doAnalyse() to write Markdown-formatted text into
 * stream_, which is backed by buffer_. The accumulated report is retrieved via
 * GetResultReport(). An integer status tracks the worst-case outcome seen so
 * far: 1 = success; 0 = the output is valid but comes with non-fatal warnings
 * (e.g. an unknown recipient, or a signature that cannot be verified because
 * the signer's key is missing), and is kept; -1 = failure. A failure of the
 * stage that produces the output (a decryption, its integrity check) means the
 * output must be suppressed (text not shown, staged files discarded); a failed
 * signature check on the way does not, and is reported instead. See
 * GpgOpResultInfo::OutputReleasable(). Committing file output additionally
 * requires its staging and finalization to succeed.
 * Analyse() is idempotent; doAnalyse() is called at most once.
 */
class GF_SHELL_EXPORT GpgResultAnalyse : public QObject {
  Q_OBJECT
 public:
  /**
   * @brief Construct the analyser for the given OpenPGP context channel.
   *
   * @param channel channel ID of the OpenPGP context whose result is being
   * analysed
   */
  explicit GpgResultAnalyse(int channel)
      : current_gpg_context_channel_(channel) {};

  /**
   * @brief Return the Markdown-formatted operation report.
   *
   * Call Analyse() before this to ensure the report has been generated.
   *
   * @return formatted report string accumulated by doAnalyse()
   */
  [[nodiscard]] auto GetResultReport() const -> QString;

  /**
   * @brief Return the accumulated worst-case status code.
   *
   * Status values: 1 = success, 0 = valid output with non-fatal warnings
   * (kept), -1 = failure. See the class comment. The value
   * only decreases; it is never raised by setStatus().
   *
   * @return current status code
   */
  [[nodiscard]] auto GetStatus() const -> int;

  /**
   * @brief Return the OpenPGP context channel used by this analyser.
   *
   * @return channel ID
   */
  [[nodiscard]] auto GetChannel() const -> int;

  /**
   * @brief Return a human-readable engine identifier string (e.g. "GPG
   * v2.4.1").
   *
   * @return engine name and version string from the current channel's OpenPGP
   * context
   */
  [[nodiscard]] auto EngineInfo() const -> QString;

  /**
   * @brief Return the structured operation info populated by doAnalyse().
   *
   * Call Analyse() before this to ensure the info has been populated.
   *
   * @return structured info with operation name, engine, and key details
   */
  [[nodiscard]] auto GetOpInfo() const -> GpgOpResultInfo;

  /**
   * @brief Run the analysis, populating the report and status. Idempotent.
   *
   * Calls doAnalyse() on the first invocation and sets a flag to prevent
   * subsequent calls from re-running the analysis.
   */
  void Analyse();

 protected:
  /**
   * @brief Perform the operation-specific analysis and write output to stream_.
   *
   * Implemented by each concrete subclass. Called exactly once by Analyse().
   */
  virtual void doAnalyse() = 0;

  /**
   * @brief Lower the accumulated status to at most @p m_status.
   *
   * Takes effect only when @p m_status is less than the current status_,
   * so the status can only worsen over the lifetime of the analyser.
   *
   * @param m_status new candidate status value
   */
  void setStatus(int m_status);

  /**
   * @brief Name the operation being analysed: its stable id, its display
   * name and the engine that ran it.
   */
  void setOperation(GpgOperation op);

  /**
   * @brief Record the engine call's error as data, verbatim.
   *
   * Does nothing for GPG_ERR_NO_ERROR. The entry is scoped to the operation
   * set by setOperation(); @p engine_detail is the result's own detail text.
   */
  void recordEngineError(const GFError& err, const QString& engine_detail);

  /**
   * @brief Write the report's first lines, alike for every operation:
   * "# <title> (<engine>) - Success", or "- Failed: <reason>" with the
   * engine's own detail under it. A failure lowers the status to -1.
   *
   * @param title the operation's heading, translated by the caller
   * @param err the engine call's error
   * @param engine_detail the result's own detail text; may be empty
   */
  void writeHeader(const QString& title, const GFError& err,
                   const QString& engine_detail);

  /**
   * @brief Why the operation failed, for its one-sentence description: the
   * engine's own detail when it gave one, else what the error code says.
   */
  [[nodiscard]] static auto failureReason(const GFError& err,
                                          const QString& engine_detail)
      -> QString;

  /**
   * @brief A report's line with the user's own name for @p key; none when it
   * has no nickname.
   *
   * @param stream the report
   * @param key the key or subkey the lines before it are about
   */
  void writeNickname(QTextStream& stream, const GpgAbstractKeyPtr& key) const;

  // Structured result info populated by doAnalyse()
  GpgOpResultInfo op_info_;
  // OpenPGP context channel for this analysis
  int current_gpg_context_channel_;
  // Backing buffer for stream_
  QString buffer_;
  // Output stream written to by doAnalyse()
  QTextStream stream_ = QTextStream(&buffer_);
  // Accumulated worst-case status (starts at 1 = success)
  int status_ = 1;
  // True after Analyse() has been called once
  bool analysed_ = false;
};

}  // namespace GpgFrontend
