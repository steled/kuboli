/* The ESP32's real deep sleep in the night rest (ADR 0025, user 2026-11-13): when the UI allows
 * it, how long the night rest still lasts (the wake timer), and the starts after it: quietly at
 * the end of the night, by a key in the night. The board adds the cable-independent conditions
 * (the app confirmed) and the wake sources; those are tested on the board. */
#include <string.h>

#include "sim.h"

#define HOUR 3600LL
#define NIGHT_2230 (SCENE_T0 + 14 * HOUR + 30 * 60) /* SCENE_T0 is 08:00, offset 0 */

static void battery(bool usb, uint8_t pct)
{
    const ui_battery_t b = {.pct = pct, .usb = usb};
    ui_set_battery(&b);
}

/* asleep at 22:30 on battery, the screen dark: everything allows the deep sleep */
static void dark_night(void)
{
    at(NIGHT_2230);
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    set_pet(&s);
    battery(false, 80);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    EXPECT(!sim_display_on(), "the screen is still on");
}

SIM_TEST(deep_allowed_in_the_dark_night)
{
    dark_night();
    EXPECT(ui_night_deep_sleep_ok(), "not allowed in the dark night on battery");
}

SIM_TEST(deep_not_by_day)
{
    dark_night();
    at(SCENE_T0 + 4 * HOUR); /* 12:00 */
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    EXPECT(!ui_night_deep_sleep_ok(), "allowed by day");
}

SIM_TEST(deep_not_with_the_screen_on)
{
    dark_night();
    ui_input_activity();
    run_for(500);
    EXPECT(sim_display_on() && !ui_night_deep_sleep_ok(), "allowed with the screen on");
    ui_input_nightlight_key(); /* the night light is a lit screen too */
    run_for(1000);
    EXPECT(ui_nightlight_level() > 0 && !ui_night_deep_sleep_ok(), "allowed with the night light");
}

/* a menu darkened by the board (the PWR key) is not a reason to sleep while it is open */
SIM_TEST(deep_not_with_a_menu_open)
{
    dark_night();
    ui_input_activity();
    hold_bar(); /* the parents' menu */
    run_for(500);
    ui_set_screen_on(false);
    run_for(500);
    EXPECT(!ui_night_deep_sleep_ok(), "allowed with a menu open in the dark");
}

SIM_TEST(deep_not_on_the_cable)
{
    dark_night();
    battery(true, 80);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000); /* the "thanks" is over, dark again */
    EXPECT(!sim_display_on() && !ui_night_deep_sleep_ok(), "allowed on the cable");
    battery(false, 80);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000); /* "thanks"/"may come off" may have lit it */
    EXPECT(ui_night_deep_sleep_ok(), "not allowed again off the cable");
}

SIM_TEST(deep_not_without_a_battery_reading)
{
    at(NIGHT_2230);
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    set_pet(&s);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    EXPECT(!ui_night_deep_sleep_ok(), "allowed before the battery was known");
}

SIM_TEST(deep_not_with_a_timer)
{
    dark_night();
    ui_debug_start_timer(3600);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    EXPECT(ui_timer_active() && !ui_night_deep_sleep_ok(), "allowed with the parents' timer");
}

/* tonight's update goes first; it is installed in the dark night rest, then sleep is allowed */
SIM_TEST(deep_after_tonights_update)
{
    dark_night();
    sim_update_keep("v0.11.0");
    EXPECT(!ui_night_deep_sleep_ok(), "allowed with an update waiting for tonight");
    run_for(60 * 1000);
    EXPECT(sim_update_switched(), "the update was not installed");
}

/* an update that cannot be installed tonight (half a battery, no cable) does not keep it awake */
SIM_TEST(deep_update_on_a_low_battery)
{
    dark_night();
    battery(false, 40);
    sim_update_keep("v0.11.0");
    run_for(60 * 1000);
    EXPECT(!sim_update_switched(), "installed on a low battery");
    EXPECT(ui_night_deep_sleep_ok(), "kept awake by an update that cannot come tonight");
}

/* the wake timer: the rest of the night rest in local time */
SIM_TEST(deep_night_left)
{
    dark_night();
    const int64_t passed = sim_now() - NIGHT_2230; /* the screen timeout */
    EXPECT(ui_night_left_s() == 8 * HOUR + 30 * 60 - passed, "22:30 + %lld s: %lld s left",
           (long long)passed, (long long)ui_night_left_s());
    at(SCENE_T0 + 4 * HOUR);
    run_for(100);
    EXPECT(ui_night_left_s() == 0, "by day: %lld s", (long long)ui_night_left_s());
}

/* summer time ends in the night (2026-10-25, 03:00 CEST -> 02:00 CET): 07:00 is CET */
SIM_TEST_BOOT(deep_night_left_autumn)
{
    at(1792873800LL); /* 2026-10-24 20:30 UTC = 22:30 CEST */
    const ui_settings_t st = {
        .auto_dst = true, .night_start_min = 19 * 60 + 30, .night_end_min = 7 * 60, .volume = 60};
    sim_boot(&st, NULL);
    run_for(500);
    EXPECT(ui_night_left_s() == 9 * HOUR + 30 * 60, "autumn: %lld s, want 9.5 h",
           (long long)ui_night_left_s());
}

