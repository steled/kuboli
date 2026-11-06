/* The parents' menu: opening it by holding the need bar, its pages and the admin page. */
#include <stdlib.h>
#include <string.h>

#include "sim.h"
#include "ui_theme.h"

/* the parents' menu opens after holding the need bar for 3 s, wherever on the bar, also while
 * the controls are hidden (user, 2026-10-21: "harder to open again") */
SIM_TEST(parents_hold)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    static const lv_point_t k_hold[] = {{240, 40}, {240, 64}, {240, 92}, {140, 60},
                                        {340, 60}, {200, 30}, {280, 30}};
    for (size_t i = 0; i < sizeof(k_hold) / sizeof(k_hold[0]); i++) {
        for (int hidden = 0; hidden < 2; hidden++) {
            ui_input_activity();
            run_for(hidden ? 9000 : 300); /* the controls fade out after 8 s */
            press(k_hold[i].x, k_hold[i].y);
            run_for(3300);
            release();
            run_for(300);
            EXPECT(ui_debug_parents_is_open(), "holding the need bar at %d,%d (%s) did not open it",
                   (int)k_hold[i].x, (int)k_hold[i].y, hidden ? "controls hidden" : "shown");
            ui_debug_close_parents();
            run_for(300);
        }
    }
}

SIM_TEST(parents_pages)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    ui_input_activity();
    ui_debug_open_parents();
    run_for(500);
    shot("11-eltern-uhr");
    lv_obj_t *panel = lv_obj_get_child(lv_layer_top(), -1);
    lv_obj_t *page1 = lv_obj_get_child(panel, 0);
    lv_obj_t *next = lv_obj_get_child(lv_obj_get_child(page1, -1), -1);
    lv_obj_send_event(next, LV_EVENT_CLICKED, NULL);
    run_for(300);
    shot("12-eltern-nachtruhe");
    lv_obj_t *page2 = lv_obj_get_child(panel, 1);
    lv_obj_t *page2_row = lv_obj_get_child(page2, -1); /* [Timer] [New Kuboli] */
    lv_obj_send_event(lv_obj_get_child(page2_row, 1), LV_EVENT_CLICKED, NULL);
    run_for(300);
    shot("12b-eltern-neues-kuboli");
    lv_obj_t *page4 = lv_obj_get_child(panel, -1);
    lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(page4, -1), 0), LV_EVENT_CLICKED, NULL);
    run_for(300);
    lv_obj_send_event(lv_obj_get_child(page2_row, 0), LV_EVENT_CLICKED, NULL); /* timer page */
    run_for(300);
    shot("12c-eltern-timer");
    lv_obj_t *page5 = lv_obj_get_child(panel, -1);
    lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(page5, -1), 0), LV_EVENT_CLICKED, NULL);
    run_for(300); /* back to page 2 */
    lv_obj_t *title = lv_obj_get_child(page1, 0);
    press(120, 345); /* "< Uhr": back to page 1 with the title */
    run_for(60);
    release();
    run_for(300);
    for (int i = 0; i < 5; i++) { /* real taps just below the text (margin) */
        lv_area_t ta;
        lv_obj_get_coords(title, &ta);
        press((ta.x1 + ta.x2) / 2, ta.y2 + 12);
        run_for(60);
        release();
        run_for(250);
    }
    run_for(300);
    shot("13-admin");
}

/* ---- star diary page (user, 2026-10-29, after the mockup) ---------------------------------- */

LV_IMAGE_DECLARE(icon_apple_24);
LV_IMAGE_DECLARE(icon_ball_24);
LV_IMAGE_DECLARE(icon_bolt_24);
LV_IMAGE_DECLARE(icon_drop_24);
LV_IMAGE_DECLARE(icon_star_24);

/* The need symbols in the row of the label with this text, in order. */
static int row_needs(const char *text, const void **src, int max)
{
    lv_obj_t *l = find_text(text);
    EXPECT(l != NULL, "no diary row '%s'", text);
    if (!l) {
        return 0;
    }
    lv_obj_t *r = lv_obj_get_parent(l);
    int n = 0;
    for (uint32_t i = lv_obj_get_index(l) + 1; i < lv_obj_get_child_count(r) && n < max; i++) {
        lv_obj_t *c = lv_obj_get_child(r, (int32_t)i);
        if (lv_obj_check_type(c, &lv_image_class)) {
            src[n++] = lv_image_get_src(c);
        }
    }
    return n;
}

