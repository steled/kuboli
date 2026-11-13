# Checking a Kuboli release

For anyone who wants to be sure that a firmware file really comes from this project ([ADR 0026](adr/0026-signed-releases.md)). Parents who simply install Kuboli do not need this; the [installation guide](install.md) is enough.

## 1. The checksums are signed by the maintainer
Download `SHA256SUMS` and `SHA256SUMS.sig` from the release, and [`docs/signing/allowed_signers`](signing/allowed_signers) from the repository. Then (OpenSSH 8.2 or newer):

```sh
ssh-keygen -Y verify -f allowed_signers -I 34886888+steled@users.noreply.github.com \
    -n kuboli-release -s SHA256SUMS.sig < SHA256SUMS
```

It says `Good "kuboli-release" signature`.

## 2. The files are the ones in the checksums
```sh
sha256sum -c SHA256SUMS --ignore-missing
```

## 3. The tag is signed
```sh
git -c gpg.ssh.allowedSignersFile=docs/signing/allowed_signers verify-tag vX.Y.Z
```
On GitHub the tag shows "Verified".

## 4. The CI built the files (public repository only)
```sh
gh attestation verify kuboli-full.bin --repo steled/kuboli
```

## 5. Build it yourself
The firmware is bit-identical when built from the tag: `tools/release.sh` builds it, `tools/verify-release.sh vX.Y.Z` compares it with the release ([ADR 0022](adr/0022-versions-releases.md)).
