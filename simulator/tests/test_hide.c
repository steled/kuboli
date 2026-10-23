/* Hide and seek behind the ball button (ADR 0020): played with real taps, in every look, with
 * interruptions, and Kuboli really hidden behind its bush. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sim.h"
#include "ui_games.h"
#include "ui_kuboli.h"

#define BALL_X (240 + (2 * 1 - 3) * 102 / 2)
#define BALL_Y (480 - 26 - 44)

static ui_games_debug_t game(void)
{
    ui_games_debug_t d;
    ui_games_debug(&d);
    return d;
}

static void open_chooser(void)
{
    ui_input_activity();
    run_for(300);
    tap(BALL_X, BALL_Y);
    run_for(400);
}

static bool wait_for_tap(void)
{
    for (int i = 0; i < 100 && !game().waiting; i++) {
        run_for(100);
    }
    return game().waiting;
}

static int count_objects(lv_obj_t *o)
{
    int n = 1;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        n += count_objects(lv_obj_get_child(o, (int32_t)i));
    }
    return n;
}

/* the whole game, found every time: five rounds, one "play", Kuboli as before */
SIM_TEST(hide_full_game)
{
    pet_state_t s = pet_with(15, 80, 80, 75, 80, false); /* happy before and after */
    set_pet(&s);
    ui_input_activity();
    run_for(2000);
    const int objects = count_objects(lv_screen_active()) + count_objects(lv_layer_top());
    char *before = kuboli_snapshot();
    trace_clear();
    open_chooser();
    EXPECT(game().open && game().chooser && traced("game chooser"), "no chooser");
    shot("50a-spiele-auswahl");
    const ui_games_debug_t c = game();
    tap(c.tile_hide.x, c.tile_hide.y);
    run_for(400);
    EXPECT(traced("game hide start") && !game().chooser, "hide and seek did not start");
    shot("50b-verstecken-start");
    /* a tap while Kuboli still hops (it can be seen): ignored */
    for (int p = 0; p < 3; p++) {
        tap(game().bush[p].x, game().bush[p].y);
    }
    EXPECT(!traced("game hide round 1 hit") && !traced("game hide round 1 miss"),
           "a tap counted before Kuboli was hidden");
    for (int r = 0; r < 5; r++) {
        EXPECT(wait_for_tap(), "round %d: no tap expected", r + 1);
        char name[48];
        snprintf(name, sizeof(name), "50c-verstecken-runde-%d", r + 1);
        shot(name); /* Kuboli hidden, all checks on the picture */
        const ui_games_debug_t d = game();
        tap(d.bush[d.kuboli_place].x, d.bush[d.kuboli_place].y);
        run_for(400);
        char ev[48];
        snprintf(ev, sizeof(ev), "game hide round %d hit", r + 1);
        EXPECT(traced(ev), "round %d: not found:\n%s", r + 1, trace_text());
        if (r == 0) {
            shot("50d-verstecken-gefunden");
        }
    }
    run_for(2000); /* Kuboli jumps out in the middle and cheers */
    shot("50e-verstecken-ende");
    for (int i = 0; i < 50 && game().open; i++) {
        run_for(100);
    }
    EXPECT(!game().open && traced("game hide done 5"), "the game did not end");
    EXPECT(traced("action play ok"), "the game did not count as playing");
    EXPECT(ui_pet_state()->need[PET_NEED_FUN] > 40 * 1000, "no fun from the game");
    EXPECT(!ui_debug_root_hidden(), "Kuboli is not back");
    for (int i = 0; i < 100 && !kuboli_settled(); i++) {
        run_for(100);
    }
    run_for(500);
    expect_same_look("after hide and seek", before);
    free(before);
    EXPECT(count_objects(lv_screen_active()) + count_objects(lv_layer_top()) == objects,
           "objects left over after the game");
}

/* wrong every time: no harm, Kuboli shows where it was, the game still counts */
SIM_TEST(hide_all_missed)
{
    pet_state_t s = pet_with(4, 80, 80, 40, 80, false);
    set_pet(&s);
    trace_clear();
    EXPECT(play_hide_game(5), "the game did not end");
    EXPECT(traced("game hide round 1 miss") && traced("game hide round 5 miss") &&
               traced("game hide done 0") && traced("action play ok"),
           "missing everything:\n%s", trace_text());
}

