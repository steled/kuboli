/* The charging indicator (user, 2026-11-03, mockup B2): while the cable is in, a battery at the
 * left edge fills up, the percent in white inside it, a bolt beside it; at the charge
 * limit it says 100 % and the bolt goes. In the night rest only while the screen is on anyway
 * (user, 2026-11-07), never with the night light. The
 * "I need power" bubbles say how much is left. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sim.h"

#define NIGHT_22 (SCENE_T0 + 14 * 3600) /* 22:00, night rest */

static void plug(uint8_t pct, bool usb, bool full)
{
    const ui_battery_t b = {.pct = pct, .usb = usb, .full = full};
    ui_set_battery(&b);
}

static bool shown(lv_obj_t *o)
{
    for (lv_obj_t *p = o; p; p = lv_obj_get_parent(p)) {
        if (lv_obj_is_hidden(p)) {
            return false;
        }
    }
    return true;
}

/* the indicator as the child sees it: shown, the percent, the fill (percent of the inside),
 * the bolt */
static void expect_charge(const char *ctx, int pct, bool bolt)
{
    lv_obj_t *hud, *fill, *label, *bolt_obj;
    ui_debug_charge(&hud, &fill, &label, &bolt_obj);
    EXPECT(shown(hud), "%s: no charging indicator", ctx);
    char want[8];
    snprintf(want, sizeof want, "%d %%", pct);
    EXPECT(strcmp(lv_label_get_text(label), want) == 0, "%s: says \"%s\", not \"%s\"", ctx,
           lv_label_get_text(label), want);
    lv_obj_update_layout(fill);
    const int32_t inside = lv_obj_get_content_width(lv_obj_get_parent(fill));
    const int32_t w = lv_obj_get_width(fill);
    EXPECT(abs((int)(w - inside * pct / 100)) <= 1, "%s: filled %d of %d px for %d %%", ctx, (int)w,
           (int)inside, pct);
    EXPECT(shown(bolt_obj) == bolt, "%s: bolt %s", ctx, bolt ? "missing" : "shown");
    lv_area_t a, star;
    lv_obj_get_coords(hud, &a);
    lv_obj_get_coords(ui_debug_star_button(), &star);
    EXPECT(a.x2 < star.x1 && a.y2 < 40, "%s: not left of the star counter at the top", ctx);
    /* at the left edge (user, 2026-11-03); clear of the round corner: sim_check.c */
    EXPECT(a.x1 <= 56, "%s: not at the left edge (x %d)", ctx, (int)a.x1);
}

static void expect_no_charge(const char *ctx)
{
    lv_obj_t *hud, *fill, *label, *bolt;
    ui_debug_charge(&hud, &fill, &label, &bolt);
    EXPECT(!shown(hud), "%s: charging indicator shown", ctx);
}

SIM_TEST(charging_indicator)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ui_input_activity();
    plug(60, false, false);
    run_for(500);
    expect_no_charge("on the battery");
    plug(35, true, false);
    run_for(800);
    expect_no_charge("under the \"thank you\" bubble");
    run_for(5000); /* the bubble is gone */
    expect_charge("35 %", 35, true);
    shot("10j-akku-laedt-anzeige");
    plug(73, true, false);
    run_for(300);
    expect_charge("73 %", 73, true);
    plug(97, true, true); /* the charge limit counts as full (user) */
    run_for(6000);        /* past the "full" bubble */
    expect_charge("full", 100, false);
    shot("10k-akku-voll-anzeige");
    plug(97, false, false);
    run_for(300);
    expect_no_charge("unplugged");
}

/* in the night rest like every other symbol: shown while the screen is on, but it never switches
 * the screen on itself (user, 2026-11-07; hidden in the night rest before); never with the night
 * light (user, 2026-11-03) */
SIM_TEST(charging_indicator_night)
{
    at(NIGHT_22);
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    set_pet(&s);
    ui_set_screen_on(true);
    plug(50, true, false);
    run_for(6000);
    EXPECT(ui_screen_is_on(), "the screen went off too early");
    expect_charge("night rest, screen on", 50, true);
    run_for(UI_SCREEN_TIMEOUT_MS);
    EXPECT(!ui_screen_is_on(), "the screen stayed on in the night rest");
    plug(60, true, false); /* charging on: nothing wakes the screen at night */
    run_for(5000);
    plug(80, true, true);
    run_for(5000);
    EXPECT(!ui_screen_is_on(), "charging switched the screen on in the night rest");
    ui_input_nightlight_key(); /* the night light from the dark: it alone is shown */
    run_for(1000);
    EXPECT(ui_nightlight_level() == 1, "no night light");
    expect_no_charge("night light at night");
    for (int i = 0; i < 4 && ui_nightlight_level(); i++) {
        ui_input_nightlight_key();
        run_for(500);
    }
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    plug(50, false, false);
    run_for(2000);
    plug(50, true, false);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    ui_input_nightlight_key();
    run_for(1000);
    EXPECT(ui_nightlight_level() == 1, "no night light");
    expect_no_charge("night light");
    at(SCENE_T0); /* the night light by day (as for the power measurement) */
    s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(6000);
    expect_charge("by day", 50, true);
    ui_debug_nightlight(1);
    run_for(1500);
    expect_no_charge("night light by day");
}

/* "I need power" says how much is left (user, 2026-11-03, mockup C1) */
SIM_TEST(battery_percent_left)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(500);
    plug(15, false, false);
    run_for(800);
    EXPECT(find_text("Ich brauche Strom!\nNoch 15 %"), "the low bubble does not say 15 %%");
    ui_set_screen_on(false);
    run_for(500);
    plug(8, false, false);
    for (int i = 0; i < 320 && !ui_screen_is_on(); i++) {
        run_for(100);
    }
    run_for(1500);
    EXPECT(find_text("Ich brauche ganz\ndringend Strom!\nNoch 8 %"),
           "the critical bubble does not say 8 %%");
}
