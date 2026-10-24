#!/usr/bin/env bash
# Release notes from the commits between two tags (ADR 0022), grouped as in
# steled/shopping-list: breaking changes, features, fixes, maintenance.
#   tools/release-notes.sh FROM_TAG TO_REF
set -euo pipefail
from="${1:?usage: release-notes.sh FROM TO}"
to="${2:?usage: release-notes.sh FROM TO}"
breaking="" features="" fixes="" chores=""
while IFS= read -r sha; do
    subject="$(git log -1 --format=%s "$sha")"
    body="$(git log -1 --format=%b "$sha")"
    line="- ${subject} (${sha:0:7})"
    if [[ "$subject" =~ ^[a-z]+(\([^\)]*\))?!: ]] || grep -q '^BREAKING CHANGE' <<<"$body"; then
        breaking+="$line"$'\n'
    elif [[ "$subject" =~ ^feat(\([^\)]*\))?: ]]; then
        features+="$line"$'\n'
    elif [[ "$subject" =~ ^(fix|perf)(\([^\)]*\))?: ]]; then
        fixes+="$line"$'\n'
    else
        chores+="$line"$'\n'
    fi
done < <(git log "${from}..${to}" --first-parent --format=%H)
section() { [[ -n "$2" ]] && printf '## %s\n\n%s\n' "$1" "$2"; return 0; }
section "⚠️ Breaking Changes" "$breaking"
section "✨ Features" "$features"
section "🐛 Bug Fixes" "$fixes"
section "🔧 Maintenance" "$chores"
