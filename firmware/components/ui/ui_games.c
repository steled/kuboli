/* The mini games behind the ball button (ADR 0020). The chooser shows a picture tile per game;
 * hide and seek: Kuboli hops behind one of three bushes, bushes change places, the child taps
 * where Kuboli is. The rules are in components/minigame; this file draws and times. */
#include "ui_games.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "assets/ui_icons.h"
#include "minigame.h"
#include "ui_fonts.h"
#include "ui_kuboli.h"
#include "ui_theme.h"

#define KUB_S 64 /* body size of the game's Kuboli: fits behind a bush, ears included */
#define KUB_W (KUB_S * 3 / 2)                       /* ui_kuboli_preview() is 1.5 S wide */
#define KUB_H (KUB_S * 2)                           /* room above the preview for its ears */
#define KUB_PREVIEW_Y (KUB_S / 2)                   /* the preview inside its wrapper */
#define KUB_BODY_Y (KUB_PREVIEW_Y + KUB_S * 3 / 10) /* body top in the wrapper */
#define BUSH_W 128 /* places 144 px apart: a gap between the bushes for clear taps */
#define BUSH_Y 238
#define HIDDEN_Y (BUSH_Y + 24 - KUB_BODY_Y) /* body top well below the bush's top */
#define PEEK_Y (HIDDEN_Y - 52)              /* the upper half shows */
#define SHOW_Y 70                           /* in the open, above the bushes */
#define DOTS_Y 30
#define DOT 16
#define TILE 132
#define TILES_Y1 64 /* the chooser: three tiles above, two below, clear of the close button */
#define TILES_Y2 222
#define HOP_MS 520
#define SWAP_MS 760
#define REVEAL_MS 1500
#define HINT_MS 10000 /* no tap for so long: the right bush wiggles */
#define BUSH_DARK 0x3F9A4A
#define BUSH_MID 0x4FB35A
#define BUSH_LIGHT 0x5CC066

static const int16_t k_place_x[MG_HIDE_BUSHES] = {96, 240, 384};

static struct {
    ui_games_ctx_t ctx;
    lv_obj_t *panel, *chooser, *tile_hide, *tile_ball, *tile_catch, *tile_maze, *tile_memory,
        *close, *kub, *bush[MG_HIDE_BUSHES], *ball;
    lv_obj_t *heart[MG_CATCH_HEARTS], *count, *time_bar;
    mg_catch_t catchg;
    bool catch_on;
    int32_t tilt_kx;     /* Kuboli's x at the last tilt sample: did the tilt move it? */
    lv_point_t press_at; /* where the finger came down: a tap, or a swipe? */
    int32_t finger_x;    /* the finger's x at the last report: the swipe's way */
    bool swiped;
    lv_obj_t *dot[MG_HIDE_ROUNDS];
    lv_timer_t *step, *hint;
    void (*step_fn)(void);
    mg_hide_t hide;
    bool hide_on;
    mg_ball_t ballg;
    bool ball_on, dragging;
    lv_timer_t *frame;
    uint32_t last_frame;
    uint8_t throws_shown;
    int32_t hop_dist; /* Kuboli's way, for its little hops */
    struct {
        lv_point_t p;
        uint32_t t;
    } trail[8]; /* the finger's last positions: the throw's speed */
    uint8_t trail_n;
    bool can_tap; /* Kuboli is hidden and the swaps are shown: the child may tap */
    uint8_t rounds_played;
    /* the marble maze: the rules, the round's field (rebuilt each round), its goal's parts, the
     * hearts in it and left of it, the round dots; the tilt measured from where it was held */
    mg_maze_t maze;
    bool maze_on, maze_open, maze_tilt_base_set;
    int32_t maze_tilt_base, maze_s, maze_leaf_w;
    lv_obj_t *maze_field, *maze_goal, *maze_light, *maze_leaf, *maze_lock, *maze_gold;
    lv_obj_t *maze_heart[MG_MAZE_ROUNDS], *maze_hud[MG_MAZE_ROUNDS], *maze_dot[MG_MAZE_ROUNDS];
    /* memory: the rules, the round's cards (rebuilt each round), which side each one shows */
    mg_memory_t mem;
    bool mem_on;
    lv_obj_t *mem_field, *mem_card[MG_MEMORY_MAX_CARDS], *mem_dot[MG_MEMORY_ROUNDS];
    bool mem_face[MG_MEMORY_MAX_CARDS];
} g;

static void trace(const char *fmt, int a, int b)
{
    if (g.ctx.trace) {
        char line[64];
        snprintf(line, sizeof(line), fmt, a, b);
        g.ctx.trace(line);
    }
}

static void sound(int which)
{
    if (g.ctx.sound) {
        g.ctx.sound(which);
    }
}

/* ---- timing: one step after another ----------------------------------------------------- */

static void step_cb(lv_timer_t *t)
{
    (void)t;
    g.step = NULL;
    void (*fn)(void) = g.step_fn;
    g.step_fn = NULL;
    if (fn) {
        fn();
    }
}

static void after(uint32_t ms, void (*fn)(void))
{
    if (g.step) {
        lv_timer_delete(g.step);
    }
    g.step_fn = fn;
    g.step = lv_timer_create(step_cb, ms, NULL);
    lv_timer_set_repeat_count(g.step, 1);
}

static void set_x(void *o, int32_t v)
{
    lv_obj_set_x(o, v);
}

static void set_y(void *o, int32_t v)
{
    lv_obj_set_y(o, v);
}

static void move(lv_obj_t *o, lv_anim_exec_xcb_t cb, int32_t from, int32_t to, uint32_t ms)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, o);
    lv_anim_set_exec_cb(&a, cb);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_duration(&a, ms);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}

static void wiggle_x(void *o, int32_t v)
{
    lv_obj_set_style_translate_x(o, v, 0);
}

static void wiggle_done(lv_anim_t *a)
{
    wiggle_x(a->var, 0); /* back in place (the reverse ends at -8) */
}

static void wiggle(lv_obj_t *o)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, o);
    lv_anim_set_exec_cb(&a, wiggle_x);
    lv_anim_set_values(&a, -8, 8);
    lv_anim_set_duration(&a, 80);
    lv_anim_set_reverse_duration(&a, 80);
    lv_anim_set_repeat_count(&a, 3);
    lv_anim_set_completed_cb(&a, wiggle_done);
    lv_anim_start(&a);
}

/* ---- pieces ------------------------------------------------------------------------------ */

static lv_obj_t *blob(lv_obj_t *parent, uint32_t color, int32_t x, int32_t y, int32_t w, int32_t h)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_clickable(o, false);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_size(o, w, h);
    lv_obj_set_pos(o, x, y);
    return o;
}

/* A bush of w x 4/5 w: a wide base and three round tops, all inside its area. */
static lv_obj_t *bush(lv_obj_t *parent, int32_t w)
{
    const int32_t h = w * 4 / 5;
    lv_obj_t *b = lv_obj_create(parent);
    lv_obj_remove_style_all(b);
    lv_obj_set_scrollable(b, false);
    lv_obj_set_size(b, w, h);
    blob(b, BUSH_DARK, 0, h * 45 / 100, w, h * 55 / 100);
    blob(b, BUSH_MID, 0, h * 8 / 100, w / 2, w / 2);
    blob(b, BUSH_LIGHT, w * 24 / 100, 0, w * 56 / 100, w * 56 / 100);
    blob(b, BUSH_MID, w * 54 / 100, h * 12 / 100, w * 44 / 100, w * 44 / 100);
    return b;
}

/* Kuboli in the game: the same stage and look, in a wrapper with room for its ears */
static lv_obj_t *kuboli(lv_obj_t *parent, int32_t s)
{
    lv_obj_t *w = lv_obj_create(parent);
    lv_obj_remove_style_all(w);
    lv_obj_set_scrollable(w, false);
    lv_obj_set_clickable(w, false);
    lv_obj_set_size(w, s * 3 / 2, s * 2);
    lv_obj_t *pic = ui_kuboli_preview(w, g.ctx.theme, g.ctx.color, g.ctx.stage, s);
    lv_obj_set_pos(pic, 0, s / 2);
    return w;
}

static lv_obj_t *round_button(lv_obj_t *parent, int32_t size)
{
    lv_obj_t *b = lv_button_create(parent);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, size, size);
    lv_obj_set_style_radius(b, size >= TILE ? 26 : LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(UI_COLOR_PANEL), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(b, size >= TILE ? 4 : 3, 0);
    lv_obj_set_style_border_color(b, lv_color_hex(size >= TILE ? UI_COLOR_FUN : UI_COLOR_LINE), 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(UI_COLOR_LINE), LV_STATE_PRESSED);
    return b;
}

