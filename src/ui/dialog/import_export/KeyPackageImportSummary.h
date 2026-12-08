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

#include "shell/rules/KeyPackageImportRules.h"
#include "ui/widgets/MetaListPanel.h"

namespace GpgFrontend::UI {

// The import's rules are shared with the phone: they live in the shell.
using Shell::BuildKeyPackageImportKeyRows;
using Shell::CanAdvanceKeyPackageImport;
using Shell::DescribeKeyPackageImportError;
using Shell::DescribeKeyPackageImportProblem;
using Shell::DescribeKeyPackageImportSelection;
using Shell::DescribeKeyPackageUnreadableKeys;
using Shell::KeyPackageImportAsksForKey;
using Shell::KeyPackageImportChoice;
using Shell::KeyPackageImportFailure;
using Shell::KeyPackageImportFile;
using Shell::KeyPackageImportKey;
using Shell::KeyPackageImportKeyColumns;
using Shell::KeyPackageImportKeyFileFor;
using Shell::KeyPackageImportKeyRow;
using Shell::KeyPackageImportPlainKeyFileFor;
using Shell::KeyPackageImportProblem;
using Shell::KeyPackageImportProblems;
using Shell::KeyPackageImportStep;
using Shell::KeyPackageImportStepCount;
using Shell::KeyPackageImportStepNumber;
using Shell::KeyPackageImportStepTitle;
using Shell::KeyPackageNeedsKeyFile;
using Shell::KeyPackageTooLargeToImport;
using Shell::kKeyPackageHoldsNoKeysError;
using Shell::kKeyPackageImportStepCount;
using Shell::kKeyPackageKeysUnreadableError;
using Shell::kMaxKeyPackageBytes;
using Shell::kMaxKeyPackageKeyFileBytes;
using Shell::NextKeyPackageImportStep;
using Shell::ReadKeyPackagePlainKey;
using Shell::ResolveKeyPackageImportKeys;

/**
 * @brief What the unlock step shows above the button.
 *
 * @param choice what has been chosen
 * @return the rows to hand a MetaListPanel
 */
auto GF_UI_EXPORT BuildKeyPackageImportReviewRows(
    const KeyPackageImportChoice& choice) -> QList<MetaListRow>;

}  // namespace GpgFrontend::UI
