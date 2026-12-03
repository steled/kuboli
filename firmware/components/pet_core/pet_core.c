#include "pet_core.h"

#include <string.h>

#include "pet_balance.h"
#include "timeutil.h"

#define SECONDS_PER_DAY 86400
#define NIGHT_START_DEFAULT (19 * 60 + 30)
#define NIGHT_END_DEFAULT (7 * 60)

int pet_core_api_version(void)
{
    return 5; /* 3: teeth brushing, 4: gift box pre-stage, 5: stars and themes */
}

int64_t pet_core_clamp_offline_seconds(int64_t last_utc, int64_t now_utc, int64_t max_seconds)
{
    if (now_utc <= last_utc || max_seconds <= 0) {
        return 0;
    }
    /* Unsigned subtraction is well defined and exact because now_utc > last_utc. */
    uint64_t elapsed = (uint64_t)now_utc - (uint64_t)last_utc;
    return elapsed > (uint64_t)max_seconds ? max_seconds : (int64_t)elapsed;
}

pet_config_t pet_default_config(void)
{
    const pet_config_t cfg = {
        .utc_offset_min = 0,
        .night_start_min = NIGHT_START_DEFAULT,
        .night_end_min = NIGHT_END_DEFAULT,
    };
    return cfg;
}

/* Local minute of the day 0..1439. */
static uint32_t local_minute(const pet_config_t *cfg, int64_t utc)
{
    int64_t sec_of_day =
        (utc % SECONDS_PER_DAY + (int64_t)cfg->utc_offset_min * 60) % SECONDS_PER_DAY;
    if (sec_of_day < 0) {
        sec_of_day += SECONDS_PER_DAY;
    }
    return (uint32_t)(sec_of_day / 60);
}

/* Saturday or Sunday in local time (1970-01-01 was a Thursday). */
static bool weekend(const pet_config_t *cfg, int64_t utc)
{
    int64_t l = utc + (int64_t)cfg->utc_offset_min * 60;
    int64_t days = l >= 0 ? l / SECONDS_PER_DAY : -((-l + SECONDS_PER_DAY - 1) / SECONDS_PER_DAY);
    int64_t wd = (days + 4) % 7; /* 0 Sunday .. 6 Saturday */
    if (wd < 0) {
        wd += 7;
    }
    return wd == 0 || wd == 6;
}

bool pet_is_night(const pet_config_t *cfg, int64_t utc)
{
    if (!cfg || cfg->night_start_min == cfg->night_end_min) {
        return false;
    }
    /* Reduce before adding the offset (no overflow near INT64_MAX); floor modulo keeps times
     * before 1970 and negative offsets inside 0..86399. */
    int64_t sec_of_day =
        (utc % SECONDS_PER_DAY + (int64_t)cfg->utc_offset_min * 60) % SECONDS_PER_DAY;
    if (sec_of_day < 0) {
        sec_of_day += SECONDS_PER_DAY;
    }
    uint32_t m = (uint32_t)(sec_of_day / 60);
    if (cfg->night_start_min < cfg->night_end_min) {
        return m >= cfg->night_start_min && m < cfg->night_end_min;
    }
    return m >= cfg->night_start_min || m < cfg->night_end_min; /* wraps midnight */
}

int64_t pet_night_left_s(const pet_config_t *cfg, int64_t utc)
{
    if (!pet_is_night(cfg, utc)) {
        return 0;
    }
    /* as pet_is_night(): reduce first, floor modulo */
    int64_t sec_of_day =
        (utc % SECONDS_PER_DAY + (int64_t)cfg->utc_offset_min * 60) % SECONDS_PER_DAY;
    if (sec_of_day < 0) {
        sec_of_day += SECONDS_PER_DAY;
    }
    int64_t left = (int64_t)cfg->night_end_min * 60 - sec_of_day;
    if (left <= 0) {
        left += SECONDS_PER_DAY; /* the window wraps midnight: the end is tomorrow */
    }
    return left;
}

static int32_t clamp_need(int64_t v)
{
    if (v < 0) {
        return 0;
    }
    return v > PET_NEED_MAX ? PET_NEED_MAX : (int32_t)v;
}

static void add_need(pet_state_t *s, pet_need_t n, int32_t delta)
{
    s->need[n] = clamp_need((int64_t)s->need[n] + delta);
}

void pet_init(pet_state_t *s, const pet_config_t *cfg, int64_t now_utc)
{
    memset(s, 0, sizeof(*s)); /* also clears padding: the save game CRC covers the raw struct */
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s->need[n] = PET_NEED_MAX;
    }
    s->last_utc = now_utc;
    s->age_s = 0;
    s->dizzy_until_utc = 0;
    s->asleep = pet_is_night(cfg, now_utc) ? 1 : 0;
    s->unhatched = 1;
    s->grown = PET_STAGE_BABY + 1;
}

