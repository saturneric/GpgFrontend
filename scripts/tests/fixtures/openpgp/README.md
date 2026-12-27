# Throwaway OpenPGP keys, for tests only

They have no passphrase and are worth nothing. Nothing real trusts them.

- `maintainer.asc`, `other.asc`: two Ed25519 keys that sign, made with GnuPG
  as of 2026-01-01, so that a test may sign in the past.
- `maintainer.rev.asc`, `maintainer.replaced.asc`: revocations of the first,
  for no reason given and as replaced by another.
- `keys.gfpack`, `keys.gfkey`: both keys as gfpipe takes them, a key package
  and the key that opens it, made of the two files above (dearmored) with
  `gfpack-make` of https://github.com/saturneric/gfpipe.

`scripts/tests/test_gfrelease.py` signs releases with the package through
gfpipe, as a maintainer does, and tags with the same keys through gpg.