/* The star at the start of the row of the label with this text: earned or not. */
static bool row_star(const char *text)
{
    lv_obj_t *l = find_text(text);
    lv_obj_t *star = l ? lv_obj_get_child(lv_obj_get_parent(l), 1) : NULL;
    EXPECT(star && lv_image_get_src(star) == &icon_star_24, "row '%s' has no star", text);
    return star && lv_color_to_u32(lv_obj_get_style_image_recolor(star, 0)) ==
                       lv_color_to_u32(lv_color_hex(UI_COLOR_BODY_TOP));
}

static void open_diary(void)
{
    ui_input_activity();
    hold_bar();
    tap_text("Weiter");
    lv_obj_t *save = find_text("Speichern");
    EXPECT(save != NULL, "page 2 is not shown");
    if (!save) {
        return;
    }
    lv_obj_t *b = lv_obj_get_parent(save); /* the star button sits right of "Speichern" */
    lv_obj_t *star = lv_obj_get_child(lv_obj_get_parent(b), (int32_t)lv_obj_get_index(b) + 1);
    EXPECT(star && lv_obj_check_type(star, &lv_button_class), "no star button beside 'Speichern'");
    if (!star) {
        return;
    }
    lv_area_t a;
    lv_obj_get_coords(star, &a);
    tap((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
    run_for(300);
}

SIM_TEST(parents_star_diary)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    /* newest first: Sat 31.10. back to Sun 25.10. */
    s.diary[0] = (pet_diary_day_t){.day = 20757, .flags = PET_DIARY_STAR};
    s.diary[1] = (pet_diary_day_t){.day = 20756,
                                   .flags = PET_DIARY_SAD | PET_DIARY_LOW,
                                   .sad_min = 15 * 60 + 40,
                                   .sad_needs = (1u << PET_NEED_SATIETY) | (1u << PET_NEED_FUN) |
                                                (1u << (4 + PET_NEED_FUN)),
                                   .low_needs = 1u << PET_NEED_ENERGY};
    s.diary[2] =
        (pet_diary_day_t){.day = 20755, .flags = PET_DIARY_LOW, .low_needs = 1u << PET_NEED_ENERGY};
    s.diary[3] = (pet_diary_day_t){.day = 20754,
                                   .flags = PET_DIARY_UNCARED | PET_DIARY_SAD,
                                   .sad_min = 9 * 60,
                                   .sad_needs = 0x0F};
    s.diary[4] = (pet_diary_day_t){
        .day = 20753, .flags = PET_DIARY_LOW, .low_needs = 0x0F}; /* the widest row */
    s.diary[5] = (pet_diary_day_t){.day = 20752, .flags = PET_DIARY_FULL};
    s.diary[6] = (pet_diary_day_t){.day = 20751,
                                   .flags = PET_DIARY_SAD,
                                   .sad_min = 7 * 60,
                                   .sad_needs = 0x0F}; /* all four symbols must still fit */
    set_pet(&s);
    open_diary();
    shot("12d-eltern-sterne");
    EXPECT(find_text("Sterne der letzten Tage") != NULL, "the diary page is not shown");
    static const char *const k_days[] = {"Sa", "Fr", "Do", "Mi", "Di", "Mo", "So"};
    for (int i = 0; i < 7; i++) {
        EXPECT(find_text(k_days[i]) != NULL, "no row for '%s'", k_days[i]);
    }
    EXPECT(row_star("gut versorgt"), "a star day shows no yellow star");
    /* sad comes first (it was earlier than bedtime), with the needs at that moment */
    EXPECT(!row_star("traurig ab 15:40"), "a day without a star shows a yellow star");
    const void *src[4] = {0};
    EXPECT(row_needs("traurig ab 15:40", src, 4) == 2 && src[0] == &icon_apple_24 &&
               src[1] == &icon_ball_24,
           "sad: not apple and ball (fun is the ball, not the star: user)");
    EXPECT(row_needs("müde beim Schlafen", src, 4) == 1 && src[0] == &icon_bolt_24,
           "tired at bedtime: not the bolt");
    /* no care is the root cause, even when it got sad as well */
    EXPECT(find_text("nicht versorgt") && row_needs("nicht versorgt", src, 4) == 0,
           "no care: wrong text or symbols");
    EXPECT(row_needs("knapp zur Nacht", src, 4) == 4 && src[0] == &icon_apple_24 &&
               src[1] == &icon_bolt_24 && src[2] == &icon_ball_24 && src[3] == &icon_drop_24,
           "low at bedtime: not apple, bolt, ball and drop");
    EXPECT(find_text("7 Sterne warteten schon") != NULL, "full: no text");
    EXPECT(row_needs("traurig ab 07:00", src, 4) == 4, "sad with all needs: not 4 symbols");
    check_screen("star diary"); /* nothing cut off, nothing overlapping */

    tap_text(LV_SYMBOL_LEFT " Zurück");
    EXPECT(find_text("Speichern") != NULL && !find_text("Sterne der letzten Tage"),
           "'Zurück' does not lead back to page 2");
}

/* comfort counts (user, 2026-11-02): sad for a while, comforted in time, the star stays; the
 * diary says when it got sad and why */
SIM_TEST(parents_star_diary_comforted)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    s.diary[0] = (pet_diary_day_t){.day = 20757,
                                   .flags = PET_DIARY_STAR | PET_DIARY_SAD,
                                   .sad_min = 14 * 60 + 52,
                                   .sad_needs = (1u << PET_NEED_SATIETY) | (1u << PET_NEED_FUN)};
    s.diary[1] =
        (pet_diary_day_t){.day = 20756,
                          .flags = PET_DIARY_FULL | PET_DIARY_SAD,
                          .sad_min = 16 * 60 + 2,
                          .sad_needs = 1u << PET_NEED_SATIETY | 1u << (4 + PET_NEED_SATIETY)};
    set_pet(&s);
    open_diary();
    shot("12e-eltern-sterne-getroestet");
    const void *src[4] = {0};
    EXPECT(row_star("getröstet (14:52)"), "a comforted day shows no yellow star");
    EXPECT(row_needs("getröstet (14:52)", src, 4) == 2 && src[0] == &icon_apple_24 &&
               src[1] == &icon_ball_24,
           "comforted: not apple and ball");
    EXPECT(find_text("7 Sterne warteten schon") != NULL, "earned while full: not that text");
    check_screen("comforted star diary");
}

