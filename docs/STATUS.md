# Project status and hand-over

As of 2026-11-06. Purpose: a new Claude Code session reads the local `CLAUDE.local.md` (loaded automatically, not in the repository), this file, [roadmap.md](roadmap.md) and [CONTRIBUTING.md](../CONTRIBUTING.md) first. Details of every change are in the [CHANGELOG](../CHANGELOG.md), decisions in [docs/adr/](adr/), ideas and plans in [backlog.md](backlog.md).

## Devices
- **Device 1 (Non-Dev)**, the child's: release **v0.13.0** since 2026-11-04 (normal build, save game kept). Only release builds go here (`tools/release.sh`, [ADR 0022](adr/0022-versionen-releases.md)). Its clock was set on 2026-11-03 and was exact to the second after 24 h.
- **Device 2 (Dev)**: a developer build (`tools/build.sh --dev`) of `e287955` (the alarm clock with rests between the rings, checked by the user; 2026-11-06). New features, sounds, the board self-test and power experiments go here first.
- Check which device is connected before every flash (its MAC address; kept outside the repository).

## Now
- **Not pushed yet:** the commits since `8bc7432` (English layout check, English README first, read-aloud text in English, the alarm clock, the night without the TF card, the work time with planning). Bundle them with the next results; `tools/test-all.sh` first.
- **Idle current, next step** (issue #26): without the TF card device 2 drew 16 instead of 27 mV/h. Find out whether the card slot stays powered in deep sleep and whether unmounting the card before deep sleep helps.

## Next
1. **Idle current** (only on device 2, user): 20–30 mA while dark, target ~5 mA; one consumer switched off per night, compared in mV/h (the battery percentage jumps between ~3.79 and ~3.67 V). A full charge lasts about one day today (measured on device 1, 2026-11-04).
2. **Next release for device 1** (v0.14.0: language choice, text table, 16 KB layer chunks), when it is at the PC anyway; afterwards `tools/verify-release.sh` from a fresh clone if `firmware/build` holds a newer state.
3. **Translate the remaining German documents** (user: soon, in any case before going public). Done: README (English first, German in README.de.md), read-aloud text and hand-over checklist (both also in German), all ADRs, this file, hardware.md, power.md, balancing.md (with `tools/pet_sim` output), toolchain, setup, restore, factory firmware, threat model, security report, ASSETS, SECURITY, THIRD_PARTY_NOTICES, the radio test, backlog.md, CHANGELOG.md (PROJEKT-PROMPT.md was replaced by [roadmap.md](roadmap.md) and issues #26–#28, CLAUDE.md by [CONTRIBUTING.md](../CONTRIBUTING.md) plus a local CLAUDE.local.md). Board findings also go into [steled/esp32-s3-touch-amoled-2.16-notes](https://github.com/steled/esp32-s3-touch-amoled-2.16-notes) (private).
4. Ideas waiting for approval or a mockup: [backlog.md](backlog.md) (the visible timer alarm is done, 2026-11-06).
5. **Deferred (user):** own sounds (local branch `sounds`, phase 9), voice commands ([issue #25](https://github.com/steled/kuboli/issues/25), phase 13, after 1.0). Dropped (user, 2026-11-06): carnival costume, browser demo, Rust.

## Before the repository goes public
- [ ] All documents in English (German only as `*.de.md` alternatives).
- [ ] Review and refine issue #25 with the user.
- [ ] **A fresh repository with a cleaned history** (user, 2026-11-06): the git history still holds machine names, personal paths, device MACs, COM ports, `docs/PROJEKT-PROMPT.md` and `CLAUDE.md`, and GitHub keeps old PR refs (#8–#17) that a force push cannot remove. So at publication: back up a mirror clone; rewrite a fresh clone with `git filter-repo` (replace the specifics in files and messages, drop the two files, all branches and tags); check that every tag still builds bit-identical firmware; rename today's repository to `kuboli-private` and archive it; create a new public `kuboli` from the rewritten history (main, tags, releases rebuilt by the CI); move the open issues over with `gh issue transfer`. Each step with the user's consent.
- [x] Remove the `IDEAS.md` hook and CLAUDE.md from the repository (2026-11-06: now local, `CLAUDE.local.md` and `.claude/settings.local.json`, both git-ignored).
- [x] No machine names, personal paths or device MACs in the files (cleaned 2026-11-06).
- [ ] Check private vulnerability reporting ([SECURITY.md](../SECURITY.md)) and branch protection (both only effective on a public repository with GitHub Free).
- [ ] B6, the radio test on the device, deferred ([security-report.md](security-report.md)).
- Trademark search deliberately deferred.

## Working notes
- **Build and test:** `tools/build.sh [--dev]` (ESP-IDF 5.5 in Docker, pinned image); `tools/test-all.sh` runs every CI job locally and notes the results on the commit, then `tools/push.sh` pushes them so the CI skips what passed. Watch the CI afterwards (`gh run watch <id> --exit-status`).
- **Simulator:** `cmake -S simulator -B ~/kuboli-sim-build -G Ninja && cmake --build ~/kuboli-sim-build`, tests `~/kuboli-sim-build/kuboli_sim --test [--out DIR]`; 32-bit build with `-DKUBOLI_SIM_M32=ON` (LVGL heap as on the board), sanitizer build with `-DKUBOLI_SIM_ASAN=ON`; English layout check `--lang en --layout-only`. Every frame is checked for cut-off, overlapping and corner problems ([ADR 0019](adr/0019-teststrategie.md)). After adding files run `cmake .` again (globs).
- **Board:** flash with `esptool --chip esp32s3 --port /dev/ttyACM0 write-flash @flash_args` in `firmware/build` (or `build-dev`), esptool 5.4.0 in a venv. Read the console without a reset (`tools/usbcmd.py`, `tools/serial-log.py`, `tools/set-clock.py`). Under WSL attach the board with usbipd again after every unplug ([toolchain.md](toolchain.md)). Save game and settings survive flashing (partition `save` is not written by `@flash_args`).
- **Measurements and backups** (factory flash images, battery logs) are kept outside the repository; the factory images are Waveshare's copyright. Restore: [flash-restore.md](flash-restore.md).

## Constraints and knowledge
- No irreversible actions without consent ([CONTRIBUTING.md](../CONTRIBUTING.md) rule 2), in particular no flash erase before a backup.
- Code MIT, assets CC BY 4.0. Commits as `steled <34886888+steled@users.noreply.github.com>` with the `Co-Authored-By` trailer.
- CI: [ci.yml](../.github/workflows/ci.yml) with change filters; Renovate instead of Dependabot (secret `RENOVATE_TOKEN`). The repository is private on GitHub Free.
- The ideas source `IDEAS.md` is local (not in the repository) and read regularly; a local hook shows it (`.claude/settings.local.json`, not in the repository).
- A Raspberry Pi is available as an access point for a traffic test (phase 11, B6).
- Open hardware points ([hardware.md](hardware.md)): fuel gauge jumps and power-on behaviour (phase 8), CPU at 160 MHz and flash in DIO mode, LVGL buffers in PSRAM. Done: display corner radius (~78 px), battery connector (MX1.25), RTC drift (0 s in 24 h), free heap at run time (with TF card: lowest 54 KB internal, LVGL peak 80 of 90 KB, now with 16 KB layer chunks).
- Star diary (2026-10-29): after a few days look at the reasons with the user and decide whether to relax the star rule (user: diary first, then the rule).

## History (short)
- **Phases 0–3** (2026-10-09 to 10-16): ADRs 0001–0017, repository, logo, toolchain, CI. Factory flash backed up twice (SHA-256 `0f1dafad…6b8b`) and a restore tested; the factory firmware (xiaozhi, a cloud voice assistant) analysed statically ([factory-firmware.md](factory-firmware.md)); hardware facts checked against schematic and wiki ([hardware.md](hardware.md)).
- **Phase 4** (2026-10-16): board drivers (display CO5300, touch CST9220, audio ES8311, PMU AXP2101, RTC, IMU, TF card), diagnosis screen.
- **Phase 5** (2026-10-17): game core ([ADR 0015](adr/0015-spielkern-modell.md), [balancing.md](balancing.md)).
- **Phase 6** (2026-10-18): user interface and PC simulator ([ADR 0016](adr/0016-ui-architektur.md), font [ADR 0017](adr/0017-schrift-pipeline.md)).
- **Phase 7** (2026-10-18): save game in two slots, power loss at every byte tested, fuzzing ([ADR 0018](adr/0018-spielstand-format.md)).
- **Phase 8** (ongoing): power saving, deep sleep of panel and touch, battery messages and charging indicator, runtime measured ([power.md](power.md)).
- **Since then:** themes and stars, star diary, games ([ADR 0020](adr/0020-minispiele.md)), night light, timer, PIN, update from the TF card ([ADR 0021](adr/0021-updates.md)), costumes, teeth, versions and bit-identical releases ([ADR 0022](adr/0022-versionen-releases.md)), test strategy with simulator checks and board self-test ([ADR 0019](adr/0019-teststrategie.md)), two draw threads ([ADR 0013](adr/0013-display-touch-treiber.md)), English variant ([ADR 0005](adr/0005-sprache-i18n.md)).
- **Phase 11** (closed 2026-11-03 with v0.11.1): security and privacy review ([report](security-report.md), [threat model](threat-model.md)), microphone lock ([ADR 0024](adr/0024-mikrofon-sperre.md)). Secure boot: not used (user).
