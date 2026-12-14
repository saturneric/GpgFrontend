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

//! In-memory TTL cache for decryption passphrases, keyed by (scope, fingerprint, info).
//!
//! The scope is the key database resource a channel opens, as the host
//! registered it with [`set_channel_scope`], so a passphrase cached for one
//! database is never served to another that later takes the same channel.
//!
//! Entries are zeroized on eviction or drop. Each entry has two deadlines,
//! modelled on gpg-agent's `default-cache-ttl` / `max-cache-ttl`:
//!
//! * a **sliding** idle window (`ttl`) that is renewed on every cache hit, so a
//!   passphrase that keeps being used does not expire mid-session, and
//! * an **absolute** cap (`max_ttl`) measured from first entry, which the
//!   sliding window can never extend past.
//!
//! The global `PASSWORD_CACHE` singleton defaults to a 10-minute sliding window
//! and a 2-hour hard cap; both are reconfigurable at runtime via
//! [`PasswordCache::set_ttl`]. The cache is bypassed when no fingerprint is known.
//!
//! An entry is dropped when its deadline passes, not when the cache is next
//! used: while a cache holds entries, a sweeper thread of its own wakes at
//! the earliest deadline, or when entries or windows change, and ends once
//! the cache is empty.

use std::io;
use std::sync::LazyLock;
use std::{
    collections::HashMap,
    sync::{
        Arc, Condvar, Mutex, Weak,
        atomic::{AtomicBool, AtomicU64, Ordering},
    },
    time::{Duration, Instant},
};
use zeroize::{Zeroize, Zeroizing};

#[cfg(unix)]
fn lock_memory(buf: &[u8]) -> io::Result<()> {
    if buf.is_empty() {
        return Ok(());
    }

    let ret = unsafe { libc::mlock(buf.as_ptr() as *const libc::c_void, buf.len()) };

    if ret == 0 {
        Ok(())
    } else {
        Err(io::Error::last_os_error())
    }
}

/// Bytes handed to `unlock_memory`, so a test can see the unlock happen.
#[cfg(test)]
static UNLOCKED_BYTES: AtomicU64 = AtomicU64::new(0);

#[cfg(unix)]
fn unlock_memory(buf: &[u8]) -> io::Result<()> {
    if buf.is_empty() {
        return Ok(());
    }
    #[cfg(test)]
    UNLOCKED_BYTES.fetch_add(buf.len() as u64, Ordering::SeqCst);

    let ret = unsafe { libc::munlock(buf.as_ptr() as *const libc::c_void, buf.len()) };

    if ret == 0 {
        Ok(())
    } else {
        Err(io::Error::last_os_error())
    }
}

#[cfg(windows)]
fn lock_memory(buf: &[u8]) -> io::Result<()> {
    use windows_sys::Win32::System::Memory::VirtualLock;

    if buf.is_empty() {
        return Ok(());
    }

    let ok = unsafe { VirtualLock(buf.as_ptr() as *const core::ffi::c_void, buf.len()) };

    if ok != 0 {
        Ok(())
    } else {
        Err(io::Error::last_os_error())
    }
}

#[cfg(windows)]
fn unlock_memory(buf: &[u8]) -> io::Result<()> {
    use windows_sys::Win32::System::Memory::VirtualUnlock;

    if buf.is_empty() {
        return Ok(());
    }

    let ok = unsafe { VirtualUnlock(buf.as_ptr() as *const core::ffi::c_void, buf.len()) };

    if ok != 0 {
        Ok(())
    } else {
        Err(io::Error::last_os_error())
    }
}

#[cfg(not(any(unix, windows)))]
fn lock_memory(_buf: &[u8]) -> io::Result<()> {
    Ok(())
}

#[cfg(not(any(unix, windows)))]
fn unlock_memory(_buf: &[u8]) -> io::Result<()> {
    Ok(())
}

/// The granularity of memory locks.
#[cfg(unix)]
fn page_size() -> usize {
    // SAFETY: sysconf only reads a system value.
    let size = unsafe { libc::sysconf(libc::_SC_PAGESIZE) };
    usize::try_from(size)
        .ok()
        .filter(|&s| s > 0)
        .unwrap_or(4096)
}

/// The granularity of memory locks: 4 KiB on every Windows this runs on.
#[cfg(not(unix))]
fn page_size() -> usize {
    4096
}

/// A passphrase buffer that zeroes its memory when dropped.
///
/// Kept on pages of its own: memory locks do not stack, so unlocking one
/// secret's page, when it is dropped or replaced, would unlock every other
/// secret that shared the page.
pub struct CachedSecret {
    data: std::ptr::NonNull<u8>,
    len: usize,
    layout: std::alloc::Layout,
    /// Whether the pages were locked, so dropping unlocks them.
    locked: bool,
}

// SAFETY: the pages are owned by this value alone and only read through
// `&self`, as a Vec<u8> would be.
unsafe impl Send for CachedSecret {}
// SAFETY: as above; nothing mutates them through a shared reference.
unsafe impl Sync for CachedSecret {}

/// Never prints the passphrase: a derived `Debug` did, into any log or
/// panic message that formatted the cache.
impl std::fmt::Debug for CachedSecret {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.debug_struct("CachedSecret")
            .field("len", &self.len)
            .field("locked", &self.locked)
            .finish()
    }
}