SIM_TEST(parents_star_diary_empty)
{
    pet_state_t s = pet_with(1, 80, 60, 65, 80, false);
    set_pet(&s);
    open_diary();
    EXPECT(find_text("Sterne der letzten Tage") != NULL, "the diary page is not shown");
    EXPECT(find_text("Noch keine Einträge. Kuboli schreibt jeden Abend zu Beginn der "
                     "Nachtruhe eine Zeile.") != NULL,
           "an empty diary does not say so");
    check_screen("empty star diary");
    tap_text(LV_SYMBOL_LEFT " Zurück");
    EXPECT(find_text("Speichern") != NULL, "'Zurück' does not lead back to page 2");
}

/* ---- the parents' menu in use (ADR 0019, step 11: these paths had no test) ------------------ */

static void open_by_holding(void)
{
    ui_input_activity();
    hold_bar();
    EXPECT(ui_debug_parents_is_open(), "holding the bar did not open the parents' menu");
}

/* page 1: day, month, year, hour, minute */
static void set_clock(int day, int month, int year, int hour, int minute)
{
    set_roller(nth_shown(&lv_roller_class, 0), (uint32_t)(day - 1));
    set_roller(nth_shown(&lv_roller_class, 1), (uint32_t)(month - 1));
    set_roller(nth_shown(&lv_roller_class, 2), (uint32_t)(year - 2026));
    set_roller(nth_shown(&lv_roller_class, 3), (uint32_t)hour);
    set_roller(nth_shown(&lv_roller_class, 4), (uint32_t)minute);
}

static int64_t civil_utc(int year, int month, int day, int hour, int minute)
{
    /* days from 1970-01-01 (Howard Hinnant's algorithm) */
    const int y = year - (month <= 2), era = (y >= 0 ? y : y - 399) / 400;
    const int yoe = y - era * 400, doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    const int64_t days = (int64_t)era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
    return days * DAY + hour * 3600 + minute * 60;
}

#define EXPECT_CLOCK(utc)                                                                          \
    EXPECT(llabs(sim_now() - (utc)) < 30, "clock %lld, expected %lld (%+lld s)",                   \
           (long long)sim_now(), (long long)(utc), (long long)(sim_now() - (utc)))

