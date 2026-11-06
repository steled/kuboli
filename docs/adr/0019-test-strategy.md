# ADR 0019: Test strategy – finding bugs automatically instead of on the board

Status: accepted (2026-10-21), implemented in steps (see below)

## Context
The user (2026-10-21) should not have to find bugs like these on the board every time:
- the party hat does not turn when Kuboli falls over, or is cut off,
- turning onto the side triggers the wrong reaction,
- confetti disturbs washing,
- the glow stays bright after growing,
- the second wrong PIN looks like "nothing happened".

"Testing really has to get better, because I cannot test everything from scratch every time." Also: do not forget the life stages (present, baby, child, grown-up); run tests locally as far as possible to save GitHub runner minutes. If a state passed locally, the runner does not need to repeat it; otherwise the runner has to check it.

Why these bugs slipped through:
- The simulator scenes checked features one at a time, not in combination, such as the hat **and** falling over, or washing **during** confetti.
- Someone had to look at the images.
- The scenes ran as one long sequence; an early failure distorted all later ones.
- The simulator had 256 KB of LVGL memory, the board 96 KB.
- LVGL warnings did not fail any test.

## Decision
Tests are the source of confidence, not looking at images. What stays on the board is only what the simulator cannot do: touch feel, motion sensor, sound, power. For those too there is a self-test over USB (step 9).

**Rule from now on:**
- For every bug found, a test is written first that fails without the fix.
- Every new check is shown by a counter-check: the old bug is put back on purpose, and the check has to find it.

### Steps
1. **Test framework in the simulator** (done 2026-10-21):
   - `kuboli_sim --test [NAME…]`.
   - Every test (`SIM_TEST(name)` in `simulator/tests/*.c`) runs in a process of its own with a fresh LVGL and a fresh UI, in parallel on all cores.
   - `EXPECT()` reports file and line; a crash counts as a failure.
   - LVGL warnings and errors fail the test.
   - Event trace `ui_platform_t.trace` (e.g. `pin wrong 2`, `sound happy`), on the board in the serial output.
   - A second build with AddressSanitizer and UBSan (`-DKUBOLI_SIM_ASAN=ON`); LVGL runs on `malloc` then, so that the sanitizer sees every object. It runs without the image comparison (`--no-golden`), because the admin page then shows other memory values.
   - **A dark screen as on the board** (2026-10-22): with power saving (the default) the board stops LVGL and its clock (`lvgl_port_stop`), reads no touch, and only calls `ui_background_tick()` every 30 s (5 s with a running timer). The simulator does the same; `sim_no_pause()` only for tests that explicitly do not want that.
   - Found: the PIN lock counted LVGL time, so the minute did not run on in the dark ("27 s left" after 2 min). It counts real time now; a critical battery is noticed by the background tick in the dark, so up to 30 s later.
   - LVGL memory as on the board: 96 KB in the 32-bit build (`-DKUBOLI_SIM_M32=ON`, tests only, without a window and zlib; needs `gcc-multilib`), otherwise twice as much, because 64-bit pointers make the objects bigger. Measured: admin page 52 KB peak in the 32-bit build against 81 KB in the 64-bit build; on the board it was 45 KB with the children's menu (2026-10-19). A reference file of its own, `golden-m32.txt`, because the admin page shows the real memory.
   - Since 2026-11-05 the 32-bit build checks after every test that the LVGL heap's peak plus a second layer chunk (two draw threads on the board) still leaves 4 KB ([ADR 0013](0013-display-touch-drivers.md)); since 2026-11-06 every test also runs in English, where only the automatic checks of step 2 count ([ADR 0005](0005-language-i18n.md)).
2. **Automatic checks on every frame** (done 2026-10-21, `simulator/sim_check.c`):
   - Nothing visible is cut off by its parent or by the screen edge. That follows LVGL 9.6's rule: even `overflow_visible` only allows the extra margin `ext_draw_size`.
   - No text covers another text or a mark (dots, symbols, buttons).
   - No button covers another.
   - What is hidden does not count, i.e. what lies behind an opaque area. What is fading in or out counts only once it is fully there.
   - Wanted exceptions are marked by the UI itself: `ui_mark_free()` for parts that stick out on purpose (confetti, the rolling face in the somersault), `ui_mark_overlay()` for text on purpose on top of an image (the price on a theme preview).
   - Since 2026-11-03 nothing that is drawn may lie in the display's round corners (radius 78 px, [hardware.md](../hardware.md)).
   - Counter-checks: old hat bugs (no room below, no room at the side), the long PIN hint over the dots, the star counter behind the speech bubble.
   - First finds: the star counter and the battery symbol peeked out from behind speech bubbles, the bow disappeared while unwrapping, the candle's smoke was cut off, "z Z" touched the body.
