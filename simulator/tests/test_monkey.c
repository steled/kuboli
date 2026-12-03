/* Random use over simulated days (ADR 0019, step 8): taps, drags, rubbing, holding, tilting,
 * shaking, pickups, keys, waiting, jumps in time, battery changes, the children's and the
 * parents' menu. Fixed seeds, so every finding can be replayed. Every action is followed by
 * checks of the game state; every CHECKPOINT actions the screen goes dark and on again, Kuboli
 * must come to rest, the screen and its parts are checked, and objects and memory must not grow. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "sim.h"
#include "ui_games.h"
#include "ui_kuboli.h"

#define ACTIONS 400
#define CHECKPOINT 25
#define BTN_X(i) (240 + (2 * (i) - 3) * 102 / 2)
#define BTN_Y 410

static uint32_t s_rng;

static uint32_t rnd(uint32_t n) /* 0 .. n-1, xorshift32 */
{
    s_rng ^= s_rng << 13;
    s_rng ^= s_rng >> 17;
    s_rng ^= s_rng << 5;
    return n ? s_rng % n : 0;
}

/* the last actions, for replaying a finding */
static char s_log[32][96];
static int s_steps;

static void note(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void note(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s_log[s_steps % 32], sizeof(s_log[0]), fmt, ap);
    va_end(ap);
    printf("step %d: %s\n", s_steps, s_log[s_steps % 32]);
}

static void dump_log(void)
{
    fprintf(stderr, "the last actions:\n");
    for (int i = s_steps > 31 ? s_steps - 31 : 0; i <= s_steps; i++) {
        fprintf(stderr, "  %d: %s\n", i, s_log[i % 32]);
    }
}

static int count_objects(lv_obj_t *o)
{
    int n = 1;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        n += count_objects(lv_obj_get_child(o, (int32_t)i));
    }
    return n;
}

static lv_point_t body_point(void)
{
    lv_area_t a;
    ui_kuboli_body_area(&a);
    return (lv_point_t){(a.x1 + a.x2) / 2 + (int32_t)rnd(41) - 20,
                        (a.y1 + a.y2) / 2 + (int32_t)rnd(41) - 20};
}

