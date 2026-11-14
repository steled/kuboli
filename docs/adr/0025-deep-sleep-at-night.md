# ADR 0025: The ESP32's real deep sleep in the night rest

Status: accepted (2026-11-13)

## Context
- Idle current, [issue #26](https://github.com/steled/kuboli/issues/26): resting, device 2 lost about 18–19 mV/h (about 2.5 %/h by the gauge) in its long-darkness sleep: panel in deep standby, touch asleep, the ESP32 in light sleep. A charge lasted under two days.
- Switching off consumers one by one gave little ([power.md](../power.md)): `ALDO1 0` no clear gain, `RAILS 0` none (18.9 against 19.0 mV/h), the IMU's Wake on Motion instead of 10 Hz polling about 5 %.
- **Experiment 2026-11-12/13** (`DEEPEXP`, developer builds): the ESP32 in its real deep sleep, everything else as before, lost about 2 mV/h and 0.26 %/h, **about ten times less**. The light sleep of the ESP32 is the consumer.
- In deep sleep the chip keeps nothing but its RTC memory; every wake is a restart. Waking by a key took 3–4 s to the picture (user), against about 1.5–2 s from the long-darkness sleep now.

## Decision (user, 2026-11-13)
1. **Only in the night rest.** Kuboli sleeps then anyway: he does not call, a pick-up does not switch the screen on, and nobody expects a quick picture. By day everything stays as it is (quick wake, alarm, the parents' timer, calls).
2. **When:** in the night rest, once the long-darkness sleep has begun (dark for 2 min, as now), and only if all of these hold:
   - not on USB (the charging indicator and the measurements stay as they are);
   - no parents' timer or alarm running;
   - no update waiting for tonight that can be installed now (ADR 0021: in the night rest, screen dark, USB or at least 50 % battery). The update goes first; if it cannot be installed tonight (battery), the deep sleep does not wait for it;
   - the running app is confirmed (`esp_ota_mark_app_valid_cancel_rollback()` succeeded at the start). An unconfirmed app would be rolled back by the bootloader at the restart the wake is.
3. **Waking:**
   - **All three keys** (BOOT and KEY3 low, PWR high; user: "doch alle drei"). The key counts as pressed: KEY3 switches the night light on, as now.
   - **A timer at the end of the night rest.** The board starts quietly (screen dark, no greeting, no sound, as the update's quiet start in ADR 0021) and then runs by day as now.
   - **Not by motion** (user): a pick-up at night does not switch the screen on today either. The IMU stays as it is in the long darkness.
4. **Kuboli lives on:** at the restart the game core catches up on the time slept from the saved state, as after any restart (`pet_advance()`); the save is written before sleeping. The morning (waking at the end of the night rest, teeth due) comes out of that catch-up.
5. **RTC memory** only holds what helps the restart (for example why it slept), with a magic number and a version; a new firmware ignores what it does not know. The save game stays in flash.

## Test scenarios (before building)
- **Host (`pet_core`, or a small pure module):**
  - the decision "deep sleep now?" for each condition alone (night/day, USB, timer, alarm, update pending and installable, update pending but battery too low, app not confirmed);
  - the seconds to the end of the night rest: before and after midnight, a night rest across midnight, the UTC offset (CET/CEST), at the exact end minute;
  - catch-up after a night slept: needs as if the night had passed minute by minute, `asleep` 0 and teeth due after the end of the night rest, birthday and day changes inside the night.
- **Simulator:**
  - the start after a timer wake at the end of the night: screen dark, no greeting, no sound, Kuboli awake;
  - the start after a key wake at night: KEY3 → the night light; PWR/BOOT → the screen with the sleeping Kuboli, as a key in the night now;
  - an update set for tonight is installed before the deep sleep (the trace shows the order).
- **Board (device 2):**
  - each key wakes; KEY3 shows the night light;
  - the timer at the end of the night rest wakes quietly (set by the night times or by a short test period);
  - no deep sleep on USB, with a timer running, before a fresh update is confirmed;
  - a night on battery with the battery log every 30 min: the lower rate holds for a whole night.
- **Counter-checks:** each condition removed from the decision fails its test.

## Consequences
- About 0.3 %/h instead of about 2.5 %/h for the night rest (11.5 h). A day with 12 h rest and a night would cost about a third of a charge instead of about 60 %.
- At night a key takes 3–4 s to the picture.
- The daytime idle stays at about 2.5 %/h; deep sleep by day can follow later with its own decisions (pick-up wake, alarm, calls).
- The experiment `DEEPEXP` was removed once this was built and a whole night on battery confirmed it (2026-11-14).