3. **Kuboli's parts belong together** (done 2026-10-21, `simulator/sim_kuboli.c`): for every combination of stage, theme, position and hat the test checks where the parts are:
   - hat on the head, curl on the baby, ears on the body,
   - eyes and mouth in the face, matching the position.
   - It calculates in the face's coordinate system: the image is rotated back by Kuboli's rotation; for arcs the visible stroke counts.
   - Counter-checks: hat does not turn (492 reports), curl hidden under the hat (90).
   - Contrast (user, 2026-10-22: "do we need the tests for the different colours too?"): in the rendered image the eyes must stand out from the body right next to them, contrast per WCAG at least 3:1, in every colour, stage, mood and position. Counter-check: a mid-brown face fails (1.8–2.7).
4. **Combinations** (done 2026-10-21, `simulator/tests/test_matrix.c`):
   - 3 stages × 7 themes, one test each; plus the present in all positions.
   - 6 states each (happy, sad, asleep, each with and without the birthday hat) × 5 positions: upright, right, head, left, from left straight to right.
   - The positions are reached by tilting, as on the board.
   - The checks of 2 and 3 on every frame, 631 frames in about 4 s together.
   - Found: "z Z" lay on the puppy's floppy ear.
5. **Use under disturbances** (done 2026-10-21, `simulator/tests/test_interact.c`):
   - Gestures: feeding, washing, brushing teeth, playing, stroking, holding for the parents' menu.
   - Disturbances: confetti, cake, timer alarm, speech bubble, a waiting star, empty battery, headstand.
   - Every gesture has to work under every disturbance. The finger aims at where the mouth and the body really are, also in a headstand.
   - Under a disturbance, washing and brushing may need at most a quarter more rubbing strokes than at rest.
   - Result through the event trace: `action feed ok`, `action wash ok`, `alarm off`, `grow tapped`.
   - Wanted exceptions: stroking during the alarm or the cake switches the alarm off or lets Kuboli grow.
   - **Board time** (`sim_board_timing()`): drawing costs simulated time as on the board, 650 ns per pixel, measured with the board self-test (step 9, part 3; before 250 ns, estimated from `docs/hardware.md`). The finger moves by the clock, so a busy frame reads it less often.
   - Limit: the confetti bug from the board (washing worked worse) could not be reproduced in the simulator even without the fix; in the model confetti costs only ~13 % more drawing time. The cause is probably in the real board's timing. Only the board self-test (step 9) can measure that, and it also determines the value per pixel there.
6. **"Everything back to normal"** (done 2026-10-21, `simulator/tests/test_restore.c`, `kuboli_snapshot()`): after every reaction and animation all objects must be in their initial state (size, position, colour, opacity, visibility). That would have found the bright glow.
   - Each of the 16 reactions runs from rest, with all stages, three themes (no ears, pointed ears, floppy ears) and four positions.
   - Then the test waits until no finite animation runs any more and compares everything visible: opacity, colours, size, rotation, text, and the position as long as nothing animates it.
   - For "as if it never happened" the comparison is taken in a fresh copy of the test (`fresh_snapshot()`, a fork). A comparison in the same process did not find the bright glow, because there it stayed on the comparison Kuboli too.
   - In addition on every frame: nothing stays displaced once no animation moves it any more. Exceptions: pressed buttons sink in, `ui_mark_offset()` for Kuboli sliding when tilted.
   - Found: the star counter in the children's menu stayed 8 px to the left after the "no" shake, the present 7 px after wobbling.
   - Counter-checks, lesson learned: first check that the changed firmware builds at all; otherwise one tests the old program.
7. **Image comparison** (done 2026-10-21): every scene image is compared with a reference. Unwanted changes stand out; wanted ones are confirmed with a before/after comparison.
   - The repository only holds a hash per image (`simulator/golden.txt`, FNV-1a over what the screen shows). The simulator is deterministic: two runs give the same images.
   - If an image differs, its test fails. `tools/sim-golden-diff.sh [REF]` builds the old state in a git worktree, renders both and writes "old | new | difference in red" for each changed image.
   - After looking: `kuboli_sim --test --update-golden`. In a full run, entries for which no image is produced any more are dropped.
   - The PNGs are compressed with zlib now (before 690 KB per image, a full run 524 MB).
   - The CI runner produces the same hashes (checked, see step 10).
