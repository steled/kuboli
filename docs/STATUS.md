# Project status and hand-over

As of 2026-11-13. Purpose: a new Claude Code session reads the local `CLAUDE.local.md` (loaded automatically, not in the repository), this file, [roadmap.md](roadmap.md) and [CONTRIBUTING.md](../CONTRIBUTING.md) first. Details of every change are in the [CHANGELOG](../CHANGELOG.md), decisions in [docs/adr/](adr/), ideas and plans in [backlog.md](backlog.md).

## Devices
- **Device 1 (Non-Dev)**, the child's: release **v0.18.1** since 2026-11-21 (the signed `kuboli-full.bin`, save game kept, its stale day's fields from 20 Nov reset on the first start): the evening judged and saved also when Kuboli was put to bed early; besides v0.18.0's star warning.
- **Device 2 (Dev)**: a developer build of `5fc02aa` (v0.18.1 with the developer commands). New features, sounds, the board self-test and power experiments go here first.
- Check which device is connected before every flash (its MAC address; kept outside the repository).

## Now
- **Pushed 2026-11-14:** everything up to `12100b1` and the tags v0.15.0, v0.16.0, v0.16.1, signed (ADR 0026); their releases are bit-identical to builds from fresh clones and carry `SHA256SUMS.sig`, checked against `docs/signing/allowed_signers`; GitHub shows the tags as verified.
- **v0.18.1 released 2026-11-21** (a fix: no star and no diary entry after an evening asleep, 16-20 Nov on both devices): bit-identical to a fresh-clone build, `SHA256SUMS.sig` checked; on device 1. Device 2 tests the real night 2026-11-21/22 (put to bed before 19:30).
- **v0.18.0 released 2026-11-15** (the star warning): bit-identical to a fresh-clone build, `SHA256SUMS.sig` checked, the radio check in its notes; on device 1 with the user's approval.
- **v0.17.0 released 2026-11-15:** pushed, the CI release bit-identical to a fresh-clone build (with `kuboli-full.bin`), `SHA256SUMS.sig` checked; on device 1 with the user's approval.
- **Release 1.0** ([issue #28](https://github.com/steled/kuboli/issues/28)): the browser installation guide ([install.md](install.md), tested by the user 2026-11-13) and the children's page ([kids.md](kids.md)) are done; open: closing phase 8 (power) or revising its target, deciding what of the backlog belongs in 1.0, the case (optional). Bundle them with the next results; `tools/test-all.sh` first.
- **Idle current** (issue #26): the battery log's writing cost ~10 mA (2026-11-07). `ALDO1 0` gave no clear gain (night 2026-11-08/09). Start and end voltage alone cannot compare nights in different voltage ranges; a discharge curve is needed. The IMU's Wake on Motion replaces the 10 Hz polling in the deep sleep (2026-11-09, device 2: awake ~2 % instead of ~12 %; pickup and all keys wake it); the night 2026-11-09/10 showed 14.3 mV/h against 15.5, but 2.4 %/h against 6.4 %/h by the gauge; two discharge curves (2026-11-10/11, battery log every 30 min) showed only ~5 % gain from WoM (19.0 against 19.9 mV/h): the light sleep's floor is the big consumer. `RAILS 0` gave no gain either (2026-11-12, 18.9 against 19.0 mV/h). An experiment with the ESP32's real deep sleep (2026-11-12/13, `DEEPEXP`) lost about 2 mV/h and 0.26 %/h instead of ~18 mV/h and ~2.5 %/h: ten times less, the light sleep is the consumer. The real deep sleep in the night rest is built ([ADR 0025](adr/0025-deep-sleep-at-night.md), 2026-11-13) and works on device 2 with a short night rest; next a whole night on battery, then remove `DEEPEXP`. The PMU keeps its settings over an ESP32 restart; only a complete switch-off (power key ~10 s) resets them.

## Next
1. **Idle current** (only on device 2, user): 20–30 mA while dark, target ~5 mA; one consumer switched off per night, compared in mV/h (the battery percentage jumps between ~3.79 and ~3.67 V). A full charge lasts about one day today (measured on device 1, 2026-11-04).
2. **Push the tags v0.15.0, v0.16.0 and v0.16.1** with the bundled commits (the CI builds the GitHub releases), then `tools/verify-release.sh` for both from fresh clones.
3. ✔ 2026-11-07: on device 1 (v0.15.0) 5 taps on the parents' menu title do nothing, no admin page (user).
4. Ideas waiting for approval or a mockup: [backlog.md](backlog.md) (the visible timer alarm is done, 2026-11-06).
5. **Deferred (user):** own sounds (local branch `sounds`, phase 9), voice commands ([issue #25](https://github.com/steled/kuboli/issues/25), phase 13, after 1.0). Dropped (user, 2026-11-06): carnival costume, browser demo, Rust.

## Before the repository goes public
Not tied to release 1.0 (user, 2026-11-21): public with the 0.x version of the day, 1.0.0 later ([roadmap.md](roadmap.md), phase 12).

- [x] All documents in English (German only as `*.de.md` alternatives; 2026-11-06, also the ADR file names). German stays where it is the product: the device's texts, the tests that check them, the admin page.
- [x] Review and refine issue #25 with the user (2026-11-06: key press only, German and English, a parents' switch; spoken answers split off as #31).
- [ ] **A fresh repository with a cleaned history** (user, 2026-11-06): the git history still holds machine names, personal paths, device MACs, COM ports, `docs/PROJEKT-PROMPT.md` and `CLAUDE.md`, and GitHub keeps old PR refs (#8–#17) that a force push cannot remove. So at publication: back up a mirror clone; rewrite a fresh clone with `git filter-repo` (replace the specifics in files and messages, drop the two files, all branches and tags); check that every tag still builds bit-identical firmware; rename today's repository to `kuboli-private` and archive it; create a new public `kuboli` from the rewritten history (main, tags, releases rebuilt by the CI); move the open issues over with `gh issue transfer`. Each step with the user's consent.
- [x] Remove the `IDEAS.md` hook and CLAUDE.md from the repository (2026-11-06: now local, `CLAUDE.local.md` and `.claude/settings.local.json`, both git-ignored).
- [x] No machine names, personal paths or device MACs in the files (cleaned 2026-11-06).
- [ ] Check private vulnerability reporting ([SECURITY.md](../SECURITY.md)) and branch protection (both only effective on a public repository with GitHub Free).
- [x] B6, the radio test on the device: passed 2026-11-14 with v0.17.0 ([security-report.md](security-report.md)).
- [x] **Name check** (2026-11-14, TMview and the USPTO, by the user; no legal advice): no mark "Kuboli" in the EU, Germany or at WIPO. A US application KUBOLI (class 21, household and pet goods) is dead since 2021. The only live one is KUBOLI in China, class 9 (electronics, software), since 2017, held by a motor maker; marks are territorial, so it matters only if Kuboli were ever sold in China. Fine for a free project published from Germany.

## Working notes
- **Build and test:** `tools/build.sh [--dev]` (ESP-IDF 5.5 in Docker, pinned image); `tools/test-all.sh` runs every CI job locally and notes the results on the commit, then `tools/push.sh` pushes them so the CI skips what passed. Watch the CI afterwards (`gh run watch <id> --exit-status`).
- **Simulator:** `cmake -S simulator -B ~/kuboli-sim-build -G Ninja && cmake --build ~/kuboli-sim-build`, tests `~/kuboli-sim-build/kuboli_sim --test [--out DIR]`; 32-bit build with `-DKUBOLI_SIM_M32=ON` (LVGL heap as on the board), sanitizer build with `-DKUBOLI_SIM_ASAN=ON`; English layout check `--lang en --layout-only`. Every frame is checked for cut-off, overlapping and corner problems ([ADR 0019](adr/0019-test-strategy.md)). After adding files run `cmake .` again (globs).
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
- **Phase 5** (2026-10-17): game core ([ADR 0015](adr/0015-game-core-model.md), [balancing.md](balancing.md)).
- **Phase 6** (2026-10-18): user interface and PC simulator ([ADR 0016](adr/0016-ui-architecture.md), font [ADR 0017](adr/0017-font-pipeline.md)).
- **Phase 7** (2026-10-18): save game in two slots, power loss at every byte tested, fuzzing ([ADR 0018](adr/0018-save-game-format.md)).
- **Phase 8** (ongoing): power saving, deep sleep of panel and touch, battery messages and charging indicator, runtime measured ([power.md](power.md)).
- **Since then:** themes and stars, star diary, games ([ADR 0020](adr/0020-mini-games.md)), night light, timer, PIN, update from the TF card ([ADR 0021](adr/0021-updates.md)), costumes, teeth, versions and bit-identical releases ([ADR 0022](adr/0022-versions-releases.md)), test strategy with simulator checks and board self-test ([ADR 0019](adr/0019-test-strategy.md)), two draw threads ([ADR 0013](adr/0013-display-touch-drivers.md)), English variant ([ADR 0005](adr/0005-language-i18n.md)).
- **Phase 11** (closed 2026-11-03 with v0.11.1): security and privacy review ([report](security-report.md), [threat model](threat-model.md)), microphone lock ([ADR 0024](adr/0024-microphone-lock.md)). Secure boot: not used (user).
