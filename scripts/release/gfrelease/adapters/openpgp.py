# Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""OpenPGP for stable releases, by gfpipe (install_gfpipe.sh).

Signing happens on the maintainer's machine with their own key, out of the
key package GpgFrontend exported it in: detached, binary `.sig` files, the
form every release has carried. Verifying happens anywhere, against nothing
but the maintainers' public keys in release/maintainers.asc: a signature
counts only when gfpipe calls it valid (VALIDSIG) and the key it chains to
has a primary fingerprint the trust root pins (host_policy.stable_pgp). No
other key package, and nothing GnuPG has, plays a part.
"""

from __future__ import annotations

import os
import shutil
import tempfile
from functools import cached_property
from pathlib import Path

from ..domain import layout
from ..errors import ReleaseError
from .process import run


def sign(file: Path, fingerprint: str, keypack: str | None = None) -> Path:
    """`file.sig` beside @p file, made with the key @p fingerprint names, of
    @p keypack or else of the key package gfpipe finds by itself."""
    sig = file.with_name(layout.sig_of(file.name))
    package = ["--keypack", keypack] if keypack else []
    run(["gfpipe", "--batch", "--yes", *package, "--local-user",
         f"{fingerprint}!", "--output", sig, "--detach-sign", file])
    return sig


def _signatures(status: str) -> list[dict[str, list[str]]]:
    """Each signature a status stream reports, as {keyword: arguments} of
    the lines about it."""
    sigs: list[dict[str, list[str]]] = []
    for line in status.splitlines():
        parts = line.split()
        if len(parts) < 2 or parts[0] != "[GNUPG:]":
            continue
        if parts[1] == "NEWSIG":
            sigs.append({})
        elif sigs:
            sigs[-1][parts[1]] = parts[2:]
    return sigs


class Keyring:
    """The maintainers' public keys, read when the first signature is
    checked: a run that checks none needs no gfpipe."""

    @classmethod
    def of(cls, product, retired: bool = False) -> "Keyring":
        """A product's current maintainers, and with @p retired the ones
        replaced: those count only when a release admitted before is
        checked again."""
        return cls(product.keyring_path, product.trusted_maintainers
                   if retired else product.maintainers)

    def __init__(self, source: Path, pinned: list[str]):
        self.source = Path(source)
        self.pinned = {f.upper() for f in pinned}

    def __enter__(self) -> "Keyring":
        self._tmp = tempfile.TemporaryDirectory(prefix="gfr-pgp-")
        return self

    def __exit__(self, *exc) -> None:
        self._tmp.cleanup()

    @cached_property
    def keys(self) -> Path:
        """A copy of the key file: gfpipe keeps a package made of it beside
        it, which belongs in no checkout."""
        if not self.source.is_file():
            raise ReleaseError(f"{self.source}: no maintainer keys to verify "
                               "against")
        if not self.pinned:
            raise ReleaseError("no maintainer fingerprint is pinned")
        keys = Path(self._tmp.name) / self.source.name
        shutil.copyfile(self.source, keys)
        # Keys that cannot be read are no verdict on a signature.
        run(["gfpipe", "--batch", "--keypack", keys, "--list-keys"])
        return keys

    def _accept(self, status: str, what: str) -> dict:
        """The first signature gfpipe found valid that a pinned key made
        while it was good:

          GOODSIG     accepted;
          EXPKEYSIG   accepted: the key has expired since it signed (what
                      it signs after that is a BADSIG);
          REVKEYSIG   refused: a revoked key may be a compromised one;
          KEYREVOKED  refused, though it comes with a GOODSIG: the key was
                      replaced after it signed. The trust root says which
                      replaced keys still count (fingerprints_retired);
          EXPSIG      refused: the signature itself has expired."""
        reasons = []
        for sig in _signatures(status):
            # <fpr> <date> <time> <expires> <version> <reserved> <algorithm>
            # <hash> <class> <primary fpr>
            valid = sig.get("VALIDSIG", [])
            if len(valid) < 10:
                continue
            created, primary = int(valid[2]), valid[9].upper()
            if primary not in self.pinned:
                why = "which is not a pinned maintainer key"
            elif "REVKEYSIG" in sig or "KEYREVOKED" in sig:
                why = "whose key is revoked"
            elif "GOODSIG" in sig or "EXPKEYSIG" in sig:
                return {"primary": primary, "created": created}
            else:
                why = f"but gfpipe does not call it good ({' '.join(sig)})"
            reasons.append(f"signed by {primary}, {why}")
        raise ReleaseError(f"{what}: " + (
            "; ".join(reasons) or "no valid signature by a maintainer key"))

    def verify(self, data: Path, sig: Path) -> dict:
        """The accepted signature on @p data: its pinned primary
        fingerprint ("primary") and when it was made ("created", Unix
        seconds), or an error."""
        out = run(["gfpipe", "--batch", "--keypack", self.keys,
                   "--status-fd", "1", "--verify", sig, data], check=False)
        accepted = self._accept(out.stdout, f"{data.name}: the signature "
                                "does not verify")
        if out.returncode != 0:
            raise ReleaseError(f"{data.name}: not every signature on it "
                               "verifies")
        return accepted

    def verify_beside(self, directory: Path, names: list[str]) -> None:
        """Each file @p names in @p directory against the signature beside
        it (layout.sig_of)."""
        for name in names:
            self.verify(directory / name, directory / layout.sig_of(name))

    def verify_tag(self, git_dir: Path, tag: str) -> dict:
        """The accepted signature on the annotated tag @p tag, or an error."""
        # No git config but this one: the user's could name another program
        # or a minimum trust level, and the pinned keys alone decide. The
        # full path, since Git for Windows looks in its own folders first.
        env = dict(os.environ, GFPIPE_KEYPACK=str(self.keys),
                   GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1")
        gfpipe = shutil.which("gfpipe") or "gfpipe"
        # Not git's exit code, which also refuses a key that has expired
        # since: the status lines decide, as for a file.
        out = run(["git", "-c", f"gpg.program={gfpipe}",
                   "-c", "gpg.minTrustLevel=undefined", "-C", git_dir,
                   "verify-tag", "--raw", tag], env=env, check=False)
        return self._accept(out.stderr, f"tag {tag}")
