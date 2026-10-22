#!/usr/bin/env bash
# Pushes main together with the local test results (git notes, ref ci-local, written by
# tools/test-all.sh) in one atomic push, so the CI finds them when it starts (ADR 0019, step 10).
set -euo pipefail
cd "$(dirname "$0")/.."
# shellcheck source=tools/ci-inputs.sh
source tools/ci-inputs.sh
if note="$(git notes --ref=ci-local show HEAD 2>/dev/null)"; then
    echo "local results for $(git rev-parse --short HEAD):"
    for j in $ci_jobs; do
        if grep -qx "$j $(ci_input_hash "$j")" <<<"$note"; then
            echo "    $j: passed locally, the CI skips it"
        else
            echo "    $j: runs in the CI if its files changed"
        fi
    done
    git push --atomic origin HEAD:main refs/notes/ci-local
else
    echo "no local results for HEAD (tools/test-all.sh): the CI runs every affected job"
    git push origin HEAD:main
fi
