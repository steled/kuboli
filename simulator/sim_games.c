/* Playing the mini games with real taps (ADR 0020), shared by the tests. */
#include "sim.h"
#include "ui_games.h"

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