/* ---- hide and seek ----------------------------------------------------------------------- */

static uint8_t place_of_bush(uint8_t bush)
{
    for (uint8_t p = 0; p < MG_HIDE_BUSHES; p++) {
        if (g.hide.bush_at[p] == bush) {
            return p;
        }
    }
    return 0;
}

static int32_t kub_x(uint8_t place)
{
    return k_place_x[place] - KUB_W / 2;
}

static int32_t bush_x(uint8_t place)
{
    return k_place_x[place] - BUSH_W / 2;
}

static void hide_round_begin(void);
static void hide_swap(void);

static void hint_cb(lv_timer_t *t)
{
    (void)t;
    if (g.can_tap) {
        wiggle(g.bush[g.hide.kuboli_bush]); /* a little help */
    }
}

static void hide_wait(void)
{
    g.can_tap = true;
    if (!g.hint) {
        g.hint = lv_timer_create(hint_cb, HINT_MS, NULL);
    } else {
        lv_timer_reset(g.hint);
        lv_timer_resume(g.hint);
    }
    trace("game hide waiting %d", g.hide.round + 1, 0);
}

static void hide_swap_shown(void)
{
    mg_hide_swap_done(&g.hide);
    hide_swap();
}

/* the next swap of the round, if any: two bushes change places, Kuboli goes with its own */
static void hide_swap(void)
{
    if (g.hide.swaps_done >= g.hide.swaps) {
        hide_wait();
        return;
    }
    const uint8_t a = g.hide.swap[g.hide.swaps_done][0], b = g.hide.swap[g.hide.swaps_done][1];
    lv_obj_t *ba = g.bush[g.hide.bush_at[a]], *bb = g.bush[g.hide.bush_at[b]];
    move(ba, set_x, bush_x(a), bush_x(b), SWAP_MS);
    move(bb, set_x, bush_x(b), bush_x(a), SWAP_MS);
    const uint8_t k = mg_hide_kuboli_place(&g.hide);
    if (k == a || k == b) {
        move(g.kub, set_x, kub_x(k), kub_x(k == a ? b : a), SWAP_MS);
    }
    after(SWAP_MS + 120, hide_swap_shown);
}

/* Kuboli hops from where it is to its bush for this round and ducks behind it */
static void hide_round_begin(void)
{
    const uint8_t to = mg_hide_kuboli_place(&g.hide);
    move(g.kub, set_x, lv_obj_get_x(g.kub), kub_x(to), HOP_MS);
    move(g.kub, set_y, lv_obj_get_y(g.kub), HIDDEN_Y, HOP_MS);
    after(HOP_MS + 400, hide_swap);
}

static void hide_finish(void)
{
    trace("game hide done %d", g.hide.hits, 0);
    ui_games_close();
}

static void hide_round_end(void)
{
    if (mg_hide_next(&g.hide)) {
        hide_round_begin();
        return;
    }
    /* all rounds: Kuboli jumps out in the middle and cheers */
    move(g.kub, set_x, lv_obj_get_x(g.kub), 240 - KUB_W / 2, HOP_MS);
    move(g.kub, set_y, lv_obj_get_y(g.kub), SHOW_Y, HOP_MS);
    sound(UI_GAME_SOUND_DONE);
    after(HOP_MS + 1200, hide_finish);
}

static void bush_cb(lv_event_t *e)
{
    const uint8_t bush = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    const uint8_t place = place_of_bush(bush);
    if (!g.can_tap) {
        return; /* Kuboli is still hopping, or bushes still change places */
    }
    const mg_hide_result_t r = mg_hide_tap(&g.hide, place);
    if (r == MG_HIDE_INVALID) {
        return;
    }
    g.can_tap = false;
    lv_timer_pause(g.hint);
    g.rounds_played++;
    lv_obj_set_style_bg_opa(g.dot[g.hide.round], LV_OPA_COVER, 0);
    wiggle(g.bush[bush]);
    /* found: Kuboli pops up; missed: it peeks out of the right bush, no harm done */
    move(g.kub, set_y, lv_obj_get_y(g.kub), r == MG_HIDE_HIT ? PEEK_Y - 30 : PEEK_Y, HOP_MS / 2);
    sound(r == MG_HIDE_HIT ? UI_GAME_SOUND_HIT : UI_GAME_SOUND_MISS);
    trace(r == MG_HIDE_HIT ? "game hide round %d hit" : "game hide round %d miss", g.hide.round + 1,
          0);
    after(REVEAL_MS, hide_round_end);
}

static void hide_start(void)
{
    mg_hide_init(&g.hide, g.ctx.seed);
    g.hide_on = true;
    for (int i = 0; i < MG_HIDE_ROUNDS; i++) {
        lv_obj_t *d = g.dot[i] = blob(
            g.panel, UI_COLOR_FUN, 240 + (2 * i - 4) * (DOT + 8) / 2 - DOT / 2, DOTS_Y, DOT, DOT);
        lv_obj_set_style_bg_opa(d, LV_OPA_30, 0);
    }
    g.kub = kuboli(g.panel, KUB_S); /* before the bushes: they cover it */
    lv_obj_set_pos(g.kub, 240 - KUB_W / 2, SHOW_Y);
    for (uint8_t b = 0; b < MG_HIDE_BUSHES; b++) {
        lv_obj_t *o = g.bush[b] = bush(g.panel, BUSH_W);
        lv_obj_set_pos(o, bush_x(place_of_bush(b)), BUSH_Y);
        lv_obj_add_event_cb(o, bush_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)b);
    }
    lv_obj_move_foreground(g.close);
    trace("game hide start", 0, 0);
    after(800, hide_round_begin);
}

/* ---- throwing the ball -------------------------------------------------------------------- */

#define FRAME_MS 20
#define TRAIL_MS 100 /* the throw's speed: the finger's way over this long before letting go */
#define HOP_PX 10

static void ball_place(void)
{
    lv_obj_set_pos(g.ball, mg_ball_px(g.ballg.x) - 32, mg_ball_px(g.ballg.y) - 32);
}

/* Kuboli's way for the hops; standing still, the hop under way still lands (no snap) */
static void hop_on(int32_t moved)
{
    const int32_t left = (48 - g.hop_dist % 48) % 48;
    g.hop_dist += moved ? moved : LV_MIN(left, 6);
}

static void kub_place(void)
{
    /* little hops while it runs: up and down along its way */
    const int32_t phase = g.hop_dist % 48;
    const int32_t hop = HOP_PX - LV_ABS(phase - 24) * HOP_PX / 24;
    lv_obj_set_pos(g.kub, mg_ball_px(g.ballg.kx) - KUB_W / 2,
                   mg_ball_px(g.ballg.ky) - KUB_BODY_Y - KUB_S / 2 - hop);
}

static void ball_finish(void)
{
    trace("game ball done %d", g.ballg.throws, 0);
    ui_games_close();
}

static void catch_frame(uint32_t dt);
static void maze_frame(uint32_t dt);

static void frame_cb(lv_timer_t *t)
{
    (void)t;
    uint32_t dt = lv_tick_elaps(g.last_frame);
    g.last_frame = lv_tick_get();
    if (g.catch_on) {
        catch_frame(dt > 100 ? 100 : dt);
        return;
    }
    if (g.maze_on) {
        maze_frame(dt > 100 ? 100 : dt);
        return;
    }
    if (g.dragging || mg_ball_done(&g.ballg)) {
        return; /* the finger holds the ball; or the cheering runs */
    }
    dt = dt > 100 ? 100 : dt; /* a long pause (screen was dark) is no time of flight */
    const mg_ball_phase_t was = g.ballg.phase;
    const int32_t kx = g.ballg.kx, ky = g.ballg.ky;
    mg_ball_step(&g.ballg, dt);
    hop_on(mg_ball_px(LV_ABS(g.ballg.kx - kx) + LV_ABS(g.ballg.ky - ky)));
    if (was == MG_BALL_READY && g.ballg.phase == MG_BALL_NUDGING) {
        trace("game ball nudge", 0, 0);
    }
    if (g.ballg.caught) {
        sound(UI_GAME_SOUND_HIT);
        trace(g.ballg.nudged ? "game ball catch (nudge)" : "game ball catch %d", g.ballg.throws + 1,
              0);
    }
    while (g.throws_shown < g.ballg.throws) {
        lv_obj_set_style_bg_opa(g.dot[g.throws_shown++], LV_OPA_COVER, 0);
        g.rounds_played++;
    }
    ball_place();
    kub_place();
    if (mg_ball_done(&g.ballg)) {
        move(g.kub, set_y, lv_obj_get_y(g.kub), SHOW_Y, HOP_MS); /* a jump for joy */
        sound(UI_GAME_SOUND_DONE);
        after(HOP_MS + 1200, ball_finish);
    }
}

