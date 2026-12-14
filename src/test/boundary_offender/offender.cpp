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

/**
 * @file offender.cpp
 * @brief A shared library that imports from the host by name.
 *
 * What check_module_boundary.sh exists to catch: a native built without the
 * module link policy, whose references to the host are left undefined and
 * bound against the host's exports when it is loaded. None of the functions
 * below is defined anywhere in this library. It is never loaded; only its
 * symbol table is read.
 */

namespace GpgFrontend {

class GFBuffer {
 public:
  [[nodiscard]] auto Size() const -> int;
};

void ReachIntoTheHost();

}  // namespace GpgFrontend

extern "C" auto gfr_crypto_offender_probe(int value) -> int;

extern "C" __attribute__((visibility("default"))) auto boundary_offender_entry(
    const GpgFrontend::GFBuffer* buffer) -> int {
  GpgFrontend::ReachIntoTheHost();
  return buffer->Size() + gfr_crypto_offender_probe(1);
}
