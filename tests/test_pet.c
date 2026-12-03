#include <stdint.h>
#include <string.h>

#include "pet_balance.h"
#include "pet_core.h"
#include "test_common.h"

/* 2026-10-17 00:00:00 UTC */
#define T0 1792195200LL
#define MIN 60LL
#define HOUR 3600LL
#define DAY 86400LL
#define AT(h, m) (T0 + (h) * HOUR + (m) * MIN) /* UTC; default config uses offset 0 */

static const pet_balance_t *B = &k_pet_balance;
#define PCT(x) ((int32_t)((x) * 1000))

/* a new pet that already left its gift box (most tests are about the life afterwards) */
static void new_pet(pet_state_t *s, const pet_config_t *c, int64_t t)
{
    pet_init(s, c, t);
    pet_action(s, c, PET_ACTION_HATCH, t);
}

/* seconds left of the night rest: the deep sleep's timer wakes the board at its end (ADR 0025) */
static void test_night_left(void)
{
    pet_config_t c = pet_default_config(); /* 19:30-07:00, offset 0 */
    CHECK(pet_night_left_s(&c, AT(12, 0)) == 0);
    CHECK(pet_night_left_s(&c, AT(19, 29)) == 0);
    CHECK(pet_night_left_s(&c, AT(19, 30)) == 11 * HOUR + 30 * MIN);
    CHECK(pet_night_left_s(&c, AT(22, 30)) == 8 * HOUR + 30 * MIN);
    CHECK(pet_night_left_s(&c, AT(22, 30) + 17) == 8 * HOUR + 30 * MIN - 17); /* seconds count */
    CHECK(pet_night_left_s(&c, AT(0, 0)) == 7 * HOUR);
    CHECK(pet_night_left_s(&c, AT(6, 59) + 30) == 30);
    CHECK(pet_night_left_s(&c, AT(7, 0)) == 0);
    /* local time: UTC+1, 07:00 local = 06:00 UTC */
    c.utc_offset_min = 60;
    CHECK(pet_night_left_s(&c, AT(5, 0)) == HOUR);
    CHECK(pet_night_left_s(&c, AT(6, 0)) == 0);
    c.utc_offset_min = -300; /* 19:30 local = 00:30 UTC */
    CHECK(pet_night_left_s(&c, AT(0, 30)) == 11 * HOUR + 30 * MIN);
    /* a window not wrapping midnight */
    pet_config_t d = {.utc_offset_min = 0, .night_start_min = 60, .night_end_min = 120};
    CHECK(pet_night_left_s(&d, AT(1, 15)) == 45 * MIN);
    CHECK(pet_night_left_s(&d, AT(2, 0)) == 0);
    d.night_end_min = 60; /* empty window */
    CHECK(pet_night_left_s(&d, AT(1, 0)) == 0);
    CHECK(pet_night_left_s(NULL, AT(1, 0)) == 0);
    /* before 1970 and at the limits: no crash, never negative */
    CHECK(pet_night_left_s(&c, -DAY + 20 * HOUR) >= 0);
    CHECK(pet_night_left_s(&c, INT64_MIN) >= 0 && pet_night_left_s(&c, INT64_MAX) >= 0);
}

static void test_night_window(void)
{
    pet_config_t c = pet_default_config();
    CHECK(c.night_start_min == 19 * 60 + 30 && c.night_end_min == 7 * 60);
    CHECK(!pet_is_night(&c, AT(12, 0)));
    CHECK(!pet_is_night(&c, AT(19, 29)));
    CHECK(pet_is_night(&c, AT(19, 30)));
    CHECK(pet_is_night(&c, AT(23, 59)));
    CHECK(pet_is_night(&c, AT(0, 0)));
    CHECK(pet_is_night(&c, AT(6, 59)));
    CHECK(!pet_is_night(&c, AT(7, 0)));

    /* UTC+2 (CEST): 19:30 local = 17:30 UTC */
    c.utc_offset_min = 120;
    CHECK(!pet_is_night(&c, AT(17, 29)));
    CHECK(pet_is_night(&c, AT(17, 30)));
    CHECK(!pet_is_night(&c, AT(5, 0))); /* 07:00 local */
    /* negative offset */
    c.utc_offset_min = -300;
    CHECK(pet_is_night(&c, AT(0, 30))); /* 19:30 local */
    CHECK(!pet_is_night(&c, AT(0, 29)));

    /* window not wrapping midnight */
    pet_config_t d = {.utc_offset_min = 0, .night_start_min = 60, .night_end_min = 120};
    CHECK(pet_is_night(&d, AT(1, 0)) && !pet_is_night(&d, AT(2, 0)) &&
          !pet_is_night(&d, AT(0, 59)));
    /* empty window */
    d.night_end_min = 60;
    CHECK(!pet_is_night(&d, AT(1, 0)));
    CHECK(!pet_is_night(NULL, AT(1, 0)));

    /* times before 1970 and at the int64 limits */
    c = pet_default_config();
    CHECK(pet_is_night(&c, -DAY + 20 * HOUR)); /* 1969-12-31 20:00 */
    CHECK(!pet_is_night(&c, -DAY + 12 * HOUR));
    (void)pet_is_night(&c, INT64_MIN);
    (void)pet_is_night(&c, INT64_MAX);
    c.utc_offset_min = INT16_MAX;
    (void)pet_is_night(&c, INT64_MAX);
    c.utc_offset_min = INT16_MIN;
    (void)pet_is_night(&c, INT64_MIN);
}

static void test_init_and_percent(void)
{
    CHECK(pet_core_api_version() == 5);
    pet_config_t c = pet_default_config();
    pet_state_t s;
    new_pet(&s, &c, AT(10, 0));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        CHECK(s.need[n] == PET_NEED_MAX);
        CHECK(pet_need_percent(&s, (pet_need_t)n) == 100);
    }
    CHECK(!s.asleep && s.age_s == 0 && s.last_utc == AT(10, 0));
    CHECK(pet_stage(&s) == PET_STAGE_BABY);
    CHECK(pet_mood(&s, AT(10, 0)) == PET_MOOD_HAPPY);
    new_pet(&s, &c, AT(22, 0));
    CHECK(s.asleep);

    s.need[PET_NEED_FUN] = 44499;
    CHECK(pet_need_percent(&s, PET_NEED_FUN) == 44);
    s.need[PET_NEED_FUN] = 44500;
    CHECK(pet_need_percent(&s, PET_NEED_FUN) == 45);
    s.need[PET_NEED_FUN] = 0;
    CHECK(pet_need_percent(&s, PET_NEED_FUN) == 0);
    CHECK(pet_need_percent(&s, PET_NEED_COUNT) == 0);
}

static void test_awake_decay_and_remainder(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    new_pet(&s, &c, AT(8, 0));
    CHECK(pet_advance(&s, &c, AT(8, 0) + 59) == 0); /* less than a minute: nothing */
    CHECK(s.need[PET_NEED_SATIETY] == PET_NEED_MAX && s.last_utc == AT(8, 0));
    pet_advance(&s, &c, AT(8, 0) + 61); /* one whole minute, 1 s carries over */
    CHECK(s.last_utc == AT(8, 1));
    CHECK(s.need[PET_NEED_SATIETY] == PET_NEED_MAX - B->decay_awake_per_min[PET_NEED_SATIETY]);

    new_pet(&s, &c, AT(8, 0));
    pet_advance(&s, &c, AT(9, 0));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        CHECK(s.need[n] == PET_NEED_MAX - 60 * B->decay_awake_per_min[n]);
    }
    CHECK(s.age_s == HOUR);

    /* many small steps equal one big step (determinism) */
    pet_state_t a, b;
    new_pet(&a, &c, AT(8, 0));
    new_pet(&b, &c, AT(8, 0));
    for (int64_t t = AT(8, 0); t <= AT(15, 0); t += 37) {
        pet_advance(&a, &c, t);
    }
    pet_advance(&a, &c, AT(15, 0));
    pet_advance(&b, &c, AT(15, 0));
    CHECK(memcmp(&a, &b, sizeof(a)) == 0);
}

static void test_need_low_event(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    new_pet(&s, &c, AT(8, 0));
    s.need[PET_NEED_SATIETY] = B->low_threshold + B->decay_awake_per_min[PET_NEED_SATIETY] - 1;
    CHECK(pet_advance(&s, &c, AT(8, 1)) & PET_EVENT_NEED_LOW);
    CHECK(!(pet_advance(&s, &c, AT(8, 2)) & PET_EVENT_NEED_LOW)); /* only on crossing */
}

static void test_clock_backwards_and_resets(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s, before;
    new_pet(&s, &c, AT(12, 0));
    pet_advance(&s, &c, AT(14, 0));
    before = s;

    /* backwards: rebase, nothing else changes */
    CHECK(pet_advance(&s, &c, AT(13, 0)) == PET_EVENT_CLOCK_BACK);
    CHECK(s.last_utc == AT(13, 0));
    CHECK(memcmp(s.need, before.need, sizeof(s.need)) == 0 && s.age_s == before.age_s);

    /* RTC reset to 2000-01-01 and to 1970-01-01 */
    s = before;
    CHECK(pet_advance(&s, &c, 946684800LL) == PET_EVENT_CLOCK_BACK);
    CHECK(memcmp(s.need, before.need, sizeof(s.need)) == 0);
    pet_advance(&s, &c, 946684800LL + HOUR); /* time runs normally from the new base */
    CHECK(s.age_s == before.age_s + HOUR);
    s = before;
    CHECK(pet_advance(&s, &c, 0) == PET_EVENT_CLOCK_BACK);
    CHECK(s.last_utc == 0);
    CHECK(pet_advance(&s, &c, INT64_MIN) == PET_EVENT_CLOCK_BACK);

    /* corrected clock afterwards (e.g. set by the parents): capped like any jump */
    uint32_t ev = pet_advance(&s, &c, AT(14, 0));
    CHECK(ev & PET_EVENT_CAPPED);
    CHECK(s.age_s == before.age_s + B->offline_age_cap_s);
}

