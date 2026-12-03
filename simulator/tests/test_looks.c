/* Themes, reward stars and the children's menu. */
#include <stdio.h>

#include "sim.h"
#include "ui_kids.h"
#include "ui_kuboli.h"

/* the children's menu (user, 2026-12-03, mockup menu A): a row of animals, a row of colours */
static void tap_tile(int row, int n)
{
    tap(240 + (2 * n - 3) * 108 / 2, (row ? 236 : 118) + 49);
    run_for(300);
}
#define tap_animal(t) tap_tile(0, (int)(t))
#define tap_color(c) tap_tile(1, (int)(c))

/* the tick, or the price: puts on the picked look */
static void tap_ok(void)
{
    lv_obj_t *b = ui_kids_debug_ok();
    EXPECT(b != NULL, "no tick in the menu");
    if (b) {
        lv_area_t a;
        lv_obj_get_coords(b, &a);
        tap((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
        run_for(300);
    }
}

static void tap_x(void)
{
    tap(180, 418);
    run_for(400);
}

static void open_menu(void)
{
    tap(240, 17); /* the star counter */
    run_for(400);
    EXPECT(ui_debug_kids_is_open(), "the star counter did not open the children's menu");
}

static void expect_look(const char *when, pet_theme_t a, pet_color_t c, int stars, int left)
{
    const pet_state_t *s = ui_pet_state();
    const pet_config_t cfg = {.night_start_min = 1170, .night_end_min = 420};
    EXPECT(s->theme == a && s->color == c, "%s: look %d/%d, want %d/%d", when, s->theme, s->color,
           a, c);
    EXPECT(s->stars == stars, "%s: %d stars, want %d", when, s->stars, stars);
    const int l = pet_look_changes_left(s, &cfg, sim_now());
    EXPECT(l == left, "%s: %d changes left, want %d", when, l, left);
}

/* something still moved sideways or up/down, though nothing animates it any more */
static bool offset_left(lv_obj_t *o)
{
    if (lv_anim_get(o, NULL) == NULL &&
        (lv_obj_get_style_translate_x(o, 0) != 0 || lv_obj_get_style_translate_y(o, 0) != 0)) {
        fprintf(stderr, "offset %d,%d left on an object at %d,%d\n",
                (int)lv_obj_get_style_translate_x(o, 0), (int)lv_obj_get_style_translate_y(o, 0),
                (int)lv_obj_get_x(o), (int)lv_obj_get_y(o));
        return true;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        if (offset_left(lv_obj_get_child(o, (int32_t)i))) {
            return true;
        }
    }
    return false;
}

/* every animal in every colour (user, 2026-10-19 and 2026-12-03): the body's and the round and
 * pointy ears' colours follow, the puppy's ears stay brown */
SIM_TEST(themes)
{
    static const char *const k_a[PET_ANIMALS] = {"wuerfel", "hamster", "kaetzchen", "huendchen"};
    static const char *const k_c[PET_COLOR_COUNT] = {"orange", "blau", "gruen", "lila"};
    static const uint32_t k_bottom[PET_COLOR_COUNT] = {0xFF9A3C, 0x4A9CFF, 0x4FC46B, 0xA46BFF};
    for (int a = 0; a < PET_ANIMALS; a++) {
        for (int c = 0; c < PET_COLOR_COUNT; c++) {
            pet_state_t s = pet_with(a == 1 ? 1 : 15, 80, 60, 65, 80, false);
            s.themes = 0x7E;
            s.theme = (uint8_t)a;
            s.color = (uint8_t)c;
            set_pet(&s);
            run_for(1500);
            ui_kuboli_parts_t k;
            ui_kuboli_debug_parts(&k);
            EXPECT((int)k.theme == a && (int)k.color == c, "look %d/%d shown as %d/%d", a, c,
                   k.theme, k.color);
            const lv_color_t want = lv_color_hex(k_bottom[c]);
            const lv_color_t grad = lv_obj_get_style_bg_grad_color(k.body, 0);
            EXPECT(lv_color_eq(grad, want), "%s %s: the body's colour", k_a[a], k_c[c]);
            if (a == 1 || a == 2) {
                EXPECT(k.ear[0] && lv_color_eq(lv_obj_get_style_bg_color(k.ear[0], 0), want),
                       "%s %s: the ears' colour", k_a[a], k_c[c]);
            } else if (a == 3) {
                EXPECT(k.ear[0] && lv_color_eq(lv_obj_get_style_bg_color(k.ear[0], 0),
                                               lv_color_hex(0xB8662A)),
                       "%s: the puppy's ears are not brown", k_c[c]);
            }
            char name[64];
            snprintf(name, sizeof(name), "40-look-%s-%s", k_a[a], k_c[c]);
            shot(name);
        }
    }
}

/* Looks from before 2026-12-03: a colour was a theme; a restart keeps it */
SIM_TEST_BOOT(old_look_after_the_update)
{
    at(SCENE_T0);
    pet_state_t s = {0};
    const pet_config_t cfg = {.night_start_min = 1170, .night_end_min = 420};
    pet_init(&s, &cfg, SCENE_T0);
    s.unhatched = 0;
    s.hatch_utc = SCENE_T0 - 20 * DAY;
    s.themes = 1u << PET_THEME_GREEN | 1u << PET_THEME_KITTEN;
    s.theme = PET_THEME_GREEN;
    s.stars = 5;
    sim_boot(NULL, &s);
    run_for(1500);
    expect_look("after the update", PET_THEME_CLASSIC, PET_COLOR_GREEN, 5, 2);
    EXPECT(pet_theme_unlocked(ui_pet_state(), PET_THEME_KITTEN), "the kitten is gone");
}

SIM_TEST(theme_turning)
{
    pet_state_t s = pet_with(4, 80, 60, 65, 80, false);
    s.themes = 0x7E;
    s.theme = PET_THEME_KITTEN;
    set_pet(&s);
    run_for(500);
    tilt_for(-1000, 0, 0, 4000); /* fallen onto its right side: the ears turn along */
    run_for(800);
    shot("40h-kaetzchen-umgefallen");
    tilt_for(0, -1000, 0, 4000);
    run_for(800);
    shot("40i-kaetzchen-kopf");
}

/* reward stars (user, 2026-10-19): a star earned yesterday waits big above Kuboli, a tap claims
 * it and it flies into the top bar; the counter there opens the children's menu */
SIM_TEST(stars_and_kids_menu)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    s.stars = 3;
    s.star_pending = 1;
    s.themes = 0;
    s.theme = PET_THEME_CLASSIC;
    s.theme_day = 0;
    set_pet(&s);
    ui_input_activity();
    run_for(1500);
    shot("41a-stern-wartet");
    tap(240, 92 + 56);
    run_for(300);
    shot("41b-stern-fliegt");
    run_for(800);
    shot("41c-stern-angekommen");
    EXPECT(ui_pet_state()->stars == 4 && ui_pet_state()->star_pending == 0,
           "tapping the star did not claim it");
    open_menu();
    shot("41d-kinder-menue");
    expect_look("before", PET_THEME_CLASSIC, PET_COLOR_ORANGE, 4, 2);
    tap_color(PET_COLOR_PURPLE); /* tried on only: every animal is shown in purple */
    shot("41e-kinder-menue-lila");
    expect_look("tried on", PET_THEME_CLASSIC, PET_COLOR_ORANGE, 4, 2);
    tap_ok(); /* 2 stars: bought and put on */
    EXPECT(find_text("Schick!") != NULL, "not said that it looks smart");
    run_for(1500);
    EXPECT(!ui_debug_kids_is_open(), "the menu did not close by itself");
    run_for(3500); /* it turns into its new look */
    shot("41f-lila");
    expect_look("bought", PET_THEME_CLASSIC, PET_COLOR_PURPLE, 2, 1);
    open_menu();
    tap_animal(PET_THEME_KITTEN); /* 6 stars: not enough */
    tap_ok();
    EXPECT(find_text("Noch 4 Sterne sammeln") != NULL, "the missing stars are not said");
    shot("41g-zu-wenig-sterne");
    expect_look("too dear", PET_THEME_CLASSIC, PET_COLOR_PURPLE, 2, 1);
    run_for(1000);
    EXPECT(!offset_left(lv_obj_get_child(lv_layer_top(), -1)),
           "something stayed off after shaking");
    tap_x();
    EXPECT(!ui_debug_kids_is_open(), "the X did not close the menu");
    expect_look("X", PET_THEME_CLASSIC, PET_COLOR_PURPLE, 2, 1);
}

/* animal and colour together count once; two changes a day; then "tomorrow", nothing is bought */
SIM_TEST(two_look_changes_a_day)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    s.stars = 9;
    s.themes = 1u << PET_THEME_HAMSTER | 1u << PET_THEME_PUPPY;
    s.theme = PET_THEME_CLASSIC;
    s.theme_day = 0;
    set_pet(&s);
    ui_input_activity();
    run_for(1000);
    open_menu();
    tap_animal(PET_THEME_PUPPY);
    tap_color(PET_COLOR_GREEN);
    tap_animal(PET_THEME_HAMSTER);
    tap_ok();
    expect_look("first", PET_THEME_HAMSTER, PET_COLOR_GREEN, 7, 1);
    run_for(6000);
    open_menu();
    EXPECT(ui_kids_debug_dots() == 1, "%d dots, want 1", ui_kids_debug_dots());
    tap_animal(PET_THEME_PUPPY); /* green fits every animal, nothing to pay */
    shot("41i-hund-in-gruen");
    tap_ok();
    expect_look("second", PET_THEME_PUPPY, PET_COLOR_GREEN, 7, 0);
    run_for(6000);
    open_menu();
    EXPECT(ui_kids_debug_dots() == 0, "%d dots, want 0", ui_kids_debug_dots());
    tap_animal(PET_THEME_HAMSTER); /* owned: not today */
    tap_ok();
    EXPECT(find_text("Erst morgen wieder!") != NULL, "not said that it is tomorrow");
    shot("41h-morgen-wieder");
    expect_look("third", PET_THEME_PUPPY, PET_COLOR_GREEN, 7, 0);
    tap_color(PET_COLOR_BLUE); /* buying goes, wearing tomorrow (user, 2026-12-03) */
    EXPECT(ui_kids_debug_can(), "the price is grey although it can be bought");
    tap_ok();
    EXPECT(find_text("Neu! Anziehen geht morgen.") != NULL, "not said that it is for tomorrow");
    shot("41m-gekauft-fuer-morgen");
    expect_look("bought only", PET_THEME_PUPPY, PET_COLOR_GREEN, 5, 0);
    EXPECT(pet_color_unlocked(ui_pet_state(), PET_COLOR_BLUE), "not bought");
    EXPECT(sim_stored_state(NULL) && sim_stored_state(NULL)->stars == 5,
           "the purchase is not saved");
    run_for(2000);
    EXPECT(ui_debug_kids_is_open(), "the menu closed though nothing is put on");
    EXPECT(!ui_kids_debug_can(), "the tick is green though it cannot be worn today");
    tap_ok(); /* again: nothing more is paid */
    expect_look("again", PET_THEME_PUPPY, PET_COLOR_GREEN, 5, 0);
    tap_animal(PET_THEME_KITTEN); /* 6 stars, 5 there */
    EXPECT(!ui_kids_debug_can(), "green without enough stars");
    tap_ok();
    EXPECT(find_text("Noch 1 Stern sammeln") != NULL, "the missing star is not said");
    expect_look("too dear", PET_THEME_PUPPY, PET_COLOR_GREEN, 5, 0);
    tap_animal(PET_THEME_PUPPY);
    tap_color(PET_COLOR_GREEN); /* worn already: the tick closes */
    tap_ok();
    run_for(300);
    EXPECT(!ui_debug_kids_is_open(), "the tick on the worn look did not close the menu");
    at(sim_now() + DAY); /* the next day */
    run_for(1500);
    ui_input_activity();
    run_for(6000);
    expect_look("next day", PET_THEME_PUPPY, PET_COLOR_GREEN, ui_pet_state()->stars, 2);
}