/* The stage by the old rule (age only): for saves from before growing up was a scene. */
static pet_stage_t legacy_stage(const pet_state_t *s)
{
    pet_stage_t st = PET_STAGE_BABY;
    for (int i = 0; i < PET_STAGE_COUNT; i++) {
        if (s->age_s >= k_pet_balance.legacy_stage_s[i]) {
            st = (pet_stage_t)i;
        }
    }
    return st;
}

pet_stage_t pet_stage(const pet_state_t *s)
{
    if (s->grown >= 1 && s->grown <= PET_STAGE_COUNT) {
        return (pet_stage_t)(s->grown - 1);
    }
    return legacy_stage(s);
}

static uint8_t month_days(int32_t year, uint8_t month)
{
    static const uint8_t k_days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return month == 2 && leap ? 29 : k_days[(month - 1) % 12];
}

pet_stage_t pet_stage_due(const pet_state_t *s, const pet_config_t *cfg, int64_t now_utc)
{
    if (!s || !cfg || s->unhatched) {
        return s ? pet_stage(s) : PET_STAGE_BABY;
    }
    const pet_balance_t *b = &k_pet_balance;
    const int64_t off = (int64_t)cfg->utc_offset_min * 60;
    const timeutil_civil_t t = timeutil_from_utc(now_utc + off);
    const timeutil_civil_t h = timeutil_from_utc(pet_hatch_utc(s) + off);
    const timeutil_civil_t t0 = {.year = t.year, .month = t.month, .day = t.day};
    const timeutil_civil_t h0 = {.year = h.year, .month = h.month, .day = h.day};
    const int64_t days = (timeutil_to_utc(&t0) - timeutil_to_utc(&h0)) / SECONDS_PER_DAY;
    /* the monthly birthday: the same day number, or the month's last day if it is shorter */
    const int32_t months = (t.year - h.year) * 12 + (t.month - h.month);
    const uint8_t last = month_days(t.year, t.month);
    const uint8_t bday = h.day > last ? last : h.day;
    const bool month_reached =
        months > b->grow_adult_months || (months == b->grow_adult_months && t.day >= bday);
    pet_stage_t due = PET_STAGE_BABY;
    if (days >= b->grow_child_days) {
        due = PET_STAGE_CHILD;
    }
    if (due == PET_STAGE_CHILD && month_reached) {
        due = PET_STAGE_ADULT;
    }
    const pet_stage_t now = pet_stage(s);
    return due > now ? due : now; /* never shrinks */
}

pet_result_t pet_grow(pet_state_t *s, const pet_config_t *cfg, int64_t now_utc)
{
    if (!s || !cfg) {
        return PET_RESULT_INVALID;
    }
    const pet_stage_t now = pet_stage(s);
    if (pet_stage_due(s, cfg, now_utc) <= now) {
        return PET_RESULT_INVALID;
    }
    s->grown = (uint8_t)(now + 2); /* one stage up: grown is stage + 1 */
    return PET_RESULT_OK;
}

/* One simulated minute at time t (start of the minute). */
static bool sad_awake(const pet_state_t *s, int64_t now_utc);

/* Lunch hunger at the weekend (user, 2026-10-22): the extra satiety loss this minute. Awake
 * only; a line falls from 100 % to lunch_satiety over the lunch window, satiety above it sinks
 * faster until it meets the line (a late breakfast still ends in hunger at noon, an early one
 * stays below the line and is unchanged). */
static int32_t lunch_extra(const pet_state_t *s, const pet_config_t *cfg, int64_t t)
{
    const pet_balance_t *b = &k_pet_balance;
    const int32_t m = (int32_t)local_minute(cfg, t);
    if (s->asleep || !weekend(cfg, t) || m < b->lunch_from_min || m >= b->lunch_at_min) {
        return 0;
    }
    const int32_t span = b->lunch_at_min - b->lunch_from_min;
    const int32_t line =
        PET_NEED_MAX - (PET_NEED_MAX - b->lunch_satiety) * (m - b->lunch_from_min) / span;
    const int32_t above = s->need[PET_NEED_SATIETY] - line;
    return above <= 0 ? 0 : above < b->lunch_extra_per_min ? above : b->lunch_extra_per_min;
}

static int32_t local_day(const pet_config_t *cfg, int64_t utc);

/* The evening's teeth (user, 2026-10-21): due in the half hour before the night rest, once per
 * evening. The whole window counts, not one minute: a night rest set in the evening, or moved
 * earlier, must not skip it (board test 2026-10-24). The evening is the night's local day. */
