#include "ui_kids.h"

#include <string.h>

#include "assets/ui_icons.h"
#include "texts.h"
#include "ui_fonts.h"
#include "ui_kuboli.h"
#include "ui_theme.h"

#define TILE 98
#define TILE_GAP 10
#define ROW_ANIMALS_Y 118
#define ROW_COLORS_Y 236
#define PREVIEW 58          /* body size of the Kuboli in a tile */
#define CLOSE_AFTER_MS 1200 /* a new look: the menu closes by itself and Kuboli wears it */
#define STAR_COLOR UI_COLOR_ENERGY
#define LOCK_OPA 115 /* the veil with the price: the colour behind it stays visible */
#define BTN_H 72
#define BTN_Y 382
#define OK_X 232
#define OK_W 128 /* with a price; round without */
#define OK_COLOR 0x3FBF6A
#define DOT 18

/* A row of animals and a row of colours (user, 2026-12-03, mockup menu A): every animal is shown in
 * the picked colour, every colour on the picked animal. A tap only tries on; the tick puts the
 * look on, or the price in its place buys what is missing first. */
static struct {
    ui_kids_t k;
    lv_obj_t *panel, *count, *hint, *dot[PET_LOOK_CHANGES];
    lv_obj_t *tile[2][PET_ANIMALS], *pic[2][PET_ANIMALS], *lock[2][PET_ANIMALS];
    lv_obj_t *ok, *ok_tick, *ok_price, *ok_row;
    pet_theme_t animal; /* picked */
    pet_color_t color;
    lv_timer_t *close_timer;
} m;
_Static_assert(PET_ANIMALS == (int)PET_COLOR_COUNT, ""); /* two rows of four */

static void sound(ui_sound_t s)
{
    if (m.k.sound) {
        m.k.sound(s);
    }
}

static void hint(const char *text, uint32_t color)
{
    lv_label_set_text(m.hint, text);
    lv_obj_set_style_text_color(m.hint, lv_color_hex(color), 0);
}

static int dots(void)
{
    return pet_look_changes_left(m.k.pet, m.k.cfg, m.k.now_utc);
}

static bool owned(int row, int n)
{
    return row ? pet_color_unlocked(m.k.pet, (pet_color_t)n)
               : pet_theme_unlocked(m.k.pet, (pet_theme_t)n);
}

static bool worn(void)
{
    return m.animal == m.k.pet->theme && m.color == m.k.pet->color;
}

static void update(void)
{
    const pet_state_t *s = m.k.pet;
    lv_label_set_text_fmt(m.count, "%u", (unsigned)s->stars);
    const int left = dots();
    for (int i = 0; i < PET_LOOK_CHANGES; i++) {
        lv_obj_set_style_bg_color(m.dot[i], lv_color_hex(i < left ? OK_COLOR : UI_COLOR_LINE), 0);
    }
    for (int row = 0; row < 2; row++) {
        for (int n = 0; n < PET_ANIMALS; n++) {
            const bool on = n == (row ? (int)m.color : (int)m.animal);
            lv_obj_t *t = m.tile[row][n];
            lv_obj_set_style_border_color(t, lv_color_hex(on ? STAR_COLOR : UI_COLOR_LINE), 0);
            lv_obj_set_style_border_width(t, on ? 5 : 3, 0);
            if (m.lock[row][n] && owned(row, n)) {
                lv_obj_delete(m.lock[row][n]); /* just bought */
                m.lock[row][n] = NULL;
            }
        }
    }
    const int price = pet_look_price(s, m.animal, m.color);
    /* with no change left a look can still be bought for tomorrow (user, 2026-12-03) */
    const bool can = !worn() && (left > 0 || price > 0) && (int)s->stars >= price;
    lv_obj_set_hidden(m.ok_tick, price > 0);
    lv_obj_set_hidden(m.ok_row, price == 0);
    lv_label_set_text_fmt(m.ok_price, "%d", price);
    lv_obj_set_width(m.ok, price > 0 ? OK_W : BTN_H);
    lv_obj_set_style_bg_color(m.ok, lv_color_hex(can ? OK_COLOR : UI_COLOR_LINE), 0);
}

