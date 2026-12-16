# SPDX-License-Identifier: GPL-3.0-or-later
#
# What every part of scripts/run_tests.sh shares: banners, time limits, the
# reading of a GoogleTest log, the questions asked of a CMake tree, and the
# recorded result of each part with the summary made from them. Sourced, never
# run.

# shellcheck shell=bash

# --- output ------------------------------------------------------------------

# banner <title> [line...]: the header a part prints before it starts.
banner() {
  echo
  echo "============================================================"
  echo "  $1"
  shift
  local line
  for line in "$@"; do echo "  $line"; done
  echo "============================================================"
}

# --- environment -------------------------------------------------------------

# on_ci: is this a CI run? Both GitHub and Gitea set CI=true. There a piece
# that would locally be skipped (no screenshot-mode build, say) is a failure.
on_ci() {
  case "${CI:-}" in ""|false|0) return 1 ;; esac
  return 0
}

# host_os: linux, macos or windows.
host_os() {
  case "$(uname -s)" in
    Darwin) echo macos ;;
    MINGW*|MSYS*|CYGWIN*) echo windows ;;
    *) echo linux ;;
  esac
}

# cores: the processor count, 2 where it cannot be read.
cores() { nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2; }

# The Python the script tests and the battle run under: $GF_PYTHON (CI sets it
# where the interpreter is not python3), else python3.
python_cmd() { echo "${GF_PYTHON:-python3}"; }

# --- time limits ---------------------------------------------------------------

# part_timeout <part>: the hard limit, in seconds, of one program of a part;
# 0 for none. A shard gets the longer of this and GF_SHARD_TIMEOUT.
part_timeout() {
  # A sanitized program is several times slower; its CI job bounds it whole.
  [[ "$ASAN" != "no" ]] && { echo 0; return; }
  case "$1" in
    cpp*) echo 2400 ;;
    rust) echo 1800 ;;
    modules|mobile) echo 900 ;;
    scripts|web) echo 600 ;;
    # Each battle run has its own budget; this bounds the whole tier.
    battle) echo 7200 ;;
    *) echo 0 ;;
  esac
}

# with_timeout <seconds> <command...>: run it, ended after <seconds> where
# timeout(1) exists (not on macOS); a run that was ended says so. timeout(1)
# puts the command in a process group of its own, out of reach of Ctrl-C, so
# its pid goes to $RUN_PIDS, whose processes the script's signal traps end.
with_timeout() {
  local secs="$1"
  shift
  if (( secs <= 0 )) || ! command -v timeout >/dev/null 2>&1; then
    "$@"
    return
  fi
  timeout --kill-after=30 "$secs" "$@" &
  local pid=$!
  echo "$pid" >> "$RUN_PIDS"
  wait "$pid"
  local rc=$?
  if (( rc == 124 || rc == 137 )); then
    echo "error: $(basename "$1") timed out after ${secs}s" >&2
  fi
  return "$rc"
}

# Ends whatever with_timeout started; reached only through the signal traps.
# shellcheck disable=SC2317
kill_timed() {
  local pid
  [[ -f "${RUN_PIDS:-}" ]] || return 0
  while read -r pid; do
    [[ "$pid" =~ ^[0-9]+$ ]] && kill -TERM "$pid" 2>/dev/null
  done < "$RUN_PIDS"
}

# --- GoogleTest logs ---------------------------------------------------------

# With GTEST_COLOR=yes GoogleTest emits its escape sequence *before* the
# bracket, so the teed log holds "\033[0;32m[  PASSED  ]" and an anchored
# '^\[  PASSED  \]' never matches. Tolerate the prefix instead of giving up
# the colour. $'...' so the pattern holds a real ESC byte: grep -E has no \x
# escapes.
GT_ANSI=$'(\x1b\\[[0-9;]*m)?'

# The log with GoogleTest's colour codes removed. They also sit inside the
# summary ("[  PASSED  ] ESC[m3 tests."), not only before it.
strip_ansi() { sed $'s/\x1b\\[[0-9;]*m//g' "$1"; }

# A test program killed by a signal (SIGILL, SIGABRT, SIGBUS, SIGFPE, SIGSEGV)
# crashed, whatever it printed before. 128 + the signal number.
crash_status() { case "$1" in 132|134|135|136|139) return 0 ;; esac; return 1; }

# A sanitizer report is a failure even when every assertion passed.
sanitizer_reported() {
  [[ "$ASAN" != "no" ]] &&
    grep -qE 'ERROR: AddressSanitizer|runtime error:|SUMMARY: (Address|Undefined)Sanitizer' "$1"
}

# gtest_count <log> <bracket-label>  e.g. gtest_count cpp.log '  PASSED  '
# Summed: a sharded log is the concatenation of its shard logs, one summary
# each. The '[0-9]+ test' tail keeps the per-test '[  FAILED  ] Suite.Test'
# lines out.
gtest_count() {
  [[ -f "$1" ]] || { echo 0; return; }
  strip_ansi "$1" | grep -oE "\[$2\] [0-9]+ test" \
    | grep -oE '[0-9]+' | awk '{s+=$1} END{print s+0}'
}

# gtest_counts <log>: "passed failed skipped".
gtest_counts() {
  echo "$(gtest_count "$1" '  PASSED  ') $(gtest_count "$1" '  FAILED  ')" \
       "$(gtest_count "$1" '  SKIPPED ')"
}

# gtest_failed <log>: did any test in it fail?
gtest_failed() {
  grep -qE "^${GT_ANSI}\[  FAILED  \]|[0-9]+ FAILED TEST" "$1"
}

# gtest_passed <log>: did it reach GoogleTest's PASSED summary?
gtest_passed() {
  grep -qE "^${GT_ANSI}\[  PASSED  \]" "$1"
}

