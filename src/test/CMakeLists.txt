# Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
#
# This file is part of GpgFrontend.
#
# GpgFrontend is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# GpgFrontend is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
#
# The initial version of the source code is inherited from
# the gpg4usb project, which is under GPL-3.0-or-later.
#
# All the source code of GpgFrontend was modified and released by
# Saturneric <eric@bktus.com> starting on May 12, 2021.
#
# SPDX-License-Identifier: GPL-3.0-or-later

# Configure the tests
include(CTest)
enable_testing()
find_package(GTest REQUIRED)

# The core's tests, which gf_core_tests runs without an interface. The GnuPG
# engine's own tests only where it is compiled in.
aux_source_directory(./core CORE_TEST_SOURCE)
if(GF_ENGINE_GNUPG)
  aux_source_directory(./core/gpg CORE_TEST_SOURCE)
endif()
aux_source_directory(./core/rpgp CORE_TEST_SOURCE)
# The interface logic below both interfaces, tested without either of them.
aux_source_directory(./shell CORE_TEST_SOURCE)
if(GF_ENGINE_GNUPG)
  aux_source_directory(./shell/gpg CORE_TEST_SOURCE)
endif()

# The core's own test program: the application's startup on a plain
# QCoreApplication, so what passes here does not depend on gf_ui. The
# libsecret candidate ordering it tests comes in with gf_boot.
add_executable(gf_core_tests runner/main.cpp GpgFrontendTest.cpp
  ${CORE_TEST_SOURCE})