static void teeth_evening(pet_state_t *s, const pet_config_t *cfg, int64_t t)
{
    const int32_t before = k_pet_balance.teeth_before_night_min;
    const int32_t to_night =
        ((int32_t)cfg->night_start_min - (int32_t)local_minute(cfg, t) + 1440) % 1440;
    if (cfg->night_start_min == cfg->night_end_min || to_night == 0 || to_night > before) {
        return;
    }
    const uint8_t eve = (uint8_t)(local_day(cfg, t + (int64_t)to_night * 60) % 254 + 1);
    if (s->teeth_eve != eve) {
        s->teeth_eve = eve;
        s->teeth_due = 1;
    }
}

/* The star at the start of the night rest, and the day's line in the star diary. */
static void end_of_day(pet_state_t *s, const pet_config_t *cfg, int64_t t)
{
    pet_diary_day_t e = {.day = local_day(cfg, t)};
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        e.low_needs |= (uint8_t)(pet_need_low(s, (pet_need_t)n) << n);
    }
    if (s->day_sad_long) { /* sad too long without comfort (user, 2026-11-02) */
        e.flags |= PET_DIARY_SAD;
        e.sad_min = s->day_sad_min;
        e.sad_needs = s->day_sad_needs;
    }
    if (!s->day_cared) {
        e.flags |= PET_DIARY_UNCARED;
    }
    if (e.low_needs) {
        e.flags |= PET_DIARY_LOW;
    }
    if (!e.flags) {
        if (s->star_pending < k_pet_balance.star_pending_max) {
            s->star_pending++;
            e.flags = PET_DIARY_STAR;
        } else {
            e.flags = PET_DIARY_FULL;
        }
        if (s->day_sad) { /* sad, but comforted in time: the diary says so beside the star */
            e.flags |= PET_DIARY_SAD;
            e.sad_min = s->day_sad_min;
            e.sad_needs = s->day_sad_needs;
        }
    }
    memmove(&s->diary[1], &s->diary[0], sizeof(s->diary[0]) * (PET_DIARY_DAYS - 1));
    s->diary[0] = e;
    s->day_sad = 0;
    s->day_cared = 0;
    s->day_sad_min = 0;
    s->day_sad_needs = 0;
    s->day_sad_long = 0;
    s->sad_run_min = 0;
}

static uint8_t sad_needs_now(const pet_state_t *s)
{
    uint8_t needs = 0;
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        needs |= (uint8_t)(pet_need_low(s, (pet_need_t)n) << n);
        needs |= (uint8_t)((s->need[n] < k_pet_balance.very_low_threshold) << (4 + n));
    }
    return needs;
}

static uint32_t step_minute(pet_state_t *s, const pet_config_t *cfg, int64_t t, bool *was_night)
{
    const pet_balance_t *b = &k_pet_balance;
    uint32_t ev = 0;
    bool night = pet_is_night(cfg, t);
    if (night && !s->asleep) {
        s->asleep = 1;
        ev |= PET_EVENT_FELL_ASLEEP;
    } else if (!night && *was_night && s->asleep) {
        s->asleep = 0; /* night rest is over: everyone wakes at its end */
        s->put_to_bed = 0;
        s->teeth_due = 1; /* first thing in the morning: brush the teeth */
        ev |= PET_EVENT_WOKE_UP;
    }
    if (!night) {
        teeth_evening(s, cfg, t); /* and before bed */
    }
    if (night && !*was_night) { /* the day ends: was it a well cared-for one? (user) */
        end_of_day(s, cfg, t);
        ev |= PET_EVENT_DAY_ENDED; /* saved even if it was asleep already (2026-11-21) */
    }
    const bool sad = !night && !s->asleep && sad_awake(s, t);
    if (sad && !s->day_sad) {
        s->day_sad = 1;
        s->day_sad_min = (uint16_t)local_minute(cfg, t);
        s->day_sad_needs = sad_needs_now(s);
    }
    /* how long it has been sad in a row (a nap pauses it, the night ends it); one that lasts
     * sad_comfort_min costs the star, and the diary names when that one began (2026-11-02) */
    if (sad) {
        if (s->sad_run_min < b->sad_comfort_min) {
            s->sad_run_min++;
        }
        if (s->sad_run_min >= b->sad_comfort_min && !s->day_sad_long) {
            s->day_sad_long = 1;
            s->day_sad_min =
                (uint16_t)((local_minute(cfg, t) + 1440 - (b->sad_comfort_min - 1)) % 1440);
            s->day_sad_needs = sad_needs_now(s);
        }
    } else if (night || !s->asleep) {
        s->sad_run_min = 0;
    }
    *was_night = night;

    const int32_t lunch = lunch_extra(s, cfg, t);
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        int32_t before = s->need[n];
        int32_t rate = s->asleep ? b->decay_asleep_per_min[n] : b->decay_awake_per_min[n];
        if (n == PET_NEED_SATIETY) {
            rate += lunch;
        }
        add_need(s, (pet_need_t)n, -rate);
        if (before >= b->low_threshold && s->need[n] < b->low_threshold) {
            ev |= PET_EVENT_NEED_LOW;
        }
    }

    if (s->asleep && !s->put_to_bed && !night && s->need[PET_NEED_ENERGY] >= PET_NEED_MAX) {
        s->asleep = 0; /* exhaustion nap finished; a nap after "good night" lasts until woken */
        ev |= PET_EVENT_WOKE_UP;
    } else if (!s->asleep && s->need[PET_NEED_ENERGY] <= 0) {
        s->asleep = 1; /* exhausted */
        ev |= PET_EVENT_FELL_ASLEEP;
    }
    return ev;
}