static void test_offline_cap(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t a, b;

    /* one year offline == exactly the last 8 h, ending at the same time */
    new_pet(&a, &c, AT(12, 0) - 365 * DAY);
    uint32_t ev = pet_advance(&a, &c, AT(18, 0));
    CHECK(ev & PET_EVENT_CAPPED);
    new_pet(&b, &c, AT(10, 0)); /* 8 h before 18:00 */
    pet_advance(&b, &c, AT(18, 0));
    CHECK(memcmp(a.need, b.need, sizeof(a.need)) == 0);
    CHECK(a.age_s == B->offline_age_cap_s);
    CHECK(a.asleep == b.asleep);

    /* exactly 8 h is not capped */
    new_pet(&b, &c, AT(10, 0));
    CHECK(!(pet_advance(&b, &c, AT(18, 0)) & PET_EVENT_CAPPED));

    /* sanft: after any jump no need is below what 8 h awake would leave (with the lunch hunger
     * of a weekend: at most its window at its extra rate) */
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        const int32_t lunch = n == PET_NEED_SATIETY
                                  ? (B->lunch_at_min - B->lunch_from_min) * B->lunch_extra_per_min
                                  : 0;
        CHECK(a.need[n] >= PET_NEED_MAX - 8 * 60 * B->decay_awake_per_min[n] - lunch);
    }

    /* years into the future and the int64 limits: no crash, values in range */
    new_pet(&a, &c, AT(12, 0));
    pet_advance(&a, &c, 4102444800LL); /* 2100-01-01 */
    new_pet(&a, &c, INT64_MIN);
    ev = pet_advance(&a, &c, INT64_MAX);
    CHECK(ev & PET_EVENT_CAPPED);
    CHECK(a.last_utc <= INT64_MAX && a.last_utc > INT64_MAX - MIN);
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        CHECK(a.need[n] >= 0 && a.need[n] <= PET_NEED_MAX);
    }
    a.age_s = INT64_MAX - 10; /* saturates instead of overflowing */
    a.last_utc = 0;
    pet_advance(&a, &c, DAY);
    CHECK(a.age_s == INT64_MAX);
    CHECK(pet_advance(NULL, &c, 0) == 0 && pet_advance(&a, NULL, 0) == 0);
}

static void test_night_rest(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    new_pet(&s, &c, AT(19, 0));
    uint32_t ev = pet_advance(&s, &c, AT(19, 31));
    CHECK(ev & PET_EVENT_FELL_ASLEEP);
    CHECK(s.asleep && pet_mood(&s, AT(19, 31)) == PET_MOOD_SLEEPING);

    /* night: slow decay, energy recovers; wakes at 07:00 */
    int32_t sat = s.need[PET_NEED_SATIETY];
    s.need[PET_NEED_ENERGY] = 20000;
    ev = pet_advance(&s, &c, AT(19, 31) + 5 * HOUR);
    CHECK(!(ev & PET_EVENT_WOKE_UP));
    CHECK(s.need[PET_NEED_SATIETY] == sat - 5 * 60 * B->decay_asleep_per_min[PET_NEED_SATIETY]);
    CHECK(s.need[PET_NEED_ENERGY] > 20000);
    ev = pet_advance(&s, &c, AT(7, 1) + DAY);
    CHECK(ev & PET_EVENT_WOKE_UP);
    CHECK(!s.asleep);
    /* full after the night, minus the first awake minute 07:00-07:01 */
    CHECK(s.need[PET_NEED_ENERGY] == PET_NEED_MAX - B->decay_awake_per_min[PET_NEED_ENERGY]);
}

static void test_nap_and_exhaustion(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;

    /* "good night" during the day: sleeps until woken, even with full energy */
    new_pet(&s, &c, AT(14, 0));
    CHECK(pet_action(&s, &c, PET_ACTION_GOOD_NIGHT, AT(14, 0)) == PET_RESULT_OK && s.asleep);
    CHECK(s.put_to_bed);
    pet_advance(&s, &c, AT(18, 0));
    CHECK(s.asleep && s.need[PET_NEED_ENERGY] == PET_NEED_MAX);
    CHECK(pet_action(&s, &c, PET_ACTION_GOOD_MORNING, AT(18, 0)) == PET_RESULT_OK);
    CHECK(!s.asleep && !s.put_to_bed);

    /* put to bed in the evening: sleeps through the night, wakes at 07:00 */
    new_pet(&s, &c, AT(18, 0));
    pet_action(&s, &c, PET_ACTION_GOOD_NIGHT, AT(18, 0));
    pet_advance(&s, &c, AT(23, 0));
    CHECK(s.asleep);
    CHECK(pet_advance(&s, &c, AT(7, 1) + DAY) & PET_EVENT_WOKE_UP);
    CHECK(!s.asleep && !s.put_to_bed);

    /* exhaustion during the day: wakes by itself when energy is full (refill takes ~8 h, so
     * start in the morning to finish before the night rest) */
    new_pet(&s, &c, AT(8, 0));
    s.need[PET_NEED_ENERGY] = B->decay_awake_per_min[PET_NEED_ENERGY];
    CHECK(pet_advance(&s, &c, AT(8, 1)) & PET_EVENT_FELL_ASLEEP);
    CHECK(s.asleep && !s.put_to_bed);
    const int64_t full_min = PET_NEED_MAX / -B->decay_asleep_per_min[PET_NEED_ENERGY];
    for (int64_t t = AT(8, 1); t <= AT(8, 1) + (full_min - 1) * MIN; t += 10 * MIN) {
        pet_advance(&s, &c, t); /* steps below the 8 h offline cap, like a running device */
    }
    pet_advance(&s, &c, AT(8, 1) + (full_min - 1) * MIN);
    CHECK(s.asleep);
    CHECK(pet_advance(&s, &c, AT(8, 1) + (full_min + 1) * MIN) & PET_EVENT_WOKE_UP);

    /* exhaustion at night: never wakes before 07:00, even with full energy */
    new_pet(&s, &c, AT(18, 0));
    s.need[PET_NEED_ENERGY] = 0;
    pet_advance(&s, &c, AT(18, 1));
    CHECK(s.asleep && !s.put_to_bed);
    for (int64_t t = AT(18, 1); t <= AT(6, 59) + DAY; t += 10 * MIN) { /* running device */
        pet_advance(&s, &c, t);
    }
    pet_advance(&s, &c, AT(6, 59) + DAY);
    CHECK(s.asleep && s.need[PET_NEED_ENERGY] == PET_NEED_MAX);
    CHECK(pet_advance(&s, &c, AT(7, 1) + DAY) & PET_EVENT_WOKE_UP);

    /* shaking and good morning end a nap and clear "put to bed" */
    new_pet(&s, &c, AT(14, 0));
    pet_action(&s, &c, PET_ACTION_GOOD_NIGHT, AT(14, 0));
    CHECK(pet_action(&s, &c, PET_ACTION_SHAKE, AT(14, 12)) == PET_RESULT_OK && !s.asleep);
    CHECK(!s.put_to_bed);
    pet_action(&s, &c, PET_ACTION_GOOD_NIGHT, AT(14, 13));
    CHECK(pet_action(&s, &c, PET_ACTION_GOOD_MORNING, AT(14, 14)) == PET_RESULT_OK && !s.asleep);
}

