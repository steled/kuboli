# ADR 0011: Toolchain and CI

Status: accepted (2026-10-09)

## Context
Builds have to be identical and reproducible locally and in the CI (working rule 6).

## Options
- GitHub job containers with the IDF image
- `docker run` with the same script locally and in the CI
- An own Dockerfile

## Decision
`tools/build.sh` starts the official image `espressif/idf` by digest (v5.5.5) and runs `tools/container-build.sh` in it. The CI calls the same script. No own Dockerfile. Updates through Renovate (instead of Dependabot, as in the other repositories). Gitleaks runs as a binary with a checked SHA-256; `gh release create` replaces a third-party release action. The SBOM vulnerability check only reports at first.

## Consequences
- A local build needs Docker (missing on the first development machine; installed later, [toolchain.md](../toolchain.md)).
- `esp-idf-sbom` and the apt packages in the CI are not hashed. The vulnerability policy was to be set after the first real run.

**Amendment 2026-10-20:** lock file `firmware/dependencies.lock`: after the build the CI checks that it matches the manifests (`git diff --exit-code`). For Renovate PRs the workflow "Lockfile" regenerates it in the pinned IDF container (`tools/update-lockfile.sh`) and commits as the Renovate bot (token `RENOVATE_TOKEN`, only on this repository's `renovate/*` branches). The firmware job removes unused runner tools before the build, because the unpacked IDF image takes ~15 GB.

**Amendment 2026-10-20 (runner minutes):** the repository is private and uses the free Actions minutes. Measured: a full CI run ~23 min (firmware ~10–11, simulator 3–4, fuzzing 3, pre-commit 2, the rest ~1 each), the lock file workflow ~7 min. Therefore: filters per job in the job `changes` (changes to the CI itself, tags and manual runs start everything), `concurrency` cancelling older runs, and pushes are bundled instead of pushing after every fix.

**Amendment 2026-10-21:** pushes and PRs that only change Markdown files or `docs/` start no CI run (`paths-ignore`); whitespace and secrets are checked by the local pre-commit hook before every commit. If a push contains other files too, the CI runs as usual; tags always run.

**Amendment 2026-11-01 (bundling Renovate):** thanks to the local pre-check (ADR 0019 step 10) our pushes cost only ~4 runner minutes. Full runs (~25 min) came mainly from Renovate: the weekly run opened a PR per update, each with a full CI run (three in one day). Now all small updates (minor, patch, digests) of a run land in one PR "weekly dependencies" (user: "combine them if possible"). ESP-IDF and LVGL stay separate PRs, because they need a test on the board. Release tags still build everything in the runner.
