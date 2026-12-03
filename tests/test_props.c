/* Long-run properties of the game core (ADR 0019, step 8): random care over simulated weeks,
 * with jumps in time (also backwards, as when the clock is set), must keep every value in range,
 * let the stage only grow, and every state the game can reach must survive saving and loading
 * unchanged (a state the loader rejects would start a new Kuboli after a restart). */
#include <stdint.h>
#include <string.h>

#include "pet_core.h"
#include "save.h"
#include "test_common.h"

#define T0 1792368000LL /* Monday 2026-10-19 00:00 UTC */
#define RUNS 24
#define STEPS 4000

static uint32_t s_rng;

static uint32_t rnd(uint32_t n)
{
    s_rng ^= s_rng << 13;
    s_rng ^= s_rng >> 17;
    s_rng ^= s_rng << 5;
    return n ? s_rng % n : 0;
}

/* encode -> decode -> encode gives the same bytes */
static int roundtrip(const pet_state_t *s, int64_t now)
{
    save_data_t d = {.pet = *s, .saved_utc = now};
    d.settings = (save_settings_t){.auto_dst = true,
                                   .fixed_offset_min = 60,
                                   .night_start_min = 19 * 60 + 30,
                                   .night_end_min = 7 * 60,
                                   .volume = 60,
                                   .pin_on = false,
                                   .pin = 0};
    uint8_t a[SAVE_RECORD_MAX], b[SAVE_RECORD_MAX];
    const size_t la = save_encode(&d, 7, a, sizeof(a));
    save_data_t back;
    uint32_t seq = 0;
    if (la == 0 || save_decode(a, la, &back, &seq) != SAVE_OK) {
        return 1;
    }
    const size_t lb = save_encode(&back, seq, b, sizeof(b));
    return lb != la || memcmp(a, b, la) != 0 ? 2 : 0;
}

static void run(uint32_t seed)
{
    s_rng = seed * 2654435761u + 7;
    const pet_config_t cfg = pet_default_config();
    pet_state_t s;
    int64_t now = T0 + (int64_t)rnd(86400);
    pet_init(&s, &cfg, now);
    pet_stage_t stage = pet_stage(&s);
    int bad_range = 0, bad_stage = 0, bad_save = 0, bad_other = 0;
    for (int i = 0; i < STEPS; i++) {
        /* time passes: seconds to hours, sometimes days, sometimes backwards (clock set) */
        const uint32_t kind = rnd(100);
        if (kind < 3) {
            now -= (int64_t)rnd(3600);
        } else if (kind < 6) {
            now += (int64_t)rnd(3 * 86400);
        } else {
            now += 1 + (int64_t)rnd(kind < 50 ? 120 : 3 * 3600);
        }
        pet_advance(&s, &cfg, now);
        switch (rnd(8)) {
        case 0:
        case 1:
        case 2:
            pet_action(&s, &cfg, (pet_action_t)rnd(PET_ACTION_COUNT), now);
            break;
        case 3:
            pet_wash(&s, &cfg, (int32_t)rnd(PET_NEED_MAX + 1), now);
            break;
        case 4:
            pet_claim_star(&s);
            break;
        case 5:
            pet_unlock_theme(&s, (pet_theme_t)rnd(PET_THEME_COUNT));
            break;
        case 6:
            pet_wear_look(&s, &cfg, (pet_theme_t)rnd(PET_THEME_COUNT),
                          (pet_color_t)rnd(PET_COLOR_COUNT + 1), now);
            break;
        default:
            if (pet_stage_due(&s, &cfg, now) != pet_stage(&s)) {
                pet_grow(&s, &cfg, now);
            }
            break;
        }
        for (int n = 0; n < PET_NEED_COUNT; n++) {
            bad_range += s.need[n] < 0 || s.need[n] > PET_NEED_MAX;
        }
        bad_range += s.star_pending > PET_STAR_PENDING_MAX || s.theme >= PET_ANIMALS ||
                     s.color >= PET_COLOR_COUNT || s.theme_changes > PET_LOOK_CHANGES ||
                     s.grown > PET_STAGE_COUNT;
        bad_other += s.theme != PET_THEME_CLASSIC && !pet_theme_unlocked(&s, (pet_theme_t)s.theme);
        bad_other += !pet_color_unlocked(&s, (pet_color_t)s.color);
        bad_other += (int)pet_mood(&s, now) < 0 || (int)pet_need_to_show(&s) < 0 ||
                     (int)pet_need_to_show(&s) > PET_NEED_COUNT;
        const pet_stage_t st = pet_stage(&s);
        bad_stage += st < stage || st >= PET_STAGE_COUNT;
        stage = st;
        if (i % 16 == 0) {
            const int r = roundtrip(&s, now);
            if (r && !bad_save) {
                printf("seed %u step %d: save %s (stage %d, theme %d, stars %u, pending %u)\n",
                       (unsigned)seed, i, r == 1 ? "rejected" : "changed", st, s.theme,
                       (unsigned)s.stars, (unsigned)s.star_pending);
            }
            bad_save += r != 0;
        }
    }
    CHECK(bad_range == 0);
    CHECK(bad_stage == 0);
    CHECK(bad_save == 0);
    CHECK(bad_other == 0);
}

void test_props(void)
{
    for (uint32_t seed = 1; seed <= RUNS; seed++) {
        run(seed);
    }
}
