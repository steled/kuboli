/* The silly mode's picture (ADR 0027): Kuboli's body in the look's colours and size, and one of
 * eight silly faces after the user's mockup ((not public)).
 * Coordinates are the mockup's: a 200 x 200 picture with the 120 x 120 body at (40, 50); U()
 * turns them into pixels of the look's body size.
 *
 * Movements only move or resize single parts: a rotated or scaled group is drawn through a layer
 * as big as the group (~185 KB for Kuboli, more than LVGL's heap; ui_kuboli.c's somersault). The
 * headstand therefore shows the face upside down, as Kuboli does when it falls over: the cube
 * looks the same turned round. */
#include "ui_silly.h"

#include <math.h>
#include <stddef.h>

#include "ui_kuboli.h"
#include "ui_theme.h"

#define INK UI_COLOR_FACE
#define WHITE 0xFFFFFF
#define RED 0xE53935
#define RED_DARK 0xB0282A
#define GOLD 0xFFD84A
#define PINK 0xFF9AA8
#define TONGUE 0xFF6B8A
#define DROP 0x9AD8FF
#define BUBBLE 0xCDE8FF
#define BURP_CHEEK 0xFF6B5A /* puffed cheeks: redder than the body's orange */
#define CLOUD 0xB6F08A

#define PARTS 8 /* moving parts of a face */
#define LINES 4 /* polylines of a face */
#define LINE_PTS 12
#define MOVE_MS 700
#define FLY_OPA 170 /* drops, bubbles and the cloud at the end of their flight */

static struct {
    lv_obj_t *scr, *box, *body;
    void (*pressed)(void);
    ui_kuboli_look_t look;
    int face;
    lv_obj_t *part[PARTS];
    lv_point_t part_at[PARTS]; /* where each moving part rests (px in the box) */
    int parts;
    lv_point_precise_t pts[LINES][LINE_PTS];
    int lines;
} s;

/* mockup units to px */
static int32_t U(int32_t v)
{
    return v * s.look.size / 120;
}

static lv_obj_t *plain(uint32_t color, lv_opa_t opa)
{
    lv_obj_t *o = lv_obj_create(s.box);
    lv_obj_remove_style_all(o);
    lv_obj_set_clickable(o, false);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, opa, 0);
    return o;
}

static lv_obj_t *moving(lv_obj_t *o)
{
    if (s.parts < PARTS) {
        s.part[s.parts] = o;
        /* the set position: lv_obj_get_x() is only valid after the next layout pass */
        s.part_at[s.parts] = (lv_point_t){lv_obj_get_style_x(o, 0), lv_obj_get_style_y(o, 0)};
        s.parts++;
    }
    return o;
}

static lv_obj_t *ellipse(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint32_t color,
                         lv_opa_t opa)
{
    lv_obj_t *o = plain(color, opa);
    const int32_t w = LV_MAX(U(2 * rx), 2), h = LV_MAX(U(2 * ry), 2);
    lv_obj_set_size(o, w, h);
    lv_obj_set_pos(o, U(cx) - w / 2, U(cy) - h / 2);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    return o;
}

static lv_obj_t *circle(int32_t cx, int32_t cy, int32_t r, uint32_t color, lv_opa_t opa)
{
    return ellipse(cx, cy, r, r, color, opa);
}

static void border(lv_obj_t *o, int32_t w, uint32_t color)
{
    lv_obj_set_style_border_width(o, LV_MAX(U(w), 2), 0);
    lv_obj_set_style_border_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_border_opa(o, LV_OPA_COVER, 0);
}

/* a ring: an outlined circle, empty inside */
static lv_obj_t *ring(int32_t cx, int32_t cy, int32_t r, int32_t w, uint32_t color)
{
    lv_obj_t *o = circle(cx, cy, r, color, LV_OPA_TRANSP);
    border(o, w, color);
    return o;
}

