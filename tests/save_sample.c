/* The sample save game (ADR 0021). Never change the values of existing fields: the frozen files
 * in fixtures/saves/ were written from them. New fields get a value here when they are added. */
#include "save_sample.h"

#include <string.h>

void save_sample(save_data_t *d)
{
    memset(d, 0, sizeof(*d));
    pet_state_t *p = &d->pet;
    p->need[PET_NEED_SATIETY] = 70000;
    p->need[PET_NEED_ENERGY] = 55000;
    p->need[PET_NEED_FUN] = 40000;
    p->need[PET_NEED_HYGIENE] = 85000;
    p->last_utc = 1792440000; /* 2026-10-21, 20:00 UTC */
    p->age_s = 12 * 86400 + 3600;
    p->dizzy_until_utc = 0;
    p->comfort_ready_utc = 1792443600;
    p->play_window_utc = 1792436400;
    p->play_rest_until_utc = 0;
    p->asleep = 1;
    p->put_to_bed = 1;
    p->play_count = 2;
    p->teeth_due = 1;
    p->meal_apples = 1;
    p->unhatched = 0;
    p->hatch_utc = 1791400000;
    p->stars = 3;
    p->themes = 0x0B; /* classic, hamster, puppy */
    p->theme = 3;     /* puppy */
    p->star_pending = 1;
    p->day_sad = 0;
    p->day_cared = 1;
    p->theme_day = 20746;
    p->theme_changes = 2; /* since v0.19.0, orange as in every sample before */
    p->grown = 2;         /* child */
    p->meal_window_utc = 1792432800;
    p->day_sad_min = 0; /* star diary (2026-10-29): two evenings */
    p->day_sad_needs = 0;
    p->diary[0] = (pet_diary_day_t){.day = 20747, .flags = PET_DIARY_STAR};
    p->diary[1] = (pet_diary_day_t){.day = 20746,
                                    .sad_min = 15 * 60 + 40,
                                    .flags = PET_DIARY_SAD | PET_DIARY_LOW,
                                    .sad_needs = 0x05,
                                    .low_needs = 0x02};
    d->settings.auto_dst = true;
    d->settings.fixed_offset_min = 60;
    d->settings.night_start_min = 19 * 60 + 30;
    d->settings.night_end_min = 7 * 60;
    d->settings.volume = 60;
    d->settings.pin_on = false; /* no PIN in the repo */
    d->settings.pin = 0;
    d->saved_utc = 1792440000;
}