static void test_stages(void)
{
    /* growing up is a scene (user, 2026-10-21): due on the 7th day and on the first monthly
     * birthday, but Kuboli only grows when the child taps (pet_grow) */
    pet_config_t c = pet_default_config();
    pet_state_t s;
    new_pet(&s, &c, AT(8, 0)); /* hatched on 2026-10-17 */
    CHECK(pet_stage(&s) == PET_STAGE_BABY && s.grown == PET_STAGE_BABY + 1);
    CHECK(pet_stage_due(&s, &c, AT(23, 59) + 6 * DAY) == PET_STAGE_BABY); /* Oct 23 */
    CHECK(pet_grow(&s, &c, AT(8, 0) + 6 * DAY) == PET_RESULT_INVALID);
    int64_t t = AT(0, 0) + 7 * DAY; /* 2026-10-24, the weekly birthday */
    pet_advance(&s, &c, t);
    CHECK(pet_stage_due(&s, &c, t) == PET_STAGE_CHILD);
    CHECK(pet_stage(&s) == PET_STAGE_BABY); /* waits for the tap */
    t += 3 * DAY;
    pet_advance(&s, &c, t);
    CHECK(pet_stage(&s) == PET_STAGE_BABY && pet_stage_due(&s, &c, t) == PET_STAGE_CHILD);
    CHECK(pet_grow(&s, &c, t) == PET_RESULT_OK && pet_stage(&s) == PET_STAGE_CHILD);
    CHECK(pet_grow(&s, &c, t) == PET_RESULT_INVALID); /* one step per tap, adult not due yet */
    const int64_t nov16 = AT(23, 0) + 30 * DAY, nov17 = AT(0, 0) + 31 * DAY;
    CHECK(pet_stage_due(&s, &c, nov16) == PET_STAGE_CHILD);
    CHECK(pet_stage_due(&s, &c, nov17) == PET_STAGE_ADULT); /* first monthly birthday */
    CHECK(pet_grow(&s, &c, nov17) == PET_RESULT_OK && pet_stage(&s) == PET_STAGE_ADULT);
    CHECK(pet_grow(&s, &c, nov17 + 400 * DAY) == PET_RESULT_INVALID); /* adult for good */
    CHECK(pet_stage_due(&s, &c, nov17 + 400 * DAY) == PET_STAGE_ADULT);

    /* a month without the birthday's day number: the last day counts (Jan 31 -> Feb 28) */
    pet_state_t m;
    new_pet(&m, &c, AT(8, 0));
    m.grown = PET_STAGE_CHILD + 1;
    const int64_t feb1 = 1801440000LL;                                /* 2027-02-01 00:00 UTC */
    m.hatch_utc = feb1 - DAY;                                         /* 2027-01-31 */
    CHECK(pet_stage_due(&m, &c, feb1 + 26 * DAY) == PET_STAGE_CHILD); /* Feb 27 */
    CHECK(pet_stage_due(&m, &c, feb1 + 27 * DAY) == PET_STAGE_ADULT); /* Feb 28 */

    /* a save from before (no stage field): the old age rule keeps what it showed */
    pet_state_t o;
    new_pet(&o, &c, AT(8, 0));
    o.grown = 0;
    o.age_s = 3 * DAY;
    CHECK(pet_stage(&o) == PET_STAGE_CHILD);
    pet_advance(&o, &c, AT(9, 0));
    CHECK(o.grown == PET_STAGE_CHILD + 1 && pet_stage(&o) == PET_STAGE_CHILD);
    o.grown = 0;
    o.age_s = 20 * DAY;
    pet_advance(&o, &c, AT(10, 0));
    CHECK(pet_stage(&o) == PET_STAGE_ADULT);

    /* still in the gift box: nothing to grow */
    pet_state_t g;
    pet_init(&g, &c, AT(8, 0));
    CHECK(pet_stage_due(&g, &c, AT(8, 0) + 40 * DAY) == PET_STAGE_BABY);
    CHECK(pet_grow(&g, &c, AT(8, 0) + 40 * DAY) == PET_RESULT_INVALID);
}

static void test_actions(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    const int64_t noon = AT(12, 0), night = AT(23, 0);
    new_pet(&s, &c, noon);
    s.comfort_ready_utc = INT64_MAX; /* comfort bonus is tested separately */

    /* feed */
    CHECK(pet_action(&s, &c, PET_ACTION_FEED, noon) == PET_RESULT_FULL);
    s.need[PET_NEED_SATIETY] = B->feed_full_at - 1;
    CHECK(pet_action(&s, &c, PET_ACTION_FEED, noon) == PET_RESULT_OK);
    CHECK(s.need[PET_NEED_SATIETY] == PET_NEED_MAX); /* clamped */
    CHECK(s.need[PET_NEED_HYGIENE] == PET_NEED_MAX - B->feed_hygiene);
    s.need[PET_NEED_SATIETY] = 0;
    CHECK(pet_action(&s, &c, PET_ACTION_FEED, night) == PET_RESULT_NIGHT);
    CHECK(s.need[PET_NEED_SATIETY] == 0);

    /* play */
    s.need[PET_NEED_ENERGY] = B->play_min_energy - 1;
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, noon) == PET_RESULT_TOO_TIRED);
    s.need[PET_NEED_ENERGY] = B->play_min_energy;
    s.need[PET_NEED_FUN] = 0;
    s.need[PET_NEED_SATIETY] = 1000; /* clamps at 0 */
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, noon) == PET_RESULT_OK);
    CHECK(s.need[PET_NEED_FUN] == B->play_fun);
    CHECK(s.need[PET_NEED_ENERGY] == B->play_min_energy - B->play_energy);
    CHECK(s.need[PET_NEED_SATIETY] == 0);
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, night) == PET_RESULT_NIGHT);

    /* clean */
    s.need[PET_NEED_HYGIENE] = 0;
    CHECK(pet_action(&s, &c, PET_ACTION_CLEAN, night) == PET_RESULT_NIGHT);
    CHECK(pet_action(&s, &c, PET_ACTION_CLEAN, noon) == PET_RESULT_OK);
    CHECK(s.need[PET_NEED_HYGIENE] == PET_NEED_MAX);
    CHECK(pet_is_clean(&s));
    CHECK(pet_action(&s, &c, PET_ACTION_CLEAN, noon) == PET_RESULT_FULL); /* like feeding */
    s.need[PET_NEED_HYGIENE] = B->clean_full_at - 1;
    CHECK(!pet_is_clean(&s) && pet_action(&s, &c, PET_ACTION_CLEAN, noon) == PET_RESULT_OK);

    /* stroke works at night without waking */
    s.asleep = 1;
    s.need[PET_NEED_FUN] = 0;
    CHECK(pet_action(&s, &c, PET_ACTION_PET, night) == PET_RESULT_OK);
    CHECK(s.asleep && s.need[PET_NEED_FUN] == B->pet_fun);

    /* shaking at night does nothing, good morning at night is declined */
    CHECK(pet_action(&s, &c, PET_ACTION_SHAKE, night) == PET_RESULT_NIGHT && s.asleep);
    CHECK(pet_action(&s, &c, PET_ACTION_GOOD_MORNING, night) == PET_RESULT_NIGHT && s.asleep);

    /* hard shake: dizzy for dizzy_s, also at night, no penalty */
    pet_state_t before = s;
    CHECK(pet_action(&s, &c, PET_ACTION_SHAKE_HARD, night) == PET_RESULT_OK);
    CHECK(pet_mood(&s, night) == PET_MOOD_DIZZY);
    CHECK(pet_mood(&s, night + B->dizzy_s - 1) == PET_MOOD_DIZZY);
    CHECK(pet_mood(&s, night + B->dizzy_s) == PET_MOOD_SLEEPING);
    CHECK(memcmp(s.need, before.need, sizeof(s.need)) == 0);
    CHECK(pet_action(&s, &c, PET_ACTION_SHAKE_HARD, INT64_MAX) == PET_RESULT_OK);
    CHECK(s.dizzy_until_utc == INT64_MAX);

    /* invalid input */
    CHECK(pet_action(&s, &c, PET_ACTION_COUNT, noon) == PET_RESULT_INVALID);
    CHECK(pet_action(&s, &c, (pet_action_t)200, noon) == PET_RESULT_INVALID);
    CHECK(pet_action(NULL, &c, PET_ACTION_FEED, noon) == PET_RESULT_INVALID);
    CHECK(pet_action(&s, NULL, PET_ACTION_FEED, noon) == PET_RESULT_INVALID);

    /* good night always works */
    s.asleep = 0;
    CHECK(pet_action(&s, &c, PET_ACTION_GOOD_NIGHT, noon) == PET_RESULT_OK && s.asleep);
}

static void test_pet_fun_cap(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    const int64_t noon = AT(12, 0);
    new_pet(&s, &c, noon);
    s.comfort_ready_utc = INT64_MAX;
    s.need[PET_NEED_FUN] = B->pet_fun_cap - B->pet_fun / 2;
    pet_action(&s, &c, PET_ACTION_PET, noon);
    CHECK(s.need[PET_NEED_FUN] == B->pet_fun_cap); /* stops at the cap */
    pet_action(&s, &c, PET_ACTION_PET, noon);
    CHECK(s.need[PET_NEED_FUN] == B->pet_fun_cap);
    s.need[PET_NEED_FUN] = B->pet_fun_cap + 1000; /* above the cap (from playing): unchanged */
    pet_action(&s, &c, PET_ACTION_PET, noon);
    CHECK(s.need[PET_NEED_FUN] == B->pet_fun_cap + 1000);
    s.need[PET_NEED_FUN] = B->pet_fun_cap; /* playing still fills beyond the cap */
    s.need[PET_NEED_ENERGY] = PET_NEED_MAX;
    pet_action(&s, &c, PET_ACTION_PLAY, noon);
    CHECK(s.need[PET_NEED_FUN] == B->pet_fun_cap + B->play_fun);

    /* the comfort bonus of a stroke is capped as well */
    new_pet(&s, &c, noon);
    s.need[PET_NEED_FUN] = B->very_low_threshold - 1; /* sad */
    s.need[PET_NEED_SATIETY] = B->pet_fun_cap;
    pet_action(&s, &c, PET_ACTION_PET, noon);
    CHECK(s.need[PET_NEED_FUN] <= B->pet_fun_cap);
}

