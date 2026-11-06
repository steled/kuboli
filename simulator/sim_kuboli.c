/* Kubolis parts belong together (ADR 0019, step 3): in every stage, theme and position the hat
 * sits on the head, the curl on the baby, the ears at the top, the eyes above the mouth. Parts
 * are compared in the face's own frame, so a face turned by the fall obeys the same rules. */
#define _GNU_SOURCE
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sim.h"
#include "src/core/lv_global.h" /* LVGL's private list of animations (only for the checks) */
#include "ui_kuboli.h"

typedef struct {
    int32_t x, y; /* centre, in the face frame: origin at the body centre, y down, upright */
} fpt_t;

static struct {
    int32_t cx, cy, s;
    uint8_t q;
} f;

/* where a part shows on the screen: its centre, for an arc the middle of the stroke */
static lv_point_t ink_point(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    lv_point_t p = {(a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2};
    if (lv_obj_check_type(o, &lv_arc_class)) { /* the stroke, not the circle around it */
        int32_t start = (int32_t)lv_arc_get_angle_start(o), end = (int32_t)lv_arc_get_angle_end(o);
        if (end < start) {
            end += 360;
        }
        const double mid = (start + end) / 2.0 * M_PI / 180.0; /* clockwise from 3 o'clock */
        const double r =
            (lv_area_get_width(&a) - lv_obj_get_style_arc_width(o, LV_PART_INDICATOR)) / 2.0;
        p.x += (int32_t)lround(r * cos(mid));
        p.y += (int32_t)lround(r * sin(mid));
    }
    return p;
}

static fpt_t face_point(lv_obj_t *o)
{
    const lv_point_t ip = ink_point(o);
    int32_t dx = ip.x - f.cx, dy = ip.y - f.cy;
    for (uint8_t i = 0; i < f.q; i++) { /* undo one clockwise quarter turn */
        const int32_t t = dx;
        dx = dy;
        dy = -t;
    }
    return (fpt_t){dx, dy};
}

static bool within_body(lv_obj_t *o)
{
    const fpt_t p = face_point(o);
    return p.x > -f.s / 2 && p.x < f.s / 2 && p.y > -f.s / 2 && p.y < f.s / 2;
}

/* WCAG relative luminance and contrast ratio */
static double lum_channel(uint8_t v)
{
    const double c = v / 255.0;
    return c <= 0.03928 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4);
}

static double luminance(lv_color_t c)
{
    return 0.2126 * lum_channel(c.red) + 0.7152 * lum_channel(c.green) +
           0.0722 * lum_channel(c.blue);
}

static double contrast(lv_color_t a, lv_color_t b)
{
    const double la = luminance(a), lb = luminance(b);
    return la > lb ? (la + 0.05) / (lb + 0.05) : (lb + 0.05) / (la + 0.05);
}

/* the part's ink against the body right beside it (outside the part, inside the body) */
static double part_contrast(lv_obj_t *o, int side)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    const lv_point_t ink = ink_point(o);
    const int32_t off = side * (lv_area_get_width(&a) / 2 + 6);
    return contrast(sim_pixel(ink.x, ink.y), sim_pixel(ink.x + off, ink.y));
}

#define CHECK(cond, ...)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            char what_[160];                                                                       \
            snprintf(what_, sizeof(what_), __VA_ARGS__);                                           \
            sim_fail(ctx, 0, "Kuboli: %s (stage %d, theme %d, turned %d)", what_, (int)p.stage,    \
                     (int)p.theme, (int)p.orient);                                                 \
        }                                                                                          \
    } while (0)

