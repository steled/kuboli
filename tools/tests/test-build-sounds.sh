#!/usr/bin/env bash
# Tests for tools/assets/build_sounds.py (ADR 0027): the repo's sound data is up to date; a sound
# louder than -12 dBFS, in stereo or at another rate is refused; --check finds stale data.
set -euo pipefail
tools="$(cd "$(dirname "$0")/.." && pwd)"
root="$(dirname "$tools")"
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
run() { python3 "$tools/assets/build_sounds.py" "$@" >/dev/null 2>&1 && echo 0 || echo $?; }
# wav FILE PEAK [CHANNELS] [RATE]: a short file whose loudest sample is PEAK
wav() {
    python3 - "$@" <<'PY'
import array, sys, wave
path, peak = sys.argv[1], int(sys.argv[2])
ch = int(sys.argv[3]) if len(sys.argv) > 3 else 1
rate = int(sys.argv[4]) if len(sys.argv) > 4 else 16000
with wave.open(path, "wb") as w:
    w.setnchannels(ch); w.setsampwidth(2); w.setframerate(rate)
    w.writeframes(array.array("h", [0, peak, -peak // 2, 0] * ch).tobytes())
PY
}
fill() { # fill DIR PEAK: all eight sounds
    mkdir -p "$1"
    for k in tongue pirate cross sneeze clown flip burp fart; do wav "$1/silly_$k.wav" "$2"; done
}

check "the repo's sound data is up to date" 0 "$(run --check)"

fill "$work/ok" 8192
check "sounds at exactly -12 dBFS pass" 0 "$(run --src "$work/ok" --out "$work/ok.c")"
check "--check after generating passes" 0 "$(run --check --src "$work/ok" --out "$work/ok.c")"
grep -q "k_fart\[4\] = {" "$work/ok.c" && n=1 || n=0
check "every sample is in the C array" 1 "$n"

fill "$work/loud" 8192
wav "$work/loud/silly_burp.wav" 8193
check "a sound above -12 dBFS is refused" 1 "$(run --src "$work/loud" --out "$work/loud.c")"
check "nothing is written then" 1 "$([[ -e "$work/loud.c" ]] && echo 0 || echo 1)"

fill "$work/stereo" 100
wav "$work/stereo/silly_clown.wav" 100 2
check "a stereo sound is refused" 1 "$(run --src "$work/stereo" --out "$work/st.c")"

fill "$work/rate" 100
wav "$work/rate/silly_flip.wav" 100 1 44100
check "another sample rate is refused" 1 "$(run --src "$work/rate" --out "$work/rate.c")"

fill "$work/missing" 100
rm "$work/missing/silly_tongue.wav"
check "a missing sound is refused" 1 "$(run --src "$work/missing" --out "$work/m.c")"

fill "$work/stale" 100
run --src "$work/stale" --out "$work/stale.c" >/dev/null
wav "$work/stale/silly_cross.wav" 200
check "--check finds a changed sound" 1 "$(run --check --src "$work/stale" --out "$work/stale.c")"

[[ $fails -eq 0 ]] && echo "all build_sounds tests passed" || { echo "$fails failed"; exit 1; }