impl CachedSecret {
    pub fn new(mut data: Vec<u8>) -> Self {
        let page = page_size();
        let size = data.len().div_ceil(page).max(1) * page;
        let layout = std::alloc::Layout::from_size_align(size, page)
            .expect("a whole number of pages is a valid layout");
        // SAFETY: the layout's size is not zero.
        let pages = unsafe { std::alloc::alloc_zeroed(layout) };
        let Some(pages) = std::ptr::NonNull::new(pages) else {
            std::alloc::handle_alloc_error(layout)
        };
        // SAFETY: `pages` holds `size` >= `data.len()` bytes, and the two do
        // not overlap.
        unsafe { std::ptr::copy_nonoverlapping(data.as_ptr(), pages.as_ptr(), data.len()) };
        let len = data.len();
        data.zeroize();
        let mut secret = Self {
            data: pages,
            len,
            layout,
            locked: false,
        };
        secret.locked = len > 0 && lock_memory(secret.pages()).is_ok();
        secret
    }

    pub fn as_slice(&self) -> &[u8] {
        // SAFETY: the first `len` bytes of the pages hold the secret.
        unsafe { std::slice::from_raw_parts(self.data.as_ptr(), self.len) }
    }

    /// Every byte of the pages, the unused tail included.
    fn pages(&self) -> &[u8] {
        // SAFETY: the allocation is `layout.size()` bytes.
        unsafe { std::slice::from_raw_parts(self.data.as_ptr(), self.layout.size()) }
    }
}

impl Drop for CachedSecret {
    fn drop(&mut self) {
        // SAFETY: the allocation is `layout.size()` bytes, owned by `self`.
        unsafe { std::slice::from_raw_parts_mut(self.data.as_ptr(), self.layout.size()) }.zeroize();

        // Unlock the memory if it was successfully locked. This is a best-effort attempt;
        if self.locked {
            let _ = unlock_memory(self.pages());
        }
        // SAFETY: allocated in `new` with this layout.
        unsafe { std::alloc::dealloc(self.data.as_ptr(), self.layout) };
    }
}

#[derive(Debug)]
struct PasswordCacheEntry {
    secret: CachedSecret,
    /// When the entry was put, which the absolute cap counts from.
    inserted_at: Instant,
    /// Sliding deadline, renewed on each cache hit; never extended past `hard_expires_at`.
    expires_at: Instant,
    /// Absolute deadline from first insertion; the sliding window cannot exceed it.
    hard_expires_at: Instant,
}

/// The longest a sweeper sleeps without being woken, so a cache dropped while
/// it waits is let go of within this.
const SWEEP_INTERVAL: Duration = Duration::from_secs(30);

type Entries = HashMap<PasswordCacheKey, PasswordCacheEntry>;

/// The longest a passphrase is kept, whatever the setting asks: a hundred
/// years is "never forget" for any run. A longer one (the setting is any
/// 64-bit number) made `Instant + ttl` overflow, which panics, under the
/// cache's lock, and every passphrase operation after it failed.
const MAX_CACHE_TTL: Duration = Duration::from_secs(100 * 365 * 24 * 60 * 60);

/// `now` plus `ttl`, capped at [`MAX_CACHE_TTL`]. Should even that not fit
/// the platform's clock, the entry is due at once: forgetting a passphrase
/// is safe, panicking is not.
fn deadline(now: Instant, ttl: Duration) -> Instant {
    now.checked_add(ttl.min(MAX_CACHE_TTL)).unwrap_or(now)
}

/// Drop (and so wipe) every entry whose sliding window or absolute cap has
/// passed at `now`.
fn evict_expired(entries: &mut Entries, now: Instant) {
    entries.retain(|_, entry| entry.expires_at > now && entry.hard_expires_at > now);
}

/// The earliest deadline of any entry, or `None` for an empty cache.
fn next_deadline(entries: &Entries) -> Option<Instant> {
    entries
        .values()
        .map(|entry| entry.expires_at.min(entry.hard_expires_at))
        .min()
}

/// Drop each expired entry of `inner` as it falls due, until the cache is
/// empty or gone. It waits on `wake` with the cache's lock released, so a put
/// or a change of the windows wakes it at once. `sweeping` is cleared under
/// that lock, so a put that finds it set has its entry seen by this sweep.
fn sweep_until_empty(inner: Weak<Mutex<Entries>>, wake: Arc<Condvar>, sweeping: Arc<AtomicBool>) {
    loop {
        let Some(inner) = inner.upgrade() else {
            sweeping.store(false, Ordering::Release);
            return;
        };
        let mut guard = inner.lock().unwrap_or_else(|e| e.into_inner());
        let now = Instant::now();
        evict_expired(&mut guard, now);
        let Some(due) = next_deadline(&guard) else {
            sweeping.store(false, Ordering::Release);
            return;
        };
        let wait = due.saturating_duration_since(now).min(SWEEP_INTERVAL);
        drop(wake.wait_timeout(guard, wait));
    }
}

/// Controls how the passphrase cache is consulted for a given operation.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PasswordCachePolicy {
    /// Check the cache first; on miss, fetch from the callback and store the result.
    Default,
    /// Skip the cache entirely — neither read from nor write to it.
    ///
    /// Used for symmetric operations where no fingerprint is available to key
    /// the cache on, and for the "set new password" flow.
    Bypass,
}

