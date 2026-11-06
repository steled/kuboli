#!/usr/bin/env bash
# Tests for tools/readme-facts.py (phase 11): the README checklist follows the facts the network
# gate found in the built firmware; a stale checklist fails the check.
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

facts() { # facts FILE DEV: a gate output
    printf 'network gate: OK\nFACT radio=off\nFACT addresses=none\nFACT microphone=locked\nFACT dev-commands=%s\nFACT stack-protector=strong\nFACT tf-files=%s\n' "$2" "${3:-KUBOPWR.CSV}" >"$1"
}
readme() { # readme FILE: a README with an old checklist between the markers
    printf '# Kuboli\n\nText before.\n\n<!-- firmware-facts:start -->\nold\n<!-- firmware-facts:end -->\n\nText after.\n' >"$1"
}
run() { python3 "$tools/readme-facts.py" "$@" >/dev/null 2>&1 && echo 0 || echo $?; }

facts "$work/gate.txt" off
readme "$work/README.de.md"
readme "$work/README.md"
check "a stale checklist fails the check" 1 "$(run --check "$work/gate.txt" "$work/README.de.md")"
check "update" 0 "$(run --update "$work/gate.txt" "$work/README.de.md" "$work/README.md")"
check "then the check passes" 0 "$(run --check "$work/gate.txt" "$work/README.de.md" "$work/README.md")"
grep -q 'Mikrofon.*gesperrt' "$work/README.de.md" && de=yes || de=no
check "German row for the microphone" yes "$de"
grep -q 'Microphone.*locked' "$work/README.md" && en=yes || en=no
check "English row for the microphone" yes "$en"
grep -q '^Text before\.$' "$work/README.de.md" && grep -q '^Text after\.$' "$work/README.de.md" && kept=yes || kept=no
check "the rest of the README is kept" yes "$kept"

# the firmware changes: the checklist no longer matches
facts "$work/dev.txt" on
check "a developer build does not match the checklist" 1 "$(run --check "$work/dev.txt" "$work/README.de.md")"
run --update "$work/dev.txt" "$work/README.de.md" >/dev/null
grep -q 'Entwickler-Build' "$work/README.de.md" && dev=yes || dev=no
check "a developer build says so" yes "$dev"

# the TF card: the battery log only, or every other file listed
grep -q 'TF-Karte.*Akku-Log' "$work/README.de.md" && tf=yes || tf=no
check "TF card row" yes "$tf"
facts "$work/tf.txt" off "KUBOPWR.CSV,PHOTO.JPG"
check "another file on the card does not match" 1 "$(run --check "$work/tf.txt" "$work/README.de.md")"
run --update "$work/tf.txt" "$work/README.de.md" >/dev/null
grep -q 'PHOTO.JPG' "$work/README.de.md" && photo=yes || photo=no
check "the other file is named" yes "$photo"
# firmware updates from the card (*.BIN, ADR 0021) are named beside the battery log
facts "$work/upd.txt" off "*.BIN,KUBOPWR.CSV"
check "updates from the card do not match the log-only row" 1 "$(run --check "$work/upd.txt" "$work/README.de.md")"
run --update "$work/upd.txt" "$work/README.de.md" >/dev/null
grep -q 'TF-Karte.*Akku-Log.*Firmware-Updates.*\*\.BIN' "$work/README.de.md" && upd=yes || upd=no
check "the update files are named" yes "$upd"
facts "$work/any.txt" off "*"
run --update "$work/any.txt" "$work/README.de.md" >/dev/null
grep -q 'TF-Karte.*⚠️' "$work/README.de.md" && any=yes || any=no
check "any file from the card warns" yes "$any"
# rows proven by tests or by the code say so
grep -q 'Spielstand.*Test:' "$work/README.de.md" && grep -q 'Lautsprecher.*Code:' "$work/README.de.md" && kinds=yes || kinds=no
check "rows name how they are proven" yes "$kinds"
# every row says where it is checked, and the linked files exist
cols=$(sed -n '/firmware-facts:start/,/firmware-facts:end/p' "$work/README.de.md" | grep '^| ' | awk -F' [|] ' '{print NF}' | sort -u | tr '\n' ' ')
check "four columns in every row" "4 " "$cols"
missing=""
for f in $(sed -n '/firmware-facts:start/,/firmware-facts:end/p' "$work/README.de.md" | grep -oE '\]\([^)#]+\)' | sed 's/^](//; s/)$//' | sort -u); do
    [[ -e "$tools/../$f" ]] || missing+="$f "
done
check "every linked file exists" "" "$missing"

# broken inputs
printf 'network gate: OK\nFACT radio=off\n' >"$work/short.txt"
check "missing facts are an error" 2 "$(run --check "$work/short.txt" "$work/README.de.md")"
printf 'MICROPHONE GATE FAIL\n' >"$work/failed.txt"
check "a failed gate is an error" 2 "$(run --check "$work/failed.txt" "$work/README.de.md")"
printf '# no markers\n' >"$work/plain.md"
check "a README without markers is an error" 2 "$(run --check "$work/gate.txt" "$work/plain.md")"

echo "$fails failed"
[[ $fails -eq 0 ]]