void check_kuboli(const char *ctx, int want_hat)
{
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    if (!p.body) {
        return; /* still in the gift box */
    }
    lv_area_t b;
    lv_obj_get_coords(p.body, &b);
    f.cx = (b.x1 + b.x2) / 2;
    f.cy = (b.y1 + b.y2) / 2;
    f.s = lv_area_get_width(&b);
    f.q = p.orient;
    const int32_t s = f.s, top = -s / 2;

    CHECK(lv_area_get_width(&b) == lv_area_get_height(&b), "the body is not square");
    /* the face: both eyes in the upper part, left on the left, the mouth below them */
    CHECK(p.eye[0] && p.eye[1], "an eye is missing");
    if (p.eye[0] && p.eye[1]) {
        const fpt_t l = face_point(p.eye[0]), r = face_point(p.eye[1]);
        CHECK(l.x < 0 && r.x > 0, "the eyes are swapped or off centre (%d, %d)", (int)l.x,
              (int)r.x);
        CHECK(l.y > top && l.y < s / 4 && r.y > top && r.y < s / 4, "the eyes are not high up");
        CHECK(within_body(p.eye[0]) && within_body(p.eye[1]), "an eye is outside the face");
        if (p.mouth) {
            const fpt_t m = face_point(p.mouth);
            CHECK(m.y > l.y && m.y > r.y,
                  "the mouth is not below the eyes (eyes %d/%d, mouth %d,%d)", (int)l.y, (int)r.y,
                  (int)m.x, (int)m.y);
            CHECK(m.x > l.x && m.x < r.x, "the mouth is not between the eyes");
            CHECK(within_body(p.mouth), "the mouth is outside the face");
        }
    }
    CHECK(p.mouth, "the mouth is missing");
    /* the face stands out on every body colour (user, 2026-10-22: tests for the colours too) */
    if (p.eye[0] && p.eye[1] && !p.reacting) {
        const double cl = part_contrast(p.eye[0], -1), cr = part_contrast(p.eye[1], 1);
        CHECK(cl >= 3.0 && cr >= 3.0, "the eyes are hard to see (contrast %.1f / %.1f)", cl, cr);
    }
    /* the party hat on the head, turned with the face */
    CHECK(want_hat < 0 || !want_hat == !p.hat, "the party hat is %s",
          p.hat ? "on (no birthday)" : "missing");
    if (p.hat) {
        lv_area_t h;
        lv_obj_get_coords(p.hat, &h);
        const fpt_t c = face_point(p.hat);
        const int32_t hs = lv_area_get_height(&h);
        CHECK(c.y < top && c.y > top - hs, "the hat is not on the head (%d)", (int)c.y);
        CHECK(c.x > -s / 2 && c.x < s / 2, "the hat is beside the head (%d)", (int)c.x);
        CHECK(lv_image_get_rotation(p.hat) == p.orient * 900,
              "the hat is not turned with the face");
    }
    if (p.costume_hat) { /* a costume's hat (witch hat, Santa hat): as the party hat */
        lv_area_t h;
        lv_obj_get_coords(p.costume_hat, &h);
        const fpt_t c = face_point(p.costume_hat);
        const int32_t hs = lv_area_get_height(&h);
        CHECK(c.y < top && c.y > top - hs, "the costume hat is not on the head (%d)", (int)c.y);
        CHECK(c.x > -s / 2 && c.x < s / 2, "the costume hat is beside the head (%d)", (int)c.x);
        CHECK(lv_image_get_rotation(p.costume_hat) == p.orient * 900,
              "the costume hat is not turned with the face");
    }
    /* the baby's curl (also under the party hat, user 2026-10-21; under a costume hat it may
     * hide, user 2026-10-31 and 2026-11-01), not with theme ears; ringing, the hammer is there */
    const bool ears =
        p.theme == PET_THEME_HAMSTER || p.theme == PET_THEME_KITTEN || p.theme == PET_THEME_PUPPY;
    const bool want_curl = p.stage == PET_STAGE_BABY && !ears && !p.costume_hat && !p.ringing;
    CHECK(!want_curl == !p.curl, "the curl is %s", p.curl ? "shown" : "missing");
    if (p.curl) {
        const fpt_t c = face_point(p.curl);
        CHECK(c.y < top + s / 5 && c.y > top - s / 3, "the curl is not at the top (%d)", (int)c.y);
    }
    /* theme ears: at the top (floppy ones hang at the sides), left and right */
    /* ringing, bells replace the ears on the head (user, 2026-11-06) */
    const bool want_ears = ears && !(p.ringing && p.theme != PET_THEME_PUPPY);
    CHECK(!want_ears == !(p.ear[0] && p.ear[1]), "the ears are %s",
          want_ears ? "missing" : "shown");
    if (want_ears && p.ear[0] && p.ear[1]) {
        const fpt_t l = face_point(p.ear[0]), r = face_point(p.ear[1]);
        CHECK(l.x < -s / 5 && r.x > s / 5, "the ears are not left and right (%d, %d)", (int)l.x,
              (int)r.x);
        CHECK(l.y < s / 10 && r.y < s / 10, "the ears are not at the top (%d, %d)", (int)l.y,
              (int)r.y);
    }
}

