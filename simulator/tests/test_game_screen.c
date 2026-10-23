/* The screen during a game (user, 2026-10-22, ADR 0020): it stays on while a game runs, also
 * without a touch; a forgotten game ends after UI_GAME_IDLE_MS without input, then the screen
 * goes dark as usual. The chooser alone keeps the usual timeout. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sim.h"
#include "ui_games.h"

#define BALL_X (240 + (2 * 1 - 3) * 102 / 2)
#define BALL_Y (480 - 26 - 44)

enum { HIDE, BALL, CATCH };
static const char *const k_name[] = {"hide", "ball", "catch"};

static ui_games_debug_t game(void)
{
    ui_games_debug_t d;
    ui_games_debug(&d);
    return d;
}

static int count_objects(lv_obj_t *o)
{
    int n = 1;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        n += count_objects(lv_obj_get_child(o, (int32_t)i));
    }
    return n;
}

static void start(int which)
{
    ui_input_activity();
    run_for(300);
    tap(BALL_X, BALL_Y);
    run_for(400);
    const ui_games_debug_t c = game();
    const lv_point_t t = which == HIDE ? c.tile_hide : which == BALL ? c.tile_ball : c.tile_catch;
    tap(t.x, t.y);
    run_for(400);
}

/* one round with real touches: found Kuboli once, or one throw brought back */
static bool play_round(int which)
{
    if (which == HIDE) {
        for (int i = 0; i < 100 && !game().waiting; i++) {
            run_for(100);
        }
        const ui_games_debug_t d = game();
        tap(d.bush[d.kuboli_place].x, d.bush[d.kuboli_place].y);
        for (int i = 0; i < 100 && game().round < 1; i++) {
            run_for(100);
        }
        return game().round >= 1;
    }
    for (int i = 0; i < 100 && !game().ball_ready; i++) {
        run_for(100);
    }
    const lv_point_t b = game().ball_pos;
    press(b.x, b.y);
    run_for(60);
    move_to((lv_point_t){b.x + 60, b.y - 100}, 90);
    release();
    for (int t = 0; t < 150 && game().throws < 1; t++) {
        run_for(100);
    }
    return game().throws == 1;
}

/* no touch for a while: the screen stays on, the game goes on; checked every second */
static bool stays_on(uint32_t ms, const char *what)
{
    for (uint32_t t = 0; t < ms; t += 1000) {
        run_for(1000);
        if (!sim_display_on() || !game().open) {
            sim_fail(__FILE__, __LINE__,
                     "%s: after %u s without a touch the screen is %s, the game %s", what,
                     (unsigned)(t / 1000 + 1), sim_display_on() ? "on" : "off",
                     game().open ? "open" : "closed");
            return false;
        }
    }
    return true;
}

/* hide and seek, throwing the ball: on without a touch; a touch starts the 2 min anew; then
 * forgotten, the game ends as played and the screen goes dark; Kuboli is back as before */
static void forgotten(int which)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(2000);
    const int objects = count_objects(lv_screen_active()) + count_objects(lv_layer_top());
    start(which);
    EXPECT(play_round(which), "%s: the first round was not played", k_name[which]);
    trace_clear();
    if (!stays_on(UI_GAME_IDLE_MS - 20000, k_name[which])) {
        return;
    }
    tap(30, 440); /* a touch beside the field: no move in the game, but input */
    run_for(300);
    if (!stays_on(UI_GAME_IDLE_MS - 10000, k_name[which])) {
        return;
    }
    EXPECT(!traced("game closed"), "%s: closed although touched:\n%s", k_name[which], trace_text());
    /* the end: the screen goes dark first, the game closes in the dark; no main screen flashes
     * up before (user, 2026-10-23) */
    for (int i = 0; i < 120; i++) {
        run_for(100);
        EXPECT(game().open || !sim_display_on(), "%s: the main screen shows before it gets dark",
               k_name[which]);
        if (!game().open && !sim_display_on()) {
            break;
        }
    }
    EXPECT(!game().open && traced("game idle") && traced("game closed, played 1") &&
               traced("action play ok"),
           "%s: a forgotten game did not end as played:\n%s", k_name[which], trace_text());
    for (int i = 0; i < 100 && sim_display_on(); i++) {
        run_for(100);
    }
    EXPECT(!sim_display_on(), "%s: the screen stays on after the forgotten game", k_name[which]);
    ui_input_activity();
    run_for(1000);
    EXPECT(!ui_debug_root_hidden(), "%s: Kuboli is not back", k_name[which]);
    for (int i = 0; i < 100 && !kuboli_settled(); i++) {
        run_for(100);
    }
    EXPECT(count_objects(lv_screen_active()) + count_objects(lv_layer_top()) == objects,
           "%s: objects left over", k_name[which]);
}

