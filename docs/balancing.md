# Balancing: week simulation

Generated with `make -C tests sim SCENARIO=<normal|forgotten|weekend_off|late_breakfast>` (source `tools/pet_sim/pet_sim.c`, core and values per [ADR 0015](adr/0015-spielkern-modell.md)). `./tests/build/pet_sim <scenario> --csv` gives the course in 15-minute steps. Tables regenerated on 2026-11-06 (now with the star column; the numbers are unchanged since 2026-10-22).

Assumptions of the simulation:
- Local time CEST (UTC+2), night rest 19:30–07:00, the week from Monday 2026-10-19. Kuboli hatched the Sunday evening before.
- **Weekday:** nursery or school 07:45–13:00.
  - 07:10 feed, 07:12 wash, 07:15 stroke
  - 13:30 feed, 13:35 play
  - 16:00 play, 16:05 stroke
  - 18:30 feed, 18:35 wash
  - 19:00 play, 19:15 good night
- **Weekend:**
  - 07:30 feed, 07:35 play, 08:00 wash
  - 10:30 play, 10:35 stroke
  - 12:15 feed
  - 14:00 shake, 14:05 play
  - 16:30 feed, 17:00 play
  - 18:30 feed, 18:35 wash, 19:15 good night
- **Meal:** at every feeding the child gives apples until Kuboli shakes its head (full from 90 %); the column "apples" counts the apples per day.
- **Brushing teeth:** on weekdays 07:11, 18:40 and 19:05, at the weekend 07:32, 18:40 and 19:05, each only when due (after the night, after 3 apples in 30 min, from 30 min before the night rest); column "teeth".
- **Growing** (since 2026-10-21): Kuboli becomes a child on the 7th day after hatching and a grown-up on its 1st monthly birthday, but only when the child taps the birthday cake; the simulation taps at the first planned visit of the day ("Day 7: Kuboli becomes a child"). The stage does not change the needs.
- **The child's reaction:** if Kuboli is below 40 % satiety at a planned visit, the child gives an extra meal (column "extra meal").
- "Refused" counts actions Kuboli refuses (full, too tired, night rest).
- "Star": a reward star at the start of the night rest, or why not.

As of 2026-10-22 (night decay: satiety −4.2 %/h, cleanliness −2 %/h; an apple +25 %; brushing teeth +20 %; playing −3 % cleanliness; at the weekend 6 plays, then a 30 min break, lunchtime hunger):

## Scenario: a normal week

Hours per mood (only while the device is on) and lowest needs in %.

| Day | happy | content | hungry | tired | bored | dirty | sad | asleep | min satiety | min energy | min fun | min clean | refused | extra meal | apples | teeth | star |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mon | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 32 | 36 | 44 | 33 | 1 | 0 | 8 | 3 | yes |
| Tue | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Wed | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Thu | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Fri | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Sat | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 33 | 31 | 72 | 42 | 0 | 0 | 8 | 2 | yes |
| Sun | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 33 | 31 | 72 | 42 | 0 | 0 | 8 | 2 | yes |

End: stage child, age 7.2 days, mood asleep.

## Scenario: Wednesday forgotten

Hours per mood (only while the device is on) and lowest needs in %.

| Day | happy | content | hungry | tired | bored | dirty | sad | asleep | min satiety | min energy | min fun | min clean | refused | extra meal | apples | teeth | star |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mon | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 32 | 36 | 44 | 33 | 1 | 0 | 8 | 3 | yes |
| Tue | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Wed | 0.0 | 0.8 | 2.0 | 0.0 | 0.0 | 0.0 | 9.7 | 11.5 | 0 | 50 | 0 | 15 | 0 | 0 | 0 | 0 | no: sad from 09:49 (satiety<10%) not cared for satiety<30% fun<30% cleanliness<30%  |
| Thu | 0.0 | 5.7 | 0.0 | 0.0 | 2.6 | 0.0 | 4.0 | 11.8 | 0 | 36 | 0 | 0 | 0 | 0 | 10 | 3 | no: sad from 09:41 (fun<10%)  |
| Fri | 2.9 | 9.4 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 42 | 32 | 1 | 0 | 9 | 3 | yes |
| Sat | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 33 | 31 | 72 | 42 | 0 | 0 | 8 | 2 | yes |
| Sun | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 33 | 31 | 72 | 42 | 0 | 0 | 8 | 2 | yes |

End: stage child, age 7.2 days, mood asleep.

Day 8: Kuboli becomes a child (cake tapped)
## Scenario: device off from Fri 19:00 to Mon 07:00

Hours per mood (only while the device is on) and lowest needs in %.

