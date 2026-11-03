/* Automatic checks of the simulator's tests (ADR 0019): run on every screenshot, so a cut-off
 * hat or a hint over the PIN dots is found without looking at the PNG files. */
#include "sim_check.h"

#include <stdio.h>
#include <string.h>

#include "sim.h"

/* LVGL's private API (lv_obj_draw_private.h): what an object draws beyond its area */
int32_t lv_obj_get_ext_draw_size(const lv_obj_t *obj);

#define MAX_ITEMS 256
#define SLACK 1 /* px: rounding of transformed areas */

typedef struct {
    lv_obj_t *obj;
    lv_area_t area; /* on the screen, transformed */
    int order;      /* drawing order: later ones cover earlier ones */
} item_t;

static struct {
    const char *shot;
    item_t text[MAX_ITEMS], button[MAX_ITEMS], opaque[MAX_ITEMS], drawn[MAX_ITEMS];
    int texts, buttons, opaques, drawns, order;
} c;

/* ui_mark_free(): leaves its parent or the screen on purpose */
static bool free_to_leave(lv_obj_t *o)
{
    for (lv_obj_t *p = o; p; p = lv_obj_get_parent(p)) {
        if (lv_obj_is_state_user_1(p)) {
            return true;
        }
    }
    return false;
}

static bool visible(lv_obj_t *o)
{
    for (lv_obj_t *p = o; p; p = lv_obj_get_parent(p)) {
        if (lv_obj_is_hidden(p) || lv_obj_get_style_opa(p, 0) <= LV_OPA_MIN) {
            return false;
        }
    }
    return true;
}

/* does the object itself draw something (not only its children)? */
static bool draws(lv_obj_t *o)
{
    if (lv_obj_check_type(o, &lv_label_class)) {
        const char *t = lv_label_get_text(o);
        return t && t[0] && lv_obj_get_style_text_opa(o, 0) > LV_OPA_MIN;
    }
    if (lv_obj_check_type(o, &lv_image_class)) {
        return lv_obj_get_style_image_opa(o, 0) > LV_OPA_MIN;
    }
    if (lv_obj_check_type(o, &lv_arc_class) || lv_obj_check_type(o, &lv_line_class)) {
        return true;
    }
    if (lv_obj_get_style_bg_opa(o, 0) > LV_OPA_MIN) {
        return true;
    }
    return lv_obj_get_style_border_width(o, 0) > 0 &&
           lv_obj_get_style_border_opa(o, 0) > LV_OPA_MIN;
}

static void describe(lv_obj_t *o, char *buf, size_t len)
{
    const char *kind = lv_obj_check_type(o, &lv_label_class)    ? "label"
                       : lv_obj_check_type(o, &lv_button_class) ? "button"
                       : lv_obj_check_type(o, &lv_image_class)  ? "image"
                                                                : "obj";
    const char *text = "";
    if (lv_obj_check_type(o, &lv_label_class)) {
        text = lv_label_get_text(o);
    } else {
        for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
            lv_obj_t *ch = lv_obj_get_child(o, (int32_t)i);
            if (lv_obj_check_type(ch, &lv_label_class)) {
                text = lv_label_get_text(ch);
                break;
            }
        }
    }
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    int depth = 0;
    for (lv_obj_t *p = lv_obj_get_parent(o); p; p = lv_obj_get_parent(p)) {
        depth++;
    }
    snprintf(buf, len, "%s '%.40s' (%d,%d)-(%d,%d) depth %d, index %d", kind, text, (int)a.x1,
             (int)a.y1, (int)a.x2, (int)a.y2, depth, (int)lv_obj_get_index(o));
}

