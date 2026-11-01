#!/usr/bin/env bash
# Tests for tools/selftest.py (ADR 0019 step 9): how it reads the board's answer, without a board.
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
run() { python3 "$tools/selftest.py" --parse "$1" >"$work/out" 2>&1 && echo 0 || echo $?; }

cat >"$work/good.log" <<'LOG'
I (1234) usbcmd: noise before
I (2001) selftest: SELFTEST i2c PASS start: ESP_OK
I (2002) selftest: SELFTEST imu PASS gravity 1003 mg (850..1150), 31 C
I (2003) selftest: SELFTEST tf card SKIP not inserted (optional)
I (2004) selftest: SELFTEST DONE 0 failed
LOG
check "all passed" 0 "$(run "$work/good.log")"
grep -q "SKIP *tf card" "$work/out" && n=yes || n=no
check "a name with a space" yes "$n"

sed 's/SELFTEST imu PASS/SELFTEST imu FAIL/; s/DONE 0 failed/DONE 1 failed/' "$work/good.log" >"$work/bad.log"
check "a failed check" 1 "$(run "$work/bad.log")"
grep -q "imu" "$work/out" && n=yes || n=no
check "the failed check is named" yes "$n"

sed 's/DONE 0 failed/DONE 1 failed/' "$work/good.log" >"$work/count.log"
check "a count that does not match the lines" 1 "$(run "$work/count.log")"

grep -v DONE "$work/good.log" >"$work/cut.log"
check "no end line (cut off)" 2 "$(run "$work/cut.log")"

printf 'W (5) usbcmd: ERR unknown command\n' >"$work/normal.log"
check "a normal build" 2 "$(run "$work/normal.log")"
grep -qi "developer build" "$work/out" && n=yes || n=no
check "it says a developer build is needed" yes "$n"

# the scenarios against a pretend board
python3 "$tools/tests/test_selftest_scenarios.py" >"$work/scen" 2>&1 && sc=0 || sc=$?
cat "$work/scen"
check "scenario tests" 0 "$sc"

echo "$fails failed"
[[ $fails -eq 0 ]]