/* setting the clock, with a date that does not exist (31 Feb becomes 28 Feb) */
SIM_TEST(parents_set_clock)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_by_holding();
    set_clock(31, 2, 2027, 13, 45);
    tap_text("Weiter");
    tap_text("Speichern");
    EXPECT(!ui_debug_parents_is_open(), "saving did not close the menu");
    EXPECT_CLOCK(civil_utc(2027, 2, 28, 13, 45)); /* fixed offset 0 in the tests */
    EXPECT(sim_saved_settings() != NULL, "the settings were not saved");
    EXPECT(!ui_debug_root_hidden(), "Kuboli did not come back after saving");
    /* opened and saved without touching the clock: it runs on, nothing is set */
    run_for(65000);
    ui_input_activity();
    const int64_t before = sim_now();
    open_by_holding();
    tap_text("Weiter");
    tap_text("Speichern");
    EXPECT(llabs(sim_now() - before) < 10, "saving without changes moved the clock");
}

/* summer time automatically (CET/CEST): 12:00 local is 10:00 UTC in July, 11:00 in December */
SIM_TEST(parents_summer_time)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_by_holding();
    tap_text("Weiter");
    lv_obj_t *sw = nth_shown(&lv_switch_class, 0);
    EXPECT(sw && !lv_obj_has_state(sw, LV_STATE_CHECKED), "summer time is on in the tests");
    lv_area_t a;
    lv_obj_get_coords(sw, &a);
    tap((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
    run_for(300);
    EXPECT(lv_obj_has_state(sw, LV_STATE_CHECKED), "the switch did not turn on");
    EXPECT(nth_shown(&lv_roller_class, 4) == NULL, "the fixed offset still shows");
    shot("12d-eltern-sommerzeit");
    tap_text(LV_SYMBOL_LEFT " Uhr");
    set_clock(1, 7, 2026, 12, 0);
    tap_text("Weiter");
    tap_text("Speichern");
    EXPECT_CLOCK(civil_utc(2026, 7, 1, 10, 0));
    EXPECT(sim_saved_settings() && sim_saved_settings()->auto_dst, "summer time not saved");
    open_by_holding();
    set_clock(1, 12, 2026, 12, 0);
    tap_text("Weiter");
    tap_text("Speichern");
    EXPECT_CLOCK(civil_utc(2026, 12, 1, 11, 0));
}

/* the night rest: from 20:15 to 06:45; at 20:30 it is night (dim screen) */
SIM_TEST(parents_night_rest)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_by_holding();
    tap_text("Weiter");
    /* page 2 with a fixed offset: offset, start hour, start quarter, end hour, end quarter */
    set_roller(nth_shown(&lv_roller_class, 1), 20);
    set_roller(nth_shown(&lv_roller_class, 2), 1);
    set_roller(nth_shown(&lv_roller_class, 3), 6);
    set_roller(nth_shown(&lv_roller_class, 4), 3);
    tap_text("Speichern");
    const ui_settings_t *st = sim_saved_settings();
    EXPECT(st && st->night_start_min == 20 * 60 + 15 && st->night_end_min == 6 * 60 + 45,
           "night rest saved as %d-%d", st ? st->night_start_min : -1, st ? st->night_end_min : -1);
    at(civil_utc(2026, 10, 19, 20, 30));
    ui_input_activity();
    run_for(3000);
    EXPECT(sim_brightness() == UI_BRIGHTNESS_NIGHT, "not dimmed at night (brightness %u)",
           sim_brightness());
    at(civil_utc(2026, 10, 20, 7, 0));
    ui_input_activity();
    run_for(3000);
    EXPECT(sim_brightness() == UI_BRIGHTNESS_DAY, "still dim in the morning (%u)",
           sim_brightness());
}

