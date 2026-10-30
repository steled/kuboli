/* Starting with a saved game, handing the game to the persistence, and less common inputs
 * (ADR 0019, step 11: these paths had no test). */
#include <stdlib.h>
#include <string.h>

#include "sim.h"
#include "ui_kuboli.h"

/* A restart (power off, update, watchdog): the board loads settings and game from the save
 * partition and starts the UI with them; no gift box, the same look, the PIN still on. */
SIM_TEST_BOOT(boot_saved_game)
{
    /* inputs before the UI is up must be harmless (the input task starts early) */
    EXPECT(ui_input_pickup() == UI_PICKUP_NOT_READY, "pickup before the UI was not ignored");
    ui_input_activity();
    ui_input_shake(true);
    ui_input_tilt(0, 1000, 0);
    ui_set_screen_on(true);
    const ui_settings_t st = {.auto_dst = false,
                              .fixed_offset_min = 0,
                              .night_start_min = 20 * 60,
                              .night_end_min = 6 * 60 + 30,
                              .volume = 40,
                              .pin_on = true,
                              .pin = 2468};
    pet_state_t s;
    pet_init(&s, &(pet_config_t){0}, SCENE_T0); /* replaced below, only for the zeroed fields */
    memset(&s, 0, sizeof(s));
    s.need[PET_NEED_SATIETY] = 70 * 1000;
    s.need[PET_NEED_ENERGY] = 80 * 1000;
    s.need[PET_NEED_FUN] = 60 * 1000;
    s.need[PET_NEED_HYGIENE] = 90 * 1000;
    s.age_s = 20 * DAY;
    s.hatch_utc = SCENE_T0 - 20 * DAY - 3600;
    s.grown = PET_STAGE_ADULT + 1;
    s.stars = 3;
    s.themes = 1u << PET_THEME_BLUE;
    s.theme = PET_THEME_BLUE;
    s.last_utc = SCENE_T0 - 3600; /* switched off an hour ago */
    sim_boot(&st, &s);
    run_for(1500);
    shot("15a-start-gespeichert");
    EXPECT(!ui_pet_state()->unhatched, "a saved Kuboli started in the gift box");
    EXPECT(ui_pet_state()->theme == PET_THEME_BLUE && ui_pet_state()->stars == 3,
           "the saved look or stars are gone");
    EXPECT(pet_stage(ui_pet_state()) == PET_STAGE_ADULT, "the saved stage is gone");
    check_kuboli("after the start", 0);
    ui_input_activity();
    hold_bar();
    EXPECT(find_text("Bitte die PIN fürs Eltern-Menü eingeben.") != NULL,
           "the saved PIN does not ask");
}

/* switched off for three days: the time passed is capped, the values stay sane */
SIM_TEST_BOOT(boot_after_days_off)
{
    pet_state_t s;
    memset(&s, 0, sizeof(s));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        s.need[n] = 80 * 1000;
    }
    s.age_s = 10 * DAY;
    s.hatch_utc = SCENE_T0 - 13 * DAY;
    s.grown = PET_STAGE_CHILD + 1;
    s.last_utc = SCENE_T0 - 3 * DAY;
    sim_boot(NULL, &s);
    run_for(2000);
    const pet_state_t *p = ui_pet_state();
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        EXPECT(p->need[n] >= 0 && p->need[n] <= PET_NEED_MAX, "need %d out of range", n);
    }
    EXPECT(!p->unhatched && pet_stage(p) == PET_STAGE_CHILD, "the Kuboli changed by the restart");
    shot("15b-start-nach-tagen");
    check_kuboli("after three days off", -1);
}

/* every care is handed to the persistence at once, with the new values */
SIM_TEST(state_handed_to_persistence)
{
    pet_state_t s = pet_with(15, 40, 80, 80, 80, false);
    set_pet(&s);
    int before = 0;
    sim_stored_state(&before);
    ui_input_activity();
    run_for(500);
    tap(240 + (0 * 2 - 3) * 102 / 2, 480 - 26 - 44); /* the apple button */
    run_for(500);
    int after = 0;
    const pet_state_t *stored = sim_stored_state(&after);
    EXPECT(after > before && stored, "feeding was not handed to the persistence");
    EXPECT(stored && stored->need[PET_NEED_SATIETY] == ui_pet_state()->need[PET_NEED_SATIETY],
           "the stored satiety is not the shown one");
}