/* Kuboli's eye: dark, with a white glint top right */
static void eye(int32_t x, int32_t y)
{
    ellipse(x, y, 9, 12, INK, LV_OPA_COVER);
    circle(x + 3, y - 4, 3, WHITE, LV_OPA_COVER);
}

/* The mockup's "M x0 y q (x1-x0)/2 dy x1-x0 0": a stroke from (x0, y) to (x1, y) bending dy/2
 * down (dy > 0, a smile) or up (dy < 0); drawn as a circular arc through the same three points. */
static lv_obj_t *curve(int32_t x0, int32_t y, int32_t x1, int32_t dy, int32_t w)
{
    const float half = (float)U(x1 - x0) / 2.0f;
    const float h = fabsf((float)U(dy)) / 2.0f;
    const float r = (half * half + h * h) / (2.0f * h);
    const float deg = asinf(half / r) * 180.0f / 3.14159265f;
    const int32_t width = LV_MAX(U(w), 2);
    lv_obj_t *o = lv_arc_create(s.box);
    lv_obj_remove_style_all(o);
    lv_obj_set_clickable(o, false);
    lv_obj_set_style_arc_color(o, lv_color_hex(INK), LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(o, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(o, width, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(o, true, LV_PART_INDICATOR);
    lv_arc_set_bg_angles(o, 0, 0);
    const int32_t mid = dy > 0 ? 90 : 270; /* the arc's middle: at the bottom or at the top */
    lv_arc_set_angles(o, (lv_value_precise_t)(mid - deg), (lv_value_precise_t)(mid + deg));
    const int32_t side = (int32_t)(2.0f * r) + width;
    const float cy = dy > 0 ? (float)U(y) + h - r : (float)U(y) - h + r;
    lv_obj_set_size(o, side, side);
    lv_obj_set_pos(o, U(x0) + (int32_t)half - side / 2, (int32_t)cy - side / 2);
    return o;
}

/* a polyline through n points (mockup units) */
static lv_obj_t *polyline(const int16_t (*p)[2], int n, int32_t w, uint32_t color)
{
    if (s.lines >= LINES || n > LINE_PTS) {
        return NULL;
    }
    lv_point_precise_t *pts = s.pts[s.lines++];
    for (int i = 0; i < n; i++) {
        pts[i] = (lv_point_precise_t){U(p[i][0]), U(p[i][1])};
    }
    lv_obj_t *o = lv_line_create(s.box);
    lv_obj_remove_style_all(o);
    lv_obj_set_clickable(o, false);
    lv_line_set_points(o, pts, (uint32_t)n);
    lv_obj_set_style_line_width(o, LV_MAX(U(w), 2), 0);
    lv_obj_set_style_line_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_line_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_line_rounded(o, true, 0);
    lv_obj_set_pos(o, 0, 0);
    lv_obj_set_size(o, U(200), U(200));
    return o;
}

/* half an ellipse, filled: the part of an ellipse x0..x1 below y (depth > 0) or above it
 * (depth < 0), cut by a clipping frame (an open mouth, the tongue, the pirate's hat) */
static lv_obj_t *half_ellipse(int32_t x0, int32_t y, int32_t x1, int32_t depth, uint32_t color,
                              int32_t edge)
{
    const int32_t d = depth > 0 ? depth : -depth;
    const int32_t bw = edge ? LV_MAX(U(edge), 2) : 0;
    lv_obj_t *frame = plain(color, LV_OPA_TRANSP);
    lv_obj_set_size(frame, U(x1 - x0) + bw, U(d) + bw);
    lv_obj_set_pos(frame, U(x0) - bw / 2, depth > 0 ? U(y) : U(y - d) - bw / 2);
    lv_obj_t *o = lv_obj_create(frame);
    lv_obj_remove_style_all(o);
    lv_obj_set_clickable(o, false);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    if (edge) {
        border(o, edge, INK);
    }
    lv_obj_set_size(o, U(x1 - x0) + bw, 2 * U(d) + bw);
    lv_obj_set_pos(o, 0, depth > 0 ? -U(d) : 0);
    lv_obj_set_state(o, LV_STATE_USER_1, true); /* ui_mark_free: the frame cuts it on purpose */
    return frame;
}

/* ---- movements ------------------------------------------------------------------------------ */

static void set_box_x(void *obj, int32_t v)
{
    lv_obj_set_style_translate_x(obj, v, 0);
}

static void set_box_y(void *obj, int32_t v)
{
    lv_obj_set_style_translate_y(obj, v, 0);
}

static void anim(void *obj, lv_anim_exec_xcb_t cb, int32_t from, int32_t to, uint32_t ms,
                 uint32_t delay, bool back, lv_anim_path_cb_t path)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_exec_cb(&a, cb);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_duration(&a, ms);
    lv_anim_set_delay(&a, delay);
    if (back) {
        lv_anim_set_reverse_duration(&a, ms);
    }
    lv_anim_set_path_cb(&a, path);
    lv_anim_start(&a);
}

/* side to side, twice there and back, starting and ending in the middle */
static int32_t swing_path(const lv_anim_t *a)
{
    const int32_t t = LV_CLAMP(0, a->act_time, a->duration);
    const int32_t deg = (int32_t)((int64_t)t * 720 / LV_MAX(a->duration, 1));
    return a->end_value * lv_trigo_sin((int16_t)(deg % 360)) / LV_TRIGO_SIN_MAX;
}

/* the sneeze: up while breathing in (ha ...), a quick jerk down (tschi!), back */
static void set_sneeze(void *obj, int32_t v)
{
    const int32_t up = -U(6), down = U(4);
    const int32_t y = v < 450   ? up * v / 450
                      : v < 550 ? up + (down - up) * (v - 450) / 100
                                : down - down * (v - 550) / 450;
    lv_obj_set_style_translate_y(obj, y, 0);
}

static void wobble(int32_t amp)
{
    anim(s.box, set_box_x, 0, U(amp), MOVE_MS, 0, false, swing_path);
}

static void hop(int32_t up, uint32_t ms)
{
    anim(s.box, set_box_y, 0, -U(up), ms, 0, true, lv_anim_path_ease_out);
}

/* a moving part: v runs 0..1000; flies from its place by (dx, dy) units and fades a little, so
 * the picture keeps the joke once it stands still */
static void set_fly(void *obj, int32_t v)
{
    for (int i = 0; i < s.parts; i++) {
        if (s.part[i] != obj) {
            continue;
        }
        const intptr_t d = (intptr_t)lv_obj_get_user_data(obj);
        const int32_t dx = (int16_t)(d & 0xFFFF), dy = (int16_t)((d >> 16) & 0xFFFF);
        lv_obj_set_pos(obj, s.part_at[i].x + U(dx) * v / 1000, s.part_at[i].y + U(dy) * v / 1000);
        lv_obj_set_style_opa(obj, (lv_opa_t)(LV_OPA_COVER - v * (LV_OPA_COVER - FLY_OPA) / 1000),
                             0);
    }
}

static void fly(lv_obj_t *o, int16_t dx, int16_t dy, uint32_t delay)
{
    lv_obj_set_user_data(o, (void *)(intptr_t)((uint16_t)dx | ((intptr_t)(uint16_t)dy << 16)));
    anim(moving(o), set_fly, 0, 1000, MOVE_MS + 300, delay, false, lv_anim_path_ease_out);
}

/* a part grows about its centre and back (the clown's nose honks) */
static void set_pulse(void *obj, int32_t v)
{
    for (int i = 0; i < s.parts; i++) {
        if (s.part[i] == obj) {
            lv_obj_set_style_transform_width(obj, v, 0);
            lv_obj_set_style_transform_height(obj, v, 0);
        }
    }
}

static void set_wag(void *obj, int32_t v)
{
    lv_obj_set_style_translate_x(obj, v, 0);
}

/* the burp: the body puffs up to the mockup's 132 x 128 */
static void set_puff(void *obj, int32_t v)
{
    lv_obj_set_style_transform_width(obj, U(6) * v / 1000, 0);
    lv_obj_set_style_transform_height(obj, U(4) * v / 1000, 0);
}

/* ---- the faces ------------------------------------------------------------------------------ */

static void face_waiting(void)
{
    eye(78, 104);
    eye(122, 104);
    curve(80, 128, 120, 14, 5);
    hop(8, 300);
}

static void face_tongue(void)
{
    curve(68, 105, 88, -14, 5); /* laughing eyes */
    curve(112, 105, 132, -14, 5);
    half_ellipse(78, 126, 122, 13, INK, 0);
    anim(moving(half_ellipse(92, 133, 108, 11, TONGUE, 3)), set_wag, 0, U(4), MOVE_MS, 0, false,
         swing_path); /* it wags and ends in the middle */
    wobble(6);
}

static void face_pirate(void)
{
    eye(78, 104);
    static const int16_t k_strap[2][2] = {{46, 84}, {160, 120}};
    polyline(k_strap, 2, 4, INK);
    circle(122, 104, 14, INK, LV_OPA_COVER); /* the patch */
    curve(78, 130, 122, 16, 5);
    lv_obj_t *tooth = plain(GOLD, LV_OPA_COVER);
    lv_obj_set_size(tooth, U(7), U(8));
    lv_obj_set_pos(tooth, U(104), U(134));
    lv_obj_set_style_radius(tooth, U(2), 0);
    border(tooth, 2, INK);
    wobble(8);
}

/* a pirate's headscarf (user, 2026-11-26: the round hat on the device looked like a lid with the
 * body's corners showing under it): the top of the body in red, the same rounded corners, a darker
 * hem, a knot with two ends on the right and white dots */
/* the top `h` units of the body's shape in a colour, cut by a frame */
static void body_top(int32_t h, uint32_t color)
{
    lv_obj_t *frame = plain(color, LV_OPA_TRANSP);
    lv_obj_set_size(frame, s.look.size, U(h));
    lv_obj_set_pos(frame, U(40), U(50));
    lv_obj_t *o = lv_obj_create(frame);
    lv_obj_remove_style_all(o);
    lv_obj_set_clickable(o, false);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, s.look.size * s.look.radius_permille / 1000, 0);
    lv_obj_set_size(o, s.look.size, s.look.size);
    lv_obj_set_pos(o, 0, 0);
    lv_obj_set_state(o, LV_STATE_USER_1, true); /* ui_mark_free: the frame cuts it on purpose */
}

static void hat_pirate(void)
{
    body_top(28, RED_DARK); /* the hem shows below the scarf, along the body's outline */
    body_top(25, RED);
    ellipse(168, 82, 5, 9, RED_DARK, LV_OPA_COVER); /* the two ends of the knot */
    ellipse(176, 78, 4, 8, RED_DARK, LV_OPA_COVER);
    circle(162, 72, 7, RED, LV_OPA_COVER); /* the knot */
    circle(72, 64, 4, WHITE, LV_OPA_COVER);
    circle(100, 60, 4, WHITE, LV_OPA_COVER);
    circle(128, 64, 4, WHITE, LV_OPA_COVER);
}

static void face_cross(void)
{
    for (int i = 0; i < 2; i++) {
        lv_obj_t *white = circle(i ? 122 : 78, 104, 14, WHITE, LV_OPA_COVER);
        border(white, 4, INK);
        circle(i ? 114 : 86, 106, 6, INK, LV_OPA_COVER); /* both look at the nose */
    }
    static const int16_t k_wave[9][2] = {{76, 138}, {80, 135},  {84, 138},  {88, 141}, {92, 138},
                                         {96, 135}, {100, 138}, {104, 141}, {108, 138}};
    static const int16_t k_wave2[5][2] = {
        {108, 138}, {112, 135}, {116, 138}, {120, 141}, {124, 138}};
    polyline(k_wave, 9, 5, INK);
    polyline(k_wave2, 5, 5, INK);
    hop(14, 250); /* boing */
}

static void face_sneeze(void)
{
    static const int16_t k_left[3][2] = {{68, 98}, {82, 106}, {68, 114}};
    static const int16_t k_right[3][2] = {{132, 98}, {118, 106}, {132, 114}};
    polyline(k_left, 3, 5, INK);
    polyline(k_right, 3, 5, INK);
    ellipse(100, 136, 10, 8, INK, LV_OPA_COVER);
    static const int16_t k_drop[5][4] = {/* x, y, r, then where it flies */
                                         {70, 160, 4},
                                         {130, 164, 5},
                                         {100, 178, 4},
                                         {56, 146, 3},
                                         {146, 148, 3}};
    static const int16_t k_to[5][2] = {{-14, 14}, {14, 12}, {0, 16}, {-18, 4}, {18, 4}};
    for (int i = 0; i < 5; i++) {
        fly(circle(k_drop[i][0], k_drop[i][1] - 20, k_drop[i][2], DROP, LV_OPA_COVER), k_to[i][0],
            (int16_t)(k_to[i][1] + 20), 250);
    }
    anim(s.box, set_sneeze, 0, 1000, MOVE_MS, 0, false, lv_anim_path_linear);
}

static void face_clown(void)
{
    eye(76, 100);
    eye(124, 100);
    circle(62, 126, 8, PINK, 204);
    circle(138, 126, 8, PINK, 204);
    curve(66, 136, 134, 30, 5);
    lv_obj_t *nose = moving(circle(100, 120, 13, RED, LV_OPA_COVER));
    border(nose, 4, INK);
    circle(96, 116, 3, WHITE, LV_OPA_COVER);
    /* honk honk: one animation that repeats (a second one on the same part would end the first) */
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, nose);
    lv_anim_set_exec_cb(&a, set_pulse);
    lv_anim_set_values(&a, 0, U(4));
    lv_anim_set_duration(&a, 150);
    lv_anim_set_reverse_duration(&a, 150);
    lv_anim_set_repeat_count(&a, 2);
    lv_anim_set_repeat_delay(&a, 150);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

/* upside down: the face turned round the body's centre (100, 110) */
static void face_flip(void)
{
    for (int i = 0; i < 2; i++) { /* the eyes turned round, their glints with them */
        const int32_t x = 200 - (i ? 122 : 78), y = 220 - 104;
        ellipse(x, y, 9, 12, INK, LV_OPA_COVER);
        circle(x - 3, y + 4, 3, WHITE, LV_OPA_COVER);
    }
    ellipse(100, 220 - 138, 9, 11, INK, LV_OPA_COVER);
    hop(30, 350); /* wuiii: up, turns over, lands */
}

static void face_burp(void)
{
    curve(66, 104, 90, -8, 5);
    curve(110, 104, 134, -8, 5);
    circle(58, 124, 12, BURP_CHEEK, 150);
    circle(142, 124, 12, BURP_CHEEK, 150);
    circle(100, 134, 8, INK, LV_OPA_COVER);
    fly(ring(110, 146, 7, 3, BUBBLE), 18, 2, 200); /* out of the mouth, below the cheek */
    fly(ring(114, 156, 4, 2, BUBBLE), 32, 4, 350);
    anim(s.body, set_puff, 0, 1000, 300, 0, true, lv_anim_path_ease_out);
}

static void face_fart(void)
{
    ellipse(84, 104, 8, 11, INK, LV_OPA_COVER); /* looking aside, innocent */
    ellipse(128, 104, 8, 11, INK, LV_OPA_COVER);
    circle(88, 100, 2, WHITE, LV_OPA_COVER);
    circle(132, 100, 2, WHITE, LV_OPA_COVER);
    circle(64, 124, 9, PINK, 217);
    circle(140, 124, 9, PINK, 217);
    curve(84, 136, 116, 10, 5);
    hop(6, 200);
}

static void cloud_fart(void)
{
    fly(circle(34, 172, 12, CLOUD, LV_OPA_COVER), -6, 6, 0); /* stays inside the picture */
    fly(circle(20, 158, 9, CLOUD, LV_OPA_COVER), -4, -6, 100);
    fly(circle(44, 154, 8, CLOUD, LV_OPA_COVER), -2, -10, 200);
}

void ui_silly_face(int face)
{
    if (!s.box) {
        return;
    }
    lv_anim_delete(s.box, NULL);
    lv_anim_delete(s.body, NULL);
    for (int i = 0; i < s.parts; i++) {
        lv_anim_delete(s.part[i], NULL);
    }
    s.parts = 0;
    s.lines = 0;
    lv_obj_clean(s.box);
    lv_obj_set_style_translate_x(s.box, 0, 0);
    lv_obj_set_style_translate_y(s.box, 0, 0);
    s.face = face;
    if (face == 7) {
        cloud_fart(); /* behind the body */
    }
    s.body = plain(s.look.top, LV_OPA_COVER);
    lv_obj_set_style_bg_grad_color(s.body, lv_color_hex(s.look.bottom), 0);
    lv_obj_set_style_bg_grad_dir(s.body, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_radius(s.body, s.look.size * s.look.radius_permille / 1000, 0);
    lv_obj_set_size(s.body, s.look.size, s.look.size);
    lv_obj_set_pos(s.body, U(40), U(50));
    switch (face) {
    case 0:
        face_tongue();
        break;
    case 1:
        hat_pirate();
        face_pirate();
        break;
    case 2:
        face_cross();
        break;
    case 3:
        face_sneeze();
        break;
    case 4:
        face_clown();
        break;
    case 5:
        face_flip();
        break;
    case 6:
        face_burp();
        break;
    case 7:
        face_fart();
        break;
    default:
        face_waiting();
        break;
    }
}

static void pressed_cb(lv_event_t *e)
{
    (void)e;
    if (s.pressed) {
        s.pressed();
    }
}

void ui_silly_show(lv_obj_t *parent, pet_theme_t theme, pet_stage_t stage, void (*pressed)(void))
{
    ui_silly_hide();
    s.look = ui_kuboli_look(theme, stage);
    s.pressed = pressed;
    s.scr = lv_obj_create(parent);
    lv_obj_remove_style_all(s.scr);
    lv_obj_set_size(s.scr, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(s.scr, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_opa(s.scr, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(s.scr, false);
    lv_obj_add_event_cb(s.scr, pressed_cb, LV_EVENT_PRESSED, NULL); /* anywhere on the screen */
    s.box = lv_obj_create(s.scr);
    lv_obj_remove_style_all(s.box);
    lv_obj_set_clickable(s.box, false);
    lv_obj_set_scrollable(s.box, false);
    lv_obj_set_size(s.box, U(200), U(200));
    lv_obj_align(s.box, LV_ALIGN_CENTER, 0, -U(10)); /* the body (40..160, 50..170) centred */
    ui_silly_face(-1);
}

void ui_silly_hide(void)
{
    if (!s.scr) {
        return;
    }
    lv_anim_delete(s.box, NULL);
    lv_anim_delete(s.body, NULL);
    for (int i = 0; i < s.parts; i++) {
        lv_anim_delete(s.part[i], NULL);
    }
    lv_obj_delete(s.scr);
    s.scr = s.box = s.body = NULL;
    s.parts = s.lines = 0;
}