static void area_of(lv_obj_t *o, lv_area_t *a)
{
    lv_obj_get_coords(o, a);
    lv_obj_get_transformed_area(o, a, LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
}

/* the drawn text of a label, which can be narrower than the label */
static void text_area(lv_obj_t *label, lv_area_t *out)
{
    lv_area_t a;
    lv_obj_get_content_coords(label, &a);
    lv_point_t size;
    lv_text_get_size(&size, lv_label_get_text(label), lv_obj_get_style_text_font(label, 0),
                     lv_obj_get_style_text_letter_space(label, 0),
                     lv_obj_get_style_text_line_space(label, 0), lv_area_get_width(&a),
                     LV_TEXT_FLAG_NONE);
    const lv_text_align_t align = lv_obj_get_style_text_align(label, 0);
    int32_t x1 = a.x1;
    if (align == LV_TEXT_ALIGN_CENTER) {
        x1 = a.x1 + (lv_area_get_width(&a) - size.x) / 2;
    } else if (align == LV_TEXT_ALIGN_RIGHT) {
        x1 = a.x2 + 1 - size.x;
    }
    /* roughly the ink: without the room above the capitals and below the base line */
    const lv_font_t *font = lv_obj_get_style_text_font(label, 0);
    const int32_t above = font->line_height / 6, below = font->base_line / 2;
    *out = (lv_area_t){x1, a.y1 + above, x1 + size.x - 1, a.y1 + size.y - 1 - below};
}

static bool inside(const lv_area_t *a, const lv_area_t *clip)
{
    return a->x1 >= clip->x1 - SLACK && a->y1 >= clip->y1 - SLACK && a->x2 <= clip->x2 + SLACK &&
           a->y2 <= clip->y2 + SLACK;
}

static bool scrolls(lv_obj_t *p)
{
    return lv_obj_check_type(p, &lv_roller_class) ||
           (lv_obj_is_scrollable(p) &&
            (lv_obj_get_scroll_top(p) > 0 || lv_obj_get_scroll_bottom(p) > 0 ||
             lv_obj_get_scroll_left(p) > 0 || lv_obj_get_scroll_right(p) > 0));
}

/* moved by a running animation: its own, or a sibling's (Kubolis body animations move the hat,
 * curl and ears beside it, set_ty in ui_kuboli.c) */
static bool moved_by_anim(lv_obj_t *o)
{
    if (lv_anim_get(o, NULL) != NULL) {
        return true;
    }
    lv_obj_t *p = lv_obj_get_parent(o);
    for (uint32_t i = 0; p && i < lv_obj_get_child_count(p); i++) {
        if (lv_anim_get(lv_obj_get_child(p, (int32_t)i), NULL) != NULL) {
            return true;
        }
    }
    return false;
}

static void check_clipped(lv_obj_t *o, const lv_area_t *a)
{
    const lv_area_t screen = {0, 0, W - 1, H - 1};
    char what[160];
    if (free_to_leave(o)) {
        return;
    }
    if (!inside(a, &screen)) {
        describe(o, what, sizeof(what));
        sim_fail(c.shot, 0, "cut off by the screen edge: %s", what);
        return;
    }
    for (lv_obj_t *p = lv_obj_get_parent(o); p && lv_obj_get_parent(p); p = lv_obj_get_parent(p)) {
        if (scrolls(p)) {
            return; /* rollers and lists show only part of their content */
        }
        /* as LVGL 9.6 draws (lv_refr.c, refr_obj): children are clipped to the parent, with
         * overflow_visible only to the parent plus its extra draw size (shadow, outline) */
        lv_area_t pa;
        lv_obj_get_coords(p, &pa);
        if (lv_obj_is_overflow_visible(p)) {
            const int32_t ext = lv_obj_get_ext_draw_size(p);
            pa.x1 -= ext;
            pa.y1 -= ext;
            pa.x2 += ext;
            pa.y2 += ext;
        }
        lv_obj_get_transformed_area(p, &pa, LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
        if (!inside(a, &pa)) {
            char parent[160];
            describe(o, what, sizeof(what));
            describe(p, parent, sizeof(parent));
            sim_fail(c.shot, 0, "cut off by its parent: %s in %s", what, parent);
            return;
        }
    }
}

static bool intersect(lv_area_t *out, const lv_area_t *a, const lv_area_t *b)
{
    *out = (lv_area_t){LV_MAX(a->x1, b->x1), LV_MAX(a->y1, b->y1), LV_MIN(a->x2, b->x2),
                       LV_MIN(a->y2, b->y2)};
    return out->x1 <= out->x2 && out->y1 <= out->y2;
}

static bool related(lv_obj_t *a, lv_obj_t *b)
{
    for (lv_obj_t *p = a; p; p = lv_obj_get_parent(p)) {
        if (p == b) {
            return true;
        }
    }
    for (lv_obj_t *p = b; p; p = lv_obj_get_parent(p)) {
        if (p == a) {
            return true;
        }
    }
    return false;
}

static void walk(lv_obj_t *o)
{
    if (!visible(o)) {
        return;
    }
    c.order++;
    /* an animation that ended away from its rest (the shaking star counter stayed 8 px left);
     * objects that something still animates, or ui_mark_free() ones, may be off */
    if ((lv_obj_get_style_translate_x(o, 0) != 0 || lv_obj_get_style_translate_y(o, 0) != 0) &&
        !lv_obj_is_pressed(o) && !lv_obj_is_state_user_3(o) && !free_to_leave(o) &&
        !moved_by_anim(o)) {
        char what[160];
        describe(o, what, sizeof(what));
        sim_fail(c.shot, 0, "left offset %d,%d without animation: %s",
                 (int)lv_obj_get_style_translate_x(o, 0), (int)lv_obj_get_style_translate_y(o, 0),
                 what);
    }
    if (draws(o)) {
        lv_area_t a;
        area_of(o, &a);
        check_clipped(o, &a);
        /* overlaps count once things are fully shown, not while they fade in or out */
        const bool settled = lv_obj_get_style_opa_recursive(o, 0) >= LV_OPA_COVER;
        if (settled && lv_obj_check_type(o, &lv_label_class) && c.texts < MAX_ITEMS) {
            c.text[c.texts] = (item_t){.obj = o, .order = c.order};
            text_area(o, &c.text[c.texts].area);
            c.texts++;
        }
        /* a faint glow is no mark */
        const bool mark =
            !lv_obj_check_type(o, &lv_label_class) &&
            (lv_obj_get_style_bg_opa(o, 0) >= LV_OPA_50 || !lv_obj_check_type(o, &lv_obj_class) ||
             lv_obj_get_style_border_width(o, 0) > 0);
        if (settled && mark && c.drawns < MAX_ITEMS) {
            c.drawn[c.drawns++] = (item_t){.obj = o, .area = a, .order = c.order};
        }
        if (settled && lv_obj_get_style_bg_opa(o, 0) >= LV_OPA_COVER && c.opaques < MAX_ITEMS) {
            c.opaque[c.opaques++] = (item_t){.obj = o, .area = a, .order = c.order};
        }
    }
    if (lv_obj_check_type(o, &lv_button_class) && c.buttons < MAX_ITEMS) {
        c.button[c.buttons] = (item_t){.obj = o, .order = c.order};
        area_of(o, &c.button[c.buttons].area);
        c.buttons++;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        walk(lv_obj_get_child(o, (int32_t)i));
    }
}

/* fully covered by an opaque object drawn later (e.g. the star counter under a bubble) */
static bool covered(const item_t *it)
{
    for (int i = 0; i < c.opaques; i++) {
        const item_t *o = &c.opaque[i];
        if (o->order > it->order && !related(o->obj, it->obj) && inside(&it->area, &o->area)) {
            return true;
        }
    }
    return false;
}

static void check_overlaps(item_t *items, int n, const char *what)
{
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            lv_area_t common;
            if (related(items[i].obj, items[j].obj) || covered(&items[i]) || covered(&items[j]) ||
                !intersect(&common, &items[i].area, &items[j].area) ||
                lv_area_get_width(&common) <= SLACK || lv_area_get_height(&common) <= SLACK) {
                continue;
            }
            char a[160], b[160];
            describe(items[i].obj, a, sizeof(a));
            describe(items[j].obj, b, sizeof(b));
            sim_fail(c.shot, 0, "%s overlap: %s and %s", what, a, b);
        }
    }
}

