# SPDX-License-Identifier: GPL-3.0-or-later
#
# The unit phase of scripts/run_tests.sh: every test that needs no GUI run.
# Sourced, never run. Its parts, in order:
#
#   cpp      the GoogleTest programs of the tree, every test in them (stress
#            and the algorithm coverage sweep included), sharded
#   mobile   the phone application's tests (an android-flavor host tree only)
#   modules  the modules' own GoogleTest binaries, side by side
#   rust     cargo test, then the slow #[ignore]d tests
#   scripts  the tooling's tests in scripts/tests, one process per file
#
# The C++ tests are in two programs, and the cpp part runs both: the core's
# own tests in `gf_core_tests`, which starts the core on a plain
# QCoreApplication, and the tests that need the interface or the module SDK in
# the main binary, executed via `gpgfrontend -t`. A filter goes to both; the
# part passes only if both do, and its log and XML report hold both. Two
# quirks are worked around:
#   1. The app's own CLI parser rejects unknown options, so GoogleTest flags
#      are passed through the environment (GTEST_FILTER, GTEST_OUTPUT, ...).
#   2. `gpgfrontend -t` exits 0 even when tests fail, so success is decided
#      from the GoogleTest summary, not the exit code.
#
# Sharding is GoogleTest's own: GTEST_TOTAL_SHARDS/GTEST_SHARD_INDEX deal test
# i to shard i % N, so the few long stress and coverage tests spread over the
# shards. Each shard has a throwaway HOME, and that is not hygiene: the app
# mounts the profile before it sees -t, and ProfileLoader takes an exclusive
# lock on it. A second process would wait and then pop a modal force-unlock
# dialog which, offscreen, never returns. -p 1 runs serially, in your HOME.

# shellcheck shell=bash

# --- one GoogleTest program --------------------------------------------------

# The program being run: select_test_binary core|app.
TEST_CMD=()
select_test_binary() {
  case "$1" in
    core) TEST_CMD=("$CORE_BIN") ;;
    app) TEST_CMD=("$BIN" -t) ;;
  esac
}

# run_serial <name> <filter>: the program in this process's HOME.
run_serial() {
  local name="$1" filter="$2" log="$RESULTS_DIR/${1}.log"
  banner "${name}: ${TEST_CMD[*]}" "Filter: ${filter}"
  GTEST_FILTER="$filter" GTEST_OUTPUT="xml:${RESULTS_DIR}/${name}.xml" \
    with_timeout "$(part_timeout "$name")" "${TEST_CMD[@]}" -l "$LOG_LEVEL" 2>&1 | tee "$log"
  local status="${PIPESTATUS[0]}"
  # A program that died on a signal after printing PASSED (in teardown, say)
  # still crashed.
  if crash_status "$status"; then
    echo "error: ${name} crashed (exit status ${status})" >&2
    return 1
  fi
  if sanitizer_reported "$log"; then
    echo "error: sanitizer reported an error in ${name}" >&2
    return 1
  fi
  gtest_failed "$log" && return 1
  if ! gtest_passed "$log"; then
    echo "error: no GoogleTest summary from ${name}" >&2
    return 1
  fi
}

# --- shards ------------------------------------------------------------------

SHARD_TIMEOUT="${GF_SHARD_TIMEOUT:-900}"
SHUTDOWN_GRACE="${GF_SHUTDOWN_GRACE:-15}"   # seconds a finished shard may take to exit

# Where the shard HOMEs live: <build>/test-homes/s<i>.
shard_home() { printf '%s/s%s' "$BUILD_DIR/test-homes" "$1"; }

# Each shard gets a private TMPDIR so the throwaway GNUPGHOMEs the fixtures
# create land somewhere nameable and get wiped. It is NOT under $BUILD_DIR:
# gpg-agent addresses its sockets through a symlink root + "/gfp-" + 8 hex,
# budgeted against 87 bytes (GnuPGSocketBudget::Bytes()), and the GnuPGHome*
# tests build a directory and a link inside QDir::tempPath(). A repo-relative
# path is already too long; keep it short and near the root.
shard_tmpdir() { printf '/tmp/gf-test-%s/s%s' "$(id -u)" "$1"; }

