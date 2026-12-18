# Security and privacy report

Phase 11 ([roadmap.md](roadmap.md)). Threats and interfaces: [threat-model.md](threat-model.md).

## State
- **Date:** 2026-10-29, closed 2026-11-03
- **Firmware:** v0.11.1 (the tag). `kuboli.bin` on device 1, built locally with `tools/release.sh`: SHA-256 `ae164ac66a6a098ffb9dc598a0c6912f2bca6d893a60dfc7b6aaeaaf327dd059`. The CI build in the GitHub release (`SHA256SUMS`): `2b3a222051f2092265b9ee488dc0eabe4528d7f4163a7abc6af77b5b11e1fd0b`. Both come from the same commit and differ only by the build time (71 bytes compared): the app description (date and time, and from it the ELF SHA-256), the checksum at the end of the image, and the build time as the clock's fallback (`main.c`, `__DATE__`/`__TIME__`). Since 2026-11-03 builds are bit-identical (ADR 0022): two builds of the same state at different times gave the same `kuboli.bin`; `tools/verify-release.sh` checks the local build against the GitHub release. First proof with **v0.12.0** (2026-11-03): bootloader, partition table, `ota_data_initial.bin` and `kuboli.bin` (SHA-256 `c84608c23b6712b5af7bd0a19e9aab4305de1ec3380f9a8d65b3389052024a47`) are bit-identical. **v0.13.0** (2026-11-05, built afterwards from a fresh clone at the tag): bit-identical, `kuboli.bin` SHA-256 `8b50ee65d163dc4e67915993172db9c6ded5674d354733d9b37a5f4dc2c6f57d`; this firmware runs on device 1.
- **ESP-IDF** 5.5.6 (Docker image pinned by digest), **LVGL** 9.6.0, **esp_codec_dev** 1.6.2, **esp_lvgl_port** 2.9.0, **esp_lcd_co5300** 2.2.0, **esp_lcd_touch** 1.2.1, **esp_lcd_touch_cst9217** 2.0.0 (`firmware/dependencies.lock`).

## Results
| # | Item | Result |
|---|---|---|
| 1 | Threat model | [threat-model.md](threat-model.md) |
| 2 | Binary audit | ✔ automatic on every firmware build (`tools/network-gate.sh`), tested itself (`tools/tests/test-network-gate.sh`) |
| 3 | Radio test on the running device | **done 2026-11-14 (B6):** firmware **v0.17.0** (`kuboli.bin` SHA-256 `da24499d682182f32a41f92a2f8a3dcf3452ec1f6775294c35930326ff8811ed`) on device 2, a Raspberry Pi 4 with Kali and Nexmon (monitor mode on the built-in Wi-Fi). Wi-Fi: 30 min on channels 1–13 (250 ms each) while the device was restarted, used, left dark and woken: **0 frames** from its MAC; counter-check with a router before and after: 163 and 502 frames in 1 min. Bluetooth: 5 min passive scan while restarted and used: its Bluetooth address (base MAC + 2) **not seen**, 41 other devices seen. A random Bluetooth address would not match the filter; that no Bluetooth code is in the binary the gate shows on every build. **Repeated 2026-12-18** because ESP-IDF 5.5.7 changes the bootloader: the build of `main` v0.19.0-37-gc896791 (`kuboli.bin` SHA-256 `662ff55ccdd5bba53dcd264068f02ab225ee3b7d4b8528b3f5d11ffbc12a82c6`, bootloader `ec48a0bc67e0f41478ba51b68311594416e91ffed1bad084ab6c9e3c1dfc916e`) on device 2, the same Pi set up anew. Wi-Fi: 30 min, restarted, used, dark for over 10 min, woken: **0 frames**; counter-check with a neighbouring access point before and after: 97 and 95 frames in 1 min. Bluetooth: 5 min passive scan: its address **not seen**, 73 other devices seen. Instructions: [tools/network-audit/](../tools/network-audit/README.md) |
| 4 | Supply chain | ✔ no open CVE that affects us (see below) |
| 5 | Code security | ✔ sanitizers, fuzzing, static analysis; stack protection newly switched on |
| 6 | Secure boot v2 / flash encryption | explained; not used (user, 2026-10-29) |
| 7 | Child safety | ✔ microphone locked and proven, no personal data, battery and volume protection |