/* text over a mark (the PIN dots under a long hint, user 2026-10-21); a mark that holds the whole
 * text is its background (a panel, a bubble) */
static bool marked_overlay(lv_obj_t *o)
{
    for (lv_obj_t *p = o; p; p = lv_obj_get_parent(p)) {
        if (lv_obj_is_state_user_2(p)) {
            return true;
        }
    }
    return false;
}

/* is the common part of a (drawn first) and b hidden under something opaque in between, such as
 * the bubble behind its own text (the party hat under a bubble)? */
static bool separated(const item_t *a, const item_t *b, const lv_area_t *common)
{
    for (int i = 0; i < c.opaques; i++) {
        const item_t *o = &c.opaque[i];
        if (o->order > a->order && o->obj != a->obj && o->obj != b->obj &&
            !related(o->obj, a->obj) && inside(common, &o->area)) {
            return true;
        }
    }
    return false;
}

static void check_text_on_marks(void)
{
    for (int i = 0; i < c.texts; i++) {
        const item_t *t = &c.text[i];
        if (covered(t) || marked_overlay(t->obj)) {
            continue;
        }
        for (int j = 0; j < c.drawns; j++) {
            const item_t *d = &c.drawn[j];
            lv_area_t common;
            if (related(t->obj, d->obj) || covered(d) || inside(&t->area, &d->area) ||
                !intersect(&common, &t->area, &d->area) || lv_area_get_width(&common) <= SLACK ||
                lv_area_get_height(&common) <= SLACK) {
                continue;
            }
            const bool t_first = t->order < d->order;
            if (separated(t_first ? t : d, t_first ? d : t, &common)) {
                continue;
            }
            char a[160], b[160];
            describe(t->obj, a, sizeof(a));
            describe(d->obj, b, sizeof(b));
            sim_fail(c.shot, 0, "text over a mark: %s over %s", a, b);
        }
    }
}

/* an opaque panel over the whole display hides what lies below it */
static bool covers_display(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    return visible(o) && lv_obj_get_style_bg_opa(o, 0) >= LV_OPA_COVER && a.x1 <= 0 && a.y1 <= 0 &&
           a.x2 >= W - 1 && a.y2 >= H - 1;
}

