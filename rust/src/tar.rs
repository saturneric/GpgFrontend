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

//! Tar archive helpers for directory encryption and decryption workflows.

use std::{
    fs::File,
    io::{Seek, SeekFrom},
    path::Path,
};

use crate::{err::set_last_error, types::GfrStatus};

/// Pack a directory into an anonymous temporary tar archive in the OS
/// temporary directory. See [`build_tar_tempfile_in`].
#[cfg(test)]
pub fn build_tar_tempfile_from_directory(in_dir_path: &str) -> Result<(File, String), GfrStatus> {
    build_tar_tempfile_in(in_dir_path, None)
}

/// Pack a directory into an anonymous temporary tar archive in `spool_dir`,
/// or the OS temporary directory when it is `None`. The archive is as large
/// as the directory, so an encryption spools it beside its output: the OS
/// temporary directory may be RAM-backed (tmpfs) or small.
///
/// Returns `(tempfile, filename_hint)` where `tempfile` is already seeked back
/// to offset 0, ready for the caller to read. The temp file is deleted when
/// the `File` handle is dropped. The `{}` inner scope around the builder
/// ensures the tar trailer is flushed before the seek.
pub fn build_tar_tempfile_in(
    in_dir_path: &str,
    spool_dir: Option<&Path>,
) -> Result<(File, String), GfrStatus> {
    let dir_path = Path::new(in_dir_path);
    if !dir_path.is_dir() {
        log::error!("Input path is not a directory: {}", in_dir_path);
        return Err(GfrStatus::ErrorInvalidInput);
    }

    let dir_name = dir_path
        .file_name()
        .unwrap_or_default()
        .to_string_lossy()
        .to_string();
    let filename_hint = format!("{}.tar", dir_name);

    let mut temp_archive = match spool_dir {
        Some(dir) => tempfile::tempfile_in(dir),
        None => tempfile::tempfile(),
    }
    .map_err(|e| {
        log::error!("Failed to create temp file for tar: {}", e);
        set_last_error(&e.to_string());
        GfrStatus::ErrorIo
    })?;

    {
        let mut tar_builder = tar::Builder::new(&mut temp_archive);
        // Store a symlink as a link, as the GnuPG engine's archiver does.
        // Following it packed whatever it pointed at, outside the chosen
        // folder included (a link to ~/.gnupg took the keyring along), and a
        // link to a parent folder never ended.
        tar_builder.follow_symlinks(false);

        tar_builder.append_dir_all(".", dir_path).map_err(|e| {
            log::error!("Failed to build tar archive: {}", e);
            set_last_error(&e.to_string());
            GfrStatus::ErrorIo
        })?;

        tar_builder.into_inner().map_err(|e| {
            log::error!("Failed to finalize tar archive: {}", e);
            set_last_error(&e.to_string());
            GfrStatus::ErrorIo
        })?;
    }

    temp_archive.seek(SeekFrom::Start(0)).map_err(|e| {
        log::error!("Failed to rewind temp tar archive: {}", e);
        set_last_error(&e.to_string());
        GfrStatus::ErrorIo
    })?;

    Ok((temp_archive, filename_hint))
}

/// True if a symlink at `entry_path` (relative to the archive root) whose
/// target is `target` resolves, lexically, to somewhere inside the root.
///
/// The rule the GnuPG engine's extraction applies (ArchiveExtractPolicy
/// without escaping symlinks): no absolute target (nor a drive letter, nor a
/// backslash-separated one that would be absolute on Windows), and `..` only
/// at the start of the target, never deeper than the link's own folder. A
/// `..` after a name is refused even where it would come back inside: that
/// name may itself be a link.
fn symlink_stays_inside(entry_path: &Path, target: &Path) -> bool {
    use std::path::Component;
    let text = target.to_string_lossy().replace('\\', "/");
    let bytes = text.as_bytes();
    if text.is_empty() || text.starts_with('/') {
        return false;
    }
    if bytes.len() >= 2 && bytes[1] == b':' && bytes[0].is_ascii_alphabetic() {
        return false;
    }
    let parent = entry_path.parent().unwrap_or_else(|| Path::new(""));
    let mut depth: usize = 0;
    for component in parent.components() {
        match component {
            Component::Normal(_) => depth += 1,
            Component::CurDir => {}
            Component::ParentDir => depth = depth.saturating_sub(1),
            Component::RootDir | Component::Prefix(_) => return false,
        }
    }
    let mut descended = false;
    for part in text.split('/').filter(|p| !p.is_empty()) {
        match part {
            "." => {}
            ".." => {
                if descended || depth == 0 {
                    return false;
                }
                depth -= 1;
            }
            _ => descended = true,
        }
    }
    true
}