/// Cache lookup key: a combination of resource scope, key fingerprint, and operation context.
///
/// FPR comparisons are case-insensitive (normalised to uppercase on insert/lookup).
#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub struct PasswordCacheKey {
    /// What the passphrase belongs to: see [`channel_scope`].
    pub scope: String,
    pub fpr: String,
    pub info: String,
}

/// Thread-safe TTL cache for decryption passphrases. Entries are zeroed on eviction or drop.
///
/// The `ttl` (sliding) and `max_ttl` (absolute) deadlines are stored as atomics
/// in seconds so they can be reconfigured at runtime via [`set_ttl`](Self::set_ttl)
/// without rebuilding the cache or losing existing entries.
#[derive(Clone)]
pub struct PasswordCache {
    inner: Arc<Mutex<Entries>>,
    ttl_secs: Arc<AtomicU64>,
    max_ttl_secs: Arc<AtomicU64>,
    /// Whether a sweeper runs for this cache ([`sweep_until_empty`]).
    sweeping: Arc<AtomicBool>,
    /// Wakes the sweeper when entries or windows change.
    wake: Arc<Condvar>,
}

impl PasswordCache {
    pub fn new(ttl: Duration, max_ttl: Duration) -> Self {
        Self {
            inner: Arc::new(Mutex::new(HashMap::new())),
            ttl_secs: Arc::new(AtomicU64::new(ttl.as_secs())),
            // The hard cap can never be shorter than the sliding window.
            max_ttl_secs: Arc::new(AtomicU64::new(max_ttl.as_secs().max(ttl.as_secs()))),
            sweeping: Arc::new(AtomicBool::new(false)),
            wake: Arc::new(Condvar::new()),
        }
    }

    /// Wake the sweeper, or start one unless one runs. Called after an entry
    /// went in, so a sweeper that is just ending has already seen the cache
    /// empty.
    fn ensure_sweeper(&self) {
        if self.sweeping.swap(true, Ordering::AcqRel) {
            self.wake.notify_all();
            return;
        }
        let inner = Arc::downgrade(&self.inner);
        let wake = Arc::clone(&self.wake);
        let sweeping = Arc::clone(&self.sweeping);
        let spawned = std::thread::Builder::new()
            .name("gfr-password-sweep".into())
            .spawn(move || sweep_until_empty(inner, wake, sweeping));
        if spawned.is_err() {
            // Expiry then falls back to the next get or put, as before.
            self.sweeping.store(false, Ordering::Release);
        }
    }

    /// The sliding window and the absolute cap, as configured.
    #[cfg(test)]
    pub(crate) fn windows(&self) -> (Duration, Duration) {
        (self.ttl(), self.max_ttl())
    }

    /// Current sliding idle window.
    fn ttl(&self) -> Duration {
        Duration::from_secs(self.ttl_secs.load(Ordering::Relaxed))
    }

    /// Current absolute cap from first insertion.
    fn max_ttl(&self) -> Duration {
        Duration::from_secs(self.max_ttl_secs.load(Ordering::Relaxed))
    }

    /// Reconfigure the cache timeouts. `max_ttl` is clamped up to at least `ttl`
    /// so the absolute cap can never be shorter than the sliding window.
    ///
    /// Shorter windows apply to the entries already cached too: none is kept
    /// longer than the new windows allow, counted from its last use and from
    /// when it was put. Longer ones lengthen none of them until it is used.
    pub fn set_ttl(&self, ttl: Duration, max_ttl: Duration) {
        let ttl_secs = ttl.as_secs();
        let max_secs = max_ttl.as_secs().max(ttl_secs);
        self.ttl_secs.store(ttl_secs, Ordering::Relaxed);
        self.max_ttl_secs.store(max_secs, Ordering::Relaxed);

        let now = Instant::now();
        let ttl = Duration::from_secs(ttl_secs);
        let max_ttl = Duration::from_secs(max_secs);
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        for entry in guard.values_mut() {
            entry.hard_expires_at = entry
                .hard_expires_at
                .min(deadline(entry.inserted_at, max_ttl));
            entry.expires_at = entry
                .expires_at
                .min(deadline(now, ttl))
                .min(entry.hard_expires_at);
        }
        evict_expired(&mut guard, now);
        drop(guard);
        // An earlier deadline than the one the sweeper sleeps towards.
        self.wake.notify_all();
    }

    pub fn get(&self, key: &PasswordCacheKey) -> Option<Zeroizing<Vec<u8>>> {
        let mut key = key.clone();
        key.fpr = key.fpr.to_uppercase(); // Ensure FPR is case-insensitive
        let now = Instant::now();
        let ttl = self.ttl();
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        // Every expired entry goes, not only this one: an entry was dropped
        // only when its own key was looked up again, so a passphrase never
        // asked for again stayed in memory for the rest of the run.
        evict_expired(&mut guard, now);

        let entry = guard.get_mut(&key)?;

        // Slide the idle window forward on use, but never past the hard cap.
        entry.expires_at = deadline(now, ttl).min(entry.hard_expires_at);
        Some(Zeroizing::new(entry.secret.as_slice().to_vec()))
    }

    pub fn put(&self, key: PasswordCacheKey, value: Vec<u8>) {
        let mut key = key;
        key.fpr = key.fpr.to_uppercase(); // Ensure FPR is case-insitive
        let now = Instant::now();
        let max_ttl = self.max_ttl();
        // The initial sliding deadline must also respect the hard cap.
        let ttl = self.ttl().min(max_ttl);
        {
            let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
            evict_expired(&mut guard, now);
            guard.insert(
                key,
                PasswordCacheEntry {
                    secret: CachedSecret::new(value),
                    inserted_at: now,
                    expires_at: deadline(now, ttl),
                    hard_expires_at: deadline(now, max_ttl),
                },
            );
        }
        self.ensure_sweeper();
    }

