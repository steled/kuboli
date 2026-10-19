#!/usr/bin/env bash
# Brings hashes that Renovate cannot compute in line with the pinned versions (Renovate
# postUpgradeTasks, renovate.json; also safe to run by hand, it changes nothing when all match):
#  - simulator/CMakeLists.txt: LVGL archive (tag commit + SHA-256) for the version pinned in
#    firmware/components/board/idf_component.yml
#  - .github/workflows/ci.yml: SHA-256 of the gitleaks release archive for its pinned version
# Needs bash, curl, sha256sum, sed, grep (all in the Renovate container).
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
api() { curl -sSfL -H "Accept: application/vnd.github+json" "https://api.github.com/$1"; }
field() { sed -nE "s/.*\"$1\": *\"([^\"]+)\".*/\1/p" | head -1; }

# ---- LVGL in the simulator ----
want=$(grep -A1 -E '^\s+lvgl/lvgl:' firmware/components/board/idf_component.yml | grep -oE '==[0-9.]+' | head -1 | tr -d '=')
have=$(sed -nE 's/^# LVGL v([0-9.]+) .*/\1/p' simulator/CMakeLists.txt | head -1)
if [ -n "$want" ] && [ "$want" != "$have" ]; then
    ref=$(api "repos/lvgl/lvgl/git/ref/tags/v$want")
    sha=$(printf '%s' "$ref" | tr -d '\n' | sed -nE 's/.*"object": *\{[^}]*"sha": *"([0-9a-f]{40})".*/\1/p')
    if printf '%s' "$ref" | tr -d '\n' | grep -qE '"type": *"tag"'; then # annotated tag
        sha=$(api "repos/lvgl/lvgl/git/tags/$sha" | tr -d '\n' |
              sed -nE 's/.*"object": *\{[^}]*"sha": *"([0-9a-f]{40})".*/\1/p')
    fi
    curl -sSfL -o "$tmp/lvgl.tar.gz" "https://github.com/lvgl/lvgl/archive/$sha.tar.gz"
    hash=$(sha256sum "$tmp/lvgl.tar.gz" | cut -d' ' -f1)
    sed -i -E \
        -e "s|^# LVGL v[0-9.]+ (.*)|# LVGL v$want (tag commit verified with \`gh api repos/lvgl/lvgl/git/ref/tags/v$want\`), the same|" \
        -e "s|(URL https://github.com/lvgl/lvgl/archive/)[0-9a-f]{40}(\.tar\.gz)|\1$sha\2|" \
        -e "s|(URL_HASH SHA256=)[0-9a-f]{64}|\1$hash|" simulator/CMakeLists.txt
    echo "simulator LVGL $have -> $want ($sha, $hash)"
fi

# ---- gitleaks in the CI ----
ver=$(grep -oE 'gitleaks/releases/download/v[0-9.]+/' .github/workflows/ci.yml | head -1 | grep -oE '[0-9]+\.[0-9]+\.[0-9]+')
if [ -n "$ver" ]; then
    curl -sSfL -o "$tmp/sums.txt" \
        "https://github.com/gitleaks/gitleaks/releases/download/v$ver/gitleaks_${ver}_checksums.txt"
    sum=$(grep "gitleaks_${ver}_linux_x64.tar.gz" "$tmp/sums.txt" | cut -d' ' -f1)
    old=$(grep -oE 'echo "[0-9a-f]{64}  gitleaks.tgz"' .github/workflows/ci.yml | grep -oE '[0-9a-f]{64}')
    if [ -n "$sum" ] && [ "$sum" != "$old" ]; then
        sed -i -E "s|echo \"[0-9a-f]{64}  gitleaks.tgz\"|echo \"$sum  gitleaks.tgz\"|" .github/workflows/ci.yml
        echo "gitleaks $ver: SHA-256 $sum"
    fi
fi
