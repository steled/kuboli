# Voice commands: the trial on device 2

The trial of [ADR 0029](adr/0029-voice-trial.md) (phase 13, [issue #4](https://github.com/steled/kuboli/issues/4)). Only device 2 (Dev) gets this build; device 1 (Non-Dev) and every release keep the microphone locked ([ADR 0024](adr/0024-microphone-lock.md)).

## Build and flash
- `tools/build.sh --voice` → `firmware/build-voice/` (app `kuboli.bin`, partition table, `srmodels/srmodels.bin`). The network gate prints `VOICE TRIAL: microphone on`.
- Device 2 needs the partition table (0x8000), the app (0x10000) and the model (0x840000) once; afterwards the app alone. The save game at 0x410000 is not touched. Back to the developer build: its partition table and app; the model partition is then unused.

## Use
- Hold BOOT for about a second: the bubble "Ich höre zu …" shows, Kuboli listens for 6 s.
- Say "good night" or "Gute Nacht" (as the moon button: falls asleep), "good morning" or "Guten Morgen" (wakes).
- Over USB: `KEY 0 1500` holds BOOT; the log shows `voice: VOICE result …` and `voice: VOICE heard <command> prob <p>` (1 = good night, 2 = good morning, 0 = nothing); `EVENTS` keeps `voice: heard …`.

## Phrases
English model; the German phrases spelled as English sounds, turned into phonemes on the device:

| Command | Phrases |
|---|---|
| 1 good night | `good night`, `gooteh nakt` |
| 2 good morning | `good morning`, `gooten morgen` |

## Measurements
To be filled in during the trial.

| Date | What | Result |
|---|---|---|
| 2026-12-12 | Build: app 0x25e950 bytes (41 % of the slot free), model 2,761,093 bytes in a 6 MB partition | built |
