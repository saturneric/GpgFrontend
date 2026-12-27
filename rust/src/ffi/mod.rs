/*
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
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

//! Basic runtime entry points: version query and logger initialisation.

use std::ffi::{CString, c_char};

use log::LevelFilter;

pub mod card;
pub mod crypto;
pub mod inspect;
pub mod key;
pub mod keygen;
pub mod keypack;
pub mod mem;
pub mod pipe;
pub mod user_id;

/// The engine version. The engine ships with the Host, so CMake passes the
/// Host's version in and there is no separate number to bump; a plain `cargo`
/// build, which has no Host, falls back to the crate version.
pub const ENGINE_VERSION: &str = match option_env!("GFR_ENGINE_VERSION") {
    Some(v) => v,
    None => env!("CARGO_PKG_VERSION"),
};

/// Every type the generated header declares with a C layout, by its name in
/// the header: the size and alignment the engine gives it.
macro_rules! abi_layouts {
    ($($name:ident),* $(,)?) => {
        /// The (name, size, align) of every type in [`gfr_abi_type_layout`].
        pub(crate) const ABI_LAYOUTS: &[(&str, usize, usize)] = &[
            $((
                stringify!($name),
                std::mem::size_of::<crate::types::$name>(),
                std::mem::align_of::<crate::types::$name>(),
            ),)*
        ];
    };
}

abi_layouts!(
    GfrStatus,
    GfrBuffer,
    GfrOpenPGPKeyVersion,
    GfrKeyAlgo,
    GfrSignMode,
    GfrRevocationCode,
    GfrKeyConfig,
    GfrKeyGenerateResult,
    GfrSubkeyMetadataC,
    GfrUserIdC,
    GfrKeyMetadataC,
    GfrSignatureStatus,
    GfrSignatureResultC,
    GfrRecipientStatus,
    GfrRecipientResultC,
    GfrInvalidRecipientC,
    GfrSignMetadataC,
    GfrEncryptMetadataC,
    GfrDecryptMetadataC,
    GfrVerifyMetadataC,
    GfrEncryptResultC,
    GfrDecryptResultC,
    GfrSignResultC,
    GfrVerifyResultC,
    GfrEncryptAndSignResultC,
    GfrDecryptAndVerifyResultC,
    GfrPassphraseState,
    GfrPasswordFetchStatus,
    GfrCardCode,
    GfrCardPrompt,
    GfrCardConnection,
    GfrCardHost,
    GfrKeypackProtection,
    GfrKeypackHeaderC,
    GfrKeypackWriteResultC,
    GfrKeypackKeyC,
    GfrPipeStore,
    GfrPipeAsk,
    GfrPipeHost,
);

/// The size and alignment the engine gives the type the header calls `name`.
///
/// The header is generated at build time, and a build tree can link an engine
/// built from other sources than the header it compiled against; the host
/// compares these with its own `sizeof`/`alignof` to catch that.
///
/// Returns false, writing nothing, for a null argument or a name that is no
/// such type.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_abi_type_layout(
    name: *const c_char,
    out_size: *mut usize,
    out_align: *mut usize,
) -> bool {
    if name.is_null() || out_size.is_null() || out_align.is_null() {
        return false;
    }
    // SAFETY: a non-null name is a NUL-terminated string the caller owns for
    // the duration of the call.
    let name = unsafe { std::ffi::CStr::from_ptr(name) };
    let Ok(name) = name.to_str() else {
        return false;
    };
    let Some(&(_, size, align)) = ABI_LAYOUTS.iter().find(|(n, _, _)| *n == name) else {
        return false;
    };
    // SAFETY: both out pointers are non-null and point to writable usize.
    unsafe {
        *out_size = size;
        *out_align = align;
    }
    true
}

/// Log a greeting that includes the Rust engine version. Used to confirm the
/// Rust library was loaded successfully at application startup.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_rust_hello() {
    log::info!("Hello from Rust! (Rust Engine version {})", ENGINE_VERSION);
}

/// Return the Rust engine version string as a heap-allocated C string.
///
/// The caller is responsible for freeing the returned pointer with
/// `gfr_crypto_free_string`.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_rust_engine_version() -> *mut c_char {
    let ver_str = CString::new(ENGINE_VERSION).unwrap_or_else(|_| CString::new("0.0.0").unwrap());
    ver_str.into_raw()
}

/// Return build details of the Rust engine as a heap-allocated C string.
///
/// The payload is a newline-delimited list of `key\tvalue` records describing
/// the engine version, the compiler/target/profile it was built with, and the
/// resolved versions of key dependencies (each prefixed with `dep:`). Values
/// captured at build time (see `build.rs`) may be empty if unavailable.
///
/// The caller is responsible for freeing the returned pointer with
/// `gfr_crypto_free_string`.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_rust_engine_build_info() -> *mut c_char {
    let mut records: Vec<(String, String)> = vec![
        ("engine".to_string(), ENGINE_VERSION.to_string()),
        (
            "rustc".to_string(),
            option_env!("GFR_RUSTC_VERSION")
                .unwrap_or_default()
                .to_string(),
        ),
        (
            "target".to_string(),
            option_env!("GFR_TARGET").unwrap_or_default().to_string(),
        ),
        (
            "profile".to_string(),
            option_env!("GFR_PROFILE").unwrap_or_default().to_string(),
        ),
    ];

    // `name=version` records separated by `;` (see `emit_build_info` in
    // `build.rs`).
    for (name, version) in option_env!("GFR_DEPS")
        .unwrap_or_default()
        .split(';')
        .filter_map(|record| record.split_once('='))
    {
        if !version.is_empty() {
            records.push((format!("dep:{name}"), version.to_string()));
        }
    }

    let body = records
        .iter()
        .map(|(k, v)| format!("{k}\t{v}"))
        .collect::<Vec<_>>()
        .join("\n");

    CString::new(body)
        .unwrap_or_else(|_| CString::new("").unwrap())
        .into_raw()
}

/// Request or clear cancellation of the crypto operation on `channel`.
///
/// Pass `true` to abort the in-flight streaming operation on that channel as
/// soon as it reads its next chunk; pass `false` to reset the channel's flag
/// before starting a new operation. Each channel has its own flag, so
/// cancelling one channel never affects another. The aborted operation
/// surfaces as `GfrStatus::ErrorCanceled`.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_set_operation_cancelled(channel: i32, cancelled: bool) {
    crate::cancel::set_cancelled(channel, cancelled);
}

/// Configure the passphrase cache timeouts, in seconds.
///
/// `ttl_secs` is the sliding idle window, renewed on every cache hit;
/// `max_ttl_secs` is the absolute cap measured from first entry, which the
/// sliding window can never extend past. `max_ttl_secs` is clamped up to at
/// least `ttl_secs`.
///
/// A `ttl_secs` of 0 leaves the built-in defaults untouched, to avoid
/// accidentally disabling the cache via an unset setting; pass `max_ttl_secs`
/// 0 to mean "no cap beyond the sliding window".
#[unsafe(no_mangle)]
pub extern "C" fn gfr_set_password_cache_ttl(ttl_secs: u64, max_ttl_secs: u64) {
    set_cache_ttl(&crate::cache::PASSWORD_CACHE, ttl_secs, max_ttl_secs);
}

/// [`gfr_set_password_cache_ttl`] on `cache`.
fn set_cache_ttl(cache: &crate::cache::PasswordCache, ttl_secs: u64, max_ttl_secs: u64) {
    if ttl_secs == 0 {
        return;
    }
    let max_secs = if max_ttl_secs == 0 {
        ttl_secs
    } else {
        max_ttl_secs
    };
    cache.set_ttl(
        std::time::Duration::from_secs(ttl_secs),
        std::time::Duration::from_secs(max_secs),
    );
}

/// Configure the Argon2id S2K parameters used when encrypting with a passphrase.
///
/// `t` is the number of passes, `p` the degree of parallelism and `m_enc` the
/// exponent of the memory size in KiB, so the derivation costs `2^m_enc` KiB.
/// RFC 9106 §4 names two choices: `(1, 4, 21)` for 2 GiB and `(3, 4, 16)` for
/// 64 MiB.
///
/// The parameters are recorded in the message, so every decryption of it pays
/// the same memory cost, on the recipient's machine as well as ours.
///
/// A triple rPGP would reject is ignored, leaving the current parameters in
/// place — an unset or malformed setting must not break encryption outright.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_set_argon2_s2k_params(t: u8, p: u8, m_enc: u8) {
    crate::crypto::set_argon2_s2k_params(t, p, m_enc);
}

/// Drop every cached passphrase, for every channel and key.
///
/// Used when the keyring underneath the cache is replaced wholesale — otherwise
/// an entry cached for a fingerprint keeps serving a passphrase that no longer
/// unlocks the key now carrying that fingerprint.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_clear_password_cache() {
    crate::cache::PASSWORD_CACHE.clear();
}

/// Drop every passphrase cached for one key database resource, named as it
/// was given to [`gfr_set_channel_cache_scope`]: the database was deleted.
/// The string is borrowed, not taken; a null one does nothing.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_clear_password_cache_scope(scope: *const c_char) {
    if scope.is_null() {
        return;
    }
    // SAFETY: the caller passes a valid NUL-terminated string.
    if let Ok(scope) = unsafe { std::ffi::CStr::from_ptr(scope) }.to_str() {
        crate::cache::PASSWORD_CACHE.remove_scope(scope);
    }
}

/// Record which key database resource `channel` opens, for the passphrase cache.
///
/// `scope` is a NUL-terminated UTF-8 string naming the resource; a null or
/// empty one forgets the channel's scope, so its passphrases are cached under
/// the channel number alone. The string is borrowed, not taken.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_set_channel_cache_scope(channel: i32, scope: *const c_char) {
    let scope = if scope.is_null() {
        None
    } else {
        // SAFETY: the caller passes a valid NUL-terminated string or null.
        unsafe { std::ffi::CStr::from_ptr(scope) }
            .to_str()
            .ok()
            .map(str::to_string)
    };
    crate::cache::set_channel_scope(channel, scope);
}

/// Initialise the `env_logger` backend writing to stdout.
///
/// Defaults to INFO, but honours the `RUST_LOG` environment variable so the
/// C++ side can align the Rust log level with the app's `--log-level` flag
/// (see `ParseLogLevel`, which exports `RUST_LOG`). An explicit `RUST_LOG`
/// set by the user always wins.
///
/// Also installs the hook that keeps a panic's message as the last error
/// (see [`crate::err::install_panic_message_hook`]).
///
/// Safe to call multiple times; subsequent calls are no-ops if the logger
/// was already initialized.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_init_logger() {
    // Here because this is the call every program makes before any other:
    // from now on an `ErrorPanic` comes with its cause.
    crate::err::install_panic_message_hook();
    let logger = env_logger::builder()
        .target(log_target())
        .filter_level(LevelFilter::Info)
        .parse_default_env()
        .build();
    let level = logger.filter();
    if log::set_boxed_logger(Box::new(WithoutCardTraffic(logger))).is_ok() {
        log::set_max_level(level);
    }
}

/// A logger that never writes what goes to a smart card and comes back.
///
/// The openpgp-card crate logs that from the debug level down: PINs and
/// session keys. A filter would not do, as `RUST_LOG` can name one module of
/// the crate and so overrule it.
struct WithoutCardTraffic<L>(L);

impl<L: log::Log> log::Log for WithoutCardTraffic<L> {
    fn enabled(&self, metadata: &log::Metadata<'_>) -> bool {
        let is_traffic =
            metadata.level() > log::Level::Warn && metadata.target().starts_with("openpgp_card");
        !is_traffic && self.0.enabled(metadata)
    }

    fn log(&self, record: &log::Record<'_>) {
        if self.enabled(record.metadata()) {
            self.0.log(record);
        }
    }

    fn flush(&self) {
        self.0.flush();
    }
}

#[cfg(not(target_os = "android"))]
fn log_target() -> env_logger::Target {
    env_logger::Target::Stdout
}

/// An Android application's stdout goes nowhere: logcat is where its log is
/// read, next to the application's own.
#[cfg(target_os = "android")]
fn log_target() -> env_logger::Target {
    env_logger::Target::Pipe(Box::new(logcat::LogcatWriter::default()))
}

#[cfg(target_os = "android")]
mod logcat {
    use std::ffi::{CString, c_char, c_int};
    use std::io::Write;

    const ANDROID_LOG_INFO: c_int = 4;

    unsafe extern "C" {
        fn __android_log_write(prio: c_int, tag: *const c_char, text: *const c_char) -> c_int;
    }

    /// Hands each complete line to logcat; env_logger ends every record
    /// with a newline.
    #[derive(Default)]
    pub struct LogcatWriter {
        pending: Vec<u8>,
    }

    impl LogcatWriter {
        fn emit(line: &[u8]) {
            if line.is_empty() {
                return;
            }
            let text = CString::new(line.iter().copied().filter(|b| *b != 0).collect::<Vec<_>>())
                .unwrap_or_default();
            // SAFETY: both pointers are NUL-terminated strings that outlive
            // the call.
            unsafe {
                __android_log_write(ANDROID_LOG_INFO, c"rpgp".as_ptr(), text.as_ptr());
            }
        }
    }

    impl Write for LogcatWriter {
        fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
            self.pending.extend_from_slice(buf);
            while let Some(end) = self.pending.iter().position(|b| *b == b'\n') {
                let line: Vec<u8> = self.pending.drain(..=end).collect();
                Self::emit(&line[..line.len() - 1]);
            }
            Ok(buf.len())
        }

        fn flush(&mut self) -> std::io::Result<()> {
            let rest = std::mem::take(&mut self.pending);
            Self::emit(&rest);
            Ok(())
        }
    }
}

#[cfg(test)]
mod ffi_mod_tests {
    //! The runtime entry points: version reporting, build info, cancellation
    //! and password-cache configuration.

    use super::*;
    use crate::types::GfrStatus;
    use std::ffi::CStr;
    use std::time::Duration;

    #[test]
    fn every_c_layout_type_in_types_rs_reports_its_layout() {
        // A type added to types.rs with a C layout and left out of the table
        // would never be checked against the header.
        let source = include_str!("../types.rs");
        let mut declared = Vec::new();
        let mut after_repr = false;
        for line in source.lines().map(str::trim) {
            if line.starts_with("#[repr(") {
                after_repr = true;
            } else if after_repr {
                for kind in ["pub struct ", "pub enum "] {
                    if let Some(rest) = line.strip_prefix(kind) {
                        let name: String = rest
                            .chars()
                            .take_while(|c| c.is_alphanumeric() || *c == '_')
                            .collect();
                        declared.push(name);
                        after_repr = false;
                    }
                }
            }
        }
        assert!(!declared.is_empty());
        for name in &declared {
            assert!(
                ABI_LAYOUTS.iter().any(|(n, _, _)| n == name),
                "{name} is not in the ABI layout table"
            );
        }
        assert_eq!(declared.len(), ABI_LAYOUTS.len());
    }

    #[test]
    fn a_type_layout_is_told_by_its_header_name() {
        let (mut size, mut align) = (0usize, 0usize);
        assert!(gfr_abi_type_layout(c"GfrBuffer".as_ptr(), &mut size, &mut align));
        assert_eq!(size, std::mem::size_of::<crate::types::GfrBuffer>());
        assert_eq!(align, std::mem::align_of::<crate::types::GfrBuffer>());

        let (mut untouched_size, mut untouched_align) = (7usize, 7usize);
        assert!(!gfr_abi_type_layout(
            c"NoSuchType".as_ptr(),
            &mut untouched_size,
            &mut untouched_align
        ));
        assert_eq!((untouched_size, untouched_align), (7, 7));
        assert!(!gfr_abi_type_layout(std::ptr::null(), &mut size, &mut align));
        assert!(!gfr_abi_type_layout(
            c"GfrBuffer".as_ptr(),
            std::ptr::null_mut(),
            &mut align
        ));
    }

    fn take_string(ptr: *mut c_char) -> String {
        assert!(!ptr.is_null(), "the entry point must return a string");
        let s = unsafe { CStr::from_ptr(ptr) }
            .to_string_lossy()
            .into_owned();
        crate::ffi::mem::gfr_crypto_free_string(ptr);
        s
    }

    #[test]
    fn hello_does_not_panic() {
        // It only logs, but it is the first Rust symbol the app calls at
        // startup, so a panic here would be a hard failure to launch.
        gfr_rust_hello();
    }

    #[test]
    fn the_engine_version_is_the_engine_version_constant() {
        assert_eq!(take_string(gfr_rust_engine_version()), ENGINE_VERSION);
    }

    #[test]
    fn the_engine_version_is_dotted_numbers() {
        // The Host compares versions numerically, part by part, so a suffix
        // would silently compare as zero.
        let parts: Vec<&str> = ENGINE_VERSION.split('.').collect();
        assert_eq!(parts.len(), 3, "{ENGINE_VERSION:?}");
        for part in parts {
            assert!(part.parse::<u32>().is_ok(), "{ENGINE_VERSION:?}");
        }
    }

    #[test]
    fn the_engine_version_is_a_fresh_allocation_each_call() {
        // Each caller frees what it got, so returning a shared pointer would
        // be a double free waiting to happen.
        let a = gfr_rust_engine_version();
        let b = gfr_rust_engine_version();
        assert_ne!(a, b);
        crate::ffi::mem::gfr_crypto_free_string(a);
        crate::ffi::mem::gfr_crypto_free_string(b);
    }

    #[test]
    fn the_build_info_is_tab_delimited_records() {
        let info = take_string(gfr_rust_engine_build_info());
        assert!(!info.is_empty());
        for line in info.lines().filter(|l| !l.is_empty()) {
            assert!(line.contains('\t'), "not a key\\tvalue record: {line:?}");
        }
    }

    #[test]
    fn the_build_info_reports_the_engine_version() {
        let info = take_string(gfr_rust_engine_build_info());
        assert!(
            info.lines()
                .any(|l| l == format!("engine\t{ENGINE_VERSION}"))
        );
    }

    #[test]
    fn the_build_info_reports_the_pgp_dependency() {
        // The rPGP version is the single most useful thing in a bug report
        // about this engine.
        let info = take_string(gfr_rust_engine_build_info());
        assert!(
            info.lines().any(|l| l.starts_with("dep:pgp\t")),
            "build info should record the pgp crate version:\n{info}"
        );
    }

    #[test]
    fn the_build_info_reports_the_key_package_crypto() {
        let info = take_string(gfr_rust_engine_build_info());
        for name in ["argon2", "chacha20poly1305", "blake2", "sha2", "ciborium"] {
            assert!(
                info.lines()
                    .any(|l| l.starts_with(&format!("dep:{name}\t"))),
                "build info should record {name}:\n{info}"
            );
        }
    }

    #[test]
    fn setting_the_cancel_flag_is_visible_to_the_engine() {
        const CH: i32 = 0x0F_01;
        gfr_set_operation_cancelled(CH, true);
        assert!(crate::cancel::is_cancelled(CH));
        gfr_set_operation_cancelled(CH, false);
        assert!(!crate::cancel::is_cancelled(CH));
    }

    #[test]
    fn the_cancel_flag_is_per_channel() {
        const A: i32 = 0x0F_02;
        const B: i32 = 0x0F_03;
        gfr_set_operation_cancelled(A, true);
        assert!(!crate::cancel::is_cancelled(B));
        gfr_set_operation_cancelled(A, false);
    }

    #[test]
    fn setting_the_cancel_flag_twice_is_idempotent() {
        const CH: i32 = 0x0F_04;
        gfr_set_operation_cancelled(CH, true);
        gfr_set_operation_cancelled(CH, true);
        assert!(crate::cancel::is_cancelled(CH));
        gfr_set_operation_cancelled(CH, false);
    }

    #[test]
    fn initialising_the_logger_more_than_once_is_safe() {
        // The C++ side may call this from more than one place; a second
        // attempt must not panic on "logger already set".
        gfr_init_logger();
        gfr_init_logger();
    }

    // The TTL tests run on a cache of their own: the global one is shared
    // with every other test running in parallel, and these used to change it
    // and assert nothing.

    fn local_cache() -> crate::cache::PasswordCache {
        crate::cache::PasswordCache::new(Duration::from_secs(600), Duration::from_secs(7200))
    }

    #[test]
    fn the_password_cache_ttl_can_be_reconfigured() {
        let c = local_cache();
        set_cache_ttl(&c, 120, 1200);
        assert_eq!(
            c.windows(),
            (Duration::from_secs(120), Duration::from_secs(1200))
        );
    }

    #[test]
    fn a_cache_ttl_longer_than_its_cap_is_clamped_not_rejected() {
        let c = local_cache();
        set_cache_ttl(&c, 900, 30);
        assert_eq!(
            c.windows(),
            (Duration::from_secs(900), Duration::from_secs(900))
        );
    }

    #[test]
    fn a_zero_cache_ttl_leaves_the_windows_alone_and_a_zero_cap_means_none() {
        let c = local_cache();
        set_cache_ttl(&c, 0, 30);
        assert_eq!(
            c.windows(),
            (Duration::from_secs(600), Duration::from_secs(7200))
        );
        set_cache_ttl(&c, 300, 0);
        assert_eq!(
            c.windows(),
            (Duration::from_secs(300), Duration::from_secs(300))
        );
    }

    #[test]
    fn a_huge_cache_ttl_keeps_the_cache_working() {
        // The setting is cast to 64 bits on the C++ side; `Instant + ttl`
        // overflowed and panicked under the cache lock.
        let c = local_cache();
        set_cache_ttl(&c, u64::MAX, u64::MAX);
        let key = crate::cache::PasswordCacheKey {
            scope: "huge-ttl".into(),
            fpr: "AABB".into(),
            info: "DECRYPTION".into(),
        };
        c.put(key.clone(), b"kept".to_vec());
        assert_eq!(
            c.get(&key).as_deref().map(Vec::as_slice),
            Some(&b"kept"[..])
        );
    }

    #[test]
    fn the_argon2_s2k_parameters_can_be_reconfigured() {
        // The parameters are process-wide; the lock keeps this off the other
        // tests that set them.
        let _guard = crate::crypto::ARGON2_TEST_LOCK.lock().expect("lock");

        // Both RFC 9106 choices go through; restore the default (the first
        // recommendation) afterwards so this does not disturb other tests.
        gfr_set_argon2_s2k_params(3, 4, 16);
        assert_eq!(crate::crypto::argon2_s2k_params(), (3, 4, 16));
        gfr_set_argon2_s2k_params(1, 4, 21);
        assert_eq!(crate::crypto::argon2_s2k_params(), (1, 4, 21));
    }

    #[test]
    fn invalid_argon2_s2k_parameters_are_ignored_not_fatal() {
        let _guard = crate::crypto::ARGON2_TEST_LOCK.lock().expect("lock");

        // Above rPGP's 2 GiB cap: refused, and no panic across the boundary.
        let before = crate::crypto::argon2_s2k_params();
        gfr_set_argon2_s2k_params(1, 4, 31);
        assert_eq!(crate::crypto::argon2_s2k_params(), before);
    }

    #[test]
    fn what_goes_to_a_smart_card_is_never_logged() {
        use log::Log;

        // As loud as `RUST_LOG` can make it.
        let loud = env_logger::Builder::new()
            .parse_filters("trace,openpgp_card::ocard::apdu=trace")
            .build();
        let logger = WithoutCardTraffic(loud);
        let enabled = |target: &str, level: log::Level| {
            logger.enabled(&log::Metadata::builder().target(target).level(level).build())
        };
        for level in [log::Level::Info, log::Level::Debug, log::Level::Trace] {
            assert!(!enabled("openpgp_card::ocard::apdu", level));
            assert!(!enabled("openpgp_card", level));
        }
        assert!(enabled("openpgp_card::ocard::apdu", log::Level::Warn));
        assert!(enabled("gf_rust::card", log::Level::Trace));
    }

    #[test]
    fn clearing_the_password_cache_does_not_panic() {
        let _alone = crate::testutil::CACHE_CLEARING.write();
        gfr_clear_password_cache();
    }

    #[test]
    fn the_last_error_slot_is_reachable_through_the_ffi() {
        crate::err::set_last_error("an ffi-visible failure");
        let msg = take_string(crate::err::gfr_get_last_error_msg());
        assert_eq!(msg, "an ffi-visible failure");
    }

    #[test]
    fn the_last_error_slot_is_null_when_empty() {
        crate::err::clear_last_error();
        assert!(crate::err::gfr_get_last_error_msg().is_null());
    }

    #[test]
    fn every_runtime_entry_point_is_callable_without_arguments_it_can_reject() {
        // A smoke sweep: none of the no-argument entry points may panic, in
        // any order, however many times they are called.
        let _alone = crate::testutil::CACHE_CLEARING.write();
        for _ in 0..3 {
            gfr_rust_hello();
            gfr_init_logger();
            gfr_clear_password_cache();
            let _ = take_string(gfr_rust_engine_version());
            let _ = take_string(gfr_rust_engine_build_info());
        }
        assert_eq!(GfrStatus::Success as i32, 0);
    }

    #[test]
    fn every_engine_entry_point_clears_the_previous_error_first() {
        // INV-MAP: the C++ side reads the last-error slot after a failure. An
        // entry point that does not clear it first can surface a stale
        // message from an earlier, unrelated operation on the same thread.
        let sources = [
            ("ffi/card.rs", include_str!("card.rs")),
            ("ffi/key.rs", include_str!("key.rs")),
            ("ffi/keygen.rs", include_str!("keygen.rs")),
            ("ffi/user_id.rs", include_str!("user_id.rs")),
            ("ffi/inspect.rs", include_str!("inspect.rs")),
            ("ffi/crypto/encrypt.rs", include_str!("crypto/encrypt.rs")),
            ("ffi/crypto/decrypt.rs", include_str!("crypto/decrypt.rs")),
            ("ffi/crypto/sign.rs", include_str!("crypto/sign.rs")),
        ];
        let mut checked = 0;
        for (file, src) in sources {
            let parts: Vec<&str> = src.split("extern \"C\" fn ").collect();
            for part in &parts[1..] {
                let name: String = part.chars().take_while(|c| *c != '(').collect();
                let reports = ["gfr_crypto_", "gfr_export_", "gfr_card_"]
                    .iter()
                    .any(|prefix| name.starts_with(prefix));
                if !reports || name == "gfr_card_set_host" {
                    continue;
                }
                checked += 1;
                // The body ends where the next item begins.
                let body = part.split("\n}\n").next().unwrap_or(part);
                assert!(
                    body.contains("clear_last_error()"),
                    "{file}: {name} does not clear the last error"
                );
            }
        }
        assert!(checked > 30, "only {checked} entry points found");
    }
}