static void act(void)
{
    switch (rnd(18)) {
    case 17: /* the right key: the night light at night, a key by day (user, 2026-10-24) */
        note("night light key");
        for (int i = 0, n = 1 + (int)rnd(4); i < n; i++) {
            ui_input_nightlight_key();
            run_for(rnd(800));
        }
        run_for(rnd(6 * 60 * 1000)); /* a few of its steps: moon, stars, shift */
        break;
    case 16: { /* the ball button, a game, wild taps in it (ADR 0020) */
        note("game");
        tap(BTN_X(1), BTN_Y);
        run_for(400);
        ui_games_debug_t d;
        ui_games_debug(&d);
        if (d.open && d.chooser) {
            const uint32_t which = rnd(3);
            const lv_point_t t = which == 0 ? d.tile_hide : which == 1 ? d.tile_ball : d.tile_catch;
            tap(t.x, t.y);
            run_for(300);
        }
        for (int i = 0, n = (int)rnd(12); i < n; i++) {
            ui_games_debug(&d);
            if (d.ball && rnd(2)) { /* a fling from the ball, any direction and strength */
                press(d.ball_pos.x, d.ball_pos.y);
                run_for(60);
                move_to((lv_point_t){d.ball_pos.x + (int32_t)rnd(321) - 160,
                                     d.ball_pos.y + (int32_t)rnd(321) - 160},
                        40 + rnd(300));
                release();
            } else {
                tap((int32_t)rnd(W), (int32_t)rnd(H));
            }
            run_for(rnd(2500));
        }
        break;
    }
    case 0:
    case 1: { /* tap anywhere (also in open menus) */
        const int32_t x = (int32_t)rnd(W), y = (int32_t)rnd(H);
        note("tap %d,%d", (int)x, (int)y);
        tap(x, y);
        run_for(rnd(800));
        break;
    }
    case 2: { /* a button */
        const int b = (int)rnd(4);
        note("button %d", b);
        tap(BTN_X(b), BTN_Y);
        run_for(rnd(1500));
        break;
    }
    case 3: { /* drag a button somewhere: to the mouth, over Kuboli or away */
        const int b = (int)rnd(3) == 2 ? 2 : 0;
        const lv_point_t m = ui_kuboli_mouth();
        const lv_point_t to = rnd(2) ? (lv_point_t){m.x, LV_MIN(m.y + 85, H - 1)}
                                     : (lv_point_t){(int32_t)rnd(W), (int32_t)rnd(H)};
        note("drag button %d to %d,%d", b, (int)to.x, (int)to.y);
        drag((lv_point_t){BTN_X(b), BTN_Y}, to, 200 + rnd(600), true);
        run_for(rnd(1000));
        break;
    }
    case 4: { /* rub with the soap or the toothbrush */
        const lv_point_t c = body_point();
        const int strokes = 3 + (int)rnd(25);
        note("rub %d strokes at %d,%d", strokes, (int)c.x, (int)c.y);
        drag((lv_point_t){BTN_X(2), BTN_Y}, (lv_point_t){c.x, LV_MIN(c.y + 85, H - 1)}, 400, false);
        for (int i = 0; i < strokes; i++) {
            move_to((lv_point_t){c.x + (i % 2 ? -40 : 40), LV_MIN(c.y + 85, H - 1)}, 150);
        }
        release();
        run_for(rnd(1000));
        break;
    }
    case 5: { /* stroke or tickle Kuboli */
        const lv_point_t c = body_point();
        note("stroke at %d,%d", (int)c.x, (int)c.y);
        press(c.x - 30, c.y);
        move_to((lv_point_t){c.x + 30, c.y}, 200);
        release();
        run_for(rnd(800));
        break;
    }
    case 6: /* the parents' hold */
        note("hold the bar");
        hold_bar();
        break;
    case 7: { /* tilt into some position for a while */
        static const int16_t k_dir[5][2] = {
            {0, 1000}, {-1000, 0}, {0, -1000}, {1000, 0}, {-500, 860}};
        const int d = (int)rnd(5);
        const uint32_t ms = 300 + rnd(6000);
        note("tilt %d for %u ms", d, (unsigned)ms);
        tilt_for(k_dir[d][0], k_dir[d][1], 0, ms);
        break;
    }
    case 8: {
        const bool hard = rnd(2);
        note("shake%s", hard ? " hard" : "");
        ui_input_shake(hard);
        run_for(rnd(1500));
        break;
    }
    case 9:
        note("pickup");
        ui_input_pickup();
        run_for(rnd(2000));
        break;
    case 10:
        note("key");
        ui_input_activity();
        run_for(rnd(1000));
        break;
    case 11: { /* wait: the screen may go dark */
        const uint32_t ms = rnd(45000);
        note("wait %u ms", (unsigned)ms);
        run_for(ms);
        break;
    }
    case 12: { /* time passes while nobody looks (minutes to hours) */
        const int64_t s = 60 + (int64_t)rnd(8 * 3600);
        note("time passes %lld s", (long long)s);
        at(sim_now() + s);
        run_for(1000);
        break;
    }
    case 13: { /* the battery changes */
        const ui_battery_t b = {.pct = (uint8_t)rnd(101), .usb = rnd(2), .full = false};
        note("battery %u%%%s", b.pct, b.usb ? " usb" : "");
        ui_set_battery(&b);
        run_for(rnd(1500));
        break;
    }
    case 14: /* the star counter: the children's menu */
        note("star counter");
        tap(240, 17);
        run_for(300 + rnd(800));
        break;
    case 15:
    default: { /* the parents' timer (short) */
        const int s = 1 + (int)rnd(40);
        note("timer %d s", s);
        ui_debug_start_timer(s);
        run_for(rnd(2000));
        break;
    }
    }
}

static void check_state(void)
{
    const pet_state_t *s = ui_pet_state();
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        if (s->need[n] < 0 || s->need[n] > PET_NEED_MAX) {
            sim_fail(__FILE__, __LINE__, "need %d out of range: %d", n, (int)s->need[n]);
            dump_log();
        }
    }
    if (s->theme >= PET_ANIMALS || !pet_color_unlocked(s, (pet_color_t)s->color) ||
        s->theme_changes > PET_LOOK_CHANGES ||
        (s->theme && !pet_theme_unlocked(s, (pet_theme_t)s->theme)) ||
        s->star_pending > PET_STAR_PENDING_MAX || s->grown > PET_STAGE_COUNT ||
        pet_stage(s) >= PET_STAGE_COUNT) {
        sim_fail(__FILE__, __LINE__, "game state invalid: theme %d, pending %d, grown %d", s->theme,
                 s->star_pending, s->grown);
        dump_log();
    }
}