/* three quick taps on Kuboli tickle it: it giggles */
SIM_TEST(tickle)
{
    pet_state_t s = pet_with(15, 80, 80, 60, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(500);
    trace_clear();
    for (int i = 0; i < 3; i++) {
        tap(240, 250);
        run_for(150);
    }
    run_for(300);
    EXPECT(traced("sound giggle"), "three quick taps did not tickle:\n%s", trace_text());
    shot("04q-gekitzelt");
}

/* rubbing a little with the soap while Kuboli naps: "Pssst", nothing washed */
SIM_TEST(rub_while_napping)
{
    at(SCENE_T0 + 3600);
    pet_state_t s = pet_with(15, 80, 30, 80, 20, true);
    set_pet(&s);
    ui_input_activity();
    run_for(800);
    trace_clear();
    drag((lv_point_t){291, 410}, (lv_point_t){200, 300}, 500, false);
    move_to((lv_point_t){290, 290}, 200);
    release();
    run_for(500);
    EXPECT(traced("action rub napping") || traced("action wash napping"),
           "rubbing a napping Kuboli:\n%s", trace_text());
    EXPECT(ui_pet_state()->need[PET_NEED_HYGIENE] == 20 * 1000 && ui_pet_state()->asleep,
           "a napping Kuboli was washed or woken");
}

/* the screen is dark, the child turns it upside down and picks it up: Kuboli greets (the tilt
 * only counts while the screen is on), then, held on its head, it looks surprised after half a
 * second and falls onto its head after 1.5 s (user, 2026-10-30); with the screen on a pickup is
 * no greeting (it is in use) */
SIM_TEST(pickup_upside_down)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    EXPECT(ui_input_pickup() == UI_PICKUP_SCREEN_ON, "a pickup with the screen on greeted");
    run_for(UI_SCREEN_TIMEOUT_MS + 1000);
    tilt_for(0, -1000, 0, 1000);
    EXPECT(ui_input_pickup() == UI_PICKUP_GREETED, "no greeting when picked up upside down");
    tilt_for(0, -1000, 0, 800);
    EXPECT(ui_kuboli_upside(), "held on its head, Kuboli is not surprised");
    tilt_for(0, -1000, 0, 1600); /* falls at 1.5 s, lands 0.52 s later */
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.orient == 2 && !ui_kuboli_upside(),
           "after 2.4 s on its head it has not fallen onto it");
}

/* without power saving LVGL runs on in the dark, and a touch wakes the screen while Kuboli is
 * awake (with power saving, the board's default, only a key or a pickup does) */
SIM_TEST(touch_wakes_without_power_saving)
{
    sim_no_pause();
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(UI_SCREEN_TIMEOUT_MS + 1000);
    EXPECT(!sim_display_on(), "the screen did not go off");
    tap(240, 240);
    run_for(300);
    EXPECT(sim_display_on(), "a touch did not wake the screen");
    s = pet_with(15, 80, 30, 80, 80, true); /* asleep: a touch does not wake it */
    set_pet(&s);
    run_for(UI_SCREEN_TIMEOUT_MS + 1000);
    tap(240, 240);
    run_for(300);
    EXPECT(!sim_display_on(), "a touch woke a sleeping Kuboli's screen");
}

