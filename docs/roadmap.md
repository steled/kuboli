# Roadmap

Kuboli is built in phases. Each phase ends with a short report (what was done, the acceptance criteria with proof, open points and risks, unverified assumptions, flash and RAM, decisions for the maintainer, a proposal for the next phase), and the next phase only starts after the maintainer's approval. This replaces the original project brief of 2026-10-09; its decisions are in the ADRs, its working rules in [CONTRIBUTING.md](../CONTRIBUTING.md).

## Goals
- **Offline first:** the pet works entirely without a network. Wi-Fi and Bluetooth are not compiled in, not just switched off ([ADR 0007](adr/0007-no-network.md)).
- **Time from the RTC:** needs develop while the device is off; on power-up the time passed is calculated with a cap and fairly. Only UTC is stored ([ADR 0015](adr/0015-game-core-model.md)).
- **Interaction:** touch, motion, keys, sound; the microphone stays locked until phase 13 ([ADR 0024](adr/0024-microphone-lock.md)).
- **Robust:** the save game survives a power cut, an empty battery, firmware updates and damaged data ([ADR 0018](adr/0018-save-game-format.md)).
- **Child-friendly:** no advertising, no purchases, no data collection, a pleasant brightness, a night mode, a gentle difficulty ([ADR 0003](adr/0003-gentle-difficulty.md), [ADR 0004](adr/0004-audience-children.md)).

## Phases
| Phase | Content | State |
|---|---|---|
| 0 | Frame and decisions | ✅ ADRs 0001–0011 |
| 1 | Name, logo, repository | ✅ |
| 2 | Reproducible toolchain and CI | ✅ [toolchain.md](toolchain.md) |
| 3 | Back up the factory firmware, network baseline, check hardware facts | ✅ [flash-restore.md](flash-restore.md), [factory-firmware.md](factory-firmware.md), [hardware.md](hardware.md) |
| 4 | Hardware bring-up (board HAL, diagnosis screen) | ✅ |
| 5 | Game core `pet_core` | ✅ [ADR 0015](adr/0015-game-core-model.md), [balancing.md](balancing.md) |
| 6 | UI, graphics, animation, PC simulator | ✅ [ADR 0016](adr/0016-ui-architecture.md) |
| 7 | Persistence and robustness | ✅ [ADR 0018](adr/0018-save-game-format.md) |
| 8 | Power | ✅ old issue 26, [power.md](power.md) (target revised to about two days, 2026-11-24) |
| 9 | Sound | 🔄 [issue #5](https://github.com/steled/kuboli/issues/5) (deferred by the user) |
| 10 | Optional network functions | ❌ dropped for now ([ADR 0007](adr/0007-no-network.md)) |
| 11 | Security and privacy review | ✅ [security-report.md](security-report.md), [threat-model.md](threat-model.md) (B6, the radio test on the device, deferred) |
| 12 | Release 1.0, documentation | ⏳ [issue #6](https://github.com/steled/kuboli/issues/6) |
| 13 | Local voice commands (after 1.0, separate approval) | 🧪 trial on device 2 ([ADR 0029](adr/0029-voice-trial.md)), [issue #4](https://github.com/steled/kuboli/issues/4) |

## Open phases
### Phase 8 – Power (old issue 26)
Light and deep sleep, screen off, waking by touch, key, motion or RTC alarm; battery display, low-battery warnings, behaviour while charging; measuring the runtime (active and standby).

**Done when:** the measured values are in [power.md](power.md) and the runtime targets agreed with the maintainer are met or consciously revised. **Closed 2026-11-24 (user):** the ESP32's real deep sleep in the night rest ([ADR 0025](adr/0025-deep-sleep-at-night.md)) and Wake on Motion by day; device 1 in everyday use lasted about 48 h on a charge (two nights, two days with the child), before about one day. The target of 3 days is consciously revised to about two days, "best charge it every second evening". A deep sleep also by day stays an open idea ([backlog.md](backlog.md)).

### Phase 9 – Sound ([#5](https://github.com/steled/kuboli/issues/5))
Short sounds made by ourselves (e.g. synthetic or clean CC0 recordings), volume steps including mute, silent at night. No continuous tone, the level capped for children (at most −12 dBFS, [ADR 0014](adr/0014-audio-codec-driver.md)). State: a local branch `sounds`, deferred by the user.

### Phase 12 – Release 1.0, documentation ([#6](https://github.com/steled/kuboli/issues/6))
- Versioning by SemVer, CHANGELOG, release through the CI with checksums (done, [ADR 0022](adr/0022-versions-releases.md)).
- A flashing guide for laypeople, including restoring the factory firmware (done 2026-11-13, [install.md](install.md)).
- A child-friendly **user guide** (one page, with pictures; done 2026-11-13, [kids.md](kids.md)).
- ~~Optional: a 3D-printable case~~: dropped (user, 2026-10-29), the board sits in Waveshare's case.
- `SECURITY.md` with a reporting path (done).

**Done when:** a tagged release 1.0.0, all CI gates green, the security report up to date.

**Publishing does not wait for 1.0** (user, 2026-11-21): the repository goes public with the 0.x version of the day; by SemVer a 0.x says honestly "usable, still in development". 1.0.0 promises what stays stable (save games load, updates from the TF card work, the behaviour does not change at its core), Not tied to a period of everyday use either (user, 2026-12-02): the version keeps counting (0.19, 0.20 …) and 1.0.0 comes when the user decides; device 1's everyday use goes on as the test it has been (the star bug of 16-20 Nov was found only there).

### Phase 13 – Local voice commands
After release 1.0, approved separately. Goal, privacy rules, open questions and acceptance criteria: [issue #4](https://github.com/steled/kuboli/issues/4). Brought forward as a trial on device 2 (user, 2026-12-12, [ADR 0029](adr/0029-voice-trial.md)): a build of its own, results in [voice.md](voice.md).

## Beyond the phases
Ideas and extensions, with their state: [backlog.md](backlog.md).