static void monkey(uint32_t seed)
{
    s_rng = seed * 2654435761u + 1;
    sim_board_timing(true);
    if (rnd(4)) { /* mostly a Kuboli in the middle of its life, sometimes the gift box */
        pet_state_t s = pet_with((int64_t)rnd(60), 5 + (int)rnd(95), 5 + (int)rnd(95),
                                 5 + (int)rnd(95), 5 + (int)rnd(95), false);
        s.themes = (uint16_t)(rnd(0x80) & 0x7E);
        s.stars = (uint16_t)rnd(12);
        set_pet(&s);
    }
    int base_objects = -1;
    size_t base_heap = 0;
    for (s_steps = 0; s_steps < ACTIONS; s_steps++) {
        act();
        check_state();
        if ((s_steps + 1) % CHECKPOINT) {
            continue;
        }
        /* checkpoint: dark (closes the menus a child can open), parents' menu shut, a key */
        ui_debug_close_parents();
        for (int i = 0; i < 4 && ui_nightlight_level(); i++) { /* the night light is the parents' */
            ui_input_nightlight_key();
        }
        run_for(UI_SCREEN_TIMEOUT_MS + 2000);
        if (ui_games_playing()) { /* a running game keeps it on until forgotten for 2 min */
            run_for(UI_GAME_IDLE_MS - UI_SCREEN_TIMEOUT_MS + 2000);
        }
        /* the alarm rings with the screen on until a child taps Kuboli (user, 2026-11-06) */
        for (int i = 0; i < 3 && ui_debug_timer_ringing(); i++) { /* a timer can run out later */
            note("tap the alarm off");
            tap(240, 240);
            run_for(UI_SCREEN_TIMEOUT_MS + 2000);
        }
        /* a reaction that is still running (e.g. the joy after a game) delays the dark */
        for (int i = 0; i < 50 && sim_display_on(); i++) {
            run_for(100);
        }
        if (sim_display_on() && !ui_debug_timer_ringing() &&
            !(ui_battery() && ui_battery()->pct <= 10 && !ui_battery()->usb)) {
            sim_fail(__FILE__, __LINE__, "the screen stayed on without input");
            dump_log();
        }
        ui_input_activity();
        run_for(500);
        for (int i = 0; i < 200 && !kuboli_settled(); i++) {
            run_for(100);
        }
        char ctx[64];
        snprintf(ctx, sizeof(ctx), "monkey %u step %d", (unsigned)seed, s_steps);
        if (!kuboli_settled()) {
            sim_fail(__FILE__, __LINE__, "%s: Kuboli does not come to rest: %s", ctx,
                     kuboli_unrest());
            dump_log();
        }
        check_screen(ctx);
        check_kuboli(ctx, -1);
        /* nothing piles up: objects and LVGL's heap at rest stay where they were */
        const int objects = count_objects(lv_screen_active()) + count_objects(lv_layer_top());
        lv_mem_monitor_t mon;
        lv_mem_monitor(&mon);
        const size_t used = mon.total_size - mon.free_size;
        printf("%s: %d objects, %u bytes LVGL heap\n", ctx, objects, (unsigned)used);
        if (base_objects < 0) {
            base_objects = objects;
            base_heap = used;
        } else if (objects > base_objects + 40 ||
                   (mon.total_size && used > base_heap + 16 * 1024)) {
            sim_fail(__FILE__, __LINE__, "%s: grows: %d objects (%d at first), %u bytes (%u)", ctx,
                     objects, base_objects, (unsigned)used, (unsigned)base_heap);
            dump_log();
        }
    }
}

#define MONKEY(seed)                                                                               \
    SIM_TEST(monkey_##seed)                                                                        \
    {                                                                                              \
        monkey(seed);                                                                              \
    }

MONKEY(1)
MONKEY(2)
MONKEY(3)
MONKEY(4)
MONKEY(5)
MONKEY(6)
MONKEY(7)
MONKEY(8)
