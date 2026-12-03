#ifndef PET_CORE_H
#define PET_CORE_H

#include <stdbool.h>
#include <stdint.h>

/* Platform independent game core (ADR 0015). No ESP-IDF dependency, integer arithmetic only,
 * deterministic. Time is passed in as UTC seconds. */

int pet_core_api_version(void);

/* Seconds of offline time to account for: 0 if the clock went backwards, capped at max_seconds. */
int64_t pet_core_clamp_offline_seconds(int64_t last_utc, int64_t now_utc, int64_t max_seconds);

#define PET_NEED_MAX 100000 /* 100 % */

typedef enum {
    PET_NEED_SATIETY = 0, /* full stomach; low = hungry */
    PET_NEED_ENERGY,
    PET_NEED_FUN,
    PET_NEED_HYGIENE,
    PET_NEED_COUNT
} pet_need_t;

/* Looks Kuboli can wear (user, 2026-10-19); unlocked with stars, see pet_theme_price(). */
typedef enum {
    PET_THEME_CLASSIC = 0,
    PET_THEME_HAMSTER,
    PET_THEME_KITTEN,
    PET_THEME_PUPPY,
    PET_THEME_BLUE,
    PET_THEME_GREEN,
    PET_THEME_PURPLE,
    PET_THEME_COUNT
} pet_theme_t;

/* Colours (user, 2026-12-03): every animal in every colour. A colour is bought as the theme of the
 * same name (PET_THEME_BLUE ...) and fits every animal; orange is free. */
typedef enum {
    PET_COLOR_ORANGE = 0,
    PET_COLOR_BLUE,
    PET_COLOR_GREEN,
    PET_COLOR_PURPLE,
    PET_COLOR_COUNT
} pet_color_t;
#define PET_ANIMALS 4      /* PET_THEME_CLASSIC .. PET_THEME_PUPPY */
#define PET_LOOK_CHANGES 2 /* a day (user, 2026-12-03); animal and colour together count once */

#define PET_STAR_PENDING_MAX 7 /* earned stars waiting to be tapped, at most one week */

typedef enum { PET_STAGE_BABY = 0, PET_STAGE_CHILD, PET_STAGE_ADULT, PET_STAGE_COUNT } pet_stage_t;

typedef enum {
    PET_MOOD_HAPPY = 0,
    PET_MOOD_CONTENT,
    PET_MOOD_HUNGRY,
    PET_MOOD_TIRED,
    PET_MOOD_BORED,
    PET_MOOD_DIRTY,
    PET_MOOD_SAD,
    PET_MOOD_SLEEPING,
    PET_MOOD_DIZZY,
    PET_MOOD_COUNT
} pet_mood_t;

typedef enum {
    PET_ACTION_FEED = 0,
    PET_ACTION_PLAY,
    PET_ACTION_CLEAN,
    PET_ACTION_PET, /* stroke */
    PET_ACTION_SHAKE,
    PET_ACTION_SHAKE_HARD,
    PET_ACTION_GOOD_NIGHT,
    PET_ACTION_GOOD_MORNING,
    PET_ACTION_BRUSH, /* brush the teeth: only while pet_teeth_due() (user, 2026-10-19) */
    PET_ACTION_HATCH, /* unwrap the gift: the baby is there (pre-stage, user, 2026-10-19) */
    PET_ACTION_COUNT
} pet_action_t;

typedef enum {
    PET_RESULT_OK = 0,
    PET_RESULT_FULL,      /* not hungry, or already clean */
    PET_RESULT_TOO_TIRED, /* energy too low to play */
    PET_RESULT_NIGHT,     /* night rest: action declined */
    PET_RESULT_RESTING,   /* played too much: needs a break from playing (user, 2026-10-17) */
    PET_RESULT_INVALID,
    PET_RESULT_NO_STARS, /* not enough stars to unlock this theme */
    PET_RESULT_TOMORROW, /* the theme was already changed today */
    PET_RESULT_NAPPING,  /* napping by day: feeding, washing, brushing, playing declined (user) */
} pet_result_t;

/* Events reported by pet_advance(), as a bit mask. */
#define PET_EVENT_FELL_ASLEEP (1u << 0)
#define PET_EVENT_WOKE_UP (1u << 1)
#define PET_EVENT_STAGE_CHANGED (1u << 2) /* unused since growing is a scene (2026-10-21) */
#define PET_EVENT_NEED_LOW (1u << 3)      /* a need dropped below the low threshold */
#define PET_EVENT_CLOCK_BACK (1u << 4)
#define PET_EVENT_CAPPED (1u << 5)    /* offline time exceeded the cap */
#define PET_EVENT_DAY_ENDED (1u << 6) /* the day was judged (star, diary): save it (2026-11-21) */

/* Star diary (2026-10-29, "no star in the last days"): the verdict of each of the last days,
 * written at the start of the night rest, so parents (and we) can see why a star was missing. */
