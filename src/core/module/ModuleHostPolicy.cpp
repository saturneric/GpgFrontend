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

#include "core/module/ModuleHostPolicy.h"

namespace GpgFrontend::Module {

// GPGFRONTEND_INTEGRATED_MODULE_NATIVE_BINDING, as gf_core's CMakeLists.txt
// passes it: 1 for REQUIRED, 0 for OFF. Defined for this library only, which
// is enough: gf_module_packager and the tests ask this function rather than
// reading the definition, so they cannot hold a different answer. Missing,
// the build fails rather than quietly choosing one.
#ifndef GF_INTEGRATED_MODULE_BINDING_REQUIRED
#error "GF_INTEGRATED_MODULE_BINDING_REQUIRED is not defined"
#endif

auto HostIntegratedBindingRequirement() -> ModuleBindingRequirement {
#if GF_INTEGRATED_MODULE_BINDING_REQUIRED
  return ModuleBindingRequirement::kREQUIRED;
#else
  return ModuleBindingRequirement::kNOT_REQUIRED;
#endif
}

auto ModuleOriginToString(ModuleOrigin origin) -> const char* {
  switch (origin) {
    case ModuleOrigin::kINTEGRATED:
      return "integrated";
    case ModuleOrigin::kEXTERNAL:
      return "external";
  }
  return "external";
}

}  // namespace GpgFrontend::Module