    /// Production evicts by key ([`Self::remove_by_fpr`]) or by scope.
    #[cfg(test)]
    pub fn remove(&self, key: &PasswordCacheKey) {
        let mut key = key.clone();
        key.fpr = key.fpr.to_uppercase(); // Ensure FPR is case-insensitive
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.remove(&key);
    }

    pub fn remove_by_fpr(&self, fpr: &str) {
        let fpr = fpr.to_uppercase(); // Ensure FPR is case-insensitive
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.retain(|k, _| k.fpr != fpr);
    }

    /// Drop every entry cached for one key database resource, as
    /// [`set_channel_scope`] named it: the database is gone.
    pub fn remove_scope(&self, scope: &str) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.retain(|k, _| k.scope != scope);
    }

    /// Drop every cached entry, for every channel and fingerprint.
    pub fn clear(&self) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.clear();
    }
}

/// The key database resource each channel opens, as the host registered it.
static CHANNEL_SCOPES: LazyLock<Mutex<HashMap<i32, String>>> =
    LazyLock::new(|| Mutex::new(HashMap::new()));

/// Record which key database resource `channel` opens, or forget it with `None`.
///
/// A channel is only a number for one run of a context; the resource is what
/// a cached passphrase actually belongs to.
pub fn set_channel_scope(channel: i32, scope: Option<String>) {
    let mut guard = CHANNEL_SCOPES.lock().unwrap_or_else(|e| e.into_inner());
    match scope {
        Some(scope) if !scope.is_empty() => {
            guard.insert(channel, scope);
        }
        _ => {
            guard.remove(&channel);
        }
    }
}

/// The cache scope for `channel`: its registered resource, or the channel
/// number itself when none was registered (a context built without one).
pub fn channel_scope(channel: i32) -> String {
    let guard = CHANNEL_SCOPES.lock().unwrap_or_else(|e| e.into_inner());
    guard
        .get(&channel)
        .cloned()
        .unwrap_or_else(|| format!("channel:{channel}"))
}

/// Global passphrase cache: 10-minute sliding window, 2-hour absolute cap,
/// mirroring gpg-agent's `default-cache-ttl` / `max-cache-ttl` defaults.
pub static PASSWORD_CACHE: LazyLock<PasswordCache> =
    LazyLock::new(|| PasswordCache::new(Duration::from_secs(600), Duration::from_secs(7200)));

#[cfg(test)]
mod tests {
    //! The gpg-agent-style passphrase cache: sliding idle window, absolute
    //! cap, case-insensitive fingerprints, and zeroing on eviction.
    //!
    //! Timing is expressed with zero-length windows rather than sleeps, so the
    //! suite stays fast and deterministic.

    use super::*;

    fn key_for(channel: i32, fpr: &str, info: &str) -> PasswordCacheKey {
        PasswordCacheKey {
            scope: format!("channel:{channel}"),
            fpr: fpr.to_string(),
            info: info.to_string(),
        }
    }

    fn cache(ttl_secs: u64, max_secs: u64) -> PasswordCache {
        PasswordCache::new(Duration::from_secs(ttl_secs), Duration::from_secs(max_secs))
    }

    // -- keying ------------------------------------------------------------

    #[cfg(unix)]
    #[test]
    fn a_dropped_secret_unlocks_what_it_locked() {
        // An odd size, so the bytes counted below are this secret's own.
        const LEN: usize = 4099;
        let secret = CachedSecret::new(vec![0x5a; LEN]);
        if !secret.locked {
            // mlock refused (RLIMIT_MEMLOCK): there is nothing to unlock.
            return;
        }
        let before = UNLOCKED_BYTES.load(Ordering::SeqCst);
        drop(secret);
        let after = UNLOCKED_BYTES.load(Ordering::SeqCst);
        assert!(after - before >= LEN as u64, "unlocked {}", after - before);
    }

    #[test]
    fn a_miss_returns_none_rather_than_panicking() {
        let c = cache(60, 600);
        assert!(c.get(&key_for(0, "NOSUCHKEY", "Decryption")).is_none());
    }

    #[test]
    fn the_channel_is_part_of_the_key() {
        // Two OpenPGP contexts may hold the same key with different
        // passphrase policies; they must not share a cache entry.
        let c = cache(60, 600);
        c.put(key_for(1, "AABB", "Decryption"), b"one".to_vec());
        assert_eq!(
            c.get(&key_for(1, "AABB", "Decryption"))
                .as_deref()
                .map(Vec::as_slice),
            Some(&b"one"[..])
        );
        assert!(c.get(&key_for(2, "AABB", "Decryption")).is_none());
    }

    #[test]
    fn an_unregistered_channel_is_its_own_scope() {
        assert_eq!(channel_scope(-7001), "channel:-7001");
    }

    #[test]
    fn a_channel_takes_the_scope_of_the_resource_it_opens() {
        set_channel_scope(-7002, Some("rpgp:/dbs/work".to_string()));
        assert_eq!(channel_scope(-7002), "rpgp:/dbs/work");

        set_channel_scope(-7002, None);
        assert_eq!(channel_scope(-7002), "channel:-7002");
    }