/// True if the symlink `link`, extracted under `root` (canonical), resolves
/// inside `root` on disk. Unlike [`symlink_stays_inside`] this follows the
/// links the target passes through: `a/l -> ..` and `a/x -> l/../../etc`
/// each stay inside on paper, and together reach outside.
///
/// Every step must stay inside, a symlink passed on the way is followed (and
/// must exist), and the last component is left as it is: a link to another
/// link is judged by that link's own check.
fn link_resolves_inside(root: &Path, link: &Path) -> bool {
    use std::path::Component;
    let Ok(target) = std::fs::read_link(link) else {
        return false;
    };
    if target.has_root() || target.is_absolute() {
        return false;
    }
    let Some(Ok(mut cur)) = link.parent().map(std::fs::canonicalize) else {
        return false;
    };
    if !cur.starts_with(root) {
        return false;
    }
    let components: Vec<Component> = target.components().collect();
    for (i, component) in components.iter().enumerate() {
        match component {
            Component::CurDir => {}
            Component::ParentDir => {
                if !cur.pop() || !cur.starts_with(root) {
                    return false;
                }
            }
            Component::Normal(name) => {
                cur.push(name);
                let is_link =
                    std::fs::symlink_metadata(&cur).is_ok_and(|meta| meta.file_type().is_symlink());
                if is_link && i + 1 < components.len() {
                    match std::fs::canonicalize(&cur) {
                        Ok(real) => cur = real,
                        Err(_) => return false,
                    }
                }
                if !cur.starts_with(root) {
                    return false;
                }
            }
            Component::RootDir | Component::Prefix(_) => return false,
        }
    }
    true
}

/// Unpack `archive` into `dest`, refusing anything that would land or point
/// outside it.
///
/// `tar` already keeps entry paths and hard-link targets inside `dest`, but
/// creates a symlink with whatever target the archive names, so a decrypted
/// archive could plant `x -> /home/user/.ssh` among the files. Such a link,
/// or an entry `tar` itself declines to place, fails the whole extraction;
/// the caller extracts into a stage it discards on error. Every link is
/// checked on its own as it comes, and all of them again once extracted,
/// following each other on disk: links chained through one another can
/// reach outside where none does alone.
pub(crate) fn unpack_contained<R: std::io::Read>(
    archive: &mut tar::Archive<R>,
    dest: &Path,
) -> std::io::Result<()> {
    use std::io::{Error, ErrorKind};
    std::fs::create_dir_all(dest)?;
    let mut links = Vec::new();
    for entry in archive.entries()? {
        let mut entry = entry?;
        let path = entry.path()?.into_owned();
        if entry.header().entry_type().is_symlink() {
            let target = entry.link_name()?.map(|t| t.into_owned());
            let inside = target
                .as_deref()
                .is_some_and(|t| symlink_stays_inside(&path, t));
            if !inside {
                return Err(Error::new(
                    ErrorKind::InvalidData,
                    format!(
                        "symbolic link {} points outside the archive",
                        path.display()
                    ),
                ));
            }
            links.push(path.clone());
        }
        if !entry.unpack_in(dest)? {
            return Err(Error::new(
                ErrorKind::InvalidData,
                format!(
                    "entry {} would be placed outside the archive",
                    path.display()
                ),
            ));
        }
    }
    if !links.is_empty() {
        let root = std::fs::canonicalize(dest)?;
        for path in links {
            if !link_resolves_inside(&root, &dest.join(&path)) {
                return Err(Error::new(
                    ErrorKind::InvalidData,
                    format!(
                        "symbolic link {} points outside the archive through another link",
                        path.display()
                    ),
                ));
            }
        }
    }
    Ok(())
}

#[cfg(test)]
mod tar_tests {
    //! Directory packing for the `*_directory` encrypt entry points.
    //!
    //! Everything happens inside a `tempfile::tempdir()` so the tests stay
    //! parallel-safe and leave nothing behind.

    use super::*;
    use std::io::Read;

    /// Read the whole archive back and return its entry paths.
    fn entries_of(mut archive: File) -> Vec<String> {
        let mut bytes = Vec::new();
        archive.read_to_end(&mut bytes).expect("read archive");
        let mut ar = tar::Archive::new(std::io::Cursor::new(bytes));
        ar.entries()
            .expect("entries")
            .map(|e| {
                e.expect("entry")
                    .path()
                    .expect("path")
                    .to_string_lossy()
                    .into_owned()
            })
            .collect()
    }

