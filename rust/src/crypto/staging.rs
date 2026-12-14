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

//! Transactional output for decrypted plaintext.
//!
//! File and archive decryption read SEIPD v1 payloads in rPGP's `Streaming`
//! mode (and SEIPD v2 payloads chunk by chunk), so plaintext is produced
//! *before* the message's integrity has been checked. It is therefore never
//! written under the caller's output name: it goes to a stage next to the
//! destination, and only [`StagedFile::commit`] / [`StagedDir::commit`] move
//! it into place, after decryption has fully succeeded.
//!
//! Dropping a stage without committing deletes it. That one rule covers every
//! failure path: integrity errors, I/O errors (disk full), cancellation and
//! panic unwinding all leave the destination exactly as it was.
//!
//! Residual risk of streaming (documented, accepted): rPGP parses the inner
//! packets of a SEIPD v1 payload before the MDC is checked, and the staged
//! bytes exist on disk (owner-only, in the destination directory) until the
//! check fails and the stage is removed. An attacker who can modify the
//! ciphertext *and* observe those parse errors, timing, or the stage's contents
//! may learn something about the plaintext (RFC 9580 §13.7). A crash between
//! staging and cleanup can leave an owner-only `.gf-*` stage behind; it is
//! never presented as a successful output.

use std::{
    fs, io,
    path::{Path, PathBuf},
};

use tempfile::{NamedTempFile, TempDir};

/// The directory a stage for `dest` lives in: `dest`'s parent, so the commit
/// is a same-filesystem rename.
pub(crate) fn stage_dir_for(dest: &Path) -> &Path {
    match dest.parent() {
        Some(dir) if !dir.as_os_str().is_empty() => dir,
        _ => Path::new("."),
    }
}

/// A file being written that becomes `dest` only on [`commit`](Self::commit).
///
/// The stage is created next to `dest`, owner-only (0600 on Unix) unless it is
/// [`shareable`](Self::new_shareable).
pub(crate) struct StagedFile {
    tmp: NamedTempFile,
    dest: PathBuf,
}

impl StagedFile {
    pub(crate) fn new(dest: &Path) -> io::Result<Self> {
        let tmp = tempfile::Builder::new()
            .prefix(".gf-decrypt-")
            .suffix(".part")
            .tempfile_in(stage_dir_for(dest))?;
        Ok(StagedFile {
            tmp,
            dest: dest.to_path_buf(),
        })
    }

    /// A stage for output meant to be passed on (ciphertext, signatures): a
    /// new `dest` gets the permissions a plain create would give it (0666
    /// less the umask on Unix), not the owner-only mode of [`new`](Self::new).
    pub(crate) fn new_shareable(dest: &Path) -> io::Result<Self> {
        let mut builder = tempfile::Builder::new();
        builder.prefix(".gf-output-").suffix(".part");
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt;
            builder.permissions(fs::Permissions::from_mode(0o666));
        }
        let tmp = builder.tempfile_in(stage_dir_for(dest))?;
        Ok(StagedFile {
            tmp,
            dest: dest.to_path_buf(),
        })
    }

    pub(crate) fn file_mut(&mut self) -> &mut fs::File {
        self.tmp.as_file_mut()
    }

    #[cfg(test)]
    pub(crate) fn path(&self) -> &Path {
        self.tmp.path()
    }

    /// Flush the stage to disk, then atomically replace `dest` with it.
    ///
    /// An existing `dest` keeps its permission bits; a new one keeps the
    /// stage's: owner-only for decrypted plaintext. A symlink at `dest` is
    /// replaced by the file, not written through. On error the stage is
    /// deleted and `dest` is untouched.
    pub(crate) fn commit(self) -> io::Result<()> {
        let file = self.tmp.as_file();
        file.sync_all()?;
        if let Ok(meta) = fs::metadata(&self.dest)
            && meta.is_file()
        {
            file.set_permissions(meta.permissions())?;
        }
        self.tmp.persist(&self.dest).map_err(|e| e.error)?;
        Ok(())
    }
}

/// A directory tree being extracted that becomes `dest` only on
/// [`commit`](Self::commit).
///
/// The stage is an owner-only (0700 on Unix) work directory next to `dest`,
/// holding scratch files ([`work`](Self::work)) and the tree to commit
/// ([`tree`](Self::tree)). The tree itself is created with default
/// permissions, which a newly created `dest` inherits; the owner-only parent
/// keeps it private while it is unauthenticated.
pub(crate) struct StagedDir {
    tmp: TempDir,
    dest: PathBuf,
}

impl StagedDir {
    const TREE: &'static str = "tree";