static void test_comfort_bonus(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    const int64_t noon = AT(12, 0);

    /* sad (fun very low): first care brings the bonus, the next one within 2 h does not */
    new_pet(&s, &c, noon);
    s.need[PET_NEED_FUN] = 0;
    CHECK(pet_action(&s, &c, PET_ACTION_PET, noon) == PET_RESULT_OK);
    CHECK(s.need[PET_NEED_FUN] == B->pet_fun + B->comfort_fun);
    CHECK(s.comfort_ready_utc == noon + B->comfort_cooldown_s);
    s.need[PET_NEED_FUN] = 0;
    pet_action(&s, &c, PET_ACTION_PET, noon + B->comfort_cooldown_s - 1);
    CHECK(s.need[PET_NEED_FUN] == B->pet_fun);
    s.need[PET_NEED_FUN] = 0;
    pet_action(&s, &c, PET_ACTION_PET, noon + B->comfort_cooldown_s);
    CHECK(s.need[PET_NEED_FUN] == B->pet_fun + B->comfort_fun);

    /* not sad: no bonus, cooldown untouched */
    new_pet(&s, &c, noon);
    s.need[PET_NEED_SATIETY] = B->low_threshold - 1; /* only hungry */
    pet_action(&s, &c, PET_ACTION_FEED, noon);
    CHECK(s.need[PET_NEED_FUN] == PET_NEED_MAX && s.comfort_ready_utc == 0);

    /* declined actions and non-care actions give no bonus */
    new_pet(&s, &c, noon);
    s.need[PET_NEED_FUN] = 0;
    s.need[PET_NEED_ENERGY] = 0;
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, noon) == PET_RESULT_TOO_TIRED);
    CHECK(pet_action(&s, &c, PET_ACTION_SHAKE, noon) == PET_RESULT_OK);
    CHECK(pet_action(&s, &c, PET_ACTION_GOOD_NIGHT, noon) == PET_RESULT_OK);
    CHECK(s.need[PET_NEED_FUN] == B->shake_fun && s.comfort_ready_utc == 0);

    /* sad while asleep counts (sadness is about the needs); stroking does not wake */
    s.asleep = 1;
    s.need[PET_NEED_FUN] = 0;
    pet_action(&s, &c, PET_ACTION_PET, noon);
    CHECK(s.asleep && s.need[PET_NEED_FUN] == B->pet_fun + B->comfort_fun);

    /* cooldown saturates at the int64 limit */
    new_pet(&s, &c, noon);
    s.need[PET_NEED_FUN] = 0;
    pet_action(&s, &c, PET_ACTION_PET, INT64_MAX - 1);
    CHECK(s.comfort_ready_utc == INT64_MAX);
}

static void test_need_to_show(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    new_pet(&s, &c, AT(12, 0));
    CHECK(!pet_need_low(&s, PET_NEED_SATIETY));
    s.need[PET_NEED_SATIETY] = B->low_threshold - 1; /* 29.999 % rounds to 30 but is low */
    CHECK(pet_need_low(&s, PET_NEED_SATIETY) && pet_need_percent(&s, PET_NEED_SATIETY) == 30);
    CHECK(!pet_need_low(&s, PET_NEED_COUNT));

    /* energy is shown last, even when it is the lowest */
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = 25000;
    }
    s.need[PET_NEED_ENERGY] = 5000;
    s.need[PET_NEED_HYGIENE] = 20000;
    CHECK(pet_need_to_show(&s) == PET_NEED_HYGIENE);
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = 80000;
    }
    s.need[PET_NEED_ENERGY] = 5000;
    CHECK(pet_need_to_show(&s) == PET_NEED_ENERGY); /* the only low need */
    s.need[PET_NEED_ENERGY] = 70000;
    s.need[PET_NEED_FUN] = 60000;
    CHECK(pet_need_to_show(&s) == PET_NEED_FUN); /* nothing low: the lowest */
}

static void test_play_rest(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    const int64_t t0 = AT(10, 0) + 2 * DAY; /* Monday 2026-10-19: a weekday */
    new_pet(&s, &c, t0);
    CHECK(!pet_play_resting(&s, t0));
    /* the burst-ending play is still allowed, the next one is declined */
    for (int i = 0; i < B->play_burst_count; i++) {
        CHECK(pet_action(&s, &c, PET_ACTION_PLAY, t0 + i * 60) == PET_RESULT_OK);
    }
    const int64_t last = t0 + (B->play_burst_count - 1) * 60;
    CHECK(pet_play_resting(&s, last));
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, last + 60) == PET_RESULT_RESTING);
    CHECK(pet_action(&s, &c, PET_ACTION_FEED, last + 60) != PET_RESULT_RESTING);
    CHECK(pet_action(&s, &c, PET_ACTION_PET, last + 60) == PET_RESULT_OK); /* stroking goes on */
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, last + B->play_rest_s - 1) == PET_RESULT_RESTING);
    CHECK(!pet_play_resting(&s, last + B->play_rest_s));
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, last + B->play_rest_s) == PET_RESULT_OK);

    /* at the weekend more play in a row and a shorter rest (user, 2026-10-21) */
    const int64_t sat = AT(10, 0); /* Saturday 2026-10-17 */
    new_pet(&s, &c, sat);
    for (int i = 0; i < B->play_burst_count_weekend; i++) {
        s.need[PET_NEED_ENERGY] = PET_NEED_MAX;
        CHECK(pet_action(&s, &c, PET_ACTION_PLAY, sat + i * 60) == PET_RESULT_OK);
    }
    /* playing gets Kuboli a little dirty (user, 2026-10-21) */
    CHECK(s.need[PET_NEED_HYGIENE] == PET_NEED_MAX - B->play_burst_count_weekend * B->play_hygiene);
    const int64_t wlast = sat + (B->play_burst_count_weekend - 1) * 60;
    CHECK(B->play_burst_count_weekend > B->play_burst_count &&
          B->play_rest_weekend_s < B->play_rest_s);
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, wlast + 60) == PET_RESULT_RESTING);
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, wlast + B->play_rest_weekend_s) == PET_RESULT_OK);

    /* plays spread wider than the window never trigger a rest */
    new_pet(&s, &c, t0);
    for (int i = 0; i < 3 * B->play_burst_count; i++) {
        const int64_t t = t0 + i * (B->play_burst_window_s / (B->play_burst_count - 1));
        s.need[PET_NEED_ENERGY] = PET_NEED_MAX;
        CHECK(pet_action(&s, &c, PET_ACTION_PLAY, t) == PET_RESULT_OK);
    }

    /* clock going back starts a new burst instead of counting on */
    new_pet(&s, &c, t0);
    for (int i = 0; i < B->play_burst_count - 1; i++) {
        CHECK(pet_action(&s, &c, PET_ACTION_PLAY, t0) == PET_RESULT_OK);
    }
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, t0 - 3600) == PET_RESULT_OK);
    CHECK(!pet_play_resting(&s, t0 - 3600));
}

static void test_wash_partial(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    const int64_t noon = AT(12, 0);
    new_pet(&s, &c, noon);
    s.comfort_ready_utc = INT64_MAX;
    s.need[PET_NEED_HYGIENE] = 20000;
    CHECK(pet_wash(&s, &c, 30000, noon) == PET_RESULT_OK);
    CHECK(s.need[PET_NEED_HYGIENE] == 50000); /* rubbed a bit: the progress is kept */
    CHECK(pet_wash(&s, &c, 0, noon) == PET_RESULT_OK && s.need[PET_NEED_HYGIENE] == 50000);
    CHECK(pet_wash(&s, &c, -5, noon) == PET_RESULT_OK && s.need[PET_NEED_HYGIENE] == 50000);
    CHECK(pet_wash(&s, &c, PET_NEED_MAX, noon) == PET_RESULT_OK);
    CHECK(s.need[PET_NEED_HYGIENE] == PET_NEED_MAX);        /* clamped */
    CHECK(pet_wash(&s, &c, 1000, noon) == PET_RESULT_FULL); /* already clean */
    s.need[PET_NEED_HYGIENE] = 20000;
    CHECK(pet_wash(&s, &c, 30000, AT(23, 0)) == PET_RESULT_NIGHT);
    CHECK(s.need[PET_NEED_HYGIENE] == 20000);
    CHECK(pet_wash(NULL, &c, 1, noon) == PET_RESULT_INVALID);
    s.asleep = 1; /* napping by day: washing is declined, it keeps sleeping (user, 2026-10-21) */
    CHECK(pet_wash(&s, &c, 1000, noon) == PET_RESULT_NAPPING && s.asleep);
    CHECK(pet_action(&s, &c, PET_ACTION_FEED, noon) == PET_RESULT_NAPPING && s.asleep);
    CHECK(pet_action(&s, &c, PET_ACTION_PLAY, noon) == PET_RESULT_NAPPING && s.asleep);
    CHECK(pet_action(&s, &c, PET_ACTION_CLEAN, noon) == PET_RESULT_NAPPING && s.asleep);
    CHECK(pet_action(&s, &c, PET_ACTION_PET, noon) == PET_RESULT_OK && s.asleep); /* stroking */
    CHECK(pet_action(&s, &c, PET_ACTION_GOOD_MORNING, noon) == PET_RESULT_OK && !s.asleep);
    CHECK(pet_wash(&s, &c, 1000, noon) == PET_RESULT_OK); /* awake again: washing works */
    /* comfort bonus as for any care */
    new_pet(&s, &c, noon);
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = 5000;
    }
    s.comfort_ready_utc = 0;
    CHECK(pet_wash(&s, &c, 1000, noon) == PET_RESULT_OK);
    CHECK(s.need[PET_NEED_FUN] == 5000 + B->comfort_fun);
}

static void test_moods(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    const int64_t noon = AT(12, 0);
    new_pet(&s, &c, noon);
    CHECK(pet_mood(&s, noon) == PET_MOOD_HAPPY);
    s.need[PET_NEED_FUN] = B->happy_threshold - 1;
    CHECK(pet_mood(&s, noon) == PET_MOOD_CONTENT);

    static const pet_mood_t expected[PET_NEED_COUNT] = {PET_MOOD_HUNGRY, PET_MOOD_TIRED,
                                                        PET_MOOD_BORED, PET_MOOD_DIRTY};
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        new_pet(&s, &c, noon);
        s.need[n] = B->low_threshold - 1;
        CHECK(pet_mood(&s, noon) == expected[n]);
        s.need[n] = B->very_low_threshold - 1;
        CHECK(pet_mood(&s, noon) == PET_MOOD_SAD);
    }
    new_pet(&s, &c, noon);
    s.need[PET_NEED_FUN] = B->low_threshold - 1;
    s.need[PET_NEED_HYGIENE] = B->low_threshold - 1;
    CHECK(pet_mood(&s, noon) == PET_MOOD_SAD); /* two low needs */
    s.asleep = 1;
    CHECK(pet_mood(&s, noon) == PET_MOOD_SLEEPING);

    for (int m = 0; m < PET_MOOD_COUNT; m++) {
        CHECK(strcmp(pet_mood_name((pet_mood_t)m), "?") != 0);
    }
    CHECK(strcmp(pet_mood_name(PET_MOOD_COUNT), "?") == 0);
    CHECK(strcmp(pet_stage_name(PET_STAGE_ADULT), "adult") == 0);
    CHECK(strcmp(pet_stage_name(PET_STAGE_COUNT), "?") == 0);
}