    fn write(dir: &Path, rel: &str, contents: &[u8]) {
        let full = dir.join(rel);
        if let Some(parent) = full.parent() {
            std::fs::create_dir_all(parent).expect("mkdir -p");
        }
        std::fs::write(full, contents).expect("write");
    }

    #[test]
    fn a_missing_path_is_invalid_input() {
        let res = build_tar_tempfile_from_directory("/nonexistent/definitely/not/here");
        assert_eq!(res.err(), Some(GfrStatus::ErrorInvalidInput));
    }

    #[test]
    fn a_regular_file_is_invalid_input() {
        // The entry point is for directories; handing it a file must be
        // rejected up front rather than producing an empty archive.
        let dir = tempfile::tempdir().expect("tempdir");
        write(dir.path(), "a.txt", b"x");
        let file = dir.path().join("a.txt");
        let res = build_tar_tempfile_from_directory(&file.to_string_lossy());
        assert_eq!(res.err(), Some(GfrStatus::ErrorInvalidInput));
    }

    #[test]
    fn an_empty_string_path_is_invalid_input() {
        assert_eq!(
            build_tar_tempfile_from_directory("").err(),
            Some(GfrStatus::ErrorInvalidInput)
        );
    }

    #[test]
    fn an_empty_directory_produces_a_readable_archive() {
        let dir = tempfile::tempdir().expect("tempdir");
        let (archive, _hint) =
            build_tar_tempfile_from_directory(&dir.path().to_string_lossy()).expect("pack");
        // Only the "." root entry, or nothing at all -- either way it parses.
        let entries = entries_of(archive);
        assert!(entries.len() <= 1, "{entries:?}");
    }

    #[test]
    fn an_archive_spools_in_the_directory_given() {
        let dir = tempfile::tempdir().expect("tempdir");
        write(dir.path(), "hello.txt", b"world");
        let spool = tempfile::tempdir().expect("spool dir");
        let (archive, _hint) =
            build_tar_tempfile_in(&dir.path().to_string_lossy(), Some(spool.path())).expect("pack");
        let entries = entries_of(archive);
        assert!(
            entries.iter().any(|e| e.ends_with("hello.txt")),
            "{entries:?}"
        );
        assert_eq!(
            std::fs::read_dir(spool.path()).expect("list").count(),
            0,
            "the spool leaves nothing behind"
        );
        let missing = spool.path().join("missing");
        assert_eq!(
            build_tar_tempfile_in(&dir.path().to_string_lossy(), Some(&missing)).err(),
            Some(GfrStatus::ErrorIo),
            "a spool directory that cannot be used is an error, not a silent fallback"
        );
    }

    #[test]
    fn a_single_file_round_trips() {
        let dir = tempfile::tempdir().expect("tempdir");
        write(dir.path(), "hello.txt", b"world");
        let (archive, _hint) =
            build_tar_tempfile_from_directory(&dir.path().to_string_lossy()).expect("pack");
        let entries = entries_of(archive);
        assert!(
            entries.iter().any(|e| e.ends_with("hello.txt")),
            "{entries:?}"
        );
    }

    #[test]
    fn nested_directories_are_included() {
        let dir = tempfile::tempdir().expect("tempdir");
        write(dir.path(), "a/b/c/deep.txt", b"deep");
        let (archive, _hint) =
            build_tar_tempfile_from_directory(&dir.path().to_string_lossy()).expect("pack");
        let entries = entries_of(archive);
        assert!(
            entries.iter().any(|e| e.contains("deep.txt")),
            "{entries:?}"
        );
    }

    #[test]
    fn every_file_is_included() {
        let dir = tempfile::tempdir().expect("tempdir");
        for i in 0..10 {
            write(dir.path(), &format!("f{i}.bin"), &[i as u8; 32]);
        }
        let (archive, _hint) =
            build_tar_tempfile_from_directory(&dir.path().to_string_lossy()).expect("pack");
        let entries = entries_of(archive);
        for i in 0..10 {
            assert!(
                entries.iter().any(|e| e.ends_with(&format!("f{i}.bin"))),
                "f{i}.bin missing from {entries:?}"
            );
        }
    }