### 2. Binary audit
The gate runs in the firmware build and stops it on a finding. It checks the built ELF:
- **No radio, no network:** no symbols of Wi-Fi, Bluetooth/BLE, lwIP and TCP/IP, HTTP, MQTT, TLS.
- **No radio part:** no code for the PHY, RF calibration or coexistence in flash or RAM. Without it the chip cannot transmit. The entry points into the chip ROM (type `A` in the linker script) exist in every ESP32-S3; they only run if code from the firmware calls them.
- **No foreign addresses:** no URLs, host names or IP addresses in the flashed data. Exceptions only with a reason in `tools/network-gate-allowlist.txt` (documentation links in ESP-IDF error messages, log names of `esp_lcd`).
- **Microphone locked** ([ADR 0024](adr/0024-microphone-lock.md)): Kconfig off, reading I²S blocked at link time, the real read function not linked, no ES7210 driver.
- **Components:** the list of all compiled-in packages comes from the SBOM (`build/kuboli.spdx`, SPDX, `esp-idf-sbom` 1.4.0), in the release artefacts.

The tests build small host ELFs with each violation on its own. Counter-check on the real firmware: without the link-time lock the gate fails.

### 4. Supply chain
- **Pinning:** Docker images by digest, GitHub Actions by commit SHA, IDF components in the lock file, Python tools with versions. Renovate proposes updates, taken only after the tests.
- **SBOM check** against the NVD on every build: 63 packages, **0 open CVEs**. Espressif excluded 7 CVEs with a reason, none affects us:

  | Package | CVE | Why not affected |
  |---|---|---|
  | FreeRTOS 10.5.1 | CVE-2024-28115, CVE-2026-77234, -77235, -77236, -77237 | only ports with an MPU or an ARMv8-M secure context; the ESP32-S3 uses neither |
  | newlib 4.3.0 | CVE-2024-30949 | RISC-V `libgloss`; ESP-IDF does not link it |
  | ESP-IDF 5.5.6 | CVE-2025-27840 | Bluetooth controller; not compiled in |

- **GitHub security advisories** for ESP-IDF (as of 2026-10-29, from 2025-06) checked one by one. All are fixed in 5.5.6 or concern parts that are not compiled in (the gate proves it):
  - Bluetooth: Bluedroid, controller, BLE provisioning, BluFi, protocomm;
  - Wi-Fi: WPS, ESP-NOW;
  - the lwIP DHCP server and the WebSocket server;
  - ESP-TEE: does not exist on the ESP32-S3;
  - JPEG decoder: hardware of the ESP32-P4; there is no JPEG code in the binary.
- **LVGL:** no security advisories on GitHub and no CVE for 9.x found. Espressif components (`esp-bsp`, `esp-adf`, `esp-iot-solution`): no advisories.

### 5. Code security
- **Untrusted input:**
  - Lines over USB: line by line, length limited, numbers strictly checked (`usbcmd.c`).
  - Save game: CRC, value ranges, two slots; the parser fuzzed with libFuzzer (`tests/fuzz/fuzz_save.c`), a power cut at every byte tested.
  - TF card: our own log file and firmware files (`*.BIN`, read only): the header checked (magic, chip, project, version newer than the running one), SHA-256 when installing, going back if the new firmware does not start (ADR 0021); host tests in `tests/test_fwupdate.c`. The gate names the file extension in the list "What is in the device".
- **Checks on every run:**
  - host tests with ASan and UBSan;
  - simulator tests also with ASan and as a 32-bit build;
  - cppcheck (warning, performance, portability);
  - fuzzing.