/* The catch-up simulates only the last hours before now (offline_decay_cap_s). The time before
 * them is not simulated, but its first evening is still judged, for its own day, and a night
 * rest that ended in it wakes Kuboli (the night's deep sleep after an early bedtime, a flat
 * battery: device 1 lost its stars of 16-20 Nov). Further days in the gap are not invented. */
#define SKIP_SCAN_MAX_MIN (14 * 1440) /* how far back to look: two weeks of minutes */

static uint32_t skipped_evening(pet_state_t *s, const pet_config_t *cfg, int64_t sim_start)
{
    uint32_t ev = 0;
    if (s->last_utc >= sim_start) {
        return 0;
    }
    /* the unsigned difference is exact across the whole int64 range (as in pet_advance) */
    const uint64_t gap = (uint64_t)sim_start - (uint64_t)s->last_utc;
    int64_t t = gap > (uint64_t)SKIP_SCAN_MAX_MIN * 60 ? sim_start - (int64_t)SKIP_SCAN_MAX_MIN * 60
                                                       : s->last_utc;
    bool night = pet_is_night(cfg, t);
    bool judged = false;
    for (; t < sim_start; t += 60) {
        const bool now_night = pet_is_night(cfg, t);
        if (now_night && !night && !judged) {
            end_of_day(s, cfg, t);
            ev |= PET_EVENT_DAY_ENDED;
            judged = true;
        } else if (!now_night && night && s->asleep) {
            s->asleep = 0; /* the night rest is over: everyone wakes at its end */
            s->put_to_bed = 0;
            s->teeth_due = 1;
            ev |= PET_EVENT_WOKE_UP;
        }
        night = now_night;
    }
    return ev;
}

uint32_t pet_advance(pet_state_t *s, const pet_config_t *cfg, int64_t now_utc)
{
    const pet_balance_t *b = &k_pet_balance;
    if (!s || !cfg) {
        return 0;
    }
    if (s->unhatched) {
        s->last_utc = now_utc; /* still in the gift box: no needs, no age */
        return 0;
    }
    if (s->hatch_utc == 0) {
        /* a save from before the hatch time existed: fix the estimate now, before a clock jump
         * (the age grows by at most 24 h per jump) can move it along with the date */
        s->hatch_utc = s->last_utc - s->age_s;
    }
    if (now_utc < s->last_utc) {
        s->last_utc = now_utc; /* clock went back (e.g. RTC reset): rebase, no change */
        return PET_EVENT_CLOCK_BACK;
    }
    /* now_utc >= last_utc: the unsigned difference is exact even across the int64 range */
    const uint64_t elapsed = (uint64_t)now_utc - (uint64_t)s->last_utc;
    const uint64_t minutes = elapsed / 60;
    if (minutes == 0) {
        return 0;
    }
    uint32_t ev = 0;
    /* whole minutes only; the remainder (< 60 s) carries over. last_utc <= end <= now_utc. */
    const int64_t end = now_utc - (int64_t)(elapsed % 60);

    if (s->grown == 0) { /* an older save: keep the stage it showed (old age rule) */
        s->grown = (uint8_t)(legacy_stage(s) + 1);
    }
    uint64_t age_gain = minutes * 60;
    if (age_gain > (uint64_t)b->offline_age_cap_s) {
        age_gain = (uint64_t)b->offline_age_cap_s;
    }
    s->age_s = s->age_s > INT64_MAX - (int64_t)age_gain ? INT64_MAX : s->age_s + (int64_t)age_gain;

    uint64_t sim_minutes = minutes;
    const uint64_t cap_minutes = (uint64_t)b->offline_decay_cap_s / 60;
    if (sim_minutes > cap_minutes) {
        sim_minutes = cap_minutes; /* simulate only the last 8 h before now */
        ev |= PET_EVENT_CAPPED;
    }
    int64_t t = end - (int64_t)(sim_minutes * 60);
    if (ev & PET_EVENT_CAPPED) {
        ev |= skipped_evening(s, cfg, t);
    }
    bool was_night = pet_is_night(cfg, t > INT64_MIN + 60 ? t - 60 : t);
    for (uint64_t i = 0; i < sim_minutes; i++, t += 60) {
        ev |= step_minute(s, cfg, t, &was_night);
    }
    s->last_utc = end;
    return ev;
}

