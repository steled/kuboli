/* Throwing the ball behind the ball button (ADR 0020): played with real flings of the finger,
 * in every look, with interruptions. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static void start_ball(void)
{
    ui_input_activity();
    run_for(300);
    tap(BALL_BTN_X, BALL_BTN_Y);
    run_for(400);
    const ui_games_debug_t c = game();
    tap(c.tile_ball.x, c.tile_ball.y);
    run_for(400);
}

static bool wait_ready(void)
{
    for (int i = 0; i < 300 && game().open && !game().ball_ready; i++) {
        run_for(100);
    }
    return game().ball_ready;
}

/* a fling: grab the ball, move quickly by (dx, dy) and let go */
static void fling(int32_t dx, int32_t dy)
{
    const lv_point_t b = game().ball_pos;
    press(b.x, b.y);
    run_for(60);
    move_to((lv_point_t){b.x + dx, b.y + dy}, 90);
    release();
    run_for(40);
}

static int count_objects(lv_obj_t *o)
{
    int n = 1;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        n += count_objects(lv_obj_get_child(o, (int32_t)i));
    }
    return n;
}

/* five throws in five directions: caught and brought back each time, then one "play" */
SIM_TEST(ball_full_game)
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
    shot("51a-spiele-auswahl-zwei");
    tap(game().tile_ball.x, game().tile_ball.y);
    run_for(400);
    EXPECT(game().ball && traced("game ball start"), "throwing the ball did not start");
    shot("51b-ball-start");
    static const int32_t k_dir[5][2] = {{0, -120}, {110, -70}, {-120, 20}, {80, 60}, {-20, -40}};
    for (int i = 0; i < 5; i++) {
        EXPECT(wait_ready(), "throw %d: the ball is not ready", i + 1);
        fling(k_dir[i][0], k_dir[i][1]);
        char ev[40];
        snprintf(ev, sizeof(ev), "game ball throw %d", i + 1);
        EXPECT(traced(ev), "throw %d did not count:\n%s", i + 1, trace_text());
        if (i == 0) {
            run_for(250);
            shot("51c-ball-fliegt");
        }
        for (int t = 0; t < 150 && game().throws < i + 1; t++) {
            run_for(100);
        }
        snprintf(ev, sizeof(ev), "game ball catch %d", i + 1);
        EXPECT(traced(ev) && game().throws == i + 1, "throw %d: not caught and brought back",
               i + 1);
    }
    run_for(1000);
    shot("51d-ball-ende");
    for (int i = 0; i < 50 && game().open; i++) {
        run_for(100);
    }
    EXPECT(traced("game ball done 5") && traced("action play ok"), "the game did not count:\n%s",
           trace_text());
    for (int i = 0; i < 100 && !kuboli_settled(); i++) {
        run_for(100);
    }
    run_for(500);
    expect_same_look("after throwing the ball", before);
    free(before);
    EXPECT(count_objects(lv_screen_active()) + count_objects(lv_layer_top()) == objects,
           "objects left over after the game");
}

/* a tap on the ball without moving it is no throw; nothing happens for 15 s: Kuboli nudges it,
 * a hint that brings no point (user, 2026-10-22) */
SIM_TEST(ball_tap_and_nudge)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    start_ball();
    trace_clear();
    const lv_point_t b = game().ball_pos;
    tap(b.x, b.y);
    run_for(500);
    EXPECT(!traced("game ball throw 1") && game().ball_ready, "a tap threw the ball");
    for (int i = 0; i < 15; i++) { /* touches elsewhere keep the screen on, no throw */
        run_for(1000);
        tap(30, 200);
    }
    run_for(1000);
    EXPECT(traced("game ball nudge"), "no nudge after 15 s:\n%s", trace_text());
    EXPECT(wait_ready(), "the nudged ball was not brought back");
    EXPECT(game().throws == 0, "the nudge counted as a throw");
}

/* flung into corners and edges hard, in every stage and look: ball and Kuboli stay in view, the
 * screen checks pass during the flight */
SIM_TEST(ball_every_look)
{
    static const int k_age[3] = {1, 4, 15};
    static const int32_t k_dir[4][2] = {{160, -160}, {-160, -160}, {-160, 120}, {160, 120}};
    for (int st = 0; st < 3; st++) {
        for (int th = 0; th < PET_THEME_COUNT; th++) {
            pet_state_t s = pet_with(k_age[st], 80, 80, 40, 80, false);
            s.themes = 0x7E;
            s.theme = (uint8_t)th;
            set_pet(&s);
            start_ball();
            expect_game_look(st, th);
            for (int k = 0; k < 4; k++) {
                if (!wait_ready()) {
                    EXPECT(false, "stage %d theme %d throw %d: the ball is not ready", st, th, k);
                    break;
                }
                fling(k_dir[k][0], k_dir[k][1]);
                for (int f = 0; f < 12; f++) {
                    run_for(100);
                    char name[48];
                    snprintf(name, sizeof(name), "ball %d/%d throw %d", st, th, k);
                    check_screen(name);
                    const ui_games_debug_t d = game();
                    EXPECT(d.ball_pos.x >= 0 && d.ball_pos.x < 480 && d.ball_pos.y >= 0 &&
                               d.ball_pos.y < 480,
                           "%s: the ball left the screen", name);
                }
            }
            ui_games_close();
            run_for(2000);
        }
    }
}

