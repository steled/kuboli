# ADR 0029: Voice commands, a trial on device 2

Status: accepted (2026-12-12)

## Context
- Phase 13 ([issue #4](https://github.com/steled/kuboli/issues/4)): "Good night" / "Good morning" and "Gute Nacht" / "Guten Morgen", recognised on the device only, after a key press, with a parents' switch. The privacy rules there are not negotiable.
- It was planned for after release 1.0. The user brought it forward (2026-12-12), as a trial first.
- [ADR 0024](0024-microphone-lock.md) locks the microphone in every build, checked on the built firmware.
- Espressif's ESP-SR (component 2.6.2, checked 2026-12-12 in its documentation): MultiNet recognises commands in English and Chinese only, given as text (English as phonemes, made by a tool or at run time); MultiNet7 English needs about 2.9 MB PSRAM and 11 ms per 32 ms frame; the audio front end 0.8 to 1.2 MB PSRAM. The documentation says MultiNet runs after a wake word (WakeNet); a start by a key press is not described. German exists only for wake words. Accuracy is given for adults (MultiNet7 English, 3 m: 97 % quiet, about 91 % with noise), no false alarm rate. The licence is an MIT variant limited to Espressif chips.

## Decision (user, 2026-12-12)
1. **A trial in a build of its own, on device 2 only:** `tools/build.sh --voice` builds into `firmware/build-voice` with the developer commands and `CONFIG_KUBOLI_MICROPHONE` on. The normal build and the developer build keep all three locks of ADR 0024; the network gate refuses the microphone in any build without the developer commands.
2. **Listening starts with BOOT held about 1 s**, for 5 to 10 s, with a sign on the screen (a bubble with a drawn microphone, for children who cannot read, and "Ich höre zu …"); a short press stays as it is. Over USB the developer command `KEY 0 1500` holds BOOT for the tests.
3. **German first through the English model**, the phrases written as English sounds. If that is not good enough: English only, or a small model of our own (to be decided then).
4. **The privacy rules of issue #4 hold in the trial too:** recognition on the device, no network, no audio stored anywhere, buffers overwritten, never listening without the symbol.

## How the trial is built (2026-12-12)
- **Builds:** `sdkconfig.voice` on top of the developer build; its own partition table `partitions_voice.csv` adds a 6 MB partition `model` behind `ota_1` (everything else, the save game included, stays where it is); its own lockfile `dependencies.voice.lock` (set in `firmware/CMakeLists.txt` from `KUBOLI_DEPENDENCIES_LOCK`), so ESP-SR and its four dependencies never enter `dependencies.lock`. The component `voice` is empty in every other build; `idf_component.yml` pulls `espressif/esp-sr` 2.6.2 only with the microphone on.
- **Locks:** in the voice build only, the linker wrap of `i2s_channel_read` is left out and I²S is set up full duplex like the Waveshare BSP v2.0.1 (ES7210 with the driver's defaults, MIC1 and MIC2, mono at 16 kHz). `board_audio.c` stops the compile if the microphone is on without the developer commands; the network gate checks the built firmware.
- **Recognition:** MultiNet7 English (`mn7_en`, 2.7 MB in the partition), started directly, without WakeNet and without the audio front end; the phrases are added as text and turned into phonemes at run time. The samples go from the microphone into the recogniser 32 ms at a time; nothing is stored, the buffer is cleared afterwards. Speaker and microphone share one I²S clock, so listening runs in the sound task and no sound plays meanwhile. While listening the picture stands still (LVGL paused, the bubble shown first): drawing on the other core halved the recogniser's speed. The voice build reads the flash in quad mode (QIO, with its own bootloader), as Espressif's example does.
- **What happens:** "good night" / "Gute Nacht" does what the moon button does to fall asleep, "good morning" / "Guten Morgen" wakes; nothing else is done by voice. Every result is logged with its probability (`voice:` lines and the event memory) for `docs/voice.md`.

## Questions for the trial
- Can MultiNet run after a key press, without a wake word?
- Hit rate and false alarms with the user's voice, in German (English sounds) and English; children's voices only with consent.
- Memory (PSRAM, internal RAM, a flash partition for the model; the save game must stay where it is), CPU load, current while listening.

## Consequences
- Results go to `docs/voice.md`. The phase 11 checks are repeated before the microphone ever reaches a release; a release needs the user's decision and its own review of the locks.
