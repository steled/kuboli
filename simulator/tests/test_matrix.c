/* Every life stage x theme x mood x party hat x position (ADR 0019, step 4): Kubolis parts must
 * belong together and nothing may be cut off. The positions are reached by tilting, as on the
 * board, so the turns between them are tested too (the hat once stayed behind). */
#include <stdio.h>

#include "sim.h"

static const char *const k_stage[PET_STAGE_COUNT] = {"baby", "kind", "gross"};
static const char *const k_theme[PET_THEME_COUNT] = {
    "klassisch", "hamster", "kaetzchen", "huendchen", "blau", "gruen", "lila"};

/* positions in the order they are tilted to; "links-rechts" turns from one side straight onto
 * the other, which Kuboli takes as standing on its head (user) */
static const struct {
    const char *name;
    int16_t x, y;
} k_pos[] = {
    {"aufrecht", 0, 1000}, {"rechts", -1000, 0},       {"kopf", 0, -1000},
    {"links", 1000, 0},    {"links-rechts", -1000, 0},
};

static void matrix(pet_stage_t stage, pet_theme_t theme)
{
    static const int16_t k_age_party[PET_STAGE_COUNT] = {0, 7, 14}; /* birthdays */
    static const int16_t k_age[PET_STAGE_COUNT] = {1, 4, 15};
    for (int state = 0; state < 6; state++) {
        const bool party = state & 1;
        const int mood = state / 2; /* 0 happy, 1 sad, 2 asleep (a nap) */
        const int64_t age = party ? k_age_party[stage] : k_age[stage];
        pet_state_t s = pet_with(age, mood == 1 ? 25 : 80, mood == 2 ? 30 : 80, mood == 1 ? 8 : 80,
                                 80, mood == 2);
        s.grown = (uint8_t)(stage + 1);
        s.hatch_utc =
            party ? SCENE_T0 - age * DAY - (age ? 0 : 2 * 3600) : SCENE_T0 - age * DAY - 3 * 3600;
        s.age_s = SCENE_T0 - s.hatch_utc;
        s.themes = 0x7E;
        s.theme = (uint8_t)theme;
        set_pet(&s);
        ui_debug_reset_birthday();
        tilt_for(0, 1000, 0, 4000); /* upright again */
        for (size_t i = 0; i < sizeof(k_pos) / sizeof(k_pos[0]); i++) {
            ui_input_activity();
            tilt_for(k_pos[i].x, k_pos[i].y, 0, 4000); /* ~3 s on an edge: it falls over */
            run_for(1500);
            char name[96];
            snprintf(name, sizeof(name), "m-%s-%s-%s%s-%s", k_stage[stage], k_theme[theme],
                     mood == 0   ? "froh"
                     : mood == 1 ? "traurig"
                                 : "schlaeft",
                     party ? "-hut" : "", k_pos[i].name);
            shot(name);
            check_kuboli(name, party);
        }
    }
}

#define MATRIX(st, th, name)                                                                       \
    SIM_TEST(matrix_##name)                                                                        \
    {                                                                                              \
        matrix(st, th);                                                                            \
    }

MATRIX(PET_STAGE_BABY, PET_THEME_CLASSIC, baby_klassisch)
MATRIX(PET_STAGE_BABY, PET_THEME_HAMSTER, baby_hamster)
MATRIX(PET_STAGE_BABY, PET_THEME_KITTEN, baby_kaetzchen)
MATRIX(PET_STAGE_BABY, PET_THEME_PUPPY, baby_huendchen)
MATRIX(PET_STAGE_BABY, PET_THEME_BLUE, baby_blau)
MATRIX(PET_STAGE_BABY, PET_THEME_GREEN, baby_gruen)
MATRIX(PET_STAGE_BABY, PET_THEME_PURPLE, baby_lila)
MATRIX(PET_STAGE_CHILD, PET_THEME_CLASSIC, kind_klassisch)
MATRIX(PET_STAGE_CHILD, PET_THEME_HAMSTER, kind_hamster)
MATRIX(PET_STAGE_CHILD, PET_THEME_KITTEN, kind_kaetzchen)
MATRIX(PET_STAGE_CHILD, PET_THEME_PUPPY, kind_huendchen)
MATRIX(PET_STAGE_CHILD, PET_THEME_BLUE, kind_blau)
MATRIX(PET_STAGE_CHILD, PET_THEME_GREEN, kind_gruen)
MATRIX(PET_STAGE_CHILD, PET_THEME_PURPLE, kind_lila)
MATRIX(PET_STAGE_ADULT, PET_THEME_CLASSIC, gross_klassisch)
MATRIX(PET_STAGE_ADULT, PET_THEME_HAMSTER, gross_hamster)
MATRIX(PET_STAGE_ADULT, PET_THEME_KITTEN, gross_kaetzchen)
MATRIX(PET_STAGE_ADULT, PET_THEME_PUPPY, gross_huendchen)
MATRIX(PET_STAGE_ADULT, PET_THEME_BLUE, gross_blau)
MATRIX(PET_STAGE_ADULT, PET_THEME_GREEN, gross_gruen)
MATRIX(PET_STAGE_ADULT, PET_THEME_PURPLE, gross_lila)

/* the gift box before hatching, tilted every way */
SIM_TEST(matrix_geschenk)
{
    for (size_t i = 0; i < sizeof(k_pos) / sizeof(k_pos[0]); i++) {
        tilt_for(k_pos[i].x, k_pos[i].y, 0, 4000);
        run_for(1500);
        char name[64];
        snprintf(name, sizeof(name), "m-geschenk-%s", k_pos[i].name);
        shot(name);
        EXPECT(ui_pet_state()->unhatched, "tilting unwrapped the gift box");
    }
}
