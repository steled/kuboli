#!/usr/bin/env bash
# tools/network-audit/wifi-capture.sh: the exit code is the result, even when the driver refuses to
# switch the interface back to managed at the end (Nexmon on the Raspberry Pi 4: "Device or resource
# busy"). ip, iw, tcpdump and timeout are stubs, so no root and no Wi-Fi card are needed.
set -euo pipefail
tools="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
fails=0
expect() { # name, expected exit code, actual exit code, output
    if [[ "$2" == "$3" ]]; then
        echo "ok    $1"
    else
        echo "FAIL  $1: exit $3, expected $2; output: $4"
        fails=$((fails + 1))
    fi
}

mkdir "$work/bin"
cat >"$work/bin/ip" <<'EOF'
#!/bin/sh
exit 0
EOF
# like Nexmon: monitor works, back to managed fails
cat >"$work/bin/iw" <<'EOF'
#!/bin/sh
case "$*" in *"set type managed"*) echo "command failed: Device or resource busy (-16)" >&2; exit 240 ;; esac
exit 0
EOF
# capture: nothing to do; read back: FRAMES lines
cat >"$work/bin/tcpdump" <<'EOF'
#!/bin/sh
case "$1" in -r) i=0; while [ "$i" -lt "${FRAMES:-0}" ]; do echo frame; i=$((i + 1)); done ;; esac
exit 0
EOF
cat >"$work/bin/timeout" <<'EOF'
#!/bin/sh
shift
exec "$@"
EOF
chmod +x "$work/bin/"*

run() { (cd "$work" && FRAMES="$1" PATH="$work/bin:$PATH" "$tools/network-audit/wifi-capture.sh" wlan0mon aa:bb:cc:dd:ee:ff 0 out.pcap 2>&1); }

set +e
out="$(run 0)"
code=$?
set -e
expect "no frames: OK, exit 0 although the switch back fails" 0 "$code" "$out"

set +e
out="$(run 3)"
code=$?
set -e
expect "frames: FINDING, exit 1" 1 "$code" "$out"

[[ "$fails" -eq 0 ]] && echo "test-wifi-capture: all passed" || { echo "test-wifi-capture: $fails failed"; exit 1; }
