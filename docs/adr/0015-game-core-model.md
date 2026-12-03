# ADR 0015: State model of the game core

Status: accepted (2026-10-17; frame and numbers confirmed by the user)

## Context
Phase 5 requires a platform-independent, deterministic state model with needs, life stages, moods and events. Time is passed in from outside, in UTC. Frame: a gentle difficulty with at most 8 h of offline decay ([ADR 0003](0003-gentle-difficulty.md)), children from 5 ([ADR 0004](0004-audience-children.md)), interactions per the project prompt (feeding, playing, stroking, shaking, later "good night"/"good morning") and the user's idea that strong shaking confuses Kuboli briefly.

Decided by the user on 2026-10-17:
- **Care 3–4 times a day.** A need falls from full to "needs something" in about 4–6 h.
- **Life stages over about 2 weeks:** baby from day 0, child from day 2, grown-up from day 14. After that Kuboli stays grown-up, without ageing and without dying.
- **Night rest 19:30–07:00 local time**, adjustable in the parents' menu later.

## Options
- A floating-point model with time steps of variable length
- **An integer model with steps of a minute**

## Decision
An integer model with steps of a minute:
- **Needs:** satiety, energy, fun and cleanliness, each 0…100,000 (= 0…100 %). Integers make the result bit-identical on host and device.
- **Time:** the core calculates in whole minutes. Leftover seconds wait for the next call.
  - Offline time: needs change over at most **8 h**, the age grows by at most **24 h** per jump.
  - If the clock goes back, nothing changes. The core takes the new time as its reference.