# The parent of the shard temp dirs has a predictable name in a shared /tmp,
# so it must be ours before anything is deleted or created inside it: a real
# directory (not a symlink another user planted), owned by us, mode 0700.
claim_shard_tmp_root() {
  local root; root="$(dirname "$(shard_tmpdir 0)")"
  if [[ -L "$root" ]]; then
    echo "error: $root is a symlink; refusing to use it" >&2; return 1
  fi
  if [[ ! -e "$root" ]]; then
    mkdir -m 700 -- "$root" || return 1
  fi
  if [[ ! -d "$root" || ! -O "$root" ]]; then
    echo "error: $root is not a directory owned by you; refusing to use it" >&2
    return 1
  fi
  chmod 700 -- "$root"
}

# Shard HOMEs are reused across runs so the app-key and profile bootstrap is
# paid once, but they are keyed on the binaries' mtimes: a stale profile from
# an older binary can hit a schema migration, whose prompt is a modal dialog
# that hangs offscreen. The temp dir is always fresh.
prepare_shard_home() {
  local i="$1" home stamp want tmp
  home="$(shard_home "$i")"
  case "$home" in
    "$BUILD_DIR/test-homes"/s[0-9]*) ;;
    *) echo "error: refusing to prepare '$home'" >&2; return 1 ;;
  esac
  stamp="$home/.gf-stamp"
  want="$(stat -c %Y "$BIN" "$CORE_BIN" 2>/dev/null | tr '\n' ' ')"
  [[ "$(cat "$stamp" 2>/dev/null)" != "$want" ]] && rm -rf -- "$home"
  mkdir -p "$home"/{.local/share,.local/state,.config,.cache} || return 1
  printf '%s\n' "$want" > "$stamp"

  tmp="$(shard_tmpdir "$i")"
  claim_shard_tmp_root || return 1
  case "$tmp" in
    /tmp/gf-test-[0-9]*/s[0-9]*) rm -rf -- "$tmp"; mkdir -m 700 -- "$tmp" || return 1 ;;
    *) echo "error: refusing to prepare '$tmp'" >&2; return 1 ;;
  esac
}

# A wedged shard must never outlive the script: each shard records the pid of
# its `timeout`, which forwards the signal on.
SHARD_PIDFILES=()
# Reached only through run_tests.sh's signal traps.
# shellcheck disable=SC2317
kill_shards() {
  local pid f
  for f in ${SHARD_PIDFILES[@]+"${SHARD_PIDFILES[@]}"}; do
    pid="$(cat "$f" 2>/dev/null)"
    [[ "$pid" =~ ^[0-9]+$ ]] && kill -TERM "$pid" 2>/dev/null
  done
}

