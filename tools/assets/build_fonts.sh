#!/usr/bin/env bash
# Builds the UI fonts (ADR 0017): Montserrat Medium + the LVGL symbols, with Latin-1 (umlauts).
# Sources: the font files that ship with LVGL (scripts/generators/built_in_font since 9.6,
# scripts/built_in_font before), checked by SHA-256.
# Converter: lv_font_conv 1.5.3 (tools/assets/fonts/package-lock.json) in a pinned Node image.
#
#   tools/assets/build_fonts.sh LVGL_SRC_DIR           write firmware/components/ui/assets/
#   tools/assets/build_fonts.sh LVGL_SRC_DIR --check   fail if the checked-in files differ
set -euo pipefail

NODE_IMAGE="node:22.23.4-alpine@sha256:0e1754758c2df4cfa3e68d59e2e1b7374bb7fd9ea6328eaaacf15cc934af8202"
SIZES="14 24"
# ASCII, Latin-1 (umlauts, sharp s), German quotes, dashes, ellipsis, bullet, euro sign
RANGE="0x20-0x7E,0xA0-0xFF,0x2013,0x2014,0x2018,0x2019,0x201A,0x201C,0x201D,0x201E,0x2022,0x2026,0x20AC"
# LV_SYMBOL_* code points, as in LVGL's built_in_font_gen.py (unchanged from 9.5.0 to 9.6.0)
SYMBOLS="61441,61448,61451,61452,61453,61457,61459,61461,61465,61468,61473,61478,61479,61480,61502,61507,61512,61515,61516,61517,61521,61522,61523,61524,61543,61544,61550,61552,61553,61556,61559,61560,61561,61563,61587,61589,61636,61637,61639,61641,61664,61671,61674,61683,61724,61732,61787,61931,62016,62017,62018,62019,62020,62087,62099,62212,62189,62810,63426,63650"

lvgl="$(cd "${1:?usage: build_fonts.sh LVGL_SRC_DIR [--check]}" && pwd)" # docker -v needs absolute
mode="${2:-write}"
root="$(cd "$(dirname "$0")/../.." && pwd)"
src="$lvgl/scripts/generators/built_in_font"
[ -d "$src" ] || src="$lvgl/scripts/built_in_font" # LVGL 9.5 and older
out="$root/firmware/components/ui/assets"

sha256sum --check --quiet - <<EOF
421f26b23e2be6b98373d32acd3cb2897b154d4bf0a77d26534ce476e4cbed53  $src/Montserrat-Medium.ttf
f4e42f6cd69e5dbdcccc0f2f5be136cebde0e427641e45403bf9173a92da95f4  $src/FontAwesome5-Solid+Brands+Regular.woff
EOF

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cp "$root/tools/assets/fonts/package.json" "$root/tools/assets/fonts/package-lock.json" "$work/"

cmds="npm ci --ignore-scripts --no-audit --no-fund --loglevel=error"
for s in $SIZES; do
    cmds="$cmds && npx lv_font_conv --no-compress --no-prefilter --bpp 4 --size $s \
--font /fonts/Montserrat-Medium.ttf -r $RANGE \
--font /fonts/FontAwesome5-Solid+Brands+Regular.woff -r $SYMBOLS \
--format lvgl --force-fast-kern-format --lv-font-name kuboli_font_$s -o /w/kuboli_font_$s.c"
done
docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -e npm_config_update_notifier=false -v "$work":/w -v "$src":/fonts:ro -w /w \
    "$NODE_IMAGE" sh -c "$cmds"

status=0
for s in $SIZES; do
    f="kuboli_font_$s.c"
    if [ "$mode" = "--check" ]; then
        if ! cmp -s "$work/$f" "$out/$f"; then
            echo "differs: $out/$f (run tools/assets/build_fonts.sh)" >&2
            status=1
        fi
    else
        cp "$work/$f" "$out/$f"
        echo "wrote $out/$f"
    fi
done
exit $status
