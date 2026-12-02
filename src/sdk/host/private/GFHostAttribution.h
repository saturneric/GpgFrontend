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

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file GFHostAttribution.h
 * @brief Which module the host is currently working on behalf of.
 *
 * HOST-INTERNAL, and no longer part of the public SDK: a module never asks
 * this and never sets it. It survives for two jobs that are genuinely the
 * host's -- recording which module a handle was issued to, so teardown can
 * reclaim what was leaked, and naming a module in a log line.
 *
 * It is never taken from the module's word. Authorization is the context a
 * call carries; the gate sets the attribution FROM that context, and the
 * handle registry then uses it to refuse a handle issued to another module.
 * So it does decide handle ownership, but only ever as a consequence of a
 * context the host minted -- which is why a take made before the gate must
 * attribute from the context itself (ScopedTransferOwner).
 *
 * Every handle the SDK issues is recorded against a module so that teardown
 * can say who leaked what, and reclaim it. A call made through a module's
 * context is attributed from that context by the gate. A handle the host
 * creates while running a module's hook has no context on hand, so the host
 * also sets the answer per thread at each point where it hands control to
 * module code, and clears it when control comes back.
 *
 * ## What this attributes, and what it does not
 *
 * A handle created while a module's callback is on the stack is attributed to
 * that module by the bracket the host puts around the callback. A handle a
 * module asks for from a thread it started itself is attributed too: every
 * primitive opens with a gate, and the gate attributes the call from the
 * context it presents -- a record the host minted, not a claim the module
 * makes. What is never used is anything the module says about itself.
 */

/**
 * @brief Begin attributing handles on this thread to @p module_id.
 *
 * Nestable: the previous value is returned and must be handed back to
 * GFSdkLeaveModule(). Prefer the RAII form below in C++.
 *
 * @param module_id borrowed, and copied; may be NULL to attribute nothing
 * @return the previously current module, to restore later
 */
const char* GFSdkEnterModule(const char* module_id);

/**
 * @brief Stop attributing handles on this thread, restoring @p previous.
 *
 * @param previous exactly what GFSdkEnterModule() returned
 */
void GFSdkLeaveModule(const char* previous);

/**
 * @brief The module this thread is currently working for, or NULL.
 *
 * @return borrowed, valid until the next Enter/Leave on this thread
 */
const char* GFSdkCurrentModule(void);

/**
 * @brief Reclaim every handle still outstanding for @p module_id.
 *
 * ONLY safe once no SDK call for the module can be running: its grant must be
 * released and WaitHostApiIdle() must have returned true, as step 5 of the
 * shutdown sequence does. Otherwise a handle the module is still using would
 * be wiped and freed underneath it.
 *
 * Each reclaimed handle is logged with the entry point that issued it, so a
 * leak becomes a named diagnostic rather than a silent loss. For a secret it
 * also means the bytes are wiped rather than left in the heap for the life of
 * the process.
 *
 * @param module_id the module being torn down; NULL sweeps nothing
 * @return how many handles were reclaimed
 */
size_t GFSdkSweepModuleHandles(const char* module_id);

#ifdef __cplusplus
}
#endif