| Day | happy | content | hungry | tired | bored | dirty | sad | asleep | min satiety | min energy | min fun | min clean | refused | extra meal | apples | teeth | star |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mon | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 32 | 36 | 44 | 33 | 1 | 0 | 8 | 3 | yes |
| Tue | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Wed | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Thu | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Fri | 3.0 | 9.0 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 7.0 | 37 | 42 | 46 | 32 | 1 | 0 | 9 | 2 | no: off at bedtime |
| Sat | off | | | | | | | | | | | | | | | | |
| Sun | off | | | | | | | | | | | | | | | | |
| Mon+1 | 0.6 | 10.8 | 0.0 | 0.0 | 0.8 | 0.0 | 0.0 | 4.8 | 37 | 36 | 24 | 40 | 1 | 0 | 8 | 3 | yes |

End: stage child, age 6.7 days, mood asleep.

## Scenario: late breakfast at the weekend (09:00)

Hours per mood (only while the device is on) and lowest needs in %.

| Day | happy | content | hungry | tired | bored | dirty | sad | asleep | min satiety | min energy | min fun | min clean | refused | extra meal | apples | teeth | star |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mon | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 32 | 36 | 44 | 33 | 1 | 0 | 8 | 3 | yes |
| Tue | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Wed | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Thu | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Fri | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 | yes |
| Sat | 1.5 | 9.6 | 1.2 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 18 | 31 | 72 | 48 | 0 | 0 | 8 | 2 | yes |
| Sun | 1.7 | 9.8 | 0.7 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 23 | 31 | 66 | 48 | 0 | 0 | 8 | 2 | yes |

End: stage child, age 7.2 days, mood asleep.

The weekend as above, but breakfast, teeth and play only at 09:00 instead of 07:30 (`SCENARIO=late_breakfast`). Satiety on Saturday: 09:00 93 %, 10:30 68 %, 11:30 58 %, **12:00 50 %** (~69 % without lunchtime hunger). The "hungry" hour is before the late breakfast.

## Assessment
- **Lunchtime hunger at the weekend** (user, 2026-10-22): on Saturday and Sunday a line falls from 100 % to 50 % from 10:30 to 12:00; if satiety is above it, it falls by up to 30 %/h more until it reaches the line. After a breakfast by about 07:00 nothing changes (the three scenarios above are unchanged); after a late breakfast Kuboli is still about half full at noon. On weekdays (the child is away at noon), during a nap and at night the rule does not apply.
- **Playing makes dirty, teeth before the night rest, more play at the weekend** (user, 2026-10-21): playing costs 3 % cleanliness, the teeth are also due from 30 min before the night rest, at the weekend Kuboli rests only after 6 plays and only for 30 min. Lowest cleanliness on weekdays 32–33 % instead of 37 %, at the weekend 42 % instead of 51 %; Kuboli never gets dirty with normal care, teeth 3 times a day. The fun need does not fall faster at the weekend (asked the user; assessment: otherwise Kuboli would push for more play).
- **Brushing teeth** (2026-10-19): due in the morning and after dinner, +20 % cleanliness. Kuboli then mostly refuses the 07:12 wash because it is clean enough already (refused once per weekday). Lowest cleanliness 37–39 % instead of 46 %, otherwise unchanged.
- **Normal care:** Kuboli is mostly content during the day, about 3 h happy, never hungry and never sad; in the evening it is tired enough for bed (lowest energy 31–36 %). At 07:00 in the morning it is only about 45 % full (user's wish, 2026-10-18). An apple gives +25 %, so a meal needs 2–3 apples, 4 from very hungry (user's wish: not full after just two apples); that is 8–9 apples a day.
- **Only a stronger night decay without a larger meal** (rejected): with a single feeding of +50 % per meal Kuboli was hungry for up to 3 h a day in the normal week and sad for 1.7 h on Tuesday.
- **A forgotten day:** on Wednesday Kuboli is sad for 9.7 h (8.3 h before the stronger night decay). On Thursday it is sad for only 4 h, mostly while the child is at nursery or school; cleanliness reaches 0 % then. After the child's return an extra meal and playing are enough; from Friday everything is normal. That is made possible by the comfort bonus (fun +20 % for attention to a sad Kuboli, at most every 2 h) and the stronger stroking (+10 %).
- **Washing refused from 90 %** (like feeding): never kicks in with normal care (0 refused).
- **Play break** (4 plays in 30 min, then no playing for 45 min): never kicks in with normal care (0 refused); it only slows down playing without end.
- **Device off over the weekend:** thanks to the 8 h cap Kuboli wakes up normally on Monday, without sadness. The age grows by at most 24 h per switch-off, so Kuboli grows up 1.5 days "later".

## Star and comforting (2026-11-02)
- A sad spell only costs the star after 2 h in one go (`sad_comfort_min = 120`, awake minutes). Occasion: device 1's diary, two afternoons hungry while the child was away.
- Comforted days: "comforted (HH:MM)" in the parents' diary, with the needs of that moment.
