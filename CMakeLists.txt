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

cmake_minimum_required(VERSION 3.24)

set(CMAKE_USER_MAKE_RULES_OVERRIDE "${CMAKE_SOURCE_DIR}/cmake/FlagsOverrides.cmake")

if(CMAKE_GENERATOR STREQUAL "Xcode")
  set(XCODE_BUILD 1)
endif()

# The version comes from git tags and nowhere else; see cmake/GitVersion.cmake.
# GF_VERSION is the full SemVer (2.3.0-alpha.12+gabc...), GF_VERSION_CORE the
# X.Y.Z that project() and every numeric consumer takes.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/GitVersion.cmake)
gf_git_version("${CMAKE_CURRENT_SOURCE_DIR}")
# Configured again when git moves, so the version, commit and build id follow
# the work tree rather than the first configure.
gf_git_version_inputs("${CMAKE_CURRENT_SOURCE_DIR}" _gf_version_inputs)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${_gf_version_inputs})
message(STATUS "GpgFrontend Version ${GF_VERSION} (from ${GF_VERSION_SOURCE}, build number ${GF_VERSION_BUILD_NUMBER})")

# define project
project(GpgFrontend
  VERSION ${GF_VERSION_CORE}
  DESCRIPTION "A modern, cross-platform OpenPGP tool with a unique dual-engine core."
  HOMEPAGE_URL "https://gpgfrontend.bktus.com"
  LANGUAGES CXX C)

# show cmake version
message(STATUS "GpgFrontend Build Configuration Started CMAKE Version ${CMAKE_VERSION}")

include(CheckIncludeFiles)
include(CheckIncludeFileCXX)
include(CheckFunctionExists)
include(CheckSymbolExists)
include(CheckTypeSize)
include(CheckLibraryExists)
include(CheckCXXSourceCompiles)

# generate compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# general build options
option(GPGFRONTEND_BUILD_APP_FOR_PACKAGE "Allow generating an installable package(DEB or RPM)." OFF)
option(GPGFRONTEND_ENABLE_ASAN "Enable ASAN for memory testing" OFF)
# The android flavor has no modules; asking for them there is an error below.
if(GPGFRONTEND_BUILD_FLAVOR STREQUAL "android")
  set(_gf_build_modules_default OFF)
else()
  set(_gf_build_modules_default ON)
endif()
option(GPGFRONTEND_BUILD_MODULES "Build Modules" ${_gf_build_modules_default})
# A package for a system package manager installs into a fixed prefix, so it
# strips the RPATH unless told otherwise.
option(GPGFRONTEND_BUILD_STRIP_RPATH "Strip RPATH from binaries for packaging"
  ${GPGFRONTEND_BUILD_APP_FOR_PACKAGE})
option(GPGFRONTEND_BUILD_SCREENSHOT_MODE "Build the hidden --screenshot mode that renders UI states for the user manual" OFF)
option(GPGFRONTEND_BUILD_TESTS "Build the unit tests and the -t test mode (requires GoogleTest)" OFF)

# Release channel. "release" is an official stable build; "nightly" is every
# other one (nightlies, PR builds, local development) and is marked "Testing".
set(_gf_build_modes nightly release)
set(GPGFRONTEND_BUILD_MODE "nightly"
  CACHE STRING "nightly | release")
set_property(CACHE GPGFRONTEND_BUILD_MODE PROPERTY STRINGS ${_gf_build_modes})

# What kind of distribution this is: "installed" uses the OS user-data
# location, "portable" keeps its data beside the application, "sandbox" is the
# Mac App Store build (Xcode only), "flatpak" is the Flathub build, "android"
# is the rPGP-only core for the Android app. Which modules ship is decided by it
# as well (modules/src/CMakeLists.txt).
set(_gf_build_flavors installed portable sandbox flatpak android)
set(GPGFRONTEND_BUILD_FLAVOR "installed"
  CACHE STRING "installed | portable | sandbox | flatpak | android")
set_property(CACHE GPGFRONTEND_BUILD_FLAVOR PROPERTY STRINGS ${_gf_build_flavors})

# xcode build options
set(GPGFRONTEND_XCODE_TEAM_ID "NONE" CACHE STRING "GpgFrontend Apple Team ID")
set(GPGFRONTEND_XCODE_CODE_SIGN_IDENTITY "NONE" CACHE STRING "GpgFrontend Signing Certificate")

# Options replaced by GPGFRONTEND_BUILD_MODE and GPGFRONTEND_BUILD_FLAVOR.
# GPGFRONTEND_BUILD_STABLE is gone: ignoring it would quietly build a release
# command line as a nightly ("Testing", its own profile), so it stops the
# configure and names what replaced it.
if(DEFINED GPGFRONTEND_BUILD_STABLE)
  unset(GPGFRONTEND_BUILD_STABLE CACHE)
  message(FATAL_ERROR "GPGFRONTEND_BUILD_STABLE is gone: pass "
    "-DGPGFRONTEND_BUILD_MODE=release (or nightly) instead")
endif()

macro(_gf_migrate_legacy_flavor_option legacy_option flavor)
  if(DEFINED ${legacy_option})
    message(DEPRECATION "${legacy_option} is replaced by "
      "GPGFRONTEND_BUILD_FLAVOR=${flavor}")
    if(${legacy_option})
      if(NOT GPGFRONTEND_BUILD_FLAVOR MATCHES "^(installed|${flavor})$")
        message(FATAL_ERROR "${legacy_option}=ON contradicts "
          "GPGFRONTEND_BUILD_FLAVOR=${GPGFRONTEND_BUILD_FLAVOR}")
      endif()
      set(GPGFRONTEND_BUILD_FLAVOR "${flavor}"
        CACHE STRING "installed | portable | sandbox | flatpak | android"
        FORCE)
    endif()
    unset(${legacy_option} CACHE)
  endif()
endmacro()

_gf_migrate_legacy_flavor_option(GPGFRONTEND_BUILD_PORTABLE portable)
_gf_migrate_legacy_flavor_option(GPGFRONTEND_XCODE_ENABLE_SANDBOX sandbox)

if(NOT GPGFRONTEND_BUILD_MODE IN_LIST _gf_build_modes)
  message(FATAL_ERROR "Unknown GPGFRONTEND_BUILD_MODE "
    "\"${GPGFRONTEND_BUILD_MODE}\"; expected one of: ${_gf_build_modes}")
endif()

if(NOT GPGFRONTEND_BUILD_FLAVOR IN_LIST _gf_build_flavors)
  message(FATAL_ERROR "Unknown GPGFRONTEND_BUILD_FLAVOR "
    "\"${GPGFRONTEND_BUILD_FLAVOR}\"; expected one of: ${_gf_build_flavors}")
endif()

if(GPGFRONTEND_BUILD_FLAVOR STREQUAL "sandbox" AND NOT XCODE_BUILD)
  message(FATAL_ERROR
    "GPGFRONTEND_BUILD_FLAVOR=sandbox requires the Xcode generator")
endif()