    pub(crate) fn new(dest: &Path) -> io::Result<Self> {
        let parent = stage_dir_for(dest);
        fs::create_dir_all(parent)?;
        let tmp = tempfile::Builder::new()
            .prefix(".gf-extract-")
            .tempdir_in(parent)?;
        fs::create_dir(tmp.path().join(Self::TREE))?;
        Ok(StagedDir {
            tmp,
            dest: dest.to_path_buf(),
        })
    }

    /// Scratch space on the destination's filesystem, removed with the stage.
    pub(crate) fn work(&self) -> &Path {
        self.tmp.path()
    }

    /// The directory to extract into.
    pub(crate) fn tree(&self) -> PathBuf {
        self.tmp.path().join(Self::TREE)
    }

    /// Move the staged tree to `dest`, then remove the stage.
    ///
    /// A missing `dest` is replaced by one atomic rename. An existing `dest`
    /// directory is merged into: staged entries replace same-named files and
    /// are merged into same-named directories, the way extracting the archive
    /// in place would. A staged directory over an existing non-directory, or a
    /// staged non-directory over an existing directory, is refused before
    /// anything moves. Everything was extracted before the first move, so a
    /// failure here can only come from the filesystem (a clash or a rename
    /// refused), never from unauthenticated or partially extracted data.
    pub(crate) fn commit(self) -> io::Result<()> {
        let tree = self.tree();
        match fs::symlink_metadata(&self.dest) {
            Err(e) if e.kind() == io::ErrorKind::NotFound => fs::rename(&tree, &self.dest),
            Err(e) => Err(e),
            Ok(meta) if meta.is_dir() => merge_into(&tree, &self.dest),
            Ok(_) => Err(io::Error::new(
                io::ErrorKind::AlreadyExists,
                format!(
                    "output path {} exists and is not a directory",
                    self.dest.display()
                ),
            )),
        }
    }
}

/// Move every entry of `src` into `dst`, merging directories recursively.
/// Symlinks in `dst` are never followed: a staged file replaces a same-named
/// file or symlink. A directory and a non-directory of the same name cannot be
/// merged, so such a clash is refused before anything is moved.
///
/// Not atomic: on a later filesystem error the entries moved so far stay in
/// `dst` (replacing what was there) and the rest stay in `src`.
fn merge_into(src: &Path, dst: &Path) -> io::Result<()> {
    check_merge(src, dst)?;
    move_into(src, dst)
}

/// Refuse a merge that would put a directory over a non-directory, or the other
/// way round, anywhere in the tree.
fn check_merge(src: &Path, dst: &Path) -> io::Result<()> {
    for entry in fs::read_dir(src)? {
        let entry = entry?;
        let target = dst.join(entry.file_name());
        let target_meta = match fs::symlink_metadata(&target) {
            Ok(meta) => meta,
            Err(e) if e.kind() == io::ErrorKind::NotFound => continue,
            Err(e) => return Err(e),
        };
        match (entry.file_type()?.is_dir(), target_meta.is_dir()) {
            (true, true) => check_merge(&entry.path(), &target)?,
            (false, false) => {}
            (staged_dir, _) => {
                return Err(io::Error::new(
                    io::ErrorKind::AlreadyExists,
                    format!(
                        "output path {} exists and is {}",
                        target.display(),
                        if staged_dir {
                            "not a directory"
                        } else {
                            "a directory"
                        }
                    ),
                ));
            }
        }
    }
    Ok(())
}

fn move_into(src: &Path, dst: &Path) -> io::Result<()> {
    for entry in fs::read_dir(src)? {
        let entry = entry?;
        let target = dst.join(entry.file_name());
        let target_is_dir = fs::symlink_metadata(&target).is_ok_and(|m| m.is_dir());
        if entry.file_type()?.is_dir() && target_is_dir {
            move_into(&entry.path(), &target)?;
        } else {
            fs::rename(entry.path(), &target)?;
        }
    }
    Ok(())
}

#[cfg(test)]
mod staging_tests {
    use super::*;

    fn entries(dir: &Path) -> Vec<String> {
        let mut names: Vec<String> = fs::read_dir(dir)
            .unwrap()
            .map(|e| e.unwrap().file_name().to_string_lossy().into_owned())
            .collect();
        names.sort();
        names
    }

