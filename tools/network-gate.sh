#!/usr/bin/env bash
# Network gate (ADR 0007) and microphone gate (phase 11, ADR 0024): fails if the ELF contains
# radio/IP-stack symbols, radio PHY code or unexpected URLs, hostnames or IP addresses, or if the
# microphone is not locked: switched off in the configuration, reading from I2S blocked at link time
# (__wrap_i2s_channel_read, and the real read is then not linked at all), no ES7210 (microphone
# ADC) driver; and if the developer USB commands are off, they are not compiled.
# Usage: network-gate.sh path/to/app.elf path/to/sdkconfig
# Env: NM, STRINGS, OBJCOPY (cross tools), ALLOWLIST (default tools/network-gate-allowlist.txt).
set -uo pipefail
ELF="${1:?usage: network-gate.sh app.elf sdkconfig}"
SDKCONFIG="${2:?usage: network-gate.sh app.elf sdkconfig}"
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
rodata=$(mktemp)
trap 'rm -f "$nodebug" "$rodata"' EXIT
# a failing tool must not let the scan pass silently (found 2026-10-29: host objcopy on the
# Xtensa ELF left an empty file, and the gate said OK)
# objcopy notes that it moved the empty ESP-IDF section .ext_ram.dummy in this copy (harmless,
# the flashed image is not touched); that one line is left out, anything else is shown
if ! "$OBJCOPY" --strip-debug "$ELF" "$nodebug" 2> >(grep -v "section .ext_ram.dummy lma" >&2) ||
    ! all=$("$STRINGS" -a "$nodebug"); then
    echo "NETWORK GATE FAIL: could not read the strings of $ELF (OBJCOPY=$OBJCOPY STRINGS=$STRINGS)"
    exit 1
fi
hits=$(grep -E "$pattern" <<<"$all" || true)
if [ -n "$allow" ] && [ -n "$hits" ]; then
    hits=$(echo "$hits" | grep -vE -f <(echo "$allow") || true)
fi
if [ -n "$hits" ]; then
    echo "NETWORK GATE FAIL: unexpected URLs/hosts/IPs (review, then allowlist with reason):"
    echo "$hits" | sort -u | head -50
    rc=1
fi

# the symbols once: grep -q in a pipe ends it early, and with pipefail nm's SIGPIPE would count
# as "not found"
symbols=$("$NM" "$ELF")

# The radio part (phase 11): without PHY, RF calibration and coexistence code the chip cannot
# transmit at all. ROM entry points (type A, from the linker script) are in every ESP32-S3 and
# run only if code here calls them.
phy=$(grep -E ' [TtDdBbRrWwVv] (esp_phy_|phy_|register_chipv7_phy|rf_cal|coex_|esp_coex_|ieee80211|btdm|esp_rom_.*phy)' <<<"$symbols" || true)
if [ -n "$phy" ]; then
    echo "RADIO GATE FAIL: radio (PHY/RF/coexistence) code is linked:"
    echo "$phy" | head -20
    rc=1
fi

# The microphone (phase 11): all three locks, each checked on what is built. The voice trial
# (ADR 0029) switches it on, in a developer build only; then the locks are not required
voice=""
if grep -qx 'CONFIG_KUBOLI_MICROPHONE=y' "$SDKCONFIG" && grep -qx 'CONFIG_KUBOLI_DEV_COMMANDS=y' "$SDKCONFIG"; then
    voice=", VOICE TRIAL: microphone on, not for a child's device"
else
    if ! grep -qx '# CONFIG_KUBOLI_MICROPHONE is not set' "$SDKCONFIG"; then
        echo "MICROPHONE GATE FAIL: CONFIG_KUBOLI_MICROPHONE is not switched off in $SDKCONFIG"
        rc=1
    fi
    if ! grep -qE ' [Tt] __wrap_i2s_channel_read$' <<<"$symbols"; then
        echo "MICROPHONE GATE FAIL: reading from I2S is not blocked (__wrap_i2s_channel_read missing)"
        rc=1
    fi
    if grep -qE ' [A-Za-z] i2s_channel_read$' <<<"$symbols"; then
        echo "MICROPHONE GATE FAIL: the real I2S read is linked (with the lock nothing calls it)"
        rc=1
    fi
    mic=$(grep -E ' [A-Za-z] es7210_' <<<"$symbols" || true)
    if [ -n "$mic" ]; then
        echo "MICROPHONE GATE FAIL: the microphone ADC driver (ES7210) is linked:"
        echo "$mic" | head -20
        rc=1
    fi
fi

# Developer USB commands (finding B4, phase 11): off in a normal build, and then not compiled
# (measure_start stands for them); tools/build.sh --dev switches them on
dev=""
if grep -qx '# CONFIG_KUBOLI_DEV_COMMANDS is not set' "$SDKCONFIG"; then
    # plat_toggle_power_save stands for the admin page (user, 2026-11-06: developer builds only)
    if grep -qE ' [A-Za-z] (measure_start|plat_toggle_power_save)$' <<<"$symbols"; then
        echo "DEV COMMAND GATE FAIL: developer commands or the admin page are compiled although switched off"
        rc=1
    fi
elif grep -qx 'CONFIG_KUBOLI_DEV_COMMANDS=y' "$SDKCONFIG"; then
    dev=", DEVELOPER BUILD: USB test commands on, not for a child's device"
else
    echo "DEV COMMAND GATE FAIL: CONFIG_KUBOLI_DEV_COMMANDS is missing in $SDKCONFIG"
    rc=1
fi

# Facts for the README checklist (tools/readme-facts.py): what this build was checked to be
if [ "$rc" -eq 0 ]; then
    echo "FACT radio=off"
    echo "FACT addresses=none"
    echo "FACT microphone=$([ -n "$voice" ] && echo on || echo locked)"
    echo "FACT dev-commands=$([ -n "$dev" ] && echo on || echo off)"
    ssp=$(sed -n 's/^CONFIG_COMPILER_STACK_CHECK_MODE_\([A-Z]*\)=y$/\1/p' "$SDKCONFIG" | tr 'A-Z' 'a-z')
    echo "FACT stack-protector=${ssp:-none}"
    # every file on the TF card the firmware names (a path is a string literal); a path made from
    # a name found on the card ("/sdcard/%s", the update lists *.BIN) shows as the extensions it
    # looks for, "*" without any
    tf=$({
        grep -oE '^/sdcard/[A-Za-z0-9_.-]+$' <<<"$all" | sed 's#^/sdcard/##'
        if grep -qxF '/sdcard/%s' <<<"$all"; then
            # from the constant data only: machine code can spell ".GPI" by chance (2026-11-06)
            ext=$("$OBJCOPY" -O binary --only-section='*rodata*' "$nodebug" "$rodata" &&
                "$STRINGS" -a "$rodata" | grep -xE '\.[A-Z0-9]{3}' | sed 's/^/*/')
            echo "${ext:-*}"
        fi
    } | LC_ALL=C sort -u | paste -sd, -)
    echo "FACT tf-files=${tf:-none}"
fi
[ "$rc" -eq 0 ] && echo "network gate: OK (no radio, no network, microphone $([ -n "$voice" ] && echo on || echo locked)$dev$voice)"
exit "$rc"