static void wake_from_nap(pet_state_t *s)
{
    s->asleep = 0;
    s->put_to_bed = 0;
}

/* Comfort bonus: care for a sad Kuboli brings extra fun, at most once per cooldown. */
static void comfort(pet_state_t *s, bool was_sad, int64_t now_utc)
{
    const pet_balance_t *b = &k_pet_balance;
    if (!was_sad || now_utc < s->comfort_ready_utc) {
        return;
    }
    add_need(s, PET_NEED_FUN, b->comfort_fun);
    s->comfort_ready_utc =
        now_utc > INT64_MAX - b->comfort_cooldown_s ? INT64_MAX : now_utc + b->comfort_cooldown_s;
}

static bool is_care(pet_action_t a)
{
    return a == PET_ACTION_FEED || a == PET_ACTION_PLAY || a == PET_ACTION_CLEAN ||
           a == PET_ACTION_PET || a == PET_ACTION_BRUSH;
}

static pet_result_t apply_action(pet_state_t *s, bool night, bool wkend, pet_action_t a,
                                 int64_t now_utc);

pet_result_t pet_claim_star(pet_state_t *s)
{
    if (!s || s->star_pending == 0) {
        return PET_RESULT_INVALID;
    }
    s->star_pending--;
    if (s->stars < UINT16_MAX) {
        s->stars++;
    }
    return PET_RESULT_OK;
}

int pet_theme_price(pet_theme_t t)
{
    return t < PET_THEME_COUNT ? k_pet_balance.theme_price[t] : -1;
}

bool pet_theme_unlocked(const pet_state_t *s, pet_theme_t t)
{
    return s && t < PET_THEME_COUNT && (t == PET_THEME_CLASSIC || (s->themes >> t) & 1u);
}

pet_result_t pet_unlock_theme(pet_state_t *s, pet_theme_t t)
{
    if (!s || t >= PET_THEME_COUNT || pet_theme_unlocked(s, t)) {
        return PET_RESULT_INVALID;
    }
    const int price = pet_theme_price(t);
    if (s->stars < price) {
        return PET_RESULT_NO_STARS;
    }
    s->stars = (uint16_t)(s->stars - price);
    s->themes |= (uint16_t)(1u << t);
    return PET_RESULT_OK;
}

static int32_t local_day(const pet_config_t *cfg, int64_t utc)
{
    const int64_t l = utc + (int64_t)cfg->utc_offset_min * 60;
    return (int32_t)(l >= 0 ? l / SECONDS_PER_DAY
                            : -((-l + SECONDS_PER_DAY - 1) / SECONDS_PER_DAY));
}

pet_theme_t pet_color_theme(pet_color_t c)
{
    return c > PET_COLOR_ORANGE && c < PET_COLOR_COUNT ? (pet_theme_t)(PET_THEME_BLUE + c - 1)
                                                       : PET_THEME_CLASSIC;
}

bool pet_color_unlocked(const pet_state_t *s, pet_color_t c)
{
    return c < PET_COLOR_COUNT && pet_theme_unlocked(s, pet_color_theme(c));
}

int pet_look_price(const pet_state_t *s, pet_theme_t animal, pet_color_t c)
{
    if (!s || animal >= PET_ANIMALS || c >= PET_COLOR_COUNT) {
        return -1;
    }
    return (pet_theme_unlocked(s, animal) ? 0 : pet_theme_price(animal)) +
           (pet_color_unlocked(s, c) ? 0 : pet_theme_price(pet_color_theme(c)));
}

int pet_look_changes_left(const pet_state_t *s, const pet_config_t *cfg, int64_t now_utc)
{
    const int used = s->theme_day == local_day(cfg, now_utc) ? s->theme_changes : 0;
    return used < PET_LOOK_CHANGES ? PET_LOOK_CHANGES - used : 0;
}

