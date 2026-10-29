/* Night and naps, the screen, the battery, the parents' timer and picking Kuboli up. */
#include "sim.h"

#define APPLE_BUTTON_X (240 + (0 * 2 - 3) * 102 / 2)
#define BUTTON_Y (480 - 26 - 44)

SIM_TEST(night)
{
    at(SCENE_T0 + 14 * 3600); /* 22:00, night rest */
    pet_state_t s = pet_with(15, 70, 40, 60, 70, true);
    set_pet(&s);
    run_for(1500);
    shot("08-nacht-schlaeft");
}

/* a nap by day (user, 2026-10-21): feeding is declined, it sleeps on */
SIM_TEST(nap)
{
    at(SCENE_T0 + 3600);
    pet_state_t s = pet_with(15, 40, 30, 80, 80, true);
    set_pet(&s);
    ui_input_activity();
    run_for(800);
    tap(APPLE_BUTTON_X, BUTTON_Y);
    run_for(600);
    shot("08b-nickerchen-pssst");
    EXPECT(ui_pet_state()->asleep && ui_pet_state()->need[PET_NEED_SATIETY] <= 40 * 1000,
           "feeding a napping Kuboli: asleep %d, satiety %d", ui_pet_state()->asleep,
           (int)ui_pet_state()->need[PET_NEED_SATIETY]);
}

SIM_TEST(controls_fade)
{
    at(SCENE_T0 + 3600);
    pet_state_t s = pet_with(15, 22, 80, 80, 80, false); /* hungry: the apple stays visible */
    set_pet(&s);
    ui_input_activity();
    run_for(9500);
    shot("09-ruhe-ausgeblendet");
    /* the parents' menu: a 3 s press on a bar of the need bar, while the buttons are hidden
     * (the bars swallowed the press before, user 2026-10-19) */
    press(150, 90);
    run_for(3500);
    release();
    run_for(200);
    EXPECT(ui_debug_parents_is_open(), "holding the need bar did not open the parents' menu");
}

SIM_TEST(screen_off)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(UI_SCREEN_TIMEOUT_MS + 1500);
    shot("10-bildschirm-aus");
    EXPECT(!sim_display_on(), "the screen stayed on");
}

/* battery notes (phase 8): low, plugged in, full, critical */
SIM_TEST(battery)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(500);
    const ui_battery_t low = {.pct = 15, .usb = false, .full = false};
    ui_set_battery(&low);
    run_for(800);
    shot("10b-akku-leer");
    const ui_battery_t plugged = {.pct = 16, .usb = true, .full = false};
    ui_set_battery(&plugged);
    run_for(800);
    shot("10c-akku-laedt");
    const ui_battery_t full = {.pct = 100, .usb = true, .full = true};
    ui_set_battery(&full);
    run_for(800);
    shot("10d-akku-voll");
    /* critical battery (user, 2026-10-19): with the screen off, it comes on by itself, Kuboli
     * calls and asks for power; a small red battery stays at the top while low */
    ui_set_screen_on(false);
    run_for(500);
    const ui_battery_t critical = {.pct = 8, .usb = false, .full = false};
    ui_set_battery(&critical);
    /* the board pauses LVGL in the dark: the background tick notices it within 30 s */
    for (int i = 0; i < 320 && !ui_screen_is_on(); i++) {
        run_for(100);
    }
    run_for(1500);
    shot("10e-akku-kritisch");
    EXPECT(ui_screen_is_on(), "a critical battery did not switch the screen on");
    run_for(4000);
    shot("10f-akku-symbol");
}

/* the parents' timer (user, 2026-10-19): hourglass with the minutes left at the top; when it runs
 * out Kuboli holds up an alarm clock and calls until it is tapped */
SIM_TEST(timer)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ui_input_activity();
    ui_debug_start_timer(14 * 60 + 20);
    run_for(1500);
    shot("10g-timer-laeuft");
    /* a bubble while the timer runs: the minutes peeked over it (random test, 2026-10-22) */
    const ui_battery_t low = {.pct = 15, .usb = false, .full = false};
    ui_set_battery(&low);
    run_for(800);
    shot("10g2-timer-und-blase");
    const ui_battery_t ok = {.pct = 80, .usb = false, .full = false};
    ui_set_battery(&ok);
    run_for(6000);
    ui_debug_start_timer(2);
    run_for(8000); /* the note stays until the alarm is switched off (user) */
    shot("10h-timer-abgelaufen");
    tap(240, 240); /* a tap on Kuboli switches it off */
    run_for(460);
    shot("10i-timer-aus");
    EXPECT(!ui_debug_timer_ringing(), "tapping Kuboli did not switch the timer alarm off");
}

/* picked up after the screen went dark: Kuboli greets every time (user, 2026-10-20: the greeting
 * went missing after a few pickups, "busy") */
SIM_TEST(pickup)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    for (int i = 0; i < 4; i++) {
        ui_input_activity();
        run_for(UI_SCREEN_TIMEOUT_MS + 2000);
        run_for(5000);
        const ui_pickup_t r = ui_input_pickup();
        EXPECT(r == UI_PICKUP_GREETED, "pickup %d after the screen went dark: result %d", i, r);
        run_for(3000);
    }
    /* on the board LVGL is paused while dark: a reaction running when the screen went off would
     * stay "running"; the screen now waits for the end of a reaction, and a pickup greets */
    ui_input_activity();
    run_for(UI_SCREEN_TIMEOUT_MS - 300);
    ui_debug_react(UI_DEBUG_REACT_YAWN); /* a yawn starts just before the screen timeout: */
    for (int i = 0; i < 50 && ui_screen_is_on(); i++) { /* the screen waits for its end */
        run_for(100);
    }
    run_for(20); /* a pickup comes a moment after the screen went dark, never in the same instant */
    const ui_pickup_t r = ui_screen_is_on() ? UI_PICKUP_SCREEN_ON : ui_input_pickup();
    EXPECT(r == UI_PICKUP_GREETED, "pickup during a frozen reaction: result %d", r);
}

/* Panel and touch go to deep sleep after a long darkness; in the night rest after 2 min already
 * (user, 2026-10-29: by day the 1.4 s it then takes to wake would be too long; it saves about
 * 6 mA, docs/power.md) */
SIM_TEST(deep_sleep_delay)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    run_for(1000);
    EXPECT(ui_deep_sleep_after_ms() == 30u * 60 * 1000, "by day: %u ms",
           (unsigned)ui_deep_sleep_after_ms());
    at(SCENE_T0 + 14 * 3600); /* 22:00 */
    pet_state_t n = pet_with(15, 80, 80, 80, 80, true);
    set_pet(&n);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    EXPECT(ui_deep_sleep_after_ms() == 2u * 60 * 1000, "in the night rest: %u ms",
           (unsigned)ui_deep_sleep_after_ms());
}