/* the pictures of one row (0 animals, 1 colours) for the pick */
static void pictures(int row)
{
    const pet_stage_t stage = pet_stage(m.k.pet);
    for (int n = 0; n < PET_ANIMALS; n++) {
        if (m.pic[row][n]) {
            lv_obj_delete(m.pic[row][n]);
        }
        lv_obj_t *p = m.pic[row][n] =
            ui_kuboli_preview(m.tile[row][n], row ? m.animal : (pet_theme_t)n,
                              row ? (pet_color_t)n : m.color, stage, PREVIEW);
        lv_obj_align(p, LV_ALIGN_CENTER, 0, -2);
        lv_obj_move_background(p); /* below the veil with the price */
    }
}

static void shake_x(void *obj, int32_t v)
{
    lv_obj_set_style_translate_x(obj, v, 0);
}

static void shake_done(lv_anim_t *a)
{
    shake_x(a->var, 0); /* the reverse ends at -8: it stayed off to the left */
}

static void shake(lv_obj_t *o)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, o);
    lv_anim_set_exec_cb(&a, shake_x);
    lv_anim_set_values(&a, -8, 8);
    lv_anim_set_duration(&a, 70);
    lv_anim_set_reverse_duration(&a, 70);
    lv_anim_set_repeat_count(&a, 2);
    lv_anim_set_completed_cb(&a, shake_done);
    lv_anim_start(&a);
}

static void close_cb(lv_timer_t *t)
{
    (void)t;
    m.close_timer = NULL;
    ui_kids_close();
}

static void close_btn_cb(lv_event_t *e)
{
    (void)e;
    ui_kids_close(); /* what was only tried on is forgotten */
}

static void say_missing(int missing)
{
    if (missing == 1) {
        hint(txt(TXT_THEME_MISSING_ONE), UI_COLOR_MUTED);
        return;
    }
    lv_label_set_text_fmt(m.hint, txt(TXT_THEME_MISSING), missing);
    lv_obj_set_style_text_color(m.hint, lv_color_hex(UI_COLOR_MUTED), 0);
}

static void ok_cb(lv_event_t *e)
{
    (void)e;
    if (m.close_timer) {
        return;
    }
    if (worn()) {
        ui_kids_close();
        return;
    }
    pet_state_t *s = m.k.pet;
    const int price = pet_look_price(s, m.animal, m.color);
    const pet_result_t r = pet_wear_look(s, m.k.cfg, m.animal, m.color, m.k.now_utc);
    if (r == PET_RESULT_TOMORROW && price > 0) { /* bought, worn tomorrow at the earliest */
        update();
        if (m.k.changed) {
            m.k.changed();
        }
        sound(UI_SOUND_HAPPY);
        hint(txt(TXT_THEME_NEW_TOMORROW), STAR_COLOR);
        return;
    }
    if (r != PET_RESULT_OK) {
        sound(UI_SOUND_NO);
        shake(m.ok);
        if (r == PET_RESULT_TOMORROW) {
            hint(txt(TXT_THEME_TOMORROW), UI_COLOR_MUTED);
        } else {
            shake(lv_obj_get_parent(m.count));
            say_missing(price - (int)s->stars);
        }
        return;
    }
    update();
    if (m.k.changed) {
        m.k.changed();
    }
    sound(UI_SOUND_HAPPY);
    hint(txt(TXT_THEME_CHOSEN), STAR_COLOR);
    m.close_timer = lv_timer_create(close_cb, CLOSE_AFTER_MS, NULL);
    lv_timer_set_repeat_count(m.close_timer, 1);
}

