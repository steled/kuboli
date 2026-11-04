/* The night light (user, 2026-10-24): the right key (KEY3) in the night rest steps off -> dim ->
 * medium -> bright -> off; moon and stars on black, a still picture (LVGL paused, the chip may
 * sleep). It starts with a full moon that wanes every 2 min, so the 30 min can be seen (user,
 * 2026-10-24); a thin crescent fades out over the last 2 min. In the minutes between, a few stars
 * fade out and as many new ones appear elsewhere. Against burn-in the picture sits a little
 * differently each night and moves a few pixels on every step. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sim.h"

#define NIGHT_22 (SCENE_T0 + 14 * 3600) /* 22:00, night rest */

static void asleep_at_night(void)
{
    at(NIGHT_22);
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    set_pet(&s);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
}

/* KEY3 steps the levels; each one is a still picture; the pet sleeps on */
SIM_TEST(nightlight_levels)
{
    asleep_at_night();
    EXPECT(!sim_display_on(), "the screen is on before the night light");
    trace_clear();
    static const uint8_t k_want[3] = {UI_NIGHTLIGHT_DIM, UI_NIGHTLIGHT_MEDIUM,
                                      UI_NIGHTLIGHT_BRIGHT};
    for (int level = 1; level <= 3; level++) {
        ui_input_nightlight_key();
        run_for(1000);
        char ev[24];
        snprintf(ev, sizeof(ev), "nightlight %d", level);
        EXPECT(traced(ev), "no %s:\n%s", ev, trace_text());
        EXPECT(ui_nightlight_level() == level && sim_display_on(), "level %d not on", level);
        EXPECT(sim_brightness() == k_want[level - 1], "level %d: brightness %u", level,
               (unsigned)sim_brightness());
        EXPECT(sim_lvgl_paused(), "level %d: LVGL still runs (no still picture)", level);
        if (level == 1) {
            shot("60a-nachtlicht");
        }
    }
    ui_input_nightlight_key();
    run_for(1000);
    EXPECT(ui_nightlight_level() == 0 && !sim_display_on() && traced("nightlight off"),
           "the fourth press did not switch it off:\n%s", trace_text());
    EXPECT(ui_pet_state()->asleep, "Kuboli woke up");
    EXPECT(!traced("sound"), "the night light made a sound:\n%s", trace_text());
}

/* a still picture: nothing is drawn between the shifts; on for the whole 28 min; then it fades
 * out evenly over 2 min and the screen goes dark */
SIM_TEST(nightlight_still_and_fade)
{
    asleep_at_night();
    const int64_t on_at = sim_now();
    ui_input_nightlight_key();
    ui_input_nightlight_key(); /* medium */
    run_for(1000);
    EXPECT(ui_nightlight_debug_moon() == 1000, "no full moon at the start (%d)",
           ui_nightlight_debug_moon());
    sim_frames_reset();
    run_for(50 * 1000); /* before the first change of stars */
    EXPECT(sim_frames_count() == 0, "%d frames drawn by a still picture", sim_frames_count());
    sim_lvgl_run_reset();
    run_for(9 * 60 * 1000 - 50 * 1000 + 1000);
    const double awake = sim_lvgl_run_ms() / (9.0 * 60 * 1000 - 50 * 1000 + 1000);
    printf("LVGL ran %.1f %% of the night light's time\n", awake * 100);
    EXPECT(awake < 0.05, "LVGL ran %.1f %% of the time: no still picture", awake * 100);
    int moon = ui_nightlight_debug_moon();
    for (int min = 9; min < 27; min++) {
        run_for(60 * 1000);
        EXPECT(sim_display_on() && sim_brightness() == UI_NIGHTLIGHT_MEDIUM,
               "minute %d: on %d, brightness %u", min, sim_display_on(),
               (unsigned)sim_brightness());
        const int m = ui_nightlight_debug_moon();
        EXPECT(m <= moon, "minute %d: the moon grew from %d to %d", min, moon, m);
        moon = m;
    }
    /* 28 min: the last step, then the fade starts (on the next background tick) */
    for (int i = 0; i < 90 && sim_brightness() == UI_NIGHTLIGHT_MEDIUM; i++) {
        run_for(1000);
    }
    EXPECT(ui_nightlight_debug_moon() <= 250, "after 28 min the moon is still %d / 1000",
           ui_nightlight_debug_moon());
    shot("60d-nachtlicht-sichel");
    trace_clear();
    uint8_t last = sim_brightness();
    int steps = 0;
    /* the background tick (every 30 s) starts the fade between 28:00 and 28:30 */
    for (int i = 0; i < 240 && sim_display_on(); i++) {
        run_for(1000);
        const uint8_t b = sim_display_on() ? sim_brightness() : 0;
        EXPECT(b <= last, "the fade went up from %u to %u", (unsigned)last, (unsigned)b);
        steps += b < last;
        last = b;
    }
    EXPECT(!sim_display_on() && ui_nightlight_level() == 0 && traced("nightlight off (time)"),
           "not off after 30 min:\n%s", trace_text());
    EXPECT(sim_now() - on_at <= 30 * 60 + 45, "off only after %d s", (int)(sim_now() - on_at));
    EXPECT(steps >= 10, "only %d steps: no gentle fade", steps);
    EXPECT(ui_pet_state()->asleep, "Kuboli woke up");
}

