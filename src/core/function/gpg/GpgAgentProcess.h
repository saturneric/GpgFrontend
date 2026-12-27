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

#include <optional>

namespace GpgFrontend {

class GF_CORE_EXPORT GpgAgentProcess {
 public:
  explicit GpgAgentProcess(int channel, QString gpg_agent_path, QString db_path)
      : channel_(channel),
        db_path_(std::move(db_path)),
        gpg_agent_path_(std::move(gpg_agent_path)) {}

  auto Start() -> bool;

  /**
   * @brief Say whether this agent talks to smart cards.
   *
   * Without it, the agent of the default database's handle does. A Runtime
   * being built is not the one in use yet, so the handle recorded as the
   * default still names the old one; its contexts say it themselves.
   */
  void SetSmartCards(bool smart_cards) { smart_cards_ = smart_cards; }

  /**
   * @brief Whether an agent started now talks to smart cards: the one of the
   * default database does, as long as smart cards are GnuPG's at all
   * (SmartCardEngine()).
   *
   * One agent at a time, as a card answers only one program.
   */
  [[nodiscard]] auto TalksToSmartCards() const -> bool;

  /**
   * @brief Whether the running agent does what TalksToSmartCards() says now.
   * An agent keeps for its life what it was started with.
   */
  [[nodiscard]] auto IsSmartCardRoleCurrent() const -> bool {
    return started_with_smart_cards_ == TalksToSmartCards();
  }

  ~GpgAgentProcess();

 private:
  int channel_;
  std::optional<bool> smart_cards_;
  std::optional<bool> started_with_smart_cards_;
  QProcess process_;
  QString db_path_;
  QString gpg_agent_path_;
};

}  // namespace GpgFrontend