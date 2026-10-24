#!/usr/bin/env bash
# The next version from the Conventional Commits since the last tag (ADR 0022), as in
# steled/shopping-list: feat -> minor, fix/perf -> patch, "!" or "BREAKING CHANGE" -> major
# (before 1.0.0: minor; 1.0.0 is set by hand with release 1.0). Only commits touching the firmware
# count; docs, tests and tools alone make no release. Prints vX.Y.Z; exit 3 if nothing to release.
#   tools/next-version.sh
set -euo pipefail
paths=(firmware/)
last="$(git describe --tags --abbrev=0 --match 'v[0-9]*' 2>/dev/null || true)"
range="${last:+$last..}HEAD"
bump=""
while IFS= read -r sha; do
    [[ -n "$sha" ]] || continue
    subject="$(git log -1 --format=%s "$sha")"
    body="$(git log -1 --format=%b "$sha")"
    if [[ "$subject" =~ ^[a-z]+(\([^\)]*\))?!: ]] || grep -q '^BREAKING CHANGE' <<<"$body"; then
        bump=major
        break
    elif [[ "$subject" =~ ^feat(\([^\)]*\))?: ]]; then
        bump=minor
    elif [[ "$subject" =~ ^(fix|perf)(\([^\)]*\))?: && "$bump" != minor ]]; then
        bump=patch
    fi
done < <(git log "$range" --format=%H -- "${paths[@]}")
if [[ -z "$bump" ]]; then
    echo "next-version: nothing to release since ${last:-the start}" >&2
    exit 3
fi
IFS=. read -r major minor patch <<<"${last#v}"
major=${major:-0} minor=${minor:-0} patch=${patch:-0}
if [[ "$bump" == major && "$major" -eq 0 ]]; then
    bump=minor # 0.x: breaking changes raise the minor version until release 1.0
fi
case "$bump" in
major) echo "v$((major + 1)).0.0" ;;
minor) echo "v${major}.$((minor + 1)).0" ;;
patch) echo "v${major}.${minor}.$((patch + 1))" ;;
esac