/* burn-in: the picture moves on every step (2 min) and sits differently on another night */
SIM_TEST(nightlight_shifts)
{
    asleep_at_night();
    ui_input_nightlight_key();
    run_for(1000);
    const lv_point_t a = ui_nightlight_debug_offset();
    run_for(75 * 1000); /* the first change of stars is over */
    sim_frames_reset();
    run_for(45 * 1000 + 31000); /* the moon's first step, not yet the next change */
    const lv_point_t b = ui_nightlight_debug_offset();
    EXPECT(a.x != b.x || a.y != b.y, "no shift after 2 min");
    EXPECT(LV_ABS(b.x - a.x) <= 4 && LV_ABS(b.y - a.y) <= 4, "a jump of the picture");
    EXPECT(sim_frames_count() == 1, "%d frames for one step", sim_frames_count());
    shot("60b-nachtlicht-verschoben");
    ui_input_nightlight_key();
    ui_input_nightlight_key();
    ui_input_nightlight_key(); /* off */
    run_for(1000);
    at(NIGHT_22 + 86400); /* the next night */
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    ui_input_nightlight_key();
    run_for(1000);
    const lv_point_t c = ui_nightlight_debug_offset();
    EXPECT(c.x != a.x || c.y != a.y, "the same place on the next night");
    shot("60c-nachtlicht-naechste-nacht");
}

/* another key ends it and wakes the screen as before */
SIM_TEST(nightlight_other_key_and_day)
{
    asleep_at_night();
    ui_input_nightlight_key();
    run_for(1000);
    trace_clear();
    ui_input_activity(); /* PWR or BOOT */
    run_for(1000);
    EXPECT(ui_nightlight_level() == 0 && sim_display_on() && !ui_debug_root_hidden() &&
               sim_brightness() == UI_BRIGHTNESS_NIGHT,
           "another key: level %d, on %d, brightness %u", ui_nightlight_level(), sim_display_on(),
           (unsigned)sim_brightness());
}

/* by day too (user, 2026-11-04: "jederzeit"): KEY3 puts Kuboli to bed and lights the night
 * light; switched off by hand (KEY3 past bright, or another key) Kuboli wakes and is seen again;
 * after its 30 min it goes out and Kuboli sleeps on */
static void awake_by_day(void)
{
    at(SCENE_T0 + 3 * 3600); /* 11:00 */
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    trace_clear();
}