# How this build reaches its users, which decides what the update check may
# offer it: the file to download, and later whether it may update itself. Each
# packaging leg names its own; a store, a distribution or Flatpak updates the
# application itself, and a build from a checkout ("source") is only ever
# shown a notice. The flavor fixes some of them, and refuses the rest.
set(_gf_install_kinds appimage appimage-portable msi msix portable-zip dmg mas
  flatpak distro android source)
if(GPGFRONTEND_BUILD_FLAVOR STREQUAL "sandbox")
  set(_gf_install_kind_default mas)
elseif(GPGFRONTEND_BUILD_FLAVOR STREQUAL "flatpak")
  set(_gf_install_kind_default flatpak)
elseif(GPGFRONTEND_BUILD_FLAVOR STREQUAL "android")
  set(_gf_install_kind_default android)
elseif(GPGFRONTEND_BUILD_APP_FOR_PACKAGE)
  set(_gf_install_kind_default distro)
else()
  set(_gf_install_kind_default source)
endif()
set(GPGFRONTEND_INSTALL_KIND "${_gf_install_kind_default}"
  CACHE STRING "How the build is packaged: ${_gf_install_kinds}")
set_property(CACHE GPGFRONTEND_INSTALL_KIND PROPERTY STRINGS ${_gf_install_kinds})
if(NOT GPGFRONTEND_INSTALL_KIND IN_LIST _gf_install_kinds)
  message(FATAL_ERROR "Unknown GPGFRONTEND_INSTALL_KIND "
    "\"${GPGFRONTEND_INSTALL_KIND}\"; expected one of: ${_gf_install_kinds}")
endif()
set(_gf_install_kind_flavor
  "mas=sandbox" "flatpak=flatpak" "android=android"
  "appimage-portable=portable" "portable-zip=portable"
  "appimage=installed" "msi=installed" "msix=installed" "dmg=installed"
  "distro=installed")
foreach(_gf_pair IN LISTS _gf_install_kind_flavor)
  string(REPLACE "=" ";" _gf_pair "${_gf_pair}")
  list(GET _gf_pair 0 _gf_kind)
  list(GET _gf_pair 1 _gf_flavor)
  if(GPGFRONTEND_INSTALL_KIND STREQUAL _gf_kind AND
     NOT GPGFRONTEND_BUILD_FLAVOR STREQUAL _gf_flavor)
    message(FATAL_ERROR "GPGFRONTEND_INSTALL_KIND=${_gf_kind} needs "
      "GPGFRONTEND_BUILD_FLAVOR=${_gf_flavor}, not ${GPGFRONTEND_BUILD_FLAVOR}")
  endif()
endforeach()
message(STATUS "GpgFrontend Install Kind: ${GPGFRONTEND_INSTALL_KIND}")

# check options
option(GPGFRONTEND_LINK_GPGME_INTO_CORE "Statically link GpgME into the core library" OFF)

# Which engines and which programs the flavor builds. The android and sandbox
# flavors are rPGP-only, so they need neither GpgME, libassuan nor
# libgpg-error. The android flavor builds the phone application (src/mob)
# instead of the desktop one.
set(GF_ENGINE_GNUPG 1)
set(GF_BUILD_DESKTOP 1)
set(GF_BUILD_MOBILE 0)
if(GPGFRONTEND_BUILD_FLAVOR STREQUAL "android")
  set(GF_ENGINE_GNUPG 0)
  set(GF_BUILD_DESKTOP 0)
  set(GF_BUILD_MOBILE 1)
  set(_gf_refused_options GPGFRONTEND_BUILD_MODULES
    GPGFRONTEND_LINK_GPGME_INTO_CORE GPGFRONTEND_BUILD_SCREENSHOT_MODE)
elseif(GPGFRONTEND_BUILD_FLAVOR STREQUAL "sandbox")
  set(GF_ENGINE_GNUPG 0)
  # The App Store build is always a store submission: the screenshot mode (a
  # demo keyring driven from the command line) has no place in it.
  set(_gf_refused_options GPGFRONTEND_LINK_GPGME_INTO_CORE
    GPGFRONTEND_BUILD_SCREENSHOT_MODE)
endif()
# An Android target is only ever the android flavor's core.
if(ANDROID AND NOT GPGFRONTEND_BUILD_FLAVOR STREQUAL "android")
  message(FATAL_ERROR "An Android build needs GPGFRONTEND_BUILD_FLAVOR=android")
endif()
foreach(_gf_option IN LISTS _gf_refused_options)
  if(${_gf_option})
    message(FATAL_ERROR "${_gf_option}=ON contradicts "
      "GPGFRONTEND_BUILD_FLAVOR=${GPGFRONTEND_BUILD_FLAVOR}")
  endif()
endforeach()

# MinGW only: a runtime DLL that cannot be found fails the build, because the
# result would not start on a machine without MSYS2. A development build may
# downgrade that to a warning; a release never should.
option(GPGFRONTEND_DEPLOY_ALLOW_UNRESOLVED_DLLS
  "MinGW: warn instead of failing when a runtime DLL cannot be resolved (development only)" OFF)

# Module native-binding policy, for INTEGRATED modules only.
#
# Integrated modules ship inside this distribution, so what protects them is
# whatever protects the distribution: Apple's signature and Library Validation
# on macOS, an immutable image on AppImage, the package manager elsewhere. The
# per-file cryptographic binding on top of that is therefore a policy choice,
# and it is not free -- binding exact ELF bytes is what makes linuxdeployqt,
# patchelf, dh_strip and rpmbuild all invalidate a descriptor.
#
# External modules are NOT governed by this. They always require a binding;
# see ModuleHostPolicy.h.
#
# OFF is the default because it is right for a developer tree and an ordinary
# local install. Official Windows and AppImage releases MUST set REQUIRED, and
# prove they did by passing --require-binding to verify-module-set.
set(GPGFRONTEND_INTEGRATED_MODULE_NATIVE_BINDING "OFF" CACHE STRING
  "Whether integrated module descriptors must bind their entry native: OFF or REQUIRED")
set_property(CACHE GPGFRONTEND_INTEGRATED_MODULE_NATIVE_BINDING
  PROPERTY STRINGS "OFF" "REQUIRED")

# The algorithm is an ASSERTION, not a choice.
#
# Which algorithm is usable is already fixed by the platform: the PE image
# digest is computed by a Windows-only OS API, and a full-file digest cannot
# survive Authenticode. AUTO means "the mode this platform mandates". Naming
# one explicitly states an intent that must match, so a release leg says what
# it expects and a silent platform-detection change becomes a configure error
# rather than a quietly weaker binding.
set(GPGFRONTEND_INTEGRATED_MODULE_BINDING_ALGORITHM "AUTO" CACHE STRING
  "Assert which binding algorithm integrated modules use: AUTO, FILE_SHA256 or PE_AUTHENTICODE_SHA256")
set_property(CACHE GPGFRONTEND_INTEGRATED_MODULE_BINDING_ALGORITHM
  PROPERTY STRINGS "AUTO" "FILE_SHA256" "PE_AUTHENTICODE_SHA256")