/* Kuboli is really hidden: the picture with it behind its bush is the picture without it, in
 * every stage and look (pointy ears must not show either) */
SIM_TEST(hide_really_hidden)
{
    static const int k_age[3] = {1, 4, 15};
    for (int st = 0; st < 3; st++) {
        for (int th = 0; th < PET_THEME_COUNT; th++) {
            pet_state_t s = pet_with(k_age[st], 80, 80, 40, 80, false);
            s.themes = 0x7E;
            s.theme = (uint8_t)th;
            set_pet(&s);
            open_chooser();
            const ui_games_debug_t c = game();
            tap(c.tile_hide.x, c.tile_hide.y);
            EXPECT(wait_for_tap(), "stage %d theme %d: no round", st, th);
            expect_game_look(st, th);
            static lv_color_t with[480 * 480];
            lv_refr_now(NULL);
            for (int i = 0; i < 480 * 480; i++) {
                with[i] = sim_pixel(i % 480, i / 480);
            }
            ui_games_debug_kuboli_shown(false);
            lv_obj_invalidate(lv_layer_top());
            lv_refr_now(NULL);
            int differ = 0;
            for (int i = 0; i < 480 * 480; i++) {
                const lv_color_t p = sim_pixel(i % 480, i / 480);
                differ +=
                    p.red != with[i].red || p.green != with[i].green || p.blue != with[i].blue;
            }
            EXPECT(differ == 0, "stage %d theme %d: %d pixels of Kuboli show behind the bush", st,
                   th, differ);
            ui_games_debug_kuboli_shown(true);
            char name[48];
            snprintf(name, sizeof(name), "verstecken %d/%d", st, th);
            check_screen(name);
            const ui_games_debug_t d = game();
            ui_games_close();
            (void)d;
            run_for(2000);
        }
    }
}

/* closing: in the chooser nothing counts, after a round the game counts; the screen going dark,
 * the alarm and a critical battery end it cleanly */
SIM_TEST(hide_interrupted)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    trace_clear();
    open_chooser();
    tap(game().close.x, game().close.y);
    run_for(300);
    EXPECT(!game().open && traced("game closed, not played") && !traced("action play ok"),
           "closing the chooser:\n%s", trace_text());
    EXPECT(!ui_debug_root_hidden(), "Kuboli is not back after closing");

    for (int why = 0; why < 4; why++) {
        s = pet_with(15, 80, 80, 40, 80, false);
        set_pet(&s);
        run_for(3000);
        trace_clear();
        open_chooser();
        const ui_games_debug_t c = game();
        tap(c.tile_hide.x, c.tile_hide.y);
        EXPECT(wait_for_tap(), "case %d: no round", why);
        const ui_games_debug_t d = game();
        tap(d.bush[d.kuboli_place].x, d.bush[d.kuboli_place].y); /* one round played */
        run_for(300);
        switch (why) {
        case 0:
            tap(game().close.x, game().close.y);
            break;
        case 1: /* forgotten: the screen stays on, the game ends after 2 min without input */
            run_for(UI_GAME_IDLE_MS + 2000);
            break;
        case 2:
            ui_debug_start_timer(1);
            break;
        default: {
            const ui_battery_t critical = {.pct = 8, .usb = false, .full = false};
            ui_set_battery(&critical);
            break;
        }
        }
        run_for(2500);
        EXPECT(!game().open, "case %d: the game is still open", why);
        EXPECT(traced("game closed, played 1"), "case %d: not ended as played:\n%s", why,
               trace_text());
        ui_input_activity();
        run_for(1000);
        EXPECT(!ui_debug_root_hidden(), "case %d: Kuboli is not back", why);
        const ui_battery_t ok = {.pct = 80, .usb = false, .full = false};
        ui_set_battery(&ok);
        if (ui_debug_timer_ringing()) {
            tap(240, 260); /* the alarm off */
            run_for(500);
        }
    }
}

/* the screen stays on while playing although nobody touches it during the swaps; a pickup or
 * tilting does not disturb the game */