pet_result_t pet_wear_look(pet_state_t *s, const pet_config_t *cfg, pet_theme_t animal,
                           pet_color_t c, int64_t now_utc)
{
    const int price = pet_look_price(s, animal, c);
    if (price < 0 || !cfg) {
        return PET_RESULT_INVALID;
    }
    if (animal == s->theme && c == s->color) {
        return PET_RESULT_OK;
    }
    if (s->stars < price) {
        return PET_RESULT_NO_STARS;
    }
    s->stars = (uint16_t)(s->stars - price);
    s->themes |= (uint16_t)(1u << animal | 1u << pet_color_theme(c));
    const int left = pet_look_changes_left(s, cfg, now_utc);
    if (left == 0) {
        return PET_RESULT_TOMORROW; /* bought, not worn: PET_LOOK_CHANGES a day (user) */
    }
    s->theme = (uint8_t)animal;
    s->color = (uint8_t)c;
    s->theme_day = local_day(cfg, now_utc);
    s->theme_changes = (uint8_t)(PET_LOOK_CHANGES - left + 1);
    return PET_RESULT_OK;
}

void pet_look_normalize(pet_state_t *s)
{
    if (s->theme >= PET_THEME_BLUE && s->theme < PET_THEME_COUNT) {
        s->color = (uint8_t)(s->theme - PET_THEME_BLUE + PET_COLOR_BLUE);
        s->theme = PET_THEME_CLASSIC;
    }
    if (!pet_theme_unlocked(s, (pet_theme_t)s->theme)) {
        s->theme = PET_THEME_CLASSIC;
    }
    if (!pet_color_unlocked(s, (pet_color_t)s->color)) {
        s->color = PET_COLOR_ORANGE;
    }
    if (s->theme_changes > PET_LOOK_CHANGES) {
        s->theme_changes = PET_LOOK_CHANGES;
    }
}

bool pet_unhatched(const pet_state_t *s)
{
    return s && s->unhatched;
}

int64_t pet_hatch_utc(const pet_state_t *s)
{
    if (!s) {
        return 0;
    }
    return s->hatch_utc != 0 ? s->hatch_utc : s->last_utc - s->age_s;
}

bool pet_teeth_due(const pet_state_t *s)
{
    return s && s->teeth_due;
}

/* Counts an apple of the current meal; a big meal makes the teeth due. */
static void count_apple(pet_state_t *s, int64_t now_utc)
{
    const pet_balance_t *b = &k_pet_balance;
    if (s->meal_window_utc == 0 || now_utc - s->meal_window_utc >= b->meal_window_s ||
        now_utc < s->meal_window_utc) {
        s->meal_window_utc = now_utc; /* a new meal (also after the clock went back) */
        s->meal_apples = 0;
    }
    if (s->meal_apples < UINT8_MAX) {
        s->meal_apples++;
    }
    if (s->meal_apples >= b->meal_apples) {
        s->teeth_due = 1;
    }
}

bool pet_is_clean(const pet_state_t *s)
{
    return s->need[PET_NEED_HYGIENE] >= k_pet_balance.clean_full_at;
}

bool pet_play_resting(const pet_state_t *s, int64_t now_utc)
{
    return s->play_rest_until_utc != 0 && now_utc < s->play_rest_until_utc;
}

/* Counts a play in the current burst; the burst-ending play starts the rest (still allowed). */
static void count_play(pet_state_t *s, int64_t now_utc, bool wkend)
{
    const pet_balance_t *b = &k_pet_balance;
    const int32_t burst = wkend ? b->play_burst_count_weekend : b->play_burst_count;
    const int64_t rest = wkend ? b->play_rest_weekend_s : b->play_rest_s;
    if (s->play_window_utc == 0 || now_utc - s->play_window_utc >= b->play_burst_window_s ||
        now_utc < s->play_window_utc) {
        s->play_window_utc = now_utc; /* new burst (also after the clock went back) */
        s->play_count = 0;
    }
    if (++s->play_count >= burst) {
        s->play_rest_until_utc = now_utc + rest;
        s->play_window_utc = 0;
        s->play_count = 0;
    }
}

static bool sad_awake(const pet_state_t *s, int64_t now_utc)
{
    /* sad in the "awake" sense: needs, not the sleeping or dizzy display state */
    pet_state_t awake = *s;
    awake.asleep = 0;
    awake.dizzy_until_utc = 0;
    return pet_mood(&awake, now_utc) == PET_MOOD_SAD;
}

pet_result_t pet_wash(pet_state_t *s, const pet_config_t *cfg, int32_t amount, int64_t now_utc)
{
    if (!s || !cfg) {
        return PET_RESULT_INVALID;
    }
    if (s->unhatched) {
        return PET_RESULT_INVALID;
    }
    if (pet_is_night(cfg, now_utc)) {
        return PET_RESULT_NIGHT;
    }
    if (s->asleep) {
        return PET_RESULT_NAPPING;
    }
    if (pet_is_clean(s)) {
        return PET_RESULT_FULL;
    }
    if (amount <= 0) {
        return PET_RESULT_OK;
    }
    const bool was_sad = sad_awake(s, now_utc);
    wake_from_nap(s);
    add_need(s, PET_NEED_HYGIENE, amount);
    comfort(s, was_sad, now_utc);
    s->day_cared = 1;
    return PET_RESULT_OK;
}