8. **Random testing** (done 2026-10-22, `simulator/tests/test_monkey.c`, `tests/test_props.c`):
   - Thousands of random touches, tilts, shakes and times of day over simulated weeks.
   - Checked: no crash, no Kuboli stuck "busy", no growing memory, menus close.
   - Plus long runs of the game core: values stay in range, stages only grow forwards.
   - Done: 8 fixed random sequences of 400 steps each with time jumps up to 8 h, with board time. After every step the game state is checked. Every 25 steps a checkpoint: screen off and on, rest, image and Kuboli checks, object count and LVGL memory. Stable in the 32-bit build: 155 objects, ~30 KB.
   - On a failure the last 32 steps are in the log, so that the case can be reproduced.
   - **Motion sensor as on the board:** the value set last is reported continuously at 10 Hz (`tilt_for()`), also with a dark screen; less often with `sim_tilt_period()`. Before, Kuboli stayed between "tilted" and "fallen over" in the simulator because no readings came any more.
   - Found: the remaining time of the parents' timer peeked out at the top from behind speech bubbles (like the star counter).
   - Game core (host tests): 24 runs × 4000 random steps with time jumps, also backwards. Checked: values in range, the stage only grows forwards, only unlocked themes, and every state reached survives saving and loading unchanged. Counter-check: a too strict load check is found.