    #[test]
    fn a_passphrase_follows_the_resource_not_the_channel() {
        // The same database reopened on another channel still finds its
        // passphrase; another database given the first channel does not.
        let c = cache(60, 600);
        set_channel_scope(-7003, Some("rpgp:/dbs/a".to_string()));
        let a = PasswordCacheKey {
            scope: channel_scope(-7003),
            fpr: "AABB".to_string(),
            info: "Decryption".to_string(),
        };
        c.put(a, b"for-a".to_vec());

        set_channel_scope(-7004, Some("rpgp:/dbs/a".to_string()));
        set_channel_scope(-7003, Some("rpgp:/dbs/b".to_string()));
        let lookup = |channel: i32| PasswordCacheKey {
            scope: channel_scope(channel),
            fpr: "AABB".to_string(),
            info: "Decryption".to_string(),
        };
        assert_eq!(
            c.get(&lookup(-7004)).as_deref().map(Vec::as_slice),
            Some(&b"for-a"[..])
        );
        assert!(c.get(&lookup(-7003)).is_none());

        set_channel_scope(-7003, None);
        set_channel_scope(-7004, None);
    }

    #[test]
    fn the_info_string_is_part_of_the_key() {
        let c = cache(60, 600);
        c.put(key_for(0, "AABB", "Decryption"), b"dec".to_vec());
        assert!(c.get(&key_for(0, "AABB", "Signing")).is_none());
    }

    #[test]
    fn the_fingerprint_is_matched_case_insensitively_on_insert() {
        // Fingerprints reach the cache from several code paths, some
        // uppercase, some not; normalising on both sides keeps them one entry.
        let c = cache(60, 600);
        c.put(key_for(0, "abcdef", "Decryption"), b"v".to_vec());
        assert_eq!(
            c.get(&key_for(0, "ABCDEF", "Decryption"))
                .as_deref()
                .map(Vec::as_slice),
            Some(&b"v"[..])
        );
    }

    #[test]
    fn the_fingerprint_is_matched_case_insensitively_on_lookup() {
        let c = cache(60, 600);
        c.put(key_for(0, "ABCDEF", "Decryption"), b"v".to_vec());
        assert_eq!(
            c.get(&key_for(0, "abcdef", "Decryption"))
                .as_deref()
                .map(Vec::as_slice),
            Some(&b"v"[..])
        );
    }

    #[test]
    fn the_info_string_is_matched_exactly() {
        // Only the fingerprint is normalised; the info string is supplied by
        // the engine itself and is already canonical.
        let c = cache(60, 600);
        c.put(key_for(0, "AABB", "DECRYPTION"), b"v".to_vec());
        assert!(c.get(&key_for(0, "AABB", "decryption")).is_none());
    }

    #[test]
    fn an_empty_fingerprint_is_a_usable_key() {
        // `fetch_password_with_cache` bypasses the cache for empty
        // fingerprints, but the cache itself must not choke on one.
        let c = cache(60, 600);
        c.put(key_for(0, "", "Symmetric"), b"v".to_vec());
        assert_eq!(
            c.get(&key_for(0, "", "Symmetric"))
                .as_deref()
                .map(Vec::as_slice),
            Some(&b"v"[..])
        );
    }

    // -- values ------------------------------------------------------------

    #[test]
    fn a_stored_value_is_returned_byte_for_byte() {
        let c = cache(60, 600);
        let secret = vec![0x00, 0xFF, 0x41, 0x00, 0x7F];
        c.put(key_for(0, "AABB", "Decryption"), secret.clone());
        assert_eq!(
            c.get(&key_for(0, "AABB", "Decryption")).map(|z| z.to_vec()),
            Some(secret)
        );
    }

    #[test]
    fn an_empty_value_round_trips() {
        let c = cache(60, 600);
        c.put(key_for(0, "AABB", "Decryption"), Vec::new());
        assert_eq!(
            c.get(&key_for(0, "AABB", "Decryption")).map(|z| z.to_vec()),
            Some(Vec::new())
        );
    }

    #[test]
    fn a_second_put_replaces_the_first() {
        let c = cache(60, 600);
        c.put(key_for(0, "AABB", "Decryption"), b"old".to_vec());
        c.put(key_for(0, "AABB", "Decryption"), b"new".to_vec());
        assert_eq!(
            c.get(&key_for(0, "AABB", "Decryption"))
                .as_deref()
                .map(Vec::as_slice),
            Some(&b"new"[..])
        );
    }

    #[test]
    fn a_large_value_round_trips() {
        let c = cache(60, 600);
        let big = vec![0x5Au8; 64 * 1024];
        c.put(key_for(0, "AABB", "Decryption"), big.clone());
        assert_eq!(
            c.get(&key_for(0, "AABB", "Decryption")).map(|z| z.to_vec()),
            Some(big)
        );
    }

    #[test]
    fn a_get_returns_a_copy_not_a_view() {
        // The caller owns what it gets back; mutating it must not corrupt the
        // cached secret.
        let c = cache(60, 600);
        c.put(key_for(0, "AABB", "Decryption"), b"original".to_vec());
        let mut first = c.get(&key_for(0, "AABB", "Decryption")).expect("hit");
        first[0] = b'X';
        assert_eq!(
            c.get(&key_for(0, "AABB", "Decryption"))
                .as_deref()
                .map(Vec::as_slice),
            Some(&b"original"[..])
        );
    }

