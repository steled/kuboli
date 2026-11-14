#!/usr/bin/env bash
# tools/radio-check.sh: does the radio test on the device (B6) still hold for this build?
# Run against a throw-away build folder, gate and ESP-IDF pin.
set -euo pipefail
tools="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
fails=0
check() {
    if [[ "$3" == *"$2"* ]]; then
        echo "ok    $1"
    else
        echo "FAIL  $1: expected '$2' in: $3"
        fails=$((fails + 1))
    fi
}

mkdir -p "$work/build/bootloader"
echo bootloader-1 >"$work/build/bootloader/bootloader.bin"
cat >"$work/gate.sh" <<'EOF'
# some other line
forbidden='(esp_wifi_|esp_bt_)'
phy=$(grep -E ' [TtDd] (esp_phy_|phy_)' <<<"$symbols" || true)
EOF
echo "IDF_IMAGE=espressif/idf:v5.5.6@sha256:aaaa" >"$work/idf.env"
base="$work/baseline.txt"
run() { GATE="$work/gate.sh" IDF_ENV="$work/idf.env" "$tools/radio-check.sh" "$work/build" "$base" "$@" 2>&1; }

run --record v9.9.9 2026-01-01 >/dev/null
check "record: a baseline is written" "tested=v9.9.9 2026-01-01" "$(cat "$base")"
check "nothing changed: the device test holds" "same as the device test of v9.9.9" "$(run)"

echo bootloader-2 >"$work/build/bootloader/bootloader.bin"
check "a new bootloader: repeat the test" "CHANGED bootloader" "$(run)"
echo bootloader-1 >"$work/build/bootloader/bootloader.bin"

echo "IDF_IMAGE=espressif/idf:v5.5.7@sha256:bbbb" >"$work/idf.env"
check "another ESP-IDF: repeat the test" "CHANGED esp-idf" "$(run)"
echo "IDF_IMAGE=espressif/idf:v5.5.6@sha256:aaaa" >"$work/idf.env"

sed -i 's/esp_bt_/esp_bt_x/' "$work/gate.sh"
check "a gate rule weakened: repeat the test" "CHANGED gate-rules" "$(run)"
sed -i 's/esp_bt_x/esp_bt_/' "$work/gate.sh"

echo "# a comment elsewhere in the gate" >>"$work/gate.sh"
check "the gate changed elsewhere: the test holds" "same as the device test" "$(run)"

rm -f "$work/build/bootloader/bootloader.bin"
check "no bootloader built: no claim" "CHANGED bootloader" "$(run)"

echo "$fails failed"
[[ $fails -eq 0 ]]
