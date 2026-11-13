#!/usr/bin/env bash
# Signs a release's SHA256SUMS with the maintainer's SSH key and attaches SHA256SUMS.sig to the
# GitHub release (ADR 0026). The CI never holds the key: run after tools/verify-release.sh has
# shown that the local build is the CI's, bit for bit.
#   tools/sign-release.sh vX.Y.Z [--key KEY] [--sums FILE] [--no-upload]
# KEY defaults to `git config user.signingkey`; without --sums the release's SHA256SUMS is
# downloaded. The signature is checked against docs/signing/allowed_signers before uploading.
set -euo pipefail
cd "$(dirname "$0")/.."
version="${1:?usage: sign-release.sh vX.Y.Z [--key KEY] [--sums FILE] [--no-upload]}"
shift
key="$(git config --get user.signingkey || true)"
sums=""
upload=1
while [[ $# -gt 0 ]]; do
    case "$1" in
        --key) key="$2"; shift 2 ;;
        --sums) sums="$2"; shift 2 ;;
        --no-upload) upload=0; shift ;;
        *) echo "sign-release: unknown option $1"; exit 2 ;;
    esac
done
allowed="${ALLOWED_SIGNERS:-docs/signing/allowed_signers}"
signer="${SIGNER:-$(git config --get user.email)}"
[[ -n "$key" && -f "$key" ]] || { echo "sign-release: no signing key (--key or user.signingkey)"; exit 1; }
if [[ -z "$sums" ]]; then
    dir="$(mktemp -d)"
    trap 'rm -rf "$dir"' EXIT
    sums="$dir/SHA256SUMS"
    gh release download "$version" -p SHA256SUMS -O "$sums" --clobber
fi
rm -f "$sums.sig"
ssh-keygen -Y sign -f "$key" -n kuboli-release "$sums" >/dev/null
if ! ssh-keygen -Y verify -f "$allowed" -I "$signer" -n kuboli-release -s "$sums.sig" <"$sums" \
    >/dev/null 2>&1; then
    rm -f "$sums.sig"
    echo "sign-release: the key is not the one in $allowed for $signer"
    exit 1
fi
echo "sign-release: $version SHA256SUMS signed by $signer"
if [[ $upload -eq 1 ]]; then
    gh release upload "$version" "$sums.sig" --clobber
    echo "sign-release: SHA256SUMS.sig attached to $version"
fi
