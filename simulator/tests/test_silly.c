/* The silly mode (ADR 0027, the user's idea of a distraction during a tantrum, 2026-11-26): the
 * parents start and end it with BOOT and KEY3; shaking or tapping shows a silly face with its
 * sound, every face once before one comes again; it ends by itself after 2 min without input,
 * also in the night rest, where it has its sound too and Kuboli sleeps on. No effect on the pet. */
#include <stdio.h>
#include <string.h>

#include "sim.h"

#define NIGHT_22 (SCENE_T0 + 14 * 3600) /* 22:00, night rest */

static const char *const k_face[UI_SILLY_FACES] = {"tongue", "pirate", "cross", "sneeze",
                                                   "clown",  "flip",   "burp",  "fart"};

static void awake_by_day(void)
{
    pet_state_t s = pet_with(15, 70, 70, 70, 70, false);
    set_pet(&s);
    ui_input_activity();
    run_for(1500);
}

static void start(void)
{
    trace_clear();
    ui_input_silly_keys();
    run_for(600);
    EXPECT(ui_silly_on(), "the keys did not start the silly mode:\n%s", trace_text());
}

/* the next face, after the gap between faces; returns it (-1: none) */
static int next_by(bool shake, bool hard)
{
    if (shake) {
        ui_input_shake(hard);
    } else {
        tap(W / 2, H / 2);
    }
    run_for(UI_SILLY_GAP_MS + 100);
    return ui_silly_debug_face();
}

static bool any_action(void)
{
    const char *t = trace_text();
    return strncmp(t, "action ", 7) == 0 || strstr(t, "\naction ") != NULL;
}

SIM_TEST(silly_on_and_off_by_keys)
{
    awake_by_day();
    start();
    EXPECT(traced("silly on") && strcmp(ui_view(), "silly") == 0, "view %s:\n%s", ui_view(),
           trace_text());
    EXPECT(sim_display_on(), "the screen is dark");
    EXPECT(ui_silly_debug_face() == -1, "a face before any shaking");
    /* the night light key does nothing meanwhile */
    ui_input_nightlight_key();
    run_for(600);
    EXPECT(ui_silly_on() && ui_nightlight_level() == 0, "KEY3 left the silly mode");
    ui_input_silly_keys();
    run_for(600);
    EXPECT(!ui_silly_on() && traced("silly off") && strcmp(ui_view(), "home") == 0,
           "the keys did not end it (view %s):\n%s", ui_view(), trace_text());
    EXPECT(sim_display_on(), "by day the screen should stay on after it");
    EXPECT(!any_action(), "the pet was touched:\n%s", trace_text());
}

SIM_TEST(silly_shake_and_tap_show_faces)
{
    awake_by_day();
    start();
    int last = -1;
    for (int i = 0; i < 3; i++) {
        trace_clear();
        const int f = next_by(i != 1, i == 2); /* a shake, a tap, a hard shake */
        EXPECT(f >= 0 && f < UI_SILLY_FACES && f != last, "input %d: face %d after %d", i, f, last);
        if (f < 0 || f >= UI_SILLY_FACES) {
            return;
        }
        char ev[32];
        snprintf(ev, sizeof(ev), "silly face %s", k_face[f]);
        EXPECT(traced(ev), "input %d: no %s:\n%s", i, ev, trace_text());
        snprintf(ev, sizeof(ev), "sound silly %s", k_face[f]);
        EXPECT(traced(ev), "input %d: no %s:\n%s", i, ev, trace_text());
        last = f;
    }
    /* a tap near the edge counts too: anywhere on the screen */
    EXPECT(next_by(false, false) != last, "a tap at the edge showed no new face");
    tap(30, H / 2);
    run_for(UI_SILLY_GAP_MS + 100);
    EXPECT(ui_pet_state()->dizzy_until_utc == 0, "a hard shake made Kuboli dizzy");
    EXPECT(!any_action(), "the pet was touched:\n%s", trace_text());
    shot("80a-quatsch");
}

/* inputs closer than the gap show no new face and queue no sounds */
SIM_TEST(silly_gap_between_faces)
{
    awake_by_day();
    start();
    ui_input_shake(false);
    run_for(100);
    const int f = ui_silly_debug_face();
    trace_clear();
    for (int i = 0; i < 5; i++) {
        tap(W / 2, H / 2);
        run_for(200);
    }
    EXPECT(ui_silly_debug_face() == f, "a face came within the gap");
    EXPECT(!strstr(trace_text(), "sound silly"), "sounds within the gap:\n%s", trace_text());
}

/* every face once in eight; never the same twice in a row */
SIM_TEST(silly_eight_faces_without_repeat)
{
    awake_by_day();
    start();
    int last = -1;
    for (int round = 0; round < 4; round++) {
        bool seen[UI_SILLY_FACES] = {false};
        for (int i = 0; i < UI_SILLY_FACES; i++) {
            const int f = next_by(i % 2 == 0, false);
            EXPECT(f >= 0 && f < UI_SILLY_FACES, "no face");
            if (f < 0 || f >= UI_SILLY_FACES) {
                return;
            }
            EXPECT(!seen[f], "round %d: %s twice", round, k_face[f]);
            EXPECT(f != last, "round %d: %s twice in a row", round, k_face[f]);
            seen[f] = true;
            last = f;
        }
    }
}

