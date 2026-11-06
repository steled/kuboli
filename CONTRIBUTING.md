# Contributing

Kuboli is a toy for a child: privacy, offline operation and battery safety come before features. The plan is in [docs/roadmap.md](docs/roadmap.md), decisions in [docs/adr/](docs/adr/), the current state in [docs/STATUS.md](docs/STATUS.md).

## Working rules
1. **Do not guess.** If you do not know something (pin assignment, library version, API behaviour), check the primary sources (Waveshare wiki, schematic, Espressif documentation, datasheets) and say so if there is no reliable answer. Every hardware assumption gets a source in [docs/hardware.md](docs/hardware.md).
2. **No irreversible actions without the maintainer's explicit consent:** burning eFuses (secure boot, flash encryption, JTAG lock), erasing a flash before the factory firmware is backed up, making the repository public, force-pushing, publishing packages, renaming or moving folders someone works in.
3. **Language:** code, identifiers, comments, commits, documentation, ADRs and GitHub issues in English. The README, the read-aloud text and the hand-over checklist also exist in German (`*.de.md`, with a link "English · Deutsch" at the top). The device's texts come from the text table in both languages ([ADR 0005](docs/adr/0005-sprache-i18n.md)).
4. **Small commits** in the [Conventional Commits](https://www.conventionalcommits.org/) format (checked by the `commit-msg` hook, [ADR 0022](docs/adr/0022-versionen-releases.md)). No commit breaks the build or the tests.
5. **Decisions as ADRs** in `docs/adr/NNNN-title.md` (context, options, decision, consequences).
6. **Pin all versions:** ESP-IDF tag, Docker images by digest, components exactly, GitHub Actions by commit SHA. Nothing on `latest`.
7. **No secrets in the repository** (tokens, passwords). Configuration through files that are not checked in, plus an `.example` template.
8. **Assets only from a clean source:** made by ourselves or demonstrably CC0 or compatibly licensed, logged in [ASSETS.md](ASSETS.md). No characters, logos or sounds of existing brands; in particular nothing that recalls Bandai's Tamagotchi (a trademark, never part of the product name).
9. **Keep an eye on memory:** report flash and RAM use (`idf.py size`) after each phase or larger change.
10. **Tests first:** design the test cases before a feature; a bug gets a test that fails without the fix; show every new check with a counter-check (put the old bug back, the check has to find it) ([ADR 0019](docs/adr/0019-teststrategie.md)).
11. **Document every change right away:** [CHANGELOG.md](CHANGELOG.md), [docs/STATUS.md](docs/STATUS.md), [docs/backlog.md](docs/backlog.md) and the ADRs or docs concerned ([hardware.md](docs/hardware.md), [power.md](docs/power.md), [balancing.md](docs/balancing.md)).

## Before a push
- `tools/test-all.sh` runs every CI job locally and notes the result on the commit; `tools/push.sh` pushes both, so the CI skips what passed ([ADR 0019](docs/adr/0019-teststrategie.md), step 10).
- Visible changes are checked in the PC simulator, in German and in English (`kuboli_sim --test`, `--lang en --layout-only`).
- Firmware for a child's device is always a release (`tools/release.sh`, [ADR 0022](docs/adr/0022-versionen-releases.md)).

## Setting up
[docs/toolchain.md](docs/toolchain.md) and [docs/setup-wsl.md](docs/setup-wsl.md).