SIM_TEST(hide_inputs_during_game)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    open_chooser();
    const ui_games_debug_t c = game();
    tap(c.tile_hide.x, c.tile_hide.y);
    EXPECT(ui_input_pickup() == UI_PICKUP_SCREEN_ON, "a pickup during the game");
    tilt_for(-1000, 0, 0, 3500); /* lying on its side for a while */
    tilt_for(0, 1000, 0, 1500);
    EXPECT(game().open && game().hide, "tilting ended the game");
    EXPECT(wait_for_tap(), "no round after tilting");
}

/* no game when playing is not allowed now: night, nap, too tired, resting */
SIM_TEST(hide_not_now)
{
    struct {
        const char *name, *want;
        int64_t at;
        int energy;
        bool asleep;
    } k_case[] = {
        {"night", "action play night", SCENE_T0 + 13 * 3600, 80, true},
        {"nap", "action play napping", SCENE_T0 + 3600, 30, true},
        {"tired", "action play tired", SCENE_T0 + 3600, 5, false},
    };
    for (size_t i = 0; i < sizeof(k_case) / sizeof(k_case[0]); i++) {
        at(k_case[i].at);
        pet_state_t s = pet_with(15, 80, k_case[i].energy, 40, 80, k_case[i].asleep);
        set_pet(&s);
        trace_clear();
        open_chooser();
        EXPECT(!game().open && !traced("game chooser") && traced(k_case[i].want),
               "%s: the ball opened games:\n%s", k_case[i].name, trace_text());
    }
    /* four games in a row, then the rest (weekdays) */
    at(SCENE_T0 + 3600);
    pet_state_t s = pet_with(15, 80, 90, 10, 80, false);
    set_pet(&s);
    for (int i = 0; i < 4; i++) {
        EXPECT(play_hide_game(0), "game %d did not end", i + 1);
        run_for(2500);
    }
    trace_clear();
    open_chooser();
    EXPECT(!game().open && traced("action play resting"), "a fifth game started:\n%s",
           trace_text());
}

/* the hint: no tap for 10 s, the right bush wiggles */
SIM_TEST(hide_hint)
{
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    open_chooser();
    const ui_games_debug_t c = game();
    tap(c.tile_hide.x, c.tile_hide.y);
    EXPECT(wait_for_tap(), "no round");
    const ui_games_debug_t d = game();
    run_for(10050);
    lv_area_t a = {0};
    (void)a;
    /* the bush where Kuboli is moves sideways for a moment */
    int moved = 0;
    for (int i = 0; i < 20; i++) {
        const ui_games_debug_t n = game();
        moved += n.bush[d.kuboli_place].x != d.bush[d.kuboli_place].x;
        run_for(20);
    }
    EXPECT(moved > 0, "no hint after 10 s without a tap");
    EXPECT(game().waiting, "the hint ended the round");
}

/* memory (32 bit = the board's 96 KB) and drawing (board timing): the game fits and stays light
 * enough for the finger to be read often */
SIM_TEST(hide_memory_and_drawing)
{
    sim_board_timing(true);
    pet_state_t s = pet_with(15, 80, 80, 40, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(1000);
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    const size_t used_before = mon.total_size - mon.free_size;
    sim_frames_reset();
    EXPECT(play_hide_game(2), "the game did not end");
    const double share = sim_frames_mean_share();
    printf("drawn per frame during the game: %.1f %% of the screen\n", share * 100);
    EXPECT(share < 0.25, "the game redraws %.0f %% of the screen per frame", share * 100);
    lv_mem_monitor(&mon);
    printf("LVGL heap: peak %u bytes, %u before\n", (unsigned)mon.max_used, (unsigned)used_before);
    if (mon.total_size && sizeof(void *) == 4) { /* the board's sizes in the 32-bit build */
        EXPECT(mon.max_used < 80 * 1024, "peak %u bytes during the game", (unsigned)mon.max_used);
    }
    run_for(3000);
    lv_mem_monitor(&mon);
    EXPECT(!mon.total_size || mon.total_size - mon.free_size <= used_before + 2048,
           "LVGL heap grew from %u to %u", (unsigned)used_before,
           (unsigned)(mon.total_size - mon.free_size));
}
