/* Themes, reward stars and the children's menu. */
#include <stdio.h>

#include "sim.h"

/* centre of a tile in the children's menu (4 + 3 tiles of 98 px, 10 px apart, from y 118) */
static lv_point_t kids_tile(int t)
{
    const int row = t < 4 ? 0 : 1, col = t < 4 ? t : t - 4, n = row ? 3 : 4;
    return (lv_point_t){240 + (2 * col - (n - 1)) * 108 / 2, 118 + row * 108 + 49};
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

/* themes (user, 2026-10-19): ears, nose, teeth or tongue, or new colours */
SIM_TEST(themes)
{
    static const char *const k_theme_name[PET_THEME_COUNT] = {
        "klassisch", "hamster", "kaetzchen", "huendchen", "blau", "gruen", "lila"};
    for (int t = 1; t < PET_THEME_COUNT; t++) {
        pet_state_t s = pet_with(t == 1 ? 1 : 15, 80, 60, 65, 80, false);
        s.themes = 0x7E;
        s.theme = (uint8_t)t;
        set_pet(&s);
        run_for(1500);
        char name[64];
        snprintf(name, sizeof(name), "40-theme-%s", k_theme_name[t]);
        shot(name);
    }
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
    tap(240, 17); /* the star counter */
    run_for(400);
    shot("41d-kinder-menue");
    EXPECT(ui_debug_kids_is_open(), "the star counter did not open the children's menu");
    lv_point_t p = kids_tile(PET_THEME_PURPLE); /* 2 stars: unlocked and put on */
    tap(p.x, p.y);
    run_for(300);
    shot("41e-kinder-menue-lila");
    run_for(1500);
    shot("41f-lila");
    EXPECT(!ui_debug_kids_is_open() && ui_pet_state()->theme == PET_THEME_PURPLE &&
               ui_pet_state()->stars == 2,
           "unlocking purple failed (theme %d, stars %d)", ui_pet_state()->theme,
           ui_pet_state()->stars);
    tap(240, 17);
    run_for(300);
    p = kids_tile(PET_THEME_KITTEN); /* 6 stars: not enough */
    tap(p.x, p.y);
    run_for(400);
    shot("41g-zu-wenig-sterne");
    run_for(1000); /* the tile shook "no": it must stand where it stood (it stayed 8 px left) */
    EXPECT(!offset_left(lv_obj_get_child(lv_layer_top(), -1)), "a tile stayed off after shaking");
    p = kids_tile(PET_THEME_BLUE); /* unlocked, but the look changed today already */
    tap(p.x, p.y);
    run_for(400);
    shot("41h-morgen-wieder");
    EXPECT(ui_pet_state()->theme == PET_THEME_PURPLE && ui_pet_state()->stars == 0 &&
               pet_theme_unlocked(ui_pet_state(), PET_THEME_BLUE),
           "second change on one day: theme %d, stars %d", ui_pet_state()->theme,
           ui_pet_state()->stars);
    tap(240, 480 - 26 - 36); /* close */
    run_for(300);
    EXPECT(!ui_debug_kids_is_open(), "the close button did not close the children's menu");
}

/* a look chosen, and the screen goes dark before the menu closes by itself */
SIM_TEST(kids_menu_dark_while_closing)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    s.stars = 3;
    set_pet(&s);
    ui_input_activity();
    run_for(500);
    tap(240, 17);
    run_for(400);
    const lv_point_t p = kids_tile(PET_THEME_GREEN);
    tap(p.x, p.y);
    run_for(100); /* the menu closes by itself a moment later */
    ui_set_screen_on(false);
    run_for(3000);
    ui_input_activity();
    run_for(500);
    EXPECT(!ui_debug_kids_is_open() && !ui_debug_root_hidden(), "the menu is left over");
    EXPECT(ui_pet_state()->theme == PET_THEME_GREEN, "the chosen look is gone");
}