- **New: stack protection** (`CONFIG_COMPILER_STACK_CHECK_MODE_STRONG`). It was off. A buffer overflow now restarts the device instead of silently overwriting memory. Cost: 25.5 KB flash, 4.6 KB DIRAM. Running on the board (2026-10-29).

### 6. Secure boot v2 and flash encryption
For the decision, not done:
- **Benefit:**
  - With secure boot only firmware signed with our key starts; foreign firmware over USB or the TF card would not run.
  - With flash encryption the flash can no longer be read (save game, PIN).
- **Drawbacks:**
  - Both burn **eFuses, irreversibly**. A mistake (a lost key, the wrong order) makes the board unusable or blocks updates for good.
  - The private signing key has to be kept safe, and never in the repository.
  - Every development firmware has to be signed. JTAG and free flashing over USB go away (including the help with a forgotten PIN).
  - Going back to the factory firmware is no longer possible.
- **Assessment:** for a toy without a network and without secrets the benefit is out of proportion to the risk. Whoever has the device and a PC can at most endanger the save game.
- **Decision (user, 2026-10-29): not done.**

### 7. Child safety
- **Microphone:** locked and proven on every build ([ADR 0024](adr/0024-microphone-lock.md)).
- **No personal data:** no name, no recordings, no photos. Stored are Kuboli's state, the settings, the PIN and the star diary (when Kuboli was sad); everything stays on the device.
- **Volume:** all sounds at most −12 dBFS, volume capped ([ADR 0014](adr/0014-audio-codec-driver.md)).
- **Battery:** charging only to 4.1 V. Battery safety notes are in the [README](../README.md) and the [hand-over checklist](handover.md).

## Findings
| # | Finding | Severity | State |
|---|---|---|---|
| B1 | Microphone off in the source only: the ELF contained the I²S read path (through `esp_codec_dev`) | medium | ✔ fixed: three locks, checked by the gate ([ADR 0024](adr/0024-microphone-lock.md)) |
| B2 | The network gate reported OK when `objcopy` could not read the ELF (the URL search silently did nothing) | medium | ✔ fixed, with tests |
| B3 | Stack protection off | low | ✔ fixed (strong) |
| B4 | Developer USB commands in the release (`CHARGE 0` switches charging off until a restart, `ALDO1 0` the sound, `RAILS 0`, `SLEEPUSB`, `MEASURE`, `DEEP`) | low (needs a cable and a PC) | ✔ fixed (user, 2026-10-29): only in the developer build (`tools/build.sh --dev`, its own folder `build-dev`, Kconfig `KUBOLI_DEV_COMMANDS`); the gate checks that the normal build contains no measuring code. On the board: `CHARGE 0` is refused, `STATE` works. `LOG CLEAR` (2026-11-05) is developer-only too |
| B5 | Flash and JTAG open over USB; PIN in plain text | low | accepted: wanted for updates and help with the PIN; secure boot is not used (user, 2026-10-29) |
| B6 | No radio test on the running device | – | ✔ **done 2026-11-14** with v0.17.0, **repeated 2026-12-18** with the ESP-IDF 5.5.7 build: no Wi-Fi frame in 30 min, no Bluetooth address in 5 min, both with counter-checks (see item 3 above). **Carried to later builds** (user, 2026-11-14): the gate proves on every build that no radio code is linked; the device test showed that this means no radio in the air. `tools/radio-check.sh` compares every release build with `tools/radio-baseline.txt` (the tested build's bootloader, the ESP-IDF pin, the gate's radio rules) and puts the result into the release notes; a change there is a warning to repeat the device test |
| B7 | The README could claim what the firmware does not keep | – | ✔ new: the checklist "What is in the device" is generated from the gate's facts; build and host tests check that it matches. Each row names the kind of proof (binary, test, code) and where it is |