static void test_balance_table(void)
{
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        CHECK(B->decay_awake_per_min[n] >= 0);
    }
    CHECK(B->decay_asleep_per_min[PET_NEED_ENERGY] < 0); /* sleep restores energy */
    CHECK(B->very_low_threshold < B->low_threshold && B->low_threshold < B->happy_threshold);
    CHECK(B->offline_decay_cap_s == 8 * HOUR); /* ADR 0003 */
    CHECK(B->offline_decay_cap_s % MIN == 0);
    CHECK(B->legacy_stage_s[PET_STAGE_BABY] == 0);
    CHECK(B->legacy_stage_s[PET_STAGE_CHILD] < B->legacy_stage_s[PET_STAGE_ADULT]);
    CHECK(B->grow_child_days == 7 && B->grow_adult_months == 1);
    CHECK(B->feed_full_at <= PET_NEED_MAX && B->play_min_energy > 0);
    CHECK(B->pet_fun_cap > B->low_threshold && B->pet_fun_cap < B->happy_threshold);
}

/* Teeth brushing (user, 2026-10-18/19): due after the night and after a big meal. */
static void test_teeth(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    new_pet(&s, &c, AT(12, 0));
    CHECK(!pet_teeth_due(&s));
    CHECK(pet_action(&s, &c, PET_ACTION_BRUSH, AT(12, 0)) == PET_RESULT_FULL); /* not due */

    /* 30 min before the night rest: the teeth are due (user, 2026-10-21) */
    pet_advance(&s, &c, AT(18, 59));
    CHECK(!pet_teeth_due(&s));
    pet_advance(&s, &c, AT(19, 1));
    CHECK(pet_teeth_due(&s));
    CHECK(pet_action(&s, &c, PET_ACTION_BRUSH, AT(19, 1)) == PET_RESULT_OK && !pet_teeth_due(&s));
    /* the night rest ends: the teeth are due */
    pet_advance(&s, &c, AT(20, 0));
    CHECK(!pet_teeth_due(&s));
    CHECK(pet_action(&s, &c, PET_ACTION_BRUSH, AT(20, 0)) == PET_RESULT_NIGHT);
    pet_advance(&s, &c, AT(24 + 7, 1));
    CHECK(pet_teeth_due(&s) && !s.asleep);
    s.need[PET_NEED_HYGIENE] = 50 * 1000;
    CHECK(pet_action(&s, &c, PET_ACTION_BRUSH, AT(24 + 7, 1)) == PET_RESULT_OK);
    CHECK(!pet_teeth_due(&s) && s.need[PET_NEED_HYGIENE] == 50 * 1000 + B->brush_hygiene);
    CHECK(pet_action(&s, &c, PET_ACTION_BRUSH, AT(24 + 7, 2)) == PET_RESULT_FULL);

    /* a big meal: meal_apples apples within meal_window_s */
    const int64_t t = AT(24 + 12, 0);
    pet_advance(&s, &c, t);
    for (int i = 0; i < B->meal_apples - 1; i++) {
        s.need[PET_NEED_SATIETY] = 10 * 1000;
        CHECK(pet_action(&s, &c, PET_ACTION_FEED, t + i * MIN) == PET_RESULT_OK);
    }
    CHECK(!pet_teeth_due(&s));
    s.need[PET_NEED_SATIETY] = 10 * 1000;
    CHECK(pet_action(&s, &c, PET_ACTION_FEED, t + 5 * MIN) == PET_RESULT_OK);
    CHECK(pet_teeth_due(&s));
    CHECK(pet_action(&s, &c, PET_ACTION_BRUSH, t + 6 * MIN) == PET_RESULT_OK);

    /* apples spread over more than the window are no big meal */
    const int64_t u = AT(24 + 15, 0);
    for (int i = 0; i < B->meal_apples; i++) {
        s.need[PET_NEED_SATIETY] = 10 * 1000;
        CHECK(pet_action(&s, &c, PET_ACTION_FEED, u + i * (B->meal_window_s + MIN)) ==
              PET_RESULT_OK);
    }
    CHECK(!pet_teeth_due(&s));
    CHECK(!pet_teeth_due(NULL));
}

/* The evening's teeth are due for the whole half hour before the night rest, once per evening
 * (board test 2026-10-24: the night rest was set back from a test value at 19:15, the minute
 * 19:00 had passed under the old setting and the teeth never came). */
static void test_teeth_evening_window(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    new_pet(&s, &c, AT(12, 0));
    /* at 16:31 a test night rest from 16:00 (no window before it); back to 19:30 at 19:15 */
    pet_advance(&s, &c, AT(16, 31));
    c.night_start_min = 16 * 60;
    pet_advance(&s, &c, AT(16, 32));
    CHECK(s.asleep && !pet_teeth_due(&s));
    pet_advance(&s, &c, AT(19, 15)); /* the device ran on under the test setting */
    c.night_start_min = 19 * 60 + 30;
    pet_advance(&s, &c, AT(19, 16));
    s.asleep = 0; /* woken by the moon button, as on the board */
    pet_advance(&s, &c, AT(19, 17));
    CHECK(pet_teeth_due(&s));
    /* brushed: no second time this evening */
    s.need[PET_NEED_HYGIENE] = 50 * 1000;
    CHECK(pet_action(&s, &c, PET_ACTION_BRUSH, AT(19, 18)) == PET_RESULT_OK);
    pet_advance(&s, &c, AT(19, 29));
    CHECK(!pet_teeth_due(&s));
    /* the next evening again, also when the night rest moves earlier inside the half hour */
    pet_advance(&s, &c, AT(24 + 7, 5));
    s.need[PET_NEED_HYGIENE] = 50 * 1000;
    CHECK(pet_action(&s, &c, PET_ACTION_BRUSH, AT(24 + 7, 5)) == PET_RESULT_OK); /* morning */
    c.night_start_min = 20 * 60;
    pet_advance(&s, &c, AT(24 + 19, 10));
    CHECK(!pet_teeth_due(&s));
    c.night_start_min = 19 * 60 + 30; /* at 19:10 the parents move it from 20:00 to 19:30 */
    pet_advance(&s, &c, AT(24 + 19, 11));
    CHECK(pet_teeth_due(&s));
    /* a night rest just after midnight: the window 23:50..00:20 crosses the day */
    pet_config_t m = pet_default_config();
    m.night_start_min = 20;
    m.night_end_min = 7 * 60;
    pet_state_t t;
    new_pet(&t, &m, AT(2 * 24 + 12, 0));
    pet_advance(&t, &m, AT(2 * 24 + 23, 49));
    CHECK(!pet_teeth_due(&t));
    pet_advance(&t, &m, AT(2 * 24 + 23, 51));
    CHECK(pet_teeth_due(&t));
    t.need[PET_NEED_HYGIENE] = 50 * 1000;
    CHECK(pet_action(&t, &m, PET_ACTION_BRUSH, AT(2 * 24 + 23, 55)) == PET_RESULT_OK);
    pet_advance(&t, &m, AT(3 * 24, 10)); /* after midnight, still the same evening */
    CHECK(!pet_teeth_due(&t));
}

/* Pre-stage (user, 2026-10-19): a new Kuboli waits in its gift box; no time passes for it. */
static void test_gift(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    pet_init(&s, &c, AT(10, 0));
    CHECK(pet_unhatched(&s) && !pet_unhatched(NULL));
    CHECK(pet_advance(&s, &c, AT(10, 0) + 3 * DAY) == 0); /* days in the box: nothing happens */
    CHECK(s.age_s == 0 && s.need[PET_NEED_SATIETY] == PET_NEED_MAX &&
          s.last_utc == AT(10, 0) + 3 * DAY);
    CHECK(pet_action(&s, &c, PET_ACTION_FEED, AT(14, 0)) == PET_RESULT_INVALID);
    CHECK(pet_wash(&s, &c, 1000, AT(14, 0)) == PET_RESULT_INVALID);
    CHECK(pet_action(&s, &c, PET_ACTION_HATCH, AT(14, 0)) == PET_RESULT_OK);
    CHECK(!pet_unhatched(&s) && !s.asleep && s.last_utc == AT(14, 0));
    CHECK(s.hatch_utc == AT(14, 0) && pet_hatch_utc(&s) == AT(14, 0));
    CHECK(pet_action(&s, &c, PET_ACTION_HATCH, AT(14, 0)) == PET_RESULT_INVALID); /* once */
    pet_advance(&s, &c, AT(15, 0));
    CHECK(s.age_s == HOUR && s.need[PET_NEED_SATIETY] < PET_NEED_MAX); /* life has begun */
    /* unwrapped during the night rest: the baby falls asleep at once */
    pet_init(&s, &c, AT(22, 0));
    CHECK(pet_action(&s, &c, PET_ACTION_HATCH, AT(22, 0)) == PET_RESULT_OK && s.asleep);
    /* a save from before the hatch time existed: estimated from the age */
    s.hatch_utc = 0;
    s.last_utc = AT(48, 0);
    s.age_s = 2 * DAY;
    CHECK(pet_hatch_utc(&s) == AT(0, 0));
    CHECK(pet_hatch_utc(NULL) == 0);
    /* the first advance fixes the estimate, so a clock set forward does not move it */
    s.asleep = 0;
    pet_advance(&s, &c, AT(48, 0) + 7 * DAY);
    CHECK(s.hatch_utc == AT(0, 0) && pet_hatch_utc(&s) == AT(0, 0));
}

