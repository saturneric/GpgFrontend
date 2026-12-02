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

namespace GpgFrontend::UI {

/**
 * @brief
 *
 */
void GF_UI_EXPORT PreInitGpgFrontendUI();

/**
 * @brief init the UI library
 *
 */
void GF_UI_EXPORT InitGpgFrontendUI(QApplication *);

/**
 * @brief
 *
 */
void GF_UI_EXPORT WaitingAllInitializationFinished();

/**
 * @brief Tear the UI library down. Nothing needs it at present.
 *
 */
void GF_UI_EXPORT DestroyGpgFrontendUI();

/**
 * @brief run main window
 */
auto GF_UI_EXPORT RunGpgFrontendUI(QApplication *) -> int;

/**
 * @brief reload every QTranslator from the current QLocale()
 *
 * Set QLocale::setDefault() first. Installing the translators makes Qt post a
 * QEvent::LanguageChange to all top level widgets, so any widget that
 * retranslates itself follows along without a restart.
 */
void GF_UI_EXPORT InitUITranslations();

/**
 * @brief
 *
 */
void GF_UI_EXPORT InitModulesTranslations();

/**
 * @brief What Cancel on the startup dialog does.
 *
 * The program passes in how it leaves without waiting for the core still
 * starting: giving the profile back, then ending the process. Without one,
 * the process just ends.
 *
 * @param handler does not return
 */
void GF_UI_EXPORT SetStartupCancelHandler(std::function<void()> handler);

};  // namespace GpgFrontend::UI
