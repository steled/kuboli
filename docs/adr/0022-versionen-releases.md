# ADR 0022: Versions and releases

Status: accepted (2026-10-24)

## Context
- The user (2026-10-24): "We should add SemVer commits and builds", after the model of [steled/shopping-list](https://github.com/steled/shopping-list).
- There are three building blocks there:
  - commitlint checks Conventional Commits.
  - `auto-release` computes the next version from the commits since the last tag on every push to `main` and sets the tag.
  - `release` builds the artefacts and writes the release notes, grouped by commit type.
- Kuboli is different:
  - The firmware goes onto a device by cable or card ([ADR 0021](0021-updates.md)), not automatically onto a server.
  - Runner minutes are scarce ([ADR 0011](0011-toolchain-ci.md)); a full CI run costs about 23 minutes.
  - Commits already follow Conventional Commits ([CONTRIBUTING.md](../../CONTRIBUTING.md) rule 4).

## Decision (user, 2026-10-24)
- **Release deliberately, when we ship,** not on every push.
- **The CI builds the release on the tag push.** Ordinary pushes build no release; the release job only runs for `refs/tags/v*`.

## Implementation
- **Version rule** (`tools/next-version.sh`, like `auto-release` in shopping-list):
  - `feat` → minor.
  - `fix` and `perf` → patch.
  - `!` or `BREAKING CHANGE` → major. Before 1.0.0 only the minor version goes up then; we set 1.0.0 by hand with release 1.0 (phase plan).
  - Only commits that change `firmware/` count. Documentation, tests and tools alone make no release.
- **Commit check** (`tools/check-commit-msg.sh`, `commit-msg` hook in pre-commit):
  - Types as in shopping-list's `commitlint.config.js`.
  - Subject at most 100 characters, body after a blank line.
  - Messages git creates itself (`fixup!`, `Revert "…"`, `Merge …`) are allowed.
  - Locally instead of in the CI: no Node, no runner minutes. Set up with `pre-commit install --hook-type commit-msg`.
- **Release** (`tools/release.sh [vX.Y.Z]`):
  1. A clean state on `main`; the version from the rule or by hand.
  2. CHANGELOG: `[Unreleased]` becomes `[X.Y.Z] - date`.
  3. Freeze the version's sample save game and add it to the test ([ADR 0021](0021-updates.md)).
  4. One commit `chore(release): vX.Y.Z`.
  5. `tools/test-all.sh`, then the tag.
  6. Build afresh and check that the firmware carries the version. ESP-IDF reads the version only when configuring.
  7. Pushed only after asking: `tools/push.sh`, then the tag.
  8. After the CI's release run: `tools/verify-release.sh vX.Y.Z` compares the local build with the GitHub release's `SHA256SUMS`. If `firmware/build` already holds a newer state, build the tag in a **fresh clone** (`git clone`, `git checkout vX.Y.Z`, `tools/build.sh`), not in a git worktree: its `.git` points into the main repository, which the build container cannot see, and the firmware would get the version "1" (2026-11-05).
- **Bit-identical builds** (2026-11-03, when closing phase 11): `CONFIG_APP_REPRODUCIBLE_BUILD` takes date, time and paths out of the app; `SOURCE_DATE_EPOCH` (the commit time) fixes `__DATE__`/`__TIME__`, which `main.c` uses as the clock's fallback. So the local build and the CI's are the same, and the firmware on a device can be checked against the GitHub release. Before (up to v0.11.1) they differed in 71 bytes of build time. New settings in `sdkconfig.defaults` do not reach an existing local `sdkconfig` otherwise; so `tools/container-build.sh` regenerates it when the defaults are newer.
- **Release notes** (`tools/release-notes.sh`): grouped into breaking changes, features, bug fixes and maintenance, as in shopping-list. The CI writes them into the GitHub release.
- **Artefacts:** besides the `.bin` files they now also hold `ota_data_initial.bin` and `flash_args`. Since the two app slots they are needed for a complete flash.
- **Tests** (`tools/tests/test-release-tools.sh`, in the host test job): a throw-away repository with fixed commits checks:
  - the version rule, i.e. patch, minor, major, before and after 1.0, documentation only, tests only;
  - good and bad commit messages;
  - the groups of the release notes;
  - `verify-release.sh`: the same build, a different app, a different bootloader, a missing file.

## Consequences
- Every version on a device has a tag, a CHANGELOG section and a frozen save game.
- A release costs a full CI run, but only when we ship.