SIM_TEST(game_screen_hide_forgotten)
{
    forgotten(HIDE);
}

SIM_TEST(game_screen_ball_forgotten)
{
    forgotten(BALL);
}

/* hide and seek, nothing tapped at all: on for 2 min, then it ends without counting */
SIM_TEST(game_screen_unplayed)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    start(HIDE);
    trace_clear();
    if (!stays_on(UI_GAME_IDLE_MS - 5000, "unplayed")) {
        return;
    }
    run_for(7000);
    EXPECT(!game().open && traced("game idle") && traced("game closed, not played") &&
               !traced("action play"),
           "an unplayed forgotten game:\n%s", trace_text());
}

/* catching hearts, nobody touches or tilts it: on for the whole 30 s, then the usual timeout */
SIM_TEST(game_screen_catch)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    start(CATCH);
    EXPECT(game().catching, "no hearts");
    trace_clear();
    for (int i = 0; i < 40 && game().open; i++) {
        run_for(1000);
        EXPECT(sim_display_on(), "dark after %d s of catching hearts", i + 1);
    }
    EXPECT(!game().open && traced("game closed, played 1") && !traced("game idle"),
           "the game did not run to its end:\n%s", trace_text());
    run_for(UI_SCREEN_TIMEOUT_MS + 5000);
    EXPECT(!sim_display_on(), "the screen stays on after the game");
}

/* the chooser alone is no game: dark after the usual timeout, the chooser closed */
SIM_TEST(game_screen_chooser)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(300);
    tap(BALL_X, BALL_Y);
    run_for(400);
    EXPECT(game().chooser, "no chooser");
    run_for(UI_SCREEN_TIMEOUT_MS + 3000);
    EXPECT(!sim_display_on() && !game().open, "the chooser kept the screen on");
}

/* night rest begins during a game (19:30 in the simulator): the game is not cut off, forgotten
 * it ends as usual without a refusal; then the screen goes dark */
SIM_TEST(game_screen_into_night)
{
    at(SCENE_T0 + 11 * 3600 + 29 * 60); /* 19:29 */
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    start(HIDE);
    EXPECT(play_round(HIDE), "the first round was not played");
    trace_clear();
    run_for(90000); /* 19:30 passes */
    shot("53a-spiel-in-die-nacht");
    EXPECT(game().open && sim_display_on(), "night rest cut the game off:\n%s", trace_text());
    run_for(UI_GAME_IDLE_MS);
    EXPECT(!game().open && traced("game idle") && traced("game closed, played 1"),
           "the forgotten game did not end:\n%s", trace_text());
    /* no "no" for a game played before bedtime: no head shake, it is simply night now */
    EXPECT(traced("game played into the night") && !traced("action play night"),
           "a played game was refused at night:\n%s", trace_text());
    run_for(1000);
    shot("53b-nach-dem-spiel-nacht");
    for (int i = 0; i < 300 && sim_display_on(); i++) {
        run_for(100);
    }
    EXPECT(!sim_display_on(), "the screen stays on in the night");
}