- **Local time:** only the night rest window needs local time. It is computed with a UTC offset in minutes, passed as a parameter. The core knows nothing about summer time; the setting (parents' menu) handles that.
- **Sleep:**
  - In the night rest window Kuboli always sleeps.
  - By day it sleeps after "good night" or at energy 0. Changed waking rule (user, 2026-10-17; before, Kuboli always woke at full energy, so with a full bolt after just a minute):

    | How it fell asleep | by day | at night / in the morning |
    |---|---|---|
    | with "good night" (moon) | sleeps until woken (moon or shaking) | wakes at 07:00 |
    | from exhaustion | wakes at 100 % energy | wakes at 07:00 at the earliest |
  - At night Kuboli refuses feeding, playing and waking. Stroking works quietly.
- **The mood** is derived from the state and not stored. Priority:
  1. confused
  2. asleep
  3. sad (at least two needs below 30 % or one below 10 %)
  4. the lowest need below 30 %: hungry, tired, bored or dirty
  5. happy (all needs from 70 %)
  6. content
- **Thought bubble:** shows the lowest low need, but the bolt (energy) only if nothing else is low, because sleeping helps most slowly (user, 2026-10-17). "Low" is the same threshold everywhere (`pet_need_low()`).
- **Confused:** strong shaking confuses Kuboli for 10 s (user's idea). Without a penalty.
- All numbers are in **one balancing table** (`pet_balance.c`).

| Parameter | Awake | Night rest/asleep |
|---|---|---|
| Satiety | −10 %/h | −4.2 %/h |
| Energy | −4 %/h | +12 %/h |
| Fun | −8 %/h | 0 |
| Cleanliness | −4.2 %/h | −2 %/h |

| Action | Effect | Refused if |
|---|---|---|
| Feeding (one apple) | satiety +25 %, cleanliness −1 % | satiety ≥ 90 % (full), night rest |
| Playing | fun +40 %, energy −5 %, satiety −5 % | energy < 10 % (too tired), night rest, play break (see below) |
| Washing | cleanliness = 100 % (rubbing: in part) | cleanliness ≥ 90 % (already clean), night rest |
| Stroking | fun +10 %, but never above 50 % (user, 2026-10-17: stroking makes content, playing makes happy; also applies to the comfort bonus when stroking). The UI counts stroking at most every 3 s. | never (at night without waking) |
| Shaking | wakes from a day nap, fun +3 % | night rest (no effect) |
| Strong shaking | confused for 10 s | – |
| Good night | falls asleep until woken (by day) or until 07:00 | – |
| Good morning | wakes up | night rest |
| Brushing teeth | cleanliness +20 %, teeth clean | night rest, not due (already brushed) |

**Growing as a scene** (user, 2026-10-21): the stage is no longer just the age but a field in the state (`grown` = stage + 1). Growing becomes due by the local calendar from the hatching date: child on the 7th day (weekly birthday), grown-up on the 1st monthly birthday (if the day does not exist in the month: the last day); `pet_stage_due()`. Kuboli only grows with `pet_grow()`, when the child taps the birthday cake in the UI, one stage each time. Older saves without the field get the stage by the old age rule at the first `pet_advance()` (child from 2 days, grown-up from 14 days, `legacy_stage_s`), so that an existing Kuboli does not shrink. `PET_EVENT_STAGE_CHANGED` is no longer raised.

**Reward stars and themes** (user, 2026-10-19): a day counts as well cared for if Kuboli was never sad while awake (`day_sad`), was cared for at least once (`day_cared`: feeding, playing, washing, stroking, brushing teeth successfully), and no need is low (< 30 %) at the start of the night rest. Then a star waits (`star_pending`, at most 7) until the child taps it in the morning (`pet_claim_star()`, counter `stars`). Themes cost stars (`theme_price` in `pet_balance.c`: hamster 4, kitten 6, puppy 6, blue/green/purple 2 each); `pet_unlock_theme()` deducts the price and sets the bit in `themes` (stays unlocked), else `PET_RESULT_NO_STARS`. `pet_select_theme()` changes at most once per local calendar day (`theme_day`), else `PET_RESULT_TOMORROW`. API version 5.

**Star diary** (2026-10-29, user: "there was no star in the last days"): at the start of the night rest `end_of_day()` writes the day's verdict at the front of `diary[PET_DIARY_DAYS]` (7 evenings, newest first): `PET_DIARY_STAR`, else the reasons `SAD`, `UNCARED`, `LOW` or `FULL` (earned, but 7 stars waiting). At the first sadness of the day the core notes the time and the needs (`day_sad_min`, `day_sad_needs`). So one can see without guessing why a star failed; the rule itself is unchanged. Parents see the diary in the parents' menu (page 2, the star button), we see it through `STATE`. Whether the rule is relaxed, the user decides after a few days of diary.

**Comforting counts** (user, 2026-11-02, after the diary of device 1: on 30 and 31 October Kuboli was sad with hunger in the afternoon, the child probably away, and the star was gone): a sad spell only costs the star once it lasts 2 h in one go (`sad_comfort_min`, counted in awake minutes; a nap pauses it, the night rest ends it). If Kuboli is happy again before that, the star stays and the diary notes it as "comforted (HH:MM)" (`PET_DIARY_STAR | PET_DIARY_SAD`, no new flag: older firmware still reads it). If a spell costs the star, the diary names its start. Save game: byte 127 (reserved until then) holds `sad_run_min` (bits 0–6) and `day_sad_long` (bit 7); older states read 0.

**Present before hatching** (user, 2026-10-19): `pet_init()` puts a new Kuboli "in the present" (`unhatched`). Until `PET_ACTION_HATCH` no time passes for it (`pet_advance()` only sets `last_utc`), all other actions give `PET_RESULT_INVALID`; life starts with unwrapping (age 0; in the night rest it falls asleep at once). API version 4.

**Brushing teeth** (user, 2026-10-18/19): due at the end of the night rest and after a big meal (3 apples in 30 min), until brushed (`teeth_due`, `meal_apples`, `meal_window_utc` in the state, API version 3). No bar of its own: it counts towards cleanliness. The UI shows the toothbrush in the soap button and in the thought bubble; brushing is scrubbing at the mouth (1.5 times as long as washing). Since 2026-10-21 (user) also due from 30 min before the night rest (`teeth_before_night_min`). Since 2026-10-24 the whole window counts once per evening (`teeth_eve`), not only its first minute: otherwise brushing was skipped when the night rest was changed in the evening (user's board test).

**Partial washing** (`pet_wash()`, backlog #9): rubbing with the soap washes in part; the UI passes the gain in cleanliness. The rules of washing apply (refused at night and during a nap, comfort bonus).

**Already clean** (user, 2026-10-18): washing is refused from 90 % like feeding (`PET_RESULT_FULL`, `pet_is_clean()`), when tapping as well as when pulling the soap. Before, washing always worked.

**Play break** (user's idea, 2026-10-17: children should not sit in front of Kuboli too long): the fourth play within 30 min is still accepted, then Kuboli refuses playing for 45 min (result `PET_RESULT_RESTING`; the user wanted at least 30 min). Feeding, washing and stroking go on. The window starts with the first play; if the clock goes back, a new window starts. State: `play_window_utc`, `play_count`, `play_rest_until_utc`. At the weekend (Saturday, Sunday in local time, user 2026-10-21) only after 6 plays and with a 30 min break; fun does not fall faster then. Since 2026-10-21 playing costs 3 % cleanliness (`play_hygiene`).

**Lunchtime hunger at the weekend** (user, 2026-10-22): on Saturday and Sunday between 10:30 and 12:00 (local time) a line falls from 100 % to 50 % satiety; awake and above it, satiety falls by up to 30 %/h more (`lunch_*` in `pet_balance.c`) until it reaches the line. So a late breakfast still makes Kuboli hungry at lunchtime, an early one changes nothing. Tests: `test_lunch_hunger`.

**Nap** (user, 2026-10-21): if Kuboli sleeps by day (moon button or from exhaustion), it refuses feeding, washing, brushing teeth and playing (`PET_RESULT_NAPPING`, also `pet_wash()`), instead of waking from them. Only "good morning" (moon button) wakes it; stroking stays allowed and does not wake it. The UI shows "Shhh, I'm sleeping." with the moon, without a head shake and without a sound. Since 2026-11-04 the night light by day also puts Kuboli to sleep; switching it off by hand wakes it ([ADR 0016](0016-ui-architecture.md), CHANGELOG).

**Comfort bonus** (user's wish, 2026-10-17): attention (feeding, playing, washing, stroking) for a sad Kuboli gives fun +20 % extra, at most once in 2 h. "Sad" refers to the needs, even if Kuboli is asleep at the moment.

## Consequences
- The numbers are tuned with the week simulation (`tools/pet_sim`, results in [balancing.md](../balancing.md)). The first start values (satiety −12 %/h with feeding +35 %, fun −9 %/h with playing +30 %, energy −6 %/h with playing −8 %) made Kuboli sad for 6–9 h a day despite normal care and were adjusted. Changes only touch the balancing table. Night decay raised (user, 2026-10-18: after 12 h of sleep Kuboli should be clearly hungrier in the morning): satiety at night −4.2 %/h instead of −1 %/h, cleanliness −2 %/h instead of −1 %/h; to keep the normal week stable, a meal consists of several apples: an apple gives +25 % instead of +50 % and spills −1 % instead of −3 % cleanliness, and feeding goes on until Kuboli is full (usually 2–3 apples, user's wish). Changing only the night values made Kuboli hungry and at times sad in the normal week.
- A need can fall to 0. That makes Kuboli sad, nothing more happens.
- The firmware sets the threshold for "strong shaking" (measurements in [hardware.md](../hardware.md)). The core only gets the action.
- The save game (phase 7) stores `pet_state_t`. Fields of fixed width make versioning easier.

**Colours for every animal, two changes a day** (user, 2026-12-03): the look is an animal (`theme`, plain cube, hamster, kitten, puppy) and a colour (`color`). A colour is still bought as the theme of its name and fits every animal. `pet_wear_look()` buys what is missing and puts the look on; with no change left that day it only buys (`PET_RESULT_TOMORROW`), so a child is not kept from spending its stars; animal and colour together are one of `PET_LOOK_CHANGES` (2) changes per local day (`theme_day`, `theme_changes`). It replaces `pet_select_theme()`. `pet_look_normalize()` turns a look from before (a colour was a theme) into animal and colour.