    /// Ciphertext and signatures are meant to be passed on: a new one gets
    /// the permissions a plain create would give it, not the owner-only mode
    /// that keeps decrypted plaintext private.
    #[cfg(unix)]
    #[test]
    fn a_new_shareable_output_gets_the_usual_permissions() {
        use std::os::unix::fs::PermissionsExt;
        let dir = tempfile::tempdir().unwrap();

        let plain = dir.path().join("plain.txt");
        StagedFile::new(&plain).unwrap().commit().unwrap();
        assert_eq!(
            fs::metadata(&plain).unwrap().permissions().mode() & 0o777,
            0o600
        );

        let shared = dir.path().join("cipher.gpg");
        StagedFile::new_shareable(&shared)
            .unwrap()
            .commit()
            .unwrap();
        let reference = dir.path().join("reference");
        fs::File::create(&reference).unwrap();
        assert_eq!(
            fs::metadata(&shared).unwrap().permissions().mode() & 0o777,
            fs::metadata(&reference).unwrap().permissions().mode() & 0o777
        );
    }

    #[test]
    fn a_dropped_stage_leaves_nothing_behind() {
        let dir = tempfile::tempdir().unwrap();
        let dest = dir.path().join("out.bin");
        {
            let mut stage = StagedFile::new(&dest).unwrap();
            io::Write::write_all(stage.file_mut(), b"unauthenticated").unwrap();
            assert!(stage.path().exists());
        }
        assert!(entries(dir.path()).is_empty());
    }

    #[test]
    fn a_committed_stage_becomes_the_destination() {
        let dir = tempfile::tempdir().unwrap();
        let dest = dir.path().join("out.bin");
        let mut stage = StagedFile::new(&dest).unwrap();
        io::Write::write_all(stage.file_mut(), b"plaintext").unwrap();
        stage.commit().unwrap();
        assert_eq!(fs::read(&dest).unwrap(), b"plaintext");
        assert_eq!(entries(dir.path()), vec!["out.bin"]);
    }

    #[cfg(unix)]
    #[test]
    fn a_new_output_is_owner_only_and_an_overwritten_one_keeps_its_mode() {
        use std::os::unix::fs::PermissionsExt;
        let dir = tempfile::tempdir().unwrap();
        let dest = dir.path().join("out.bin");

        let stage = StagedFile::new(&dest).unwrap();
        assert_eq!(
            fs::metadata(stage.path()).unwrap().permissions().mode() & 0o777,
            0o600,
            "unauthenticated plaintext must never be world-readable"
        );
        stage.commit().unwrap();
        assert_eq!(
            fs::metadata(&dest).unwrap().permissions().mode() & 0o777,
            0o600
        );

        fs::set_permissions(&dest, fs::Permissions::from_mode(0o640)).unwrap();
        StagedFile::new(&dest).unwrap().commit().unwrap();
        assert_eq!(
            fs::metadata(&dest).unwrap().permissions().mode() & 0o777,
            0o640
        );
    }

    #[test]
    fn a_failed_commit_keeps_the_destination_and_removes_the_stage() {
        // A directory cannot be replaced by a file.
        let dir = tempfile::tempdir().unwrap();
        let dest = dir.path().join("taken");
        fs::create_dir(&dest).unwrap();
        fs::write(dest.join("keep.txt"), b"keep").unwrap();
        assert!(StagedFile::new(&dest).unwrap().commit().is_err());
        assert_eq!(entries(dir.path()), vec!["taken"]);
        assert_eq!(fs::read(dest.join("keep.txt")).unwrap(), b"keep");
    }

    #[test]
    fn a_staged_dir_is_renamed_into_a_missing_destination() {
        let dir = tempfile::tempdir().unwrap();
        let dest = dir.path().join("out");
        let stage = StagedDir::new(&dest).unwrap();
        fs::create_dir(stage.tree().join("sub")).unwrap();
        fs::write(stage.tree().join("sub/a.txt"), b"a").unwrap();
        stage.commit().unwrap();
        assert_eq!(fs::read(dest.join("sub/a.txt")).unwrap(), b"a");
        assert_eq!(entries(dir.path()), vec!["out"]);
    }

    #[test]
    fn a_staged_dir_merges_into_an_existing_destination() {
        let dir = tempfile::tempdir().unwrap();
        let dest = dir.path().join("out");
        fs::create_dir_all(dest.join("sub")).unwrap();
        fs::write(dest.join("sub/old.txt"), b"old").unwrap();
        fs::write(dest.join("same.txt"), b"before").unwrap();

        let stage = StagedDir::new(&dest).unwrap();
        fs::create_dir(stage.tree().join("sub")).unwrap();
        fs::write(stage.tree().join("sub/new.txt"), b"new").unwrap();
        fs::write(stage.tree().join("same.txt"), b"after").unwrap();
        stage.commit().unwrap();

        assert_eq!(fs::read(dest.join("sub/old.txt")).unwrap(), b"old");
        assert_eq!(fs::read(dest.join("sub/new.txt")).unwrap(), b"new");
        assert_eq!(fs::read(dest.join("same.txt")).unwrap(), b"after");
        assert_eq!(entries(dir.path()), vec!["out"], "the stage is removed");
    }

