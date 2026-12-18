# shellcheck shell=bash
# What each CI job depends on (ADR 0019, step 10), shared by the CI's "changes" job and
# tools/test-all.sh. Sourced, not run.
#
#   ci_jobs                 the jobs that a local run can stand in for
#   ci_filter JOB           regex of the paths the job depends on
#   ci_input_hash JOB [REV] hash over exactly those files at REV (default HEAD)
#
# The pipeline itself (CI workflow, this file, test-all.sh, pre-commit and clang-format
# configs) belongs to every job: changing it invalidates every local result.

ci_jobs="host-tests fuzz static-analysis firmware simulator"

CI_PIPELINE='^\.github/workflows/ci\.yml$|^tools/ci-inputs\.sh$|^tools/test-all\.sh$|^\.pre-commit-config\.yaml$|^\.clang-format$'

ci_filter() {
    case "$1" in
    firmware) echo '^firmware/|^tools/(build|container-build|network-gate|radio-check|size-budget|update-lockfile)\.sh$|^tools/radio-baseline\.txt$|^tools/check-partitions\.py$|^tools/idf-image\.env$|^tools/firmware-facts\.txt$' ;;
    simulator) echo '^firmware/components/(ui|pet_core|timeutil|minigame|fwupdate|texts)/|^firmware/components/[^/]+/idf_component\.yml$|^simulator/|^assets/|^tools/assets/|^tools/check-lvgl-pins\.sh$' ;;
    host-tests) echo '^firmware/components/(pet_core|storage|gesture|timeutil|minigame|selftest|fwupdate|texts)/|^firmware/components/ui/[^/]+\.c$|^firmware/main/update\.c$|^tests/|^tools/pet_sim/|^tools/(next-version|check-commit-msg|release-notes|check-fixtures|network-gate|radio-check)\.sh$|^tools/network-audit/wifi-capture\.sh$|^tools/radio-baseline\.txt$|^tools/network-gate-allowlist\.txt$|^tools/tests/|^tools/issue-check/|^tools/(readme-facts\.py|firmware-facts\.txt|selftest\.py|check-texts\.py|worktime\.py)$|^README(\.de)?\.md$' ;;
    fuzz) echo '^firmware/components/(storage|pet_core|timeutil)/|^tests/fuzz/|^tools/fuzz\.sh$' ;;
    static-analysis) echo '^firmware/|^tests/' ;;
    *) return 1 ;;
    esac
}

ci_input_hash() {
    local re
    re="$(ci_filter "$1")|$CI_PIPELINE" || return 1
    # path and blob id of every file the job depends on (the regex via ENVIRON: no escapes)
    git ls-tree -r --full-tree "${2:-HEAD}" |
        RE="$re" awk -F'\t' '$2 ~ ENVIRON["RE"] { split($1, m, " "); print $2 " " m[3] }' |
        sha256sum | cut -c1-16
}