if(GPGFRONTEND_BUILD_APP_FOR_PACKAGE)
  set(BUILD_APP_FOR_PACKAGE 1)

  if(NOT DEFINED CMAKE_INSTALL_PREFIX OR CMAKE_INSTALL_PREFIX STREQUAL "")
    set(CMAKE_INSTALL_PREFIX "/usr/local" CACHE PATH "Normal installing path" FORCE)
  endif()

  set(PACKAGING_INSTALL_PREFIX "/usr" CACHE PATH "Prefix by packaging")
endif()

if(GPGFRONTEND_BUILD_MODULES)
  set(BUILD_MODULES 1)
endif()

if(GPGFRONTEND_BUILD_STRIP_RPATH)
  set(BUILD_STRIP_RPATH 1)
else()
  set(BUILD_STRIP_RPATH 0)
endif()

if(GPGFRONTEND_LINK_GPGME_INTO_CORE)
  set(BUILD_AND_STATIC_LINK_GPGME 1)
else()
  set(BUILD_AND_STATIC_LINK_GPGME 0)
endif()

if(GPGFRONTEND_BUILD_FLAVOR STREQUAL "sandbox")
  set(APPLE_SANDBOX 1)
endif()

# C++

# options for ccache
find_program(CCACHE_PROGRAM ccache)

if(CCACHE_PROGRAM)
  message(STATUS "Find ccache: ${CCACHE_PROGRAM}, which will be used to speed up compilation.")
  set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}" CACHE STRING "" FORCE)
  set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}" CACHE STRING "" FORCE)
endif()

# detect compiler
if("${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang" OR "${CMAKE_CXX_COMPILER_ID}" STREQUAL "AppleClang")
  # using clang
  if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9.0)
    message(FATAL_ERROR "Clang version must be at least 9.0!")
  endif()

  message(STATUS "Build System Using Compiler CLANG, VERSION: ${CMAKE_CXX_COMPILER_VERSION}")
  set(USING_COMPILER_CLANG 1)

elseif("${CMAKE_CXX_COMPILER_ID}" STREQUAL "GNU")
  # using gcc
  if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 8.0)
    message(FATAL_ERROR "GCC version must be at least 8.0!")
  endif()

  message(STATUS "Build System Using Compiler GCC, VERSION: ${CMAKE_CXX_COMPILER_VERSION}")

elseif("${CMAKE_CXX_COMPILER_ID}" STREQUAL "Intel")
  # using Intel C++
  message(FATAL_ERROR "Intel C++ is not supported.")

elseif("${CMAKE_CXX_COMPILER_ID}" STREQUAL "MSVC")
  # using Visual Studio C++
  message(FATAL_ERROR "MSVC is not supported.")
else()
  # using a unknown compiler
  message(FATAL_ERROR "Compiler: ${CMAKE_CXX_COMPILER_ID} is not supported.")
endif()

# Using Standard C++-17 (Consider compatibility)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# CMake
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Check Env Variables Before Configuring
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "Release")
endif()

# DEBUG only for the Debug configuration; every optimised one (Release,
# RelWithDebInfo, MinSizeRel, or a distribution's own "None") is a RELEASE
# build. Decided per configuration, so a multi-config generator (Xcode) gets
# the right one for each, as GF_BUILD_DEBUG already does.
add_compile_definitions($<IF:$<CONFIG:Debug>,DEBUG,RELEASE>)

# if enable ASAN
if(GPGFRONTEND_ENABLE_ASAN)
  # check compiler
  if(NOT(("${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang") OR("${CMAKE_CXX_COMPILER_ID}" STREQUAL "AppleClang")))
    message(FATAL_ERROR "Use GPGFRONTEND_ENABLE_ASAN only when using the clang compiler.")
  endif()

  add_compile_options(-fsanitize=address -fsanitize-recover=address)
  add_link_options(-fsanitize=address -fsanitize-recover=address)

  set(ENABLE_ASAN 1)
endif()

# Hardening: what a distribution would add, applied by default so every build
# (AppImage, MSI, DMG, a source build) gets it. Each flag is only added when
# the toolchain takes it, and FORTIFY only for optimised code without a
# sanitizer and when the flags in use do not choose a level already.
option(GPGFRONTEND_ENABLE_HARDENING
  "Stack protector, _FORTIFY_SOURCE, full RELRO, CET and DEP/ASLR link flags" ON)
if(GPGFRONTEND_ENABLE_HARDENING)
  include(CheckCXXCompilerFlag)
  include(CheckLinkerFlag)

  check_cxx_compiler_flag(-fstack-protector-strong GF_HAVE_STACK_PROTECTOR)
  if(GF_HAVE_STACK_PROTECTOR)
    add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:-fstack-protector-strong>)
    # The link line too: MinGW resolves __stack_chk_fail through libssp.
    add_link_options(-fstack-protector-strong)
  endif()

  set(_gf_user_flags "${CMAKE_C_FLAGS} ${CMAKE_CXX_FLAGS} $ENV{CPPFLAGS}")
  if(NOT ENABLE_ASAN AND NOT _gf_user_flags MATCHES "-fsanitize"
     AND NOT _gf_user_flags MATCHES "_FORTIFY_SOURCE" AND NOT MINGW)
    set(_gf_fortify "$<AND:$<COMPILE_LANGUAGE:C,CXX>,$<NOT:$<CONFIG:Debug>>>")
    add_compile_options("$<${_gf_fortify}:-U_FORTIFY_SOURCE>"
      "$<${_gf_fortify}:-D_FORTIFY_SOURCE=2>")
  endif()

  if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|i[3-6]86)$"
     AND NOT APPLE)
    check_cxx_compiler_flag(-fcf-protection=full GF_HAVE_CF_PROTECTION)
    if(GF_HAVE_CF_PROTECTION)
      add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:-fcf-protection=full>)
    endif()
  endif()

  if(UNIX AND NOT APPLE)
    # ELF: full RELRO, so the GOT is read-only after relocation.
    check_linker_flag(CXX "LINKER:-z,relro,-z,now" GF_HAVE_RELRO_NOW)
    if(GF_HAVE_RELRO_NOW)
      add_link_options("LINKER:-z,relro,-z,now")
    endif()
  elseif(MINGW)
    # PE: DEP and (high-entropy) ASLR. Recent binutils default to them; older
    # ones do not.
    foreach(_gf_pe_flag dynamicbase nxcompat high-entropy-va)
      string(MAKE_C_IDENTIFIER "GF_HAVE_PE_${_gf_pe_flag}" _gf_pe_var)
      check_linker_flag(CXX "LINKER:--${_gf_pe_flag}" ${_gf_pe_var})
      if(${_gf_pe_var})
        add_link_options("LINKER:--${_gf_pe_flag}")
      endif()
    endforeach()
  endif()
endif()

if(LINUX)
  string(TOLOWER "${CMAKE_PROJECT_NAME}" APP_NAME)
else()
  set(APP_NAME "${CMAKE_PROJECT_NAME}")
endif()

string(TOLOWER "${APP_NAME}" APP_NAME_LOWER)