/* the volume: dragging the slider to the left is "Ton aus", a preview plays while above 0 */
SIM_TEST(parents_volume)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_by_holding();
    lv_obj_t *slider = nth_shown(&lv_slider_class, 0);
    EXPECT(slider != NULL, "no volume slider");
    if (!slider) {
        return;
    }
    lv_area_t a;
    lv_obj_get_coords(slider, &a);
    const int32_t y = (a.y1 + a.y2) / 2;
    trace_clear();
    drag((lv_point_t){a.x1 + lv_area_get_width(&a) * 6 / 10, y},
         (lv_point_t){a.x1 + lv_area_get_width(&a) * 3 / 10, y}, 300, true);
    run_for(300);
    EXPECT(traced("volume 30") && traced("sound ok"), "no preview at 30:\n%s", trace_text());
    drag((lv_point_t){a.x1 + lv_area_get_width(&a) * 3 / 10, y}, (lv_point_t){a.x1 - 30, y}, 300,
         true);
    run_for(300);
    EXPECT(find_text("Ton aus") != NULL, "no \"Ton aus\" at the left end");
    shot("11b-eltern-ton-aus");
    tap_text("Weiter");
    tap_text("Speichern");
    EXPECT(sim_saved_settings() && sim_saved_settings()->volume == 0, "volume saved as %d",
           sim_saved_settings() ? sim_saved_settings()->volume : -1);
    /* cancelling undoes a preview: the volume set before stays */
    open_by_holding();
    lv_obj_get_coords(nth_shown(&lv_slider_class, 0), &a);
    trace_clear();
    drag((lv_point_t){a.x1 + 2, y}, (lv_point_t){a.x2 + 30, y}, 300, true);
    run_for(300);
    tap_text("Abbrechen");
    EXPECT(!ui_debug_parents_is_open(), "cancel did not close the menu");
    EXPECT(traced("volume 0"), "cancelling did not undo the preview:\n%s", trace_text());
}

/* cancelling keeps the clock and the settings */
SIM_TEST(parents_cancel)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    const int64_t before = sim_now();
    open_by_holding();
    set_clock(5, 5, 2030, 5, 5);
    tap_text("Abbrechen");
    EXPECT(llabs(sim_now() - before) < 30, "cancel set the clock");
    EXPECT(sim_saved_settings() == NULL, "cancel saved the settings");
}

/* a new Kuboli: "Nein" keeps it, "Ja, neu" brings the gift box back, stars and looks gone */
SIM_TEST(parents_new_kuboli)
{
    pet_state_t s = pet_with(20, 80, 80, 80, 80, false);
    s.stars = 5;
    s.themes = 0x7E;
    s.theme = PET_THEME_BLUE;
    set_pet(&s);
    open_by_holding();
    tap_text("Weiter");
    tap_text("Neues Kuboli …");
    tap_text("Nein");
    EXPECT(ui_pet_state()->stars == 5 && !ui_pet_state()->unhatched, "\"Nein\" reset the pet");
    EXPECT(find_text("Speichern") != NULL, "\"Nein\" did not go back to page 2");
    tap_text("Neues Kuboli …");
    tap_text("Ja, neu");
    run_for(1000);
    EXPECT(!ui_debug_parents_is_open(), "\"Ja, neu\" left the menu open");
    EXPECT(ui_pet_state()->unhatched && ui_pet_state()->stars == 0 &&
               ui_pet_state()->theme == PET_THEME_CLASSIC,
           "not a new Kuboli: unhatched %d, stars %d, theme %d", ui_pet_state()->unhatched,
           ui_pet_state()->stars, ui_pet_state()->theme);
    shot("12e-neues-kuboli-geschenk");
}

/* the timer: start, then stop it again from the menu */
SIM_TEST(parents_timer_stop)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_by_holding();
    tap_text("Weiter");
    tap_text(LV_SYMBOL_BELL " Timer");
    tap_text("Start");
    EXPECT(ui_timer_active(), "the timer did not start");
    run_for(2000);
    open_by_holding();
    tap_text("Weiter");
    tap_text(LV_SYMBOL_BELL " Timer");
    shot("12f-eltern-timer-laeuft");
    tap_text("Stopp");
    EXPECT(!ui_timer_active(), "\"Stopp\" did not stop the timer");
}

