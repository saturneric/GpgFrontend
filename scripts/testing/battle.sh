# SPDX-License-Identifier: GPL-3.0-or-later
#
# The battle phase of scripts/run_tests.sh: the major use cases, end to end in
# the real application (scripts/battle/battle.py on a screenshot-mode build),
# with the build's module status report beside them. Sourced, never run.
#
# The build is found, not configured:
#   1. $GF_SCREENSHOT_BINARY: a packaged build (an AppDir, an .app bundle, a
#      portable folder), as CI downloads it; nothing is built then;
#   2. the tree under test, when it is configured with the screenshot mode
#      (GPGFRONTEND_BUILD_SCREENSHOT_MODE=ON), as on Gitea;
#   3. build-screenshot beside it.
# A tree whose binary is missing is built in full first (the modules are part
# of what is tested). With none of them the part is SKIPPED, or fails on CI.
#
# The output is <results>/battle/: report.json, junit.xml (also copied to
# <results>/battle.xml), summary.md, and for each failed run its record, log
# and a picture of every window that was open.

# shellcheck shell=bash

# How many runs go at once: one where every window shares one desktop
# (macOS, Windows); on Linux, where each run has an Xvfb of its own, half the
# cores, at most 4.
battle_jobs() {
  [[ "$(host_os)" == "linux" ]] || { echo 1; return; }
  local n=$(( $(cores) / 2 ))
  (( n < 1 )) && n=1
  (( n > 4 )) && n=4
  echo "$n"
}

# battle_tree: the screenshot-mode tree to use, or nothing.
battle_tree() {
  local tree
  for tree in "$BUILD_DIR" build-screenshot; do
    if tree_option "$tree" GPGFRONTEND_BUILD_SCREENSHOT_MODE; then
      echo "$tree"
      return
    fi
  done
}

# battle_counts <report.json>: "passed failed skipped". A flaky run, a failed
# suite and a stopped harness count as failures.
battle_counts() {
  "$(python_cmd)" - "$1" <<'EOF'
import json, sys
r = json.load(open(sys.argv[1], encoding="utf-8"))
suites = r.get("suites") or []
passed = r["passed"] + sum(s["status"] == "passed" for s in suites)
failed = r["failed"] + r["flaky"] + sum(s["status"] != "passed" for s in suites) \
    + (1 if r.get("error") else 0)
print(passed, failed, r["skipped"])
EOF
}

part_battle() {
  local log="$RESULTS_DIR/battle.log" out="$RESULTS_DIR/battle"
  local binary="${GF_SCREENSHOT_BINARY:-}" tree="" jobs built committed
  jobs="$(battle_jobs)"
  : > "$log"

  if [[ -z "$binary" ]]; then
    tree="$(battle_tree)"
    if [[ -z "$tree" ]]; then
      local why="no screenshot-mode build (configure build-screenshot with"
      why+=" -DGPGFRONTEND_BUILD_SCREENSHOT_MODE=ON, or set GF_SCREENSHOT_BINARY)"
      banner "battle" "$why"
      echo "$why" >> "$log"
      if on_ci; then
        echo "error: $why" >&2
        return 1
      fi
      PART_SKIP="$why"
      return 0
    fi
    binary="$tree/artifacts/gpgfrontend"
  fi

  banner "battle: $binary" "Tier: $BATTLE_TIER, $jobs at once" "Report: $out"

  if [[ -n "$tree" ]]; then
    if [[ "$DO_BUILD" == "yes" || ( "$DO_BUILD" == "auto" && ! -x "$binary" ) ]]; then
      echo "==> Building $tree (-j$JOBS)" | tee -a "$log"
      cmake --build "$tree" -j"$JOBS" 2>&1 | tee -a "$log"
      (( PIPESTATUS[0] == 0 )) || { echo "error: build failed" | tee -a "$log" >&2; return 1; }
    elif built="$(stat -c %Y "$binary" 2>/dev/null)" &&
         committed="$(git log -1 --format=%ct 2>/dev/null)" && (( built < committed )); then
      # Only told: a rebuild of a stale tree can take many minutes.
      echo "note: $binary is older than the last commit; --build rebuilds it" | tee -a "$log"
    fi
  fi
  if [[ ! -e "$binary" ]]; then
    echo "error: no battle binary at $binary" | tee -a "$log" >&2
    return 1
  fi

  with_timeout "$(part_timeout battle)" \
    "$(python_cmd)" "$REPO_ROOT/scripts/battle/battle.py" --binary "$binary" --out "$out" \
    --tier "$BATTLE_TIER" -j "$jobs" --suite module-status 2>&1 | tee -a "$log"
  local rc="${PIPESTATUS[0]}"

  if [[ -f "$out/report.json" ]]; then
    PART_COUNTS="$(battle_counts "$out/report.json")"
    cp "$out/junit.xml" "$RESULTS_DIR/battle.xml" 2>/dev/null
  else
    PART_COUNTS="0 1 0"
  fi
  PART_NOTE="$BATTLE_TIER tier"
  return "$rc"
}