# Get Git Information, both from cmake/GitVersion.cmake. The commit is the one
# the version was derived from, so a source archive (no .git) still names it
# through the VERSION file. The branch is the one the version rules read:
# GPGFRONTEND_VERSION_REF, else the runner's GITHUB_REF (a CI checkout is
# detached), else the work tree's branch.
set(GIT_COMMIT_HASH "${GF_VERSION_COMMIT}")
set(GIT_BRANCH_NAME "${GF_VERSION_REF}")

set(BUILD_VERSION ${PROJECT_VERSION}_${CMAKE_SYSTEM}_${CMAKE_SYSTEM_PROCESSOR}_${CMAKE_BUILD_TYPE})
set(GIT_VERSION ${GIT_BRANCH_NAME}_${GIT_COMMIT_HASH})
string(TIMESTAMP BUILD_TIMESTAMP UTC)

# Convert BUILD_VERSION and GIT_VERSION to lowercase
string(TOLOWER "${BUILD_VERSION}" BUILD_VERSION)
string(TOLOWER "${GIT_VERSION}" GIT_VERSION)

message(STATUS "GpgFrontend Build Timestamp ${BUILD_TIMESTAMP}")
message(STATUS "GpgFrontend Build Version ${BUILD_VERSION}")
message(STATUS "GpgFrontend Git Repo Version ${GIT_VERSION}")

# support for dymatic libraries
include(GenerateExportHeader)

# Windows
if(MINGW)
  message(STATUS "GpgFrontend Configuration For OS Platform Microsoft Windows")
  message(STATUS "Build Environment MINGW")

  # The MSYS2 environment's own prefix, as its shell names it: /ucrt64 in
  # the UCRT64 shell the Windows builds use.
  if(DEFINED ENV{MSYSTEM_PREFIX})
    set(GF_MSYS2_PREFIX "$ENV{MSYSTEM_PREFIX}")
  else()
    set(GF_MSYS2_PREFIX "/ucrt64")
  endif()

  include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
    ${GF_MSYS2_PREFIX}/include
  )
  # No directory of the source tree: whatever lies there would be linked,
  # and searched at run time, before the libraries the build makes.
  link_directories(
    ${GF_MSYS2_PREFIX}/lib
  )

  # Http Request User Agent
  set(HTTP_REQUEST_USER_AGENT "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:123.0) Gecko/20100101 Firefox/123.0")
endif()

# macOS
if(APPLE)
  message(STATUS "GpgFrontend Configuration For OS Platform MacOS")

  if(XCODE_BUILD)
    # For macOS sandbox, we need to define APPLE_SANDBOX for the source code to
    # conditionally compile the code related to sandbox, and we also need to
    # link the Security framework for the sandbox entitlements.
    if(APPLE_SANDBOX)
      add_compile_definitions(APPLE_SANDBOX)
    endif()
  endif()

  include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
    /usr/local/include
    /opt/homebrew/include
  )
  link_directories(
    /usr/local/lib
    /opt/homebrew/lib
  )

  # Http Request User Agent
  set(HTTP_REQUEST_USER_AGENT "Mozilla/5.0 (Macintosh; Intel Mac OS X 14.3; rv:123.0) Gecko/20100101 Firefox/123.0")
endif()

# Android is a Unix that is not Linux here: no host include or library paths,
# and the NDK's own C++ library rather than libstdc++.
if(UNIX AND NOT APPLE AND NOT ANDROID)
  set(LINUX TRUE)
endif()

if(ANDROID)
  message(STATUS "GpgFrontend Configuration For OS Platform Android")

  include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
  )

  # Every shared object is linked for 16 KB pages, which Android 15 and later
  # devices may use and Google Play requires.
  add_link_options("LINKER:-z,max-page-size=16384")

  # Types are compared by name, as libstdc++ does on Linux, not by the address
  # of their RTTI. A type with no virtual function (GFBuffer) has a copy of its
  # RTTI in every library that uses it, and Qt loads each bundled library on its
  # own, so each binds to its own copy: a result gf_core builds would then fail
  # DataObject::Check() and std::any_cast in the application.
  add_compile_definitions(_LIBCPP_TYPEINFO_COMPARISON_IMPLEMENTATION=2)
endif()

if(LINUX)
  message(STATUS "GpgFrontend Configuration For OS Platform Linux")

  if(USING_COMPILER_CLANG)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-stdlib=libstdc++>)
  endif()

  include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
  )

  # The target system, not the build host's uname: they differ when cross
  # building.
  if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    message(STATUS "FreeBSD BOX")
    add_compile_definitions(FREEBSD)
    set(FREEBSD TRUE)

    # Packages install under /usr/local there, which the compiler and the
    # linker do not search on their own. On Linux they do, and naming it here
    # put /usr/local/lib into the run path of every binary of a build that
    # keeps its link path (a nightly), ahead of the libraries it ships. No
    # directory of the source tree either: a library dropped there was loaded
    # instead of the build's own.
    include_directories(/usr/local/include)
    link_directories(/usr/local/lib)
  endif()

  # Http Request User Agent
  set(HTTP_REQUEST_USER_AGENT "Mozilla/5.0 (X11; Ubuntu; Linux x86_64; rv:123.0) Gecko/20100101 Firefox/123.0")
endif()

# Minimum supported Qt version: 6.5 (LTS), for what everything builds on.
find_package(Qt6 6.5 COMPONENTS Core Gui Network LinguistTools Xml Sql REQUIRED)

# The desktop application: widgets.
if(GF_BUILD_DESKTOP)
  find_package(Qt6 6.5 COMPONENTS Widgets PrintSupport REQUIRED)
endif()

# The phone application: Qt Quick, from the oldest open-source Qt whose Android
# libraries run on 16 KB-page devices and target API 36 (6.8 stopped at 6.8.3,
# 4 KB aligned). Svg draws the icons, and linking it is what makes
# androiddeployqt ship the svg image format plugin.
if(GF_BUILD_MOBILE)
  find_package(Qt6 6.10 COMPONENTS Qml Quick QuickControls2 Svg REQUIRED)
endif()

# Qt configuration
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_AUTOUIC_SEARCH_PATHS} ${CMAKE_SOURCE_DIR}/ui)

# For instance in order to select the highest version one
SET(CMAKE_FIND_PACKAGE_SORT_ORDER NATURAL)
SET(CMAKE_FIND_PACKAGE_SORT_DIRECTION DEC)
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

# Output Env Variables
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Build C Flags: ${CMAKE_C_FLAGS}")
message(STATUS "Build C++ Flags: ${CMAKE_CXX_FLAGS}")

# Decide the name of the app
set(GPGFRONTEND_APP_BASE_DISPLAY_NAME "GpgFrontend")

if(APPLE_SANDBOX)
  set(GPGFRONTEND_APP_BASE_DISPLAY_NAME "GpgFrontend Lite")
endif()

set(GPGFRONTEND_APP_DISPLAY_NAME "${GPGFRONTEND_APP_BASE_DISPLAY_NAME}")

