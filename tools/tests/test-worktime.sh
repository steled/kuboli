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

# Claude Code sessions (user, 2026-11-06): the time in them without a commit is its own row.
# Commit sessions are [-15 min, 45 min] and [3:30 h, 3:45 h]; the chat [0, 2 h] adds 1:15 h after
# the commits, and [5:33 h, 6:03 h] half an hour alone: 1:45 h of 3 h (the commits 1:15 h)
printf '%s\t%s\n' 0 7200 20000 21800 >"$work/sessions.tsv"
out="$(python3 "$tools/worktime.py" --input "$work/log.tsv" --sessions "$work/sessions.tsv")"
check "planning row" yes \
    "$(grep -q '^| Planning and talks without a commit | 2 | 58 % |$' <<<"$out" && echo yes || echo no)"
check "total with planning" yes "$(grep -q '^| \*\*Total\*\* | \*\*3\*\* | |$' <<<"$out" && echo yes || echo no)"
out="$(python3 "$tools/worktime.py" --input "$work/log.tsv" --sessions "$work/sessions.tsv" --lang de)"
check "planning row in German" yes \
    "$(grep -q '^| Planung und Gespräche ohne Commit | 2 | 58 % |$' <<<"$out" && echo yes || echo no)"
# two machines: overlapping files count once
printf '%s\t%s\n' 3600 7200 >"$work/other.tsv"
out="$(python3 "$tools/worktime.py" --input "$work/log.tsv" --sessions "$work/sessions.tsv" --sessions "$work/other.tsv")"
check "overlapping sessions count once" yes \
    "$(grep -q '^| Planning and talks without a commit | 2 | 58 % |$' <<<"$out" && echo yes || echo no)"

# tools/session-times.py: only the times of the messages, merged at a gap of 30 min, kept across
# runs (Claude Code deletes old transcripts)
mkdir -p "$work/projects/-x-kuboli" "$work/projects/-x-other"
cat >"$work/projects/-x-kuboli/a.jsonl" <<'JSON'
{"type":"user","timestamp":"2026-10-09T10:00:00.000Z","message":{"content":"secret words"}}
{"type":"assistant","timestamp":"2026-10-09T10:20:00.000Z"}
{"type":"user","timestamp":"2026-10-09T11:30:00.000Z"}
not json
{"type":"summary"}
JSON
echo '{"type":"user","timestamp":"2026-10-09T12:00:00.000Z"}' >"$work/projects/-x-other/b.jsonl"
python3 "$tools/session-times.py" --projects "$work/projects" --out "$work/st.tsv"
check "intervals from the transcripts" "1791540000	1791541200|1791545400	1791545400" \
    "$(paste -sd'|' "$work/st.tsv")"
check "no content in the file" no "$(grep -q secret "$work/st.tsv" && echo yes || echo no)"
rm "$work/projects/-x-kuboli/a.jsonl"
echo '{"type":"user","timestamp":"2026-10-10T08:00:00.000Z"}' >"$work/projects/-x-kuboli/c.jsonl"
python3 "$tools/session-times.py" --projects "$work/projects" --out "$work/st.tsv"
check "old intervals kept, new ones added" "1791540000	1791541200|1791545400	1791545400|1791619200	1791619200" \
    "$(paste -sd'|' "$work/st.tsv")"

[[ $fails -eq 0 ]] && echo "test-worktime: all passed" || {
    echo "test-worktime: $fails failed"
    exit 1
}
