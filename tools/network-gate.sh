#!/usr/bin/env bash
# Network gate (ADR 0007): fails if the ELF contains radio/IP-stack symbols or unexpected
# URLs, hostnames or IP addresses. Usage: network-gate.sh path/to/app.elf
# Env: NM, STRINGS, OBJCOPY (cross tools), ALLOWLIST (default tools/network-gate-allowlist.txt).
set -uo pipefail
ELF="${1:?usage: network-gate.sh app.elf}"
NM="${NM:-nm}"
STRINGS="${STRINGS:-strings}"
OBJCOPY="${OBJCOPY:-objcopy}"
ALLOWLIST="${ALLOWLIST:-$(dirname "$0")/network-gate-allowlist.txt}"
rc=0

forbidden='(esp_wifi_|esp_netif_|lwip_|tcpip_|netconn_|etharp_|dhcp_|esp_bt_|esp_ble_|ble_hs_|nimble_|bt_hci_|esp_http|mqtt_|esp_tls_|mbedtls_ssl_)'
syms=$("$NM" -C "$ELF" | grep -E " [A-Za-z] ${forbidden}" || true)
if [ -n "$syms" ]; then
    echo "NETWORK GATE FAIL: forbidden symbols:"
    echo "$syms" | head -50
    rc=1
fi

pattern='https?://|[A-Za-z0-9-]+\.(com|org|net|io|de|cn|dev)\b|\b([0-9]{1,3}\.){3}[0-9]{1,3}\b'
allow=$(grep -vE '^\s*(#|$)' "$ALLOWLIST" 2>/dev/null || true)
# Only what is flashed: DWARF bytes can look like a host name by chance ("T.io").
nodebug=$(mktemp)
trap 'rm -f "$nodebug"' EXIT
"$OBJCOPY" --strip-debug "$ELF" "$nodebug"
hits=$("$STRINGS" -a "$nodebug" | grep -E "$pattern" || true)
if [ -n "$allow" ] && [ -n "$hits" ]; then
    hits=$(echo "$hits" | grep -vE -f <(echo "$allow") || true)
fi
if [ -n "$hits" ]; then
    echo "NETWORK GATE FAIL: unexpected URLs/hosts/IPs (review, then allowlist with reason):"
    echo "$hits" | sort -u | head -50
    rc=1
fi

[ "$rc" -eq 0 ] && echo "network gate: OK"
exit "$rc"
