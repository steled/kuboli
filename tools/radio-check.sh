#!/usr/bin/env bash
# Does the radio test on the running device (B6, tools/network-audit) still hold for this build?
# The network gate proves on every build that no radio code is linked; the device test showed once
# that this means no radio in the air. That holds as long as nothing outside our app changes that
# could transmit: the bootloader, ESP-IDF, and the gate's own radio rules. Compared with
# tools/radio-baseline.txt, written when the device test was done. A change is a note to repeat
# the test, not a failure (an ESP-IDF update must not be blocked by it).
#   tools/radio-check.sh BUILD_DIR [BASELINE]                    compare
#   tools/radio-check.sh BUILD_DIR [BASELINE] --record vX.Y.Z DATE   after a passed device test
# Env: GATE (default tools/network-gate.sh), IDF_ENV (default tools/idf-image.env).
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="${1:?usage: radio-check.sh BUILD_DIR [BASELINE] [--record vX.Y.Z DATE]}"
base="${2:-$root/tools/radio-baseline.txt}"
gate="${GATE:-$root/tools/network-gate.sh}"
idf_env="${IDF_ENV:-$root/tools/idf-image.env}"

boot="$build/bootloader/bootloader.bin"
have_boot="$([[ -f "$boot" ]] && sha256sum "$boot" | cut -d' ' -f1 || echo missing)"
have_idf="$(grep '^IDF_IMAGE=' "$idf_env" | cut -d= -f2-)"
# only the gate's radio rules: the forbidden symbols and the radio part (PHY/RF/coexistence)
have_rules="$(grep -E "^forbidden=|^phy=\\$\\(grep" "$gate" | sha256sum | cut -d' ' -f1)"

if [[ "${3:-}" == --record ]]; then
    {
        echo "# The radio test on the device (B6) passed with this build; tools/radio-check.sh"
        echo "# compares every build with it. Written with --record after a passed test."
        echo "tested=${4:?version} ${5:?date}"
        echo "bootloader=$have_boot"
        echo "esp-idf=$have_idf"
        echo "gate-rules=$have_rules"
    } >"$base"
    echo "radio-check: baseline recorded for ${4} (${5})"
    exit 0
fi

want() { grep "^$1=" "$base" | cut -d= -f2-; }
changed=()
[[ "$have_boot" == "$(want bootloader)" ]] || changed+=(bootloader)
[[ "$have_idf" == "$(want esp-idf)" ]] || changed+=(esp-idf)
[[ "$have_rules" == "$(want gate-rules)" ]] || changed+=(gate-rules)
tested="$(want tested)"
if [[ ${#changed[@]} -eq 0 ]]; then
    echo "radio-check: same as the device test of $tested (bootloader, ESP-IDF, gate rules)"
else
    msg="radio-check: CHANGED ${changed[*]} since the device test of $tested: repeat the radio test (tools/network-audit/README.md)"
    echo "$msg"
    [[ -n "${GITHUB_ACTIONS:-}" ]] && echo "::warning::$msg"
fi
exit 0