9. **Board self-test over USB:**
   - A test program feeds touches and motion in over USB and checks the event trace.
   - For the user's second device (the first one goes to a child).
   - **Part 1 done (2026-11-01): hardware check.** Command `SELFTEST` in the developer build, `tools/selftest.py` on the PC. Checked are the start results of I²C, display, touch and audio, display transfers without a timeout, the motion sensor (gravity 850–1150 mg, chip temperature), the clock (running, kept its time, year from 2026), the battery (3300–4250 mV), the keys (none stuck), PSRAM (8 MB), the six partitions and the TF card ("SKIP" if missing). The verdict is in the hardware-independent module `selftest` with host tests at every limit; the script has tests of its own (`tools/tests/test-selftest.sh`). On the second device: all passed. The first run on the board found a stack overflow in the USB task (the check list was on the stack).
   - **Part 2 done (2026-11-01): input over USB.** Commands in the developer build: `TAP x y`, `HOLD x y ms`, `DRAG x1 y1 x2 y2 ms` (a point every 20 ms), `TILT x y z ms` (position in mg, replaces the sensor for that long), `KEY n ms`, `SCREEN?` (screen, the open view `ui_view()`, buttons shown). Touches go through an LVGL pointer of their own, because the real touch only reads on the controller's interrupt. Its queue gives LVGL one event per read, so that a short tap is not lost while drawing and fast taps do not merge into a long press. `tools/selftest.py` then plays the sequences wake, feed, tickle, fall over and get up, and checks the event trace. Each sequence starts as a child would, with a key, and waits until Kuboli's home view with the buttons is shown; if something else was open, the report says what. On the second device everything passed three times in a row.
     - Found: Kuboli fell over on the board only after 1.7–3.6 s instead of 1 s. The input loop runs at ~40 instead of 50 Hz, and a third to half of the motion samples got lost because drawing held the display lock; but falling over counted samples. Now time counts (`FALL_MS`, `FALL_HEAD_MS`, `STAND_MS`, `UPSIDE_MS`). The simulator can deliver the samples less often (`sim_tilt_period()`); a test checks the times with 5 samples per second.
   - **Part 3 done (2026-11-01): frame rate and drawing time per sequence.** In the developer build `perf.c` counts frames, pixels, time per frame and the time of handing over to the panel at LVGL's display events (`PERF START`, `PERF?`). `tools/selftest.py` measures each sequence from Kuboli's home view and shows the frame rate, the share of the screen, the longest frame, the share of time with the display lock held, and ns per pixel for drawing and transfer. A frame over 150 ms fails the sequence (measured at most 101 ms; inputs wait that long).
     - Measured on the second device: 8–23 frames/s, drawing 410–740 ns per pixel, transfer ~150 ns, LVGL busy 56–86 % of the time. The estimate in the simulator (250 ns per pixel together) was too low; now 650 ns. With it all gestures still work under all disturbances (step 5); 62 reference images only show shifted animation phases.
   - **Extended (2026-11-01, user):** the sequences "wash" (soap from the button onto Kuboli, then rubbed back and forth; new command `RUB x0 y0 x y dx n ms`: from the button to the spot, there n strokes ±dx. It rubs at mouth height, because when the teeth are due the button holds the toothbrush, and that wants 3000 px at the mouth) and "play" (the ball button opens the game choice, the cross closes it, then Kuboli's home view again). If Kuboli sleeps (night rest), the self-test reports all sequences as SKIP with the reason, because touches, falling over and games get no answer then on purpose. I²C: the self-test scans anew and only names the start result. After a restart at night the touch chip was still asleep at the start scan (deep sleep after 2 min of darkness): a false alarm. Reproduced and checked on the device. By day (2026-11-02) all seven sequences passed three times in a row. Found on the way: the USB command line is limited to 48 characters, the first wash path was 150 long (a script test now checks every command against the limit from `usbcmd.c`); one step waits up to 10 s because rubbing takes 6 s.
10. **Local first** (done 2026-10-22: `tools/test-all.sh`, `tools/push.sh`, `tools/ci-inputs.sh`):
    - `tools/test-all.sh` runs all checks: host tests, a short fuzzing run, the simulator normally and with the sanitizer, static analysis and the firmware build in the pinned container.
    - On success the script attaches a git note to the commit with a hash over the checked inputs per CI job.
    - The CI skips jobs whose input hash already passed locally; if the note is missing or the hash does not match, the job runs in the runner.
    - Fast checks (pre-commit, secret scan) always run. A release always builds in the runner.
    - Which files belong to which job is only in `tools/ci-inputs.sh` (CI and local). The pipeline itself belongs to every job: if it changes, no old local result counts.
    - `tools/test-all.sh` requires a clean working tree, so that the result belongs to the commit. It runs the jobs in parallel, each with its own log. cppcheck runs in the pinned Ubuntu 26.04 image as on the runner, fuzzing in the pinned image of `tools/fuzz.sh`.
    - `tools/push.sh` pushes the commit and the note atomically and shows beforehand which jobs the CI will skip.
    - It searches the notes of the last 30 commits (since 2026-10-22): since the hash covers exactly a job's files, the result of an earlier commit with the same content counts too, e.g. after a pure documentation commit.
    - Equivalence checked: the simulator built with gcc 15 on Ubuntu 26.04 (like the runner) gives the same 794 image hashes as locally with gcc 13 on Ubuntu 24.04.
11. **Coverage** (done 2026-10-22, `tools/coverage.sh`): `gcov` over the simulator and the host tests shows code no test reaches; then tests are written specifically.
   - The test processes end with `_exit()`, so they write their counters themselves first (`__gcov_dump`, option `-DKUBOLI_SIM_COVERAGE=ON`).
   - Before, the parents' menu had 81 % coverage. Untested were: saving (clock, leap year, summer time, night rest), volume, "New Kuboli", cancelling the PIN, PIN off, stopping the timer, admin actions. Added on top: starting with a saved game, the hand-over to saving, tickling, the delete key ⌫ in the PIN pad, flash errors in the save game.
   - Now: UI 97–99 %, save game 100 %, game core 99 %. What is left are guard checks (not initialised, null pointer, times before 1970).
   - Helpers for menu tests: `tap_text()` (really taps a visible button with that label), `nth_shown()`, `set_roller()`, `SIM_TEST_BOOT` (starting with saved settings and save game as after a restart).
   - New check rule: text in a button with a border keeps at least 4 px from the border.
   - Finds:
     - After "New Kuboli" the old Kuboli's speech bubble was still there.
     - "z Z" and the thought bubble were aligned to the body's momentary position; recalculated during a wobble, they stayed off for good.
     - "Abbrechen" (cancel) was clipped by the border.
     - The pick-up branch "in a headstand" was unreachable and is removed.
     - The parents' menu kept the screen on for good; left open, a child got in without the PIN. It now closes after 2 min without a touch (user, 2026-10-22).

## Consequences
- **Run time:** a full simulator run takes about 1 s locally, with the sanitizer about 3 s (16 cores); since then the tests have grown (185 tests, about 30 s in the 64-bit build).
- **Cost in the UI:** two markers (`ui_mark_free`, `ui_mark_overlay`, LVGL user states without a style) and the trace callback, on the board a log line per event.
- **Limits:**
  - Real touch feel, sound and power are only checked on the board.
  - The simulator computes on the PC; differences in the board's timing (load, light sleep) are only caught by the board self-test.
