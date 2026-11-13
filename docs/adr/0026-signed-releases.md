# ADR 0026: Signed tags, signed checksums and build attestations

Status: accepted (2026-11-13)

## Context
- The user's question of 2026-10-18 (backlog, "proof of authorship"): how to prove that Kuboli is ours, before the repository goes public.
- The licence (MIT, copyright notice) and the git history count most. What can be proven beyond that is who holds a key and when something existed.
- Releases are built by the CI and are bit-identical to a local build ([ADR 0022](0022-versions-releases.md), `tools/verify-release.sh`). So a file the CI built can be signed locally without giving the CI a key.
- A hidden watermark in the code was considered and left out (user, 2026-11-13): in open source it can be found and removed, it contradicts "document every change", and the signed tags with GitHub's timestamps already prove that we had the code at a given time. It can be added later if a closed copy ever turns up.

## Decision (user, 2026-11-13)
1. **Signed tags:** `tools/release.sh` tags with `git tag -s` and the maintainer's SSH key (`gpg.format ssh`, `user.signingkey`), and refuses without one. GitHub shows the tag as "Verified" once the public key is added there as a signing key.
2. **Signed checksums:** after `tools/verify-release.sh` showed the local build equals the CI's, `tools/sign-release.sh vX.Y.Z` signs the release's `SHA256SUMS` (`ssh-keygen -Y sign`, namespace `kuboli-release`), checks the signature against [`docs/signing/allowed_signers`](../signing/allowed_signers) and attaches `SHA256SUMS.sig` to the release.
3. **Build attestation:** the CI's release job attests the released files with `actions/attest-build-provenance` (Sigstore): which workflow built them from which commit. Free on public repositories only, so the step runs once the repository is public.
4. **The key stays with the maintainer:** an ed25519 key with a passphrase, outside the repository and outside the CI; only its public part is in `docs/signing/allowed_signers`. How to check everything: [docs/verify.md](../verify.md).

## Checked
- `tools/tests/test-release-tools.sh` with throw-away keys: the maintainer's key signs; the signature verifies; a changed `SHA256SUMS` fails; another key is refused and leaves no signature. Counter-check: without the check against `allowed_signers` the last test fails.

## Consequences
- Releasing needs the key on the machine (and its passphrase); a release without it stops.
- When the repository is moved to a fresh one with a cleaned history (STATUS, "before the repository goes public"), every commit gets a new hash: the tags are signed anew there, and the releases' checksums signed again.
- Older releases (before v0.17) have no `SHA256SUMS.sig`; they can be signed afterwards with `tools/sign-release.sh`.
