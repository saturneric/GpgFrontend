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

#
if(APPLE)
  add_compile_definitions("_GNU_SOURCE")
endif()

# Introduce GpgME. 1.24.0 is the first with GPGME_CREATE_ADSK, which the
# GnuPG engine uses; an older one fails at configure time with its version
# rather than later in the compiler. A build that links the bundled copy finds
# the system's here too, whatever its age, so the floor is not asked of it.
if(GF_ENGINE_GNUPG)
  if(BUILD_AND_STATIC_LINK_GPGME)
    find_package(Gpgme REQUIRED)
  else()
    find_package(Gpgme 1.24.0 REQUIRED)
  endif()
endif()

# Introduce libsodium
# Note: We use libsodium for some non-OpenPGP related cryptographic operations,
# such as hashing and key derivation, to avoid the usage of newer OpenSSL APIs
# that may not be available in the system OpenSSL library, which can cause
# compatibility issues and conflicts with other software that relies on the
# system OpenSSL.
#
# Android builds it from source instead (third_party/CMakeLists.txt).
if(NOT TARGET sodium)
  find_package(Sodium REQUIRED)
endif()

# add libraries
include(${CMAKE_SOURCE_DIR}/cmake/LibraryRegistry.cmake)
if(CMAKE_CROSSCOMPILING)
  # gf_module_keygen would be built for the target and cannot run here. A
  # cross build builds no modules, so there is nothing to sign: gf_core is
  # built without a module-build key (GF_NO_MODULE_BUILD_KEY, see
  # core/module/ModuleTrustRoot.cpp), and an integrated module, should one
  # ever be offered, fails closed.
  if(GPGFRONTEND_BUILD_MODULES)
    message(FATAL_ERROR "A cross build cannot build modules: "
      "gf_module_keygen has to run on the build machine")
  endif()
  set(GF_HAS_MODULE_BUILD_KEY OFF)
  add_custom_target(gf_module_trust_root)
else()
  set(GF_HAS_MODULE_BUILD_KEY ON)

  # Before core, because core compiles what it produces. See its CMakeLists.
  add_subdirectory(tools/module_keygen)

  # The module-build trust root, generated before core compiles it.
  #
  # The command is NOT marked as always-out-of-date: gf_module_keygen rewrites
  # the source only when the key or the build id actually changed, so a
  # rebuild does not relink the world. What it will do is refuse, loudly, if
  # the seed and the already-generated trust root have fallen out of step --
  # see its Decide().
  add_custom_command(
    OUTPUT "${GF_MODULE_TRUST_ROOT_SOURCE}"
    COMMAND gf_module_keygen
      --key-dir "${GF_MODULE_BUILD_KEY_DIR}"
      --source-out "${GF_MODULE_TRUST_ROOT_SOURCE}"
      --build-id "${GPGFRONTEND_BUILD_ID}"
    DEPENDS gf_module_keygen
    COMMENT "Module-build key for ${GPGFRONTEND_BUILD_ID}"
    VERBATIM)

  add_custom_target(gf_module_trust_root
    DEPENDS "${GF_MODULE_TRUST_ROOT_SOURCE}")
endif()

# Install information the core reads (GlobalSettingStation, the module
# bindings), so every flavor generates it, before the core is built.
include(GNUInstallDirs)
configure_file(${CMAKE_SOURCE_DIR}/src/GpgFrontendBuildInstallInfo.h.in
  ${GF_GENERATED_SOURCE_DIR}/GpgFrontendBuildInstallInfo.h @ONLY)

add_subdirectory(core)
add_subdirectory(boot)
# The interface logic both the desktop and the phone are built on.
add_subdirectory(shell)
if(GF_BUILD_DESKTOP)
  add_subdirectory(ui)
  add_subdirectory(sdk)
  add_subdirectory(tools)
  # The command-line tool for key packages; it links no gf_core. Not for the
  # App Store: every program in its bundle must be sandboxed, and a sandboxed
  # gfpipe could not read the key package folder it is copied into.
  if(NOT GPGFRONTEND_BUILD_FLAVOR STREQUAL "sandbox")
    add_subdirectory(pipe)
  endif()
