# Threat model

As of 2026-10-29 (phase 11), updated 2026-11-06. Results and findings: [security-report.md](security-report.md).

Kuboli is a toy for a child. It has no network, no account and no cloud ([ADR 0007](adr/0007-no-network.md)). So the main risks are not remote attacks but:
- privacy (microphone, radio);
- physical safety (battery, volume);
- a tampered supply chain.

## What is protected
| Asset | Why |
|---|---|
| Privacy of the child and the family | A device in a child's room must neither listen nor transmit. |
| Physical safety | LiPo battery, volume close to the ear. |
| The save game | The child's Kuboli, its stars and looks; losing it would be hard on the child. |
| Parents' settings and PIN | Night rest, volume, clock, language; the child should not change them. |
| Integrity of the firmware | Only firmware from this repository should run. |

## Who might attack
| Who | Means | Likelihood |
|---|---|---|
| **The child itself** | taps, shakes, presses keys; wants to get into the parents' settings | high, meant harmlessly |
| **Someone with the device and a PC** (siblings, guests, whoever borrows or finds it) | USB cable: commands, reading and writing the flash, installing their own firmware | low |
| **A tampered TF card** | offering a firmware file (`*.BIN`); it is only installed if the parents choose it in the parents' menu ([ADR 0021](adr/0021-updates.md)) | low |
| **Supply chain** | a tampered dependency, toolchain image or CI action | low, but with consequences |
| **Someone in radio range** | nothing, as long as no radio is compiled in | – |

## Interfaces and countermeasures
| Interface | Risk | Countermeasure |
|---|---|---|
| **Wi-Fi and Bluetooth** (present in the chip) | data going out, attacks from nearby | Not compiled in. The network gate checks every build for radio and IP symbols, URLs and IP addresses, and that no radio PHY is linked ([ADR 0007](adr/0007-no-network.md)). A radio test with a capture: deferred (B6). |
| **Microphones** (ES7210) | listening | Three locks, checked on every build ([ADR 0024](adr/0024-microphone-lock.md)). |
| **USB-C** (USB Serial/JTAG: console, flashing, JTAG) | commands; reading the flash (save game, PIN) and writing it (own firmware) | Commands line by line and strictly checked (`usbcmd.c`). Flash and JTAG are open with a cable, on purpose: updates and help with a forgotten PIN go that way. No secure boot (see the report). |
| **Developer USB commands** (`CHARGE 0`, `ALDO1 0`, `RAILS 0`, `SLEEPUSB`, `MEASURE`, `DEEP`, `WOM`, `WOMSLEEP 0`, `LOG ON`, `WARN 1..5`, `SILLY 1..8`, `LOG CLEAR`) | charging off until a restart, sound off, deleting the battery log | Only in the developer build (`tools/build.sh --dev`); the gate checks that the normal build has none (B4, fixed). |
| **Save game in flash** | damaged or tampered data | Two slots with a CRC and range checks, fuzzing of the parser ([ADR 0018](adr/0018-save-game-format.md)). |
| **TF card** | battery log (our own file, write and read); firmware updates (`*.BIN` in the root folder, read only, since 2026-11-01) | Updates only after checks: project name and chip in the image, size, SHA-256 of the image (`esp_ota_end()`); the new firmware has to confirm itself on its first start, otherwise the bootloader goes back ([ADR 0021](adr/0021-updates.md)). |
| **Touch, keys, motion** | use by the child | PIN for the parents' menu; random testing with disturbances in the simulator ([ADR 0019](adr/0019-test-strategy.md)). |
| **Speaker** | too loud at the ear | All sounds at most −12 dBFS, volume capped ([ADR 0014](adr/0014-audio-codec-driver.md)). |
| **Battery** | overcharging, heat | Charging only to 4.1 V; battery safety notes in the README and the hand-over checklist. |
| **Supply chain** | foreign code in the build | All versions pinned (Docker digest, action SHAs, lock file with hashes), SBOM with a CVE check on every build, Renovate, bit-identical builds that can be checked against the GitHub release ([ADR 0022](adr/0022-versions-releases.md)). |

## Residual risks (accepted on purpose)
- **Whoever has the device and a PC can do anything:** read the flash (save game, PIN in plain text) or install their own firmware. The PIN protects against the child, not against an adult with a cable ([ADR 0018](adr/0018-save-game-format.md)). The remedy would be secure boot with flash encryption; benefits and drawbacks are in the report.
- **The star diary** stores when Kuboli was sad, so indirectly when the child did not look after it. It stays on the device and can only be seen in the parents' menu and over USB.
