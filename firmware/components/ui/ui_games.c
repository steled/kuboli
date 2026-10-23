/* The mini games behind the ball button (ADR 0020). The chooser shows a picture tile per game;
 * hide and seek: Kuboli hops behind one of three bushes, bushes change places, the child taps
 * where Kuboli is. The rules are in components/minigame; this file draws and times. */
#include "ui_games.h"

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
    lv_obj_t *panel, *chooser, *tile_hide, *tile_ball, *tile_catch, *close, *kub,
        *bush[MG_HIDE_BUSHES], *ball;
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
    lv_obj_t *pic = ui_kuboli_preview(w, g.ctx.theme, g.ctx.stage, s);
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

static void frame_cb(lv_timer_t *t)
{
    (void)t;
    uint32_t dt = lv_tick_elaps(g.last_frame);
    g.last_frame = lv_tick_get();
    if (g.catch_on) {
        catch_frame(dt > 100 ? 100 : dt);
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

bool ui_games_tilt(int32_t lateral_mg)
{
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
    g.tile_hide = g.tile_ball = g.tile_catch = NULL;
    catch_start();
}

static void tile_ball_cb(lv_event_t *e)
{
    (void)e;
    sound(UI_GAME_SOUND_TAP);
    lv_obj_delete(g.chooser);
    g.chooser = NULL;
    g.tile_hide = g.tile_ball = g.tile_catch = NULL;
    ball_start();
}

static void tile_hide_cb(lv_event_t *e)
{
    (void)e;
    sound(UI_GAME_SOUND_TAP);
    lv_obj_delete(g.chooser);
    g.chooser = NULL;
    g.tile_hide = g.tile_ball = g.tile_catch = NULL;
    hide_start();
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
    lv_obj_align(t, LV_ALIGN_TOP_MID, -(TILE + 18), 150);
    lv_obj_add_event_cb(t, tile_hide_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *mini = kuboli(t, 46); /* peeks out of a bush */
    lv_obj_set_pos(mini, (TILE - 8 - 69) / 2, 0);
    lv_obj_t *b = bush(t, 96);
    lv_obj_set_pos(b, (TILE - 8 - 96) / 2, TILE - 8 - 76);
    lv_obj_set_clickable(mini, false);
    lv_obj_set_clickable(b, false);
    t = g.tile_ball = round_button(g.chooser, TILE); /* Kuboli and its ball */
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 150);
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
    lv_obj_align(t, LV_ALIGN_TOP_MID, TILE + 18, 150);
    lv_obj_add_event_cb(t, tile_catch_cb, LV_EVENT_CLICKED, NULL);
    mini = kuboli(t, 46);
    lv_obj_set_pos(mini, (TILE - 8 - 69) / 2, 34);
    lv_obj_set_clickable(mini, false);
    lv_obj_t *heart = lv_image_create(t);
    lv_image_set_src(heart, &icon_heart_40);
    lv_obj_set_style_image_recolor(heart, lv_color_hex(UI_COLOR_HEART), 0);
    lv_obj_set_style_image_recolor_opa(heart, LV_OPA_COVER, 0);
    lv_obj_set_pos(heart, (TILE - 8 - 40) / 2, 4);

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
    return g.panel != NULL && (g.hide_on || g.ball_on || g.catch_on);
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
    if (g.kub) {
        d->kub_drawn = centre(g.kub);
        d->kub_stage = g.ctx.stage;
        d->kub_size = g.catch_on ? CATCH_S : KUB_S;
        d->kub_theme = g.ctx.theme;
    }
    d->catching = g.catch_on;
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
