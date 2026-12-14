# SPDX-License-Identifier: GPL-3.0-or-later
#
# The runs of scripts/run_tests.sh that are asked for by name, never part of
# the plain run: the sanitizer tree (--asan, --asan-gui), the large-file tier
# (--large-file-only), the MIME fuzzer (--fuzz-only) and the phone/desktop
# profile interop (--interop-only). Sourced, never run.

# shellcheck shell=bash

# --- --asan / --asan-gui -------------------------------------------------------
# GpgFrontend in build-asan/ with -fsanitize=address,undefined injected
# directly (the in-tree GPGFRONTEND_ENABLE_ASAN option requires clang; this
# works with gcc), leaving build/ untouched. Without -f it runs the module
# tests and the Lua* and *Stress* tests (2000 iterations unless
# GF_STRESS_ITER says otherwise). LeakSanitizer is off (detect_leaks=0): the
# app keeps many intentional process-lifetime singletons. A sanitizer report
# anywhere in a part's log fails it.
#
# --asan-gui uses your REAL GpgFrontend config and keyring, so you can
# reproduce your own workflow. Reports also go to <build-asan>/asan-gui-report.<pid>;
# the first "ERROR: AddressSanitizer" block with GpgFrontend frames is the bug.

# asan_prepare: configure and build the sanitizer tree, and set the run up
# for it; for --asan-gui, launch the GUI instead and never return.
asan_prepare() {
  local flags qt_prefix qt_dir asan_qt gui report
  local -a targets
  [[ "$BUILD_DIR_SET" == "yes" ]] || BUILD_DIR="build-asan"
  export GF_STRESS_ITER="${GF_STRESS_ITER:-2000}"

  flags="-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined -g"
  if [[ "$RECONFIGURE" == "yes" ]]; then
    case "$BUILD_DIR" in
      ""|"/"|".") echo "error: refusing to wipe '$BUILD_DIR'" >&2; exit 2 ;;
    esac
    echo "==> Wiping $BUILD_DIR"
    rm -rf -- "$BUILD_DIR"
  fi
  # The same Qt as the main tree. Left to itself, a fresh configure finds
  # whatever Qt6 the system has under /usr, which is not the one this project
  # builds against.
  qt_prefix="${GF_ASAN_QT_PREFIX:-}"
  if [[ -z "$qt_prefix" ]]; then
    qt_dir="$(tree_string build Qt6_DIR)"
    [[ -n "$qt_dir" ]] && qt_prefix="${qt_dir%/lib/cmake/Qt6}"
  fi
  [[ -z "$qt_prefix" ]] && qt_prefix="${CMAKE_PREFIX_PATH:-}"
  if [[ ! -f "$BUILD_DIR/CMakeCache.txt" ]]; then
    echo "==> Configuring sanitizer build in $BUILD_DIR (ASan/UBSan, Qt: ${qt_prefix:-<cmake default>})"
    cmake -S . -B "$BUILD_DIR" -G Ninja \
      ${qt_prefix:+-DCMAKE_PREFIX_PATH="$qt_prefix"} \
      -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DGPGFRONTEND_LINK_GPGME_INTO_CORE=On \
      -DGPGFRONTEND_BUILD_MODULES=ON \
      -DGPGFRONTEND_BUILD_TESTS=ON \
      -DGPGFRONTEND_MODULES_BUILD_TESTS=ON \
      -DCMAKE_C_FLAGS="$flags" \
      -DCMAKE_CXX_FLAGS="$flags" \
      -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" \
      -DCMAKE_SHARED_LINKER_FLAGS="-fsanitize=address,undefined" \
      -DCMAKE_MODULE_LINKER_FLAGS="-fsanitize=address,undefined" \
      || { echo "error: configure failed" >&2; exit 1; }
  fi

  # A system Qt under /usr is refused: a sanitizer run against other Qt
  # headers proves little. GF_ALLOW_SYSTEM_QT=1 accepts it.
  asan_qt="$(tree_string "$BUILD_DIR" Qt6_DIR)"
  if [[ "$asan_qt" == /usr/* && "${GF_ALLOW_SYSTEM_QT:-0}" != "1" ]]; then
    echo "error: $BUILD_DIR uses the system Qt ($asan_qt)" >&2
    echo "       reconfigure with --reconfigure (it takes the Qt of build/," >&2
    echo "       GF_ASAN_QT_PREFIX or CMAKE_PREFIX_PATH), or set GF_ALLOW_SYSTEM_QT=1" >&2
    exit 1
  fi

  # Rebuilt unless --no-build: it is not the tree you iterate in, so it is
  # easy to leave stale.
  if [[ "$DO_BUILD" != "no" ]]; then
    targets=(gpgfrontend gf_core_tests)
    [[ "$ASAN" == "tests" ]] && targets+=(gf_module_tests)
    echo "==> Building ${targets[*]} ($BUILD_DIR, -j$JOBS); a full sanitized rebuild is slow"
    cmake --build "$BUILD_DIR" --target "${targets[@]}" -j"$JOBS" \
      || { echo "error: build failed" >&2; exit 1; }
    DO_BUILD="no"
  fi

  if [[ "$ASAN" == "gui" ]]; then
    gui="$BUILD_DIR/artifacts/gpgfrontend"
    [[ -x "$gui" ]] || { echo "error: not built: $gui" >&2; exit 1; }
    report="$REPO_ROOT/$BUILD_DIR/asan-gui-report"
    # halt_on_error/abort_on_error: stop at the first real error so its stack
    # is clear; malloc_context_size: deeper allocation stacks;
    # detect_odr_violation=0: no false ODR reports across the shared libraries.
    export ASAN_OPTIONS="detect_leaks=0:halt_on_error=1:abort_on_error=1:print_stacktrace=1:malloc_context_size=30:detect_odr_violation=0:log_path=${report}"
    export UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=1:log_path=${report}"
    echo "==> Launching the instrumented GUI: $gui"
    echo "    ASan reports -> ${report}.<pid>"
    exec "$gui" ${APP_ARGS[@]+"${APP_ARGS[@]}"}
  fi

  # Offscreen, because the XCB platform plugin has a harmless third-party
  # over-read in libxkbcommon-x11 at QApplication startup that ASan aborts on.
  export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:halt_on_error=1:abort_on_error=1:strict_string_checks=1:detect_stack_use_after_return=1:print_stats=0}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-print_stacktrace=1:halt_on_error=1}"
}

# --- --large-file-only ---------------------------------------------------------
# Real multi-GB SEIPD v1/v2 files built at run time: byte-for-byte recovery,
# integrity enforcement, transactional output and bounded peak memory.
#   GF_LARGE_FILE_DIR  where the files go (default: the temp dir; ~15 GiB free)
#   GF_LARGE_FILE_GIB  size of the multi-gigabyte case (default 5)
# Nothing here may pass vacuously: an empty test list is a failure, and the
# interop tests fail without gpg/sq unless GF_ALLOW_MISSING_INTEROP_TOOLS=1.

# The `#[ignore]`d `large_file_*` Rust tests, each alone in its own process so
# its peak-RSS assertion measures that test only; release mode, since debug
# cryptography would take hours over this much data.
part_rust_large() {
  local log="$RESULTS_DIR/rust-large.log" t rc=0
  local -a tests=()
  banner "rust-large: cargo test --release -- --ignored large_file_" \
    "GF_LARGE_FILE_DIR: ${GF_LARGE_FILE_DIR:-<temp dir>}"
  if ! command -v cargo >/dev/null 2>&1; then
    echo "error: cargo not found" | tee "$log" >&2
    return 1
  fi
  : > "$log"
  mapfile -t tests < <(
    cd "$RUST_DIR" && cargo test --release --lib -- --ignored --list 2>/dev/null |
      sed -n 's/: test$//p' | grep 'large_file_'
  )
  if (( ${#tests[@]} == 0 )); then
    echo "error: no large_file_ tests found" | tee -a "$log" >&2
    return 1
  fi
  for t in "${tests[@]}"; do
    echo "--- ${t}" | tee -a "$log"
    ( cd "$RUST_DIR" &&
      cargo test --release --lib -- --ignored --exact "$t" --nocapture --test-threads=1 ) 2>&1 |
      tee -a "$log"
    (( PIPESTATUS[0] == 0 )) || rc=1
  done
  PART_COUNTS="$(cargo_counts "$log")"
  return "$rc"
}

# The C++ *LargeFile* tests. A skipped or filtered-out test must not read as
# a pass.
part_cpp_large() {
  GF_RUN_LARGE_FILE_TESTS=1 run_gtest cpp-large '*LargeFile*' || return 1
  if ! grep -qE "\[ +OK +\] ${GT_ANSI}[A-Za-z]+\.LargeFile" "$RESULTS_DIR/cpp-large.log"; then
    echo "error: no C++ LargeFile test ran to completion" >&2
    return 1
  fi
}

# --- --fuzz-only -----------------------------------------------------------------
# A bounded run of the e-mail module's MIME fuzzer. The parser runs on wholly
# unauthenticated input, so it has a libFuzzer harness; it needs clang and a
# sanitizer build, so it lives in its own tree (default build-fuzz), configured
# with clang on first use. A short run seeded from the committed corpus,
# cheap enough for CI, which catches a parser that has started crashing or
# hanging. GF_FUZZ_SECONDS bounds it (default 60). Without clang it is
# SKIPPED, so it cannot turn a pipeline red on an unrelated change.
part_fuzz() {
  local log="$RESULTS_DIR/fuzz.log" seconds="${GF_FUZZ_SECONDS:-60}"
  local corpus="modules/src/m_email/test/corpus/public"
  local fuzzer="$BUILD_DIR/test-bin/gf_mod_email_fuzz"
  local artifacts="$BUILD_DIR/fuzz-artifacts" found="$BUILD_DIR/fuzz-corpus"

  banner "fuzz: gf_mod_email_fuzz for ${seconds}s ($BUILD_DIR)"
  : > "$log"
  if ! command -v clang++ >/dev/null 2>&1; then
    PART_SKIP="no clang++; the fuzzer harness requires clang"
    echo "$PART_SKIP" >> "$log"
    return 0
  fi
  if [[ ! -d "$corpus" ]]; then
    echo "error: seed corpus not found at $corpus" | tee -a "$log" >&2
    return 1
  fi

  {
    if [[ ! -f "$BUILD_DIR/CMakeCache.txt" ]]; then
      echo "==> Configuring fuzzer build in $BUILD_DIR (clang + ASan/UBSan)"
      cmake -S . -B "$BUILD_DIR" -G Ninja \
        -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DCMAKE_C_COMPILER=clang \
        -DCMAKE_CXX_COMPILER=clang++ \
        -DGPGFRONTEND_LINK_GPGME_INTO_CORE=ON \
        -DGPGFRONTEND_BUILD_MODULES=ON \
        -DGPGFRONTEND_MODULES_BUILD_TESTS=ON \
        -DGPGFRONTEND_MODULES_BUILD_FUZZERS=ON \
        -DCMAKE_C_FLAGS="-fsanitize=fuzzer-no-link,address,undefined -fno-omit-frame-pointer" \
        -DCMAKE_CXX_FLAGS="-fsanitize=fuzzer-no-link,address,undefined -fno-omit-frame-pointer" \
        || { echo "error: configure failed" >&2; exit 1; }
    fi
    echo "==> Building gf_mod_email_fuzz"
    cmake --build "$BUILD_DIR" --target gf_mod_email_fuzz -j"$JOBS" \
      || { echo "error: fuzzer build failed" >&2; exit 1; }
  } 2>&1 | tee -a "$log"
  (( PIPESTATUS[0] == 0 )) || return 1
  if [[ ! -x "$fuzzer" ]]; then
    echo "error: fuzzer was not built at $fuzzer" | tee -a "$log" >&2
    return 1
  fi

  # libFuzzer writes every new input into the FIRST corpus directory it is
  # given. The seeds are committed and curated (corpus/PROVENANCE.md), so
  # they come second, read only, behind a scratch directory in the tree.
  # -rss_limit_mb catches a parser that starts allocating without bound.
  mkdir -p "$artifacts" "$found"
  echo "==> Fuzzing for ${seconds}s, seeded from $corpus" | tee -a "$log"
  "$fuzzer" "$found" "$corpus" -max_total_time="$seconds" -max_len=1048576 \
    -rss_limit_mb=2048 -timeout=25 -artifact_prefix="$artifacts/" \
    -print_final_stats=1 2>&1 | tee -a "$log"
  local rc="${PIPESTATUS[0]}"
  if (( rc != 0 )); then
    echo "error: fuzzer exited $rc; any reproducer is under $artifacts" | tee -a "$log" >&2
    ls -la "$artifacts" 2>/dev/null
    PART_COUNTS="0 1 0"
    return 1
  fi
  PART_COUNTS="1 0 0"
}

# --- --interop-only ----------------------------------------------------------------
# The phone application and the desktop use one profile. One program at a time
# on a throwaway profile, as the profile lock requires. First a profile the
# phone makes:
#   1. the android-flavor tree's gf_mob_tests starts like gf_mob, makes a key
#      and writes a message encrypted to it and signed by it;
#   2. the desktop's gf_core_tests starts as the application
#      (GF_TEST_AS_APPLICATION=1, so key databases come from the profile's
#      settings), finds that key in the phone's keyring, decrypts and
#      verifies the message, and answers it;
#   3. gf_mob_tests decrypts and verifies the answer.
# Then a profile the desktop makes: the desktop creates it, the phone opens it,
# and the desktop opens it again; none of them records an engine.
# The stages are DISABLED_ tests (ProfileInteropTest.*), so no ordinary run
# sees them. The desktop tree is --build-dir; the android-flavor host tree is
# $MOBILE_BUILD_DIR (default build-android). Nothing is built here. A failed
# run keeps its profiles and the exchanged files, and says where.

# interop_stage <home> <name> <bin> <filter> [VAR=VALUE...]: one stage; it
# passes only when exactly that one test ran and passed.
interop_stage() {
  local home="$1" name="$2" bin="$3" filter="$4"
  shift 4
  local log="${INTEROP_WORK}/${name}.log"
  echo "== ${name}"
  env HOME="$home" XDG_DATA_HOME="$home/.local/share" \
    XDG_CONFIG_HOME="$home/.config" XDG_CACHE_HOME="$home/.cache" \
    XDG_STATE_HOME="$home/.local/state" QT_QPA_PLATFORM=offscreen \
    GF_INTEROP_DIR="${INTEROP_WORK}/exchange" GTEST_FILTER="$filter" \
    GTEST_ALSO_RUN_DISABLED_TESTS=1 "$@" "$bin" > "$log" 2>&1
  local rc=$?
  grep -E '^interop:|^\[  (PASSED|FAILED) +\]|Failure|Expected|Which is|Value of' "$log"
  if [[ $rc -ne 0 ]] || ! grep -q '^\[  PASSED  \] 1 test' "$log"; then
    echo "FAIL ${name} (log: ${log})"
    return 1
  fi
  echo "PASS ${name}"
}

part_interop() {
  local log="$RESULTS_DIR/interop.log"
  local mobile_dir="${MOBILE_BUILD_DIR:-build-android}"
  local mobile_bin="$mobile_dir/artifacts/gf_mob_tests" desktop_bin="$CORE_BIN" b

  banner "interop: phone $mobile_bin, desktop $desktop_bin"
  : > "$log"
  for b in "$mobile_bin" "$desktop_bin"; do
    if [[ ! -x "$b" ]]; then
      echo "error: $b not built" | tee -a "$log" >&2
      return 1
    fi
  done
  mobile_bin="$(realpath "$mobile_bin")"
  desktop_bin="$(realpath "$desktop_bin")"

  # Short, for the gpg-agent sockets in the profiles' homes.
  INTEROP_WORK="$(mktemp -d "${TMPDIR:-/tmp}/gf-interop.XXXXXX")" || return 1
  local phone="${INTEROP_WORK}/phone-first" desk="${INTEROP_WORK}/desktop-first"
  mkdir -p "$phone" "$desk" "${INTEROP_WORK}/exchange"

  {
    interop_stage "$phone" mobile-writes "$mobile_bin" 'ProfileInteropTest.DISABLED_MobileWritesAMessage' &&
      interop_stage "$phone" desktop-replies "$desktop_bin" 'ProfileInteropTest.DISABLED_DesktopReadsAndReplies' \
        GF_TEST_AS_APPLICATION=1 &&
      interop_stage "$phone" mobile-reads "$mobile_bin" 'ProfileInteropTest.DISABLED_MobileReadsTheReply' &&
      interop_stage "$desk" desktop-creates "$desktop_bin" 'ProfileInteropTest.DISABLED_DesktopKeepsItsEngine' \
        GF_TEST_AS_APPLICATION=1 &&
      interop_stage "$desk" mobile-opens "$mobile_bin" 'ProfileInteropTest.DISABLED_MobileOpensADesktopProfile' &&
      interop_stage "$desk" desktop-reopens "$desktop_bin" 'ProfileInteropTest.DISABLED_DesktopKeepsItsEngine' \
        GF_TEST_AS_APPLICATION=1
  } 2>&1 | tee -a "$log"
  local rc="${PIPESTATUS[0]}"

  PART_COUNTS="$(grep -c '^PASS ' "$log") $(( rc == 0 ? 0 : 1 )) 0"
  if (( rc == 0 )); then
    rm -rf -- "$INTEROP_WORK"
    return 0
  fi
  echo "kept ${INTEROP_WORK}" | tee -a "$log"
  return 1
}