pet_result_t pet_action(pet_state_t *s, const pet_config_t *cfg, pet_action_t a, int64_t now_utc)
{
    if (!s || !cfg || a >= PET_ACTION_COUNT) {
        return PET_RESULT_INVALID;
    }
    if (a == PET_ACTION_HATCH || s->unhatched) {
        if (a != PET_ACTION_HATCH || !s->unhatched) {
            return PET_RESULT_INVALID; /* nothing to unwrap, or still wrapped */
        }
        s->unhatched = 0;
        s->last_utc = now_utc; /* its life starts now */
        s->hatch_utc = now_utc;
        s->asleep = pet_is_night(cfg, now_utc) ? 1 : 0;
        return PET_RESULT_OK;
    }
    const bool was_sad = sad_awake(s, now_utc);
    const int32_t fun_before = s->need[PET_NEED_FUN];
    pet_result_t r = apply_action(s, pet_is_night(cfg, now_utc), weekend(cfg, now_utc), a, now_utc);
    if (r == PET_RESULT_OK && is_care(a)) {
        comfort(s, was_sad, now_utc);
        s->day_cared = 1;
    }
    /* stroking (incl. its comfort bonus) fills fun only up to pet_fun_cap; above, only play */
    if (r == PET_RESULT_OK && a == PET_ACTION_PET) {
        const int32_t cap =
            fun_before > k_pet_balance.pet_fun_cap ? fun_before : k_pet_balance.pet_fun_cap;
        if (s->need[PET_NEED_FUN] > cap) {
            s->need[PET_NEED_FUN] = cap;
        }
    }
    return r;
}

static pet_result_t apply_action(pet_state_t *s, bool night, bool wkend, pet_action_t a,
                                 int64_t now_utc)
{
    const pet_balance_t *b = &k_pet_balance;
    switch (a) {
    case PET_ACTION_FEED:
        if (night) {
            return PET_RESULT_NIGHT;
        }
        if (s->asleep) {
            return PET_RESULT_NAPPING; /* napping: wake it with the moon first (user) */
        }
        if (s->need[PET_NEED_SATIETY] >= b->feed_full_at) {
            return PET_RESULT_FULL;
        }
        wake_from_nap(s);
        add_need(s, PET_NEED_SATIETY, b->feed_satiety);
        add_need(s, PET_NEED_HYGIENE, -b->feed_hygiene);
        count_apple(s, now_utc);
        return PET_RESULT_OK;
    case PET_ACTION_BRUSH:
        if (night) {
            return PET_RESULT_NIGHT;
        }
        if (s->asleep) {
            return PET_RESULT_NAPPING; /* napping: wake it with the moon first (user) */
        }
        if (!s->teeth_due) {
            return PET_RESULT_FULL; /* already brushed */
        }
        wake_from_nap(s);
        add_need(s, PET_NEED_HYGIENE, b->brush_hygiene);
        s->teeth_due = 0;
        s->meal_window_utc = 0;
        s->meal_apples = 0;
        return PET_RESULT_OK;
    case PET_ACTION_PLAY:
        if (night) {
            return PET_RESULT_NIGHT;
        }
        if (s->asleep) {
            return PET_RESULT_NAPPING; /* napping: wake it with the moon first (user) */
        }
        if (pet_play_resting(s, now_utc)) {
            return PET_RESULT_RESTING;
        }
        if (s->need[PET_NEED_ENERGY] < b->play_min_energy) {
            return PET_RESULT_TOO_TIRED;
        }
        wake_from_nap(s);
        count_play(s, now_utc, wkend);
        add_need(s, PET_NEED_FUN, b->play_fun);
        add_need(s, PET_NEED_ENERGY, -b->play_energy);
        add_need(s, PET_NEED_SATIETY, -b->play_satiety);
        add_need(s, PET_NEED_HYGIENE, -b->play_hygiene);
        return PET_RESULT_OK;
    case PET_ACTION_CLEAN:
        if (night) {
            return PET_RESULT_NIGHT;
        }
        if (s->asleep) {
            return PET_RESULT_NAPPING; /* napping: wake it with the moon first (user) */
        }
        if (pet_is_clean(s)) {
            return PET_RESULT_FULL;
        }
        wake_from_nap(s);
        s->need[PET_NEED_HYGIENE] = PET_NEED_MAX;
        return PET_RESULT_OK;
    case PET_ACTION_PET:
        add_need(s, PET_NEED_FUN, b->pet_fun); /* never wakes Kuboli up */
        return PET_RESULT_OK;
    case PET_ACTION_SHAKE:
        if (night) {
            return PET_RESULT_NIGHT;
        }
        wake_from_nap(s);
        add_need(s, PET_NEED_FUN, b->shake_fun);
        return PET_RESULT_OK;
    case PET_ACTION_SHAKE_HARD:
        s->dizzy_until_utc = now_utc > INT64_MAX - b->dizzy_s ? INT64_MAX : now_utc + b->dizzy_s;
        return PET_RESULT_OK;
    case PET_ACTION_GOOD_NIGHT:
        s->asleep = 1;
        s->put_to_bed = 1;
        return PET_RESULT_OK;
    case PET_ACTION_GOOD_MORNING:
        if (night) {
            return PET_RESULT_NIGHT;
        }
        wake_from_nap(s);
        return PET_RESULT_OK;
    default:
        return PET_RESULT_INVALID;
    }
}