/* Stars and themes (user, 2026-10-19). */
static void test_stars_themes(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    new_pet(&s, &c, AT(19, 0));
    /* a well cared-for day (its last half hour): fed, never sad, nothing low at 19:30 */
    s.need[PET_NEED_SATIETY] = 60 * 1000;
    CHECK(pet_action(&s, &c, PET_ACTION_FEED, AT(19, 0)) == PET_RESULT_OK && s.day_cared);
    pet_advance(&s, &c, AT(19, 31));
    CHECK(s.star_pending == 1 && s.stars == 0 && !s.day_cared && !s.day_sad);
    CHECK(pet_claim_star(&s) == PET_RESULT_OK && s.stars == 1 && s.star_pending == 0);
    CHECK(pet_claim_star(&s) == PET_RESULT_INVALID);

    /* a day without any care: no star (and it gets hungry and sad anyway) */
    pet_advance(&s, &c, AT(24 + 19, 31));
    CHECK(s.star_pending == 0);

    /* a sad day: no star even with care */
    pet_advance(&s, &c, AT(48 + 8, 0));
    pet_action(&s, &c, PET_ACTION_PET, AT(48 + 8, 0));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = 2 * 1000; /* sad */
    }
    pet_advance(&s, &c, AT(48 + 8, 5));
    CHECK(s.day_sad);
    pet_advance(&s, &c, AT(48 + 19, 31));
    CHECK(s.star_pending == 0 && !s.day_sad);

    /* themes: classic is free, the others cost stars and are spent */
    CHECK(pet_theme_unlocked(&s, PET_THEME_CLASSIC) && !pet_theme_unlocked(&s, PET_THEME_HAMSTER));
    CHECK(pet_theme_price(PET_THEME_HAMSTER) == 4 && pet_theme_price(PET_THEME_COUNT) == -1);
    s.stars = 3;
    CHECK(pet_unlock_theme(&s, PET_THEME_HAMSTER) == PET_RESULT_NO_STARS && s.stars == 3);
    s.stars = 5;
    CHECK(pet_unlock_theme(&s, PET_THEME_HAMSTER) == PET_RESULT_OK && s.stars == 1);
    CHECK(pet_unlock_theme(&s, PET_THEME_HAMSTER) == PET_RESULT_INVALID); /* already */
    /* the look: two changes a day, animal and colour together are one (user, 2026-12-03) */
    const int64_t d3 = AT(72 + 9, 0), d4 = AT(96 + 0, 1);
    pet_state_t x = s;
    x.stars = 1;
    CHECK(pet_look_changes_left(&x, &c, d3) == 2);
    CHECK(pet_wear_look(&x, &c, PET_THEME_KITTEN, PET_COLOR_ORANGE, d3) == PET_RESULT_NO_STARS);
    CHECK(pet_wear_look(&x, &c, PET_THEME_HAMSTER, PET_COLOR_ORANGE, d3) == PET_RESULT_OK &&
          x.theme == PET_THEME_HAMSTER && x.stars == 1 && pet_look_changes_left(&x, &c, d3) == 1);
    CHECK(pet_wear_look(&x, &c, PET_THEME_HAMSTER, PET_COLOR_ORANGE, d3) == PET_RESULT_OK &&
          pet_look_changes_left(&x, &c, d3) == 1); /* worn already */
    CHECK(pet_wear_look(&x, &c, PET_THEME_HAMSTER, PET_COLOR_BLUE, d3) == PET_RESULT_NO_STARS &&
          x.color == PET_COLOR_ORANGE && x.stars == 1 && pet_look_changes_left(&x, &c, d3) == 1);
    x.stars = 9;
    CHECK(pet_look_price(&x, PET_THEME_KITTEN, PET_COLOR_BLUE) == 8 &&
          pet_look_price(&x, PET_THEME_HAMSTER, PET_COLOR_BLUE) == 2 &&
          pet_look_price(&x, PET_THEME_CLASSIC, PET_COLOR_ORANGE) == 0 &&
          pet_look_price(&x, PET_THEME_BLUE, PET_COLOR_ORANGE) == -1 &&
          pet_look_price(&x, PET_THEME_CLASSIC, PET_COLOR_COUNT) == -1);
    CHECK(pet_wear_look(&x, &c, PET_THEME_KITTEN, PET_COLOR_BLUE, d3) == PET_RESULT_OK &&
          x.theme == PET_THEME_KITTEN && x.color == PET_COLOR_BLUE && x.stars == 1 &&
          pet_look_changes_left(&x, &c, d3) == 0);
    CHECK(pet_color_unlocked(&x, PET_COLOR_BLUE) && !pet_color_unlocked(&x, PET_COLOR_GREEN) &&
          pet_color_unlocked(&x, PET_COLOR_ORANGE) && !pet_color_unlocked(&x, PET_COLOR_COUNT) &&
          pet_look_price(&x, PET_THEME_HAMSTER, PET_COLOR_BLUE) == 0); /* for every animal */
    /* a third time: not worn today, but bought (user, 2026-12-03: children would not understand
     * why they may not buy) */
    x.stars = 1;
    CHECK(pet_wear_look(&x, &c, PET_THEME_HAMSTER, PET_COLOR_GREEN, d3) == PET_RESULT_NO_STARS &&
          x.stars == 1 && !pet_color_unlocked(&x, PET_COLOR_GREEN));
    x.stars = 9;
    CHECK(pet_wear_look(&x, &c, PET_THEME_HAMSTER, PET_COLOR_GREEN, d3) == PET_RESULT_TOMORROW &&
          x.stars == 7 && pet_color_unlocked(&x, PET_COLOR_GREEN) && x.theme == PET_THEME_KITTEN &&
          x.color == PET_COLOR_BLUE && pet_look_changes_left(&x, &c, d3) == 0);
    CHECK(pet_wear_look(&x, &c, PET_THEME_HAMSTER, PET_COLOR_GREEN, d3) == PET_RESULT_TOMORROW &&
          x.stars == 7 && x.theme == PET_THEME_KITTEN); /* paid once */
    CHECK(pet_wear_look(&x, &c, PET_THEME_KITTEN, PET_COLOR_BLUE, d3) == PET_RESULT_OK);
    CHECK(pet_look_changes_left(&x, &c, d4) == 2); /* the next day */
    CHECK(pet_wear_look(&x, &c, PET_THEME_CLASSIC, PET_COLOR_BLUE, d4) == PET_RESULT_OK &&
          pet_look_changes_left(&x, &c, d4) == 1);
    CHECK(pet_wear_look(&x, &c, PET_THEME_BLUE, PET_COLOR_ORANGE, d4) == PET_RESULT_INVALID &&
          pet_wear_look(&x, &c, PET_THEME_CLASSIC, PET_COLOR_COUNT, d4) == PET_RESULT_INVALID &&
          pet_wear_look(NULL, &c, PET_THEME_CLASSIC, PET_COLOR_ORANGE, d4) == PET_RESULT_INVALID &&
          pet_wear_look(&x, NULL, PET_THEME_CLASSIC, PET_COLOR_ORANGE, d4) == PET_RESULT_INVALID);
    /* looks from before: a colour was a theme */
    x.themes = 1u << PET_THEME_GREEN;
    x.theme = PET_THEME_GREEN;
    x.color = PET_COLOR_ORANGE;
    for (int n = 0; n < 2; n++) {
        pet_look_normalize(&x);
        CHECK(x.theme == PET_THEME_CLASSIC && x.color == PET_COLOR_GREEN);
    }
    x.themes = 1u << PET_THEME_PUPPY;
    x.theme = PET_THEME_PUPPY;
    pet_look_normalize(&x);
    CHECK(x.theme == PET_THEME_PUPPY && x.color == PET_COLOR_ORANGE); /* green is not owned */
    x.theme = x.color = x.theme_changes = 200;
    pet_look_normalize(&x);
    CHECK(x.theme == PET_THEME_CLASSIC && x.color == PET_COLOR_ORANGE &&
          x.theme_changes == PET_LOOK_CHANGES);
    /* unclaimed stars are kept, up to a limit */
    s.star_pending = B->star_pending_max;
    pet_advance(&s, &c, AT(96 + 19, 0));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = PET_NEED_MAX;
    }
    s.day_cared = 1;
    s.day_sad = 0;
    pet_advance(&s, &c, AT(96 + 19, 31));
    CHECK(s.star_pending == B->star_pending_max);
}

/* An evening without any reason against a star: all needs full, never sad, petted at 19:00. */
static void good_evening(pet_state_t *s, const pet_config_t *c, int day)
{
    pet_advance(s, c, AT(24 * day + 19, 0));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s->need[n] = PET_NEED_MAX;
    }
    s->day_sad = 0;
    s->day_sad_min = 0;
    s->day_sad_needs = 0;
    s->sad_run_min = 0;
    s->day_sad_long = 0;
    CHECK(pet_action(s, c, PET_ACTION_PET, AT(24 * day + 19, 0)) == PET_RESULT_OK);
}

