# Voice commands: the trial on device 2

The trial of [ADR 0029](adr/0029-voice-trial.md) (phase 13, [issue #4](https://github.com/steled/kuboli/issues/4)). Only device 2 (Dev) gets this build; device 1 (Non-Dev) and every release keep the microphone locked ([ADR 0024](adr/0024-microphone-lock.md)).

## Build and flash
- `tools/build.sh --voice` → `firmware/build-voice/` (app `kuboli.bin`, partition table, `srmodels/srmodels.bin`). The network gate prints `VOICE TRIAL: microphone on`.
- Device 2 needs the bootloader (0x0, quad flash mode), the partition table (0x8000), the app (0x10000) and the model (0x840000) once; afterwards the app alone. The save game at 0x410000 is not touched. Back to the developer build: its bootloader, partition table and app; the model partition is then unused.

## Use
- Hold BOOT for about a second: the bubble "Ich höre zu …" shows, Kuboli listens for 6 s.
- Say "good night" or "Gute Nacht" (as the moon button: falls asleep), "good morning" or "Guten Morgen" (wakes).
- Over USB: `KEY 0 1500` holds BOOT; the log shows `voice: VOICE result …` and `voice: VOICE heard <command> prob <p>` (1 = good night, 2 = good morning, 0 = nothing); `EVENTS` keeps `voice: heard …`.

## Phrases
English model; the German phrases spelled as English sounds, turned into phonemes on the device:

| Command | Phrases |
|---|---|
| 1 good night | `good night`, `gooteh nakt`, `goota nakt`, `gooter nakht` |
| 2 good morning | `good morning`, `gooten morgen`, `gooten morgan`, `gootn morgn` |

The log line `VOICE string` shows which spelling was heard.

## Measurements
To be filled in during the trial.

| Date | What | Result |
|---|---|---|
| 2026-12-12 | Build: app 0x25e950 bytes (41 % of the slot free), model 2,761,093 bytes in a 6 MB partition | built |
| 2026-12-12 | First try by the user, about 8 listens: 4 heard, alternating good night / good morning as said, probabilities 0.18 to 0.22; 2 heard nothing | which phrase was said each time: still to note |
| 2026-12-12 | **Two task watchdog resets while listening** (once the recogniser held its core > 5 s, once the screen task); Kuboli restarted from the last save, so needs and star went back (seen by the user). Reproduced: 2 in 10 listens without speaking | fixed: one tick for the idle task after every frame, full CPU clock while listening; then 0 in 10 listens with taps on the screen |
| 2026-12-12 | One frame (32 ms of audio) takes 34–36 ms on average, at most ~89 ms (Espressif names 11 ms): slower than real time, so samples get lost in longer listens. Not the CPU clock (unchanged with the lock). `switch_loader_mode` (all weights in PSRAM) is NULL in MultiNet7 and crashed at the start (a boot loop on device 2, fixed at once). Suspects: weights read from flash in DIO mode | open |
| 2026-12-12 | **Second try, a fixed list of 16** (the user, device 2, about 40 cm): German 5 of 6 heard right (Gute Nacht 2 of 3, Guten Morgen 3 of 3), English 6 of 6; no false alarm in 4 (silence, "Hallo Kuboli", "Wie geht's dir?", "Gute Frage"); never the wrong command; no reset in 20 min. Probabilities: good night 0.36–0.49, good morning 0.23–0.29, Gute Nacht 0.15–0.20, Guten Morgen 0.15–0.17 | German works, with less margin |
| 2026-12-12 | Memory with the model loaded: internal RAM 104 KB free (lowest 28 KB, largest block 31 KB), PSRAM 4,320 KB free of 8 MB | |
| 2026-12-12 | Speed: flash in quad mode (QIO) 30–31 ms per frame (from 34–36); with the picture standing while listening **15.7–16.0 ms, at most 23 ms**: faster than real time, nothing lost. Seen first in the second try: the listens while Kuboli slept took 16 ms | fixed |
| 2026-12-12 | A drawn microphone in the bubble; two more German spellings per command | to try |
