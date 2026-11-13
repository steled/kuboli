#!/usr/bin/env bash
# Is the local release build the CI's, byte for byte? (bit-identical builds, 2026-11-03)
#   tools/verify-release.sh vX.Y.Z [SHA256SUMS [BUILD_DIR]]
# Without a file it downloads SHA256SUMS of the GitHub release; BUILD_DIR defaults to
# firmware/build (tools/release.sh builds there). Compares the files that are flashed, and the
# single file for the browser (kuboli-full.bin, from v0.17).
set -euo pipefail
cd "$(dirname "$0")/.."
version="${1:?usage: verify-release.sh vX.Y.Z [SHA256SUMS [BUILD_DIR]]}"
sums="${2:-}"
build="${3:-firmware/build}"
if [[ -z "$sums" ]]; then
    sums="$(mktemp)"
    trap 'rm -f "$sums"' EXIT
    gh release download "$version" -p SHA256SUMS -O "$sums" --clobber
fi
fails=0
for f in kuboli.bin bootloader/bootloader.bin partition_table/partition-table.bin \
    ota_data_initial.bin kuboli-full.bin; do
    want="$(awk -v n="$(basename "$f")" '$2 == n {print $1}' "$sums")"
    if [[ -z "$want" && "$f" == kuboli-full.bin ]]; then
        echo "absent   $f  (releases before v0.17 do not have it)"
        continue
    fi
    have="$(sha256sum "$build/$f" | cut -d' ' -f1)"
    if [[ -n "$want" && "$want" == "$have" ]]; then
        echo "same     $f  $have"
    else
        echo "DIFFERS  $f  local $have, release ${want:-missing}"
        fails=$((fails + 1))
    fi
done
[[ $fails -eq 0 ]] && echo "verify-release: $version is bit-identical" || {
    echo "verify-release: $version differs in $fails file(s)"
    exit 1
}
