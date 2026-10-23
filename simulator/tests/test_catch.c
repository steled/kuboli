/* Catching hearts behind the ball button (ADR 0020): by finger and by tilting, in every look,
 * with interruptions; Kuboli does not fall over while the device is tilted for the game. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "minigame.h"
#include "sim.h"
#include "ui_games.h"
#include "ui_kuboli.h"

#define BALL_BTN_X (240 + (2 * 1 - 3) * 102 / 2)
#define BALL_BTN_Y (480 - 26 - 44)

static ui_games_debug_t game(void)
{
    ui_games_debug_t d;
    ui_games_debug(&d);
    return d;
}

static void start_catch(void)
{
    ui_input_activity();
    run_for(300);
    tap(BALL_BTN_X, BALL_BTN_Y);
    run_for(400);
    const ui_games_debug_t c = game();
    tap(c.tile_catch.x, c.tile_catch.y);
    run_for(300);
}

static int count_objects(lv_obj_t *o)
{
    int n = 1;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        n += count_objects(lv_obj_get_child(o, (int32_t)i));
    }
    return n;
}

/* swipes Kuboli by dx with a finger held above it (user, 2026-10-23: the finger must not cover
 * Kuboli); near the screen's edge the finger is lifted and put down again in the middle */
static int32_t s_finger_x = -1;
static void swipe_by(int32_t dx, uint32_t ms)
{
    if (s_finger_x < 0 || s_finger_x + dx < 40 || s_finger_x + dx > 440) {
        if (s_finger_x >= 0) {
            release();
            run_for(20);
        }
        s_finger_x = 240 - dx / 2;
        press(s_finger_x, 160);
        run_for(20);
    }
    s_finger_x += dx;
    move_to((lv_point_t){s_finger_x, 160}, ms);
}

static void swipe_end(void)
{
    if (s_finger_x >= 0) {
        release();
        s_finger_x = -1;
    }
}

/* swiping above Kuboli to the lowest heart: nearly all are caught, the game ends after 30 s */
SIM_TEST(catch_by_finger)
{
    sim_board_timing(true);
    pet_state_t s = pet_with(15, 80, 80, 75, 80, false); /* happy before and after */
    set_pet(&s);
    ui_input_activity();
    run_for(2000);
    const int objects = count_objects(lv_screen_active()) + count_objects(lv_layer_top());
    char *before = kuboli_snapshot();
    trace_clear();
    ui_input_activity();
    tap(BALL_BTN_X, BALL_BTN_Y);
    run_for(400);
    shot("52a-spiele-auswahl-drei");
    tap(game().tile_catch.x, game().tile_catch.y);
    run_for(300);
    EXPECT(game().catching && traced("game catch start"), "catching hearts did not start");
    EXPECT(game().kub_size >= 100, "Kuboli is only %d px", (int)game().kub_size);
    const ui_games_debug_t g0 = game();
    EXPECT(g0.kub_pos.y + g0.kub_size / 2 + 4 <= g0.close.y - 36,
           "Kuboli's body reaches the close button");
    sim_frames_reset();
    bool shot_taken = false;
    ui_games_debug_t last = game();
    for (int t = 0; t < 400 && game().open && game().catching; t++) {
        const ui_games_debug_t d = last = game();
        const int32_t dx = d.heart_x >= 0 ? d.heart_x - d.kub_pos.x : 0;
        if (dx > 4 || dx < -4) {
            swipe_by(dx, 100);
        } else {
            run_for(100);
        }
        if (!shot_taken && d.spawned >= 2) {
            shot("52b-herzen-fangen");
            shot_taken = true;
        }
    }
    swipe_end();
    const ui_games_debug_t d = last; /* the counts while it ran */
    printf("caught %d of %d\n", d.caught, d.spawned);
    EXPECT(d.spawned >= 11 && d.caught >= d.spawned - 1, "caught only %d of %d by swiping",
           d.caught, d.spawned);
    run_for(500);
    shot("52c-nach-dem-fangen");
    const double share = sim_frames_mean_share();
    printf("drawn per frame during the game: %.1f %% of the screen\n", share * 100);
    EXPECT(share < 0.25, "the game redraws %.0f %% of the screen per frame", share * 100);
    for (int i = 0; i < 50 && game().open; i++) {
        run_for(100);
    }
    EXPECT(traced("action play ok") && !ui_debug_root_hidden(), "the game did not count:\n%s",
           trace_text());
    for (int i = 0; i < 100 && !kuboli_settled(); i++) {
        run_for(100);
    }
    run_for(500);
    expect_same_look("after catching hearts", before);
    free(before);
    EXPECT(count_objects(lv_screen_active()) + count_objects(lv_layer_top()) == objects,
           "objects left over after the game");
}

/* only tilting, no touch at all: Kuboli slides to the hearts, the screen stays on for the whole
 * game, and the big Kuboli does not fall over although the device lies on its side for long */