/* the picture in each tile follows the pick: the animals in the colour, the colours on the animal
 */
SIM_TEST(kids_menu_shows_the_pick)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    s.stars = 9;
    s.themes = 0x7E;
    s.theme = PET_THEME_KITTEN;
    s.color = PET_COLOR_BLUE;
    set_pet(&s);
    ui_input_activity();
    run_for(1000);
    open_menu();
    shot("41j-kinder-menue-katze");
    static const uint32_t k_bottom[PET_COLOR_COUNT] = {0xFF9A3C, 0x4A9CFF, 0x4FC46B, 0xA46BFF};
    for (int a = 0; a < PET_ANIMALS; a++) {
        for (int c = 0; c < PET_COLOR_COUNT; c++) {
            tap_animal(a);
            tap_color(c);
            pet_theme_t pa;
            pet_color_t pc;
            ui_kids_debug_pick(&pa, &pc);
            EXPECT((int)pa == a && (int)pc == c, "picked %d/%d, want %d/%d", pa, pc, a, c);
            sim_refr_now();
            for (int n = 0; n < 4; n++) { /* a point low in the body of each tile's picture */
                const int32_t x = 240 + (2 * n - 3) * 54;
                const lv_color_t up = sim_pixel(x + 18, 118 + 70),
                                 low = sim_pixel(x + 18, 236 + 70);
                const lv_color_t wu = lv_color_hex(k_bottom[c]), wl = lv_color_hex(k_bottom[n]);
                EXPECT(LV_ABS(up.red - wu.red) + LV_ABS(up.green - wu.green) +
                               LV_ABS(up.blue - wu.blue) <
                           90,
                       "animal tile %d is not in colour %d", n, c);
                EXPECT(LV_ABS(low.red - wl.red) + LV_ABS(low.green - wl.green) +
                               LV_ABS(low.blue - wl.blue) <
                           90,
                       "colour tile %d shows another colour", n);
            }
            check_screen("kids menu");
        }
    }
    tap_x();
    expect_look("only tried on", PET_THEME_KITTEN, PET_COLOR_BLUE, 9, 2);
}

