#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Prove that a built module reaches the host ONLY through GFHostApi.
#
# A module is handed a capability table at activation, minted from its signed
# manifest, and everything it may do it does through that table. A direct link
# edge to the host defeats the whole arrangement: a module that calls
# GFGpgDecrypt by name never passes the gate that would have refused it.
#
# The build already forbids this -- gf_add_module() links gf_module_runtime
# and nothing else, refuses a host library anywhere in the link closure, and
# passes -Wl,--no-undefined on Linux. This script is the check on the ARTEFACT
# rather than on the intent, which is worth having separately because a link
# line is a claim and a binary is evidence: a hand-written build, or a linker
# that quietly tolerated something, shows up here and nowhere else. A dlopen()
# and dlsym() by name leaves only those two in the import table, so it is not
# something this can see.
#
# Three rules, per native:
#
#   1. No undefined dynamic symbol the host provides. Every such symbol would
#      be resolved against the host at load time, which is the old bypass
#      exactly. The host's names are: GF* (also inside a C++ name), anything
#      in the GpgFrontend, gf_host or gf_sdk_internal namespaces, the rPGP
#      engine's gfr_* functions, and the GnuPG libraries folded into the core
#      (gpgme_*, gpgrt_*, assuan_*, gpg_err*).
#   2. The only defined GF* export is GFModuleGetApi, the one symbol the
#      bootstrap requires. Anything else is host API leaking back out.
#   3. No host implementation library in the needed list: libgf_core,
#      libgf_shell, libgf_ui, libgf_res, libgf_test, libgf_sdk, and the GnuPG
#      libraries the host drives (libgpgme, libgpg-error, libassuan).
#   6. No Lua. The UI script interpreter is the host's (gf_lua, linked into
#      gf_ui only): a module ships its scripts as data and the host runs them
#      in a sandbox. A module carrying its own interpreter -- linked, imported
#      or statically folded in -- would run Lua outside that sandbox.
#
# The mirror rule, on the other side of the boundary (--host):
#
#   4. No host artifact -- neither a host library nor the application itself --
#      exports a public SDK entry point (GFSDK*, GFGpg*, GFUI*, GFPgp*,
#      GFCommand*, GFNative*, GFHtml*, and the rest of the domain prefixes). The public SDK is module-side and static
#      now; a host artifact exporting one of these names would mean the old
#      bypass had come back, and a module could reach it by name again.
#   5. GFHostApiInstallBridge is not dynamically visible. Caller and
#      implementation share a link unit, so it has no business being an export,
#      and an exported one would be a second way to install the bridge.
#
# Usage: scripts/check_module_boundary.sh [options] [FILE...]
#     --namespace-root DIR   scan DIR/<key>/native/* instead of naming files
#                            (default: build/artifacts/modules)
#     --host                 check HOST artifacts against rules 4-5 instead
#                            (default: build/artifacts/{gpgfrontend,libgf_*.so})
#     --artifact-dir DIR     where --host looks (default: build/artifacts)
#     --expect-count N       fail unless exactly N natives were checked
#                            (a file that could not be inspected is not)
#     --allow-missing-tools  SKIP a file whose platform inspector is missing
#                            instead of failing (also GF_ALLOW_MISSING_BOUNDARY_TOOLS=1)
#     --quiet                only report failures
#
# Checks every file, then exits non-zero if any rule is broken, naming each
# file and symbol.
#
# Where the platform's inspector is missing the check FAILS, because "we could
# not look" and "we looked and it was fine" are different answers and only one
# of them is a pass. --allow-missing-tools turns that into a SKIP, always
# printed (also under --quiet) and never counted as a checked file.

set -euo pipefail

NAMESPACE_ROOT="build/artifacts/modules"
ARTIFACT_DIR="build/artifacts"
HOST_MODE=0
EXPECT_COUNT=""
QUIET=0
ALLOW_MISSING_TOOLS="${GF_ALLOW_MISSING_BOUNDARY_TOOLS:-0}"
FILES=()