#define PET_DIARY_DAYS 7
#define PET_DIARY_STAR (1u << 0)    /* a star was earned */
#define PET_DIARY_SAD (1u << 1)     /* was sad while awake: no star */
#define PET_DIARY_UNCARED (1u << 2) /* got no care all day: no star */
#define PET_DIARY_LOW (1u << 3)     /* a need was low at bedtime: no star */
#define PET_DIARY_FULL (1u << 4)    /* earned, but too many stars were waiting: none added */
#define PET_DIARY_FLAGS 0x1Fu       /* 0 marks an empty entry */

typedef struct {
    int32_t day;       /* local day number of the evening (days since 1970-01-01) */
    uint16_t sad_min;  /* PET_DIARY_SAD: local minute of the day it first got sad */
    uint8_t flags;     /* PET_DIARY_*; 0 = empty */
    uint8_t sad_needs; /* at that moment: bit n need n low, bit 4 + n need n very low */
    uint8_t low_needs; /* PET_DIARY_LOW: bit n need n low at bedtime */
} pet_diary_day_t;

/* Persistent state; fixed-width fields for the save game (phase 7). */
typedef struct {
    int32_t need[PET_NEED_COUNT]; /* 0..PET_NEED_MAX */
    int64_t last_utc;             /* time up to which the state is computed */
    int64_t age_s;                /* accumulated age in seconds */
    int64_t dizzy_until_utc;      /* 0 = not dizzy */
    int64_t comfort_ready_utc;    /* comfort bonus available from this time on */
    int64_t play_window_utc;      /* start of the current burst of play (0 = none) */
    int64_t play_rest_until_utc;  /* playing declined until this time (0 = not resting) */
    uint8_t asleep;               /* 1 while sleeping (night rest or nap) */
    uint8_t put_to_bed;           /* 1 if sent to sleep by "good night": no wake on full energy */
    uint8_t play_count;           /* plays since play_window_utc */
    uint8_t teeth_due;            /* 1: teeth want brushing (after the night, after a meal) */
    uint8_t meal_apples;          /* apples eaten since meal_window_utc */
    uint8_t unhatched;            /* 1: a new Kuboli still waits in its gift box */
    int64_t hatch_utc;            /* when it was unwrapped (birthday); 0 = unknown (old saves) */
    uint16_t stars;               /* reward stars to spend on themes */
    uint16_t themes;              /* unlocked themes, bit per pet_theme_t (classic always) */
    uint8_t theme;                /* animal worn now, < PET_ANIMALS (pet_look_normalize()) */
    uint8_t star_pending;         /* stars earned and waiting to be tapped by the child */
    uint8_t day_sad;              /* this day: was sad while awake */
    uint8_t day_cared;            /* this day: got care at least once */
    int32_t theme_day;            /* local day number of the last look change (0 = never) */
    uint8_t color;                /* pet_color_t worn now */
    uint8_t theme_changes;        /* look changes on theme_day */
    uint8_t grown;                /* stage reached + 1 (0: unknown, older save: set from age) */
    uint8_t teeth_eve;            /* the evening the teeth were last due (local day % 254 + 1) */
    int64_t meal_window_utc;      /* start of the current meal (0 = none) */
    uint16_t day_sad_min;         /* this day: local minute it first got sad (day_sad) */
    uint8_t day_sad_needs;        /* this day: the needs then, as pet_diary_day_t.sad_needs */
    uint8_t sad_run_min;  /* minutes sad in a row while awake, up to pet_balance sad_comfort_min */
    uint8_t day_sad_long; /* this day: a sadness lasted that long, no star (2026-11-02) */
    pet_diary_day_t diary[PET_DIARY_DAYS]; /* the last days, newest first */
} pet_state_t;

/* Settings (parents' menu later). Night window in local minutes since midnight; it may wrap
 * around midnight. utc_offset_min converts UTC to local time; no DST logic in the core. */
typedef struct {
    int16_t utc_offset_min;
    uint16_t night_start_min;
    uint16_t night_end_min;
} pet_config_t;

/* Default settings: night rest 19:30-07:00, UTC offset 0 until configured. */
pet_config_t pet_default_config(void);

/* A new pet: all needs full, age 0, awake (or asleep if now is inside the night window), still
 * in its gift box (pre-stage): until PET_ACTION_HATCH no time passes for it and every other
 * action is declined with PET_RESULT_INVALID. */
void pet_init(pet_state_t *s, const pet_config_t *cfg, int64_t now_utc);

/* Advances the state to now_utc (whole minutes; the remainder carries over). Offline time is
 * capped (ADR 0003). Returns PET_EVENT_* bits. */
uint32_t pet_advance(pet_state_t *s, const pet_config_t *cfg, int64_t now_utc);

/* Applies a user action at now_utc. Call pet_advance() with the same time first. */
pet_result_t pet_action(pet_state_t *s, const pet_config_t *cfg, pet_action_t a, int64_t now_utc);