# run_shard <name> <index> <total> <filter>: one shard, in the background,
# with a log of its own and its exit status in <log>.rc when it ends.
run_shard() {
  local name="$1" i="$2" total="$3" filter="$4" home log pidfile limit own
  home="$(shard_home "$i")"
  log="$RESULTS_DIR/${name}-shard${i}.log"
  pidfile="${log%.log}.pid"
  rm -f "${log%.log}.rc" "$pidfile" "${log%.log}.xml"
  limit="$SHARD_TIMEOUT"
  own="$(part_timeout "$name")"
  (( own > limit )) && limit="$own"
  SHARD_START[i]="$SECONDS"
  SHARD_SETTLE[i]=""
  SHARD_PIDFILES+=("$pidfile")
  (
    export HOME="$home" XDG_DATA_HOME="$home/.local/share" XDG_CONFIG_HOME="$home/.config"
    export XDG_STATE_HOME="$home/.local/state" XDG_CACHE_HOME="$home/.cache"
    local tmp; tmp="$(shard_tmpdir "$i")"
    # The tests need room for tempPath + "/GpgFrontend-XXXXXX" + a subdir +
    # a link inside the socket budget: past 40 bytes TMPDIR is left alone.
    (( ${#tmp} <= 40 )) && export TMPDIR="$tmp"
    export GTEST_COLOR="no" GTEST_TOTAL_SHARDS="$total" GTEST_SHARD_INDEX="$i"
    export GTEST_FILTER="$filter" GTEST_OUTPUT="xml:${RESULTS_DIR}/${name}-shard${i}.xml"
    timeout --kill-after=30 "$limit" "${TEST_CMD[@]}" -l "$LOG_LEVEL" &
    local inner=$!
    echo "$inner" > "$pidfile"
    wait "$inner"
    echo $? > "${log%.log}.rc"
  ) >"$log" 2>&1 &
}

# Has this shard's log reached the final GoogleTest summary? The "[0-9]+ test"
# tail separates the summary from the per-test "[  FAILED  ] Suite.Test"
# lines printed mid-run.
shard_has_summary() {
  grep -qE "^${GT_ANSI}\[  (PASSED|FAILED)  \] [0-9]+ test" "$1"
}

# shard_verdict <log> -> PASS | HUNG | FAIL | CRASH | TIMEOUT | NOSUMMARY
# (returns 0 only for PASS and HUNG). The GoogleTest summary decides; the exit
# status only classifies its absence, and labels a shard whose tests all
# passed but which then wedged on the way out and had to be ended: a known
# shutdown race (the DataObjectOperator GC thread against the singleton
# teardown) that concurrency makes more likely. Not a test failure, but said
# every time.
shard_verdict() {
  local log="$1" rc
  rc="$(cat "${log%.log}.rc" 2>/dev/null)"
  [[ "$rc" =~ ^[0-9]+$ ]] || rc=1
  if sanitizer_reported "$log" || gtest_failed "$log"; then echo FAIL; return 1; fi
  if crash_status "$rc"; then echo CRASH; return 1; fi
  if gtest_passed "$log"; then
    if (( rc == 143 || rc == 124 || rc == 137 )); then echo HUNG; return 0; fi
    echo PASS; return 0
  fi
  if (( rc == 124 || rc == 137 )); then echo TIMEOUT; return 1; fi
  echo NOSUMMARY; return 1
}

# The gfp-XXXXXXXX socket symlinks are removed on a clean shutdown and leaked
# on a crash or a timeout. Only dangling ones are swept.
sweep_gnupg_links() {
  local root="${XDG_RUNTIME_DIR:-${TMPDIR:-/tmp}}"
  [[ -d "$root" ]] || return 0
  find "$root" -maxdepth 1 -name 'gfp-????????' -type l ! -xtype d -delete 2>/dev/null || true
}

# merge_xml <out> <part.xml...>: best effort; the parts are the real artifact.
merge_xml() {
  local out="$1"; shift
  rm -f "$out"
  (( $# > 0 )) && command -v python3 >/dev/null 2>&1 || return 0
  python3 "$REPO_ROOT/scripts/merge_gtest_xml.py" -o "$out" "$@" ||
    echo "warning: could not merge into $out" >&2
  return 0
}

# run_sharded <name> <filter>: the program over $PARALLEL shards. Leaves the
# shards' logs joined in <name>.log and their reports merged in <name>.xml.
run_sharded() {
  local name="$1" filter="$2" total="$PARALLEL" i left rc=0 log pid progressed
  local -a logs=() xmls=() status=() finished=()
  SHARD_START=() SHARD_SETTLE=()
  rm -f "$RESULTS_DIR/${name}-shard"*

  banner "${name}: ${TEST_CMD[*]}" "Filter: ${filter}" \
    "Shards: ${total} (HOMEs $(shard_home 0)..s$((total - 1)), TMPDIR $(shard_tmpdir N))"
  for ((i = 0; i < total; i++)); do
    prepare_shard_home "$i" || return 1
    run_shard "$name" "$i" "$total" "$filter"
  done

  # Polled rather than waited on: a shard that printed its summary but does
  # not exit is in the shutdown race above. It gets SHUTDOWN_GRACE seconds,
  # then it is ended and its summary taken.
  left="$total"
  while (( left > 0 )); do
    progressed=""
    for ((i = 0; i < total; i++)); do
      [[ -n "${finished[i]:-}" ]] && continue
      log="$RESULTS_DIR/${name}-shard${i}.log"
      if [[ -f "${log%.log}.rc" ]]; then
        finished[i]=1; (( left-- )); progressed=1
        status[i]="$(shard_verdict "$log")" || rc=1
        printf '  [shard %d/%d] %-9s %4ds  passed=%-5s failed=%-4s skipped=%-4s\n' \
          "$((i + 1))" "$total" "${status[i]}" "$(( SECONDS - SHARD_START[i] ))" $(gtest_counts "$log")
        continue
      fi
      [[ -f "$log" ]] && shard_has_summary "$log" || continue
      if [[ -z "${SHARD_SETTLE[i]}" ]]; then
        SHARD_SETTLE[i]="$SECONDS"
      elif (( SECONDS - SHARD_SETTLE[i] >= SHUTDOWN_GRACE )); then
        pid="$(cat "${log%.log}.pid" 2>/dev/null)"
        [[ "$pid" =~ ^[0-9]+$ ]] && kill -TERM "$pid" 2>/dev/null
        SHARD_SETTLE[i]="$SECONDS"
      fi
    done
    (( left > 0 )) && [[ -z "$progressed" ]] && sleep 1
  done

  for ((i = 0; i < total; i++)); do
    log="$RESULTS_DIR/${name}-shard${i}.log"
    logs+=("$log")
    [[ -f "${log%.log}.xml" ]] && xmls+=("${log%.log}.xml")
    case "${status[i]}" in
      PASS) ;;
      HUNG) echo "  note: shard $i passed but wedged on shutdown and was ended" \
                 "(known GC-vs-teardown race, not a test failure)" >&2 ;;
      TIMEOUT|NOSUMMARY|CRASH)
        echo; echo "------- shard $i (${status[i]}): $log -------"; tail -n 80 "$log" ;;
      *)
        echo; echo "------- shard $i (${status[i]}): $log -------"; gtest_failure_blocks "$log" ;;
    esac
  done
  cat "${logs[@]}" > "$RESULTS_DIR/${name}.log"
  sweep_gnupg_links
  merge_xml "$RESULTS_DIR/${name}.xml" "${xmls[@]}"
  return "$rc"
}

# run_gtest <name> <filter>: the filter in each test program of the tree, as
# <name>-core and <name>-app, sharded unless -p 1. Leaves <name>.log and
# <name>.xml holding both, and the counts in PART_COUNTS. A filter may match
# tests in only one program; one that matches none in either is a mistake.
run_gtest() {
  local name="$1" filter="$2" kind rc=0 ran
  local -a logs=() xmls=()
  for kind in "${TEST_PROGRAMS[@]}"; do
    select_test_binary "$kind"
    if (( PARALLEL > 1 )); then
      run_sharded "${name}-${kind}" "$filter" || rc=1
    else
      rm -f "$RESULTS_DIR/${name}-${kind}-shard"*
      run_serial "${name}-${kind}" "$filter" || rc=1
    fi
    logs+=("$RESULTS_DIR/${name}-${kind}.log")
    [[ -f "$RESULTS_DIR/${name}-${kind}.xml" ]] && xmls+=("$RESULTS_DIR/${name}-${kind}.xml")
  done
  cat "${logs[@]}" > "$RESULTS_DIR/${name}.log"
  merge_xml "$RESULTS_DIR/${name}.xml" "${xmls[@]}"
  PART_COUNTS="$(gtest_counts "$RESULTS_DIR/${name}.log")"
  (( PARALLEL > 1 )) && PART_NOTE="${PARALLEL} shards"

  # "[==========] N tests from M test suites ran." once per program and shard.
  ran="$(strip_ansi "$RESULTS_DIR/${name}.log" |
         grep -oE '^\[==========\] [0-9]+ tests? from' | grep -oE '[0-9]+' |
         awk '{s += $1} END {print s + 0}')"
  if (( ran == 0 )); then
    echo "error: the filter '${filter}' matched no test in either program" >&2
    rc=1
  fi
  return "$rc"
}