static void trail_add(lv_point_t p)
{
    if (g.trail_n == sizeof(g.trail) / sizeof(g.trail[0])) {
        memmove(&g.trail[0], &g.trail[1], sizeof(g.trail) - sizeof(g.trail[0]));
        g.trail_n--;
    }
    g.trail[g.trail_n].p = p;
    g.trail[g.trail_n].t = lv_tick_get();
    g.trail_n++;
}

static void ball_cb(lv_event_t *e)
{
    const lv_event_code_t code = lv_event_get_code(e);
    if (g.ballg.phase != MG_BALL_READY) {
        g.dragging = false;
        return;
    }
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    if (code == LV_EVENT_PRESSED) {
        g.dragging = true;
        g.trail_n = 0;
        trail_add(p);
    } else if (code == LV_EVENT_PRESSING && g.dragging) {
        trail_add(p);
        /* the ball follows the finger, inside the field */
        g.ballg.x = LV_CLAMP(MG_BALL_X1 + MG_BALL_R, p.x, MG_BALL_X2 - MG_BALL_R) * 16;
        g.ballg.y = LV_CLAMP(MG_BALL_Y1 + MG_BALL_R, p.y, MG_BALL_Y2 - MG_BALL_R) * 16;
        ball_place();
    } else if ((code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) && g.dragging) {
        g.dragging = false;
        trail_add(p);
        /* speed over the last TRAIL_MS before letting go */
        uint8_t i = 0;
        while (i + 1 < g.trail_n && g.trail[g.trail_n - 1].t - g.trail[i].t > TRAIL_MS) {
            i++;
        }
        const uint32_t dt = g.trail[g.trail_n - 1].t - g.trail[i].t;
        const int32_t vx =
            dt ? (g.trail[g.trail_n - 1].p.x - g.trail[i].p.x) * 1000 / (int32_t)dt : 0;
        const int32_t vy =
            dt ? (g.trail[g.trail_n - 1].p.y - g.trail[i].p.y) * 1000 / (int32_t)dt : 0;
        if (mg_ball_throw(&g.ballg, mg_ball_px(g.ballg.x), mg_ball_px(g.ballg.y), vx, vy)) {
            sound(UI_GAME_SOUND_TAP);
            trace("game ball throw %d", g.ballg.throws + 1, 0);
        } else { /* no throw: back home */
            g.ballg.x = MG_BALL_HOME_X * 16;
            g.ballg.y = MG_BALL_HOME_Y * 16;
            ball_place();
        }
        g.last_frame = lv_tick_get();
    }
}