# Non-stable builds (nightly / local development / any untagged build) are
# marked "Testing" so users can tell them apart from official releases. Stable
# release builds set -DGPGFRONTEND_BUILD_MODE=release. This is decoupled from the
# git branch name on purpose: in the trunk model, `main` (the next minor) and
# every release/X.Y branch (fixes for one series) produce nightlies, and a
# vX.Y.Z tag on either produces a release, so the branch name cannot
# distinguish the two. CI builds a release/X.Y push (the beta channel) as a
# release as well (`gfrelease ci build-mode`). Only nightlies have their own
# identity and profile.
# A screenshot build shows the name users see:
# the manual's images are of the release, and only the display name changes,
# never the profile name below.
if(GPGFRONTEND_BUILD_MODE STREQUAL "release")
  set(GPGFRONTEND_BUILD_STABLE_INT 1)
else()
  set(GPGFRONTEND_BUILD_STABLE_INT 0)
endif()

if(NOT GPGFRONTEND_BUILD_STABLE_INT AND NOT GPGFRONTEND_BUILD_SCREENSHOT_MODE)
  set(GPGFRONTEND_APP_DISPLAY_NAME
    "${GPGFRONTEND_APP_BASE_DISPLAY_NAME} Testing")
endif()

message(STATUS "App Display Name: ${GPGFRONTEND_APP_DISPLAY_NAME}")

# The profile name is the on-disk and registry identifier: it decides
# QCoreApplication::applicationName(), and through it the QSettings scope and
# the AppLocalData directory that holds secure/app.key and data_objs/. A
# non-stable build must not share those with an installed release -- running a
# nightly against a stable profile has silently rewritten and garbage-collected
# it. Deliberately spelled without a space, since it becomes a directory
# component and a Windows registry key.
if(GPGFRONTEND_BUILD_STABLE_INT)
  set(GPGFRONTEND_APP_PROFILE_NAME "${CMAKE_PROJECT_NAME}")
else()
  set(GPGFRONTEND_APP_PROFILE_NAME "${CMAKE_PROJECT_NAME}Testing")
endif()

message(STATUS "App Profile Name: ${GPGFRONTEND_APP_PROFILE_NAME}")

# The screenshot mode drives the UI from the command line against a demo
# keyring. It has no place in a release, so a stable build refuses it outright
# rather than shipping it disabled.
if(GPGFRONTEND_BUILD_SCREENSHOT_MODE AND GPGFRONTEND_BUILD_STABLE_INT)
  message(FATAL_ERROR
    "GPGFRONTEND_BUILD_SCREENSHOT_MODE cannot be combined with GPGFRONTEND_BUILD_MODE=release")
endif()

# The tests link into the application (gf_test, the -t mode, the test seams
# behind GPGFRONTEND_BUILD_TESTS) and are installed and deployed with it, so a
# build that is shipped must not have them. A nightly package ships too: only
# a build from a checkout, or the android flavor's host tree that runs the
# phone's tests, may have them.
if(GPGFRONTEND_BUILD_TESTS AND (GPGFRONTEND_BUILD_STABLE_INT
   OR GPGFRONTEND_BUILD_APP_FOR_PACKAGE
   OR GPGFRONTEND_BUILD_FLAVOR STREQUAL "sandbox"
   OR NOT GPGFRONTEND_INSTALL_KIND MATCHES "^(source|android)$"))
  message(FATAL_ERROR "GPGFRONTEND_BUILD_TESTS cannot be combined with "
    "GPGFRONTEND_BUILD_MODE=release, GPGFRONTEND_BUILD_APP_FOR_PACKAGE, the "
    "sandbox flavor or GPGFRONTEND_INSTALL_KIND=${GPGFRONTEND_INSTALL_KIND}: "
    "the test library and its seams would ship")
endif()

# Every target sees whether the tests are built, so a test seam in a library
# (a setter that swaps a root key source, an asset root, a clock) can be
# compiled only into a tree that has them: #ifdef GF_BUILD_TESTS.
if(GPGFRONTEND_BUILD_TESTS)
  add_compile_definitions(GF_BUILD_TESTS=1)
endif()

# The screenshot mode's own tests are compiled into gf_test, so it cannot be
# built without the tests.
if(GPGFRONTEND_BUILD_SCREENSHOT_MODE AND NOT GPGFRONTEND_BUILD_TESTS)
  message(FATAL_ERROR
    "GPGFRONTEND_BUILD_SCREENSHOT_MODE requires GPGFRONTEND_BUILD_TESTS")
endif()

# Whether this artifact keeps its data beside itself rather than in the OS
# user-data location. A build option rather than anything discovered at run
# time: it decides which directory holds the user's keys, so it must not be
# switchable by dropping a file next to the binary, and a portable release is a
# separately packaged artifact anyway.
if(GPGFRONTEND_BUILD_FLAVOR STREQUAL "portable")
  set(GPGFRONTEND_BUILD_PORTABLE_INT 1)
else()
  set(GPGFRONTEND_BUILD_PORTABLE_INT 0)
endif()

# The module ABI generation, bumped BY HAND on any breaking change. It lives
# here rather than only in GFSDKBuildInfo.h.in because the packaging function
# has to stamp it into every manifest, and a number written down twice is a
# number that will eventually disagree with itself.
set(GF_SDK_ABI_VERSION 4)
set(GF_SDK_ABI_MIN_SUPPORTED 4)

# ---------------------------------------------------------------------------
# Product build identity
# ---------------------------------------------------------------------------
#
# A pure function of PRODUCT configuration. Deliberately NOT a function of who
# ran the build or when: no run id, no run attempt, no runner image, no
# timestamp, no nonce. A CI retry of the same commit must produce the same
# Host and the same descriptors, because nothing a user can observe differs.
#
# It is therefore NOT a unique instance identifier either. Two build trees with
# the same configuration share a build id and are told apart by their keys,
# which is the pair that actually identifies an instance: (build id, public
# key). Execution identity -- run id, runner image -- belongs in a provenance
# record, not in a compiled byte.
set(GPGFRONTEND_BUILD_REPOSITORY "saturneric/GpgFrontend"
  CACHE STRING "The repository this build claims to come from")
# The ref is not a cache entry: one would keep the branch of the first
# configure for the life of the tree. Pass GPGFRONTEND_VERSION_REF to name it.
unset(GPGFRONTEND_BUILD_REF CACHE)
set(GPGFRONTEND_BUILD_REF "${GIT_BRANCH_NAME}")
message(STATUS "GpgFrontend Build Flavor: ${GPGFRONTEND_BUILD_FLAVOR}")
message(STATUS "GpgFrontend Build Mode: ${GPGFRONTEND_BUILD_MODE}")

# The target platform, not the host one: a cross build names what it built
# for. The build id, build-info.json and every module package manifest
# (cmake/ModuleRegistry.cmake) take it from here.
if(WIN32)
  set(GF_TARGET_OS "windows")
elseif(APPLE)
  set(GF_TARGET_OS "macos")
else()
  set(GF_TARGET_OS "linux")
endif()

set(_gf_build_qt "${Qt6_VERSION}")

