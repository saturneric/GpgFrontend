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

# gfpipe: basic OpenPGP operations with the keys of a key package, for pipes
# and for git. Its logic is in the Rust engine (rust/src/pipe); main.cpp only
# calls it. It links the engine, the C library and the system's own key store
# and nothing else -- no Qt, no library of GpgFrontend's -- so a copy runs on
# its own, and it starts in about a millisecond.
add_executable(gfpipe main.cpp PipeHost.cpp
  ${CMAKE_SOURCE_DIR}/src/plat/common/PlatformHardening.cpp)

# The platform part, plain C++ like the rest: the system's key store, which
# keeps the passphrases of the keys in a package, and the system's prompts.
# libsecret and gcr are opened at runtime on Linux, so a copy of gfpipe
# still runs where neither is installed.
set(GF_PIPE_PLATFORM_DIR ${CMAKE_SOURCE_DIR}/src/plat)
if(WIN32)
  target_sources(gfpipe PRIVATE ${GF_PIPE_PLATFORM_DIR}/windows/WinPipeHost.cpp)
  target_link_libraries(gfpipe PRIVATE advapi32 credui)
elseif(APPLE)
  target_sources(gfpipe PRIVATE
    ${GF_PIPE_PLATFORM_DIR}/macos/MacPipeHost.cpp
    ${GF_PIPE_PLATFORM_DIR}/unix/UnixPipeTerminal.cpp)
  target_link_libraries(gfpipe PRIVATE
    "-framework Security" "-framework CoreFoundation")
elseif(CMAKE_SYSTEM_NAME MATCHES "Linux|FreeBSD")
  target_sources(gfpipe PRIVATE
    ${GF_PIPE_PLATFORM_DIR}/linux/LinuxPipeHost.cpp
    ${GF_PIPE_PLATFORM_DIR}/linux/LibSecretLoader.cpp
    ${GF_PIPE_PLATFORM_DIR}/unix/UnixPipeTerminal.cpp)
  target_link_libraries(gfpipe PRIVATE ${CMAKE_DL_LIBS})
else()
  target_sources(gfpipe PRIVATE ${GF_PIPE_PLATFORM_DIR}/common/StubPipeHost.cpp)
endif()
# No Qt: nothing for moc, uic or rcc.
set_target_properties(gfpipe PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)

# GpgFrontendBuildInfo.h gives the version --version prints.
target_compile_definitions(gfpipe PRIVATE HAS_RUST_SUPPORT)
target_include_directories(gfpipe PRIVATE
  ${GF_GENERATED_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/src)
target_compile_features(gfpipe PRIVATE cxx_std_17)
target_link_libraries(gfpipe PRIVATE gf_rust)

# Most of the engine is key management gfpipe never calls; leave it out.
if(APPLE)
  target_link_options(gfpipe PRIVATE "LINKER:-dead_strip")
elseif(MSVC)
  target_link_options(gfpipe PRIVATE "/OPT:REF")
else()
  target_link_options(gfpipe PRIVATE "LINKER:--gc-sections")
endif()

# The C++ runtime too, where the toolchain allows it: a copy put next to a
# portable install then needs only the C library.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND NOT APPLE)
  target_link_options(gfpipe PRIVATE -static-libstdc++ -static-libgcc)
endif()

# On MinGW that still leaves libwinpthread-1.dll, which the static C++ runtime
# and the Rust engine use for threads. A copy in a key package folder has no
# such DLL beside it, and Windows then loads whichever one is on PATH, often a
# 32-bit one, and refuses to start it (0xc000007b). Linked statically, a copy
# needs only Windows' own DLLs.
if(MINGW)
  target_link_options(gfpipe PRIVATE -static)
endif()

if(NOT APPLE)
  install(TARGETS gfpipe RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