SIM_TEST(nightlight_by_day)
{
    awake_by_day();
    ui_input_nightlight_key();
    run_for(1000);
    EXPECT(ui_nightlight_level() == 1 && sim_display_on() && sim_brightness() == UI_NIGHTLIGHT_DIM,
           "KEY3 by day: level %d, on %d", ui_nightlight_level(), sim_display_on());
    EXPECT(ui_pet_state()->asleep && ui_pet_state()->put_to_bed, "Kuboli is not asleep");
    EXPECT(!traced("sound"), "the night light made a sound:\n%s", trace_text());
    run_for(10 * 60 * 1000);
    EXPECT(ui_nightlight_level() == 1, "by day it went out after 10 min (the morning rule)");
    for (int i = 0; i < 3; i++) { /* medium, bright, off */
        ui_input_nightlight_key();
        run_for(1000);
    }
    EXPECT(ui_nightlight_level() == 0 && sim_display_on() && !ui_debug_root_hidden() &&
               sim_brightness() != UI_NIGHTLIGHT_BRIGHT,
           "off by hand: level %d, on %d, brightness %u", ui_nightlight_level(), sim_display_on(),
           (unsigned)sim_brightness());
    EXPECT(!ui_pet_state()->asleep, "switched off by hand, Kuboli sleeps on");
    run_for(2000);
    check_kuboli("woken by day", -1);
}

SIM_TEST(nightlight_by_day_other_key)
{
    awake_by_day();
    ui_input_nightlight_key();
    run_for(1000);
    ui_input_activity(); /* PWR or BOOT */
    run_for(2000);
    EXPECT(ui_nightlight_level() == 0 && sim_display_on() && !ui_debug_root_hidden(),
           "another key: level %d, on %d", ui_nightlight_level(), sim_display_on());
    EXPECT(!ui_pet_state()->asleep, "another key by day, Kuboli sleeps on");
}

SIM_TEST(nightlight_by_day_runs_out)
{
    awake_by_day();
    ui_input_nightlight_key();
    run_for((UI_NIGHTLIGHT_MIN + 1) * 60 * 1000);
    EXPECT(ui_nightlight_level() == 0 && !sim_display_on() && traced("nightlight off (time)"),
           "not off after 30 min:\n%s", trace_text());
    EXPECT(ui_pet_state()->asleep, "after its time Kuboli woke up");
}

/* lit by day and still on when the night rest begins: switched off it stays dark, Kuboli sleeps
 * on (the night rest decides) */
SIM_TEST(nightlight_by_day_into_the_night)
{
    at(SCENE_T0 + 11 * 3600 + 20 * 60); /* 19:20, the night rest begins at 19:30 */
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    ui_input_nightlight_key();
    run_for(15 * 60 * 1000); /* 19:35 */
    EXPECT(ui_nightlight_level() == 1, "the night rest switched it off");
    trace_clear();
    for (int i = 0; i < 3; i++) {
        ui_input_nightlight_key();
        run_for(1000);
    }
    EXPECT(ui_nightlight_level() == 0 && !sim_display_on(), "off in the night rest: on %d",
           sim_display_on());
    EXPECT(ui_pet_state()->asleep && !traced("sound"), "Kuboli woke in the night rest:\n%s",
           trace_text());
}

/* nothing else reaches it: taps, picking up, tilting, shaking */
SIM_TEST(nightlight_ignores_the_rest)
{
    asleep_at_night();
    ui_input_nightlight_key();
    run_for(1000);
    trace_clear();
    tap(240, 240);
    run_for(500);
    ui_input_pickup();
    run_for(500);
    ui_input_shake(false);
    tilt_for(800, 600, 0, 3000);
    tilt_for(0, 1000, 0, 2000);
    EXPECT(ui_nightlight_level() == 1 && sim_display_on() && sim_brightness() == UI_NIGHTLIGHT_DIM,
           "the night light changed: level %d, brightness %u", ui_nightlight_level(),
           (unsigned)sim_brightness());
    EXPECT(ui_pet_state()->asleep && !traced("sound"), "Kuboli reacted:\n%s", trace_text());
}