SIM_TEST(catch_by_tilt)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    start_catch();
    ui_games_debug_t last = game();
    for (int t = 0; t < 400 && game().open && game().catching; t++) {
        const ui_games_debug_t d = last = game();
        const int32_t want = d.heart_x >= 0 ? d.heart_x - d.kub_pos.x : 0;
        const int16_t lat = want > 8 ? 700 : want < -8 ? -700 : 0; /* right side down: > 0 */
        tilt_for((int16_t)-lat, lat ? 700 : 1000, 0, 100);
    }
    const ui_games_debug_t d = last;
    printf("caught %d of %d by tilting\n", d.caught, d.spawned);
    EXPECT(d.caught >= d.spawned / 2, "caught only %d of %d by tilting", d.caught, d.spawned);
    for (int i = 0; i < 50 && game().open; i++) {
        tilt_for(0, 1000, 0, 100);
    }
    EXPECT(!game().open, "the game did not end");
    EXPECT(sim_display_on(), "the screen went dark while tilting was playing");
    tilt_for(0, 1000, 0, 2000); /* level again */
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.orient == 0, "the big Kuboli fell over during the game (turned %d)", p.orient);
}

/* nobody plays: the game ends after 30 s and counts (it ran longer than 10 s); closed early
 * without a heart it does not count */
SIM_TEST(catch_idle_and_early_close)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    trace_clear();
    start_catch();
    run_for(2000); /* before the first heart can reach Kuboli */
    tap(game().close.x, game().close.y);
    run_for(300);
    EXPECT(!game().open && traced("game closed, not played"), "early close:\n%s", trace_text());
    run_for(3000);
    trace_clear();
    start_catch();
    for (int i = 0; i < 40 && game().open; i++) { /* nobody plays */
        run_for(1000);
    }
    EXPECT(!game().open && traced("game closed, played 1") && traced("action play ok"),
           "an unplayed game:\n%s", trace_text());
}

/* every stage and look during the game: the screen checks pass, Kuboli stays in view */
SIM_TEST(catch_every_look)
{
    static const int k_age[3] = {1, 4, 15};
    for (int st = 0; st < 3; st++) {
        for (int th = 0; th < PET_THEME_COUNT; th++) {
            pet_state_t s = pet_with(k_age[st], 80, 80, 40, 80, false);
            s.themes = 0x7E;
            s.theme = (uint8_t)th;
            set_pet(&s);
            start_catch();
            run_for(400); /* the hop lands */
            expect_game_look(st, th);
            expect_game_eyes_shine(st, th);
            for (int k = 0; k < 6; k++) { /* to both edges and back */
                swipe_by(k % 2 ? 300 : -300, 300);
                swipe_by(k % 2 ? 300 : -300, 300);
                run_for(600);
                swipe_end();
                char name[48];
                snprintf(name, sizeof(name), "hearts %d/%d %d", st, th, k);
                check_screen(name);
            }
            ui_games_close();
            run_for(2000);
        }
    }
}

/* a tap sends Kuboli there; a swipe starting on the close button moves Kuboli and does not end
 * the game, a tap on it does */
SIM_TEST(catch_tap_and_close)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    start_catch();
    tap(100, 200);
    run_for(800);
    EXPECT(game().kub_pos.x == MG_CATCH_KX1 || game().kub_pos.x == 100,
           "a tap at x 100: Kuboli is at %d", (int)game().kub_pos.x);
    const ui_games_debug_t d = game();
    press(d.close.x, d.close.y);
    run_for(40);
    move_to((lv_point_t){d.close.x + 120, d.close.y - 10}, 200);
    run_for(100);
    EXPECT(game().kub_pos.x >= d.kub_pos.x + 110,
           "Kuboli does not follow the swipe from the "
           "close button while the finger is down (%d -> %d)",
           (int)d.kub_pos.x, (int)game().kub_pos.x);
    release();
    run_for(400);
    EXPECT(game().open, "a swipe from the close button ended the game");
    EXPECT(game().kub_pos.x >= d.kub_pos.x + 110,
           "the swipe from the close button did not move "
           "Kuboli (%d -> %d)",
           (int)d.kub_pos.x, (int)game().kub_pos.x);
    press(d.close.x, d.close.y); /* a short slip on it: no swipe, but no close either */
    run_for(40);
    move_to((lv_point_t){d.close.x + 24, d.close.y}, 100);
    release();
    run_for(400);
    EXPECT(game().open, "a slip on the close button ended the game");
    trace_clear();
    tap(d.close.x, d.close.y);
    run_for(400);
    EXPECT(!game().open && traced("game closed, not played"), "a tap on close:\n%s", trace_text());
}

/* the alarm and a critical battery end the game; memory in the 32-bit build */
SIM_TEST(catch_interrupted_and_memory)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(1000);
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    const size_t used_before = mon.total_size - mon.free_size;
    start_catch();
    run_for(12000);
    lv_mem_monitor(&mon);
    printf("LVGL heap: peak %u bytes, %u before\n", (unsigned)mon.max_used, (unsigned)used_before);
    if (mon.total_size && sizeof(void *) == 4) {
        EXPECT(mon.max_used < 80 * 1024, "peak %u bytes during the game", (unsigned)mon.max_used);
    }
    trace_clear();
    ui_debug_start_timer(1);
    run_for(2500);
    EXPECT(!game().open && traced("game closed, played 1"), "the alarm:\n%s", trace_text());
    tap(240, 260); /* the alarm off */
    run_for(3000);
    start_catch();
    run_for(2000);
    trace_clear();
    const ui_battery_t critical = {.pct = 8, .usb = false, .full = false};
    ui_set_battery(&critical);
    run_for(2500);
    EXPECT(!game().open, "a critical battery did not end the game");
    run_for(3000);
    lv_mem_monitor(&mon);
    EXPECT(!mon.total_size || mon.total_size - mon.free_size <= used_before + 2048,
           "LVGL heap grew from %u to %u", (unsigned)used_before,
           (unsigned)(mon.total_size - mon.free_size));
}
