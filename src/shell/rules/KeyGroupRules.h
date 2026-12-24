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
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {
class GpgAbstractKey;
}

namespace GpgFrontend::Shell {

/**
 * @brief Whether @p key may be added to the key group @p group_id.
 *
 * A key group is a set of recipients, so only a key that can encrypt joins
 * one; beyond that the repository's own rules (not the group itself, not a
 * member already, no group nested back into itself) decide.
 *
 * @param channel the key database the group is in
 * @param group_id the group
 * @param key the key or group to add; nullptr is refused
 * @return true when it may be added
 */
auto GF_SHELL_EXPORT CanJoinKeyGroup(int channel, const QString& group_id,
                                     const GpgAbstractKey* key) -> bool;

/**
 * @brief Delete the key group @p group_id, and take it out of every category
 * it was put in, so a later group never inherits them by chance. Its keys,
 * and the groups it was a member of, stay.
 * @return whether the group was deleted
 */
auto GF_SHELL_EXPORT DeleteKeyGroup(int channel, const QString& group_id)
    -> bool;

/// The names of the key groups @p group_id is a member of, which lose it
/// when it is deleted (a group gone from the list by its id).
auto GF_SHELL_EXPORT KeyGroupParentNames(int channel, const QString& group_id)
    -> QStringList;

/**
 * @brief Take the key groups among @p keys that are gone from the key
 * database out of every category they were put in, as DeleteKeyGroup() does.
 *
 * For groups deleted with other keys, through the key management facade,
 * which may run off the GUI thread. Call it where the categories are read.
 */
void GF_SHELL_EXPORT ForgetDeletedKeyGroups(int channel,
                                            const GpgAbstractKeyPtrList& keys);

/// The names of the key groups that lose a member when @p keys are deleted:
/// those holding a key group among @p keys, other than the ones deleted
/// with it. Each name once.
auto GF_SHELL_EXPORT KeyGroupParentNames(int channel,
                                         const GpgAbstractKeyPtrList& keys)
    -> QStringList;

/**
 * @brief The confirmation text for deleting a key group.
 *
 * Naming the groups that will lose this one matters: quietly shrinking an
 * unrelated group's recipient list is the kind of thing that is discovered
 * after sending the wrong email.
 *
 * @param name display name of the group being deleted
 * @param parent_names display names of the groups holding it as a member
 * @param note whether a note of the user's goes with it
 * @return a translated confirmation message, meant to be shown as plain text
 */
auto GF_SHELL_EXPORT DescribeKeyGroupDeletion(const QString& name,
                                              const QStringList& parent_names,
                                              bool note = false) -> QString;

/**
 * @brief The part of DescribeKeyGroupDeletion() that names the groups losing
 * the deleted one, for an interface that asks the question in its own words.
 *
 * @param parent_names KeyGroupParentNames()
 * @return a translated sentence; empty when no group holds it
 */
auto GF_SHELL_EXPORT
DescribeKeyGroupDeletionParents(const QStringList& parent_names) -> QString;

}  // namespace GpgFrontend::Shell