    /// Stage `staged` (a file or a directory holding a file) next to an
    /// existing `out` that already has `existing`, and commit it.
    fn merge_with_clash(
        make_existing: impl FnOnce(&Path),
        make_staged: impl FnOnce(&Path),
    ) -> (tempfile::TempDir, PathBuf, io::Result<()>) {
        let dir = tempfile::tempdir().unwrap();
        let dest = dir.path().join("out");
        fs::create_dir(&dest).unwrap();
        make_existing(&dest);
        let stage = StagedDir::new(&dest).unwrap();
        fs::write(stage.tree().join("a_first.txt"), b"first").unwrap();
        make_staged(&stage.tree());
        let result = stage.commit();
        (dir, dest, result)
    }

    #[test]
    fn a_staged_dir_over_an_existing_file_is_refused_before_anything_moves() {
        let (dir, dest, result) = merge_with_clash(
            |d| fs::write(d.join("clash"), b"file").unwrap(),
            |t| {
                fs::create_dir(t.join("clash")).unwrap();
                fs::write(t.join("clash/in.txt"), b"in").unwrap();
            },
        );
        let err = result.unwrap_err();
        assert_eq!(err.kind(), io::ErrorKind::AlreadyExists);
        assert_eq!(fs::read(dest.join("clash")).unwrap(), b"file");
        assert!(!dest.join("a_first.txt").exists(), "nothing was moved");
        assert_eq!(entries(dir.path()), vec!["out"], "the stage is removed");
    }

    #[test]
    fn a_staged_file_over_an_existing_dir_is_refused_before_anything_moves() {
        let (dir, dest, result) = merge_with_clash(
            |d| {
                fs::create_dir_all(d.join("sub/clash")).unwrap();
                fs::write(d.join("sub/clash/keep.txt"), b"keep").unwrap();
            },
            |t| {
                fs::create_dir(t.join("sub")).unwrap();
                fs::write(t.join("sub/clash"), b"file").unwrap();
            },
        );
        assert_eq!(result.unwrap_err().kind(), io::ErrorKind::AlreadyExists);
        assert_eq!(fs::read(dest.join("sub/clash/keep.txt")).unwrap(), b"keep");
        assert!(!dest.join("a_first.txt").exists(), "nothing was moved");
        assert_eq!(entries(dir.path()), vec!["out"], "the stage is removed");
    }

    #[cfg(unix)]
    #[test]
    fn a_staged_dir_over_an_existing_symlink_is_refused_and_the_link_kept() {
        let outside = tempfile::tempdir().unwrap();
        let target = outside.path().to_path_buf();
        let (_dir, dest, result) = merge_with_clash(
            |d| std::os::unix::fs::symlink(&target, d.join("clash")).unwrap(),
            |t| {
                fs::create_dir(t.join("clash")).unwrap();
                fs::write(t.join("clash/in.txt"), b"in").unwrap();
            },
        );
        assert_eq!(result.unwrap_err().kind(), io::ErrorKind::AlreadyExists);
        assert!(
            fs::symlink_metadata(dest.join("clash"))
                .unwrap()
                .is_symlink()
        );
        assert!(
            entries(outside.path()).is_empty(),
            "the link is not followed"
        );
        assert!(!dest.join("a_first.txt").exists(), "nothing was moved");
    }

    #[cfg(unix)]
    #[test]
    fn a_staged_file_replaces_an_existing_symlink_without_following_it() {
        let outside = tempfile::tempdir().unwrap();
        let victim = outside.path().join("victim");
        fs::write(&victim, b"victim").unwrap();
        let (_dir, dest, result) = merge_with_clash(
            |d| std::os::unix::fs::symlink(&victim, d.join("clash")).unwrap(),
            |t| fs::write(t.join("clash"), b"staged").unwrap(),
        );
        result.unwrap();
        assert!(
            !fs::symlink_metadata(dest.join("clash"))
                .unwrap()
                .is_symlink()
        );
        assert_eq!(fs::read(dest.join("clash")).unwrap(), b"staged");
        assert_eq!(fs::read(&victim).unwrap(), b"victim");
        assert_eq!(fs::read(dest.join("a_first.txt")).unwrap(), b"first");
    }

    #[test]
    fn a_dropped_staged_dir_leaves_nothing_behind() {
        let dir = tempfile::tempdir().unwrap();
        let dest = dir.path().join("out");
        {
            let stage = StagedDir::new(&dest).unwrap();
            fs::write(stage.tree().join("partial"), b"x").unwrap();
        }
        assert!(
            entries(dir.path()).is_empty(),
            "no stage and no destination"
        );
    }
}