    #[test]
    fn file_contents_survive_packing() {
        let dir = tempfile::tempdir().expect("tempdir");
        write(dir.path(), "payload.bin", b"exact bytes matter");

        let (mut archive, _hint) =
            build_tar_tempfile_from_directory(&dir.path().to_string_lossy()).expect("pack");
        let mut bytes = Vec::new();
        archive.read_to_end(&mut bytes).expect("read");

        let mut ar = tar::Archive::new(std::io::Cursor::new(bytes));
        let mut found = None;
        for entry in ar.entries().expect("entries") {
            let mut entry = entry.expect("entry");
            if entry.path().expect("path").ends_with("payload.bin") {
                let mut s = Vec::new();
                entry.read_to_end(&mut s).expect("read entry");
                found = Some(s);
            }
        }
        assert_eq!(found.as_deref(), Some(&b"exact bytes matter"[..]));
    }

    #[test]
    fn the_filename_hint_is_the_directory_name_with_a_tar_suffix() {
        // The hint lands in the OpenPGP literal data packet (RFC 9580 §5.9)
        // so the recipient sees a sensible name.
        let parent = tempfile::tempdir().expect("tempdir");
        let dir = parent.path().join("my-documents");
        std::fs::create_dir(&dir).expect("mkdir");
        let (_archive, hint) =
            build_tar_tempfile_from_directory(&dir.to_string_lossy()).expect("pack");
        assert_eq!(hint, "my-documents.tar");
    }

    #[test]
    fn the_filename_hint_handles_a_unicode_directory_name() {
        let parent = tempfile::tempdir().expect("tempdir");
        let dir = parent.path().join("réunion-鍵");
        std::fs::create_dir(&dir).expect("mkdir");
        let (_archive, hint) =
            build_tar_tempfile_from_directory(&dir.to_string_lossy()).expect("pack");
        assert_eq!(hint, "réunion-鍵.tar");
    }

    #[test]
    fn a_trailing_separator_does_not_break_the_hint() {
        let parent = tempfile::tempdir().expect("tempdir");
        let dir = parent.path().join("trailing");
        std::fs::create_dir(&dir).expect("mkdir");
        let with_slash = format!("{}/", dir.to_string_lossy());
        let (_archive, hint) = build_tar_tempfile_from_directory(&with_slash).expect("pack");
        assert_eq!(hint, "trailing.tar");
    }

    #[test]
    fn the_archive_is_rewound_ready_to_read() {
        // The caller streams straight from the handle, so a non-zero offset
        // would silently truncate the ciphertext.
        let dir = tempfile::tempdir().expect("tempdir");
        write(dir.path(), "x.txt", b"content");
        let (mut archive, _hint) =
            build_tar_tempfile_from_directory(&dir.path().to_string_lossy()).expect("pack");
        assert_eq!(archive.stream_position().expect("pos"), 0);
        let mut first = [0u8; 4];
        archive.read_exact(&mut first).expect("read from start");
    }

    #[test]
    fn a_large_directory_packs_without_error() {
        let dir = tempfile::tempdir().expect("tempdir");
        for i in 0..64 {
            write(
                dir.path(),
                &format!("dir{}/file{}.bin", i % 8, i),
                &[0xABu8; 1024],
            );
        }
        let (mut archive, _hint) =
            build_tar_tempfile_from_directory(&dir.path().to_string_lossy()).expect("pack");
        let mut bytes = Vec::new();
        archive.read_to_end(&mut bytes).expect("read");
        assert!(bytes.len() > 64 * 1024, "got {} bytes", bytes.len());
    }

    #[cfg(unix)]
    #[test]
    fn a_symlink_out_of_the_folder_is_stored_not_followed() {
        let outside = tempfile::tempdir().expect("tempdir");
        write(outside.path(), "secret.txt", b"not for the archive");
        let dir = tempfile::tempdir().expect("tempdir");
        write(dir.path(), "a.txt", b"a");
        std::os::unix::fs::symlink(outside.path(), dir.path().join("out")).expect("symlink");
        // A link to its own parent never ended when followed.
        std::os::unix::fs::symlink("..", dir.path().join("up")).expect("symlink");

        let (archive, _hint) =
            build_tar_tempfile_from_directory(&dir.path().to_string_lossy()).expect("pack");
        let entries = entries_of(archive);
        assert!(
            !entries.iter().any(|e| e.contains("secret.txt")),
            "{entries:?}"
        );
        assert!(entries.iter().any(|e| e.ends_with("out")), "{entries:?}");
    }

    fn archive_with_symlink(path: &str, target: &str) -> Vec<u8> {
        let mut builder = tar::Builder::new(Vec::new());
        let mut file = tar::Header::new_gnu();
        file.set_size(1);
        file.set_mode(0o644);
        file.set_cksum();
        builder
            .append_data(&mut file, "dir/a.txt", &b"a"[..])
            .expect("file");
        let mut link = tar::Header::new_gnu();
        link.set_entry_type(tar::EntryType::Symlink);
        link.set_size(0);
        link.set_mode(0o777);
        builder.append_link(&mut link, path, target).expect("link");
        builder.into_inner().expect("finish")
    }