/* text in a framed button keeps some air to the frame ("Abbrechen" touched it) */
#define TEXT_AIR 4
static void check_crowded(void)
{
    for (int i = 0; i < c.texts; i++) {
        lv_obj_t *b = lv_obj_get_parent(c.text[i].obj);
        if (!b || !lv_obj_check_type(b, &lv_button_class)) {
            continue;
        }
        const int32_t border = lv_obj_get_style_border_width(b, 0);
        if (border <= 0 || lv_obj_get_style_border_opa(b, 0) <= LV_OPA_MIN) {
            continue;
        }
        lv_area_t a;
        lv_obj_get_coords(b, &a);
        const lv_area_t *t = &c.text[i].area;
        const int32_t left = t->x1 - (a.x1 + border), right = (a.x2 - border) - t->x2;
        if (left < TEXT_AIR || right < TEXT_AIR) {
            char what[160];
            describe(c.text[i].obj, what, sizeof(what));
            sim_fail(c.shot, 0, "text crowds its button frame (%d / %d px): %s", (int)left,
                     (int)right, what);
        }
    }
}

static void check_layer(lv_obj_t *layer)
{
    c.texts = c.buttons = c.opaques = c.drawns = c.order = 0;
    /* only the topmost opaque full-screen child and what is above it are visible */
    int32_t first = 0;
    for (int32_t i = (int32_t)lv_obj_get_child_count(layer) - 1; i >= 0; i--) {
        if (covers_display(lv_obj_get_child(layer, i))) {
            first = i;
            break;
        }
    }
    for (uint32_t i = (uint32_t)first; i < lv_obj_get_child_count(layer); i++) {
        walk(lv_obj_get_child(layer, (int32_t)i));
    }
    check_overlaps(c.text, c.texts, "text");
    check_crowded();
    check_text_on_marks();
    check_overlaps(c.button, c.buttons, "button");
}

/* The display corners are round, radius about 78 px (docs/hardware.md, measured 2026-11-03):
 * what is drawn there cannot be seen (the charging bolt was cut). A pixel there that is not
 * black fails the shot, unless only objects that may leave the screen on purpose cover it. */
#define CORNER_R 78

static bool in_corner(int32_t x, int32_t y)
{
    const int32_t dx = x < CORNER_R           ? CORNER_R - x
                       : x > W - 1 - CORNER_R ? x - (W - 1 - CORNER_R)
                                              : 0;
    const int32_t dy = y < CORNER_R           ? CORNER_R - y
                       : y > H - 1 - CORNER_R ? y - (H - 1 - CORNER_R)
                                              : 0;
    return dx && dy && dx * dx + dy * dy > CORNER_R * CORNER_R;
}

/* the last-drawn visible object that draws at this point and must stay on the screen */
static lv_obj_t *drawn_at(lv_obj_t *o, int32_t x, int32_t y)
{
    if (!visible(o)) {
        return NULL;
    }
    lv_obj_t *hit = NULL;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        lv_obj_t *h = drawn_at(lv_obj_get_child(o, (int32_t)i), x, y);
        hit = h ? h : hit;
    }
    if (hit) {
        return hit;
    }
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    lv_obj_get_transformed_area(o, &a, LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
    const bool at = x >= a.x1 && x <= a.x2 && y >= a.y1 && y <= a.y2;
    return at && lv_obj_get_parent(o) && draws(o) && !free_to_leave(o) ? o : NULL;
}

static void check_corners(void)
{
    for (int corner = 0; corner < 4; corner++) {
        const int32_t x0 = corner & 1 ? W - CORNER_R : 0, y0 = corner & 2 ? H - CORNER_R : 0;
        for (int32_t y = y0; y < y0 + CORNER_R; y++) {
            for (int32_t x = x0; x < x0 + CORNER_R; x++) {
                const lv_color_t px = sim_pixel(x, y);
                if (!in_corner(x, y) || px.red + px.green + px.blue < 60) {
                    continue;
                }
                lv_obj_t *o = drawn_at(lv_layer_top(), x, y);
                if (!o) {
                    o = drawn_at(lv_screen_active(), x, y);
                }
                if (o) {
                    char what[160];
                    describe(o, what, sizeof(what));
                    sim_fail(c.shot, 0, "drawn in the round display corner at %d,%d: %s", (int)x,
                             (int)y, what);
                    return;
                }
            }
        }
    }
}

void sim_check_screen(const char *shot)
{
    c.shot = shot;
    if (!sim_display_on()) {
        return;
    }
    lv_obj_t *top = lv_layer_top();
    bool covered = false;
    for (uint32_t i = 0; i < lv_obj_get_child_count(top); i++) {
        covered |= covers_display(lv_obj_get_child(top, (int32_t)i));
    }
    if (!covered) {
        check_layer(lv_screen_active());
    }
    check_layer(top);
    check_corners();
}

void sim_check_end(void)
{
}
