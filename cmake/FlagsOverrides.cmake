# The project's default flags, read through CMAKE_USER_MAKE_RULES_OVERRIDE.
#
# Only the *_INIT values are touched here, and only appended to. CMake builds
# the cached CMAKE_<LANG>_FLAGS from them plus the CFLAGS/CXXFLAGS environment,
# so -DCMAKE_CXX_FLAGS=..., a toolchain file's own flags (the Android NDK's), a
# distribution's hardening flags and the sanitizer flags of
# scripts/run_tests.sh --asan all reach the compiler. Setting the plain
# CMAKE_<LANG>_FLAGS variables here hid every one of them.
#
# The per-configuration flags are CMake's own defaults (-g; -O3 -DNDEBUG;
# -O2 -g -DNDEBUG; -Os -DNDEBUG). The C++ standard is CMAKE_CXX_STANDARD's.

# Read once per enabled language, so append only once.
if(NOT CMAKE_C_FLAGS_INIT MATCHES "-std=c11")
  string(APPEND CMAKE_C_FLAGS_INIT " -Wall -std=c11")
endif()
if(NOT CMAKE_CXX_FLAGS_INIT MATCHES "-Wall")
  string(APPEND CMAKE_CXX_FLAGS_INIT " -Wall")
endif()