/* Comfort counts (user, 2026-11-02, after two afternoons in the diary): a sadness ended within
 * 2 h keeps the star, the diary says it was comforted; one that lasts 2 h costs it. */
static void test_star_comfort(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    const int32_t d0 = (int32_t)(T0 / DAY);
    new_pet(&s, &c, AT(13, 0));
    CHECK(pet_action(&s, &c, PET_ACTION_PET, AT(13, 0)) == PET_RESULT_OK);

    /* day 0: hungry from 14:00, a nap, fed at 15:50 (90 min awake): comforted, the star stays */
    pet_advance(&s, &c, AT(14, 0));
    s.need[PET_NEED_SATIETY] = PCT(5);
    pet_advance(&s, &c, AT(15, 0));
    const uint8_t before_nap = s.sad_run_min;
    s.asleep = s.put_to_bed = 1; /* a nap pauses the count, it does not end the sadness */
    pet_advance(&s, &c, AT(15, 20));
    CHECK(s.sad_run_min == before_nap && before_nap >= 55);
    s.asleep = s.put_to_bed = 0;
    pet_advance(&s, &c, AT(15, 50));
    CHECK(s.day_sad && !s.day_sad_long && s.sad_run_min >= 85 && s.sad_run_min <= 90);
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = PET_NEED_MAX;
    }
    pet_advance(&s, &c, AT(15, 51));
    CHECK(s.sad_run_min == 0 && s.day_sad && !s.day_sad_long);
    good_evening(&s, &c, 0);
    s.day_sad = 1; /* good_evening clears the day's marks: the afternoon's stay */
    s.day_sad_min = 14 * 60;
    pet_advance(&s, &c, AT(19, 31));
    CHECK(s.diary[0].day == d0 && s.diary[0].flags == (PET_DIARY_STAR | PET_DIARY_SAD) &&
          s.diary[0].sad_min == 14 * 60 && s.star_pending == 1);

    /* day 1: two sadnesses of an hour each, both comforted: a star */
    for (int k = 0; k < 2; k++) {
        pet_advance(&s, &c, AT(24 + 10 + 3 * k, 0));
        for (int n = 0; n < PET_NEED_COUNT; n++) {
            s.need[n] = PET_NEED_MAX;
        }
        s.need[PET_NEED_FUN] = PCT(5);
        pet_advance(&s, &c, AT(24 + 11 + 3 * k, 0));
        CHECK(s.day_sad && !s.day_sad_long);
        s.need[PET_NEED_FUN] = PET_NEED_MAX;
        pet_advance(&s, &c, AT(24 + 11 + 3 * k, 1));
    }
    pet_advance(&s, &c, AT(24 + 19, 0));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = PET_NEED_MAX;
    }
    CHECK(pet_action(&s, &c, PET_ACTION_PET, AT(24 + 19, 0)) == PET_RESULT_OK);
    pet_advance(&s, &c, AT(24 + 19, 31));
    CHECK(s.diary[0].day == d0 + 1 && s.diary[0].flags == (PET_DIARY_STAR | PET_DIARY_SAD));

    /* day 2: hungry from 14:00 until 16:05 (2 h 5 min): no star, the diary says from when */
    pet_advance(&s, &c, AT(48 + 14, 0));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = PET_NEED_MAX;
    }
    s.need[PET_NEED_SATIETY] = PCT(5);
    pet_advance(&s, &c, AT(48 + 15, 59));
    CHECK(!s.day_sad_long);
    pet_advance(&s, &c, AT(48 + 16, 5));
    CHECK(s.day_sad_long && s.day_sad_min >= 14 * 60 && s.day_sad_min <= 14 * 60 + 1);
    pet_advance(&s, &c, AT(48 + 19, 0));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = PET_NEED_MAX;
    }
    CHECK(pet_action(&s, &c, PET_ACTION_PET, AT(48 + 19, 0)) == PET_RESULT_OK);
    pet_advance(&s, &c, AT(48 + 19, 31));
    CHECK(s.diary[0].day == d0 + 2 && s.diary[0].flags == PET_DIARY_SAD &&
          s.diary[0].sad_min == s.diary[0].sad_min && s.diary[0].sad_min >= 14 * 60 &&
          s.diary[0].sad_min <= 14 * 60 + 1);
    CHECK(!s.day_sad_long && s.sad_run_min == 0); /* the next day starts afresh */

    /* the night ends a sadness: sad into the night rest, it does not carry into the morning */
    s.need[PET_NEED_SATIETY] = PCT(5);
    pet_advance(&s, &c, AT(72 + 18, 30));
    CHECK(s.sad_run_min > 0);
    pet_advance(&s, &c, AT(72 + 19, 31));
    CHECK(s.sad_run_min == 0 && !s.day_sad_long);
}

/* Star diary (2026-10-29, "no star in the last days"): each evening's verdict and why. */
/* Put to bed before the night rest (nursery, school: user, 2026-11-21): the day is still judged
 * at 19:30, and that change is reported, so the board saves it before the night's deep sleep
 * (device 1, 16-20 Nov: no diary entry and no star, the night's restart loaded the old save) */
static void test_day_end_when_put_to_bed(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    const int32_t d0 = (int32_t)(T0 / DAY);
    new_pet(&s, &c, AT(15, 0));
    good_evening(&s, &c, 0);
    CHECK(pet_action(&s, &c, PET_ACTION_GOOD_NIGHT, AT(19, 5)) == PET_RESULT_OK);
    CHECK(s.asleep && s.put_to_bed);
    pet_advance(&s, &c, AT(19, 29));
    const uint32_t ev = pet_advance(&s, &c, AT(19, 31));
    CHECK(ev & PET_EVENT_DAY_ENDED); /* reported although it fell asleep long before */
    CHECK(s.diary[0].day == d0 && s.diary[0].flags == PET_DIARY_STAR);
}

/* Off longer than the catch-up cap (8 h) across the start of the night rest: the evening is
 * still judged, for its own day (the night's deep sleep after an early bedtime, a flat battery) */
static void test_day_end_after_a_long_gap(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    const int32_t d0 = (int32_t)(T0 / DAY);
    new_pet(&s, &c, AT(15, 0));
    good_evening(&s, &c, 0);
    CHECK(pet_action(&s, &c, PET_ACTION_GOOD_NIGHT, AT(19, 5)) == PET_RESULT_OK);
    const uint32_t ev = pet_advance(&s, &c, AT(24 + 6, 31)); /* 11.5 h in one go */
    CHECK(ev & PET_EVENT_CAPPED);
    CHECK(ev & PET_EVENT_DAY_ENDED);
    CHECK(s.diary[0].day == d0 && s.diary[0].flags == PET_DIARY_STAR && s.star_pending == 1);
    CHECK(s.diary[1].flags == 0); /* one evening, once */
    /* a gap of several days: one entry for the first evening, none invented for the others */
    pet_advance(&s, &c, AT(24 * 4 + 16, 0)); /* the simulated hours begin after 07:00 */
    CHECK(s.diary[0].day == d0 + 1 && s.diary[1].day == d0 && s.diary[2].flags == 0);
    CHECK(!s.asleep && !s.put_to_bed); /* the night rest ended in the gap: awake by day */
}

/* Saves from the bug of v0.17.0-v0.18.0: evenings were not judged, so the day's fields (sad since
 * 12:08...) stayed from an older day and would cost the next star. Loaded by day with yesterday's
 * evening missing from the diary, they are reset; care stays (it may be this morning's). */
static void test_stale_day_repaired(void)
{
    pet_config_t c = pet_default_config();
    const int32_t today = (int32_t)(T0 / DAY) + 5;
    pet_state_t s;
    new_pet(&s, &c, AT(8, 0));
    s.diary[0].day = today - 3; /* the last judged evening: three days ago */
    s.diary[0].flags = PET_DIARY_STAR;
    s.day_sad = s.day_sad_long = 1;
    s.day_sad_min = 12 * 60 + 8;
    s.day_cared = 1;
    s.last_utc = AT(24 * 5 + 7, 2); /* saved this morning, after the night rest */
    CHECK(pet_repair_stale_day(&s, &c, AT(24 * 5 + 7, 10)));
    CHECK(!s.day_sad && !s.day_sad_long && s.day_sad_min == 0 && s.day_cared);
    CHECK(!pet_repair_stale_day(&s, &c, AT(24 * 5 + 7, 20))); /* nothing stale left */

    /* yesterday's evening is there: today's fields are today's */
    s.diary[0].day = today - 1;
    s.day_sad = s.day_sad_long = 1;
    CHECK(!pet_repair_stale_day(&s, &c, AT(24 * 5 + 10, 0)) && s.day_sad_long);
    /* an evening lies between the save and now: the catch-up judges it with the real fields */
    s.diary[0].day = today - 3;
    s.last_utc = AT(24 * 4 + 18, 0);
    CHECK(!pet_repair_stale_day(&s, &c, AT(24 * 5 + 10, 0)) && s.day_sad_long);
    /* loaded in the night: not now either (the evening was today) */
    s.last_utc = AT(24 * 5 + 20, 0);
    CHECK(!pet_repair_stale_day(&s, &c, AT(24 * 5 + 21, 0)) && s.day_sad_long);
    /* a new pet has no diary yet */
    pet_state_t n;
    new_pet(&n, &c, AT(24 * 5 + 7, 5));
    n.day_sad = 1;
    CHECK(!pet_repair_stale_day(&n, &c, AT(24 * 5 + 7, 10)) && n.day_sad);
}

