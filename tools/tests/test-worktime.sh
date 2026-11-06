#!/usr/bin/env bash
# Tests for tools/worktime.py: sessions split at the gap, the lead-in is added, each commit's
# share goes to its topic.
set -euo pipefail
tools="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
fails=0

check() { # check NAME EXPECTED ACTUAL
    if [[ "$2" == "$3" ]]; then
        echo "ok    $1"
    else
        echo "FAIL  $1: expected '$2', got '$3'"
        fails=$((fails + 1))
    fi
}

# session 1: 0 and 45 min (one session, 45 + 15 min = 1 h, half each);
# session 2: 3 h later, alone (15 min)
printf '%s\t%s\n' 0 'feat(ui): a costume' 2700 'docs: the readme' 13500 'test(sim): one more' \
    >"$work/log.tsv"
out="$(python3 "$tools/worktime.py" --input "$work/log.tsv")"
check "two sessions" yes "$(grep -q '^2 sessions$' <<<"$out" && echo yes || echo no)"
check "half an hour for the feature" yes \
    "$(grep -q '^| User interface, games, features | 0 | 40 % |$' <<<"$out" && echo yes || echo no)"
check "the total, lead-ins included" yes \
    "$(grep -q '^| \*\*Total\*\* | \*\*1\*\* | |$' <<<"$out" && echo yes || echo no)"
out="$(python3 "$tools/worktime.py" --input "$work/log.tsv" --lang de)"
check "German table" yes "$(grep -q '^| Doku, Planung | 0 | 40 % |$' <<<"$out" && echo yes || echo no)"
check "the order of the log does not matter" yes "$(tac "$work/log.tsv" >"$work/rev.tsv" &&
    python3 "$tools/worktime.py" --input "$work/rev.tsv" | grep -q '^2 sessions$' && echo yes || echo no)"

[[ $fails -eq 0 ]] && echo "test-worktime: all passed" || {
    echo "test-worktime: $fails failed"
    exit 1
}