static void tile_cb(lv_event_t *e)
{
    if (m.close_timer) {
        return; /* closing already */
    }
    const int v = (int)(uintptr_t)lv_event_get_user_data(e);
    const int row = v / PET_ANIMALS, n = v % PET_ANIMALS;
    if (n == (row ? (int)m.color : (int)m.animal)) {
        return;
    }
    if (row) {
        m.color = (pet_color_t)n;
    } else {
        m.animal = (pet_theme_t)n;
    }
    pictures(!row); /* the other row shows the pick */
    hint("", UI_COLOR_MUTED);
    update();
}

static lv_obj_t *star_count(lv_obj_t *parent, const lv_image_dsc_t *icon, int32_t gap)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_scrollable(row, false);
    lv_obj_set_clickable(row, false);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, gap, 0);
    lv_obj_t *img = lv_image_create(row);
    lv_image_set_src(img, icon);
    lv_obj_set_style_image_recolor(img, lv_color_hex(STAR_COLOR), 0);
    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
    lv_obj_t *l = lv_label_create(row);
    lv_obj_set_style_text_font(l, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(STAR_COLOR), 0);
    return l;
}

/* The dark veil with the price on a tile, only where something is locked; few objects: the menu is
 * one of the fullest screens for LVGL's heap (2026-12-03). */