/* a look chosen, and the screen goes dark before the menu closes by itself */
SIM_TEST(kids_menu_dark_while_closing)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    s.stars = 3;
    set_pet(&s);
    ui_input_activity();
    run_for(500);
    open_menu();
    tap_color(PET_COLOR_GREEN);
    tap_ok(); /* the menu closes by itself a moment later */
    ui_set_screen_on(false);
    run_for(3000);
    ui_input_activity();
    run_for(500);
    EXPECT(!ui_debug_kids_is_open() && !ui_debug_root_hidden(), "the menu is left over");
    EXPECT(ui_pet_state()->color == PET_COLOR_GREEN, "the chosen look is gone");
}

/* taps while the menu closes by itself change nothing more */
SIM_TEST(kids_menu_taps_while_closing)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    s.stars = 9;
    set_pet(&s);
    ui_input_activity();
    run_for(500);
    open_menu();
    tap_color(PET_COLOR_GREEN);
    tap_ok();
    tap_color(PET_COLOR_BLUE);
    tap_ok();
    run_for(5000);
    expect_look("one change", PET_THEME_CLASSIC, PET_COLOR_GREEN, 7, 1);
}

/* after buying, Kuboli turns like a coin, faster and faster, changes its look at the fastest
 * moment with a burst of stars, slows down and shows off (user, 2026-11-06, mockup V1) */
