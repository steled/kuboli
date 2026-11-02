#include "pet_balance.h"

#define PCT(x) ((int32_t)((x) * 1000)) /* percent to need units */
#define HOURS(h) ((int64_t)(h) * 3600)
#define DAYS(d) ((int64_t)(d) * 86400)

/* Balancing table, ADR 0015. Rates in %/h are given as units per minute (1 %/h = 1000/60). */
const pet_balance_t k_pet_balance = {
    .decay_awake_per_min =
        {
            [PET_NEED_SATIETY] = 167, /* 10 %/h: full to 40 % in 6 h */
            [PET_NEED_ENERGY] = 67,   /* 4 %/h: 07:00 to 19:30 leaves ~35 % with play */
            [PET_NEED_FUN] = 133,     /* 8 %/h */
            [PET_NEED_HYGIENE] = 70,  /* 4.2 %/h */
        },
    .decay_asleep_per_min =
        {
            [PET_NEED_SATIETY] = 70,  /* 4.2 %/h: a 12 h night costs ~50 % (user) */
            [PET_NEED_ENERGY] = -200, /* +12 %/h */
            [PET_NEED_FUN] = 0,
            [PET_NEED_HYGIENE] = 33, /* 2 %/h */
        },
    .low_threshold = PCT(30),
    .very_low_threshold = PCT(10),
    .happy_threshold = PCT(70),
    .offline_decay_cap_s = HOURS(8),
    .offline_age_cap_s = HOURS(24),
    .grow_child_days = 7,
    .grow_adult_months = 1,
    .legacy_stage_s = {[PET_STAGE_BABY] = 0,
                       [PET_STAGE_CHILD] = DAYS(2),
                       [PET_STAGE_ADULT] = DAYS(14)},
    .dizzy_s = 10,
    .feed_satiety = PCT(25), /* one apple; a meal takes 2-4 (user) */
    .feed_hygiene = PCT(1),  /* per apple */
    .feed_full_at = PCT(90),
    .clean_full_at = PCT(90),
    .play_fun = PCT(40),
    .play_energy = PCT(5),
    .play_satiety = PCT(5),
    .play_min_energy = PCT(10),
    .play_burst_count = 4, /* keeps children from sitting in front of Kuboli for too long */
    .play_burst_window_s = 30 * 60,
    .play_rest_s = 45 * 60, /* user: at least 30 min, rather longer */
    .play_burst_count_weekend = 6,
    .play_rest_weekend_s = 30 * 60,
    .play_hygiene = PCT(3),
    .teeth_before_night_min = 30,
    .lunch_from_min = 10 * 60 + 30,
    .lunch_at_min = 12 * 60,
    .lunch_satiety = PCT(50),   /* hungry for lunch even after a late breakfast */
    .lunch_extra_per_min = 500, /* +30 %/h */
    .pet_fun = PCT(10),
    .pet_fun_cap = PCT(50), /* stroking makes content, playing makes happy */
    .comfort_fun = PCT(20),
    .comfort_cooldown_s = HOURS(2),
    .shake_fun = PCT(3),
    .brush_hygiene = PCT(20), /* a night costs ~24 % cleanliness: brushing makes up most */
    .meal_apples = 3,
    .meal_window_s = 30 * 60,
    .star_pending_max = PET_STAR_PENDING_MAX,
    /* comfort counts (user, 2026-11-02): two afternoons hungry while the child was away cost
     * the star although it cared afterwards */
    .sad_comfort_min = 120,
    .theme_price = {[PET_THEME_CLASSIC] = 0,
                    [PET_THEME_HAMSTER] = 4,
                    [PET_THEME_KITTEN] = 6,
                    [PET_THEME_PUPPY] = 6,
                    [PET_THEME_BLUE] = 2,
                    [PET_THEME_GREEN] = 2,
                    [PET_THEME_PURPLE] = 2},
};