static void lock_create(int row, int n)
{
    if (owned(row, n)) {
        return;
    }
    lv_obj_t *lock = m.lock[row][n] =
        lv_obj_get_parent(star_count(m.tile[row][n], &icon_star_24, 4));
    lv_obj_set_size(lock, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(lock, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_opa(lock, LOCK_OPA, 0);
    lv_obj_set_style_radius(lock, 22, 0); /* no clip_corner: that needs a layer per tile */
    ui_mark_overlay(lock);
    lv_label_set_text_fmt(lv_obj_get_child(lock, 1), "%d",
                          pet_theme_price(row ? pet_color_theme((pet_color_t)n) : (pet_theme_t)n));
}

void ui_kids_open(const ui_kids_t *k)
{
    if (m.panel || !k || !k->pet || !k->cfg) {
        return;
    }
    m.k = *k;
    m.animal = (pet_theme_t)k->pet->theme;
    m.color = (pet_color_t)k->pet->color;
    m.panel = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(m.panel);
    lv_obj_set_scrollable(m.panel, false);
    lv_obj_set_size(m.panel, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(m.panel, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_opa(m.panel, LV_OPA_COVER, 0);

    m.count = star_count(m.panel, &icon_star_64, 12);
    lv_obj_align(lv_obj_get_parent(m.count), LV_ALIGN_TOP_MID, 0, 34);
    for (int i = 0; i < PET_LOOK_CHANGES; i++) { /* changes left today */
        lv_obj_t *d = m.dot[i] = lv_obj_create(m.panel);
        lv_obj_remove_style_all(d);
        lv_obj_set_clickable(d, false);
        lv_obj_set_size(d, DOT, DOT);
        lv_obj_set_pos(d, 343 + i * 28, 57);
        lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
    }

    for (int row = 0; row < 2; row++) {
        for (int n = 0; n < PET_ANIMALS; n++) {
            lv_obj_t *tile = m.tile[row][n] = lv_button_create(m.panel);
            lv_obj_remove_style_all(tile);
            lv_obj_set_scrollable(tile, false);
            lv_obj_set_size(tile, TILE, TILE);
            lv_obj_align(tile, LV_ALIGN_TOP_MID,
                         (2 * n - (PET_ANIMALS - 1)) * (TILE + TILE_GAP) / 2,
                         row ? ROW_COLORS_Y : ROW_ANIMALS_Y);
            lv_obj_set_style_radius(tile, 22, 0);
            lv_obj_set_style_bg_color(tile, lv_color_hex(UI_COLOR_PANEL), 0);
            lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
            lv_obj_set_style_bg_color(tile, lv_color_hex(UI_COLOR_LINE), LV_STATE_PRESSED);
            lv_obj_add_event_cb(tile, tile_cb, LV_EVENT_CLICKED,
                                (void *)(uintptr_t)(row * PET_ANIMALS + n));
        }
        pictures(row);
        for (int n = 0; n < PET_ANIMALS; n++) {
            lock_create(row, n);
        }
    }

    m.hint = lv_label_create(m.panel);
    lv_obj_set_width(m.hint, 400);
    lv_obj_set_style_text_font(m.hint, &kuboli_font_24, 0);
    lv_obj_set_style_text_align(m.hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(m.hint, LV_ALIGN_TOP_MID, 0, 344);
    hint("", UI_COLOR_MUTED);

    m.ok = lv_button_create(m.panel);
    lv_obj_remove_style_all(m.ok);
    lv_obj_set_scrollable(m.ok, false);
    lv_obj_set_size(m.ok, BTN_H, BTN_H);
    lv_obj_set_pos(m.ok, OK_X, BTN_Y);
    lv_obj_set_style_radius(m.ok, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(m.ok, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(m.ok, lv_color_hex(UI_COLOR_PANEL), LV_STATE_PRESSED);
    lv_obj_add_event_cb(m.ok, ok_cb, LV_EVENT_CLICKED, NULL);
    m.ok_tick = lv_label_create(m.ok);
    lv_label_set_text(m.ok_tick, LV_SYMBOL_OK);
    lv_obj_set_style_text_font(m.ok_tick, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(m.ok_tick, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(m.ok_tick);
    m.ok_price = star_count(m.ok, &icon_star_24, 8);
    m.ok_row = lv_obj_get_parent(m.ok_price);
    lv_obj_set_style_text_color(m.ok_price, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_image_recolor(lv_obj_get_child(m.ok_row, 0), lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(m.ok_row);

    lv_obj_t *close = lv_button_create(m.panel);
    lv_obj_remove_style_all(close);
    lv_obj_set_size(close, BTN_H, BTN_H);
    lv_obj_set_pos(close, 180 - BTN_H / 2, BTN_Y);
    lv_obj_set_style_radius(close, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(close, lv_color_hex(UI_COLOR_PANEL), 0);
    lv_obj_set_style_bg_opa(close, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(close, lv_color_hex(UI_COLOR_LINE), 0);
    lv_obj_set_style_border_width(close, 3, 0);
    lv_obj_set_style_bg_color(close, lv_color_hex(UI_COLOR_LINE), LV_STATE_PRESSED);
    lv_obj_add_event_cb(close, close_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *x = lv_label_create(close);
    lv_label_set_text(x, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_font(x, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(x, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(x);
    update();
}

bool ui_kids_is_open(void)
{
    return m.panel != NULL;
}

void ui_kids_close(void)
{
    if (!m.panel) {
        return;
    }
    if (m.close_timer) {
        lv_timer_delete(m.close_timer);
        m.close_timer = NULL;
    }
    lv_obj_delete(m.panel);
    m.panel = NULL;
    m.ok = NULL;
    memset(m.pic, 0, sizeof(m.pic));
    memset(m.lock, 0, sizeof(m.lock));
    if (m.k.closed) {
        m.k.closed();
    }
}

lv_obj_t *ui_kids_debug_ok(void)
{
    return m.panel ? m.ok : NULL;
}

void ui_kids_debug_pick(pet_theme_t *animal, pet_color_t *color)
{
    *animal = m.animal;
    *color = m.color;
}

bool ui_kids_debug_can(void)
{
    return m.panel && lv_color_eq(lv_obj_get_style_bg_color(m.ok, 0), lv_color_hex(OK_COLOR));
}

int ui_kids_debug_dots(void)
{
    int n = 0;
    for (int i = 0; m.panel && i < PET_LOOK_CHANGES; i++) {
        n += lv_color_eq(lv_obj_get_style_bg_color(m.dot[i], 0), lv_color_hex(OK_COLOR));
    }
    return n;
}
