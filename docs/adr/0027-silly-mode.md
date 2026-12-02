# ADR 0027: The silly mode, a distraction during a tantrum

Status: rejected (2026-12-02, user: the idea is dropped completely). Accepted 2026-11-26, built and tried on device 2 in the developer build only, never released; the code, the recordings and their tools were removed again. The decisions below are kept as a record.

## Context
- The user's idea (2026-11-26): children around the "wobbly-tooth age" can have sudden outbursts, and a distraction can help them out. The child may shake Kuboli, and something funny comes at random: a face and a sound.
- Kuboli today makes Kuboli dizzy when shaken hard, on purpose ([ADR 0015](0015-game-core-model.md)); its sounds are short tone sequences ([ADR 0014](0014-audio-codec-driver.md)), and it plays none in the night rest ([ADR 0016](0016-ui-architecture.md)).
- A device in a tantrum may be thrown. It has a LiPo battery and a glass display.

## Decision (user, 2026-11-26)
1. **A mode of the normal firmware**, on every device; device 2 is only for developing it. **On trial first** (user, 2026-11-26): only the developer build has it (`CONFIG_KUBOLI_SILLY_MODE`, set in `sdkconfig.dev`) until the user has tried it on device 2 and approves it for a release; the network gate fails a normal build with it switched on, and one that links the recordings while it is off.
2. **Started and ended by the parents:** BOOT and KEY3 held together for about 2 s. It also ends by itself after 2 minutes without shaking or tapping. It can be started in the night rest too, with sound; when it ends there, Kuboli sleeps on.
3. **Shaking and tapping** both show the next silly face, equally, so that the child is not led to shake hard.
4. **Eight faces** (mockup (not public)): tongue out, pirate, cross-eyed, sneeze, clown nose, headstand, burp, fart. Drawn with Kuboli's own graphics, each with a short movement.
5. **A shuffle bag:** every face once before one comes again, and not the same one twice in a row across two rounds.
6. **Real recordings**, all CC0 from Freesound, checked on each sound's page (the user chose them, 2026-11-26; sources in [ASSETS.md](../../ASSETS.md)). Trimmed, mono, 16 kHz, peak −12 dBFS, faded in and out; 250 KB together. The board plays them as samples through the same codec path as the tones. **Louder** (user, 2026-11-26, after hearing them on device 2 as "recht leise"): noise and voices peak far above their loudness, so at the same −12 dBFS peak they were 3–10 dB quieter than the tones (a sine). They are therefore raised by a look-ahead limiter until their loudest 100 ms reach about −17 dBFS, every sample still at most −12 dBFS, and they play 30 volume steps (+15 dB; raised from 10 in steps of 5 to 10 while listening on device 2) above the parents' setting, never above 100, the highest step tried out with a −12 dBFS tone (ADR 0014); muted stays muted. Everything below 250 Hz is cut first (the small speaker hardly plays it; the raspberry had 96 % of its energy there), and the raspberry and the fart, trains of short pulses that a limiter cannot raise, are soft-clipped instead (user, 2026-11-26: better).
7. **No effect on the pet:** no dizziness, no change of needs, stars or the diary while the mode is on.

## Consequences
- The firmware gains a sample player besides the tone generator, and 250 KB of sound data (the app has about 1.4 MB left of its 3 MB slot).
- The sound files are kept as processed WAV files in the repository with their sources; a script turns them into C arrays and the CI checks that the arrays match (as for icons and fonts, [ADR 0017](0017-font-pipeline.md)).
- The read-aloud text and the hand-over checklist explain the mode to parents, with the safety note: only under supervision, hold the device firmly; after a fall check it (a swollen battery, cracks) and do not charge it then.

## Tests (before building)
- Simulator: the key combination starts and ends the mode; it ends after 2 minutes without input, also in the night rest, and Kuboli sleeps on there; shaking and tapping each show a face with its sound; eight faces come in eight steps without a repeat, and not twice in a row across rounds; no dizziness, needs and stars unchanged; each face drawn within the screen in every look.
- Host: the shuffle bag (pure function).
- Board (device 2): every sound audible and not distorted at full volume, the key combination, shaking and tapping, the night.
