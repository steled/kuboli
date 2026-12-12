#!/usr/bin/env bash
# Tests for the binary audit (tools/network-gate.sh, ADR 0007, phase 11): small host ELFs with
# forbidden symbols and strings must fail it, a clean one with the microphone lock must pass.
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

# elf NAME C-SOURCE: a host ELF built from the source (with the microphone lock unless the source
# says NO_LOCK)
elf() {
    local lock='int __wrap_i2s_channel_read(void) { return -1; }'
    [[ "$2" == *NO_LOCK* ]] && lock=''
    printf '%s\n%s\nint main(void) { return 0; }\n' "$lock" "${2//NO_LOCK/}" >"$work/$1.c"
    gcc -O0 -o "$work/$1.elf" "$work/$1.c"
}

config() { # config NAME LINE [LINE2]: an sdkconfig with these lines (LINE2: developer commands,
    # default off)
    printf '# test\n%s\n%s\n' "$2" "${3:-# CONFIG_KUBOLI_DEV_COMMANDS is not set}" >"$work/$1.sdkconfig"
}

gate() { # gate ELF SDKCONFIG -> pass | fail
    "$tools/network-gate.sh" "$work/$1.elf" "$work/$2.sdkconfig" >"$work/out" 2>&1 && echo pass || echo fail
}

config off '# CONFIG_KUBOLI_MICROPHONE is not set'
config on 'CONFIG_KUBOLI_MICROPHONE=y'
config none '# nothing about the microphone'

elf clean 'int board_audio_init(void) { return 0; }'
check "clean firmware passes" pass "$(gate clean off)"

# network and radio (ADR 0007)
elf wifi 'void esp_wifi_init(void) {}'
check "Wi-Fi symbol fails" fail "$(gate wifi off)"
elf ble 'void esp_ble_gap_start_advertising(void) {}'
check "Bluetooth symbol fails" fail "$(gate ble off)"
elf lwip 'void lwip_socket(void) {}'
check "IP stack symbol fails" fail "$(gate lwip off)"
elf url 'const char *u = "https://example.com/upload"; int use(void) { return u[0]; }'
check "unknown URL fails" fail "$(gate url off)"
elf ip 'const char *u = "10.0.0.17"; int use(void) { return u[0]; }'
check "IP address fails" fail "$(gate ip off)"
elf allowed 'const char *u = "https://docs.espressif.com/x"; int use(void) { return u[0]; }'
check "allowlisted URL passes" pass "$(gate allowed off)"

# the radio part (PHY, RF calibration, coexistence): without it the chip cannot transmit; ROM
# entry points (absolute symbols from the linker script) are in every ESP32-S3 and allowed
elf phy 'void esp_phy_enable(void) {}'
check "radio PHY code fails" fail "$(gate phy off)"
elf coex 'void coex_init(void) {}'
check "radio coexistence code fails" fail "$(gate coex off)"
printf 'int main(void) { return 0; }\nint __wrap_i2s_channel_read(void) { return -1; }\n' >"$work/rom.c"
gcc -O0 -o "$work/rom.elf" "$work/rom.c" -Wl,--defsym=btdm_controller_rom_data_init=0x40002ab4 \
    -Wl,--defsym=phy_get_romfunc_addr=0x40001234
check "ROM entry points pass" pass "$(gate rom off)"

# microphone (phase 11): off in the configuration, reading blocked, no ES7210 driver
check "microphone switched on fails" fail "$(gate clean on)"
check "configuration without the switch fails" fail "$(gate clean none)"
elf nolock 'NO_LOCK int board_audio_init(void) { return 0; }'
check "missing read lock fails" fail "$(gate nolock off)"
elf es7210 'void es7210_codec_new(void) {}'
check "ES7210 driver fails" fail "$(gate es7210 off)"
elf realread 'int i2s_channel_read(void) { return 0; }'
check "the real I2S read linked fails" fail "$(gate realread off)"

# a tool that fails must not let the URL scan pass silently
out=$(OBJCOPY=false "$tools/network-gate.sh" "$work/url.elf" "$work/off.sdkconfig" >/dev/null 2>&1 && echo pass || echo fail)
check "failing objcopy fails" fail "$out"
out=$(OBJCOPY=false "$tools/network-gate.sh" "$work/clean.elf" "$work/off.sdkconfig" >/dev/null 2>&1 && echo pass || echo fail)
check "failing objcopy fails a clean one too" fail "$out"

# the voice trial (ADR 0029): the microphone may be on only in a developer build; there the
# reading lock and the ES7210 ban are not required, every other build keeps all three locks
config voicedev 'CONFIG_KUBOLI_MICROPHONE=y' 'CONFIG_KUBOLI_DEV_COMMANDS=y'
config voicerel 'CONFIG_KUBOLI_MICROPHONE=y' '# CONFIG_KUBOLI_DEV_COMMANDS is not set'
elf voice 'NO_LOCK int i2s_channel_read(void) { return 0; } void es7210_codec_new(void) {} int use(void) { return i2s_channel_read(); }'
check "voice trial: microphone in a developer build passes" pass "$(gate voice voicedev)"
check "voice trial: microphone in a normal build fails" fail "$(gate voice voicerel)"
check "voice trial: microphone on in a normal build fails even with the locks" fail "$(gate clean voicerel)"
check "voice trial: the ES7210 in a normal build still fails" fail "$(gate voice off)"
"$tools/network-gate.sh" "$work/voice.elf" "$work/voicedev.sdkconfig" >"$work/out" 2>&1 || true
check "voice trial: the gate says so" 1 "$(grep -c 'VOICE TRIAL' "$work/out")"
check "voice trial: the facts say the microphone is on" 1 "$(grep -cx 'FACT microphone=on' "$work/out")"

