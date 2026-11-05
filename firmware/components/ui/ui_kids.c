#include "ui_kids.h"

#include "assets/ui_icons.h"
#include "texts.h"
#include "ui_fonts.h"
#include "ui_kuboli.h"
#include "ui_theme.h"

#define TILE 98
#define TILE_GAP 10
#define TILES_Y 118
#define PREVIEW 58          /* body size of the Kuboli in a tile */
#define CLOSE_AFTER_MS 1200 /* a new look: the menu closes by itself and Kuboli wears it */
#define STAR_COLOR UI_COLOR_ENERGY
#define LOCK_OPA 165 /* the dark picture of a locked theme (user: visible before unlocking) */

static struct {
    ui_kids_t k;
    lv_obj_t *panel, *count, *hint, *tile[PET_THEME_COUNT], *lock[PET_THEME_COUNT];
    lv_timer_t *close_timer;
} m;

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

static void update(void)
{
    const pet_state_t *s = m.k.pet;
    lv_label_set_text_fmt(m.count, "%u", (unsigned)s->stars);
    for (int t = 0; t < PET_THEME_COUNT; t++) {
        const bool on = t == s->theme;
        lv_obj_set_style_border_color(m.tile[t], lv_color_hex(on ? STAR_COLOR : UI_COLOR_LINE), 0);
        lv_obj_set_style_border_width(m.tile[t], on ? 5 : 3, 0);
        if (pet_theme_unlocked(s, (pet_theme_t)t)) {
            lv_obj_set_hidden(m.lock[t], true);
        } else {
            lv_obj_set_hidden(m.lock[t], false);
        }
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
    ui_kids_close();
}

static void tile_cb(lv_event_t *e)
{
    if (m.close_timer) {
        return; /* closing already */
    }
    const pet_theme_t t = (pet_theme_t)(uintptr_t)lv_event_get_user_data(e);
    pet_state_t *s = m.k.pet;
    bool unlocked = false;
    if (!pet_theme_unlocked(s, t)) {
        if (pet_unlock_theme(s, t) != PET_RESULT_OK) {
            lv_label_set_text_fmt(m.hint, txt(TXT_THEME_PRICE), pet_theme_price(t));
            lv_obj_set_style_text_color(m.hint, lv_color_hex(UI_COLOR_MUTED), 0);
            shake(m.tile[t]);
            shake(lv_obj_get_parent(m.count));
            sound(UI_SOUND_NO);
            return;
        }
        unlocked = true; /* the stars are spent (user: the counter goes down by the price) */
        update();
        if (m.k.changed) {
            m.k.changed();
        }
    }
    if (t == s->theme) {
        ui_kids_close(); /* already wearing it */
        return;
    }
    if (pet_select_theme(s, m.k.cfg, t, m.k.now_utc) == PET_RESULT_TOMORROW) {
        if (unlocked) {
            sound(UI_SOUND_HAPPY);
            hint(txt(TXT_THEME_NEW_TOMORROW), STAR_COLOR);
        } else {
            sound(UI_SOUND_NO);
            shake(m.tile[t]);
            hint(txt(TXT_THEME_TOMORROW), UI_COLOR_MUTED);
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

void ui_kids_open(const ui_kids_t *k)
{
    if (m.panel || !k || !k->pet || !k->cfg) {
        return;
    }
    m.k = *k;
    m.panel = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(m.panel);
    lv_obj_set_scrollable(m.panel, false);
    lv_obj_set_size(m.panel, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(m.panel, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_opa(m.panel, LV_OPA_COVER, 0);

    m.count = star_count(m.panel, &icon_star_64, 12);
    lv_obj_align(lv_obj_get_parent(m.count), LV_ALIGN_TOP_MID, 0, 34);

    const pet_stage_t stage = pet_stage(m.k.pet);
    for (int t = 0; t < PET_THEME_COUNT; t++) {
        const int row = t < 4 ? 0 : 1, col = t < 4 ? t : t - 4, n = row ? 3 : 4;
        lv_obj_t *tile = m.tile[t] = lv_button_create(m.panel);
        lv_obj_remove_style_all(tile);
        lv_obj_set_scrollable(tile, false);
        lv_obj_set_size(tile, TILE, TILE);
        lv_obj_align(tile, LV_ALIGN_TOP_MID, (2 * col - (n - 1)) * (TILE + TILE_GAP) / 2,
                     TILES_Y + row * (TILE + TILE_GAP));
        lv_obj_set_style_radius(tile, 22, 0);
        lv_obj_set_style_bg_color(tile, lv_color_hex(UI_COLOR_PANEL), 0);
        lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(tile, lv_color_hex(UI_COLOR_LINE), LV_STATE_PRESSED);
        lv_obj_add_event_cb(tile, tile_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)t);
        lv_obj_t *pic = ui_kuboli_preview(tile, (pet_theme_t)t, stage, PREVIEW);
        lv_obj_align(pic, LV_ALIGN_CENTER, 0, -2);
        lv_obj_t *lock = m.lock[t] = lv_obj_create(tile); /* dark veil with the price */
        lv_obj_remove_style_all(lock);
        lv_obj_set_scrollable(lock, false);
        lv_obj_set_clickable(lock, false);
        lv_obj_set_size(lock, LV_PCT(100), LV_PCT(100));
        lv_obj_set_style_bg_color(lock, lv_color_hex(UI_COLOR_BG), 0);
        lv_obj_set_style_bg_opa(lock, LOCK_OPA, 0);
        lv_obj_set_style_radius(lock, 22, 0); /* no clip_corner: that needs a layer per tile */
        ui_mark_overlay(lock);
        lv_obj_t *price = star_count(lock, &icon_star_24, 4);
        lv_label_set_text_fmt(price, "%d", pet_theme_price((pet_theme_t)t));
        lv_obj_center(lv_obj_get_parent(price));
    }

    m.hint = lv_label_create(m.panel);
    lv_obj_set_width(m.hint, 400);
    lv_obj_set_style_text_font(m.hint, &kuboli_font_24, 0);
    lv_obj_set_style_text_align(m.hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(m.hint, LV_ALIGN_TOP_MID, 0, TILES_Y + 2 * (TILE + TILE_GAP) + 8);
    hint("", UI_COLOR_MUTED);

    lv_obj_t *close = lv_button_create(m.panel);
    lv_obj_remove_style_all(close);
    lv_obj_set_size(close, 72, 72);
    lv_obj_align(close, LV_ALIGN_BOTTOM_MID, 0, -26);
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
    if (m.k.closed) {
        m.k.closed();
    }
}