while [[ $# -gt 0 ]]; do
  case "$1" in
    --namespace-root) NAMESPACE_ROOT="$2"; shift 2 ;;
    --host)           HOST_MODE=1;         shift ;;
    --artifact-dir)   ARTIFACT_DIR="$2";   shift 2 ;;
    --expect-count)   EXPECT_COUNT="$2";   shift 2 ;;
    --quiet)          QUIET=1;             shift ;;
    --allow-missing-tools) ALLOW_MISSING_TOOLS=1; shift ;;
    -h|--help)        sed -n '3,67p' "$0"; exit 0 ;;
    -*) echo "check_module_boundary: unknown option $1" >&2; exit 2 ;;
    *)  FILES+=("$1"); shift ;;
  esac
done

have() { command -v "$1" >/dev/null 2>&1; }
say()  { [[ "$QUIET" -eq 1 ]] || echo "$@"; }

# The one symbol a module is required to export, and the only one it may.
readonly ALLOWED_EXPORT="GFModuleGetApi"
# Every shared host library. libgf_sdk is a static archive now and is never
# NEEDED; it stays listed so a return to a shared SDK is still caught.
readonly FORBIDDEN_LIBS="libgf_core|libgf_shell|libgf_ui|libgf_res|libgf_test|libgf_sdk|libgpgme|libgpg-error|libassuan"
# Rule 1, matched against raw (mangled) names with any @version suffix and the
# Mach-O leading underscore removed. A mangled name spells a namespace or a
# function as <length><name>, so these match inside one wherever it appears:
# a function, a method, a vtable, a template argument.
readonly HOST_C_SYMBOLS='^(GF[A-Z]|gfr_|gpgme_|_gpgme_|gpgrt_|_gpgrt_|assuan_|_assuan_|gpg_err|gpg_strerror)'
readonly HOST_CXX_SYMBOLS='^_Z(.*[^0-9](11GpgFrontend|7gf_host|15gf_sdk_internal)|.*[0-9]GF[A-Z])'

# Rule 6: the Lua C API and library entry points, and a Lua shared library.
readonly LUA_SYMBOLS='\b_?(lua_|luaL_|luaopen_)[A-Za-z0-9_]+'
readonly LUA_LIBS='liblua[^ ]*|lua[0-9.]*\.dll'
# And the interpreter's own text, read from the file's bytes: a stripped ELF or
# a PE has no symbol table to show a statically folded-in interpreter. The
# version ident (lapi.c) and a VM error message, in case the linker dropped
# the ident as unreferenced.
# shellcheck disable=SC2016  # a literal $ in the pattern
readonly LUA_TEXT='\$LuaVersion: Lua [0-9.]+|attempt to %s a %s value'

failures=0
checked=0
skipped=0

# host_imports: read undefined symbol names, one per line, and print the
# ones the host provides (rule 1).
host_imports() {
  sed -E 's/@.*$//' | grep -E "${HOST_C_SYMBOLS}|${HOST_CXX_SYMBOLS}" \
    | sort -u || true
}

# lua_text <file>: the Lua interpreter's strings the file carries (rule 6).
lua_text() {
  grep -aoE "${LUA_TEXT}" "$1" 2>/dev/null | sort -u || true
}

# fail <message> [<list>...]: each list is newline-separated, as the nm,
# readelf and objdump pipelines above print it, and is shown one entry per
# line. Passed quoted: split on whitespace, "DLL Name: gf_core.dll" became
# three entries, and a symbol could be globbed against the working directory.
fail() {
  echo "check_module_boundary: FAIL $1" >&2
  shift
  local list line
  for list in "$@"; do
    while IFS= read -r line; do
      if [[ -n "$line" ]]; then echo "    $line" >&2; fi
    done <<< "$list"
  done
  failures=$((failures + 1))
}

# missing_tools <file> <tools>: the file cannot be inspected here.
missing_tools() {
  if [[ "$ALLOW_MISSING_TOOLS" == "1" ]]; then
    echo "check_module_boundary: SKIP $1 ($2 not available)" >&2
    skipped=$((skipped + 1))
  else
    fail "$1 could not be inspected: $2 not available" \
      "(--allow-missing-tools to skip it deliberately)"
  fi
}