/* the PIN page: two different entries, switching the PIN off, back */
SIM_TEST(parents_pin_page)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_by_holding();
    tap_text(LV_SYMBOL_SETTINGS); /* the page "Gerät" holds the PIN */
    tap_text("PIN festlegen");
    const char *first = "1357", *second = "1358";
    for (int round = 0; round < 2; round++) {
        const char *pin = round ? second : first;
        for (int i = 0; i < 4; i++) {
            const char d[2] = {pin[i], 0};
            tap_text(d);
        }
        run_for(400);
    }
    EXPECT(find_text("Die beiden Eingaben waren verschieden. Bitte neu eingeben.") != NULL,
           "no hint for two different PINs");
    for (int round = 0; round < 2; round++) {
        for (int i = 0; i < 4; i++) {
            const char d[2] = {first[i], 0};
            tap_text(d);
        }
        run_for(400);
    }
    EXPECT(sim_saved_settings() && sim_saved_settings()->pin_on &&
               sim_saved_settings()->pin == 1357,
           "the PIN was not set");
    tap_text("PIN aus");
    EXPECT(sim_saved_settings() && !sim_saved_settings()->pin_on, "\"PIN aus\" did not save");
    EXPECT(find_text("PIN festlegen") != NULL, "the page did not show the PIN as off");
    tap_text(LV_SYMBOL_LEFT " Zurück");
    EXPECT(find_text("Weiter") != NULL, "\"Zurück\" did not go to page 1");
}

/* a release build has no admin page (user, 2026-11-06): its buttons (+1 star, +1 day) are cheats a
 * child could reach without a PIN; 5 taps on the title do nothing there */
SIM_TEST(parents_no_admin_in_release)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ui_debug_set_admin_page(false);
    open_by_holding();
    for (int i = 0; i < 5; i++) {
        lv_obj_t *t = find_text("Eltern – Kuboli 15 Tage, groß");
        EXPECT(t != NULL, "no title");
        if (!t) {
            break;
        }
        lv_area_t a;
        lv_obj_get_coords(t, &a);
        tap((a.x1 + a.x2) / 2, a.y2 + 12);
        run_for(250);
    }
    EXPECT(find_text("+1 Stern") == NULL && find_text("Bedürfn. 25 %") == NULL,
           "the admin page opened in a release build");
    EXPECT(find_text("Weiter") != NULL, "the parents' menu is gone");
    ui_debug_set_admin_page(true);
}

/* the admin page: each button does its job, the page updates itself, "< Eltern" goes back */
SIM_TEST(parents_admin_page)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_by_holding();
    for (int i = 0; i < 5; i++) {
        lv_obj_t *t = find_text("Eltern – Kuboli 15 Tage, groß");
        EXPECT(t != NULL, "no title");
        if (!t) {
            return;
        }
        lv_area_t a;
        lv_obj_get_coords(t, &a);
        tap((a.x1 + a.x2) / 2, a.y2 + 12);
        run_for(250);
    }
    EXPECT(find_text("Bedürfn. 25 %") != NULL, "the admin page did not open");
    tap_text("Bedürfn. 25 %");
    EXPECT(ui_pet_state()->need[PET_NEED_SATIETY] == PET_NEED_MAX / 4, "needs not lowered");
    const int64_t age = ui_pet_state()->age_s;
    tap_text("+1 Tag Alter");
    EXPECT(ui_pet_state()->age_s == age + DAY, "not a day older");
    const int stars = ui_pet_state()->stars;
    tap_text("+1 Stern");
    EXPECT(ui_pet_state()->stars + ui_pet_state()->star_pending > stars, "no star");
    trace_clear();
    tap_text("Akku-Log");
    tap_text("Stromsparen");
    EXPECT(strstr(trace_text(), "admin toggle\nadmin toggle"),
           "the toggles did not reach the board");
    tap_text("+1 Stunde");
    run_for(1500); /* the page updates itself every second */
    tap_text(LV_SYMBOL_LEFT " Eltern");
    EXPECT(find_text("Weiter") != NULL, "\"< Eltern\" did not go back");
}

/* setting a PIN and cancelling, first while typing it, then while repeating it: no PIN */
SIM_TEST(parents_pin_cancel)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_by_holding();
    tap_text(LV_SYMBOL_SETTINGS); /* the page "Gerät" holds the PIN */
    tap_text("PIN festlegen");
    tap_text("2");
    tap_text(LV_SYMBOL_CLOSE);
    EXPECT(find_text("PIN festlegen") != NULL, "cancel did not go back to the PIN page");
    tap_text("PIN festlegen");
    for (int i = 0; i < 4; i++) {
        tap_text("7");
    }
    run_for(400);
    tap_text(LV_SYMBOL_CLOSE); /* while repeating */
    EXPECT(find_text("PIN festlegen") != NULL, "cancel while repeating did not go back");
    EXPECT(!sim_saved_settings() || !sim_saved_settings()->pin_on, "a cancelled PIN was set");
}