/* plugged in when already full: thanks first, "full" at the next screen-on */
SIM_TEST(battery_full_when_plugged)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    const ui_battery_t on_battery = {.pct = 90, .usb = false, .full = false};
    ui_set_battery(&on_battery);
    run_for(500);
    trace_clear();
    const ui_battery_t full = {.pct = 100, .usb = true, .full = true};
    ui_set_battery(&full);
    run_for(800);
    EXPECT(find_text("Danke, ich lade!") != NULL, "no thanks when plugged in");
    run_for(UI_SCREEN_TIMEOUT_MS + 6000);
    ui_input_activity();
    run_for(800);
    EXPECT(find_text("Ich bin voll!\nDas Kabel darf ab.") != NULL,
           "no \"full\" at the next screen-on");
}

/* the gift box has no children's menu yet; a second tap on the flying star counts nothing */
SIM_TEST(star_counter_and_double_tap)
{
    tap(240, 17);
    run_for(400);
    EXPECT(!ui_debug_kids_is_open(), "the children's menu opened before hatching");
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    s.stars = 3;
    s.star_pending = 1;
    set_pet(&s);
    ui_input_activity();
    run_for(1500);
    tap(240, 92 + 56);
    tap(240, 92 + 56);
    run_for(1500);
    EXPECT(ui_pet_state()->stars == 4, "a double tap counted the star twice (%d)",
           ui_pet_state()->stars);
}

/* rubbing a clean Kuboli a little: it shakes "no", nothing changes */
SIM_TEST(rub_when_clean)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 96, false);
    set_pet(&s);
    ui_input_activity();
    run_for(800);
    trace_clear();
    drag((lv_point_t){291, 410}, (lv_point_t){200, 300}, 500, false);
    move_to((lv_point_t){290, 290}, 200);
    move_to((lv_point_t){200, 300}, 200);
    release();
    run_for(500);
    EXPECT(traced("action rub full") || traced("action wash full"), "rubbing a clean Kuboli:\n%s",
           trace_text());
    EXPECT(ui_pet_state()->need[PET_NEED_HYGIENE] == 96 * 1000, "a clean Kuboli was washed");
}

/* The parents' menu left open (any page, also the admin page): after 2 min without a touch it
 * closes as with "Abbrechen", then the screen goes off. Otherwise a child picking Kuboli up
 * later finds the menu open, without the PIN (found 2026-10-22; user: close after 2 min). */
static void open_admin(void)
{
    for (int i = 0; i < 5; i++) {
        lv_obj_t *t = find_text("Eltern – Kuboli 15 Tage, groß");
        if (!t) {
            break;
        }
        lv_area_t a;
        lv_obj_get_coords(t, &a);
        tap((a.x1 + a.x2) / 2, a.y2 + 12);
        run_for(250);
    }
    EXPECT(find_text("+1 Stern") != NULL, "the admin page did not open");
}

SIM_TEST(parents_menu_closes_when_idle)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    for (int page = 0; page < 3; page++) {
        const int64_t before = sim_now();
        ui_input_activity();
        hold_bar();
        EXPECT(ui_debug_parents_is_open(), "page %d: the menu did not open", page);
        set_roller(nth_shown(&lv_roller_class, 3), 5); /* an unsaved change: the hour */
        if (page == 1) {
            tap_text("Weiter");
        } else if (page == 2) {
            open_admin();
        }
        run_for(100000); /* a touch now and then keeps it open */
        tap(240, 470);
        run_for(100000);
        EXPECT(ui_debug_parents_is_open() && sim_display_on(),
               "page %d: the menu closed although it was touched", page);
        trace_clear();
        run_for(30000);
        EXPECT(traced("parents closed (idle)"), "page %d: the menu did not close after 2 min",
               page);
        run_for(UI_SCREEN_TIMEOUT_MS + 2000);
        EXPECT(!sim_display_on(), "page %d: the screen stayed on", page);
        ui_input_pickup(); /* a child picks it up */
        run_for(2000);     /* the admin page's refresh timer must be gone with it */
        EXPECT(!ui_debug_parents_is_open() && !ui_debug_root_hidden(),
               "page %d: the parents' menu is still open after the dark", page);
        /* the hour was set to 05 in the menu (08:xx now): not saved */
        EXPECT(llabs(sim_now() - before) < 600, "page %d: the unsaved clock was set", page);
    }
}
