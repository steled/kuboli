/* The night light's picture (user, 2026-10-24): the moon and stars on black, in muted warm
 * colours (no pure white: AMOLED burn-in). Where they sit depends on the night; the moon wanes,
 * stars go and come, and the whole picture moves a few pixels on every step. Only drawing; the
 * rules are in ui.c. */
#include "ui_nightlight.h"

#include "ui.h"

#define MOON (UI_NIGHTLIGHT_MOON_R * 2) /* moon diameter, px */
#define STARS UI_NIGHTLIGHT_STARS
#define CHANGE UI_NIGHTLIGHT_STAR_CHANGE
#define POOL (STARS + CHANGE)
#define CHANGE_MS 1500      /* the cross-fade of a change */
#define STAR_GAP 20         /* stars keep this distance from each other */
#define MOON_COLOR 0xD9B36A /* warm, muted: the moon */
#define STAR_COLOR 0xA88B55
#define SKY 0x000000

/* the moon's way (user, 2026-10-24: it wanders like the real one): from the left to the right
 * on a flat arc, highest in the middle; t = 0..1000 along the way */
#define WAY_X 250  /* from x0 to x0 + WAY_X */
#define WAY_UP 120 /* the arc's height */
#define WAY_POINTS 8

static void way(int32_t t, int32_t *x, int32_t *y);

/* a small loop the picture walks along, one step per shift (within 4 px) */
static const int8_t k_path[8][2] = {{0, 0}, {2, 0}, {4, 2}, {4, 4}, {2, 4}, {0, 4}, {0, 2}, {2, 2}};

static struct {
    lv_obj_t *layer, *scene, *disc, *bite;
    int32_t mx, my; /* the moon's centre now */
    int32_t x0, y0; /* where its way starts tonight */
    uint8_t step;
    int moon;
    uint32_t rng;
    lv_obj_t *star[POOL];
    int16_t sx[POOL], sy[POOL]; /* centres in the scene */
    bool shown[POOL];
    uint8_t out[CHANGE], in[CHANGE]; /* the change under way */
    void (*done)(void);
} n;

static uint32_t next_rand(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

static lv_obj_t *dot(lv_obj_t *parent, uint32_t color, int32_t x, int32_t y, int32_t d)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_size(o, d, d);
    lv_obj_set_pos(o, x - d / 2, y - d / 2);
    lv_obj_set_clickable(o, false);
    return o;
}

static void way(int32_t t, int32_t *x, int32_t *y)
{
    *x = n.x0 + WAY_X * t / 1000;
    *y = n.y0 - WAY_UP * 4 * t * (1000 - t) / 1000000; /* a parabola: 0 at both ends */
}

static void place(void)
{
    lv_obj_set_pos(n.scene, k_path[n.step][0] - 4, k_path[n.step][1] - 4);
    way((1000 - n.moon) * 1000 / 750, &n.mx, &n.my); /* full moon at the start of the way */
    lv_obj_set_pos(n.disc, n.mx - MOON / 2, n.my - MOON / 2);
    /* the moon wanes: a sky-coloured disc comes in from the upper right; at a distance of one
     * diameter it does not touch (full moon), at a quarter only a thin crescent is left */
    const int32_t d = MOON * n.moon / 1000;
    lv_obj_set_hidden(n.bite, n.moon >= 1000);
    lv_obj_set_pos(n.bite, n.mx + d * 894 / 1000 - MOON / 2, n.my - d * 447 / 1000 - MOON / 2);
}

/* a free place for star i: clear of the moon, of the bite's way, of the round corners and of
 * the other stars; false if none was found */
static bool spot(int i)
{
    for (int tries = 0; tries < 200; tries++) {
        const int32_t x = 40 + (int32_t)(next_rand(&n.rng) % 408);
        const int32_t y = 40 + (int32_t)(next_rand(&n.rng) % 408);
        bool near = false;
        for (int k = 0; k <= WAY_POINTS && !near; k++) { /* along the whole way of the moon */
            int32_t wx, wy;
            way(1000 * k / WAY_POINTS, &wx, &wy);
            const int32_t dx = x - wx, dy = y - wy;
            near = dx * dx + dy * dy < (MOON / 2 + 20) * (MOON / 2 + 20);
        }
        for (int j = 0; j < POOL && !near; j++) {
            const int32_t dx = x - n.sx[j], dy = y - n.sy[j];
            near = j != i && n.shown[j] && dx * dx + dy * dy < STAR_GAP * STAR_GAP;
        }
        if (!near) {
            n.sx[i] = (int16_t)x;
            n.sy[i] = (int16_t)y;
            const int32_t d = lv_obj_get_width(n.star[i]);
            lv_obj_set_pos(n.star[i], x - d / 2, y - d / 2);
            return true;
        }
    }
    return false;
}

