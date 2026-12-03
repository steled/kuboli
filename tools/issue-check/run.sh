#!/usr/bin/env bash
# Runs inside the container (ADR 0028): builds the simulator with the report's test and runs it.
set -uo pipefail
export HOME=/work
cp -r /src /work/src && cp /issue.c /work/src/simulator/tests/zz_issue.c || exit 4
cd /work || exit 4
if ! { cmake -S src/simulator -B b -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DFETCHCONTENT_SOURCE_DIR_LVGL=/lvgl && cmake --build b; } >build.log 2>&1; then
    grep -E 'error|Error' build.log | head -20
    exit 3
fi
timeout -k 5 120 b/kuboli_sim --test --no-golden -v -j 1 issue_scenario