static void test_star_diary(void)
{
    pet_config_t c = pet_default_config();
    pet_state_t s;
    const int32_t d0 = (int32_t)(T0 / DAY);
    new_pet(&s, &c, AT(19, 0));
    CHECK(s.diary[0].flags == 0); /* empty */

    /* day 0: a star */
    good_evening(&s, &c, 0);
    pet_advance(&s, &c, AT(19, 31));
    CHECK(s.diary[0].day == d0 && s.diary[0].flags == PET_DIARY_STAR && s.diary[1].flags == 0);
    pet_advance(&s, &c, AT(24 + 18, 0)); /* nothing is written during the night or the day */
    CHECK(s.diary[0].day == d0 && s.diary[1].flags == 0);

    /* day 1: no care at all */
    pet_advance(&s, &c, AT(24 + 19, 31));
    CHECK(s.diary[0].day == d0 + 1 && (s.diary[0].flags & PET_DIARY_UNCARED) &&
          !(s.diary[0].flags & PET_DIARY_STAR));
    CHECK(s.diary[1].day == d0 && s.diary[1].flags == PET_DIARY_STAR);
    CHECK(!s.day_sad && s.day_sad_min == 0 && s.day_sad_needs == 0); /* the next day starts */

    /* day 2: sad in the morning (hungry and very bored); the first moment and its needs count */
    pet_advance(&s, &c, AT(48 + 8, 0));
    CHECK(s.day_sad && s.day_sad_min == 7 * 60); /* woke up sad after the day without care */
    s.day_sad = 0;
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = PET_NEED_MAX;
    }
    s.need[PET_NEED_SATIETY] = PCT(25);
    s.need[PET_NEED_FUN] = PCT(5);
    pet_advance(&s, &c, AT(48 + 8, 5));
    const uint8_t sad_needs =
        (1u << PET_NEED_SATIETY) | (1u << PET_NEED_FUN) | (1u << (4 + PET_NEED_FUN));
    CHECK(s.day_sad && s.day_sad_min >= 8 * 60 && s.day_sad_min < 8 * 60 + 5);
    CHECK(s.day_sad_needs == sad_needs);
    const uint16_t first = s.day_sad_min;
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = PET_NEED_MAX;
    }
    pet_advance(&s, &c, AT(48 + 12, 0));
    s.need[PET_NEED_HYGIENE] = PCT(5); /* sad again later: the first moment stays ... */
    pet_advance(&s, &c, AT(48 + 12, 5));
    CHECK(s.day_sad_min == first && s.day_sad_needs == sad_needs && !s.day_sad_long);
    /* ... until a sadness lasts 2 h: then the diary tells when that one began (2026-11-02) */
    pet_advance(&s, &c, AT(48 + 14, 10));
    CHECK(s.day_sad_long && s.day_sad_min >= 12 * 60 && s.day_sad_min <= 12 * 60 + 5);
    const uint16_t long_from = s.day_sad_min;
    pet_advance(&s, &c, AT(48 + 19, 0));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = PET_NEED_MAX;
    }
    CHECK(pet_action(&s, &c, PET_ACTION_PET, AT(48 + 19, 0)) == PET_RESULT_OK);
    pet_advance(&s, &c, AT(48 + 19, 31));
    CHECK(s.diary[0].day == d0 + 2 && s.diary[0].flags == PET_DIARY_SAD &&
          s.diary[0].sad_min == long_from && s.diary[0].low_needs == 0);

    /* day 3: cared for and never sad, but tired at bedtime */
    good_evening(&s, &c, 3);
    pet_advance(&s, &c, AT(72 + 19, 29));
    s.need[PET_NEED_ENERGY] = PCT(20); /* one low need is not sad */
    pet_advance(&s, &c, AT(72 + 19, 31));
    CHECK(s.diary[0].day == d0 + 3 && s.diary[0].flags == PET_DIARY_LOW &&
          s.diary[0].low_needs == (1u << PET_NEED_ENERGY) && s.diary[0].sad_min == 0 &&
          s.diary[0].sad_needs == 0);

    /* day 4: earned, but a week of stars is still waiting */
    s.star_pending = B->star_pending_max;
    good_evening(&s, &c, 4);
    pet_advance(&s, &c, AT(96 + 19, 31));
    CHECK(s.diary[0].day == d0 + 4 && s.diary[0].flags == PET_DIARY_FULL &&
          s.star_pending == B->star_pending_max);

    /* a week is kept, newest first */
    s.star_pending = 0;
    for (int day = 5; day < 10; day++) {
        good_evening(&s, &c, day);
        pet_advance(&s, &c, AT(24 * day + 19, 31));
    }
    for (int i = 0; i < PET_DIARY_DAYS; i++) {
        CHECK(s.diary[i].day == d0 + 9 - i);
    }
    CHECK(s.diary[0].flags == PET_DIARY_STAR && s.diary[PET_DIARY_DAYS - 1].flags == PET_DIARY_LOW);
    CHECK(s.star_pending == 5);
}

/* Odd inputs (ADR 0019, step 11): a clock near 1970 with a negative offset (an RTC that lost
 * its time), an unknown action, missing arguments. */
static void test_odd_inputs(void)
{
    pet_config_t c = pet_default_config();
    c.utc_offset_min = -60;
    CHECK(pet_is_night(&c, 0)); /* 1969-12-31 23:00 local: night rest */
    CHECK(!pet_is_night(&c, 12 * 3600 + 3600));
    pet_state_t s;
    new_pet(&s, &c, 10 * 3600);
    s.unhatched = 0;
    for (int64_t t = 10 * 3600; t < 10 * 86400; t += 3 * 3600) { /* days of the week 1970 */
        pet_advance(&s, &c, t);
        pet_action(&s, &c, PET_ACTION_PLAY, t);
    }
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        CHECK(s.need[n] >= 0 && s.need[n] <= PET_NEED_MAX);
    }
    CHECK(pet_action(&s, &c, (pet_action_t)99, 11 * 86400) == PET_RESULT_INVALID);
    CHECK(pet_grow(NULL, &c, 0) == PET_RESULT_INVALID);
    CHECK(pet_grow(&s, NULL, 0) == PET_RESULT_INVALID);
}

/* Lunch hunger at the weekend (user, 2026-10-22): from 10:30 a line falls from 100 % to 50 % at
 * 12:00; satiety above it sinks faster until it meets it. So a late breakfast still makes
 * Kuboli hungry at noon; an early one changes nothing; weekdays and naps neither. */
static int32_t satiety_at_noon(int64_t day0, int breakfast_h, int breakfast_m, bool nap)
{
    const pet_config_t c = pet_default_config();
    pet_state_t s;
    new_pet(&s, &c, day0 + 7 * HOUR);
    pet_advance(&s, &c, day0 + breakfast_h * HOUR + breakfast_m * MIN);
    s.asleep = 0;
    s.need[PET_NEED_SATIETY] = PET_NEED_MAX - 1000;         /* 99 %: fed to the full */
    s.need[PET_NEED_ENERGY] = nap ? PCT(20) : PET_NEED_MAX; /* tired: the nap lasts */
    if (nap) {
        pet_advance(&s, &c, day0 + 10 * HOUR);
        s.asleep = 1;
    }
    pet_advance(&s, &c, day0 + 12 * HOUR);
    return s.need[PET_NEED_SATIETY];
}

static void test_lunch_hunger(void)
{
    const int64_t sat = T0, mon = T0 + 2 * DAY;
    /* breakfast at 9 at the weekend: about 50 % at noon (without the rule ~69 %) */
    const int32_t late = satiety_at_noon(sat, 9, 0, false);
    CHECK(late >= PCT(45) && late <= PCT(55));
    /* the same on a Monday: unchanged, 3 h of 10 %/h */
    CHECK(satiety_at_noon(mon, 9, 0, false) ==
          PET_NEED_MAX - 1000 - 180 * B->decay_awake_per_min[PET_NEED_SATIETY]);
    /* an early breakfast (07:00): below the line all the time, the same as on a weekday */
    CHECK(satiety_at_noon(sat, 7, 0, false) == satiety_at_noon(mon, 7, 0, false));
    /* 07:30: 54 % at noon on a weekday, the line pulls it to 50 % in the last minutes */
    const int32_t half_past = satiety_at_noon(sat, 7, 30, false);
    CHECK(half_past >= PCT(49) && half_past <= PCT(51));
    /* fed at 11:45: a little faster, but no drop to 50 % in 15 min */
    const int32_t snack = satiety_at_noon(sat, 11, 45, false);
    CHECK(snack > PCT(85) &&
          snack < PET_NEED_MAX - 1000 - 15 * B->decay_awake_per_min[PET_NEED_SATIETY]);
    /* a nap over lunch: asleep, no lunch hunger */
    CHECK(satiety_at_noon(sat, 9, 0, true) == satiety_at_noon(mon, 9, 0, true));
}

void test_pet(void)
{
    test_lunch_hunger();
    test_odd_inputs();
    test_night_window();
    test_night_left();
    test_day_end_when_put_to_bed();
    test_day_end_after_a_long_gap();
    test_stale_day_repaired();
    test_init_and_percent();
    test_awake_decay_and_remainder();
    test_need_low_event();
    test_clock_backwards_and_resets();
    test_offline_cap();
    test_night_rest();
    test_nap_and_exhaustion();
    test_stages();
    test_actions();
    test_comfort_bonus();
    test_pet_fun_cap();
    test_need_to_show();
    test_play_rest();
    test_wash_partial();
    test_teeth_evening_window();
    test_teeth();
    test_gift();
    test_stars_themes();
    test_star_diary();
    test_star_comfort();
    test_moods();
    test_balance_table();
}