# Newline-joined and hashed, so adding an input later cannot silently collide
# with an existing key by concatenating differently.
string(JOIN "\n" _gf_build_identity
  "${GPGFRONTEND_BUILD_REPOSITORY}"
  "${GIT_COMMIT_HASH}"
  "${GPGFRONTEND_BUILD_REF}"
  "${GF_TARGET_OS}"
  "${CMAKE_SYSTEM_PROCESSOR}"
  "${GPGFRONTEND_BUILD_FLAVOR}"
  "${GPGFRONTEND_BUILD_MODE}"
  "${CMAKE_BUILD_TYPE}"
  "${GF_SDK_ABI_VERSION}"
  "${_gf_build_qt}")
string(SHA256 _gf_build_identity_digest "${_gf_build_identity}")
string(SUBSTRING "${_gf_build_identity_digest}" 0 32 _gf_build_identity_short)
set(GPGFRONTEND_BUILD_ID "gfb1-${_gf_build_identity_short}")
message(STATUS "GpgFrontend Build ID: ${GPGFRONTEND_BUILD_ID}")

set(GF_MODULE_BUILD_KEY_DIR "${CMAKE_BINARY_DIR}/.module-build-key")
set(GF_MODULE_TRUST_ROOT_SOURCE
  "${CMAKE_BINARY_DIR}/generated/ModuleTrustRootGenerated.cpp")

# Validate and resolve the integrated binding policy, once, here -- so that
# every consumer (gf_core's compile definition, the packager command line, the
# CI gates) is reading one already-checked answer rather than re-deciding.
if(GPGFRONTEND_INTEGRATED_MODULE_NATIVE_BINDING STREQUAL "REQUIRED")
  set(GF_INTEGRATED_MODULE_BINDING_REQUIRED 1)
elseif(GPGFRONTEND_INTEGRATED_MODULE_NATIVE_BINDING STREQUAL "OFF")
  set(GF_INTEGRATED_MODULE_BINDING_REQUIRED 0)
else()
  message(FATAL_ERROR
    "GPGFRONTEND_INTEGRATED_MODULE_NATIVE_BINDING must be OFF or REQUIRED, "
    "not \"${GPGFRONTEND_INTEGRATED_MODULE_NATIVE_BINDING}\"")
endif()

# The one mode this target platform mandates. macOS has none: its modules are
# signed by Apple with the application's own identity and enforced at map time,
# so the descriptor makes no claim about their bytes at all.
if(WIN32)
  set(GF_INTEGRATED_MODULE_BINDING_ALGORITHM "PE_AUTHENTICODE_SHA256")
elseif(APPLE)
  set(GF_INTEGRATED_MODULE_BINDING_ALGORITHM "NONE")
else()
  set(GF_INTEGRATED_MODULE_BINDING_ALGORITHM "FILE_SHA256")
endif()

if(GF_INTEGRATED_MODULE_BINDING_REQUIRED
  AND GF_INTEGRATED_MODULE_BINDING_ALGORITHM STREQUAL "NONE")
  message(FATAL_ERROR
    "GPGFRONTEND_INTEGRATED_MODULE_NATIVE_BINDING=REQUIRED cannot be honoured "
    "on macOS: there is no entry binding mode on this platform. Apple code "
    "signing and Library Validation provide executable integrity instead.")
endif()

if(NOT GPGFRONTEND_INTEGRATED_MODULE_BINDING_ALGORITHM STREQUAL "AUTO"
  AND NOT GPGFRONTEND_INTEGRATED_MODULE_BINDING_ALGORITHM
  STREQUAL GF_INTEGRATED_MODULE_BINDING_ALGORITHM)
  message(FATAL_ERROR
    "GPGFRONTEND_INTEGRATED_MODULE_BINDING_ALGORITHM asserts "
    "\"${GPGFRONTEND_INTEGRATED_MODULE_BINDING_ALGORITHM}\", but this platform "
    "mandates \"${GF_INTEGRATED_MODULE_BINDING_ALGORITHM}\". The algorithm "
    "follows the platform; this setting exists to state an expectation, not "
    "to choose one.")
endif()

message(STATUS
  "Integrated module native binding: "
  "${GPGFRONTEND_INTEGRATED_MODULE_NATIVE_BINDING} "
  "(${GF_INTEGRATED_MODULE_BINDING_ALGORITHM})")

# Set build information. Generated into this build tree, mirroring src/, and
# never into the source tree: two build trees (a desktop and an android one,
# say) would otherwise overwrite each other's copy and rebuild everything on
# every configure. BEFORE, so a copy an older configure left in src/ cannot
# shadow it.
set(GF_GENERATED_SOURCE_DIR "${CMAKE_BINARY_DIR}/src")
configure_file(${CMAKE_SOURCE_DIR}/src/GpgFrontend.h.in
  ${GF_GENERATED_SOURCE_DIR}/GpgFrontend.h @ONLY)
configure_file(${CMAKE_SOURCE_DIR}/src/GpgFrontendBuildInfo.h.in
  ${GF_GENERATED_SOURCE_DIR}/GpgFrontendBuildInfo.h @ONLY)
configure_file(${CMAKE_SOURCE_DIR}/src/sdk/GFSDKBuildInfo.h.in
  ${GF_GENERATED_SOURCE_DIR}/sdk/GFSDKBuildInfo.h @ONLY)
include_directories(BEFORE ${GF_GENERATED_SOURCE_DIR})

# configure plist for macOS bundle
if(APPLE)
  if(APPLE_SANDBOX)
    configure_file(${CMAKE_SOURCE_DIR}/resource/plist/ExportOptionsSandbox.plist.in ${CMAKE_BINARY_DIR}/ExportOptions.plist @ONLY)
  else()
    configure_file(${CMAKE_SOURCE_DIR}/resource/plist/ExportOptions.plist.in ${CMAKE_BINARY_DIR}/ExportOptions.plist @ONLY)
  endif()
endif()

# binary and libraries output path
if(XCODE_BUILD)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE})
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE})
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE})
elseif(MINGW)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/artifacts/bin)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/artifacts/bin)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/artifacts/bin)
else()
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/artifacts)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/artifacts)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/artifacts)
endif()

# Where host build tools go, and deliberately NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY.
#
# That variable follows the layout: on an AppImage build it is the AppDir's
# usr/bin, on MinGW it is artifacts/bin. Letting the tools follow it had two
# consequences, both bad. gf_module_packager and gf_module_keygen ended up
# INSIDE the AppDir, so a build tool would have shipped in the AppImage; and
# every caller outside CMake -- the CI audit, seal and finalize steps -- had to
# know which layout was in effect to find the tool at all, which is exactly the
# kind of thing that is discovered in CI rather than at the desk.
#
# One fixed path instead. These are host tools: they run on the machine doing
# the build, and where the application's files go is none of their business.
#
# Windows is the exception, and not by preference. gf_module_packager links
# gf_core, and Windows has no rpath: a DLL is found in the executable's own
# directory or on PATH, and nothing else. A tool in its own directory simply
# cannot start -- `0xc0000135`, STATUS_DLL_NOT_FOUND, from a ninja edge that
# says nothing about which DLL. ELF and Mach-O both carry a build rpath, so
# everywhere else the tools can live wherever is tidiest.
if(MINGW)
  set(GPGFRONTEND_HOST_TOOL_DIR "${CMAKE_BINARY_DIR}/artifacts/bin")