    // -- expiry ------------------------------------------------------------

    #[test]
    fn a_zero_sliding_window_expires_immediately() {
        let c = cache(0, 600);
        c.put(key_for(0, "AABB", "Decryption"), b"v".to_vec());
        assert!(c.get(&key_for(0, "AABB", "Decryption")).is_none());
    }

    #[test]
    fn a_zero_absolute_cap_is_clamped_up_and_does_not_expire_entries() {
        // The cap can never be shorter than the sliding window, so asking for
        // a zero cap alongside a 600s window yields a 600s cap -- the entry
        // stays. (Asking for both to be zero *does* expire immediately; see
        // `a_zero_sliding_window_expires_immediately`.)
        let c = cache(600, 0);
        assert_eq!(c.max_ttl(), Duration::from_secs(600));
        c.put(key_for(0, "AABB", "Decryption"), b"v".to_vec());
        assert!(c.get(&key_for(0, "AABB", "Decryption")).is_some());
    }

    #[test]
    fn an_expired_entry_is_evicted_not_merely_hidden() {
        // Leaving the entry in place would keep the secret in memory past its
        // TTL, which is the whole thing the cap exists to prevent.
        let c = cache(0, 600);
        c.put(key_for(0, "AABB", "Decryption"), b"v".to_vec());
        assert!(c.get(&key_for(0, "AABB", "Decryption")).is_none());
        let guard = c.inner.lock().expect("lock");
        assert!(guard.is_empty(), "the expired entry must be removed");
    }

    #[test]
    fn an_expired_entry_goes_when_any_entry_is_used() {
        // It was dropped only when its own key was looked up again, so a
        // passphrase never asked for again stayed in memory past its TTL.
        let c = cache(600, 3600);
        let stale = key_for(0, "AABB", "Decryption");
        c.put(stale.clone(), b"old".to_vec());
        {
            let mut guard = c.inner.lock().expect("lock");
            let past = Instant::now() - Duration::from_secs(1);
            guard.get_mut(&stale).expect("entry").expires_at = past;
        }
        c.put(key_for(0, "CCDD", "Decryption"), b"new".to_vec());
        {
            let guard = c.inner.lock().expect("lock");
            assert!(!guard.contains_key(&stale), "evicted by an unrelated put");
        }

        let other = key_for(0, "EEFF", "Decryption");
        c.put(other.clone(), b"x".to_vec());
        {
            let mut guard = c.inner.lock().expect("lock");
            let past = Instant::now() - Duration::from_secs(1);
            guard.get_mut(&other).expect("entry").hard_expires_at = past;
        }
        assert!(c.get(&key_for(0, "CCDD", "Decryption")).is_some());
        let guard = c.inner.lock().expect("lock");
        assert!(!guard.contains_key(&other), "evicted by an unrelated get");
    }

    #[test]
    fn a_ttl_beyond_any_clock_does_not_panic() {
        let c = cache(u64::MAX, u64::MAX);
        c.put(key_for(0, "AABB", "Decryption"), b"v".to_vec());
        assert!(c.get(&key_for(0, "AABB", "Decryption")).is_some());
    }

    #[test]
    fn a_cached_secret_does_not_print_itself() {
        let secret = CachedSecret::new(b"hunter2".to_vec());
        assert!(!format!("{secret:?}").contains("104"), "no bytes");
        assert!(!format!("{secret:?}").contains("hunter2"));
    }

    #[test]
    fn a_hit_slides_the_idle_window_forward() {
        let c = cache(600, 3600);
        let k = key_for(0, "AABB", "Decryption");
        c.put(k.clone(), b"v".to_vec());

        let first_deadline = {
            let guard = c.inner.lock().expect("lock");
            guard.get(&k).expect("entry").expires_at
        };
        assert!(c.get(&k).is_some());
        let second_deadline = {
            let guard = c.inner.lock().expect("lock");
            guard.get(&k).expect("entry").expires_at
        };
        assert!(
            second_deadline >= first_deadline,
            "using an entry should renew its idle window"
        );
    }

    #[test]
    fn the_sliding_window_never_passes_the_absolute_cap() {
        // The cap is what bounds how long a passphrase can live in memory no
        // matter how often it is used.
        let c = cache(600, 600);
        let k = key_for(0, "AABB", "Decryption");
        c.put(k.clone(), b"v".to_vec());
        assert!(c.get(&k).is_some());
        let guard = c.inner.lock().expect("lock");
        let entry = guard.get(&k).expect("entry");
        assert!(entry.expires_at <= entry.hard_expires_at);
    }

    #[test]
    fn new_clamps_the_cap_up_to_the_sliding_window() {
        // A cap shorter than the idle window is nonsense; it is raised rather
        // than silently making every entry expire at once.
        let c = cache(600, 60);
        assert_eq!(c.ttl(), Duration::from_secs(600));
        assert_eq!(c.max_ttl(), Duration::from_secs(600));
    }

    #[test]
    fn set_ttl_reconfigures_both_windows() {
        let c = cache(60, 600);
        c.set_ttl(Duration::from_secs(120), Duration::from_secs(1200));
        assert_eq!(c.ttl(), Duration::from_secs(120));
        assert_eq!(c.max_ttl(), Duration::from_secs(1200));
    }