/* the end of the night rest and a critical battery switch it off */
SIM_TEST(nightlight_morning_and_battery)
{
    at(SCENE_T0 - 70 * 60); /* 06:50, the night rest ends at 07:00 */
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    set_pet(&s);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    ui_input_nightlight_key();
    run_for(1000);
    EXPECT(ui_nightlight_level() == 1, "no night light at 06:50");
    run_for(11 * 60 * 1000);
    EXPECT(ui_nightlight_level() == 0, "still on after the night rest");
    asleep_at_night();
    ui_input_nightlight_key();
    run_for(1000);
    const ui_battery_t critical = {.pct = 8, .usb = false, .full = false};
    ui_set_battery(&critical);
    run_for(31000);
    EXPECT(ui_nightlight_level() == 0, "still on with a critical battery");
}

static int stars(lv_point_t *p)
{
    return ui_nightlight_debug_stars(p, 64);
}

/* every 2 min, a minute after the moon's step, a few stars go and as many new ones come; always
 * the same number, never on the moon or in the bite's way (checked by the drawing: no overlap) */
SIM_TEST(nightlight_stars_change)
{
    asleep_at_night();
    ui_input_nightlight_key();
    run_for(1000);
    lv_point_t a[64], b[64];
    int na = stars(a);
    EXPECT(na == UI_NIGHTLIGHT_STARS, "%d stars at the start", na);
    for (int round = 0; round < 6; round++) {
        run_for(2 * 60 * 1000);
        const int nb = stars(b);
        EXPECT(nb == UI_NIGHTLIGHT_STARS, "round %d: %d stars", round, nb);
        int kept = 0;
        for (int i = 0; i < nb; i++) {
            for (int j = 0; j < na; j++) {
                kept += b[i].x == a[j].x && b[i].y == a[j].y;
            }
        }
        EXPECT(kept == UI_NIGHTLIGHT_STARS - UI_NIGHTLIGHT_STAR_CHANGE, "round %d: %d stars kept",
               round, kept);
        for (int i = 0; i < nb; i++) {
            for (int j = i + 1; j < nb; j++) {
                const int32_t dx = b[i].x - b[j].x, dy = b[i].y - b[j].y;
                EXPECT(dx * dx + dy * dy >= 16 * 16, "round %d: two stars on each other", round);
            }
        }
        memcpy(a, b, sizeof(a));
        na = nb;
    }
    shot("60e-nachtlicht-neue-sterne");
}

/* the moon wanders across the sky like the real one (user, 2026-10-24): from the left to the
 * right on an arc, highest in the middle; never a star on it */
SIM_TEST(nightlight_moon_wanders)
{
    asleep_at_night();
    ui_input_nightlight_key();
    run_for(1000);
    run_for(60 * 1000); /* sample between the moon's steps (every 2 min) */
    lv_point_t at_min[15];
    for (int step = 0; step <= 14; step++) {
        at_min[step] = ui_nightlight_debug_moon_at();
        lv_point_t st[64];
        const int ns = ui_nightlight_debug_stars(st, 64);
        for (int i = 0; i < ns; i++) {
            const int32_t dx = st[i].x - at_min[step].x, dy = st[i].y - at_min[step].y;
            EXPECT(dx * dx + dy * dy > (UI_NIGHTLIGHT_MOON_R + 8) * (UI_NIGHTLIGHT_MOON_R + 8),
                   "step %d: a star on the moon", step);
        }
        if (step > 0) {
            EXPECT(at_min[step].x > at_min[step - 1].x, "step %d: the moon went %d -> %d", step,
                   (int)at_min[step - 1].x, (int)at_min[step].x);
        }
        if (step < 14) {
            for (int s = 0; s < 4; s++) { /* in between the stars change: check them too */
                run_for(30 * 1000);
                const int n2 = ui_nightlight_debug_stars(st, 64);
                for (int i = 0; i < n2; i++) {
                    const int32_t dx = st[i].x - at_min[step].x, dy = st[i].y - at_min[step].y;
                    EXPECT(dx * dx + dy * dy >
                               (UI_NIGHTLIGHT_MOON_R + 8) * (UI_NIGHTLIGHT_MOON_R + 8),
                           "step %d: a new star on the moon", step);
                }
            }
        }
        if (step == 7) {
            shot("60f-nachtlicht-mond-oben");
        }
    }
    EXPECT(at_min[14].x - at_min[0].x >= 200, "the moon wandered only %d px",
           (int)(at_min[14].x - at_min[0].x));
    EXPECT(at_min[7].y < at_min[0].y - 60 && at_min[7].y < at_min[14].y - 60, "no arc: %d, %d, %d",
           (int)at_min[0].y, (int)at_min[7].y, (int)at_min[14].y);
}