else()
  set(GPGFRONTEND_HOST_TOOL_DIR "${CMAKE_BINARY_DIR}/artifacts/tools")
endif()

message(STATUS "Host build tools: ${GPGFRONTEND_HOST_TOOL_DIR}")

# Published in build-info.json, with everything else a CI step needs.

# Put a target's output exactly where it is told, on every generator.
#
# A multi-config generator -- Xcode, Visual Studio -- appends the
# configuration name to RUNTIME_OUTPUT_DIRECTORY unless the per-config
# property is set too. So `.../native` quietly becomes
# `.../native/RelWithDebInfo`, which breaks two things that are not obviously
# related: the CI steps that look for a host tool at a fixed path, and module
# loading itself, because the Host requires a module's entry native to be a
# DIRECT child of its namespace's native directory.
#
# Single-config generators leave CMAKE_CONFIGURATION_TYPES empty and the loop
# does nothing, so this is free on Ninja and Makefiles.
function(gf_pin_output_directory target dir)
  # ARCHIVE as well as RUNTIME and LIBRARY. On MinGW the import library
  # (`*.dll.a`) is an ARCHIVE output, so leaving it unpinned scattered import
  # libraries into the old flat `artifacts/bin/modules/` while the DLLs went to
  # their namespaces -- files nothing cleans up and nothing needs.
  set_target_properties(${target} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${dir}"
    LIBRARY_OUTPUT_DIRECTORY "${dir}"
    ARCHIVE_OUTPUT_DIRECTORY "${dir}")

  foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
    string(TOUPPER "${config}" config_upper)
    set_target_properties(${target} PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY_${config_upper} "${dir}"
      LIBRARY_OUTPUT_DIRECTORY_${config_upper} "${dir}"
      ARCHIVE_OUTPUT_DIRECTORY_${config_upper} "${dir}")
  endforeach()
endfunction()

# The module namespace root: one `<key>/{module.gfmodule,native/}` per module.
#
# Every layout but the AppImage uses the build tree's own artifacts directory,
# which is also what a development run discovers -- the dev tree IS the
# deployment tree, so a developer exercises the same resolution a user does.
if(NOT DEFINED GPGFRONTEND_MODULE_NAMESPACE_ROOT)
  set(GPGFRONTEND_MODULE_NAMESPACE_ROOT "${CMAKE_BINARY_DIR}/artifacts/modules")
endif()

message(STATUS "Module namespace root: ${GPGFRONTEND_MODULE_NAMESPACE_ROOT}")

# Before the rpath below and before any subdirectory: both read
# CMAKE_INSTALL_LIBDIR, and modules/ is configured ahead of src/. Including it
# later left the install rpath and the module install destination resolving
# against an empty variable.
include(GNUInstallDirs)

# Whether the install rpath also carries the directories the build linked
# from (/opt/Qt/..., a Homebrew prefix). That lets a local `cmake --install` of
# a development tree start against a Qt outside the system paths, but it bakes
# the build machine's paths into what is installed, so a release leaves it out.
if(GPGFRONTEND_BUILD_MODE STREQUAL "release")
  set(_gf_rpath_link_path_default OFF)
else()
  set(_gf_rpath_link_path_default ON)
endif()
option(GPGFRONTEND_INSTALL_RPATH_USE_LINK_PATH
  "Add the link directories (e.g. a Qt outside the system paths) to the install rpath"
  ${_gf_rpath_link_path_default})

# rpath
if(BUILD_STRIP_RPATH)
  set(CMAKE_SKIP_INSTALL_RPATH TRUE)
  unset(CMAKE_INSTALL_RPATH CACHE)
  set(CMAKE_BUILD_WITH_INSTALL_RPATH FALSE)
else()
  if(XCODE_BUILD)
    set(CMAKE_MACOSX_RPATH TRUE)
    set(CMAKE_INSTALL_RPATH "@executable_path/../Frameworks")
  else()
    set(CMAKE_SKIP_INSTALL_RPATH FALSE)

    # Relative to the binary, not to the prefix that happened to be configured.
    #
    # This was "${CMAKE_INSTALL_PREFIX}/lib", which is frozen at configure
    # time -- so `cmake --install --prefix /somewhere/else` produced a tree
    # whose own binary looked for its libraries under the ORIGINAL prefix and
    # could not start. The module verification at the end of the install still
    # passed, because it runs the build tree's tool rather than the installed
    # application, so the failure only appeared when someone ran it.
    #
    # $ORIGIN/../lib covers <prefix>/bin -> <prefix>/lib, and the absolute
    # libdir stays for a multilib install where that is not the same place.
    set(CMAKE_INSTALL_RPATH
      "$ORIGIN/../lib;$ORIGIN/../${CMAKE_INSTALL_LIBDIR};${CMAKE_INSTALL_PREFIX}/lib")
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH
      ${GPGFRONTEND_INSTALL_RPATH_USE_LINK_PATH})
  endif()
endif()

add_subdirectory(third_party)

# The engine's C++ header (core/GFCoreRust.h), which rust/build.rs generates,
# goes beside this tree's other generated headers rather than into src/: two
# build trees would otherwise share one copy, and a read-only checkout could
# not build. Everything that includes it already has GF_GENERATED_SOURCE_DIR
# on its include path, ahead of src/.
corrosion_set_env_vars(gf_rust GFR_HEADER_DIR=${GF_GENERATED_SOURCE_DIR}/core)

# single source of truth for the UI locales shared by the app and all modules
include(${CMAKE_SOURCE_DIR}/cmake/Translations.cmake)

# gf_add_module() (cmake/ModuleRegistry.cmake) appends to these cache lists,
# so every configure starts them empty: a renamed or deleted module, or a tree
# reconfigured without modules, must not keep the last run's entries, or the
# install rules and build-info.json would name modules that are no longer
# built. Cleared here, once, before any module is added.
set(GPGFRONTEND_MODULE_TARGETS "" CACHE INTERNAL "All modules" FORCE)
set(GPGFRONTEND_MODULE_DIRECTORY_KEYS "" CACHE INTERNAL
  "module id=directory key, as CMake derives them" FORCE)

if(BUILD_MODULES)
  # Module-side code is configured without the host tree on its include path.
  # The directory-wide include_directories() above put src/, the generated
  # src/ and third_party/ there, and a subdirectory inherits them: a module
  # could then include core/ or ui/ headers, and an inline host helper would
  # compile and link with no check noticing. The SDK reaches modules through
  # gf_sdk_headers, and anything else they need through their own targets.
  # The platform's system directories stay.
  get_property(_gf_host_include_dirs DIRECTORY PROPERTY INCLUDE_DIRECTORIES)
  set(_gf_module_include_dirs ${_gf_host_include_dirs})
  list(REMOVE_ITEM _gf_module_include_dirs
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/third_party"
    "${GF_GENERATED_SOURCE_DIR}")
  set_property(DIRECTORY PROPERTY INCLUDE_DIRECTORIES
    "${_gf_module_include_dirs}")

  # Before modules/, because every module links it.
  add_subdirectory(src/mod_rt)
  include(${CMAKE_SOURCE_DIR}/cmake/ModuleRegistry.cmake)
  add_subdirectory(modules)

  # The host's own directories inherit the full path again.
  set_property(DIRECTORY PROPERTY INCLUDE_DIRECTORIES
    "${_gf_host_include_dirs}")