check_elf() {
  local f="$1"

  if ! have nm || ! have readelf; then
    missing_tools "$f" "nm/readelf"
    return 0
  fi

  local undef exported needed
  undef=$(nm -D --undefined-only "$f" 2>/dev/null | awk '{print $NF}' \
            | host_imports)
  exported=$(nm -D --defined-only "$f" 2>/dev/null \
            | grep -oE '\bGF[A-Z][A-Za-z0-9_]*' | sort -u || true)
  needed=$(readelf -d "$f" 2>/dev/null \
            | grep -E 'NEEDED' | grep -oE "(${FORBIDDEN_LIBS})[^]]*" || true)

  if [[ -n "$undef" ]]; then
    fail "$f imports host symbols; it must reach the host only through the \
GFHostApi table it is given at activation" "$undef"
  fi

  local extra
  extra=$(echo "$exported" | grep -v "^${ALLOWED_EXPORT}$" || true)
  if [[ -n "$extra" ]]; then
    fail "$f exports GF* symbols other than ${ALLOWED_EXPORT}" "$extra"
  fi

  if [[ -n "$needed" ]]; then
    fail "$f links a host implementation library" "$needed"
  fi

  # The full symbol table, not only the dynamic one: a statically folded-in
  # interpreter exports nothing and imports nothing, and only shows up here.
  # A stripped native has no such table, which leaves its strings.
  local lua lua_libs lua_strings
  lua=$( { nm -D "$f" 2>/dev/null; nm "$f" 2>/dev/null; } \
            | grep -oE "${LUA_SYMBOLS}" | sort -u || true)
  lua_libs=$(readelf -d "$f" 2>/dev/null \
            | grep -E 'NEEDED' | grep -oE "${LUA_LIBS}" || true)
  lua_strings=$(lua_text "$f")
  if [[ -n "$lua" || -n "$lua_libs" || -n "$lua_strings" ]]; then
    fail "$f carries a Lua interpreter; UI scripts run only in the host's \
sandbox" "$lua" "$lua_libs" "$lua_strings"
  fi
}

check_macho() {
  local f="$1"

  if ! have nm || ! have otool; then
    missing_tools "$f" "nm/otool"
    return 0
  fi

  # -u alone: undefined external symbols. (-U is the opposite, "no undefined
  # symbols", so -gU -u listed nothing and the rule never fired.)
  local undef exported needed
  undef=$(nm -g -u "$f" 2>/dev/null | awk '{print $NF}' | sed 's/^_//' \
            | host_imports)
  exported=$(nm -gU --defined-only "$f" 2>/dev/null \
            | grep -oE '\b_?GF[A-Z][A-Za-z0-9_]*' | sed 's/^_//' | sort -u \
            || true)
  needed=$(otool -L "$f" 2>/dev/null \
            | grep -oE "(${FORBIDDEN_LIBS})[^ ]*" || true)

  if [[ -n "$undef" ]]; then
    fail "$f imports host symbols" "$undef"
  fi
  local extra
  extra=$(echo "$exported" | grep -v "^${ALLOWED_EXPORT}$" || true)
  if [[ -n "$extra" ]]; then
    fail "$f exports GF* symbols other than ${ALLOWED_EXPORT}" "$extra"
  fi
  if [[ -n "$needed" ]]; then
    fail "$f links a host implementation library" "$needed"
  fi

  local lua lua_libs lua_strings
  lua=$(nm "$f" 2>/dev/null | grep -oE "${LUA_SYMBOLS}" | sed 's/^_//' \
            | sort -u || true)
  lua_libs=$(otool -L "$f" 2>/dev/null | grep -oE "${LUA_LIBS}" || true)
  lua_strings=$(lua_text "$f")
  if [[ -n "$lua" || -n "$lua_libs" || -n "$lua_strings" ]]; then
    fail "$f carries a Lua interpreter" "$lua" "$lua_libs" "$lua_strings"
  fi
}