/* one frame (20 ms) at a time: no jump of the ball or of Kuboli, apart from the finger moving the
 * ball; Kuboli's hop lands softly when it stops (user, 2026-10-23: the nudge looked unclean) */
static int smooth_frames;
static void run_smooth(uint32_t ms, const char *what)
{
    ui_games_debug_t a = game();
    for (uint32_t t = 0; t < ms && game().ball; t += 20) {
        run_for(20);
        const ui_games_debug_t b = game();
        if (!b.ball) {
            break;
        }
        const int32_t db =
            LV_MAX(LV_ABS(b.ball_pos.x - a.ball_pos.x), LV_ABS(b.ball_pos.y - a.ball_pos.y));
        const int32_t dk =
            LV_MAX(LV_ABS(b.kub_drawn.x - a.kub_drawn.x), LV_ABS(b.kub_drawn.y - a.kub_drawn.y));
        const bool still = b.kub_pos.x == a.kub_pos.x && b.kub_pos.y == a.kub_pos.y;
        EXPECT(db <= 40, "%s, %u ms: the ball jumped %d px", what, (unsigned)t, (int)db);
        EXPECT(dk <= 9, "%s, %u ms: Kuboli jumped %d px", what, (unsigned)t, (int)dk);
        EXPECT(!still || dk <= 3, "%s, %u ms: Kuboli stands still and jumps %d px", what,
               (unsigned)t, (int)dk);
        smooth_frames++;
        a = b;
    }
}

SIM_TEST(ball_smooth)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    start_ball();
    trace_clear();
    static const int32_t k_dir[3][2] = {{0, -120}, {130, -40}, {-140, 60}};
    for (int i = 0; i < 3; i++) {
        EXPECT(wait_ready(), "throw %d: the ball is not ready", i + 1);
        fling(k_dir[i][0], k_dir[i][1]); /* the finger moves the ball: not checked */
        run_smooth(9000, "throw");
    }
    EXPECT(game().throws == 3 && game().ball_ready, "three throws not brought back");
    for (int i = 0; i < 16 && !traced("game ball nudge"); i++) { /* nobody throws */
        ui_input_activity();
        run_smooth(1000, "waiting");
    }
    EXPECT(traced("game ball nudge"), "no nudge:\n%s", trace_text());
    run_smooth(9000, "nudge");
    EXPECT(game().ball_ready && game().throws == 3, "the nudge did not end at home");
    shot("51e-ball-nach-schubs");
    EXPECT(smooth_frames > 1000, "only %d frames checked", smooth_frames);
}

/* closing during a flight, the screen going dark while the finger holds the ball, the alarm:
 * nothing is left over, a brought-back throw counts */
SIM_TEST(ball_interrupted)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    start_ball();
    wait_ready();
    fling(0, -120);
    run_for(200);
    trace_clear();
    tap(game().close.x, game().close.y);
    run_for(300);
    EXPECT(!game().open && traced("game closed, not played"), "closing in flight:\n%s",
           trace_text());

    run_for(3000);
    start_ball();
    wait_ready();
    fling(60, -80);
    for (int t = 0; t < 150 && game().throws < 1; t++) {
        run_for(100);
    }
    wait_ready();
    const lv_point_t b = game().ball_pos;
    press(b.x, b.y); /* holds the ball ... */
    run_for(200);
    trace_clear();
    ui_set_screen_on(false); /* ... and the screen goes dark */
    release();
    run_for(2000);
    EXPECT(!game().open && traced("game closed, played 1"), "dark while holding:\n%s",
           trace_text());
    ui_input_activity();
    run_for(1000);
    EXPECT(!ui_debug_root_hidden(), "Kuboli is not back");

    run_for(3000);
    start_ball();
    wait_ready();
    trace_clear();
    ui_debug_start_timer(1);
    run_for(2500);
    EXPECT(!game().open && traced("game closed, not played"), "the alarm did not end the game");
}

/* memory (32 bit = the board's 96 KB) and drawing: light enough while the ball flies */
SIM_TEST(ball_memory_and_drawing)
{
    sim_board_timing(true);
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(1000);
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    const size_t used_before = mon.total_size - mon.free_size;
    start_ball();
    sim_frames_reset();
    for (int i = 0; i < 5; i++) {
        wait_ready();
        fling(i % 2 ? 120 : -120, -100);
        for (int t = 0; t < 150 && game().throws < i + 1; t++) {
            run_for(100);
        }
    }
    const double share = sim_frames_mean_share();
    printf("drawn per frame during the game: %.1f %% of the screen\n", share * 100);
    EXPECT(share < 0.25, "the game redraws %.0f %% of the screen per frame", share * 100);
    lv_mem_monitor(&mon);
    printf("LVGL heap: peak %u bytes, %u before\n", (unsigned)mon.max_used, (unsigned)used_before);
    if (mon.total_size && sizeof(void *) == 4) {
        EXPECT(mon.max_used < 80 * 1024, "peak %u bytes during the game", (unsigned)mon.max_used);
    }
    for (int i = 0; i < 50 && game().open; i++) {
        run_for(100);
    }
    run_for(3000);
    lv_mem_monitor(&mon);
    EXPECT(!mon.total_size || mon.total_size - mon.free_size <= used_before + 2048,
           "LVGL heap grew from %u to %u", (unsigned)used_before,
           (unsigned)(mon.total_size - mon.free_size));
}