static void ball_start(void)
{
    mg_ball_init(&g.ballg, g.ctx.seed);
    g.ball_on = true;
    for (int i = 0; i < MG_BALL_THROWS; i++) {
        lv_obj_t *d = g.dot[i] = blob(
            g.panel, UI_COLOR_FUN, 240 + (2 * i - 4) * (DOT + 8) / 2 - DOT / 2, DOTS_Y, DOT, DOT);
        lv_obj_set_style_bg_opa(d, LV_OPA_30, 0);
    }
    g.kub = kuboli(g.panel, KUB_S);
    g.ball = lv_image_create(g.panel);
    lv_image_set_src(g.ball, &icon_ball_64);
    lv_obj_set_style_image_recolor(g.ball, lv_color_hex(UI_COLOR_FUN), 0);
    lv_obj_set_style_image_recolor_opa(g.ball, LV_OPA_COVER, 0);
    lv_obj_set_clickable(g.ball, true);
    lv_obj_set_ext_click_area(g.ball, 24); /* easy to grab for small fingers */
    lv_obj_add_event_cb(g.ball, ball_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(g.ball, ball_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(g.ball, ball_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(g.ball, ball_cb, LV_EVENT_PRESS_LOST, NULL);
    ball_place();
    kub_place();
    lv_obj_move_foreground(g.close);
    g.last_frame = lv_tick_get();
    g.frame = lv_timer_create(frame_cb, FRAME_MS, NULL);
    trace("game ball start", 0, 0);
}

/* ---- catching hearts --------------------------------------------------------------------- */

#define TAP_SLOP 16 /* the finger moved less: a tap, more: a swipe */

static bool finger_moved(void)
{
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    return LV_ABS(p.x - g.press_at.x) > TAP_SLOP || LV_ABS(p.y - g.press_at.y) > TAP_SLOP;
}

#define TIME_BAR_W 200
#define CATCH_S (MG_CATCH_KUBOLI_R * 2) /* nearly twice the other games' Kuboli (user) */
#define CATCH_BODY_Y (CATCH_S / 2 + CATCH_S * 3 / 10) /* body top in its wrapper, as KUB_BODY_Y */
#define CATCH_PLAYED_MS 10000 /* without a heart caught, this long counts as played */

static void catch_finish(void)
{
    trace("game catch done %d", g.catchg.caught, 0);
    ui_games_close();
}

static void catch_frame(uint32_t dt)
{
    if (g.catchg.done) {
        return; /* the cheering runs */
    }
    const int32_t kx = g.catchg.kx;
    mg_catch_step(&g.catchg, dt);
    hop_on(mg_ball_px(LV_ABS(g.catchg.kx - kx)));
    for (int i = 0; i < MG_CATCH_HEARTS; i++) {
        const mg_heart_t *h = &g.catchg.heart[i];
        lv_obj_set_hidden(g.heart[i], !h->on);
        if (h->on) {
            lv_obj_set_pos(g.heart[i], mg_ball_px(h->x) - 20, mg_ball_px(h->y) - 20);
        }
    }
    const int32_t phase = g.hop_dist % 48;
    const int32_t hop = HOP_PX - LV_ABS(phase - 24) * HOP_PX / 24;
    lv_obj_set_pos(g.kub, mg_ball_px(g.catchg.kx) - CATCH_S * 3 / 4,
                   MG_CATCH_KUBOLI_Y - CATCH_BODY_Y - CATCH_S / 2 - hop);
    if (g.catchg.caught_now) {
        sound(UI_GAME_SOUND_HIT);
        lv_label_set_text_fmt(g.count, "%u", (unsigned)g.catchg.caught);
        trace("game catch heart %d", g.catchg.caught, 0);
    }
    const uint32_t left =
        g.catchg.elapsed_ms >= MG_CATCH_MS ? 0 : MG_CATCH_MS - g.catchg.elapsed_ms;
    lv_obj_set_width(g.time_bar, LV_MAX(1, (int32_t)(TIME_BAR_W * left / MG_CATCH_MS)));
    if (g.catchg.caught > 0 || g.catchg.elapsed_ms >= CATCH_PLAYED_MS) {
        g.rounds_played = 1;
    }
    if (g.catchg.done) {
        move(g.kub, set_y, lv_obj_get_y(g.kub), lv_obj_get_y(g.kub) - 60, HOP_MS); /* joy */
        sound(UI_GAME_SOUND_DONE);
        after(HOP_MS + 1200, catch_finish);
    }
}

/* the finger anywhere on the screen, the close button too (user, 2026-10-23): a swipe moves
 * Kuboli by its way sideways, so the finger need not cover Kuboli; a tap sends it there */
static void field_cb(lv_event_t *e)
{
    if (!g.catch_on) {
        return;
    }
    const lv_event_code_t code = lv_event_get_code(e);
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    if (code == LV_EVENT_PRESSED) {
        g.press_at = p;
        g.finger_x = p.x;
        g.swiped = false;
        mg_catch_press(&g.catchg);
        return;
    }
    if (code == LV_EVENT_PRESS_LOST) {
        mg_catch_release(&g.catchg, -1);
        return;
    }
    g.swiped |= finger_moved();
    if (g.swiped) {
        mg_catch_drag(&g.catchg, p.x - g.finger_x);
        g.finger_x = p.x;
    }
    if (code == LV_EVENT_RELEASED) {
        mg_catch_release(&g.catchg, g.swiped ? -1 : p.x);
    }
}

static void catch_start(void)
{
    mg_catch_init(&g.catchg, g.ctx.seed);
    g.catch_on = true;
    lv_obj_t *row = lv_obj_create(g.panel); /* hearts caught: a heart and the number */
    lv_obj_remove_style_all(row);
    lv_obj_set_scrollable(row, false);
    lv_obj_set_clickable(row, false);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 6, 0);
    lv_obj_align(row, LV_ALIGN_TOP_MID, 0, 12);
    lv_obj_t *icon = lv_image_create(row);
    lv_image_set_src(icon, &icon_heart_40);
    lv_obj_set_style_image_recolor(icon, lv_color_hex(UI_COLOR_HEART), 0);
    lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
    g.count = lv_label_create(row);
    lv_label_set_text(g.count, "0");
    lv_obj_set_style_text_font(g.count, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(g.count, lv_color_hex(UI_COLOR_HEART), 0);
    g.time_bar = blob(g.panel, UI_COLOR_FUN, 240 - TIME_BAR_W / 2, 56, TIME_BAR_W, 6);
    lv_obj_set_style_radius(g.time_bar, 3, 0);
    /* the hearts behind Kuboli: one that falls past goes behind it, not through it */
    for (int i = 0; i < MG_CATCH_HEARTS; i++) {
        lv_obj_t *h = g.heart[i] = lv_image_create(g.panel);
        lv_image_set_src(h, &icon_heart_40);
        lv_obj_set_style_image_recolor(h, lv_color_hex(UI_COLOR_HEART), 0);
        lv_obj_set_style_image_recolor_opa(h, LV_OPA_COVER, 0);
        lv_obj_set_clickable(h, false);
        lv_obj_set_hidden(h, true);
    }
    g.kub = kuboli(g.panel, CATCH_S);
    lv_obj_add_event_cb(g.panel, field_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(g.panel, field_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(g.panel, field_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(g.panel, field_cb, LV_EVENT_PRESS_LOST, NULL);
    lv_obj_add_event_cb(g.close, field_cb, LV_EVENT_PRESSED, NULL); /* a swipe may start there */
    lv_obj_add_event_cb(g.close, field_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(g.close, field_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(g.close, field_cb, LV_EVENT_PRESS_LOST, NULL);
    catch_frame(0);
    lv_obj_move_foreground(g.close);
    g.last_frame = lv_tick_get();
    g.frame = lv_timer_create(frame_cb, FRAME_MS, NULL);
    trace("game catch start", 0, 0);
}

/* ---- the marble maze (user, 2026-11-08, mockup L2 with three rounds) ---------------------- */

#define MAZE_WALL 6         /* wall thickness, px */
#define MAZE_STONE 0x6B6F8A /* the door's stone arch */
#define MAZE_WOOD 0xB8662A  /* door leaf and chest */
#define MAZE_WOOD_DARK 0x8A4A1C
#define MAZE_LIGHT 0xFFE9A8 /* behind the open door */
#define MAZE_GOLD 0xFFD84A
#define MAZE_OPEN_MS 500  /* the door swings open, the chest's lid goes up */
#define MAZE_NEXT_MS 1500 /* the open goal shown, then the next round */
#define MAZE_HUD_X 10     /* the round's hearts, left of the maze */
#define MAZE_DOTS_X 448   /* the round dots, right of it */

static lv_obj_t *maze_box(lv_obj_t *parent, uint32_t color, int32_t x, int32_t y, int32_t w,
                          int32_t h, int32_t radius)
{
    lv_obj_t *o = blob(parent, color, x, y, w, h);
    lv_obj_set_style_radius(o, radius, 0);
    return o;
}

/* Kuboli's body centre at (x, y) px: the wrapper of kuboli() has its body at (s/4, body_y) */
static void maze_kub_place(void)
{
    const int32_t s = g.maze_s;
    lv_obj_set_pos(g.kub, mg_ball_px(g.maze.x) - s * 3 / 4,
                   mg_ball_px(g.maze.y) - (s / 2 + s * 3 / 10) - s / 2);
}

/* The goal on the bottom right field: a door in a stone arch (rounds 1 and 2), a treasure chest
 * in the last round (user: no star, it could be mixed up with the daily stars). Its parts are
 * cut by its box, which gives the arch its straight lower end. */
static void maze_goal(int32_t x, int32_t y, int32_t c)
{
    lv_obj_t *box = g.maze_goal = lv_obj_create(g.maze_field);
    lv_obj_remove_style_all(box);
    lv_obj_set_scrollable(box, false);
    lv_obj_set_clickable(box, false);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, c, c - c / 10);
    const bool chest = g.maze.round == MG_MAZE_ROUNDS - 1;
    if (!chest) {
        const int32_t w = c * 66 / 100, t = LV_MAX(3, c / 14), top = c / 10;
        /* the arch: rounded shapes taller than the box, which cuts off their lower ends */
        ui_mark_free(maze_box(box, MAZE_STONE, (c - w) / 2, top, w, c + w, w / 2), true);
        g.maze_light = maze_box(box, MAZE_LIGHT, (c - w) / 2 + t, top + t, w - 2 * t, c + w, w / 2);
        g.maze_leaf = maze_box(box, MAZE_WOOD, (c - w) / 2 + t, top + t, w - 2 * t, c + w, w / 2);
        ui_mark_free(g.maze_light, true);
        ui_mark_free(g.maze_leaf, true);
        g.maze_lock = maze_box(g.maze_leaf, UI_COLOR_HEART, (w - 2 * t) * 62 / 100, c * 38 / 100,
                               LV_MAX(5, c / 9), LV_MAX(5, c / 9), LV_RADIUS_CIRCLE);
        g.maze_leaf_w = w - 2 * t;
        return;
    }
    const int32_t w = c * 72 / 100, h = c * 40 / 100, bx = (c - w) / 2, by = c * 78 / 100 - h;
    g.maze_gold = maze_box(box, MAZE_GOLD, bx + w / 10, by - h / 5, w * 8 / 10, h / 2, h / 4);
    lv_obj_set_hidden(g.maze_gold, true);
    maze_box(box, MAZE_WOOD, bx, by, w, h, LV_MAX(3, c / 16));
    maze_box(box, MAZE_WOOD_DARK, bx, by, w, LV_MAX(3, h / 6), 0);
    g.maze_leaf =
        maze_box(box, MAZE_WOOD, bx, by - h * 6 / 10, w, h * 8 / 10, h * 4 / 10); /* lid */
    g.maze_lock = maze_box(box, UI_COLOR_HEART, c / 2 - LV_MAX(6, c / 8) / 2, by + h / 3,
                           LV_MAX(6, c / 8), LV_MAX(6, c / 8), LV_RADIUS_CIRCLE);
}

static void maze_leaf_w(void *o, int32_t v)
{
    lv_obj_set_width(o, v);
}

static void maze_lid_y(void *o, int32_t v)
{
    lv_obj_set_y(o, v);
}

/* all hearts collected: the door swings open (narrower towards its hinge on the left, the light
 * behind it), or the chest's lid goes up and the gold shows */
static void maze_goal_open(void)
{
    g.maze_open = true;
    lv_obj_set_hidden(g.maze_lock, true);
    const int32_t c = mg_maze_cell(&g.maze);
    if (g.maze.round == MG_MAZE_ROUNDS - 1) {
        lv_obj_set_hidden(g.maze_gold, false);
        lv_obj_set_style_bg_color(g.maze_leaf, lv_color_hex(MAZE_WOOD_DARK), 0); /* its inside */
        const int32_t y = lv_obj_get_y(g.maze_leaf);
        move(g.maze_leaf, maze_lid_y, y, LV_MAX(0, y - c / 8), MAZE_OPEN_MS);
        return;
    }
    move(g.maze_leaf, maze_leaf_w, g.maze_leaf_w, LV_MAX(4, g.maze_leaf_w / 5), MAZE_OPEN_MS);
}

/* a round's field: the walls, its hearts, the goal, Kuboli on the start */
static void maze_round_begin(void)
{
    if (g.maze_field) {
        lv_obj_delete(g.maze_field);
    }
    g.maze_open = false;
    const int32_t c = mg_maze_cell(&g.maze), n = g.maze.n, x0 = MG_MAZE_X1, y0 = MG_MAZE_Y1;
    lv_obj_t *f = g.maze_field = lv_obj_create(g.panel);
    lv_obj_remove_style_all(f);
    lv_obj_set_scrollable(f, false);
    lv_obj_set_clickable(f, false);
    lv_obj_set_size(f, LV_PCT(100), LV_PCT(100));
    maze_box(f, UI_COLOR_PANEL, x0 - 8, y0 - 8, MG_MAZE_SIZE + 16, MG_MAZE_SIZE + 16, 18);
    maze_goal(x0 + (n - 1) * c, y0 + (n - 1) * c, c);
    const int32_t t = MAZE_WALL, wc = UI_COLOR_FUN;
    maze_box(f, wc, x0 - t / 2, y0 - t / 2, n * c + t, t, t / 2); /* the border */
    maze_box(f, wc, x0 - t / 2, y0 + n * c - t / 2, n * c + t, t, t / 2);
    maze_box(f, wc, x0 - t / 2, y0 - t / 2, t, n * c + t, t / 2);
    maze_box(f, wc, x0 + n * c - t / 2, y0 - t / 2, t, n * c + t, t / 2);
    for (int y = 0; y < n; y++) {
        for (int x = 0; x < n; x++) {
            if (x < n - 1 && !mg_maze_open(&g.maze, x, y, 1, 0)) {
                maze_box(f, wc, x0 + (x + 1) * c - t / 2, y0 + y * c - t / 2, t, c + t, t / 2);
            }
            if (y < n - 1 && !mg_maze_open(&g.maze, x, y, 0, 1)) {
                maze_box(f, wc, x0 + x * c - t / 2, y0 + (y + 1) * c - t / 2, c + t, t, t / 2);
            }
        }
    }
    for (int i = 0; i < MG_MAZE_ROUNDS; i++) { /* in the maze, and the round's ones on the left */
        g.maze_heart[i] = NULL;
        lv_obj_set_hidden(g.maze_hud[i], i >= g.maze.hearts);
        lv_obj_set_style_image_opa(g.maze_hud[i], LV_OPA_40, 0);
        if (i < g.maze.hearts) {
            lv_obj_t *h = g.maze_heart[i] = lv_image_create(f);
            lv_image_set_src(h, &icon_heart_40);
            lv_obj_set_style_image_recolor(h, lv_color_hex(UI_COLOR_HEART), 0);
            lv_obj_set_style_image_recolor_opa(h, LV_OPA_COVER, 0);
            lv_obj_set_clickable(h, false);
            lv_obj_set_pos(h, x0 + g.maze.heart_x[i] * c + c / 2 - 20,
                           y0 + g.maze.heart_y[i] * c + c / 2 - 20);
        }
    }
    for (int i = 0; i < MG_MAZE_ROUNDS; i++) {
        lv_obj_set_style_bg_opa(g.maze_dot[i], i <= g.maze.round ? LV_OPA_COVER : LV_OPA_30, 0);
    }
    g.maze_s = c * 2 * MG_MAZE_R_PERMILLE / 1000; /* the body as wide as Kuboli in the rules */
    g.kub = kuboli(f, g.maze_s);
    maze_kub_place();
    lv_obj_move_foreground(g.close);
    trace("game maze round %d begin", g.maze.round + 1, 0);
}

static void maze_finish(void)
{
    trace("game maze done %d", g.rounds_played, 0);
    ui_games_close();
}

static void maze_next(void)
{
    if (mg_maze_next(&g.maze)) {
        maze_round_begin();
        return;
    }
    move(g.kub, set_y, lv_obj_get_y(g.kub), lv_obj_get_y(g.kub) - 40, HOP_MS); /* joy */
    sound(UI_GAME_SOUND_DONE);
    after(HOP_MS + 1200, maze_finish);
}

static void maze_frame(uint32_t dt)
{
    if (g.maze.round_won || mg_maze_done(&g.maze)) {
        return; /* the goal opens, the next round follows */
    }
    mg_maze_step(&g.maze, dt);
    maze_kub_place();
    if (g.maze.collected_now) {
        for (int i = 0; i < g.maze.hearts; i++) {
            const bool on = g.maze.heart_on & (1u << i);
            lv_obj_set_hidden(g.maze_heart[i], !on);
        }
        const int got = g.maze.hearts - mg_maze_hearts_left(&g.maze);
        for (int i = 0; i < got; i++) {
            lv_obj_set_style_image_opa(g.maze_hud[i], LV_OPA_COVER, 0);
        }
        sound(UI_GAME_SOUND_HIT);
        trace("game maze heart %d", got, 0);
        if (mg_maze_hearts_left(&g.maze) == 0) {
            maze_goal_open();
        }
    }
    if (g.maze.round_won) {
        /* a hop for joy, up out of the goal: the open door or chest shows below it */
        const int32_t c = mg_maze_cell(&g.maze);
        move(g.kub, set_y, lv_obj_get_y(g.kub), lv_obj_get_y(g.kub) - c * 45 / 100, HOP_MS);
        g.rounds_played++;
        sound(UI_GAME_SOUND_HIT);
        trace("game maze round %d won", g.maze.round + 1, 0);
        after(MAZE_NEXT_MS, maze_next);
    }
}

static void maze_start(void)
{
    mg_maze_init(&g.maze, g.ctx.seed);
    g.maze_on = true;
    g.maze_tilt_base_set = false;
    for (int i = 0; i < MG_MAZE_ROUNDS; i++) {
        lv_obj_t *h = g.maze_hud[i] = lv_image_create(g.panel);
        lv_image_set_src(h, &icon_heart_40);
        lv_obj_set_style_image_recolor(h, lv_color_hex(UI_COLOR_HEART), 0);
        lv_obj_set_style_image_recolor_opa(h, LV_OPA_COVER, 0);
        lv_obj_set_clickable(h, false);
        lv_obj_set_pos(h, MAZE_HUD_X, 240 - 70 + i * 50);
        g.maze_dot[i] = maze_box(g.panel, UI_COLOR_ENERGY, MAZE_DOTS_X, 240 - 40 + i * 30 - DOT / 2,
                                 DOT, DOT, LV_RADIUS_CIRCLE);
    }
    maze_round_begin();
    g.last_frame = lv_tick_get();
    g.frame = lv_timer_create(frame_cb, FRAME_MS, NULL);
    trace("game maze start", 0, 0);
}

/* ---- memory (user, 2026-11-08, mockup M1) ---------------------------------------------------- */

#define MEM_X1 40 /* the cards' area, under the round dots, above the close button */
#define MEM_Y1 48
#define MEM_W 400
#define MEM_H 322
#define MEM_GAP 14
#define MEM_TURN_MS 160  /* half a turn: narrowing, then the other side widening */
#define MEM_SHOW_MS 1100 /* two different cards shown, then they turn back */
#define MEM_NEXT_MS 1500 /* all pairs found, then the next round */
#define MEM_BACK 0x3A2F6B
#define MEM_BACK_LINE 0x6B5BB8
#define MEM_GOLD 0xFFD84A

enum { MOTIF_WITCH, MOTIF_SANTA, MOTIF_BUNNY, MOTIF_PARTY, MOTIF_BLUE, MOTIF_GREEN };

static int32_t mem_card_size(void)
{
    const int32_t cols = g.mem.cols, rows = g.mem.rows;
    return LV_MIN((MEM_W - (cols - 1) * MEM_GAP) / cols, (MEM_H - (rows - 1) * MEM_GAP) / rows);
}

/* the top left corner of card i */
static lv_point_t mem_card_at(int i)
{
    const int32_t s = mem_card_size(), cols = g.mem.cols, rows = g.mem.rows;
    const int32_t w = cols * s + (cols - 1) * MEM_GAP, h = rows * s + (rows - 1) * MEM_GAP;
    return (lv_point_t){MEM_X1 + (MEM_W - w) / 2 + (i % cols) * (s + MEM_GAP),
                        MEM_Y1 + (MEM_H - h) / 2 + (i / cols) * (s + MEM_GAP)};
}

static void fill_rect(lv_layer_t *l, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t c,
                      int32_t radius)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(c);
    d.radius = radius;
    const lv_area_t a = {x1, y1, x2, y2};
    lv_draw_rect(l, &d, &a);
}

static void fill_tri(lv_layer_t *l, int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t cx,
                     int32_t cy, uint32_t c)
{
    lv_draw_triangle_dsc_t d;
    lv_draw_triangle_dsc_init(&d);
    d.color = lv_color_hex(c);
    d.p[0] = (lv_point_precise_t){ax, ay};
    d.p[1] = (lv_point_precise_t){bx, by};
    d.p[2] = (lv_point_precise_t){cx, cy};
    lv_draw_triangle(l, &d);
}

/* Kuboli in a costume, in the box (x, y, w x w) squeezed to the card's current width: the card
 * turning narrows it like a coin. Numbers are permille of the box, as in the mockup. */
static void mem_draw_motif(lv_layer_t *l, int32_t x, int32_t y, int32_t w, int32_t h, uint8_t m)
{
#define PX(v) (x + w * (v) / 1000)
#define PY(v) (y + h * (v) / 1000)
    static const uint32_t k_body[3][2] = {
        {UI_COLOR_BODY_TOP, UI_COLOR_BODY_BOTTOM}, {0x9AD8FF, 0x4A9CFF}, {0xB6F08A, 0x4FC46B}};
    const int body = m == MOTIF_BLUE ? 1 : m == MOTIF_GREEN ? 2 : 0;
    if (m == MOTIF_BUNNY) { /* the ears behind the head */
        for (int i = 0; i < 2; i++) {
            const int32_t cx = i ? 620 : 380;
            fill_rect(l, PX(cx - 70), PY(30), PX(cx + 70), PY(400), 0xFFFFFF, w);
            fill_rect(l, PX(cx - 35), PY(70), PX(cx + 35), PY(330), 0xFFB3C7, w);
        }
    }
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(k_body[body][0]);
    d.bg_grad.dir = LV_GRAD_DIR_VER;
    d.bg_grad.stops[0].color = lv_color_hex(k_body[body][0]);
    d.bg_grad.stops[1].color = lv_color_hex(k_body[body][1]);
    d.bg_grad.stops[0].opa = LV_OPA_COVER; /* a stop's opacity is 0 unless set */
    d.bg_grad.stops[1].opa = LV_OPA_COVER;
    d.bg_grad.stops[1].frac = 255;
    d.bg_grad.stops_count = 2;
    d.radius = w * 160 / 1000;
    const lv_area_t b = {PX(220), PY(380), PX(780), PY(940)};
    lv_draw_rect(l, &d, &b);
    for (int i = 0; i < 2; i++) { /* eyes with their shine, a smile */
        const int32_t ex = i ? 600 : 400;
        fill_rect(l, PX(ex - 45), PY(560), PX(ex + 45), PY(680), UI_COLOR_FACE, w);
        fill_rect(l, PX(ex - 5), PY(578), PX(ex + 25), PY(608), 0xFFFFFF, w);
    }
    lv_draw_arc_dsc_t a;
    lv_draw_arc_dsc_init(&a);
    a.color = lv_color_hex(UI_COLOR_FACE);
    a.width = LV_MAX(2, h * 30 / 1000);
    a.rounded = 1;
    a.center = (lv_point_t){PX(500), PY(700)};
    a.radius = (uint16_t)LV_MAX(3, h * 80 / 1000);
    a.start_angle = 30;
    a.end_angle = 150;
    lv_draw_arc(l, &a);
    switch (m) {
    case MOTIF_WITCH: /* a black witch hat with a purple band */
        fill_tri(l, PX(300), PY(420), PX(520), PY(40), PX(700), PY(420), 0x2B2140);
        fill_rect(l, PX(220), PY(380), PX(780), PY(450), 0x2B2140, h * 30 / 1000);
        fill_rect(l, PX(340), PY(340), PX(660), PY(390), 0xA46BFF, 0);
        break;
    case MOTIF_SANTA: /* a red Santa hat, white trim and bobble */
        fill_tri(l, PX(260), PY(420), PX(740), PY(420), PX(740), PY(160), 0xE53935);
        fill_rect(l, PX(220), PY(370), PX(780), PY(460), 0xFFFFFF, h * 45 / 1000);
        fill_rect(l, PX(700), PY(100), PX(820), PY(220), 0xFFFFFF, w);
        break;
    case MOTIF_BUNNY:
        fill_rect(l, PX(260), PY(360), PX(740), PY(410), UI_COLOR_HEART, h * 25 / 1000);
        break;
    case MOTIF_PARTY: /* a pink party hat with yellow stripes and a bobble */
        fill_tri(l, PX(360), PY(400), PX(500), PY(60), PX(640), PY(400), UI_COLOR_HEART);
        fill_rect(l, PX(420), PY(280), PX(580), PY(310), MEM_GOLD, 0);
        fill_rect(l, PX(455), PY(180), PX(545), PY(205), MEM_GOLD, 0);
        fill_rect(l, PX(460), PY(30), PX(540), PY(110), MEM_GOLD, w);
        break;
    default:
        break;
    }
#undef PX
#undef PY
}

/* the card's picture: its back (dots), or Kuboli in its costume */
static void mem_card_draw(lv_event_t *e)
{
    lv_obj_t *o = lv_event_get_target_obj(e);
    const int i = (int)(uintptr_t)lv_obj_get_user_data(o);
    lv_area_t c;
    lv_obj_get_coords(o, &c);
    const int32_t w = lv_area_get_width(&c), h = lv_area_get_height(&c);
    if (w < 6) {
        return;
    }
    lv_layer_t *l = lv_event_get_layer(e);
    if (!g.mem_face[i]) {
        const int32_t cx = (c.x1 + c.x2) / 2, cy = (c.y1 + c.y2) / 2, r = LV_MIN(w, h) / 5;
        fill_rect(l, cx - r * w / h, cy - r, cx + r * w / h, cy + r, MEM_BACK_LINE,
                  LV_RADIUS_CIRCLE);
        fill_rect(l, cx - r * w / (2 * h), cy - r / 2, cx + r * w / (2 * h), cy + r / 2, MEM_BACK,
                  LV_RADIUS_CIRCLE);
        return;
    }
    const int32_t m = LV_MIN(w, h) / 12;
    mem_draw_motif(l, c.x1 + m, c.y1 + m, w - 2 * m, h - 2 * m, g.mem.motif[i]);
}

static void mem_card_style(int i)
{
    lv_obj_t *o = g.mem_card[i];
    const bool face = g.mem_face[i], found = g.mem.card[i] == MG_CARD_MATCHED;
    lv_obj_set_style_bg_color(o, lv_color_hex(face ? UI_COLOR_PANEL : MEM_BACK), 0);
    lv_obj_set_style_border_color(o,
                                  lv_color_hex(found  ? MEM_GOLD
                                               : face ? UI_COLOR_FUN
                                                      : MEM_BACK_LINE),
                                  0);
}

static void mem_set_w(void *o, int32_t v)
{
    const int i = (int)(uintptr_t)lv_obj_get_user_data(o);
    const lv_point_t at = mem_card_at(i);
    const int32_t s = mem_card_size();
    lv_obj_set_width(o, LV_MAX(1, v));
    lv_obj_set_x(o, at.x + (s - v) / 2);
}

static void mem_turned_half(lv_anim_t *a)
{
    lv_obj_t *o = a->var;
    const int i = (int)(uintptr_t)lv_obj_get_user_data(o);
    g.mem_face[i] = !g.mem_face[i];
    mem_card_style(i);
    lv_anim_t b;
    lv_anim_init(&b);
    lv_anim_set_var(&b, o);
    lv_anim_set_exec_cb(&b, mem_set_w);
    lv_anim_set_values(&b, 1, mem_card_size());
    lv_anim_set_duration(&b, MEM_TURN_MS);
    lv_anim_set_path_cb(&b, lv_anim_path_ease_out);
    lv_anim_start(&b);
}

/* turns card i over (narrowing to its edge, the other side widening) */
static void mem_turn(int i)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, g.mem_card[i]);
    lv_anim_set_exec_cb(&a, mem_set_w);
    lv_anim_set_values(&a, mem_card_size(), 1);
    lv_anim_set_duration(&a, MEM_TURN_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_set_completed_cb(&a, mem_turned_half);
    lv_anim_start(&a);
}

static void mem_round_begin(void);

static void mem_finish(void)
{
    trace("game memory done %d", g.rounds_played, 0);
    ui_games_close();
}

static void mem_next(void)
{
    if (mg_memory_next(&g.mem)) {
        mem_round_begin();
        return;
    }
    sound(UI_GAME_SOUND_DONE);
    after(1200, mem_finish);
}

static void mem_cover(void)
{
    const int a = g.mem.first, b = g.mem.second;
    mg_memory_cover(&g.mem);
    if (a >= 0 && b >= 0) {
        mem_turn(a);
        mem_turn(b);
    }
}

static void mem_card_cb(lv_event_t *e)
{
    const int i = (int)(uintptr_t)lv_obj_get_user_data(lv_event_get_target_obj(e));
    const mg_memory_result_t r = mg_memory_tap(&g.mem, i);
    if (r == MG_MEMORY_INVALID) {
        return;
    }
    mem_turn(i);
    sound(UI_GAME_SOUND_TAP);
    if (r == MG_MEMORY_MATCH) {
        for (int k = 0; k < g.mem.pairs * 2; k++) {
            mem_card_style(k); /* the pair's gold edge (the second card gets it as it turns) */
        }
        sound(UI_GAME_SOUND_HIT);
        trace("game memory pair %d", g.mem.found, 0);
        if (g.mem.round_won) {
            g.rounds_played++;
            trace("game memory round %d won", g.mem.round + 1, 0);
            after(MEM_NEXT_MS, mem_next);
        }
    } else if (r == MG_MEMORY_MISMATCH) {
        sound(UI_GAME_SOUND_MISS);
        trace("game memory miss", 0, 0);
        after(MEM_SHOW_MS, mem_cover);
    }
}

/* a round's cards, face down, and the round dots */
static void mem_round_begin(void)
{
    if (g.mem_field) {
        lv_obj_delete(g.mem_field);
    }
    lv_obj_t *f = g.mem_field = lv_obj_create(g.panel);
    lv_obj_remove_style_all(f);
    lv_obj_set_scrollable(f, false);
    lv_obj_set_clickable(f, false);
    lv_obj_set_size(f, LV_PCT(100), LV_PCT(100));
    const int32_t s = mem_card_size();
    memset(g.mem_card, 0, sizeof(g.mem_card));
    memset(g.mem_face, 0, sizeof(g.mem_face));
    for (int i = 0; i < g.mem.pairs * 2; i++) {
        lv_obj_t *c = g.mem_card[i] = lv_button_create(f);
        lv_obj_remove_style_all(c);
        lv_obj_set_scrollable(c, false);
        const lv_point_t at = mem_card_at(i);
        lv_obj_set_pos(c, at.x, at.y);
        lv_obj_set_size(c, s, s);
        lv_obj_set_style_radius(c, s / 7, 0);
        lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(c, 3, 0);
        lv_obj_set_user_data(c, (void *)(uintptr_t)i);
        lv_obj_add_event_cb(c, mem_card_draw, LV_EVENT_DRAW_MAIN_END, NULL);
        lv_obj_add_event_cb(c, mem_card_cb, LV_EVENT_CLICKED, NULL);
        mem_card_style(i);
    }
    for (int i = 0; i < MG_MEMORY_ROUNDS; i++) {
        lv_obj_set_style_bg_opa(g.mem_dot[i], i <= g.mem.round ? LV_OPA_COVER : LV_OPA_30, 0);
    }
    lv_obj_move_foreground(g.close);
    trace("game memory round %d begin", g.mem.round + 1, 0);
}

static void memory_start(void)
{
    mg_memory_init(&g.mem, g.ctx.seed);
    g.mem_on = true;
    for (int i = 0; i < MG_MEMORY_ROUNDS; i++) {
        g.mem_dot[i] =
            blob(g.panel, UI_COLOR_ENERGY, 240 - 30 + i * 30 - DOT / 2, DOTS_Y - DOT / 2, DOT, DOT);
        lv_obj_set_style_radius(g.mem_dot[i], LV_RADIUS_CIRCLE, 0);
    }
    mem_round_begin();
    trace("game memory start", 0, 0);
}

/* up and down: the angle the device is tilted by from how it was held when the maze began,
 * full speed at MAZE_TILT_FULL_DEG either way (user, 2026-11-08: measured in mg along the screen,
 * rolling down needed it held too far down when it started tilted towards the child, and past
 * upright the value fell again and Kuboli stopped) */
#define MAZE_TILT_FULL_DEG 45

bool ui_games_tilt(int32_t lateral_mg, int32_t vertical_mg, int32_t z_mg)
{
    if (g.maze_on) {
        const int32_t pitch = (int32_t)(atan2f((float)vertical_mg, (float)z_mg) * 1800.0f /
                                        3.14159265f); /* tenths of a degree */
        if (!g.maze_tilt_base_set) {
            g.maze_tilt_base = pitch;
            g.maze_tilt_base_set = true;
        }
        int32_t d = pitch - g.maze_tilt_base;
        d = d > 1800 ? d - 3600 : d < -1800 ? d + 3600 : d;
        const int32_t v = LV_CLAMP(-1000, d * 100 / MAZE_TILT_FULL_DEG, 1000);
        mg_maze_tilt(&g.maze, lateral_mg, v);
        return LV_ABS(lateral_mg) > 120 || LV_ABS(v) > 120;
    }
    if (!g.catch_on) {
        return false;
    }
    mg_catch_tilt(&g.catchg, lateral_mg);
    /* steering only while it moves Kuboli: lying on its side, Kuboli sticks to the edge and
     * the screen may go dark as usual (random test, 2026-10-22) */
    const bool moved = g.catchg.kx != g.tilt_kx;
    g.tilt_kx = g.catchg.kx;
    return moved && (lateral_mg > 120 || lateral_mg < -120);
}

/* ---- chooser ------------------------------------------------------------------------------ */

static void tile_catch_cb(lv_event_t *e)
{
    (void)e;
    sound(UI_GAME_SOUND_TAP);
    lv_obj_delete(g.chooser);
    g.chooser = NULL;
    g.tile_hide = g.tile_ball = g.tile_catch = g.tile_maze = g.tile_memory = NULL;
    catch_start();
}

static void tile_ball_cb(lv_event_t *e)
{
    (void)e;
    sound(UI_GAME_SOUND_TAP);
    lv_obj_delete(g.chooser);
    g.chooser = NULL;
    g.tile_hide = g.tile_ball = g.tile_catch = g.tile_maze = g.tile_memory = NULL;
    ball_start();
}

static void tile_hide_cb(lv_event_t *e)
{
    (void)e;
    sound(UI_GAME_SOUND_TAP);
    lv_obj_delete(g.chooser);
    g.chooser = NULL;
    g.tile_hide = g.tile_ball = g.tile_catch = g.tile_maze = g.tile_memory = NULL;
    hide_start();
}

static void tile_maze_cb(lv_event_t *e)
{
    (void)e;
    sound(UI_GAME_SOUND_TAP);
    lv_obj_delete(g.chooser);
    g.chooser = NULL;
    g.tile_hide = g.tile_ball = g.tile_catch = g.tile_maze = g.tile_memory = NULL;
    maze_start();
}

static void tile_memory_cb(lv_event_t *e)
{
    (void)e;
    sound(UI_GAME_SOUND_TAP);
    lv_obj_delete(g.chooser);
    g.chooser = NULL;
    g.tile_hide = g.tile_ball = g.tile_catch = g.tile_maze = g.tile_memory = NULL;
    memory_start();
}

static void close_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
        lv_indev_get_point(lv_indev_active(), &g.press_at);
        return;
    }
    if (finger_moved()) {
        return; /* a swipe over the close button (catching hearts) does not end the game */
    }
    ui_games_close();
}

void ui_games_open(const ui_games_ctx_t *ctx)
{
    if (g.panel) {
        return;
    }
    memset(&g, 0, sizeof(g));
    g.ctx = *ctx;
    g.panel = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(g.panel);
    lv_obj_set_scrollable(g.panel, false);
    lv_obj_set_size(g.panel, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(g.panel, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_opa(g.panel, LV_OPA_COVER, 0);

    g.chooser = lv_obj_create(g.panel);
    lv_obj_remove_style_all(g.chooser);
    lv_obj_set_scrollable(g.chooser, false);
    lv_obj_set_size(g.chooser, LV_PCT(100), LV_PCT(100));
    lv_obj_t *t = g.tile_hide = round_button(g.chooser, TILE);
    lv_obj_align(t, LV_ALIGN_TOP_MID, -(TILE + 18), TILES_Y1);
    lv_obj_add_event_cb(t, tile_hide_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *mini = kuboli(t, 46); /* peeks out of a bush */
    lv_obj_set_pos(mini, (TILE - 8 - 69) / 2, 0);
    lv_obj_t *b = bush(t, 96);
    lv_obj_set_pos(b, (TILE - 8 - 96) / 2, TILE - 8 - 76);
    lv_obj_set_clickable(mini, false);
    lv_obj_set_clickable(b, false);
    t = g.tile_ball = round_button(g.chooser, TILE); /* Kuboli and its ball */
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, TILES_Y1);
    lv_obj_add_event_cb(t, tile_ball_cb, LV_EVENT_CLICKED, NULL);
    mini = kuboli(t, 46);
    lv_obj_set_pos(mini, 4, 24);
    lv_obj_set_clickable(mini, false);
    lv_obj_t *ball = lv_image_create(t);
    lv_image_set_src(ball, &icon_ball_40);
    lv_obj_set_style_image_recolor(ball, lv_color_hex(UI_COLOR_FUN), 0);
    lv_obj_set_style_image_recolor_opa(ball, LV_OPA_COVER, 0);
    lv_obj_set_pos(ball, TILE - 8 - 40 - 8, TILE - 8 - 40 - 10);
    t = g.tile_catch = round_button(g.chooser, TILE); /* a heart falls onto Kuboli */
    lv_obj_align(t, LV_ALIGN_TOP_MID, TILE + 18, TILES_Y1);
    lv_obj_add_event_cb(t, tile_catch_cb, LV_EVENT_CLICKED, NULL);
    mini = kuboli(t, 46);
    lv_obj_set_pos(mini, (TILE - 8 - 69) / 2, 34);
    lv_obj_set_clickable(mini, false);
    lv_obj_t *heart = lv_image_create(t);
    lv_image_set_src(heart, &icon_heart_40);
    lv_obj_set_style_image_recolor(heart, lv_color_hex(UI_COLOR_HEART), 0);
    lv_obj_set_style_image_recolor_opa(heart, LV_OPA_COVER, 0);
    lv_obj_set_pos(heart, (TILE - 8 - 40) / 2, 4);
    t = g.tile_maze = round_button(g.chooser, TILE); /* a little maze with Kuboli and a door */
    lv_obj_align(t, LV_ALIGN_TOP_MID, -(TILE + 18) / 2, TILES_Y2);
    lv_obj_add_event_cb(t, tile_maze_cb, LV_EVENT_CLICKED, NULL);
    static const int16_t k_wall[][4] = {{14, 14, 96, 5},  {14, 14, 5, 96}, {14, 105, 96, 5},
                                        {105, 14, 5, 96}, {46, 14, 5, 60}, {78, 46, 5, 64},
                                        {14, 74, 32, 5}};
    for (size_t i = 0; i < sizeof(k_wall) / sizeof(k_wall[0]); i++) {
        lv_obj_t *w =
            maze_box(t, UI_COLOR_FUN, k_wall[i][0], k_wall[i][1], k_wall[i][2], k_wall[i][3], 2);
        lv_obj_set_clickable(w, false);
    }
    mini = kuboli(t, 22);
    lv_obj_set_pos(mini, 18, 10);
    lv_obj_set_clickable(mini, false);
    lv_obj_t *door = maze_box(t, MAZE_WOOD, 86, 78, 16, 24, 8);
    lv_obj_set_clickable(door, false);
    t = g.tile_memory = round_button(g.chooser, TILE); /* two cards: one face down, one up */
    lv_obj_align(t, LV_ALIGN_TOP_MID, (TILE + 18) / 2, TILES_Y2);
    lv_obj_add_event_cb(t, tile_memory_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *back = maze_box(t, MEM_BACK, 10, 22, 50, 70, 8);
    lv_obj_set_style_border_width(back, 3, 0);
    lv_obj_set_style_border_color(back, lv_color_hex(MEM_BACK_LINE), 0);
    lv_obj_set_clickable(back, false);
    lv_obj_t *front = maze_box(t, UI_COLOR_PANEL, 64, 22, 50, 70, 8);
    lv_obj_set_style_border_width(front, 3, 0);
    lv_obj_set_style_border_color(front, lv_color_hex(MEM_GOLD), 0);
    lv_obj_set_clickable(front, false);
    mini = kuboli(front, 28);
    lv_obj_set_pos(mini, 1, 2);
    lv_obj_set_clickable(mini, false);

    g.close = round_button(g.panel, 72);
    lv_obj_align(g.close, LV_ALIGN_BOTTOM_MID, 0, -26);
    lv_obj_add_event_cb(g.close, close_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(g.close, close_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *x = lv_label_create(g.close);
    lv_label_set_text(x, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_font(x, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(x, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(x);
    trace("game chooser", 0, 0);
}

bool ui_games_is_open(void)
{
    return g.panel != NULL;
}

bool ui_games_playing(void)
{
    return g.panel != NULL && (g.hide_on || g.ball_on || g.catch_on || g.maze_on || g.mem_on);
}

void ui_games_close(void)
{
    if (!g.panel) {
        return;
    }
    if (g.step) {
        lv_timer_delete(g.step);
        g.step = NULL;
    }
    if (g.hint) {
        lv_timer_delete(g.hint);
        g.hint = NULL;
    }
    if (g.frame) {
        lv_timer_delete(g.frame);
        g.frame = NULL;
    }
    lv_obj_delete(g.panel); /* its animations go with it */
    g.panel = NULL;
    const bool played = g.rounds_played > 0;
    trace(played ? "game closed, played %d" : "game closed, not played", g.rounds_played, 0);
    void (*done)(bool) = g.ctx.done;
    memset(&g, 0, sizeof(g));
    if (done) {
        done(played);
    }
}

static lv_point_t centre(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    return (lv_point_t){(a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2};
}

void ui_games_debug(ui_games_debug_t *d)
{
    *d = (ui_games_debug_t){.open = g.panel != NULL};
    if (!g.panel) {
        return;
    }
    d->chooser = g.chooser != NULL;
    d->close = centre(g.close);
    if (g.tile_hide) {
        d->tile_hide = centre(g.tile_hide);
    }
    if (g.tile_ball) {
        d->tile_ball = centre(g.tile_ball);
    }
    if (g.tile_catch) {
        d->tile_catch = centre(g.tile_catch);
    }
    if (g.tile_maze) {
        d->tile_maze = centre(g.tile_maze);
    }
    if (g.tile_memory) {
        d->tile_memory = centre(g.tile_memory);
    }
    d->memory = g.mem_on;
    if (g.mem_on) {
        d->round = g.mem.round;
    }
    if (g.kub) {
        d->kub_drawn = centre(g.kub);
        d->kub_stage = g.ctx.stage;
        d->kub_size = g.catch_on ? CATCH_S : g.maze_on ? g.maze_s : KUB_S;
        d->kub_theme = g.ctx.theme;
        d->kub_color = g.ctx.color;
    }
    d->catching = g.catch_on;
    d->maze = g.maze_on;
    if (g.maze_on) {
        d->kub_pos = (lv_point_t){mg_ball_px(g.maze.x), mg_ball_px(g.maze.y)};
        d->round = g.maze.round;
        d->maze_goal_open = g.maze_open;
    }
    if (g.catch_on) {
        d->kub_pos = (lv_point_t){mg_ball_px(g.catchg.kx), MG_CATCH_KUBOLI_Y};
        d->caught = g.catchg.caught;
        d->spawned = g.catchg.spawned;
        int32_t best_y = -1;
        d->heart_x = -1;
        for (int i = 0; i < MG_CATCH_HEARTS; i++) {
            if (g.catchg.heart[i].on && g.catchg.heart[i].y > best_y) {
                best_y = g.catchg.heart[i].y;
                d->heart_x = mg_ball_px(g.catchg.heart[i].x);
            }
        }
    }
    d->ball = g.ball_on;
    if (g.ball_on) {
        d->ball_ready = g.ballg.phase == MG_BALL_READY && !g.dragging;
        d->ball_pos = centre(g.ball);
        d->kub_pos = (lv_point_t){mg_ball_px(g.ballg.kx), mg_ball_px(g.ballg.ky)};
        d->throws = g.ballg.throws;
    }
    d->hide = g.hide_on;
    if (g.hide_on) {
        d->waiting = g.can_tap;
        d->round = g.hide.round;
        d->hits = g.hide.hits;
        d->kuboli_place = mg_hide_kuboli_place(&g.hide);
        for (uint8_t p = 0; p < MG_HIDE_BUSHES; p++) {
            d->bush[p] = centre(g.bush[g.hide.bush_at[p]]);
        }
    }
}

void ui_games_debug_kuboli_shown(bool on)
{
    if (g.kub) {
        lv_obj_set_hidden(g.kub, !on);
    }
}

const mg_maze_t *ui_games_debug_maze(void)
{
    return g.maze_on ? &g.maze : NULL;
}

const mg_memory_t *ui_games_debug_memory(void)
{
    return g.mem_on ? &g.mem : NULL;
}

lv_point_t ui_games_debug_card(int i)
{
    if (!g.mem_on || i < 0 || i >= MG_MEMORY_MAX_CARDS || !g.mem_card[i]) {
        return (lv_point_t){-1, -1};
    }
    const lv_point_t at = mem_card_at(i);
    const int32_t s = mem_card_size();
    return (lv_point_t){at.x + s / 2, at.y + s / 2};
}
