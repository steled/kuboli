#!/usr/bin/env bash
# Shows which simulator screenshots changed against a reference commit (ADR 0019, step 7):
# renders both, and writes old | new | difference (changed pixels red) for every screenshot that
# differs. Confirm the new look afterwards with: kuboli_sim --test --update-golden
#   tools/sim-golden-diff.sh [REF] [OUT]     REF: default HEAD, OUT: default /tmp/kuboli-golden-diff
# Env: BUILD (current simulator build, default ~/kuboli-sim-build), PY (Python with Pillow, default
# ~/.venvs/kuboli-assets/bin/python from tools/assets/requirements.txt).
set -euo pipefail
REF="${1:-HEAD}"
OUT="${2:-/tmp/kuboli-golden-diff}"
BUILD="${BUILD:-$HOME/kuboli-sim-build}"
PY="${PY:-$HOME/.venvs/kuboli-assets/bin/python}"
ROOT="$(git rev-parse --show-toplevel)"

work="$(mktemp -d)"
trap 'git -C "$ROOT" worktree remove --force "$work/ref" >/dev/null 2>&1 || true; rm -rf "$work"' EXIT

echo "current tree ..."
cmake --build "$BUILD" >/dev/null
"$BUILD/kuboli_sim" --test --no-golden --out "$work/new" >/dev/null || true

echo "reference $REF ..."
git -C "$ROOT" worktree add --detach "$work/ref" "$REF" >/dev/null 2>&1
cmake -S "$work/ref/simulator" -B "$work/ref-build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DFETCHCONTENT_SOURCE_DIR_LVGL="$BUILD/_deps/lvgl-src" >/dev/null
cmake --build "$work/ref-build" >/dev/null
if grep -q sim_run_tests "$work/ref/simulator/main.c"; then # has the test runner
    # without --no-golden: older runners took it for a test name; their own check only sets rc
    "$work/ref-build/kuboli_sim" --test --out "$work/old" >/dev/null || true
else # before the test runner (ADR 0019): the old scene mode
    mkdir -p "$work/old"
    timeout 600 "$work/ref-build/kuboli_sim" --scenes "$work/old" >/dev/null || true
fi

rm -rf "$OUT" && mkdir -p "$OUT"
"$PY" - "$work/old" "$work/new" "$OUT" <<'EOF'
import sys
from pathlib import Path
from PIL import Image, ImageChops

old, new, out = (Path(p) for p in sys.argv[1:4])
names = sorted({p.name for p in old.glob("*.png")} | {p.name for p in new.glob("*.png")})
changed = added = removed = 0
for n in names:
    a, b = old / n, new / n
    if not a.exists():
        added += 1
        print(f"new      {n}")
        continue
    if not b.exists():
        removed += 1
        print(f"removed  {n}")
        continue
    ia, ib = Image.open(a).convert("RGB"), Image.open(b).convert("RGB")
    diff = ImageChops.difference(ia, ib)
    box = diff.getbbox()
    if box is None:
        continue
    changed += 1
    mask = diff.convert("L").point(lambda v: 255 if v else 0)
    marked = Image.composite(Image.new("RGB", ib.size, (255, 0, 0)), ib.point(lambda v: v // 3), mask)
    sheet = Image.new("RGB", (ia.width * 3 + 20, ia.height), (40, 40, 40))
    sheet.paste(ia, (0, 0))
    sheet.paste(ib, (ia.width + 10, 0))
    sheet.paste(marked, (2 * ia.width + 20, 0))
    sheet.save(out / n)
    pixels = sum(1 for v in mask.getdata() if v)
    print(f"changed  {n}  ({pixels} px in {box})")
print(f"{changed} changed, {added} new, {removed} removed -> {out}")
EOF