/* ---- "everything back to normal" (ADR 0019, step 6) ------------------------------------------ */

static void dump_obj(lv_obj_t *o, const char *path, char **buf, size_t *len, size_t *cap)
{
    char line[512];
    if (lv_obj_is_hidden(o)) { /* what cannot be seen does not count, nor what lies inside */
        const int n = snprintf(line, sizeof(line), "%s hidden\n", path);
        if (*len + (size_t)n + 1 > *cap) {
            *cap = (*cap + (size_t)n + 1) * 2;
            *buf = realloc(*buf, *cap);
        }
        memcpy(*buf + *len, line, (size_t)n + 1);
        *len += (size_t)n;
        return;
    }
    /* a running animation (the idle bob) moves the object: its position is not compared */
    const bool moving = lv_anim_get(o, NULL) != NULL;
    int n = snprintf(
        line, sizeof(line),
        "%s %s hidden=%d opa=%d bg=%06x/%d border=%d size=%dx%d rot=%d scale=%d/%d", path,
        lv_obj_check_type(o, &lv_label_class)   ? "label"
        : lv_obj_check_type(o, &lv_image_class) ? "image"
        : lv_obj_check_type(o, &lv_arc_class)   ? "arc"
                                                : "obj",
        lv_obj_is_hidden(o), lv_obj_get_style_opa(o, 0),
        (unsigned)lv_color_to_u32(lv_obj_get_style_bg_color(o, 0)) & 0xFFFFFF,
        lv_obj_get_style_bg_opa(o, 0), lv_obj_get_style_border_opa(o, 0), (int)lv_obj_get_width(o),
        (int)lv_obj_get_height(o), (int)lv_obj_get_style_transform_rotation(o, 0),
        (int)lv_obj_get_style_transform_scale_x(o, 0),
        (int)lv_obj_get_style_transform_scale_y(o, 0));
    if (!moving) {
        n += snprintf(line + n, sizeof(line) - (size_t)n, " pos=%d,%d translate=%d,%d",
                      (int)lv_obj_get_x(o), (int)lv_obj_get_y(o),
                      (int)lv_obj_get_style_translate_x(o, 0),
                      (int)lv_obj_get_style_translate_y(o, 0));
    }
    if (lv_obj_check_type(o, &lv_image_class)) {
        n += snprintf(line + n, sizeof(line) - (size_t)n, " img=%d/%d recolor=%d",
                      (int)lv_image_get_rotation(o), (int)lv_image_get_scale(o),
                      lv_obj_get_style_image_recolor_opa(o, 0));
    } else if (lv_obj_check_type(o, &lv_label_class)) {
        n += snprintf(line + n, sizeof(line) - (size_t)n, " text='%s'", lv_label_get_text(o));
    } else if (lv_obj_check_type(o, &lv_arc_class)) {
        n += snprintf(line + n, sizeof(line) - (size_t)n, " angles=%d-%d",
                      (int)lv_arc_get_angle_start(o), (int)lv_arc_get_angle_end(o));
    }
    n += snprintf(line + n, sizeof(line) - (size_t)n, "\n");
    if (*len + (size_t)n + 1 > *cap) {
        *cap = (*cap + (size_t)n + 1) * 2;
        *buf = realloc(*buf, *cap);
    }
    memcpy(*buf + *len, line, (size_t)n + 1);
    *len += (size_t)n;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        char sub[64];
        snprintf(sub, sizeof(sub), "%s/%u", path, (unsigned)i);
        dump_obj(lv_obj_get_child(o, (int32_t)i), sub, buf, len, cap);
    }
}

