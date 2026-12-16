#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Run the GpgFrontend tests. A plain run is the whole test: two phases, one
# after the other, and one summary with one RESULT line.
#
#   unit    every test that needs no GUI run (scripts/testing/unit.sh):
#             cpp      the tree's GoogleTest programs, gf_core_tests and
#                      `gpgfrontend -t`, every test in them (stress and the
#                      algorithm coverage sweep included), sharded
#             mobile   the phone application's tests (android-flavor host tree)
#             modules  the modules' own GoogleTest binaries
#             rust     cargo test, then the slow #[ignore]d tests
#             scripts  the tooling's tests in scripts/tests
#             web      the notes editor page's tests, and its dist/ against its
#                      sources (needs node and npm ci there; else SKIPPED)
#   battle  the major use cases end to end in the real application, on a
#           screenshot-mode build (scripts/testing/battle.sh)
#
# What to run, where the builds are and what counts as a failure come from the
# CMake tree and the environment, not from options:
#   - module tests: a tree configured with GPGFRONTEND_MODULES_BUILD_TESTS
#     must run them all; one without them shows the part SKIPPED
#   - the battle build: $GF_SCREENSHOT_BINARY (a packaged build), else this
#     tree if it is screenshot-mode, else build-screenshot; with none the part
#     is SKIPPED, and a failure on CI (CI=true)
#   - stress iterations: GF_STRESS_ITER, else 50 on CI and 1000 elsewhere
#   - the test programs run offscreen unless QT_QPA_PLATFORM says otherwise
#   - each program has a hard time limit; one that runs out fails its part
#     and the run goes on
# Every log and XML report is in <build>/test-results.
#
# Usage: scripts/run_tests.sh [options]
#       --unit-only        the unit phase alone
#       --battle-only      the battle phase alone
#       --cpp-only         the tree's own test programs alone (cpp, mobile,
#                          modules): for a tree of another configuration
#   -f, --filter PATTERN   one GTEST_FILTER in the cpp part, and nothing else
#       --battle-full      the full battle tier instead of smoke
#   -p, --parallel N       shards of the cpp part, and module binaries at once
#                          (default auto = clamp(cores/2, 1, 6)); 1 runs
#                          serially, in your real HOME
#   -b, --build            build first; by default only what is missing is built
#       --no-build         never build
#       --build-dir DIR    the CMake tree (default build)
#   -j, --jobs N           build jobs (default: the core count)
#   -l, --log-level LEVEL  app log level: debug|info|warn|error (default warn)
#   -h, --help             show this help
#   Asked for by name (scripts/testing/extra.sh):
#       --asan             in a separate AddressSanitizer + UBSan tree
#                          (build-asan): the module tests and the Lua* and
#                          *Stress* tests, or -f's filter
#       --asan-gui [-- ARGS]
#                          launch the sanitized GUI on your real profile
#       --reconfigure      with --asan/--asan-gui: configure build-asan afresh
#       --large-file-only  real multi-GB SEIPD v1/v2 files (Rust, then C++);
#                          ~15 GiB free in GF_LARGE_FILE_DIR, gpg and sq
#       --fuzz-only        a bounded run of the MIME fuzzer in a clang tree
#                          (build-fuzz; GF_FUZZ_SECONDS, default 60)
#       --interop-only     the phone and the desktop on one profile: this
#                          tree's gf_core_tests and $MOBILE_BUILD_DIR's
#                          gf_mob_tests (default build-android)
#
# Examples:
#   scripts/run_tests.sh                            # everything
#   scripts/run_tests.sh --unit-only                # while iterating
#   scripts/run_tests.sh -f 'RpgpCoreTest.*'        # one suite, fastest
#   scripts/run_tests.sh --battle-only --battle-full
#   scripts/run_tests.sh --asan -f '*RpgpCore*'

# shellcheck source-path=SCRIPTDIR
set -uo pipefail

if (( BASH_VERSINFO[0] < 4 )); then
  echo "error: run_tests.sh needs bash 4 or newer; this is $BASH_VERSION" >&2
  exit 2
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
TESTING_DIR="$SCRIPT_DIR/testing"
# shellcheck source=testing/lib.sh
source "$TESTING_DIR/lib.sh"
# shellcheck source=testing/unit.sh
source "$TESTING_DIR/unit.sh"
# shellcheck source=testing/battle.sh
source "$TESTING_DIR/battle.sh"
# shellcheck source=testing/extra.sh
source "$TESTING_DIR/extra.sh"