/* it ends after 2 min without shaking or tapping; until then the screen stays on */
SIM_TEST(silly_ends_after_two_minutes)
{
    awake_by_day();
    start();
    run_for(UI_SILLY_IDLE_MS - 10000);
    EXPECT(ui_silly_on() && sim_display_on(), "ended or dark before 2 min");
    next_by(true, false); /* shaking starts the 2 min again */
    run_for(UI_SILLY_IDLE_MS - 10000);
    EXPECT(ui_silly_on(), "shaking did not start the 2 min again");
    run_for(12000);
    EXPECT(!ui_silly_on() && traced("silly off (idle)"), "still on after 2 min:\n%s", trace_text());
    EXPECT(strcmp(ui_view(), "home") == 0, "view %s", ui_view());
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    EXPECT(!sim_display_on(), "the screen stayed on afterwards");
}

/* in the night rest: started from the dark, with sound; afterwards dark and asleep */
SIM_TEST(silly_at_night_with_sound_sleeps_on)
{
    at(NIGHT_22);
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    set_pet(&s);
    const ui_battery_t b = {.pct = 80, .usb = false, .full = false};
    ui_set_battery(&b);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    EXPECT(!sim_display_on() && ui_night_deep_sleep_ok(), "not dark and ready for the night");
    ui_input_nightlight_key(); /* the night light on: the silly mode replaces it */
    run_for(1000);
    start();
    EXPECT(sim_display_on() && ui_nightlight_level() == 0, "screen or night light");
    EXPECT(!ui_night_deep_sleep_ok(), "deep sleep allowed during the silly mode");
    trace_clear();
    const int f = next_by(true, false);
    EXPECT(f >= 0 && strstr(trace_text(), "sound silly"), "no face or no sound at night:\n%s",
           trace_text());
    run_for(UI_SILLY_IDLE_MS + 2000);
    EXPECT(!ui_silly_on() && !sim_display_on(), "not ended and dark:\n%s", trace_text());
    EXPECT(ui_pet_state()->asleep, "Kuboli woke up");
    EXPECT(ui_night_deep_sleep_ok(), "the night's deep sleep is blocked afterwards");
    EXPECT(!any_action(), "the pet was touched:\n%s", trace_text());
}

/* nothing of the pet changes: no care, no play, no dizziness, no stars */
SIM_TEST(silly_no_effect_on_the_pet)
{
    awake_by_day();
    const pet_state_t before = *ui_pet_state();
    start();
    for (int i = 0; i < 12; i++) {
        next_by(i % 3 != 0, i % 4 == 0);
    }
    ui_input_silly_keys();
    run_for(600);
    const pet_state_t *after = ui_pet_state();
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        EXPECT(after->need[n] <= before.need[n], "need %d rose", n);
    }
    EXPECT(after->dizzy_until_utc == 0 && after->play_count == before.play_count &&
               after->comfort_ready_utc == before.comfort_ready_utc &&
               after->stars == before.stars && after->star_pending == before.star_pending &&
               after->day_cared == before.day_cared && after->asleep == before.asleep,
           "the pet changed");
    EXPECT(!any_action(), "the pet was touched:\n%s", trace_text());
}

/* each face within the screen in every look (stage and theme), and back to normal after */
SIM_TEST(silly_faces_in_every_look)
{
    static const int k_age[3] = {1, 5, 30}; /* baby, child, adult (by age: 2 and 14 days) */
    for (int st = 0; st < 3; st++) {
        for (int th = 0; th < PET_THEME_COUNT; th++) {
            pet_state_t s = pet_with(k_age[st], 70, 70, 70, 70, false);
            s.themes = 0x7F;
            s.theme = (uint8_t)th;
            set_pet(&s);
            ui_input_activity();
            run_for(300);
            EXPECT(pet_stage(ui_pet_state()) == (pet_stage_t)st, "stage %d set up as %d", st,
                   (int)pet_stage(ui_pet_state()));
            start();
            for (int f = 0; f < UI_SILLY_FACES; f++) {
                ui_silly_debug_show(f);
                run_for(UI_SILLY_GAP_MS + 300);
                EXPECT(ui_silly_debug_face() == f, "stage %d theme %d: face %d not shown", st, th,
                       f);
                char ctx[48];
                snprintf(ctx, sizeof(ctx), "silly %s stage %d theme %d", k_face[f], st, th);
                check_screen(ctx);
                if (st == 1 && th == 0) {
                    char name[32];
                    snprintf(name, sizeof(name), "80b-quatsch-%s", k_face[f]);
                    shot(name);
                }
            }
            ui_input_silly_keys();
            run_for(600);
            EXPECT(!ui_silly_on(), "stage %d theme %d: did not end", st, th);
        }
    }
}