endif()
# The unit tests are opt-in: a build without them needs no GoogleTest, and the
# application then has no -t mode.
if(GPGFRONTEND_BUILD_TESTS)
  add_subdirectory(test)
endif()
add_subdirectory(res)

# The phone application, on the same core.
if(GF_BUILD_MOBILE)
  add_subdirectory(mob)
endif()

# Everything below is the desktop application and its packaging.
if(NOT GF_BUILD_DESKTOP)
  return()
endif()

# Collecting sources file of app
aux_source_directory(. APP_SOURCE)

# Make app build with resources
set(APP_ICON_RESOURCE_WINDOWS "${CMAKE_SOURCE_DIR}/gpgfrontend.rc")
set_property(SOURCE ${APP_ICON_RESOURCE_WINDOWS} APPEND PROPERTY OBJECT_DEPENDS
  ${CMAKE_SOURCE_DIR}/gpgfrontend.ico)
# The static Qt resources (resource/qrc/*.qrc) now live in the gf_res shared
# library (see src/res/); only the platform icon artifacts remain attached to
# the executable.
set(RESOURCE_FILES ${APP_ICON_RESOURCE_WINDOWS})

if(XCODE_BUILD)
  # macOS bundle icon
  set(GPGFRONTEND_MACOS_ICON ${CMAKE_SOURCE_DIR}/gpgfrontend.icns)
  set_source_files_properties(${GPGFRONTEND_MACOS_ICON} PROPERTIES
    MACOSX_PACKAGE_LOCATION "Resources")

  # standard app bundle packing
  add_executable(${APP_NAME} MACOSX_BUNDLE ${GPGFRONTEND_MACOS_ICON} ${APP_SOURCE} ${RESOURCE_FILES})

  # set bundle properties
  # Derived from the version (cmake/GitVersion.cmake): it orders as SemVer
  # does, so App Store Connect and a later Sparkle feed see every newer build
  # as greater. It is the Android build number plus 10^12, which keeps it above
  # the %Y%m%d%H%M timestamps earlier bundles were uploaded with.
  set(MACOSX_APP_BUILD_NUMBER "${GF_VERSION_APPLE_BUILD_NUMBER}")
  set(MACOSX_APP_BUNDLE_ID "com.bktus.gpgfrontend")

  if(APPLE_SANDBOX)
    message(STATUS "Build Application With App Sandbox")
    set(CUSTOM_ATTRIBUTE_ENABLE_APP_SANDBOX "Yes")
    set(APP_ENTITLEMENTS_FILE "${CMAKE_SOURCE_DIR}/resource/entitlements/Sandbox.entitlements")
    set(PROVISIONING_PROFILE_NAME "GpgFrontend_Mac_App_Store_Profile")

    # The sandboxed build ships without profiles -- Launch Services will not
    # pass arguments on behalf of a sandboxed process, so the second instance
    # that opening one depends on can never be told which profile it is for.
    # Claiming the document type would still put this application on a .gfp
    # file's "Open with" menu, and it would then ignore what it was handed.
    set(GPGFRONTEND_BUNDLE_DOCUMENT_TYPES "")
    message(STATUS "Bundle Document Types: none (.gfp not claimed)")
  else()
    message(STATUS "Build Application Without App Sandbox")
    set(CUSTOM_ATTRIBUTE_ENABLE_APP_SANDBOX "No")
    set(APP_ENTITLEMENTS_FILE "${CMAKE_SOURCE_DIR}/resource/entitlements/Normal.entitlements")
    set(PROVISIONING_PROFILE_NAME "GpgFrontend")

    # Expanded here rather than left to the Info.plist pass: that pass
    # substitutes the template once, so a ${...} arriving through a substitution
    # would reach the built plist verbatim.
    file(READ
      "${CMAKE_SOURCE_DIR}/resource/plist/BundleDocumentTypes.plist.in"
      GPGFRONTEND_BUNDLE_DOCUMENT_TYPES)
    string(CONFIGURE "${GPGFRONTEND_BUNDLE_DOCUMENT_TYPES}"
      GPGFRONTEND_BUNDLE_DOCUMENT_TYPES)
    message(STATUS "Bundle Document Types: .gfp claimed")
  endif()

  set_target_properties(${APP_NAME} PROPERTIES
    BUNDLE True
    MACOSX_BUNDLE_GUI_IDENTIFIER ${MACOSX_APP_BUNDLE_ID}
    MACOSX_BUNDLE_BUNDLE_NAME ${GPGFRONTEND_APP_DISPLAY_NAME}
    MACOSX_BUNDLE_DISPLAY_NAME ${GPGFRONTEND_APP_DISPLAY_NAME}
    MACOSX_BUNDLE_LONG_VERSION_STRING ${BUILD_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${GF_VERSION_CORE}
    MACOSX_BUNDLE_BUNDLE_VERSION ${MACOSX_APP_BUILD_NUMBER}
    MACOSX_BUNDLE_COPYRIGHT "GPL-3.0"
    MACOSX_BUNDLE_INFO_STRING "An OpenPGP Crypto Tool"
    MACOSX_BUNDLE_ICON_FILE "gpgfrontend.icns"
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/resource/plist/MacOSXBundleInfo.plist.in
    XCODE_ATTRIBUTE_INSTALL_PATH "$(LOCAL_APPS_DIR)"
    XCODE_ATTRIBUTE_SKIP_INSTALL "NO"
    XCODE_ATTRIBUTE_OTHER_CODE_SIGN_FLAGS "--deep"
    XCODE_ATTRIBUTE_CODE_SIGN_ENTITLEMENTS "${APP_ENTITLEMENTS_FILE}"
    XCODE_ATTRIBUTE_ENABLE_APP_SANDBOX "${CUSTOM_ATTRIBUTE_ENABLE_APP_SANDBOX}"
    XCODE_ATTRIBUTE_ENABLE_HARDENED_RUNTIME "Yes"
    XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "${GPGFRONTEND_XCODE_CODE_SIGN_IDENTITY}"
    XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual"
    XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${GPGFRONTEND_XCODE_TEAM_ID}"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${MACOSX_APP_BUNDLE_ID}"
    XCODE_ATTRIBUTE_PROVISIONING_PROFILE_SPECIFIER "${PROVISIONING_PROFILE_NAME}"
  )
elseif(MINGW)
  add_executable(${APP_NAME} WIN32 ${APP_SOURCE} ${RESOURCE_FILES})
else()
  add_executable(${APP_NAME} ${APP_SOURCE} ${RESOURCE_FILES})
endif()

# using c++ standard 17
target_compile_features(${APP_NAME} PUBLIC cxx_std_17)

if(MINGW)
  # The third-party DLLs beside the executable, derived from the import tables
  # of what was built rather than listed by hand. See
  # cmake/MinGWRuntimeDeploy.cmake.
  execute_process(
    COMMAND cygpath -m ${GF_MSYS2_PREFIX}/bin
    OUTPUT_VARIABLE MSYS64_BIN_PATH
    RESULT_VARIABLE _gf_cygpath_result
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )
  if(NOT _gf_cygpath_result EQUAL 0 OR NOT IS_DIRECTORY "${MSYS64_BIN_PATH}")
    message(FATAL_ERROR
      "cannot locate the MSYS2 MinGW runtime: `cygpath -m ${GF_MSYS2_PREFIX}/bin` "
      "gave '${MSYS64_BIN_PATH}' (exit ${_gf_cygpath_result}). Build from an "
      "MSYS2 UCRT64 shell.")
  endif()

  # Copying DLLs from one MinGW while compiling with another is a build that
  # starts on this machine and crashes on the next one.
  get_filename_component(_gf_compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
  string(TOLOWER "${_gf_compiler_dir}" _gf_compiler_key)
  string(TOLOWER "${MSYS64_BIN_PATH}" _gf_runtime_key)
  if(NOT _gf_compiler_key STREQUAL _gf_runtime_key
     AND EXISTS "${_gf_compiler_dir}/libstdc++-6.dll")
    message(FATAL_ERROR
      "the compiler (${CMAKE_CXX_COMPILER}) belongs to a different MinGW than "
      "the runtime that would be deployed (${MSYS64_BIN_PATH})")
  endif()

  # The application, every registered library and every module: the same
  # registries the install rules and build-info.json are built from.
  set(_gf_runtime_targets ${APP_NAME})
  foreach(_gf_target IN LISTS GPGFRONTEND_LIBRARY_TARGETS GPGFRONTEND_MODULE_TARGETS)
    if(TARGET ${_gf_target})
      list(APPEND _gf_runtime_targets ${_gf_target})
    endif()
  endforeach()

  include(${CMAKE_SOURCE_DIR}/cmake/MinGWRuntimeDeploy.cmake)
  gf_add_mingw_runtime_deploy(gf_deploy_runtime
    TARGETS ${_gf_runtime_targets}
    SEARCH_DIRS "${MSYS64_BIN_PATH}"
    DESTINATION "$<TARGET_FILE_DIR:${APP_NAME}>"
    # No EXTRA_DLLS: nothing shipped loads a DLL by name that its import
    # table does not already name. The one candidate was Qt's OpenSSL TLS
    # backend, which loads libssl and libcrypto at runtime (MSYS2 builds Qt
    # with openssl, not openssl-linked). windeployqt does not ship that
    # backend, so Qt's TLS on Windows is Schannel, the system's own; the
    # smoke test pins that. OpenSSL still ships where m_email imports it.
    ALLOW_UNRESOLVED ${GPGFRONTEND_DEPLOY_ALLOW_UNRESOLVED_DLLS})
endif()

# link options for GpgFrontend
target_link_libraries(${APP_NAME} gf_core gf_boot gf_ui gf_res)

# GF_BUILD_TESTS itself is defined for every target by the top-level file.
if(GPGFRONTEND_BUILD_TESTS)
  target_link_libraries(${APP_NAME} gf_test)
endif()

# The screenshot mode lives in its own directory so that a build without the
# option compiles none of it; aux_source_directory(.) above never sees it.
if(GPGFRONTEND_BUILD_SCREENSHOT_MODE)
  aux_source_directory(shot SCREENSHOT_SOURCE)
  aux_source_directory(shot/scenarios SCREENSHOT_SOURCE)
  aux_source_directory(shot/battle SCREENSHOT_SOURCE)
  aux_source_directory(shot/battle/prim SCREENSHOT_SOURCE)
  aux_source_directory(shot/app SCREENSHOT_SOURCE)
  target_sources(${APP_NAME} PRIVATE ${SCREENSHOT_SOURCE})
  target_compile_definitions(${APP_NAME} PRIVATE GF_SCREENSHOT_MODE=1)
endif()

# The host half of the SDK: the GFHostApi primitives. An OBJECT library,
# so it lands inside this binary and its bridge installer needs no
# dynamic visibility. Exactly one binary may link it.
target_link_libraries(${APP_NAME} gf_host_api)

# link OpenSSL for secure mechanism
target_link_libraries(${APP_NAME} sodium)

if(NOT (MINGW OR WIN32 OR APPLE))
  target_link_libraries(${APP_NAME} pthread)
endif()

# i18n support (translation resources) now lives in the gf_res shared library;
# see src/res/CMakeLists.txt.

include(GNUInstallDirs)

#
# Install generated libraries and application
#
message(STATUS "Registered libraries: ${GPGFRONTEND_LIBRARY_TARGETS}")

# The libraries the Windows packaging step deploys Qt dependencies for.
#
# It used to glob `artifacts/bin/libgf_*.dll`, which was chosen so that a newly
# registered library could not be forgotten -- a good instinct with a sharp
# edge: the glob matches by NAME, and anything else whose name begins with
# `libgf_` and is not a Qt executable stops the build. A test fixture did
# exactly that.
#
# Written out here instead, from the list CMake already maintains. Same
# property -- a new library is picked up without anyone remembering -- without
# the guess about what a filename means.
# The deployable library names are published in build-info.json.
message(STATUS "Registered modules: ${GPGFRONTEND_MODULE_TARGETS}")

# gfpipe goes with the application, where KeyPackageOperator::BundledGfPipe()
# looks: in a macOS bundle's Contents/Helpers, else beside the application in
# bin/ ($APPDIR/usr/bin in an AppImage, /app/bin in a Flatpak).
if(TARGET gfpipe)
  add_dependencies(${APP_NAME} gfpipe)
  if(APPLE)
    add_custom_command(TARGET ${APP_NAME} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_BUNDLE_CONTENT_DIR:${APP_NAME}>/Helpers"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:gfpipe>"
        "$<TARGET_BUNDLE_CONTENT_DIR:${APP_NAME}>/Helpers/gfpipe"
      VERBATIM)
  endif()
endif()

if(XCODE_BUILD)
  install(TARGETS ${APP_NAME}
    BUNDLE DESTINATION /Applications
  )

  # The module descriptors and natives are placed into the bundle by the
  # workflow, not by Xcode.
  #
  # `MACOSX_PACKAGE_LOCATION` was the obvious way and is not a reliable one
  # here: `xcodebuild archive` redirects SKIP_INSTALL products into DerivedData
  # and leaves symlinks behind, which is how the module natives ended up as
  # links into a path that existed only during one CI job. Placing both halves
  # of a namespace in one shell step, after the deployment steps have finished
  # rewriting those files, is predictable in a way that fighting Xcode's
  # product placement is not.
  #
  # The dependency stays: it is what makes the archive build the descriptors
  # at all, since the scheme only builds what GpgFrontend depends on.
  foreach(module_target IN LISTS GPGFRONTEND_MODULE_TARGETS)
    add_dependencies(${APP_NAME} ${module_target}_package)
  endforeach()

  set_target_properties(${APP_NAME} PROPERTIES
    XCODE_EMBED_FRAMEWORKS "${GPGFRONTEND_LIBRARY_TARGETS}"
  )
else()
  install(TARGETS ${APP_NAME} ${GPGFRONTEND_LIBRARY_TARGETS}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
endif()

#
# Install resources and translation
#
install(FILES ${CMAKE_SOURCE_DIR}/TRANSLATORS
  DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/${APP_NAME_LOWER})

#
# License and documentation
#
install(FILES "${CMAKE_SOURCE_DIR}/COPYING"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/licenses/${APP_NAME_LOWER}"
  COMPONENT runtime)

# The bundled JetBrains Mono NL is OFL-1.1, not GPL, and its license has to
# travel with it. It is also embedded as ":/fonts/OFL.txt" -- that copy is the
# one that reaches the macOS .app and the Windows MSI, neither of which runs
# these install() rules. RENAME because a bare OFL.txt in a licenses directory
# says nothing about which font it covers.
install(FILES "${CMAKE_SOURCE_DIR}/resource/lfs/fonts/OFL.txt"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/licenses/${APP_NAME_LOWER}"
  RENAME "OFL-1.1-JetBrainsMono.txt"
  COMPONENT runtime)

install(FILES "${CMAKE_SOURCE_DIR}/README.md"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/${APP_NAME_LOWER}"
  COMPONENT runtime)

#
# Desktop integration
#
install(FILES "${CMAKE_SOURCE_DIR}/resource/appstream/com.bktus.gpgfrontend.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications"
  COMPONENT runtime)

# The source file rates the Flathub build, which has no update check. A build
# that ships the update check (m_ver_check) uses an online API, so its OARS
# social-info is "mild": the installed copy says so (PrivacyPolicy.md 4.1).
set(GF_METAINFO_SOURCE
  "${CMAKE_SOURCE_DIR}/resource/appstream/com.bktus.gpgfrontend.metainfo.xml")
set(GF_METAINFO_INSTALLED "${GF_METAINFO_SOURCE}")
if(TARGET gf_mod_ver_check)
  file(READ "${GF_METAINFO_SOURCE}" _gf_metainfo)
  set(_gf_social_info_none
    "<content_attribute id=\"social-info\">none</content_attribute>")
  string(FIND "${_gf_metainfo}" "${_gf_social_info_none}" _gf_social_at)
  if(_gf_social_at EQUAL -1)
    message(FATAL_ERROR "the metainfo has no social-info \"none\" to raise; "
      "update src/CMakeLists.txt with it")
  endif()
  string(REPLACE "${_gf_social_info_none}"
    "<content_attribute id=\"social-info\">mild</content_attribute>"
    _gf_metainfo "${_gf_metainfo}")
  set(GF_METAINFO_INSTALLED
    "${CMAKE_CURRENT_BINARY_DIR}/metainfo/com.bktus.gpgfrontend.metainfo.xml")
  file(CONFIGURE OUTPUT "${GF_METAINFO_INSTALLED}" CONTENT "${_gf_metainfo}"
    @ONLY)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${GF_METAINFO_SOURCE}")
endif()
install(FILES "${GF_METAINFO_INSTALLED}"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/metainfo"
  COMPONENT runtime)

# The profile package format, so a double-clicked .gfp reaches the application
# instead of a "no application can open this" dialog. Both halves are needed:
# this file teaches the system what the type is, the .desktop entry's MimeType=
# says who handles it.
install(FILES "${CMAKE_SOURCE_DIR}/resource/mime/com.bktus.gpgfrontend.xml"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/mime/packages"
  COMPONENT runtime)

# An AppImage wants its icon and .DirIcon at the root of the image, beside
# AppRun. Those are AppImage's rules, not a normal install's: in a prefix they
# land as <prefix>/com.bktus.gpgfrontend.png and <prefix>/.DirIcon, two stray
# files at the top of /usr that rpmbuild and dpkg both flag.
#
# So they are their own component, and only the AppImage job asks for it.
install(FILES "${CMAKE_SOURCE_DIR}/resource/lfs/hicolor/256x256/apps/com.bktus.gpgfrontend.png"
  DESTINATION "."
  COMPONENT appimage
  EXCLUDE_FROM_ALL)

install(FILES "${CMAKE_SOURCE_DIR}/resource/lfs/hicolor/256x256/apps/com.bktus.gpgfrontend.png"
  DESTINATION "."
  RENAME ".DirIcon"
  COMPONENT appimage
  EXCLUDE_FROM_ALL)

#
# Icons and pixmaps
#
install(DIRECTORY "${CMAKE_SOURCE_DIR}/resource/lfs/pixmaps/"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/pixmaps")

install(DIRECTORY "${CMAKE_SOURCE_DIR}/resource/lfs/hicolor/"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor"
  COMPONENT runtime)

# Optional
foreach(size IN ITEMS 32 48 64 128 256 512)
  install(FILES "${CMAKE_SOURCE_DIR}/resource/lfs/hicolor/${size}x${size}/apps/com.bktus.gpgfrontend.png"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/${size}x${size}/apps"
    COMPONENT runtime)
endforeach()

# Building linux package on linux (DEB or RPM)
if(BUILD_APP_FOR_PACKAGE)
  set(CPACK_PACKAGE_NAME "${APP_NAME_LOWER}")
  set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
  set(CPACK_PACKAGE_RELEASE "1")
  set(CPACK_PACKAGE_CONTACT "eric@bktus.com")
  set(CPACK_PACKAGE_DESCRIPTION
    "GpgFrontend is a free, open-source, robust yet user-friendly, compact and cross-platform tool for OpenPGP encryption.")
  set(CPACK_PACKAGE_VENDOR "Saturneric")
  set(CPACK_PACKAGE_HOMEPAGE_URL "https://gpgfrontend.bktus.com")

  set(CPACK_PACKAGE_FILE_NAME "${APP_NAME_LOWER}-v${PROJECT_VERSION}")
  set(CPACK_GENERATOR "RPM;DEB")
  set(CPACK_PACKAGING_INSTALL_PREFIX "${PACKAGING_INSTALL_PREFIX}")

  #
  # RPM Settings
  #
  set(CPACK_RPM_PACKAGE_LICENSE "GPLv3")
  set(CPACK_RPM_PACKAGE_GROUP "Applications/System")
  # shared-mime-info and desktop-file-utils are what actually register the .gfp
  # association. The rpm post-install script guards every refresh command with
  # a [ -x ] test, so without these the package installs cleanly and the file
  # type silently never appears; on Debian they also carry the dpkg triggers
  # that make a postinst unnecessary.
  #
  # rpmbuild adds every linked library itself (AutoReq); these are what it
  # cannot see, plus the version floors CMakeLists.txt builds against.
  set(CPACK_RPM_PACKAGE_REQUIRES
    "gpgme >= 1.24.2, qt6-qtbase >= 6.5, qt6-qtbase-gui >= 6.5, libarchive >= 3.6.2, gtk-update-icon-cache, shared-mime-info, desktop-file-utils")

  # Weak, never required: the application works fully without a credential
  # store, it just cannot offer to protect its key with one. Spelled out by
  # hand because libsecret is dlopen'd rather than linked, so there is no
  # DT_NEEDED entry for the automatic dependency generator to find.
  set(CPACK_RPM_PACKAGE_SUGGESTS "libsecret")
  set(CPACK_RPM_PACKAGE_URL "${CPACK_PACKAGE_HOMEPAGE_URL}")
  set(CPACK_RPM_PACKAGE_LICENSE_FILE "${CMAKE_SOURCE_DIR}/COPYING")
  set(CPACK_RPM_PACKAGE_DOCUMENTATION "${CMAKE_SOURCE_DIR}/README.md")

  # Exclude auto-filelist paths
  set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    "/usr/share/doc"
    "/usr/share/licenses"
    "/usr/share/applications"
    "/usr/share/metainfo"
    "/usr/share/mime"
    "/usr/share/mime/packages"
    "/usr/share/icons"
    "/usr/share/icons/hicolor"
    "/usr/share/icons/hicolor/*")

  #
  # DEB Settings
  #
  set(CPACK_DEBIAN_PACKAGE_MAINTAINER "eric@bktus.com")
  set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
  # The libraries the binaries link come from dpkg-shlibdeps, as a Debian
  # package's would: a hand-written list had already missed libsodium and
  # several Qt libraries. Listed by hand: what no binary links. The SQLite
  # driver is a Qt plugin, loaded by name when the key database opens.
  # Without dpkg-shlibdeps (a DEB built off Debian) only this list is used.
  set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
  set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "libqt6sql6-sqlite (>= 6.5), gtk-update-icon-cache, shared-mime-info, desktop-file-utils")
  # See the RPM note above: weak on purpose, and invisible to dpkg-shlibdeps
  # because the library is dlopen'd.
  set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "libsecret-1-0")
  set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "${CPACK_PACKAGE_HOMEPAGE_URL}")
  set(CPACK_DEBIAN_PACKAGE_DESCRIPTION "${CPACK_PACKAGE_DESCRIPTION}")
  set(CPACK_DEBIAN_PACKAGE_LICENSE "GPLv3")

  #
  # Install scripts
  #
  configure_file("${CMAKE_SOURCE_DIR}/cmake/rpm/post-install.sh"
    "${CMAKE_BINARY_DIR}/rpm-post-install.sh" @ONLY)
  configure_file("${CMAKE_SOURCE_DIR}/cmake/rpm/post-uninstall.sh"
    "${CMAKE_BINARY_DIR}/rpm-post-uninstall.sh" @ONLY)

  set(CPACK_RPM_POST_INSTALL_SCRIPT_FILE "${CMAKE_BINARY_DIR}/rpm-post-install.sh")
  set(CPACK_RPM_POST_UNINSTALL_SCRIPT_FILE "${CMAKE_BINARY_DIR}/rpm-post-uninstall.sh")

  file(CHMOD "${CMAKE_BINARY_DIR}/rpm-post-install.sh"
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
  file(CHMOD "${CMAKE_BINARY_DIR}/rpm-post-uninstall.sh"
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)

  include(CPack)
endif()
# ---------------------------------------------------------------------------
# The install tree is checked before it is called installed.
#
# Two things happen here, in this order, and they are the whole of what
# `cmake --install` owes a downstream packager:
#
#   1. if the install STRIPPED the module natives, the descriptors are
#      refreshed against what was actually written;
#   2. the installed tree is verified, so the command either produces a
#      loadable set of modules or fails.
#
# Declared in src/ rather than modules/ on purpose: install rules run in
# add_subdirectory order and modules/ is configured first, so this is the
# earliest point at which every module has already been installed.
#
# Why the refresh is conditional, and why it is usually absent entirely.
#
# A plain install is a byte-for-byte copy -- module targets set
# BUILD_WITH_INSTALL_RPATH, so CMake applies no RPATH_CHANGE to them -- and the
# copied descriptors stay valid. Stripping is the one transformation
# `cmake --install` performs that changes bytes a binding covers.
#
# With the default policy (GPGFRONTEND_INTEGRATED_MODULE_NATIVE_BINDING=OFF)
# there is no binding to invalidate, so stripping is simply not an event: an
# ordinary local install, dh_strip and rpmbuild all become byte changes nobody
# is making a claim about. That is what retired the downstream packager hook
# this block used to generate -- a `debian/rules` override a packager had to
# know to write, for a failure mode they had no way to anticipate.
#
# The refresh survives only for a build that asked for REQUIRED, where
# stripping genuinely does break every module -- and used to do it in silence:
# the install exited 0 and the application then started with nothing loaded and
# no explanation.
if(GPGFRONTEND_MODULE_TARGETS)
  list(LENGTH GPGFRONTEND_MODULE_DIRECTORY_KEYS GF_INSTALL_MODULE_COUNT)

  install(CODE "
    set(_gf_packager \"${GPGFRONTEND_HOST_TOOL_DIR}/gf_module_packager${CMAKE_EXECUTABLE_SUFFIX}\")
    set(_gf_seed \"${GF_MODULE_BUILD_KEY_DIR}/module-build.seed\")
    set(_gf_root
      \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}/gpgfrontend/modules\")

    if(NOT EXISTS \"\${_gf_packager}\")
      message(FATAL_ERROR
        \"the module tool is missing, so the installed modules cannot be \"
        \"checked: \${_gf_packager}\")
    endif()

    if(CMAKE_INSTALL_DO_STRIP AND ${GF_INTEGRATED_MODULE_BINDING_REQUIRED})
      message(STATUS \"Refreshing module descriptors after strip\")
      execute_process(
        COMMAND \"\${_gf_packager}\" reseal
          --namespace-root \"\${_gf_root}\"
          --signing-seed \"\${_gf_seed}\"
          --expect-count ${GF_INSTALL_MODULE_COUNT}
        RESULT_VARIABLE _gf_rc)
      if(NOT _gf_rc EQUAL 0)
        message(FATAL_ERROR
          \"the installed module descriptors could not be refreshed after \"
          \"stripping; the installed modules would not load\")
      endif()
    endif()

    execute_process(
      COMMAND \"\${_gf_packager}\" verify-module-set
        --namespace-root \"\${_gf_root}\"
        --expect-count ${GF_INSTALL_MODULE_COUNT}
      RESULT_VARIABLE _gf_rc)
    if(NOT _gf_rc EQUAL 0)
      message(FATAL_ERROR
        \"the installed module tree was refused; see the report above\")
    endif()
  "
  COMPONENT runtime)
endif()
