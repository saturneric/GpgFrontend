/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
 *
 * This file is part of GpgFrontend.
 *
 * GpgFrontend is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GpgFrontend is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
 *
 * The initial version of the source code is inherited from
 * the gpg4usb project, which is under GPL-3.0-or-later.
 *
 * All the source code of GpgFrontend was modified and released by
 * Saturneric <eric@bktus.com> starting on May 12, 2021.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */
extern crate cbindgen;

use std::env;
use std::fs;
use std::path::PathBuf;
use std::process::Command;

/// Dependencies surfaced in the "About" dialog: the crates the engine's
/// cryptography and its key package files rest on. Each name must match a
/// `[[package]]` entry in `Cargo.lock`.
const TRACKED_DEPS: &[&str] = &[
    "pgp",
    "rsa",
    "rand",
    "zeroize",
    "argon2",
    "chacha20poly1305",
    "blake2",
    "sha2",
    "ciborium",
    "tar",
    "openpgp-card",
];

/// Capture the build environment (rustc version, target, profile) and the
/// resolved versions of the tracked dependencies, exporting each as a
/// compile-time environment variable consumed via `option_env!` in the crate.
/// The dependencies go into one variable, `GFR_DEPS`: `name=version` records
/// in `TRACKED_DEPS` order, separated by `;`.
fn emit_build_info(crate_dir: &str) {
    let rustc = env::var("RUSTC").unwrap_or_else(|_| "rustc".to_string());
    let rustc_version = Command::new(rustc)
        .arg("--version")
        .output()
        .ok()
        .filter(|o| o.status.success())
        .map(|o| String::from_utf8_lossy(&o.stdout).trim().to_string())
        .unwrap_or_default();
    println!("cargo:rustc-env=GFR_RUSTC_VERSION={rustc_version}");

    println!(
        "cargo:rustc-env=GFR_TARGET={}",
        env::var("TARGET").unwrap_or_default()
    );
    println!(
        "cargo:rustc-env=GFR_PROFILE={}",
        env::var("PROFILE").unwrap_or_default()
    );

    let deps = resolve_locked_versions(crate_dir);
    let records: Vec<String> = TRACKED_DEPS
        .iter()
        .filter_map(|name| {
            deps.get(*name)
                .map(|versions| format!("{name}={}", versions.join(", ")))
        })
        .collect();
    println!("cargo:rustc-env=GFR_DEPS={}", records.join(";"));
}

/// Parse `Cargo.lock` for the resolved versions of the tracked dependencies.
/// Returns a map of crate name to its versions (more than one when the lock
/// holds several); absent crates are omitted. A crate taken from git (the
/// patched `pgp`) has `+git.<commit>` added, so a fork is not mistaken for
/// the release it is based on.
fn resolve_locked_versions(crate_dir: &str) -> std::collections::HashMap<String, Vec<String>> {
    let mut versions: std::collections::HashMap<String, Vec<String>> =
        std::collections::HashMap::new();

    let lock_path = PathBuf::from(crate_dir).join("Cargo.lock");
    println!("cargo:rerun-if-changed={}", lock_path.display());

    let Ok(content) = fs::read_to_string(&lock_path) else {
        return versions;
    };

    for package in content.split("[[package]]").skip(1) {
        let field = |key: &str| {
            package.lines().find_map(|line| {
                line.trim()
                    .strip_prefix(key)
                    .and_then(|rest| rest.strip_prefix(" = \""))
                    .and_then(|rest| rest.strip_suffix('"'))
            })
        };
        let (Some(name), Some(version)) = (field("name"), field("version")) else {
            continue;
        };
        if !TRACKED_DEPS.contains(&name) {
            continue;
        }
        let mut version = version.to_string();
        if let Some(commit) = field("source")
            .filter(|source| source.starts_with("git+"))
            .and_then(|source| source.rsplit_once('#'))
            .map(|(_, commit)| commit)
        {
            version.push_str(&format!("+git.{}", &commit[..commit.len().min(12)]));
        }
        versions.entry(name.to_string()).or_default().push(version);
    }

    versions
}

fn main() {
    let crate_dir = env::var("CARGO_MANIFEST_DIR").unwrap();

    // Any `rerun-if-changed` line replaces cargo's own "rerun on any change in
    // the package", and Cargo.lock alone left the header stale after an FFI
    // change: C++ then compiled against an old struct layout and read the
    // wrong fields. The sources, the cbindgen config and this script decide
    // the header. cbindgen rewrites it only when its text changes, so C++ is
    // not rebuilt for a change that leaves the header as it was.
    for path in ["src", "cbindgen.toml", "build.rs"] {
        println!(
            "cargo:rerun-if-changed={}",
            PathBuf::from(&crate_dir).join(path).display()
        );
    }

    emit_build_info(&crate_dir);

    // The C++ header goes into the build tree that asked for it: CMake points
    // GFR_HEADER_DIR at its generated core/ directory, so two build trees
    // never share one copy and a read-only checkout still builds. A plain
    // cargo build, which no C++ reads, leaves it in OUT_DIR.
    println!("cargo:rerun-if-env-changed=GFR_HEADER_DIR");
    let mut output_file = match env::var_os("GFR_HEADER_DIR") {
        Some(dir) if !dir.is_empty() => PathBuf::from(dir),
        _ => PathBuf::from(env::var("OUT_DIR").unwrap()),
    };

    if !output_file.exists() {
        fs::create_dir_all(&output_file).expect("failed to create include directory");
    }

    output_file.push("GFCoreRust.h");

    let config = cbindgen::Config::from_root_or_default(&crate_dir);

    let written = cbindgen::Builder::new()
        .with_crate(crate_dir)
        .with_config(config)
        .with_language(cbindgen::Language::Cxx)
        .generate()
        .expect("failed to generate binding file")
        .write_to_file(&output_file);

    // A header that is missing, deleted by hand say, makes this script run
    // again. Watched only when this run left it as it was: cargo takes a file
    // written while the script runs for a changed input, and would run the
    // script, and rebuild the crate, once more for nothing. A run that wrote
    // it watches it from the next run on, which any source change starts.
    if !written {
        println!("cargo:rerun-if-changed={}", output_file.display());
    }
}