# developer USB commands (finding B4, phase 11): off in a normal build and then not compiled
config devon '# CONFIG_KUBOLI_MICROPHONE is not set' 'CONFIG_KUBOLI_DEV_COMMANDS=y'
config devnone '# CONFIG_KUBOLI_MICROPHONE is not set' '# nothing about developer commands'
elf measure 'void measure_start(void) {}'
check "developer build with measurement passes" pass "$(gate measure devon)"
check "measurement compiled although off fails" fail "$(gate measure off)"
check "configuration without the developer switch fails" fail "$(gate clean devnone)"
# the admin page (user, 2026-11-06): only in a developer build, its board functions not compiled
# in a release
elf admin 'void plat_toggle_power_save(void) {}'
check "admin page compiled although off fails" fail "$(gate admin off)"
check "developer build with the admin page passes" pass "$(gate admin devon)"

# the facts for the README checklist
config ssp '# CONFIG_KUBOLI_MICROPHONE is not set' '# CONFIG_KUBOLI_DEV_COMMANDS is not set
CONFIG_COMPILER_STACK_CHECK_MODE_STRONG=y'
"$tools/network-gate.sh" "$work/clean.elf" "$work/ssp.sdkconfig" >"$work/out" 2>&1 || true
check "facts of a clean build" "radio=off addresses=none microphone=locked dev-commands=off stack-protector=strong tf-files=none" \
    "$(sed -n 's/^FACT //p' "$work/out" | tr '\n' ' ' | sed 's/ $//')"
"$tools/network-gate.sh" "$work/measure.elf" "$work/devon.sdkconfig" >"$work/out" 2>&1 || true
check "facts of a developer build" "dev-commands=on stack-protector=none" \
    "$(sed -n 's/^FACT \(dev-commands\|stack-protector\)/\1/p' "$work/out" | tr '\n' ' ' | sed 's/ $//')"
"$tools/network-gate.sh" "$work/wifi.elf" "$work/off.sdkconfig" >"$work/out" 2>&1 || true
check "no facts when the gate fails" 0 "$(grep -c '^FACT' "$work/out" || true)"
# the files on the TF card: every path under the mount point named in the firmware
elf tf 'const char *a = "/sdcard/KUBOPWR.CSV", *b = "/sdcard"; int use(void) { return a[0] + b[0]; }'
"$tools/network-gate.sh" "$work/tf.elf" "$work/off.sdkconfig" >"$work/out" 2>&1 || true
check "TF card: the battery log" "tf-files=KUBOPWR.CSV" "$(sed -n 's/^FACT \(tf-files\)/\1/p' "$work/out")"
elf tf2 'const char *a = "/sdcard/KUBOPWR.CSV", *b = "/sdcard/PHOTO.JPG"; int use(void) { return a[0] + b[0]; }'
"$tools/network-gate.sh" "$work/tf2.elf" "$work/off.sdkconfig" >"$work/out" 2>&1 || true
check "TF card: every file listed" "tf-files=KUBOPWR.CSV,PHOTO.JPG" "$(sed -n 's/^FACT \(tf-files\)/\1/p' "$work/out")"
# a path made from a name found on the card (the update from the TF card lists *.BIN): the
# extensions it looks for are listed, without any it could be every file (found 2026-11-02: the
# README still said "only the battery log")
elf tf3 'const char *a = "/sdcard/KUBOPWR.CSV", *b = "/sdcard/%s", *c = ".BIN"; int use(void) { return a[0] + b[0] + c[0]; }'
"$tools/network-gate.sh" "$work/tf3.elf" "$work/off.sdkconfig" >"$work/out" 2>&1 || true
check "TF card: names from the card, by extension" "tf-files=*.BIN,KUBOPWR.CSV" "$(sed -n 's/^FACT \(tf-files\)/\1/p' "$work/out")"
elf tf4 'const char *b = "/sdcard/%s"; int use(void) { return b[0]; }'
"$tools/network-gate.sh" "$work/tf4.elf" "$work/off.sdkconfig" >"$work/out" 2>&1 || true
check "TF card: names from the card, any file" "tf-files=*" "$(sed -n 's/^FACT \(tf-files\)/\1/p' "$work/out")"
# machine code can spell an extension by chance (found 2026-11-06: ".GPI" in .flash.text): only
# constant data counts
elf tf5 'const char *a = "/sdcard/KUBOPWR.CSV", *b = "/sdcard/%s", *c = ".BIN"; int use(void) { return a[0] + b[0] + c[0]; }
__asm__(".text\n.byte 0\n.ascii \".GPI\"\n.byte 0\n");'
"$tools/network-gate.sh" "$work/tf5.elf" "$work/off.sdkconfig" >"$work/out" 2>&1 || true
check "TF card: an extension in machine code does not count" "tf-files=*.BIN,KUBOPWR.CSV" "$(sed -n 's/^FACT \(tf-files\)/\1/p' "$work/out")"

echo "$fails failed"
[[ $fails -eq 0 ]]
