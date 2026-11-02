#ifndef PET_BALANCE_H
#define PET_BALANCE_H

#include <stdint.h>

#include "pet_core.h"

/* All balancing numbers in one place (ADR 0015). Needs: PET_NEED_MAX = 100 %, so 1000 = 1 %. */
typedef struct {
    int32_t decay_awake_per_min[PET_NEED_COUNT];  /* subtracted per awake minute */
    int32_t decay_asleep_per_min[PET_NEED_COUNT]; /* subtracted per sleeping minute (<0: gain) */
    int32_t low_threshold;                        /* below: need-specific mood, event */
    int32_t very_low_threshold;                   /* below: sad */
    int32_t happy_threshold;                      /* all needs at or above: happy */
    int64_t offline_decay_cap_s;                  /* ADR 0003: at most 8 h of need decay */
    int64_t offline_age_cap_s;                    /* age gained per jump at most */
    /* growing up (user, 2026-10-21): due on a birthday, then waits for the child's tap */
    uint8_t grow_child_days;   /* baby -> child on this day after hatching (weekly birthday) */
    uint8_t grow_adult_months; /* child -> adult on this monthly birthday */
    int64_t legacy_stage_s[PET_STAGE_COUNT]; /* the old age thresholds: saves without a stage */
    int64_t dizzy_s;
    int32_t feed_satiety, feed_hygiene, feed_full_at;
    int32_t clean_full_at; /* washing declined from here on, like feeding (user, 2026-10-18) */
    int32_t play_fun, play_energy, play_satiety, play_min_energy;
    int32_t play_burst_count; /* this many plays within play_burst_window_s ... */
    int64_t play_burst_window_s;
    int64_t play_rest_s; /* ... and playing is declined for this long (user, 2026-10-17) */
    int32_t play_burst_count_weekend; /* Saturday and Sunday: more play (user, 2026-10-21) */
    int64_t play_rest_weekend_s;
    int32_t play_hygiene;           /* playing gets Kuboli a little dirty (user, 2026-10-21) */
    int32_t teeth_before_night_min; /* teeth due this long before the night rest (user) */
    /* lunch hunger at the weekend (user, 2026-10-22): from lunch_from_min to lunch_at_min
     * (local) a line falls from 100 % to lunch_satiety; satiety above it sinks faster by
     * lunch_extra_per_min until it meets the line */
    int32_t lunch_from_min, lunch_at_min, lunch_satiety, lunch_extra_per_min;
    int32_t pet_fun;
    int32_t pet_fun_cap;        /* stroking never raises fun above this (user, 2026-10-17) */
    int32_t comfort_fun;        /* extra fun when a sad Kuboli gets care */
    int64_t comfort_cooldown_s; /* at most once per this interval */
    int32_t shake_fun;
    int32_t brush_hygiene;    /* brushing the teeth adds this much cleanliness */
    int32_t meal_apples;      /* this many apples ... */
    int64_t meal_window_s;    /* ... within this time make a meal: then the teeth are due */
    uint8_t star_pending_max; /* unclaimed stars kept at most */
    uint8_t sad_comfort_min;  /* a sadness this long costs the day's star (comforted before: not) */
    uint8_t theme_price[PET_THEME_COUNT]; /* stars per theme (user, 2026-10-19) */
} pet_balance_t;

extern const pet_balance_t k_pet_balance;

#endif