void ui_nightlight_show(lv_obj_t *parent, uint32_t night)
{
    ui_nightlight_hide();
    n.rng = night * 2654435761u ^ 0x5BD1E995u;
    for (int i = 0; i < 4; i++) {
        next_rand(&n.rng);
    }
    /* black, swallowing every touch: nothing below reacts */
    n.layer = lv_obj_create(parent);
    lv_obj_remove_style_all(n.layer);
    lv_obj_set_size(n.layer, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(n.layer, lv_color_hex(SKY), 0);
    lv_obj_set_style_bg_opa(n.layer, LV_OPA_COVER, 0);
    lv_obj_set_clickable(n.layer, true);
    lv_obj_set_scrollable(n.layer, false);
    /* the scene, 8 px larger than the screen so a shift never shows an edge */
    n.scene = lv_obj_create(n.layer);
    lv_obj_remove_style_all(n.scene);
    lv_obj_set_size(n.scene, 488, 488);
    lv_obj_set_scrollable(n.scene, false);
    lv_obj_set_clickable(n.scene, false);
    /* the moon: a disc with a sky-coloured disc over it makes the crescent */
    /* tonight's way: the thin crescent at its end keeps its bite inside the scene */
    n.x0 = 96 + (int32_t)(next_rand(&n.rng) % 30);
    n.y0 = 300 + (int32_t)(next_rand(&n.rng) % 50);
    n.disc = dot(n.scene, MOON_COLOR, 0, 0, MOON);
    n.bite = dot(n.scene, SKY, 0, 0, MOON); /* under the stars: a star there is just sky */
    n.moon = 1000;
    way(0, &n.mx, &n.my);
    for (int i = 0; i < POOL; i++) {
        n.star[i] = dot(n.scene, STAR_COLOR, 0, 0, 3 + (int32_t)(next_rand(&n.rng) % 6));
        n.shown[i] = i < STARS && spot(i);
        lv_obj_set_hidden(n.star[i], !n.shown[i]);
    }
    n.moon = 1000;
    n.step = (uint8_t)(night % 8);
    place();
}

void ui_nightlight_step(int moon)
{
    if (n.scene) {
        n.moon = moon;
        n.step = (uint8_t)((n.step + 1) % 8);
        place();
    }
}

int ui_nightlight_moon(void)
{
    return n.scene ? n.moon : 0;
}

lv_point_t ui_nightlight_moon_at(void)
{
    return (lv_point_t){n.mx, n.my};
}

static void change_opa(void *var, int32_t v)
{
    (void)var;
    for (int k = 0; k < CHANGE; k++) {
        lv_obj_set_style_bg_opa(n.star[n.out[k]], (lv_opa_t)(LV_OPA_COVER - v), 0);
        lv_obj_set_style_bg_opa(n.star[n.in[k]], (lv_opa_t)v, 0);
    }
}

static void change_done(lv_anim_t *a)
{
    (void)a;
    for (int k = 0; k < CHANGE; k++) {
        n.shown[n.out[k]] = false;
        lv_obj_set_hidden(n.star[n.out[k]], true);
        lv_obj_set_style_bg_opa(n.star[n.out[k]], LV_OPA_COVER, 0);
    }
    if (n.done) {
        n.done();
    }
}

/* star i is already one of the first k going out */
static bool taken(int i, int k)
{
    for (int j = 0; j < k; j++) {
        if (n.out[j] == i) {
            return true;
        }
    }
    return false;
}

bool ui_nightlight_change_stars(void (*done)(void))
{
    if (!n.scene) {
        return false;
    }
    /* the spares come in at new places, then as many random shown stars go */
    int spares = 0;
    for (int i = 0; i < POOL && spares < CHANGE; i++) {
        if (!n.shown[i] && spot(i)) {
            n.in[spares++] = (uint8_t)i;
        }
    }
    if (spares < CHANGE) {
        return false;
    }
    for (int k = 0; k < CHANGE; k++) {
        int i;
        do {
            i = (int)(next_rand(&n.rng) % POOL);
        } while (!n.shown[i] || taken(i, k));
        n.out[k] = (uint8_t)i;
    }
    for (int k = 0; k < CHANGE; k++) {
        n.shown[n.in[k]] = true;
        lv_obj_set_style_bg_opa(n.star[n.in[k]], LV_OPA_TRANSP, 0);
        lv_obj_set_hidden(n.star[n.in[k]], false);
    }
    n.done = done;
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, &n);
    lv_anim_set_exec_cb(&a, change_opa);
    lv_anim_set_values(&a, 0, LV_OPA_COVER);
    lv_anim_set_duration(&a, CHANGE_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_completed_cb(&a, change_done);
    lv_anim_start(&a);
    return true;
}

int ui_nightlight_stars(lv_point_t *out, int max)
{
    int c = 0;
    for (int i = 0; n.scene && i < POOL && c < max; i++) {
        if (n.shown[i]) {
            out[c++] = (lv_point_t){n.sx[i], n.sy[i]};
        }
    }
    return c;
}

void ui_nightlight_hide(void)
{
    lv_anim_delete(&n, change_opa);
    if (n.layer) {
        lv_obj_delete(n.layer);
        n.layer = n.scene = NULL;
    }
    n.done = NULL;
}

lv_point_t ui_nightlight_offset(void)
{
    return n.scene ? (lv_point_t){lv_obj_get_x(n.scene), lv_obj_get_y(n.scene)}
                   : (lv_point_t){0, 0};
}