check_pe() {
  local f="$1"

  if ! have objdump; then
    missing_tools "$f" "objdump"
    return 0
  fi

  # A PE import table names the DLL and the symbol together, which is more
  # than ELF gives us -- so the forbidden-library rule and the forbidden-symbol
  # rule are one read.
  local imports exported
  imports=$(objdump -p "$f" 2>/dev/null \
            | grep -iE "DLL Name: (lib)?(gf_core|gf_shell|gf_ui|gf_sdk|gpgfrontend\.exe|gpgme|gpg-error|assuan)" \
            || true)
  exported=$(objdump -p "$f" 2>/dev/null \
            | grep -oE '\bGF[A-Z][A-Za-z0-9_]*' | sort -u || true)

  if [[ -n "$imports" ]]; then
    fail "$f imports from a host implementation DLL" "$imports"
  fi
  # objdump -p shows imports and exports only; a statically linked
  # interpreter is in neither, so its strings are the evidence.
  local lua lua_strings
  lua=$(objdump -p "$f" 2>/dev/null \
            | grep -oiE "DLL Name: (${LUA_LIBS})|${LUA_SYMBOLS}" || true)
  lua_strings=$(lua_text "$f")
  if [[ -n "$lua" || -n "$lua_strings" ]]; then
    fail "$f carries a Lua interpreter" "$lua" "$lua_strings"
  fi
  local extra
  extra=$(echo "$exported" | grep -v "^${ALLOWED_EXPORT}$" || true)
  if [[ -n "$extra" ]]; then
    fail "$f exports GF* symbols other than ${ALLOWED_EXPORT}" "$extra"
  fi
}

# ---------------------------------------------------------------- host side

# The public SDK's domain prefixes, as §4 of the API redesign named them. A
# host artifact defining any of these is the bypass the whole design removed.
# Domains added since (archive, TLS, web editor, string lists) are listed too;
# a new public header's prefix belongs here.
readonly PUBLIC_SDK_PREFIXES='GF(SDK|Gpg|Pgp|UI|Editor|Storage|Process|App|Log|Mem|Buffer|Module|Event|Compare|Command|Native|Html|Archive|Tls|WebEditor|StringList|ListOutstanding)'
readonly HIDDEN_HOST_SYMBOLS='GFHostApiInstallBridge'

check_host_elf() {
  local f="$1"

  if ! have nm; then
    missing_tools "$f" "nm"
    return 0
  fi

  local exported leaked hidden
  exported=$(nm -D --defined-only "$f" 2>/dev/null \
            | grep -oE '\bGF[A-Z][A-Za-z0-9_]*' | sort -u || true)

  leaked=$(echo "$exported" | grep -E "^${PUBLIC_SDK_PREFIXES}" || true)
  if [[ -n "$leaked" ]]; then
    fail "$f exports public SDK entry points; the public SDK is module-side \
and must not be reachable from the host by name" "$leaked"
  fi

  hidden=$(echo "$exported" | grep -E "^(${HIDDEN_HOST_SYMBOLS})$" || true)
  if [[ -n "$hidden" ]]; then
    fail "$f exports a symbol that must stay internal to its link unit" "$hidden"
  fi
}

check_host_macho() {
  local f="$1"

  if ! have nm; then
    missing_tools "$f" "nm"
    return 0
  fi

  local exported leaked hidden
  exported=$(nm -gU --defined-only "$f" 2>/dev/null \
            | grep -oE '\b_?GF[A-Z][A-Za-z0-9_]*' | sed 's/^_//' | sort -u \
            || true)
  leaked=$(echo "$exported" | grep -E "^${PUBLIC_SDK_PREFIXES}" || true)
  if [[ -n "$leaked" ]]; then
    fail "$f exports public SDK entry points" "$leaked"
  fi
  hidden=$(echo "$exported" | grep -E "^(${HIDDEN_HOST_SYMBOLS})$" || true)
  if [[ -n "$hidden" ]]; then
    fail "$f exports a symbol that must stay internal to its link unit" "$hidden"
  fi
}