# --- the parts -----------------------------------------------------------------

# Every C++ test, or the -f filter's; under --asan without -f, the Lua error
# model (no longjmp across a live C++ object) and the stress tests.
part_cpp() {
  local filter="${CUSTOM_FILTER:-*}"
  [[ "$ASAN" != "no" && -z "$CUSTOM_FILTER" ]] && filter='Lua*:*Stress*'
  run_gtest cpp "$filter"
}

# The phone application's tests: its controllers and models on the core
# (gf_mob_tests, GoogleTest) and its QML pages (gf_mob_qml_tests, Qt Quick
# Test), in a HOME made afresh. A program that ran nothing is a failure.
part_mobile() {
  local log="$RESULTS_DIR/mobile.log" home="$BUILD_DIR/test-homes/mobile" rc=0 b
  banner "mobile: $(basename "$MOB_BIN"), $(basename "$MOB_QML_BIN")"
  : > "$log"
  rm -rf -- "$home"
  mkdir -p "$home"
  home="$(cd "$home" && pwd)"
  for b in "$MOB_BIN" "$MOB_QML_BIN"; do
    echo "--- $(basename "$b") ---" | tee -a "$log"
    with_timeout "$(part_timeout mobile)" \
      env HOME="$home" XDG_CONFIG_HOME="$home/.config" XDG_DATA_HOME="$home/.local/share" \
      XDG_CACHE_HOME="$home/.cache" XDG_STATE_HOME="$home/.local/state" "$b" 2>&1 |
      tee -a "$log"
    (( PIPESTATUS[0] == 0 )) || rc=1
  done

  # GoogleTest's summary plus Qt Quick Test's "Totals: P passed, F failed,
  # S skipped" line.
  local qp=0 qf=0 qs=0 p f s
  read -r qp qf qs < <(grep -oE '^Totals: [0-9]+ passed, [0-9]+ failed, [0-9]+ skipped' "$log" |
    head -n1 | grep -oE '[0-9]+' | xargs) || true
  read -r p f s <<<"$(gtest_counts "$log")"
  PART_COUNTS="$(( p + ${qp:-0} )) $(( f + ${qf:-0} )) $(( s + ${qs:-0} ))"
  if (( $(gtest_count "$log" '==========') == 0 || ${qp:-0} + ${qf:-0} == 0 )); then
    echo "error: a mobile test program ran no test" | tee -a "$log" >&2
    rc=1
  fi
  return "$rc"
}

