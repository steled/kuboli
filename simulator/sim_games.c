/* Playing the mini games with real taps (ADR 0020), shared by the tests. */
#include "sim.h"
#include "ui_games.h"
#include "ui_kuboli.h"

bool play_hide_game(int misses)
{
    tap(240 + (2 * 1 - 3) * 102 / 2, 480 - 26 - 44); /* the ball button */
    run_for(300);
    ui_games_debug_t d;
    ui_games_debug(&d);
    if (!d.open || !d.chooser) {
        return false;
    }
    tap(d.tile_hide.x, d.tile_hide.y);
    run_for(300);
    for (int t = 0; t < 1200; t++) { /* up to 120 s */
        ui_games_debug(&d);
        if (!d.open) {
            return true;
        }
        if (d.waiting) {
            const int miss = misses-- > 0;
            const lv_point_t b = d.bush[miss ? (d.kuboli_place + 1) % 3 : d.kuboli_place];
            tap(b.x, b.y);
        }
        run_for(100);
    }
    return false;
}

void expect_game_look(int st, int th)
{
    ui_games_debug_t d;
    ui_games_debug(&d);
    EXPECT(d.open && (d.hide || d.ball || d.catching || d.maze || d.memory),
           "stage %d theme %d: no game runs", st, th);
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(
        d.kub_stage == p.stage && d.kub_theme == p.theme && d.kub_color == p.color &&
            (int)p.theme == (th < PET_ANIMALS ? th : 0) &&
            (th < PET_ANIMALS || (int)p.color == th - PET_THEME_BLUE + PET_COLOR_BLUE),
        "stage %d theme %d: the game's Kuboli is stage %d theme %d, the big one stage %d theme %d",
        st, th, (int)d.kub_stage, (int)d.kub_theme, (int)p.stage, (int)p.theme);
}

void expect_game_eyes_shine(int st, int th)
{
    ui_games_debug_t d;
    ui_games_debug(&d);
    const int32_t sz = d.kub_size;
    /* the body in its wrapper (1.5 x 2 bodies, see ui_games.c): its upper half holds the eyes */
    const int32_t x1 = d.kub_drawn.x - sz * 3 / 4 + sz / 4, y1 = d.kub_drawn.y - sz + sz * 8 / 10;
    sim_refr_now();
    int white[2] = {0, 0};
    for (int32_t y = y1; y < y1 + sz / 2; y++) {
        for (int32_t x = x1; x < x1 + sz; x++) {
            const lv_color_t p = sim_pixel(x, y);
            white[x >= x1 + sz / 2] += p.red >= 250 && p.green >= 250 && p.blue >= 250;
        }
    }
    EXPECT(white[0] > 0 && white[1] > 0,
           "stage %d theme %d: no sparkle in the game Kuboli's eyes (%d / %d white pixels)", st, th,
           white[0], white[1]);
}
