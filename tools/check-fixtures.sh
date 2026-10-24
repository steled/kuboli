#!/usr/bin/env bash
# Every frozen sample save the test expects (tests/test_save.c, ADR 0021) must be in git: a file
# that is only on this disk (e.g. ignored as *.bin) passes locally but fails in the CI.
set -euo pipefail
cd "$(dirname "$0")/.."
missing=0
while IFS= read -r f; do
    if ! git ls-files --error-unmatch "tests/$f" >/dev/null 2>&1; then
        echo "check-fixtures: tests/$f is not in git"
        missing=1
    fi
done < <(sed -n '/k_fixtures\[\] = {/,/};/p' tests/test_save.c | grep -o '"fixtures/[^"]*"' | tr -d '"')
exit $missing