    #[test]
    fn a_symlink_out_of_the_archive_fails_the_extraction() {
        for target in ["/etc/passwd", "../../outside", "../.."] {
            let dest = tempfile::tempdir().expect("tempdir");
            let bytes = archive_with_symlink("dir/link", target);
            let mut archive = tar::Archive::new(std::io::Cursor::new(bytes));
            assert!(
                unpack_contained(&mut archive, dest.path()).is_err(),
                "a link to {target} was extracted"
            );
            assert!(std::fs::symlink_metadata(dest.path().join("dir/link")).is_err());
        }
    }

    #[test]
    fn a_symlink_inside_the_archive_is_extracted() {
        let dest = tempfile::tempdir().expect("tempdir");
        let bytes = archive_with_symlink("dir/link", "a.txt");
        let mut archive = tar::Archive::new(std::io::Cursor::new(bytes));
        unpack_contained(&mut archive, dest.path()).expect("unpack");
        assert!(
            std::fs::symlink_metadata(dest.path().join("dir/link"))
                .expect("link")
                .file_type()
                .is_symlink()
        );
    }

    /// An archive of `dir/a.txt` and the symlinks `links` (path, target), in
    /// that order.
    fn archive_with_symlinks(links: &[(&str, &str)]) -> Vec<u8> {
        let mut builder = tar::Builder::new(Vec::new());
        let mut file = tar::Header::new_gnu();
        file.set_size(1);
        file.set_mode(0o644);
        file.set_cksum();
        builder
            .append_data(&mut file, "dir/a.txt", &b"a"[..])
            .expect("file");
        for (path, target) in links {
            let mut link = tar::Header::new_gnu();
            link.set_entry_type(tar::EntryType::Symlink);
            link.set_size(0);
            link.set_mode(0o777);
            builder.append_link(&mut link, path, target).expect("link");
        }
        builder.into_inner().expect("finish")
    }

    #[cfg(unix)]
    #[test]
    fn links_chained_out_of_the_archive_fail_the_extraction() {
        // Each stays inside on paper; together `dir/x` reaches `../etc`.
        for links in [
            [("dir/l", ".."), ("dir/x", "l/../../etc")],
            [("dir/x", "l/../../etc"), ("dir/l", "..")],
        ] {
            let dest = tempfile::tempdir().expect("tempdir");
            let stage = dest.path().join("stage");
            let bytes = archive_with_symlinks(&links);
            let mut archive = tar::Archive::new(std::io::Cursor::new(bytes));
            assert!(
                unpack_contained(&mut archive, &stage).is_err(),
                "{links:?} was extracted"
            );
        }
    }

    #[cfg(unix)]
    #[test]
    fn links_chained_inside_the_archive_are_extracted() {
        let dest = tempfile::tempdir().expect("tempdir");
        let bytes = archive_with_symlinks(&[("dir/l", "."), ("dir/x", "l/a.txt"), ("y", "dir/l")]);
        let mut archive = tar::Archive::new(std::io::Cursor::new(bytes));
        unpack_contained(&mut archive, dest.path()).expect("unpack");
        assert_eq!(
            std::fs::read(dest.path().join("dir/x")).expect("through the links"),
            b"a"
        );
    }

    #[test]
    fn symlink_containment_is_judged_from_the_link_s_own_folder() {
        assert!(symlink_stays_inside(Path::new("a/b/l"), Path::new("../c")));
        // `..` after a name: that name may be a link itself.
        assert!(!symlink_stays_inside(
            Path::new("a/l"),
            Path::new("./x/../y")
        ));
        assert!(symlink_stays_inside(Path::new("a/l"), Path::new("./x/y")));
        assert!(!symlink_stays_inside(Path::new("a/l"), Path::new("")));
        assert!(!symlink_stays_inside(Path::new("a/l"), Path::new("C:\\x")));
        assert!(!symlink_stays_inside(Path::new("a/l"), Path::new("\\x")));
        assert!(!symlink_stays_inside(
            Path::new("a/b/l"),
            Path::new("..\\..\\..")
        ));
        assert!(!symlink_stays_inside(
            Path::new("a/l"),
            Path::new("../../c")
        ));
        assert!(!symlink_stays_inside(Path::new("l"), Path::new("..")));
        assert!(!symlink_stays_inside(Path::new("l"), Path::new("/etc")));
    }
}