# The modules' own GoogleTest binaries: separate programs, because the module
# code is built without the GF SDK behind it. Each target registers itself
# with gf_register_module_test(), and the build writes the list to
# test-bin/module-tests.list; exactly that list runs, side by side, each in a
# HOME of its own. A tree configured with GPGFRONTEND_MODULES_BUILD_TESTS must
# run them all; one without shows the part SKIPPED.
part_modules() {
  local log="$RESULTS_DIR/modules.log" list="$BUILD_DIR/test-bin/module-tests.list"
  local required="no" b name home status rc=0 missing=0
  local -a binaries=()
  tree_option "$BUILD_DIR" GPGFRONTEND_MODULES_BUILD_TESTS && required="yes"
  banner "modules: the binaries in $list"
  : > "$log"

  [[ -f "$list" ]] && mapfile -t binaries < <(grep -v '^$' "$list")
  if [[ "$DO_BUILD" != "no" && "$required" == "yes" ]]; then
    for b in "${binaries[@]}" ""; do
      [[ -z "$b" && ${#binaries[@]} -gt 0 ]] && break
      if [[ -z "$b" || ! -x "$b" || "$DO_BUILD" == "yes" ]]; then
        echo "==> Building gf_module_tests ($BUILD_DIR, -j$JOBS)" | tee -a "$log"
        cmake --build "$BUILD_DIR" --target gf_module_tests -j"$JOBS" 2>&1 | tee -a "$log"
        (( PIPESTATUS[0] == 0 )) || { echo "error: build failed" | tee -a "$log" >&2; return 1; }
        [[ -f "$list" ]] && mapfile -t binaries < <(grep -v '^$' "$list")
        break
      fi
    done
  fi

  if (( ${#binaries[@]} == 0 )); then
    if [[ "$required" == "yes" ]]; then
      echo "error: no module tests registered ($list missing or empty)" | tee -a "$log" >&2
      return 1
    fi
    PART_SKIP="tree has no module tests (GPGFRONTEND_MODULES_BUILD_TESTS)"
    echo "$PART_SKIP" >> "$log"
    return 0
  fi

  local -a present=()
  for b in "${binaries[@]}"; do
    if [[ -x "$b" ]]; then present+=("$b"); else
      echo "error: registered module test binary not built: $(basename "$b")" | tee -a "$log" >&2
      missing=1
    fi
  done
  (( missing == 0 )) || rc=1

  rm -f "$RESULTS_DIR"/modules-*.log "$RESULTS_DIR"/modules-*.rc
  for b in "${present[@]}"; do
    while (( $(jobs -rp | wc -l) >= PARALLEL )); do wait -n 2>/dev/null || sleep 0.2; done
    name="$(basename "$b")"
    home="$BUILD_DIR/test-homes/modules/$name"
    rm -rf -- "$home"
    mkdir -p "$home"/{.local/share,.local/state,.config,.cache}
    (
      export HOME="$home" XDG_DATA_HOME="$home/.local/share" XDG_CONFIG_HOME="$home/.config"
      export XDG_STATE_HOME="$home/.local/state" XDG_CACHE_HOME="$home/.cache"
      with_timeout "$(part_timeout modules)" "$b" > "$RESULTS_DIR/modules-${name}.log" 2>&1
      echo $? > "$RESULTS_DIR/modules-${name}.rc"
    ) &
  done
  wait

  # Joined in list order, so the log reads the same however they finished.
  # A binary that aborts prints no summary, so it is named here.
  for b in "${present[@]}"; do
    name="$(basename "$b")"
    echo "--- ${name} ---" >> "$log"
    cat "$RESULTS_DIR/modules-${name}.log" >> "$log"
    status="$(cat "$RESULTS_DIR/modules-${name}.rc" 2>/dev/null || echo 1)"
    if [[ "$status" != 0 ]]; then
      rc=1
      echo "error: ${name} exited with status ${status}$(crash_status "$status" &&
        echo ' (crashed)')" | tee -a "$log" >&2
    fi
  done
  PART_COUNTS="$(gtest_counts "$log")"
  PART_NOTE="${#present[@]} binaries"
  echo "  ${#present[@]} binaries: passed/failed/skipped = $PART_COUNTS"
  if sanitizer_reported "$log"; then
    echo "error: sanitizer reported an error in the module tests" >&2
    rc=1
  fi
  return "$rc"
}

# cargo test, then the slow #[ignore]d tests (RSA and post-quantum key
# generation, very large streams) on two threads, so several multi-second
# keygens do not contend for the same cores. `deferred_*` tests are left out:
# they encode behaviour the engine does not implement yet and are expected to
# fail (run them with `cd rust && cargo test -- --ignored deferred_`); so are
# the `large_file_*` ones, which --large-file-only runs. cargo's exit code
# decides.
part_rust() {
  local log="$RESULTS_DIR/rust.log" rc=0 limit
  banner "rust: cargo test, then the slow ignored tests ($RUST_DIR)"
  if ! command -v cargo >/dev/null 2>&1; then
    echo "error: cargo not found" | tee "$log" >&2
    return 1
  fi
  limit="$(part_timeout rust)"
  {
    ( cd "$RUST_DIR" && with_timeout "$limit" cargo test ) || rc=1
    ( cd "$RUST_DIR" && with_timeout "$limit" \
        cargo test -- --ignored --skip deferred_ --skip large_file_ --test-threads=2 ) || rc=1
    exit "$rc"
  } 2>&1 | tee "$log"
  rc="${PIPESTATUS[0]}"
  PART_COUNTS="$(cargo_counts "$log")"
  return "$rc"
}

# The tests of the repository's own tooling (the release tool, the battle and
# screenshot runners, the CI checks): stdlib unittest, each file in a process
# of its own (scripts/testing/unittest_pool.py), half the cores at once.
part_scripts() {
  local log="$RESULTS_DIR/scripts.log" jobs total
  jobs=$(( $(cores) / 2 )); (( jobs < 1 )) && jobs=1
  banner "scripts: unittest in scripts/tests, one process per file ($jobs at once)"
  with_timeout "$(part_timeout scripts)" \
    "$(python_cmd)" "$TESTING_DIR/unittest_pool.py" scripts/tests -j "$jobs" 2>&1 | tee "$log"
  local rc="${PIPESTATUS[0]}"
  total="$(grep -E '^TOTAL ran=' "$log" | tail -n1)"
  if [[ -z "$total" || "$total" == "TOTAL ran=0 "* ]]; then
    echo "error: no script tests ran" >&2
    return 1
  fi
  PART_COUNTS="$(sed -E 's/.* passed=([0-9]+) failed=([0-9]+) skipped=([0-9]+).*/\1 \2 \3/' <<<"$total")"
  return "$rc"
}

# The notes editor page (modules/src/m_notes/web): its JavaScript tests, and
# its committed dist/ and notices against what its sources build to. Offline:
# it needs Node and the packages its package-lock.json pins (npm ci there);
# without them it ran nothing, and says so.
part_web() {
  local dir="$REPO_ROOT/modules/src/m_notes/web" log="$RESULTS_DIR/web.log" rc
  banner "web: the notes editor page's tests and its dist/ check"
  : > "$log"
  if [[ ! -f "$dir/package.json" ]]; then
    PART_SKIP="no notes editor page in this checkout"
  elif ! command -v node >/dev/null 2>&1; then
    PART_SKIP="no node"
  elif [[ ! -d "$dir/node_modules" ]]; then
    PART_SKIP="its packages are not installed (npm ci in modules/src/m_notes/web)"
  fi
  if [[ -n "$PART_SKIP" ]]; then
    echo "$PART_SKIP" | tee -a "$log"
    return 0
  fi
  ( cd "$dir" && with_timeout "$(part_timeout web)" node tools/check.mjs ) 2>&1 | tee "$log"
  rc="${PIPESTATUS[0]}"
  PART_COUNTS="$(node_counts "$log")"
  return "$rc"
}
