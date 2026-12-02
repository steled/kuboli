# ADR 0020: Mini-games behind the ball button

Status: accepted (2026-10-22), implemented game by game; all three games done (2026-10-22)

## Context
The user (idea list, 2026-10-21): "Extend playing, not just tapping the ball." Until then a tap on the ball button triggered "play" at once (fun +40 %). Constraints from earlier decisions:
- Play breaks after several rounds, so that children do not sit in front of Kuboli too long ([ADR 0015](0015-game-core-model.md)).
- Usable without reading ([ADR 0004](0004-audience-children.md)).
- Tests come first, test cases before the code ([ADR 0019](0019-test-strategy.md)).

Draft with sketches: artifact "Kuboli's play corner" (2026-10-22).

## Decision (user, 2026-10-22)
- **Three games** (a fourth and a fifth since 2026-11-08), implemented in this order and each tried on the board on its own:
  1. **Hide and seek:** Kuboli hides behind one of three bushes. From round 3 two bushes swap places, in round 5 twice. 5 rounds. Tapping the wrong one is no mistake: Kuboli peeks out of the right bush.
  2. **Ball throwing:** flick the ball away, it bounces off the edges, Kuboli catches it and brings it back. 5 throws.
  3. **Catching hearts:** hearts instead of stars, so that nothing gets mixed up with the reward stars. 30 s. Kuboli slides when tilted and follows the finger at the same time (since 2026-10-23: a swipe anywhere, see below).
  4. **Marble maze** (added 2026-11-08, the user's idea): tilting rolls Kuboli through three random mazes (4×4, 5×5, 6×6) to a door, and in the last round a treasure chest; hearts on the way (1, 2, 3) open the goal. The tilt counts from how the device was held at the start; no time limit.
  5. **Memory** (added 2026-11-08, the user's idea): pairs of cards with Kuboli in costumes (witch hat, Santa hat, bunny ears, party hat) or as a blue or green Kuboli; three rounds with 3, 4 and 6 pairs; a card turns like a coin. Each card is one object drawing its picture, to spare the LVGL heap.
- **Choice:** the ball button opens the choice with large picture tiles without text; ✕ closes.
- **When "play" is not possible right now** (night rest, nap, too tired, play break), no choice opens. Kuboli says so as before.
- **Reward:**
  - A finished game counts as one "play", with the same values and the same play break as before.
  - Cut short (✕, screen off, alarm, critical battery), it only counts if a round had been played.
- **Logic and UI apart:**
  - The game rules are hardware independent in `components/minigame` and checked with host tests, with fixed random numbers.
  - The UI (`ui_games.c`) only draws, with a small Kuboli of its own (`ui_kuboli_preview`, the same stage and theme). The main Kuboli stays untouched.
- A game's objects are created at the start and deleted completely at the end.

## Test plan (before the code)
- **Host:**
  - Hide and seek: Kuboli is tracked correctly through every swap, the number of swaps per round, hits and misses, the end after 5 rounds.
  - Ball throwing: stays in the picture and comes to rest.
  - Catching hearts: hearts only fall where visible, catches are detected correctly.
- **Simulator:**
  - Every game once in full with real gestures.
  - Interruptions: screen off, alarm, critical battery, ✕, picking up.
  - "Not now" (night rest, nap, tired, play break) and the play break after 4 games (6 at the weekend).
  - Every game × stage × theme with the automatic image checks.
  - Memory in the 32-bit build: peak below 80 KB, afterwards as many objects as before.
  - Board time: area drawn per frame below a quarter of the screen on average.
  - The random test plays along.
- **Board:** a short round after each game; the board self-test followed with the second device.

## Hide and seek (2026-10-22)
- **Logic:** `components/minigame/hide.c` with host tests (`tests/test_games.c`): the round plan, tracking through every swap, hits and misses, spread over the three bushes. The tests found a skewed random choice: with close seeds Kuboli chose the same bush too often; the seed is mixed now.
- **UI:** `ui_games.c`, bushes made of circles and a small figure (`ui_kuboli_preview`, 64 px).
  - A tap only counts once Kuboli is hidden and all swaps have been shown.
  - A hint after 10 s without a tap.
  - Without the party hat: it would stick out over the bush and give the hiding place away.
- **Not now:** if the parents' timer is ringing, the ball opens no games, Kuboli shows the alarm clock again.
- **Simulator tests** (`simulator/tests/test_hide.c`):
  - a whole game with real taps,
  - all wrong,
  - pixel comparison "Kuboli invisible" (image with and without Kuboli identical, in all stages and themes),
  - interruptions: ✕, screen off, alarm, critical battery,
  - picking up and tilting during the game,
  - night rest, nap, tired, play break after 4 games,
  - hint,
  - memory and drawing,
  - the random test plays along.
- **Measured:** at most 35.8 KB of LVGL memory during the game in the 32-bit build, 9.8 % of the screen redrawn per frame.
- **Counter-checks:** a tap before hiding, no hint, no swap in the logic.

## Ball throwing (2026-10-22)
- **Logic:** `components/minigame/ball.c`, fixed point in 1/16 px, internal steps of at most 10 ms.
  - The field between the score and ✕.
  - Bouncing with 80 % of the momentum, friction; Kuboli runs after it (280 px/s) and catches the ball as soon as it is slow.
  - Top speed capped. A tap without movement is no throw.
  - After 15 s without a throw Kuboli nudges the ball itself. That is only a hint ("come on, play!"): Kuboli fetches it back, but there is no point (user after the board test, 2026-10-22).
  - Movement without jumps (user, 2026-10-23: "looks untidy"):
    - Kuboli waits to the left of the ball (64 px), walks up until it touches (60 px) and nudges it away from itself (350 px/s, a little randomly up or down).
    - It lets its own nudge roll out, only then fetches it.
    - Kuboli never runs into the ball: it runs to touching distance and backs off when the ball rolls towards it.
    - It catches at the earliest 0.4 s after a throw or nudge.
    - The caught ball glides to Kuboli's side (500 px/s); back home both are exactly in their places.
    - The hop lands softly instead of jumping to zero.
  - Host tests: five throws in all directions with 50 seeds, the ball stays in the field, every throw is caught once and brought back within 12 s, bouncing (counter-check: the ball sticks to the edge), large time steps, nudging.
  - Plus: no jumps per 20 ms, the nudge only on touching and away from Kuboli, a minimum distance when running after, rolling out before fetching. Counter-checks: the ball jumps to Kuboli, a nudge from afar, a nudge towards Kuboli, Kuboli runs to the ball's centre, catching at once.
- **UI:** the ball follows the finger; the throwing speed comes from the last 100 ms of the movement; Kuboli hops while walking. A 20 ms frame tick drives the logic; pauses over 100 ms (dark screen) do not count as flight time.
- **Simulator tests** (`simulator/tests/test_ball.c`):
  - a whole game with real swipes,
  - tapping without a throw, nudging,
  - every frame (20 ms) over three throws and a nudge: no jump of the ball or of Kuboli, no jump standing still (counter-checks: the hop jumps to zero, the ball jumps to Kuboli),
  - hard throws into all corners in all stages and all 7 themes with image checks in flight,
  - stopping mid-flight, screen off with the ball in hand, alarm,
  - memory and drawing,
  - the random test throws along.
- **Measured:** at most 35.0 KB of LVGL memory in the 32-bit build, 7.4 % of the screen redrawn per frame.
- **Simulator:** like on the real touch panel, the virtual finger stays on the screen; a swipe beyond the edge gave LVGL warnings.

## Catching hearts (2026-10-22)
- **Logic:** `components/minigame/catch.c`.
  - 30 s, a heart every 2.5 s (about 12), faster after 10 and 20 s.
  - Kuboli followed the finger (500 px/s), since 2026-10-23 the swipe (see below); without a finger it slides with the tilt (up to 450 px/s; a small tilt below 120 mg does not count).
  - Catching width 44 px around Kuboli's centre, since 2026-10-23 72 px for the twice as large Kuboli.
  - Host tests: a perfect player catches all, idling, tilting to the edges, the finger before the tilt, the catching width (counter-check: too narrow).
- **UI:** heart counter and a shrinking time bar at the top. The finger anywhere on the field.
  - During a game the tilt only goes to the game: the large Kuboli does not fall over.
  - Tilting keeps the screen on as long as it really moves Kuboli. If the device lies on its side and Kuboli sticks to the edge, the screen goes off as usual (found by the random test).
  - The game counts from one caught heart or 10 s of play.
- **Simulator tests** (`simulator/tests/test_catch.c`):
  - with the finger 12 of 12,
  - by tilting only 12 of 12, the screen stays on, the large Kuboli does not fall over,
  - idling, stopping early,
  - all stages and all 7 themes,
  - alarm, critical battery, memory.
- **Measured:** at most 36.4 KB of LVGL memory in the 32-bit build, 2.9 % of the screen redrawn per frame.

## After the board test (2026-10-23)
- **Nudging:** "Looks tidier, but more as if it pushes the ball along in front of it."
  - Now a short tap at 600 px/s: Kuboli stands still and watches the ball go. Only once the ball lies still does it fetch it.
  - If the ball rolls back towards it, it steps aside.
  - Tests:
    - Kuboli does not move while the ball is far away.
    - The ball rolls at least 150 px and gets at least 120 px away from Kuboli.
    - Stepping aside from a ball rolling back.
  - Counter-checks: running along with its own nudge, not stepping aside.
- **A forgotten game:** "Apparently jumps back to the home screen and then goes off."
  - Now the screen goes off first; that closes the game as before when switching off.
  - Test: at no time is the home screen shown with the screen on.
- **Catching hearts:** "Kuboli could be a bit smaller, its face looks a bit dead, the eyes are completely black."
  - Size and catching:
    - body 112 px.
    - centre at y 312.
    - catching width 64 px.
  - The game Kuboli (`ui_kuboli_preview`, also in the children's menu) now has a white highlight in each eye and the shimmer on top of the body, like the large one.
  - Test: white highlights in both eyes, in all stages and themes in ball throwing and catching hearts.
  - From the side one should be able to catch a heart "a little longer, instead of it falling through too early" (user).
    - A heart is caught while its centre is between the head and the bottom of the body (before only down to the body's centre).
    - Missed hearts fall past behind Kuboli, not through it.
    - Test: from the side a heart is caught at the head and just above the bottom, below that no longer.
    - Counter-checks: window only at head height, window too long.
  - Measured: 36.8 KB of LVGL memory in the 32-bit build, 8.9 % of the screen per frame.

## Catching hearts: larger, and swiping anywhere (2026-10-23)
- **User:** "Kuboli is too small, the finger covers it completely, even a child's." Chosen: "larger + swiping anywhere".
- **Size:** in this game Kuboli is twice as large (body 128 px instead of 64).
  - Its centre stays between x 96 and 384, so that the whole figure with its ears stays in the picture. Hearts still fall between x 54 and 426; all stay reachable.
  - Kuboli's centre is at y 304. The body ends above ✕.
  - A heart is caught when it reaches the head; the catching width is 72 px around the centre (half the body plus a bit of the heart).
- **Control:**
  - A swipe anywhere on the screen moves Kuboli sideways by the same distance, also a swipe on Kuboli itself. It follows at up to 1200 px/s, so without jumps.
  - At the edge the rest of the swipe is dropped, so that Kuboli follows at once when swiping back.
  - A tap without a swipe sends Kuboli there (500 px/s). A new touch stops it.
  - While a finger rests, the tilt waits.
- **✕:** a swipe that starts on ✕ moves Kuboli and does not end the game. That holds for all games: only a tap (under 16 px of movement) closes.
- **Tests:**
  - Host:
    - a swipe in parts, without jumps.
    - edge without a rest.
    - tapping and stopping.
    - the finger before the tilt, also without movement.
    - catching exactly at the head.
    - reachability and room on the screen.
    - catching width.
    - a perfect player with swiping.
  - Counter-checks:
    - a jump while swiping.
    - the rest at the edge stays.
    - tilt despite a finger.
    - tapping not stopped.
    - the catch line too low or too high.
  - Simulator:
    - swiping above Kuboli, 12 of 12.
    - size and distance to ✕.
    - tapping.
    - a swipe from ✕: Kuboli already follows during the swipe, the game stays open.
    - a short slide on ✕ does not close, a tap closes.
    - all stages and themes at both edges.
  - Counter-checks (simulator): ✕ closes after a swipe, a swipe from ✕ not passed on, tapping without effect.
- **Measured:** 12 of 12 by swiping and by tilting; 36.4 KB of LVGL memory in the 32-bit build (unchanged); 10.6 % of the screen redrawn per frame (before 2.9 %, the limit is 25 %).

## The screen during a game (2026-10-23)
- User (2026-10-22): "The screen should not go off while playing."
- **Rule:**
  - While a game runs, the switch-off after 30 s does not apply. That also holds without a touch, e.g. when Kuboli nudges the ball or hearts fall.
  - A forgotten game ends after 2 min without input (`UI_GAME_IDLE_MS`) as with ✕: it counts if a round had been played. Then the screen goes off, as with the parents' menu.
  - The game choice alone is no game: there the screen goes off after 30 s as usual.
  - Catching hearts lasts only 30 s and ends by itself.
- **Night rest during a game:**
  - The game is not cut short.
  - If it ends in the night rest, Kuboli does not shake its head (before: "no" after a played game). It is simply night then; fun is not credited at night.
- **Tests** (`simulator/tests/test_game_screen.c`):
  - hide and seek and ball throwing stay on without a touch.
  - a touch restarts the 2 min.
  - forgotten, the game ends, counted, screen off, Kuboli back, no objects left.
  - entirely unplayed, it ends without counting.
  - catching hearts runs the full 30 s.
  - the choice goes off after 30 s.
  - a game runs into the night.
- Older tests kept the screen on with taps or keys; that is removed, so that they check the new behaviour too. At its checkpoints the random test waits out the 2 min while a game runs.
- **Counter-checks:** no end after 2 min, the choice counts as a game, without the night exception.

## All themes in all games (2026-10-23)
- User: "include the 7 themes in the tests for the games".
- All three games run in the tests for every stage with every theme. Each time it is checked that the game Kuboli wears the stage and theme of the large one (`expect_game_look`) and that a game really runs.
- **Found:** after 4 games the play break kicked in, and the image checks in ball throwing and catching hearts went on without a game (only 4 of 9 combinations were really checked). `pet_with()` now resets the play break.
- **Counter-checks:** wrong theme in the game, play break not reset.

## Consequences
- **New:** one step (the choice) before playing. A quick "play" with one tap no longer exists.
- **Memory:** games cost LVGL memory only while they run. Measured in the 32-bit test.