# The failing [ RUN ] .. [  FAILED  ] blocks of a GoogleTest log, and its
# final summary; the passing tests are dropped.
gtest_failure_blocks() {
  awk '/\[ RUN      \]/ { buf = $0 "\n"; in_run = 1; next }
       in_run          { buf = buf $0 "\n" }
       /\[       OK \]/ { in_run = 0; next }
       /\[  FAILED  \]/ { if (in_run) printf "%s", buf; in_run = 0 }' "$1" \
    | head -n 400
  sed -n '/\[==========\].*ran\./,$p' "$1" | head -n 60
}

# cargo_counts <log>: "passed failed ignored", summed over cargo's
# "test result: ok. N passed; M failed; K ignored; ..." lines, one per test
# binary. Only those lines: a log line such as "unlocking key ...8497 failed"
# counted its fingerprint's last digits as failures.
# node_counts <log>: "passed failed skipped" from node --test's summary.
node_counts() {
  local what out=""
  for what in pass fail skipped; do
    out+="$(grep -oE "^ℹ $what [0-9]+" "$1" 2>/dev/null | tail -n1 | grep -oE '[0-9]+$' ||
      echo 0) "
  done
  echo "${out% }"
}

cargo_counts() {
  local what out=""
  for what in passed failed ignored; do
    out+="$(grep -E '^test result:' "$1" 2>/dev/null | grep -oE "[0-9]+ $what" |
      grep -oE '[0-9]+' | awk '{s+=$1} END{print s+0}') "
  done
  echo "${out% }"
}

# --- CMake trees -------------------------------------------------------------

# tree_option <dir> <OPTION>: was the tree configured with OPTION on?
tree_option() {
  grep -qiE "^$2:BOOL=(ON|TRUE|YES|Y|1)\$" "$1/CMakeCache.txt" 2>/dev/null
}

# tree_string <dir> <VARIABLE>: a string from the tree's cache, or nothing.
tree_string() {
  sed -n "s/^$2:[A-Z]*=//p" "$1/CMakeCache.txt" 2>/dev/null | head -n1
}

# --- results -----------------------------------------------------------------
# A part is a function part_<name> (dashes become underscores). It returns 0
# or 1, leaves its output in $RESULTS_DIR/<name>.log, and sets:
#   PART_COUNTS  "passed failed skipped"
#   PART_SKIP    why it ran nothing: reported SKIPPED, never as passed
#   PART_NOTE    anything else worth a word in the summary ("6 shards")
# run_part writes them to $RESULTS_DIR/<name>.result, which the summary reads.

run_part() {
  local name="$1" fn="part_${1//-/_}" start="$SECONDS" rc verdict
  PART_SKIP="" PART_COUNTS="" PART_NOTE=""
  rm -f "$RESULTS_DIR/${name}.result"
  "$fn"
  rc=$?
  if (( rc != 0 )); then verdict="FAIL"
  elif [[ -n "$PART_SKIP" ]]; then verdict="SKIPPED"
  else verdict="ok"
  fi
  printf '%s\t%s\t%s\t%s\n' "$verdict" "$(( SECONDS - start ))" "$PART_COUNTS" \
    "${PART_SKIP:-$PART_NOTE}" > "$RESULTS_DIR/${name}.result"
  return "$rc"
}

# part_field <name> verdict|seconds|counts|note
part_field() {
  local file="$RESULTS_DIR/$1.result" n
  case "$2" in verdict) n=1 ;; seconds) n=2 ;; counts) n=3 ;; *) n=4 ;; esac
  if [[ ! -f "$file" ]]; then
    case "$2" in verdict) echo "FAIL" ;; seconds) echo 0 ;; esac
    return
  fi
  cut -f "$n" "$file"
}

# print_summary <phase:part,part...>...: per phase its verdict and time, a row
# per part, then the RESULT line. Returns 1 when any part failed.
print_summary() {
  local spec phase part verdict secs note passed failed skipped rc=0
  local phase_failed phase_secs
  local -a parts
  banner "Summary"
  for spec in "$@"; do
    phase="${spec%%:*}"
    IFS=',' read -r -a parts <<<"${spec#*:}"
    phase_failed=0 phase_secs=0
    for part in "${parts[@]}"; do
      [[ "$(part_field "$part" verdict)" == "FAIL" ]] && phase_failed=1
      secs="$(part_field "$part" seconds)"
      phase_secs=$(( phase_secs + ${secs:-0} ))
    done
    (( phase_failed )) && rc=1
    verdict="ok"; (( phase_failed )) && verdict="FAIL"
    printf '  %-12s %-7s %5ss\n' "$phase" "$verdict" "$phase_secs"
    for part in "${parts[@]}"; do
      verdict="$(part_field "$part" verdict)"
      secs="$(part_field "$part" seconds)"
      note="$(part_field "$part" note)"
      if [[ "$verdict" == "SKIPPED" ]]; then
        printf '    %-10s %-7s %5ss  %s\n' "$part" "SKIPPED" "${secs:-0}" "$note"
        continue
      fi
      read -r passed failed skipped <<<"$(part_field "$part" counts)"
      printf '    %-10s %-7s %5ss  passed=%-5s failed=%-4s skipped=%-4s %s\n' \
        "$part" "$verdict" "${secs:-0}" "${passed:-0}" "${failed:-0}" "${skipped:-0}" \
        "${note:+($note)}"
    done
  done
  echo "  Logs and XML reports: ${RESULTS_DIR}/"
  echo
  if (( rc == 0 )); then echo "RESULT: PASS"; else echo "RESULT: FAIL"; fi
  return "$rc"
}