check_host_pe() {
  local f="$1"

  if ! have objdump; then
    missing_tools "$f" "objdump"
    return 0
  fi

  local exported leaked hidden
  exported=$(objdump -p "$f" 2>/dev/null \
            | grep -oE '\bGF[A-Z][A-Za-z0-9_]*' | sort -u || true)
  leaked=$(echo "$exported" | grep -E "^${PUBLIC_SDK_PREFIXES}" || true)
  if [[ -n "$leaked" ]]; then
    fail "$f exports public SDK entry points" "$leaked"
  fi
  hidden=$(echo "$exported" | grep -E "^(${HIDDEN_HOST_SYMBOLS})$" || true)
  if [[ -n "$hidden" ]]; then
    fail "$f exports a symbol that must stay internal to its link unit" "$hidden"
  fi
}

check_one() {
  local f="$1"
  [[ -f "$f" ]] || { fail "$f does not exist"; return; }
  checked=$((checked + 1))
  say "  $f"

  if [[ "$HOST_MODE" -eq 1 ]]; then
    case "$f" in
      *.dll) check_host_pe "$f" ;;
      *.dylib) check_host_macho "$f" ;;
      *) check_host_elf "$f" ;;
    esac
    return
  fi

  case "$f" in
    *.dll) check_pe "$f" ;;
    *.dylib) check_macho "$f" ;;
    *) check_elf "$f" ;;
  esac
}

if [[ ${#FILES[@]} -eq 0 && "$HOST_MODE" -eq 1 ]]; then
  if [[ ! -d "$ARTIFACT_DIR" ]]; then
    echo "check_module_boundary: no such artifact dir: $ARTIFACT_DIR" >&2
    exit 2
  fi
  # The application and every host library beside it. The glob deliberately
  # follows the unversioned symlinks only, so a stale libgf_*.so.X.Y.Z left
  # behind by an earlier build is not mistaken for a current artifact.
  while IFS= read -r -d '' f; do
    FILES+=("$f")
  done < <(find "$ARTIFACT_DIR" -maxdepth 1 \
             \( -name 'gpgfrontend' -o -name 'gpgfrontend.exe' \
                -o -name 'libgf_*.so' -o -name 'libgf_*.dylib' \
                -o -name 'gf_*.dll' \) -print0 | sort -z)
  if [[ ${#FILES[@]} -eq 0 ]]; then
    echo "check_module_boundary: no host artifacts under $ARTIFACT_DIR" >&2
    exit 2
  fi
fi

if [[ ${#FILES[@]} -eq 0 ]]; then
  if [[ ! -d "$NAMESPACE_ROOT" ]]; then
    echo "check_module_boundary: no such namespace root: $NAMESPACE_ROOT" >&2
    exit 2
  fi
  while IFS= read -r -d '' f; do
    FILES+=("$f")
  done < <(find "$NAMESPACE_ROOT" -mindepth 3 -maxdepth 3 -type f \
             \( -name '*.so' -o -name '*.dylib' -o -name '*.dll' \) -print0 \
           | sort -z)
fi

if [[ "$HOST_MODE" -eq 1 ]]; then
  say "check_module_boundary: ${#FILES[@]} host artifact(s)"
else
  say "check_module_boundary: ${#FILES[@]} native(s)"
fi
for f in "${FILES[@]}"; do check_one "$f"; done

checked=$((checked - skipped))
if [[ -n "$EXPECT_COUNT" && "$checked" -ne "$EXPECT_COUNT" ]]; then
  echo "check_module_boundary: expected $EXPECT_COUNT file(s), checked \
$checked ($skipped skipped)" >&2
  exit 1
fi

if [[ "$failures" -ne 0 ]]; then
  echo "check_module_boundary: $failures artifact(s) broke the boundary" >&2
  exit 1
fi

if [[ "$skipped" -ne 0 ]]; then
  echo "check_module_boundary: ok for $checked, $skipped NOT inspected" >&2
else
  say "check_module_boundary: ok"
fi
