#!/usr/bin/env bash
# The simulator downloads LVGL as an archive (URL + SHA-256, simulator/CMakeLists.txt) that
# Renovate cannot update; the firmware pins LVGL in idf_component.yml. Fails when they differ,
# so a Renovate LVGL update cannot pass the CI until the simulator follows (docs/backlog.md).
set -euo pipefail
cd "$(dirname "$0")/.."
sim=$(sed -nE 's/^# LVGL v([0-9.]+) .*/\1/p' simulator/CMakeLists.txt | head -1)
status=0
for f in firmware/components/board/idf_component.yml firmware/components/ui/idf_component.yml; do
    fw=$(grep -A1 -E '^\s+lvgl/lvgl:' "$f" | grep -oE '==[0-9.]+' | head -1 | tr -d '=')
    if [ "$fw" != "$sim" ]; then
        echo "LVGL mismatch: $f pins $fw, simulator/CMakeLists.txt uses $sim" >&2
        status=1
    fi
done
[ "$status" -eq 0 ] && echo "LVGL pins match: $sim"
exit "$status"
