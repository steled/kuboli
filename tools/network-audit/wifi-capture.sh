#!/usr/bin/env bash
# "Does it phone home?" (phase 11, item 3): records every Wi-Fi frame sent by Kuboli's MAC on all
# 2.4 GHz channels for a while. A clean offline build sends none. Needs a Wi-Fi adapter that
# supports monitor mode, root, iw and tcpdump; see README.md. Exit code 0 = no frame.
#
#   sudo tools/network-audit/wifi-capture.sh IFACE MAC MINUTES [OUT.pcap]
#   MAC: Kuboli's Wi-Fi station MAC (esptool read-mac prints the base MAC = the station MAC)
set -euo pipefail
iface="${1:?usage: wifi-capture.sh IFACE MAC MINUTES [OUT.pcap]}"
mac="$(tr 'A-F' 'a-f' <<<"${2:?MAC missing}")"
minutes="${3:?MINUTES missing}"
out="${4:-kuboli-wifi-$(date +%Y%m%d-%H%M).pcap}"
[[ "$mac" =~ ^([0-9a-f]{2}:){5}[0-9a-f]{2}$ ]] || { echo "bad MAC '$mac'"; exit 1; }

ip link set "$iface" down
iw dev "$iface" set type monitor
ip link set "$iface" up
# Clean-up keeps the result as exit code. Back to managed may fail (Nexmon: "Device or resource
# busy"); the interface then stays in monitor mode, which is fine for the next run.
cleanup() {
    local rc=$?
    kill "${hopper:-}" 2>/dev/null || true
    ip link set "$iface" down || true
    iw dev "$iface" set type managed 2>/dev/null || echo "note: $iface stays in monitor mode"
    ip link set "$iface" up || true
    exit "$rc"
}
trap cleanup EXIT

# hop over channels 1..13, 250 ms each: a probe request on any channel is caught within ~3 s
(while true; do for ch in 1 2 3 4 5 6 7 8 9 10 11 12 13; do
    iw dev "$iface" set channel "$ch" 2>/dev/null || true
    sleep 0.25
done; done) &
hopper=$!

echo "recording frames from $mac on $iface for $minutes min into $out"
timeout "$((minutes * 60))" tcpdump -i "$iface" -w "$out" "wlan addr2 $mac" || true
count=$(tcpdump -r "$out" 2>/dev/null | wc -l)
echo "frames sent by $mac: $count"
[[ "$count" -eq 0 ]] && echo "OK: Kuboli sent no Wi-Fi frame" || echo "FINDING: Kuboli sent Wi-Fi frames"
[[ "$count" -eq 0 ]]
