/* Kubolis parts belong together (ADR 0019, step 3): in every stage, theme and position the hat
 * sits on the head, the curl on the baby, the ears at the top, the eyes above the mouth. Parts
 * are compared in the face's own frame, so a face turned by the fall obeys the same rules. */
#define _GNU_SOURCE
#include <math.h>
#include <stdio.h>

#include "sim.h"
#include "ui_kuboli.h"

typedef struct {
    int32_t x, y; /* centre, in the face frame: origin at the body centre, y down, upright */
} fpt_t;

static struct {
    int32_t cx, cy, s;
    uint8_t q;
} f;

static fpt_t face_point(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    int32_t dx = (a.x1 + a.x2) / 2 - f.cx, dy = (a.y1 + a.y2) / 2 - f.cy;
    if (lv_obj_check_type(o, &lv_arc_class)) { /* the stroke, not the circle around it */
        int32_t start = (int32_t)lv_arc_get_angle_start(o), end = (int32_t)lv_arc_get_angle_end(o);
        if (end < start) {
            end += 360;
        }
        const double mid = (start + end) / 2.0 * M_PI / 180.0; /* clockwise from 3 o'clock */
        const double r = lv_area_get_width(&a) / 2.0;
        dx += (int32_t)lround(r * cos(mid));
        dy += (int32_t)lround(r * sin(mid));
    }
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

#define CHECK(cond, ...)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            char what_[160];                                                                       \
            snprintf(what_, sizeof(what_), __VA_ARGS__);                                           \
            sim_fail(ctx, 0, "Kuboli: %s (stage %d, theme %d, turned %d)", what_, (int)p.stage,    \
                     (int)p.theme, (int)p.orient);                                                 \
        }                                                                                          \
    } while (0)

void check_kuboli(const char *ctx, bool want_hat)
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
    /* the party hat on the head, turned with the face */
    CHECK(!want_hat == !p.hat, "the party hat is %s", p.hat ? "on (no birthday)" : "missing");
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
    /* the baby's curl (also under the hat, user 2026-10-21), not with theme ears */
    const bool ears =
        p.theme == PET_THEME_HAMSTER || p.theme == PET_THEME_KITTEN || p.theme == PET_THEME_PUPPY;
    const bool want_curl = p.stage == PET_STAGE_BABY && !ears;
    CHECK(!want_curl == !p.curl, "the curl is %s", p.curl ? "shown" : "missing");
    if (p.curl) {
        const fpt_t c = face_point(p.curl);
        CHECK(c.y < top + s / 5 && c.y > top - s / 3, "the curl is not at the top (%d)", (int)c.y);
    }
    /* theme ears: at the top (floppy ones hang at the sides), left and right */
    CHECK(!ears == !(p.ear[0] && p.ear[1]), "the ears are %s", ears ? "missing" : "shown");
    if (ears && p.ear[0] && p.ear[1]) {
        const fpt_t l = face_point(p.ear[0]), r = face_point(p.ear[1]);
        CHECK(l.x < -s / 5 && r.x > s / 5, "the ears are not left and right (%d, %d)", (int)l.x,
              (int)r.x);
        CHECK(l.y < s / 10 && r.y < s / 10, "the ears are not at the top (%d, %d)", (int)l.y,
              (int)r.y);
    }
}