/* Partial wash (rubbing with the soap, backlog #9): adds amount (0..PET_NEED_MAX) to hygiene.
 * Same rules as PET_ACTION_CLEAN (declined at night or when already clean, wakes a napping
 * Kuboli, comfort bonus);
 * amount <= 0 changes nothing. Call pet_advance() with the same time first. */
pet_result_t pet_wash(pet_state_t *s, const pet_config_t *cfg, int32_t amount, int64_t now_utc);

pet_mood_t pet_mood(const pet_state_t *s, int64_t now_utc);
pet_stage_t pet_stage(const pet_state_t *s);
/* The stage Kuboli may grow into now (user, 2026-10-21): child on the 7th day after hatching,
 * adult on its first monthly birthday (local calendar). Greater than pet_stage() while the
 * growing scene waits for the child's tap. */
pet_stage_t pet_stage_due(const pet_state_t *s, const pet_config_t *cfg, int64_t now_utc);
/* The child tapped: one stage up if due. PET_RESULT_INVALID otherwise. */
pet_result_t pet_grow(pet_state_t *s, const pet_config_t *cfg, int64_t now_utc);
bool pet_is_night(const pet_config_t *cfg, int64_t utc);
/* Seconds until the night rest ends, 0 outside it (ADR 0025: the deep sleep's wake timer). */
int64_t pet_night_left_s(const pet_config_t *cfg, int64_t utc);
/* Once after loading a save: the day's fields left from a day that was never judged (v0.17.0 to
 * v0.18.0, 2026-11-21) are reset. Only by day, with yesterday's evening missing from the diary
 * and no evening between the save and now. Returns whether it reset anything. */
bool pet_repair_stale_day(pet_state_t *s, const pet_config_t *cfg, int64_t now_utc);

/* Need as rounded percent 0..100. */
uint8_t pet_need_percent(const pet_state_t *s, pet_need_t n);

/* true while the teeth want brushing: from the end of the night rest and after a big meal
 * until PET_ACTION_BRUSH (user, 2026-10-18/19) */
bool pet_teeth_due(const pet_state_t *s);

/* Reward stars and themes (user, 2026-10-19). A well cared-for day earns a star at the start
 * of the night rest: Kuboli was never sad while awake, got care at least once and no need is
 * low. The star waits in star_pending until the child taps it (pet_claim_star()). Stars are
 * spent on themes; the look may change PET_LOOK_CHANGES times per local day. */
pet_result_t pet_claim_star(pet_state_t *s);
int pet_theme_price(pet_theme_t t);
bool pet_theme_unlocked(const pet_state_t *s, pet_theme_t t);
pet_result_t pet_unlock_theme(pet_state_t *s, pet_theme_t t);
/* the theme a colour is bought as; PET_THEME_CLASSIC for orange */
pet_theme_t pet_color_theme(pet_color_t c);
bool pet_color_unlocked(const pet_state_t *s, pet_color_t c);
/* stars still to pay for this look, 0 if both are owned, -1 if there is no such look */
int pet_look_price(const pet_state_t *s, pet_theme_t animal, pet_color_t c);
/* changes left today, 0 .. PET_LOOK_CHANGES */
int pet_look_changes_left(const pet_state_t *s, const pet_config_t *cfg, int64_t now_utc);
/* Buys what is missing and puts the look on: PET_RESULT_OK (also if worn already). With no change
 * left today it only buys: PET_RESULT_TOMORROW. PET_RESULT_NO_STARS and PET_RESULT_INVALID change
 * nothing. */
pet_result_t pet_wear_look(pet_state_t *s, const pet_config_t *cfg, pet_theme_t animal,
                           pet_color_t c, int64_t now_utc);
/* Looks from before 2026-12-03 (a colour was a theme) become animal and colour; what is not
 * owned or not known falls back to the plain cube or orange. */
void pet_look_normalize(pet_state_t *s);

/* true while the new Kuboli still waits in its gift box */
bool pet_unhatched(const pet_state_t *s);

/* The hatching time for birthdays. Saves from before 2026-10-19 lack it: the first
 * pet_advance() fixes it as last_utc - age_s (before any clock jump; the age grows by at most
 * 24 h per jump, so it may be a little late); until then this returns that estimate. */
int64_t pet_hatch_utc(const pet_state_t *s);

/* true if Kuboli is clean enough that washing is declined (PET_RESULT_FULL) */
bool pet_is_clean(const pet_state_t *s);

/* true while Kuboli declines playing after too much play in a short time */
bool pet_play_resting(const pet_state_t *s, int64_t now_utc);

/* true if the need is below the low threshold (the same test pet_mood() uses) */
bool pet_need_low(const pet_state_t *s, pet_need_t n);

/* The need to show first (thought bubble): the lowest low need, but energy only if nothing
 * else is low, since sleeping is the slowest to satisfy (user, 2026-10-17). Without any low
 * need: the lowest need. */
pet_need_t pet_need_to_show(const pet_state_t *s);

const char *pet_mood_name(pet_mood_t m);
const char *pet_stage_name(pet_stage_t st);

#endif
