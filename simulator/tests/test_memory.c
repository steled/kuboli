/* Memory behind the ball button (user, 2026-11-08, mockup M1): pairs of Kuboli cards in costumes,
 * three rounds with 3, 4 and 6 pairs; a card turns like a coin. */
#include <stdio.h>
#include <string.h>

#include "minigame.h"
#include "sim.h"
#include "ui_games.h"

#define BALL_BTN_X (240 + (2 * 1 - 3) * 102 / 2)
#define BALL_BTN_Y (480 - 26 - 44)

static ui_games_debug_t game(void)
{
    ui_games_debug_t d;
    ui_games_debug(&d);
    return d;
}

static void start_memory(void)
{
    ui_input_activity();
    run_for(300);
    tap(BALL_BTN_X, BALL_BTN_Y);
    run_for(400);
    const ui_games_debug_t c = game();
    EXPECT(c.chooser && c.tile_memory.x > 0, "no memory tile in the chooser");
    shot("54-spiele-auswahl-fuenf");
    tap(c.tile_memory.x, c.tile_memory.y);
    run_for(300);
}

static void tap_card(int i)
{
    const lv_point_t p = ui_games_debug_card(i);
    EXPECT(p.x >= 0, "card %d not there", i);
    tap(p.x, p.y);
    run_for(450); /* it has turned */
}

static int partner(const mg_memory_t *m, int i)
{
    for (int j = 0; j < m->pairs * 2; j++) {
        if (j != i && m->motif[j] == m->motif[i]) {
            return j;
        }
    }
    return -1;
}

/* a whole game: in each round first a miss (the two cards turn back), then every pair; all
 * three rounds count as one play */
SIM_TEST(memory_full_game)
{
    pet_state_t s = pet_with(15, 80, 80, 50, 80, false);
    set_pet(&s);
    start_memory();
    EXPECT(game().memory, "memory did not start");
    shot("54a-memory-runde-1");
    for (int r = 0; r < MG_MEMORY_ROUNDS; r++) {
        trace_clear();
        const mg_memory_t *m = ui_games_debug_memory();
        EXPECT(m && m->round == r, "not round %d", r + 1);
        if (!m) {
            return;
        }
        int a = 0, b = 1;
        while (m->motif[b] == m->motif[a]) {
            b++;
        }
        tap_card(a);
        tap_card(b);
        if (r == 0) {
            shot("54b-memory-falsch");
        }
        EXPECT(traced("game memory miss"), "round %d: no miss", r + 1);
        run_for(1500); /* they turn back */
        EXPECT(m->card[a] == MG_CARD_DOWN && m->card[b] == MG_CARD_DOWN, "the miss stayed open");
        for (int i = 0; i < m->pairs * 2; i++) {
            if (m->card[i] == MG_CARD_DOWN) {
                const int j = partner(m, i);
                tap_card(i);
                tap_card(j);
            }
        }
        EXPECT(traced("game memory round 1 won") || r != 0, "round 1 not won:\n%s", trace_text());
        if (r == MG_MEMORY_ROUNDS - 1) {
            shot("54c-memory-alle-gefunden");
            EXPECT(traced("game memory round 3 won"), "round 3 not won");
        }
        run_for(1800); /* the next round is dealt */
    }
    for (int i = 0; i < 30 && game().open; i++) {
        run_for(100);
    }
    EXPECT(!game().open && traced("game memory done 3") && traced("game closed, played 3") &&
               traced("action play ok"),
           "the game did not end as one play:\n%s", trace_text());
}

/* closed with the X before a round is done: not played */
SIM_TEST(memory_closed_early)
{
    pet_state_t s = pet_with(15, 80, 80, 50, 80, false);
    set_pet(&s);
    start_memory();
    tap_card(0);
    const ui_games_debug_t g = game();
    tap(g.close.x, g.close.y);
    run_for(300);
    EXPECT(!game().open && traced("game closed, not played"), "the X did not close it unplayed");
}

/* the screen checks in every round, also while cards turn */
SIM_TEST(memory_screens)
{
    pet_state_t s = pet_with(15, 80, 80, 50, 80, false);
    set_pet(&s);
    start_memory();
    for (int r = 0; r < MG_MEMORY_ROUNDS && game().memory; r++) {
        const mg_memory_t *m = ui_games_debug_memory();
        if (!m) {
            break;
        }
        char name[40];
        snprintf(name, sizeof(name), "memory round %d", r + 1);
        check_screen(name);
        for (int i = 0; i < m->pairs * 2; i++) {
            if (m->card[i] == MG_CARD_DOWN) {
                const int j = partner(m, i);
                tap(ui_games_debug_card(i).x, ui_games_debug_card(i).y);
                run_for(120); /* half-way through the turn */
                snprintf(name, sizeof(name), "memory round %d turning", r + 1);
                check_screen(name);
                run_for(330);
                tap_card(j);
            }
        }
        snprintf(name, sizeof(name), "memory round %d found", r + 1);
        check_screen(name);
        run_for(1800);
    }
}
