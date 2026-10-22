/* Everything back to normal (ADR 0019, step 6): after every reaction Kuboli must look exactly as
 * before (user, 2026-10-21: the bright glow stayed after growing). From rest, in every stage,
 * with and without ears, upright and fallen over. */
#include <stdio.h>
#include <stdlib.h>

#include "sim.h"
#include "ui_kuboli.h"

static const char *const k_react[] = {
    "eat", "play", "wash",   "pet",   "no",          "wake",      "stroke",  "tickle", "look",
    "hop", "yawn", "wiggle", "greet", "greet-needy", "greet-sad", "brushed", "alarm"};

static const struct {
    const char *name;
    int16_t x, y;
} k_pos[] = {{"aufrecht", 0, 1000}, {"rechts", -1000, 0}, {"kopf", 0, -1000}, {"links", 1000, 0}};

/* waits until Kuboli has finished whatever it does */
static void settle(void)
{
    for (int i = 0; i < 100 && !kuboli_settled(); i++) {
        run_for(100);
    }
    EXPECT(kuboli_settled(), "Kuboli does not come to rest");
}

static void restore(int64_t age, pet_theme_t theme)
{
    for (size_t p = 0; p < sizeof(k_pos) / sizeof(k_pos[0]); p++) {
        pet_state_t s = pet_with(age, 80, 80, 80, 80, false);
        s.themes = 0x7E;
        s.theme = (uint8_t)theme;
        set_pet(&s);
        tilt_for(k_pos[p].x, k_pos[p].y, 0, 4000);
        settle();
        for (int r = 0; r <= UI_REACT_ALARM; r++) {
            if (r == UI_REACT_ALARM) {
                continue; /* the alarm sign stays up until the alarm is off: tested in "timer" */
            }
            ui_input_activity(); /* the screen stays on: a dark board pauses LVGL */
            settle();
            char *before = kuboli_snapshot();
            ui_kuboli_react((ui_react_t)r);
            run_for(300);
            settle();
            char ctx[96];
            snprintf(ctx, sizeof(ctx), "%s after %s, %s", k_pos[p].name, k_react[r],
                     pet_stage(ui_pet_state()) == PET_STAGE_BABY    ? "baby"
                     : pet_stage(ui_pet_state()) == PET_STAGE_CHILD ? "kind"
                                                                    : "gross");
            expect_same_look(ctx, before);
            free(before);
        }
    }
}

#define RESTORE(age, th, name)                                                                     \
    SIM_TEST(restore_##name)                                                                       \
    {                                                                                              \
        restore(age, th);                                                                          \
    }

RESTORE(1, PET_THEME_CLASSIC, baby_klassisch)
RESTORE(1, PET_THEME_KITTEN, baby_kaetzchen)
RESTORE(1, PET_THEME_PUPPY, baby_huendchen)
RESTORE(4, PET_THEME_CLASSIC, kind_klassisch)
RESTORE(4, PET_THEME_KITTEN, kind_kaetzchen)
RESTORE(4, PET_THEME_PUPPY, kind_huendchen)
RESTORE(15, PET_THEME_CLASSIC, gross_klassisch)
RESTORE(15, PET_THEME_KITTEN, gross_kaetzchen)
RESTORE(15, PET_THEME_PUPPY, gross_huendchen)

/* after growing Kuboli must look like a child that never grew (user, 2026-10-21, photo: the
 * glow stayed bright); the child for comparison is made in a fresh copy of the test */
static void child_on_day_7(uint8_t grown)
{
    pet_state_t s = pet_with(7, 80, 80, 80, 80, false);
    s.hatch_utc = SCENE_T0 - 7 * DAY - 3600;
    s.grown = grown;
    set_pet(&s);
    ui_input_activity();
}

static void never_grew(void)
{
    child_on_day_7(PET_STAGE_CHILD + 1);
    run_for(15000);
    settle();
}

SIM_TEST(restore_after_growing)
{
    char *reference = fresh_snapshot(never_grew);
    child_on_day_7(PET_STAGE_BABY + 1);
    run_for(5500);
    EXPECT(ui_debug_growing(), "no cake");
    tap(240, 260);
    run_for(9500);
    settle();
    expect_same_look("a child after growing vs. one that never grew", reference);
    free(reference);
}