/* memory (32 bit = the board's 96 KB): light enough, and nothing left over when it is off */
SIM_TEST(nightlight_memory)
{
    asleep_at_night();
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    const size_t before = mon.total_size - mon.free_size;
    ui_input_nightlight_key();
    run_for(5 * 60 * 1000); /* a few changes of stars and moon steps */
    lv_mem_monitor(&mon);
    printf("LVGL heap: peak %u bytes, %u before\n", (unsigned)mon.max_used, (unsigned)before);
    if (mon.total_size && sizeof(void *) == 4) {
        EXPECT(mon.max_used < 80 * 1024, "peak %u bytes with the night light",
               (unsigned)mon.max_used);
    }
    for (int i = 0; i < 3; i++) {
        ui_input_nightlight_key();
    }
    run_for(2000);
    EXPECT(ui_nightlight_level() == 0, "not off");
    lv_mem_monitor(&mon);
    EXPECT(!mon.total_size || mon.total_size - mon.free_size <= before + 1024,
           "LVGL heap grew from %u to %u", (unsigned)before,
           (unsigned)(mon.total_size - mon.free_size));
}

/* in the night rest the key starts it at once, also while the screen is still on (user,
 * 2026-10-24: no waiting until it goes dark); not over the open parents' menu */
SIM_TEST(nightlight_from_a_lit_screen)
{
    asleep_at_night();
    ui_input_activity(); /* the screen is on, Kuboli sleeps */
    run_for(1000);
    EXPECT(sim_display_on() && !ui_debug_root_hidden(), "the screen is not on");
    trace_clear();
    ui_input_nightlight_key();
    run_for(1000);
    EXPECT(ui_nightlight_level() == 1 && sim_display_on() && sim_lvgl_paused() &&
               sim_brightness() == UI_NIGHTLIGHT_DIM,
           "from a lit screen: level %d, paused %d, brightness %u\n%s", ui_nightlight_level(),
           sim_lvgl_paused(), (unsigned)sim_brightness(), trace_text());
    shot("60g-nachtlicht-aus-hellem-bildschirm");
    for (int i = 0; i < 3; i++) {
        ui_input_nightlight_key();
    }
    run_for(1000);
    EXPECT(ui_nightlight_level() == 0 && !sim_display_on(), "not off again");
    ui_input_activity();
    run_for(500);
    hold_bar(); /* the parents' menu */
    run_for(500);
    ui_input_nightlight_key();
    run_for(500);
    EXPECT(ui_nightlight_level() == 0, "the night light over the parents' menu");
}

/* the sky is black: nothing of the main screen lies over or under it (user, 2026-10-24: after a
 * button the night light was grey all over); checked away from the moon's way and the stars */