SIM_TEST(look_changes_with_a_spin)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    s.stars = 4;
    s.themes = 0;
    s.theme = PET_THEME_CLASSIC;
    s.theme_day = 0;
    set_pet(&s);
    ui_input_activity();
    run_for(500);
    open_menu();
    tap_color(PET_COLOR_BLUE); /* only the colour changes */
    tap_ok();
    for (int i = 0; i < 40 && ui_debug_kids_is_open(); i++) {
        run_for(50);
    }
    EXPECT(!ui_debug_kids_is_open(), "the menu did not close");
    ui_kuboli_parts_t k;
    ui_kuboli_debug_parts(&k);
    EXPECT(k.transforming && k.color == PET_COLOR_ORANGE, "no turn in the old look (colour %d)",
           k.color);
    int32_t narrowest = 1000, size = 0;
    bool old_late = false, stars = false, shot_taken = false;
    for (int t = 0; t < 3500; t += 50) {
        run_for(50);
        ui_kuboli_debug_parts(&k);
        if (!k.body) {
            continue;
        }
        lv_area_t b;
        lv_obj_get_coords(k.body, &b);
        size = LV_MAX(size, lv_area_get_height(&b));
        narrowest = LV_MIN(narrowest, lv_area_get_width(&b));
        old_late |= t >= 900 && t < 1100 && k.color == PET_COLOR_ORANGE;
        stars |= k.spin_stars > 0 && k.color == PET_COLOR_BLUE;
        if (stars && !shot_taken) {
            shot("41k-verwandlung");
            shot_taken = true;
        }
    }
    EXPECT(narrowest < size / 2, "it does not turn (narrowest %d of %d)", (int)narrowest,
           (int)size);
    EXPECT(old_late, "the new look came before the fastest moment");
    EXPECT(stars, "no burst of stars with the new look");
    for (int i = 0; i < 60 && !kuboli_settled(); i++) {
        run_for(100);
    }
    ui_kuboli_debug_parts(&k);
    lv_area_t b;
    lv_obj_get_coords(k.body, &b);
    EXPECT(!k.transforming && k.spin_stars == 0 && k.color == PET_COLOR_BLUE &&
               lv_area_get_width(&b) == lv_area_get_height(&b),
           "not back to normal (colour %d, %d x %d)", k.color, (int)lv_area_get_width(&b),
           (int)lv_area_get_height(&b));
    shot("41l-neuer-look");
}