/* summer time begins in the night (2027-03-28, 02:00 CET -> 03:00 CEST): 07:00 is CEST */
SIM_TEST_BOOT(deep_night_left_spring)
{
    at(1806183000LL); /* 2027-03-27 21:30 UTC = 22:30 CET */
    const ui_settings_t st = {
        .auto_dst = true, .night_start_min = 19 * 60 + 30, .night_end_min = 7 * 60, .volume = 60};
    sim_boot(&st, NULL);
    run_for(500);
    EXPECT(ui_night_left_s() == 7 * HOUR + 30 * 60, "spring: %lld s, want 7.5 h",
           (long long)ui_night_left_s());
}

/* the timer woke the board after the end of the night (a minute later: the game core counts whole
 * minutes, the 07:00 minute must be over): it starts quietly (the board darkens the screen at
 * once, as after an update), Kuboli has woken up and wants his teeth brushed */
SIM_TEST_BOOT(deep_morning_start)
{
    at(SCENE_T0 - HOUR + 90); /* 07:01:30 */
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    s.last_utc = SCENE_T0 - 9 * HOUR - 30 * 60; /* saved at 22:30, before the deep sleep */
    s.teeth_due = 0;
    sim_boot(NULL, &s);
    ui_set_screen_on(false);
    run_for(3000);
    EXPECT(!sim_display_on(), "the screen came on");
    EXPECT(!traced("sound"), "a sound at the quiet start:\n%s", trace_text());
    EXPECT(!ui_pet_state()->asleep, "Kuboli still sleeps after the night rest");
    EXPECT(ui_pet_state()->teeth_due, "no teeth to brush in the morning");
    EXPECT(ui_pet_state()->need[PET_NEED_SATIETY] < 80 * 1000, "the night did not count");
}

/* a key woke it in the night: KEY3 shows the night light, Kuboli sleeps on */
SIM_TEST_BOOT(deep_key3_wakes_to_the_night_light)
{
    at(NIGHT_2230 + 30 * 60);
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    s.last_utc = NIGHT_2230;
    sim_boot(NULL, &s);
    ui_input_nightlight_key(); /* the board hands on the key that woke it */
    run_for(1000);
    EXPECT(ui_nightlight_level() == 1 && sim_display_on(), "no night light after the wake");
    EXPECT(ui_pet_state()->asleep, "Kuboli woke up");
}

/* Put to bed before the night rest (nursery, school): the evening is judged at 19:30 and that is
 * saved, so the restart after the night's deep sleep still has the star (device 1, 16-20 Nov:
 * no diary entry and no star, the morning loaded the save from before 19:30) */
SIM_TEST_BOOT(deep_star_after_an_early_bedtime)
{
    at(SCENE_T0 + 11 * HOUR); /* 19:00 */
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    s.put_to_bed = 1;
    s.day_cared = 1;
    s.last_utc = SCENE_T0 + 11 * HOUR;
    sim_boot(NULL, &s);
    ui_set_screen_on(false);
    for (int m = 1; m <= 40; m++) { /* to 19:40, ticked in the background as on the board */
        at(SCENE_T0 + 11 * HOUR + m * 60);
        ui_background_tick();
        run_for(200);
    }
    const pet_state_t *saved = sim_stored_state(NULL);
    EXPECT(saved && saved->diary[0].flags == PET_DIARY_STAR && saved->star_pending == 1,
           "the evening was not saved (diary 0x%x, pending %u)", saved ? saved->diary[0].flags : 0,
           saved ? (unsigned)saved->star_pending : 0u);
    /* the deep sleep: a restart from that save at 06:31 the next morning (night rest to 06:30) */
    pet_state_t morning = *saved;
    const ui_settings_t st = {.auto_dst = false,
                              .night_start_min = 19 * 60 + 30,
                              .night_end_min = 6 * 60 + 30,
                              .volume = 60};
    at(SCENE_T0 + 22 * HOUR + 31 * 60 + 30);
    sim_boot(&st, &morning);
    ui_set_screen_on(false);
    run_for(2000);
    EXPECT(ui_pet_state()->star_pending == 1, "no star waiting in the morning");
    EXPECT(!ui_pet_state()->asleep, "still asleep after the night rest");
}

/* a save from the bug: yesterday's evening missing, the day's fields from an older day (device 1:
 * "sad from 12:08" of 20 Nov on 21 Nov); loaded in the morning they are reset and saved */
SIM_TEST_BOOT(deep_stale_day_repaired)
{
    at(SCENE_T0 + 30 * 60); /* 08:30 */
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    s.diary[0].day = (int32_t)(SCENE_T0 / DAY) - 3;
    s.diary[0].flags = PET_DIARY_STAR;
    s.day_sad = s.day_sad_long = 1;
    s.day_sad_min = 12 * 60 + 8;
    s.day_cared = 1;
    s.last_utc = SCENE_T0 + 20 * 60;
    sim_boot(NULL, &s);
    run_for(500);
    EXPECT(traced("stale day repaired"), "not repaired:\n%s", trace_text());
    EXPECT(!ui_pet_state()->day_sad_long && ui_pet_state()->day_cared, "the fields are not right");
    const pet_state_t *saved = sim_stored_state(NULL);
    EXPECT(saved && !saved->day_sad_long, "the repair was not saved");
}