static void expect_black_sky(const char *what)
{
    sim_refr_now();
    lv_point_t st[64];
    const int ns = ui_nightlight_debug_stars(st, 64);
    const lv_point_t sh = ui_nightlight_debug_offset();
    int grey = 0, seen = 0;
    for (int32_t y = 8; y < 472; y += 16) {
        for (int32_t x = 8; x < 472; x += 16) {
            bool near = false;
            for (int i = 0; i < ns && !near; i++) {
                near = LV_ABS(st[i].x + sh.x - x) < 10 && LV_ABS(st[i].y + sh.y - y) < 10;
            }
            const lv_point_t m = ui_nightlight_debug_moon_at();
            near |= LV_ABS(m.x + sh.x - x) < UI_NIGHTLIGHT_MOON_R + 4 &&
                    LV_ABS(m.y + sh.y - y) < UI_NIGHTLIGHT_MOON_R + 4;
            if (near) {
                continue;
            }
            const lv_color_t p = sim_pixel(x, y);
            seen++;
            grey += p.red || p.green || p.blue;
        }
    }
    EXPECT(seen > 500 && grey == 0, "%s: %d of %d sky points are not black", what, grey, seen);
}

/* a button at night, then quickly the key: the reaction must not show through the sky */
SIM_TEST(nightlight_after_a_button)
{
    static const int k_btn[4] = {0, 1, 2, 3}; /* apple, ball, soap, moon */
    for (int b = 0; b < 4; b++) {
        asleep_at_night();
        ui_input_activity();
        run_for(800);
        tap(240 + (2 * k_btn[b] - 3) * 102 / 2, 480 - 26 - 44);
        run_for(300);
        ui_input_nightlight_key();
        run_for(500);
        char what[32];
        snprintf(what, sizeof(what), "button %d", b);
        EXPECT(ui_nightlight_level() == 1, "%s: no night light", what);
        for (int t = 0; t < 12; t++) { /* delayed reactions and bubbles of the button too */
            snprintf(what, sizeof(what), "button %d, %d ms", b, 500 + t * 500);
            expect_black_sky(what);
            run_for(500);
        }
        if (b == 0) {
            shot("60h-nachtlicht-nach-apfel");
        }
        ui_input_nightlight_key();
        ui_input_nightlight_key();
        ui_input_nightlight_key();
        run_for(3000);
    }
}

/* stepping through off keeps the moon's state that night (user, 2026-11-01: "it was a full moon
 * again"): switched on again it goes on where it was, waned and wandered; once its 30 min ran
 * out it starts afresh, else it would fade out at once */
SIM_TEST(nightlight_keeps_the_moon)
{
    asleep_at_night();
    ui_input_nightlight_key();
    run_for(1000);
    run_for(11 * 60 * 1000); /* 5 steps: waned and wandered */
    const int moon = ui_nightlight_debug_moon();
    const lv_point_t where = ui_nightlight_debug_moon_at();
    EXPECT(moon < 1000, "the moon did not wane (%d)", moon);
    for (int i = 0; i < 3; i++) { /* dim -> medium -> bright -> off */
        ui_input_nightlight_key();
        run_for(500);
    }
    EXPECT(ui_nightlight_level() == 0, "not off after stepping through");
    run_for(20 * 1000);
    ui_input_nightlight_key(); /* on again, the same night */
    run_for(1000);
    EXPECT(ui_nightlight_level() == 1, "not on again");
    EXPECT(ui_nightlight_debug_moon() == moon, "the moon is %d again, was %d",
           ui_nightlight_debug_moon(), moon);
    const lv_point_t again = ui_nightlight_debug_moon_at();
    EXPECT(again.x == where.x && again.y == where.y, "the moon jumped from %d,%d to %d,%d",
           (int)where.x, (int)where.y, (int)again.x, (int)again.y);
    shot("60k-nachtlicht-wieder-an");

    /* it runs on from there and ends at its time */
    run_for((UI_NIGHTLIGHT_MIN - 11) * 60 * 1000 + 5000);
    EXPECT(ui_nightlight_level() == 0, "it did not end at its time");

    /* after it ran out: a full moon again */
    ui_input_nightlight_key();
    run_for(1000);
    EXPECT(ui_nightlight_debug_moon() == 1000, "not a full moon after it ran out (%d)",
           ui_nightlight_debug_moon());
}