pet_mood_t pet_mood(const pet_state_t *s, int64_t now_utc)
{
    const pet_balance_t *b = &k_pet_balance;
    static const pet_mood_t k_low_mood[PET_NEED_COUNT] = {
        [PET_NEED_SATIETY] = PET_MOOD_HUNGRY,
        [PET_NEED_ENERGY] = PET_MOOD_TIRED,
        [PET_NEED_FUN] = PET_MOOD_BORED,
        [PET_NEED_HYGIENE] = PET_MOOD_DIRTY,
    };
    if (now_utc < s->dizzy_until_utc) {
        return PET_MOOD_DIZZY;
    }
    if (s->asleep) {
        return PET_MOOD_SLEEPING;
    }
    int low = 0;
    int lowest = 0;
    bool all_happy = true;
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        if (s->need[n] < b->very_low_threshold) {
            return PET_MOOD_SAD;
        }
        if (s->need[n] < b->low_threshold) {
            low++;
        }
        if (s->need[n] < b->happy_threshold) {
            all_happy = false;
        }
        if (s->need[n] < s->need[lowest]) {
            lowest = n;
        }
    }
    if (low >= 2) {
        return PET_MOOD_SAD;
    }
    if (low == 1) {
        return k_low_mood[lowest];
    }
    return all_happy ? PET_MOOD_HAPPY : PET_MOOD_CONTENT;
}

bool pet_need_low(const pet_state_t *s, pet_need_t n)
{
    return n < PET_NEED_COUNT && s->need[n] < k_pet_balance.low_threshold;
}

pet_need_t pet_need_to_show(const pet_state_t *s)
{
    int best = -1;
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        if (n != PET_NEED_ENERGY && pet_need_low(s, (pet_need_t)n) &&
            (best < 0 || s->need[n] < s->need[best])) {
            best = n;
        }
    }
    if (best >= 0) {
        return (pet_need_t)best;
    }
    if (pet_need_low(s, PET_NEED_ENERGY)) {
        return PET_NEED_ENERGY;
    }
    best = 0;
    for (int n = 1; n < PET_NEED_COUNT; n++) {
        if (s->need[n] < s->need[best]) {
            best = n;
        }
    }
    return (pet_need_t)best;
}

uint8_t pet_need_percent(const pet_state_t *s, pet_need_t n)
{
    if (n >= PET_NEED_COUNT) {
        return 0;
    }
    return (uint8_t)((s->need[n] + PET_NEED_MAX / 200) / (PET_NEED_MAX / 100));
}

const char *pet_mood_name(pet_mood_t m)
{
    static const char *const names[PET_MOOD_COUNT] = {
        "happy", "content", "hungry", "tired", "bored", "dirty", "sad", "sleeping", "dizzy"};
    return m < PET_MOOD_COUNT ? names[m] : "?";
}

const char *pet_stage_name(pet_stage_t st)
{
    static const char *const names[PET_STAGE_COUNT] = {"baby", "child", "adult"};
    return st < PET_STAGE_COUNT ? names[st] : "?";
}

bool pet_repair_stale_day(pet_state_t *s, const pet_config_t *cfg, int64_t now_utc)
{
    if (!s || !cfg || s->diary[0].flags == 0 || now_utc < s->last_utc ||
        pet_is_night(cfg, now_utc) || pet_is_night(cfg, s->last_utc)) {
        return false;
    }
    const int32_t today = local_day(cfg, now_utc);
    /* the save is from today's day time: no evening lies between it and now */
    if (local_day(cfg, s->last_utc) != today || s->diary[0].day >= today - 1) {
        return false;
    }
    if (!s->day_sad && !s->day_sad_long && s->day_sad_min == 0 && s->day_sad_needs == 0) {
        return false;
    }
    s->day_sad = 0;
    s->day_sad_long = 0;
    s->day_sad_min = 0;
    s->day_sad_needs = 0;
    return true; /* day_cared stays: it may be this morning's */
}