    #[test]
    fn set_ttl_clamps_the_cap_up_to_the_window() {
        let c = cache(60, 600);
        c.set_ttl(Duration::from_secs(900), Duration::from_secs(30));
        assert_eq!(c.ttl(), Duration::from_secs(900));
        assert_eq!(c.max_ttl(), Duration::from_secs(900));
    }

    #[test]
    fn lowered_windows_apply_to_existing_entries() {
        // A passphrase cached under long windows does not outlive the shorter
        // ones the user picked afterwards.
        let c = cache(600, 3600);
        let k = key_for(0, "AABB", "Decryption");
        c.put(k.clone(), b"v".to_vec());
        c.set_ttl(Duration::from_secs(0), Duration::from_secs(0));
        assert!(c.get(&k).is_none(), "an entry past the new windows is gone");
        let guard = c.inner.lock().expect("lock");
        assert!(guard.is_empty(), "and wiped, not merely hidden");
    }

    #[test]
    fn a_lowered_cap_counts_from_when_the_entry_was_put() {
        let c = cache(600, 3600);
        let k = key_for(0, "AABB", "Decryption");
        c.put(k.clone(), b"v".to_vec());
        let inserted_at = {
            let guard = c.inner.lock().expect("lock");
            guard.get(&k).expect("entry").inserted_at
        };
        c.set_ttl(Duration::from_secs(60), Duration::from_secs(120));
        let guard = c.inner.lock().expect("lock");
        let entry = guard.get(&k).expect("still within the new windows");
        assert!(entry.hard_expires_at <= inserted_at + Duration::from_secs(120));
        assert!(entry.expires_at <= entry.hard_expires_at);
    }

    #[test]
    fn raised_windows_do_not_lengthen_existing_entries() {
        let c = cache(60, 120);
        let k = key_for(0, "AABB", "Decryption");
        c.put(k.clone(), b"v".to_vec());
        let before = {
            let guard = c.inner.lock().expect("lock");
            let entry = guard.get(&k).expect("entry");
            (entry.expires_at, entry.hard_expires_at)
        };
        c.set_ttl(Duration::from_secs(600), Duration::from_secs(3600));
        let guard = c.inner.lock().expect("lock");
        let entry = guard.get(&k).expect("entry");
        assert_eq!((entry.expires_at, entry.hard_expires_at), before);
    }

    // -- the sweeper ---------------------------------------------------------

    /// Poll `cond` for up to five seconds.
    fn eventually(cond: impl Fn() -> bool) -> bool {
        let until = Instant::now() + Duration::from_secs(5);
        while Instant::now() < until {
            if cond() {
                return true;
            }
            std::thread::sleep(Duration::from_millis(10));
        }
        cond()
    }

    #[test]
    fn an_expired_entry_goes_without_the_cache_being_used_again() {
        // Lazy expiry kept a passphrase nobody asked for again until the
        // next get or put, which may be hours after its deadline.
        let c = cache(600, 3600);
        let k = key_for(0, "AABB", "Decryption");
        c.put(k.clone(), b"v".to_vec());
        {
            let mut guard = c.inner.lock().expect("lock");
            guard.get_mut(&k).expect("entry").expires_at = Instant::now();
        }
        // As a put or a change of the windows does: the deadline moved.
        c.wake.notify_all();
        assert!(eventually(|| c.inner.lock().expect("lock").is_empty()));
    }

    #[test]
    fn the_sweeper_ends_with_the_last_entry_and_comes_back_with_the_next() {
        let c = cache(0, 0);
        c.put(key_for(0, "AABB", "Decryption"), b"v".to_vec());
        assert!(eventually(|| !c.sweeping.load(Ordering::Acquire)));
        assert!(c.inner.lock().expect("lock").is_empty());

        c.put(key_for(0, "CCDD", "Decryption"), b"v".to_vec());
        assert!(eventually(|| !c.sweeping.load(Ordering::Acquire)));
        assert!(c.inner.lock().expect("lock").is_empty(), "swept again");
    }

    #[test]
    fn a_sweeper_lets_go_of_a_dropped_cache() {
        let c = cache(1, 1);
        c.put(key_for(0, "AABB", "Decryption"), b"v".to_vec());
        assert!(c.sweeping.load(Ordering::Acquire), "an entry has a sweeper");
        let sweeping = Arc::clone(&c.sweeping);
        let inner = Arc::downgrade(&c.inner);
        drop(c);
        assert!(eventually(|| inner.upgrade().is_none()));
        assert!(eventually(|| !sweeping.load(Ordering::Acquire)));
    }

    // -- eviction ----------------------------------------------------------

    #[test]
    fn remove_drops_exactly_one_entry() {
        let c = cache(60, 600);
        c.put(key_for(0, "AABB", "Decryption"), b"a".to_vec());
        c.put(key_for(0, "CCDD", "Decryption"), b"b".to_vec());
        c.remove(&key_for(0, "AABB", "Decryption"));
        assert!(c.get(&key_for(0, "AABB", "Decryption")).is_none());
        assert!(c.get(&key_for(0, "CCDD", "Decryption")).is_some());
    }

    #[test]
    fn remove_is_case_insensitive_in_the_fingerprint() {
        let c = cache(60, 600);
        c.put(key_for(0, "AABB", "Decryption"), b"a".to_vec());
        c.remove(&key_for(0, "aabb", "Decryption"));
        assert!(c.get(&key_for(0, "AABB", "Decryption")).is_none());
    }