endif()

# A namespace no module of this configure stages is left over from another
# branch, a renamed module or an earlier configure with more modules. Module
# discovery and the release gates walk every namespace under the root, so a
# stray one is loaded, verified and counted as if it were built here. Only the
# build tree's own root is pruned: one set from outside may be shared.
if(GPGFRONTEND_MODULE_NAMESPACE_ROOT STREQUAL
   "${CMAKE_BINARY_DIR}/artifacts/modules")
  set(_gf_staged_keys "")
  foreach(_gf_pair IN LISTS GPGFRONTEND_MODULE_DIRECTORY_KEYS)
    string(REGEX REPLACE "^.*=" "" _gf_key "${_gf_pair}")
    list(APPEND _gf_staged_keys "${_gf_key}")
  endforeach()
  file(GLOB _gf_namespaces LIST_DIRECTORIES true
    "${GPGFRONTEND_MODULE_NAMESPACE_ROOT}/*")
  foreach(_gf_namespace IN LISTS _gf_namespaces)
    get_filename_component(_gf_key "${_gf_namespace}" NAME)
    if(IS_DIRECTORY "${_gf_namespace}" AND
       NOT _gf_key IN_LIST _gf_staged_keys)
      message(STATUS "Removing stale module namespace: ${_gf_key}")
      file(REMOVE_RECURSE "${_gf_namespace}")
    endif()
  endforeach()
endif()

# register_library() accumulates into this cache variable and nothing ever
# clears it, so a library that is removed or renamed lingers in an existing
# build directory and reappears in install(TARGETS ...) as a target that no
# longer exists. Reset it here, once, before anything registers itself.
set(GPGFRONTEND_LIBRARY_TARGETS "" CACHE INTERNAL "All libraries" FORCE)

add_subdirectory(src)

# The module test binaries, registered by gf_register_module_test(). Removed
# when there are none, so a tree reconfigured without tests does not keep
# running a stale list.
#
# A multi-config generator (Xcode, Visual Studio, Ninja Multi-Config) resolves
# $<TARGET_FILE> once per configuration, and one output path would then be
# written with different content per configuration, which is a generate-time
# error. There the list goes beside that configuration's binaries instead.
get_property(gf_module_tests GLOBAL PROPERTY GPGFRONTEND_MODULE_TEST_TARGETS)
get_property(gf_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
set(gf_module_test_list "${CMAKE_BINARY_DIR}/test-bin/module-tests.list")

if(gf_module_tests)
  set(gf_module_test_lines "")

  foreach(gf_test IN LISTS gf_module_tests)
    string(APPEND gf_module_test_lines "$<TARGET_FILE:${gf_test}>\n")
  endforeach()

  set(gf_module_test_output "${gf_module_test_list}")

  if(gf_multi_config)
    set(gf_module_test_output
      "${CMAKE_BINARY_DIR}/test-bin/$<CONFIG>/module-tests.list")
  endif()

  file(GENERATE OUTPUT "${gf_module_test_output}"
    CONTENT "${gf_module_test_lines}")
else()
  file(REMOVE "${gf_module_test_list}")
endif()

# ---------------------------------------------------------------------------
# One file that says what this build is and where it put things.
#
# It replaces four generated files and, more to the point, the places that
# ignored them: the module count was re-derived in eleven workflow shells, the
# host tool path in eight (each appending ".exe" by hand), the module root was
# hardcoded in seventeen, and the project version was scraped out of this very
# file with a regular expression.
#
# Deliberately dumb and internal. It is ephemeral build metadata -- not a
# runtime input, not signed, not a versioned public schema, not a compatibility
# surface. Nothing at runtime reads it and nothing should start.
#
# There is deliberately NO architecture here. CMake says `aarch64` where the
# project says `arm64`, and normalising it in CMake would be a second
# implementation of NormalizeManifestArch() that could drift from the first.
# `gf_module_packager host-info` already answers it, from that one
# implementation, and the two workflow steps that need it keep asking it.
#
# file(GENERATE) rather than file(WRITE): the library names are generator
# expressions, and only the generate step can resolve them.
set(gf_deployable_library_files)

foreach(gf_library_target IN LISTS GPGFRONTEND_LIBRARY_TARGETS)
  list(APPEND gf_deployable_library_files
    "\"$<TARGET_FILE_NAME:${gf_library_target}>\"")
endforeach()

set(gf_module_entries)

foreach(gf_pair IN LISTS GPGFRONTEND_MODULE_DIRECTORY_KEYS)
  string(FIND "${gf_pair}" "=" gf_at)
  string(SUBSTRING "${gf_pair}" 0 ${gf_at} gf_id)
  math(EXPR gf_at "${gf_at} + 1")
  string(SUBSTRING "${gf_pair}" ${gf_at} -1 gf_key)
  list(APPEND gf_module_entries "    \"${gf_id}\": \"${gf_key}\"")
endforeach()

list(LENGTH gf_module_entries GPGFRONTEND_MODULE_COUNT)
string(REPLACE ";" ",\n" gf_module_json "${gf_module_entries}")

file(GENERATE
  OUTPUT "${CMAKE_BINARY_DIR}/artifacts/build-info.json"
  CONTENT "{
  \"project_version\": \"${GF_VERSION}\",
  \"version_core\": \"${GF_VERSION_CORE}\",
  \"version_filesafe\": \"${GF_VERSION_FILESAFE}\",
  \"version_series\": \"${GF_VERSION_SERIES}\",
  \"build_number\": ${GF_VERSION_BUILD_NUMBER},
  \"commit\": \"${GF_VERSION_COMMIT}\",
  \"identity\": \"$<IF:${GPGFRONTEND_BUILD_STABLE_INT},stable,testing>\",
  \"install_kind\": \"${GPGFRONTEND_INSTALL_KIND}\",
  \"build_id\": \"${GPGFRONTEND_BUILD_ID}\",
  \"host_os\": \"${GF_TARGET_OS}\",
  \"host_tool_dir\": \"${GPGFRONTEND_HOST_TOOL_DIR}\",
  \"module_packager\": \"${GPGFRONTEND_HOST_TOOL_DIR}/gf_module_packager${CMAKE_EXECUTABLE_SUFFIX}\",
  \"module_externalize\": \"${GPGFRONTEND_HOST_TOOL_DIR}/gf_module_externalize${CMAKE_EXECUTABLE_SUFFIX}\",
  \"module_namespace_root\": \"${GPGFRONTEND_MODULE_NAMESPACE_ROOT}\",
  \"module_count\": ${GPGFRONTEND_MODULE_COUNT},
  \"modules\": {
${gf_module_json}
  },
  \"deployable_libraries\": [$<JOIN:${gf_deployable_library_files},, >]
}
")