# --- options -------------------------------------------------------------------
BUILD_DIR="${BUILD_DIR:-build}"
BUILD_DIR_SET="no"
MODE="all"        # all | unit | battle | cpp | filter | large-file | fuzz | interop
CUSTOM_FILTER=""
BATTLE_TIER="smoke"
PARALLEL="auto"
DO_BUILD="auto"   # auto | yes | no
JOBS="$(cores)"
LOG_LEVEL="warn"
ASAN="no"         # no | tests | gui
RECONFIGURE="no"
declare -a APP_ARGS=()

usage() {
  awk 'NR>1 && /^#/ {sub(/^# ?/, ""); print; next} NR>1 {exit}' "${BASH_SOURCE[0]}"
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --unit-only)       MODE="unit" ;;
    --battle-only)     MODE="battle" ;;
    --cpp-only)        MODE="cpp" ;;
    -f|--filter)       MODE="filter"; CUSTOM_FILTER="${2:?missing value for $1}"; shift ;;
    --battle-full)     BATTLE_TIER="full" ;;
    -p|--parallel)     PARALLEL="${2:?missing value for $1}"; shift ;;
    -b|--build)        DO_BUILD="yes" ;;
    --no-build)        DO_BUILD="no" ;;
    --build-dir)       BUILD_DIR="${2:?missing value for $1}"; BUILD_DIR_SET="yes"; shift ;;
    -j|--jobs)         JOBS="${2:?missing value for $1}"; shift ;;
    -l|--log-level)    LOG_LEVEL="${2:?missing value for $1}"; shift ;;
    --asan)            ASAN="tests" ;;
    --asan-gui)        ASAN="gui" ;;
    --reconfigure)     RECONFIGURE="yes" ;;
    --large-file-only) MODE="large-file" ;;
    --fuzz-only)       MODE="fuzz" ;;
    --interop-only)    MODE="interop" ;;
    --)                shift; APP_ARGS=("$@"); break ;;
    -h|--help)         usage; exit 0 ;;
    *) echo "error: unknown option '$1'" >&2; usage >&2; exit 2 ;;
  esac
  shift
done

# "auto" is half the cores, at most 6: every shard re-pays the fixture setup
# (a profile, a GnuPG and an rPGP context, the key imports), so past six the
# fixed cost cancels the smaller slice (6 shards 16.4 s, 12 shards 13.5 s),
# and the headroom keeps the timing-sensitive tests honest.
case "$PARALLEL" in
  auto)
    PARALLEL=$(( $(cores) / 2 ))
    (( PARALLEL < 1 )) && PARALLEL=1
    (( PARALLEL > 6 )) && PARALLEL=6 ;;
  ''|*[!0-9]*|0)
    echo "error: --parallel expects a positive integer or 'auto'" >&2
    exit 2 ;;
esac

# A stray value in the caller's environment must never shard -- or abort -- a
# run that was asked to be serial.
unset GTEST_TOTAL_SHARDS GTEST_SHARD_INDEX GTEST_SHARD_STATUS_FILE

cd "$REPO_ROOT" || exit 1

# --- the tree ----------------------------------------------------------------------
[[ "$ASAN" != "no" ]] && asan_prepare
[[ "$MODE" == "fuzz" && "$BUILD_DIR_SET" != "yes" ]] && BUILD_DIR="build-fuzz"

# Fewer stress iterations on CI, where they are a check, not a soak; the
# coverage sweep always.
if [[ -z "${GF_STRESS_ITER:-}" ]]; then
  if on_ci; then export GF_STRESS_ITER=50; else export GF_STRESS_ITER=1000; fi
fi
export GF_RUN_ALGO_COVERAGE=1
# The test programs run offscreen, as on CI: on a real display their windows
# would show on your desktop, and a window manager makes a resize
# asynchronous. Set QT_QPA_PLATFORM to choose otherwise. The battle runs
# clear it and bring their own X server.
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"

BIN="$BUILD_DIR/artifacts/gpgfrontend"
CORE_BIN="$BUILD_DIR/artifacts/gf_core_tests"
RUST_DIR="$REPO_ROOT/rust"
MOB_BIN="$BUILD_DIR/artifacts/gf_mob_tests"
MOB_QML_BIN="$BUILD_DIR/artifacts/gf_mob_qml_tests"