    #[test]
    fn removing_a_missing_entry_is_harmless() {
        let c = cache(60, 600);
        c.remove(&key_for(0, "NOTTHERE", "Decryption"));
    }

    #[test]
    fn remove_by_fpr_drops_every_channel_and_context_for_that_key() {
        // Used when a key is deleted or its passphrase changed: every cached
        // secret for it must go, whichever context cached it.
        let c = cache(60, 600);
        c.put(key_for(0, "AABB", "Decryption"), b"a".to_vec());
        c.put(key_for(1, "AABB", "Signing"), b"b".to_vec());
        c.put(key_for(0, "CCDD", "Decryption"), b"c".to_vec());

        c.remove_by_fpr("AABB");

        assert!(c.get(&key_for(0, "AABB", "Decryption")).is_none());
        assert!(c.get(&key_for(1, "AABB", "Signing")).is_none());
        assert!(c.get(&key_for(0, "CCDD", "Decryption")).is_some());
    }

    #[test]
    fn remove_scope_evicts_only_that_resource() {
        let c = cache(60, 600);
        let gone = PasswordCacheKey {
            scope: "rpgp:/dbs/gone".to_string(),
            ..key_for(0, "AABB", "Decryption")
        };
        c.put(key_for(0, "AABB", "Decryption"), b"a".to_vec());
        c.put(gone.clone(), b"b".to_vec());
        c.remove_scope("rpgp:/dbs/gone");
        assert!(c.get(&gone).is_none());
        assert!(c.get(&key_for(0, "AABB", "Decryption")).is_some());
    }

    #[test]
    fn remove_by_fpr_is_case_insensitive() {
        let c = cache(60, 600);
        c.put(key_for(0, "AABB", "Decryption"), b"a".to_vec());
        c.remove_by_fpr("aabb");
        assert!(c.get(&key_for(0, "AABB", "Decryption")).is_none());
    }

    #[test]
    fn clear_empties_everything() {
        let c = cache(60, 600);
        for i in 0..8 {
            c.put(key_for(i, &format!("KEY{i}"), "Decryption"), vec![i as u8]);
        }
        c.clear();
        for i in 0..8 {
            assert!(
                c.get(&key_for(i, &format!("KEY{i}"), "Decryption"))
                    .is_none()
            );
        }
    }

    #[test]
    fn clear_on_an_empty_cache_is_harmless() {
        cache(60, 600).clear();
    }

    // -- CachedSecret ------------------------------------------------------

    #[test]
    fn a_cached_secret_exposes_its_bytes() {
        let s = CachedSecret::new(b"passphrase".to_vec());
        assert_eq!(s.as_slice(), b"passphrase");
    }

    #[test]
    fn each_cached_secret_has_pages_of_its_own() {
        // Locks do not stack: a page two secrets shared was unlocked by the
        // first one dropped, the other still on it.
        let page = page_size();
        let secrets: Vec<CachedSecret> = (0..8).map(|i| CachedSecret::new(vec![i; 16])).collect();
        let mut starts: Vec<usize> = secrets
            .iter()
            .map(|s| s.as_slice().as_ptr() as usize)
            .collect();
        for (i, s) in secrets.iter().enumerate() {
            assert_eq!(starts[i] % page, 0);
            assert_eq!(s.as_slice(), vec![i as u8; 16]);
        }
        starts.sort_unstable();
        assert!(starts.windows(2).all(|w| w[1] - w[0] >= page));
    }

    #[test]
    fn an_empty_cached_secret_is_constructible() {
        // `lock_memory` on a zero-length buffer must not be treated as a
        // failure that panics.
        let s = CachedSecret::new(Vec::new());
        assert!(s.as_slice().is_empty());
    }

    #[test]
    fn dropping_a_cached_secret_does_not_panic_whether_or_not_mlock_succeeded() {
        // mlock is best-effort (it needs RLIMIT_MEMLOCK headroom); the Drop
        // impl only unlocks when the lock actually succeeded.
        for size in [0usize, 1, 4096, 1 << 16] {
            drop(CachedSecret::new(vec![0xAA; size]));
        }
    }

    // -- concurrency -------------------------------------------------------

    #[test]
    fn the_cache_is_shared_across_clones() {
        // `PasswordCache` is `Clone` over an `Arc`, so a clone must see the
        // same entries rather than starting empty.
        let c = cache(60, 600);
        let c2 = c.clone();
        c.put(key_for(0, "AABB", "Decryption"), b"v".to_vec());
        assert_eq!(
            c2.get(&key_for(0, "AABB", "Decryption"))
                .as_deref()
                .map(Vec::as_slice),
            Some(&b"v"[..])
        );
    }

    #[test]
    fn concurrent_access_does_not_deadlock_or_corrupt() {
        let c = cache(600, 3600);
        let handles: Vec<_> = (0..4)
            .map(|t| {
                let c = c.clone();
                std::thread::spawn(move || {
                    for i in 0..100 {
                        let k = key_for(t, &format!("K{i}"), "Decryption");
                        c.put(k.clone(), vec![t as u8, i as u8]);
                        assert_eq!(c.get(&k).map(|z| z.to_vec()), Some(vec![t as u8, i as u8]));
                        c.remove(&k);
                    }
                })
            })
            .collect();
        for h in handles {
            h.join().expect("no thread panicked or deadlocked");
        }
    }
}
