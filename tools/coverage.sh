#!/usr/bin/env bash
# Which lines of the firmware's hardware-independent code the tests reach (ADR 0019, step 11):
# the simulator tests for ui, pet_core and timeutil, the host tests for pet_core, storage,
# gesture and timeutil. Writes per file the lines never run into OUT/<file>.uncovered.
#
#   tools/coverage.sh [OUT]     default ~/.cache/kuboli-ci/coverage
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
B="${KUBOLI_CI_DIR:-$HOME/.cache/kuboli-ci}"
OUT="${1:-$B/coverage}"
lvgl="$B/sim/_deps/lvgl-src"
[[ -d "$lvgl" ]] || lvgl="$HOME/kuboli-sim-build/_deps/lvgl-src"

echo "simulator tests with gcov ..."
cmake -S simulator -B "$B/sim-cov" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DKUBOLI_SIM_COVERAGE=ON \
    -DFETCHCONTENT_SOURCE_DIR_LVGL="$lvgl" >/dev/null
cmake --build "$B/sim-cov" >/dev/null
find "$B/sim-cov" -name '*.gcda' -delete
"$B/sim-cov/kuboli_sim" --test --no-golden | tail -1

echo "host tests with gcov ..."
make -C tests coverage >/dev/null

rm -rf "$OUT" && mkdir -p "$OUT"
obj="$B/sim-cov/CMakeFiles/kuboli_sim.dir$root/firmware/components"
summary() { # GCOV-FILE LABEL: share of lines run; the never-run lines into LABEL.uncovered
    awk -v src="$2" -F: '
        /^ *-:/ { next }
        { total++ }
        $1 ~ /#####/ { miss++; print $2 ": " $0 > out }
        END { printf "  %-40s %5.1f %% of %4d lines, %4d never run\n", src, total ? 100 * (total - miss) / total : 0, total, miss }
    ' out="$OUT/$(basename "$2").uncovered" "$1"
}
report() { # GCDA LABEL [DIR]: gcov from DIR (relative source paths), to stdout (-t)
    local g="$OUT/$(basename "$2").gcov"
    (cd "${3:-$root}" && gcov -t "$1" 2>/dev/null) | awk -v s="$(basename "$2")" '
        /^ *-: *0:Source:/ { keep = index($0, s) > 0 } keep' >"$g" || true
    if [[ -s "$g" ]]; then summary "$g" "$2"; else printf '  %-40s no data\n' "$2"; fi
}
echo "simulator tests:"
for f in ui/ui.c ui/ui_kuboli.c ui/ui_parents.c ui/ui_kids.c ui/ui_pin.c ui/ui_games.c minigame/hide.c minigame/ball.c minigame/catch.c timeutil/timeutil.c pet_core/pet_core.c; do
    report "$obj/$f.gcda" "firmware/components/$f"
done
echo "host tests:"
for f in pet_core/pet_core.c storage/save.c storage/storage.c gesture/gesture_shake.c timeutil/timeutil.c minigame/hide.c minigame/ball.c minigame/catch.c; do
    n="$(basename "$f" .c)"
    OUT_SAVE="$OUT"; OUT="$OUT/host"; mkdir -p "$OUT"
    report "$root/tests/build/cov/test_cov-$n.gcda" "firmware/components/$f" "$root/tests"
    OUT="$OUT_SAVE"
done
echo "never run: $OUT/*.uncovered, $OUT/host/*.uncovered"