# A tree that builds the core alone (the android flavor) has no gpgfrontend;
# its host build has the phone application's tests instead, a cross build for
# a device none.
TEST_PROGRAMS=(core app)
BUILD_TARGETS=(gpgfrontend gf_core_tests)
MOBILE="no"
if [[ "$(tree_string "$BUILD_DIR" GPGFRONTEND_BUILD_FLAVOR)" == "android" ]]; then
  TEST_PROGRAMS=(core)
  BUILD_TARGETS=(gf_core_tests)
  BIN="$CORE_BIN"
  if [[ -z "$(tree_string "$BUILD_DIR" ANDROID_ABI)" ]]; then
    MOBILE="yes"
    BUILD_TARGETS+=(gf_mob_tests gf_mob_qml_tests)
  fi
fi

# --- what runs -----------------------------------------------------------------------
# Each entry is <phase>:<part>,<part>...; a part is part_<name>.
tree_parts="cpp$([[ "$MOBILE" == "yes" ]] && echo ",mobile"),modules"
declare -a PHASES=()
if [[ "$ASAN" != "no" ]]; then
  PHASES=("asan:modules,cpp")
else
  case "$MODE" in
    all)        PHASES=("unit:${tree_parts},rust,scripts,web" "battle:battle") ;;
    unit)       PHASES=("unit:${tree_parts},rust,scripts,web") ;;
    cpp)        PHASES=("unit:${tree_parts}") ;;
    battle)     PHASES=("battle:battle") ;;
    filter)     PHASES=("filter:cpp") ;;
    large-file) PHASES=("large-file:rust-large,cpp-large") ;;
    fuzz)       PHASES=("fuzz:fuzz") ;;
    interop)    PHASES=("interop:interop") ;;
  esac
fi

# The tree's test programs, built when missing, if a part runs them.
if [[ " ${PHASES[*]} " =~ [:,](cpp|mobile|cpp-large)[,\ ] ]]; then
  needed=("$BIN" "$CORE_BIN")
  [[ "$MOBILE" == "yes" ]] && needed+=("$MOB_BIN" "$MOB_QML_BIN")
  missing="no"
  for b in "${needed[@]}"; do [[ -x "$b" ]] || missing="yes"; done
  if [[ "$DO_BUILD" == "yes" || ( "$DO_BUILD" == "auto" && "$missing" == "yes" ) ]]; then
    echo "==> Building ${BUILD_TARGETS[*]} ($BUILD_DIR, -j$JOBS)"
    cmake --build "$BUILD_DIR" --target "${BUILD_TARGETS[@]}" -j"$JOBS" || {
      echo "error: build failed" >&2; exit 1; }
  fi
  for b in "${needed[@]}"; do
    if [[ ! -x "$b" ]]; then
      echo "error: test program not found: $b (run with --build)" >&2
      exit 1
    fi
  done
  # The tests are opt-in at configure time; without them the binary has no
  # -t mode, and every run would fail as an unknown option.
  if ! tree_option "$BUILD_DIR" GPGFRONTEND_BUILD_TESTS; then
    echo "error: $BUILD_DIR was configured without the tests" >&2
    echo "       reconfigure with: cmake -B $BUILD_DIR -DGPGFRONTEND_BUILD_TESTS=ON" >&2
    exit 1
  fi
fi

RESULTS_DIR="$BUILD_DIR/test-results"
mkdir -p "$RESULTS_DIR"
# The shards set their own, in their subshells.
# shellcheck disable=SC2031
if [[ -t 1 ]]; then export GTEST_COLOR="yes"; else export GTEST_COLOR="no"; fi

# The programs with_timeout started, so the traps can end them.
RUN_PIDS="$RESULTS_DIR/.run-pids"
: > "$RUN_PIDS"
trap 'kill_shards; kill_timed; exit 130' INT
trap 'kill_shards; kill_timed; exit 143' TERM

# --- run -------------------------------------------------------------------------------
for spec in "${PHASES[@]}"; do
  IFS=',' read -r -a parts <<<"${spec#*:}"
  for part in "${parts[@]}"; do
    run_part "$part"
  done
done

print_summary "${PHASES[@]}"
exit $?
