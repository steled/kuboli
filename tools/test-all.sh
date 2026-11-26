#!/usr/bin/env bash
# Runs every CI job locally with the same commands (ADR 0019, step 10), plus the 32-bit and the
# sanitizer simulator. On success it notes on the commit, per job, a hash over the files the job
# depends on (git notes, ref ci-local). The CI skips a job whose hash it finds there; push the
# note with the commit: tools/push.sh. Runner minutes are limited (free tier).
#
#   tools/test-all.sh [JOB...]    default: all of host-tests fuzz static-analysis firmware simulator
#
# Needs: Docker (firmware, fuzzing, cppcheck, fonts), cmake, ninja, gcc-multilib, python3-venv.
# The working tree must be clean: the result has to belong to the commit.
set -uo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
# shellcheck source=tools/ci-inputs.sh
source tools/ci-inputs.sh

if [[ -n "$(git status --porcelain)" ]]; then
    echo "The working tree is not clean: commit first, the local result must belong to HEAD."
    git status --short | head -20
    exit 2
fi

# cppcheck as on the runner (ubuntu-26.04), pinned
UBUNTU_RUNNER_IMAGE="ubuntu:26.04@sha256:6a06111c3b0a8600feadb270aec771dc239bf407b25625f93f44ab00e11f4d3c"
B="${KUBOLI_CI_DIR:-$HOME/.cache/kuboli-ci}"
mkdir -p "$B/logs"
head="$(git rev-parse HEAD)"
jobs=("$@")
[[ ${#jobs[@]} -gt 0 ]] || read -r -a jobs <<<"$ci_jobs"

job_host-tests() { tools/check-fixtures.sh && make -C tests test && tools/tests/test-release-tools.sh && tools/tests/test-network-gate.sh && tools/tests/test-radio-check.sh \
    && tools/tests/test-readme-facts.sh && tools/tests/test-selftest.sh && tools/tests/test-check-texts.sh && tools/tests/test-worktime.sh && tools/tests/test-build-sounds.sh && tools/readme-facts.py --check tools/firmware-facts.txt README.md README.de.md; }

job_fuzz() { tools/fuzz.sh 120; } # the CI's 120 s, in the pinned image (clang)

job_static-analysis() {
    docker run --rm -v "$root:/src:ro" -w /src "$UBUNTU_RUNNER_IMAGE" bash -euo pipefail -c '
      apt-get update -qq && apt-get install -y -qq --no-install-recommends cppcheck >/dev/null
      cppcheck --version
      cppcheck --std=c11 --enable=warning,performance,portability --inline-suppr \
        -i firmware/components/ui/assets \
        -i firmware/components/sounds/sounds_silly.c \
        --error-exitcode=1 firmware/components firmware/main tests'
}

job_firmware() {
    tools/build.sh && git diff --exit-code -- firmware/dependencies.lock
}

job_simulator() {
    local lvgl="$B/sim/_deps/lvgl-src"
    tools/check-lvgl-pins.sh &&
        cmake -S simulator -B "$B/sim" -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null &&
        cmake --build "$B/sim" >/dev/null &&
        "$B/sim/kuboli_sim" --test &&
        cmake -S simulator -B "$B/sim-m32" -G Ninja -DCMAKE_BUILD_TYPE=Release -DKUBOLI_SIM_M32=ON \
            -DFETCHCONTENT_SOURCE_DIR_LVGL="$lvgl" >/dev/null &&
        cmake --build "$B/sim-m32" >/dev/null &&
        "$B/sim-m32/kuboli_sim" --test &&
        "$B/sim-m32/kuboli_sim" --test --lang en --layout-only >/dev/null &&
        cmake -S simulator -B "$B/sim-asan" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DKUBOLI_SIM_ASAN=ON \
            -DFETCHCONTENT_SOURCE_DIR_LVGL="$lvgl" >/dev/null &&
        cmake --build "$B/sim-asan" >/dev/null &&
        "$B/sim-asan/kuboli_sim" --test --no-golden &&
        { [[ -x "$B/venv-assets/bin/python" ]] || python3 -m venv "$B/venv-assets"; } &&
        "$B/venv-assets/bin/pip" install --quiet -r tools/assets/requirements.txt &&
        "$B/venv-assets/bin/python" tools/assets/build_icons.py --check --lvgl "$lvgl" &&
        bash tools/assets/build_fonts.sh "$lvgl" --check
}

# all jobs at once, each with its own log
declare -A pid
for j in "${jobs[@]}"; do
    ci_filter "$j" >/dev/null || { echo "unknown job $j (jobs: $ci_jobs)"; exit 2; }
    ("job_$j" >"$B/logs/$j.log" 2>&1) &
    pid[$j]=$!
    echo "started $j (log: $B/logs/$j.log)"
done
start=$SECONDS
note=""
failed=0
for j in "${jobs[@]}"; do
    if wait "${pid[$j]}"; then
        echo "passed  $j"
        note+="$j $(ci_input_hash "$j" "$head")"$'\n'
    else
        echo "FAILED  $j: last lines of $B/logs/$j.log"
        tail -15 "$B/logs/$j.log" | sed 's/^/    /'
        failed=1
    fi
done
echo "($((SECONDS - start)) s)"

if [[ "$(git rev-parse HEAD)" != "$head" || -n "$(git status --porcelain)" ]]; then
    echo "HEAD or the tree changed while testing: no note written."
    exit 1
fi
if [[ -n "$note" ]]; then
    # keep the results of jobs not run this time, if they still match
    old="$(git notes --ref=ci-local show "$head" 2>/dev/null || true)"
    while read -r j h; do
        [[ -n "$j" ]] || continue
        grep -q "^$j " <<<"$note" || { [[ "$(ci_input_hash "$j" "$head")" == "$h" ]] && note+="$j $h"$'\n'; }
    done <<<"$old"
    git notes --ref=ci-local add -f -m "$note" "$head"
    echo "noted on $(git rev-parse --short "$head") (git notes --ref=ci-local show):"
    sed 's/^/    /' <<<"$note"
fi
exit "$failed"