target_compile_definitions(gf_core_tests PRIVATE GF_TEST_PRIVATE
  GF_TEST_EXPORT= GF_TEST_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_precompile_headers(gf_core_tests PRIVATE GpgFrontendTest.h)
target_link_libraries(gf_core_tests PRIVATE GTest::gtest gf_core gf_shell gf_boot
  gf_res Qt::Network)
add_test(NAME CoreTests COMMAND gf_core_tests)

# gfpipe end to end with the real git (GpgCoreEngineKeyPackageTest.cpp).
if(TARGET gfpipe)
  add_dependencies(gf_core_tests gfpipe)
  target_compile_definitions(gf_core_tests PRIVATE
    GF_TEST_GFPIPE="$<TARGET_FILE:gfpipe>")
endif()

# The module tools' command lines (GpgCoreTestModulePackagerCli.cpp).
if(TARGET gf_module_packager)
  add_dependencies(gf_core_tests gf_module_packager)
  target_compile_definitions(gf_core_tests PRIVATE
    GF_TEST_MODULE_PACKAGER="$<TARGET_FILE:gf_module_packager>")
endif()
if(TARGET gf_module_externalize)
  add_dependencies(gf_core_tests gf_module_externalize)
  target_compile_definitions(gf_core_tests PRIVATE
    GF_TEST_MODULE_EXTERNALIZE="$<TARGET_FILE:gf_module_externalize>")
endif()
if(TARGET gf_module_keygen)
  add_dependencies(gf_core_tests gf_module_keygen)
  target_compile_definitions(gf_core_tests PRIVATE
    GF_TEST_MODULE_KEYGEN="$<TARGET_FILE:gf_module_keygen>")
endif()

# The phone application's own tests.
if(GF_BUILD_MOBILE)
  add_subdirectory(mob)
endif()

# The rest needs the desktop application.
if(NOT GF_BUILD_DESKTOP)
  return()
endif()

# The tests that need the interface or the module SDK, which `gpgfrontend -t`
# runs. The harness is compiled into both programs; neither holds state the
# other needs to see.
aux_source_directory(./host TEST_SOURCE)
aux_source_directory(./ui TEST_SOURCE)
aux_source_directory(. TEST_SOURCE)
# the core fixtures, which host and ui tests use as well
list(APPEND TEST_SOURCE core/GFCoreTest.cpp core/GpgCoreEngineTest.cpp)

# Without the GnuPG engine: no GnuPG fixture, no tests on GnuPG keys, and the
# result-report tests are written in GnuPG's error codes.
if(GF_ENGINE_GNUPG)
  list(APPEND TEST_SOURCE core/gpg/GpgCoreTest.cpp)
else()
  list(REMOVE_ITEM TEST_SOURCE
    ./ui/GFUiInfoBoardRenderTest.cpp
    ./ui/GFUiInfoBoardReportTest.cpp)
endif()

# define test library
register_library(test LIBRARY_TARGET ${TEST_SOURCE})

# The screenshot mode's own tests, with the parts of it they exercise. The
# application compiles the same files; neither copy holds state the other
# needs to see.
if(GPGFRONTEND_BUILD_SCREENSHOT_MODE)
  aux_source_directory(${CMAKE_SOURCE_DIR}/src/shot SCREENSHOT_TEST_SOURCE)
  aux_source_directory(${CMAKE_SOURCE_DIR}/src/shot/scenarios SCREENSHOT_TEST_SOURCE)
  aux_source_directory(${CMAKE_SOURCE_DIR}/src/shot/battle SCREENSHOT_TEST_SOURCE)
  aux_source_directory(${CMAKE_SOURCE_DIR}/src/shot/battle/prim SCREENSHOT_TEST_SOURCE)
  aux_source_directory(${CMAKE_SOURCE_DIR}/src/shot/test SCREENSHOT_TEST_SOURCE)
  target_sources(${LIBRARY_TARGET} PRIVATE ${SCREENSHOT_TEST_SOURCE})
endif()

# Where CMake actually writes the module key list, and how many modules it
# registered.
#
# The agreement test between gf_module_directory_key() and ModuleDirectoryKey()
# used to look beside the test binary, which is `artifacts/` on Ninja and
# `artifacts/bin`, `AppDir/usr/bin` or `build/<config>` everywhere else -- so on
# three of four layouts the only check pinning the two implementations together
# skipped itself and reported success. The path is a fact CMake knows; it is
# passed in rather than guessed at, and an absent file is now a failure instead
# of a skip.
list(LENGTH GPGFRONTEND_MODULE_DIRECTORY_KEYS GF_REGISTERED_MODULE_COUNT)
target_compile_definitions(${LIBRARY_TARGET} PRIVATE
  GF_BUILD_INFO_FILE="${CMAKE_BINARY_DIR}/artifacts/build-info.json"
  GF_REGISTERED_MODULE_COUNT=${GF_REGISTERED_MODULE_COUNT}
  GF_TEST_SENTINEL_FILE="$<TARGET_FILE:gf_mod_test_sentinel>"
  # Two agreement checks need to read files the build owns rather than guess
  # where they are: the capability vocabulary, which exists in both CMake and
  # C++, and the module boundary script, which a test runs over the built
  # natives. Same reasoning as the module key list above -- a path CMake
  # knows is passed in. An absent capability file fails, and so does an
  # absent boundary script or a directory the boundary tests scan.
  GF_TEST_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
  GF_TEST_MODULE_BOUNDARY_SCRIPT="${CMAKE_SOURCE_DIR}/scripts/check_module_boundary.sh"
  # Where the application and the host libraries actually land, so the
  # host-side half of the boundary check looks at this build's binaries
  # rather than at whatever happens to sit beside the test binary.
  GF_TEST_ARTIFACT_DIR="${CMAKE_BINARY_DIR}/artifacts"
  GF_TEST_MODULE_NAMESPACE_ROOT="${GPGFRONTEND_MODULE_NAMESPACE_ROOT}")

# set up pch
target_precompile_headers(${LIBRARY_TARGET} PUBLIC GpgFrontendTest.h)

# link options
target_link_libraries(${LIBRARY_TARGET} PRIVATE GTest::gtest)
target_link_libraries(${LIBRARY_TARGET} PRIVATE gf_core)

# The public PCH above, and Command.cpp, put <gtest/gtest.h> into the
# application's own compiles. GoogleTest stays a private link -- a second
# copy of a static libgtest in the application frees its globals twice at
# exit -- so its headers are passed on alone. They are found without this
# only where GoogleTest sits in a system include directory.
target_include_directories(
  ${LIBRARY_TARGET}
  PUBLIC $<TARGET_PROPERTY:GTest::gtest,INTERFACE_INCLUDE_DIRECTORIES>)

# the ui tests cover the settings page registry and its ordering rules; gf_ui
# already links gf_core, so this is purely additive
target_link_libraries(${LIBRARY_TARGET} PRIVATE gf_ui)

# The module-side SDK, so the C-ABI tests exercise the real wrappers over a
# real minted context rather than only the host half. The ownership rules they
# check are ones modules depend on and cannot check for themselves.
target_link_libraries(${LIBRARY_TARGET} PRIVATE gf_sdk)

# Not registered with CTest: this is a library, run by `gpgfrontend -t`, which
# needs an isolated profile to start headless. scripts/run_tests.sh does that.

# A shared library that writes a file when it is mapped.
#
# It backs the one assertion about module packages that cannot be made any
# other way: that a refused package never has its code executed. Asserting only
# that loading returned an error would pass even if the image had already been
# mapped and its initializers run, so the test needs something whose loading is
# observable from outside the process that loaded it.
#
# Deliberately not a module: it exports no entry point, and the host refuses it
# as one. What is under test is whether its constructor ran.
add_library(gf_mod_test_sentinel SHARED sentinel_module/sentinel.cpp)

set_target_properties(gf_mod_test_sentinel PROPERTIES
  POSITION_INDEPENDENT_CODE ON
  AUTOMOC OFF
  AUTOUIC OFF
  AUTORCC OFF)

# Pinned, not LIBRARY_OUTPUT_DIRECTORY alone.
#
# On Windows a SHARED library's .dll is a RUNTIME output -- LIBRARY_OUTPUT_
# DIRECTORY governs the import library there and nothing else -- so setting
# only that put this fixture in artifacts/bin beside the real libraries, where
# the Windows packaging step's `libgf_*.dll` glob handed it to windeployqt6.
# It is not a Qt executable, windeployqt6 said so, and the build stopped. On
# Linux the .so IS a LIBRARY output, which is why this only ever broke on one
# platform.
# Outside artifacts/, because on Windows artifacts/ IS the payload and this
# fixture is deliberately named so the module machinery treats it as a module
# -- which is exactly why the release gate reports it as a module-shaped
# library outside every namespace. It was being deleted again during staging;
# not putting it there is simpler than removing it afterwards.
gf_pin_output_directory(gf_mod_test_sentinel
  "${CMAKE_BINARY_DIR}/test-bin")

# Not installed: a test fixture is not something a user gets.

# A shared library that imports from the host by name, for the test that the
# module boundary check refuses one (GpgCoreTestModuleEventRegistry.cpp).
# ELF only: a PE image cannot leave a symbol undefined, and the Mach-O linker
# refuses to without a flag the check would then be testing instead.
if(UNIX AND NOT APPLE AND NOT ANDROID)
  add_library(gf_test_boundary_offender SHARED
    boundary_offender/offender.cpp)
  set_target_properties(gf_test_boundary_offender PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    AUTOMOC OFF
    AUTOUIC OFF
    AUTORCC OFF)
  gf_pin_output_directory(gf_test_boundary_offender
    "${CMAKE_BINARY_DIR}/test-bin")
  add_dependencies(${LIBRARY_TARGET} gf_test_boundary_offender)
  target_compile_definitions(${LIBRARY_TARGET} PRIVATE
    GF_TEST_BOUNDARY_OFFENDER="$<TARGET_FILE:gf_test_boundary_offender>")
endif()

# The module-side runtime is only built when modules are, and it is tested
# against stubs rather than against the host -- so it gets its own target
# rather than linking into gf_test.
if(TARGET gf_module_runtime)
  add_subdirectory(mod_rt)
endif()