char *kuboli_snapshot(void)
{
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    lv_obj_t *root = p.body ? lv_obj_get_parent(p.body) : NULL;
    char *buf = NULL;
    size_t len = 0, cap = 0;
    if (root) {
        dump_obj(root, "kuboli", &buf, &len, &cap);
    }
    return buf ? buf : strdup("");
}

void expect_same_look(const char *ctx, const char *before)
{
    char *after = kuboli_snapshot();
    if (strcmp(before, after) != 0) {
        /* report the first lines that differ */
        const char *a = before, *b = after;
        int shown = 0;
        while (*a && *b && shown < 6) {
            const char *ea = strchr(a, '\n'), *eb = strchr(b, '\n');
            const size_t la = ea ? (size_t)(ea - a) : strlen(a),
                         lb = eb ? (size_t)(eb - b) : strlen(b);
            if (la != lb || strncmp(a, b, la) != 0) {
                sim_fail(ctx, 0, "not back to normal:\n  before %.*s\n  after  %.*s", (int)la, a,
                         (int)lb, b);
                shown++;
            }
            a = ea ? ea + 1 : a + la;
            b = eb ? eb + 1 : b + lb;
        }
        if (!shown) {
            sim_fail(ctx, 0, "not back to normal: objects added or removed");
        }
    }
    free(after);
}

static bool in_tree(lv_obj_t *root, const void *var)
{
    for (lv_obj_t *o = (lv_obj_t *)var; o; o = lv_obj_get_parent(o)) {
        if (o == root) {
            return true;
        }
    }
    return false;
}

const char *kuboli_unrest(void)
{
    static char why[160];
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    if (ui_kuboli_animating() || ui_kuboli_busy()) {
        snprintf(why, sizeof(why), "%s%s (reacting %d)", ui_kuboli_animating() ? "animating " : "",
                 ui_kuboli_busy() ? "busy" : "", p.reacting);
        return why;
    }
    lv_obj_t *root = p.body ? lv_obj_get_parent(p.body) : NULL;
    lv_ll_t *ll = &LV_GLOBAL_DEFAULT()->anim_state.anim_ll;
    for (lv_anim_t *a = lv_ll_get_head(ll); a; a = lv_ll_get_next(ll, a)) {
        if (a->repeat_cnt != LV_ANIM_REPEAT_INFINITE && root && in_tree(root, a->var)) {
            lv_area_t c;
            lv_obj_get_coords((lv_obj_t *)a->var, &c);
            snprintf(why, sizeof(why), "animation of an object at %d,%d, %u ms, %u repeats left",
                     (int)c.x1, (int)c.y1, (unsigned)a->duration, (unsigned)a->repeat_cnt);
            return why;
        }
    }
    return "";
}

bool kuboli_settled(void)
{
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    if (ui_kuboli_animating() || ui_kuboli_busy()) {
        return false;
    }
    lv_obj_t *root = p.body ? lv_obj_get_parent(p.body) : NULL;
    lv_ll_t *ll = &LV_GLOBAL_DEFAULT()->anim_state.anim_ll;
    for (lv_anim_t *a = lv_ll_get_head(ll); a; a = lv_ll_get_next(ll, a)) {
        /* a finite animation of one of Kubolis objects (endless ones: the idle bob, the wobble
         * upside down) */
        if (a->repeat_cnt != LV_ANIM_REPEAT_INFINITE && root && in_tree(root, a->var)) {
            return false;
        }
    }
    return true;
}
