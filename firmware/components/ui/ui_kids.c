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
#define TRY_SIZE 130 /* the body in the look preview */
#define TRY_Y                                                                                      \
    81 /* the preview's top (it has room for ears above the body): the body from y 120             \
        */
#define BUY_W 160
#define BUY_H 58
#define BUY_Y 268
#define BUY_COLOR 0x3FBF6A

static struct {
    ui_kids_t k;
    lv_obj_t *panel, *count, *hint, *tile[PET_THEME_COUNT], *lock[PET_THEME_COUNT];
    lv_timer_t *close_timer;
    /* the look preview (user, 2026-11-06, mockup V1): Kuboli in a locked look and a buy button */
    lv_obj_t *try_box, *buy, *buy_star, *buy_price;
    int trying; /* the look shown, -1: the tiles */
} m;

static void try_end(void);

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
    if (m.trying >= 0 && !m.close_timer) { /* from the preview back to all looks */
        try_end();
        hint("", UI_COLOR_MUTED);
        return;
    }
    ui_kids_close();
}

static void show_tiles(bool on)
{
    for (int t = 0; t < PET_THEME_COUNT; t++) {
        lv_obj_set_hidden(m.tile[t], !on);
    }
}

/* puts on look t (unlocked: just bought), or says why not today */
static void choose(pet_theme_t t, bool unlocked)
{
    pet_state_t *s = m.k.pet;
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

static void try_end(void)
{
    if (m.try_box) {
        lv_obj_delete(m.try_box);
        m.try_box = m.buy = m.buy_star = m.buy_price = NULL;
    }
    m.trying = -1;
    show_tiles(true);
}

static void buy_cb(lv_event_t *e)
{
    (void)e;
    if (m.close_timer || m.trying < 0) {
        return;
    }
    const pet_theme_t t = (pet_theme_t)m.trying;
    if (pet_unlock_theme(m.k.pet, t) != PET_RESULT_OK) {
        shake(m.buy); /* the missing stars are written below it */
        shake(lv_obj_get_parent(m.count));
        sound(UI_SOUND_NO);
        return;
    }
    try_end(); /* the stars are spent (user: the counter goes down by the price) */
    update();
    if (m.k.changed) {
        m.k.changed();
    }
    choose(t, true);
}

/* the preview of a locked look: Kuboli wearing it, the price on a buy button (green when the
 * stars suffice, else grey with the stars still missing below it) */
static void try_look(pet_theme_t t)
{
    const pet_state_t *s = m.k.pet;
    const int price = pet_theme_price(t);
    const bool enough = (int)s->stars >= price;
    m.trying = t;
    show_tiles(false);
    m.try_box = lv_obj_create(m.panel);
    lv_obj_remove_style_all(m.try_box);
    lv_obj_set_scrollable(m.try_box, false);
    lv_obj_set_clickable(m.try_box, false);
    lv_obj_set_size(m.try_box, LV_PCT(100), BUY_Y + BUY_H);
    lv_obj_t *pic = ui_kuboli_preview(m.try_box, t, pet_stage(s), TRY_SIZE);
    lv_obj_align(pic, LV_ALIGN_TOP_MID, 0, TRY_Y);
    m.buy = lv_button_create(m.try_box);
    lv_obj_remove_style_all(m.buy);
    lv_obj_set_size(m.buy, BUY_W, BUY_H);
    lv_obj_align(m.buy, LV_ALIGN_TOP_MID, 0, BUY_Y);
    lv_obj_set_style_radius(m.buy, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(m.buy, lv_color_hex(enough ? BUY_COLOR : UI_COLOR_LINE), 0);
    lv_obj_set_style_bg_opa(m.buy, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(m.buy, lv_color_hex(UI_COLOR_PANEL), LV_STATE_PRESSED);
    lv_obj_add_event_cb(m.buy, buy_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_flex_flow(m.buy, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(m.buy, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(m.buy, 8, 0);
    m.buy_star = lv_image_create(m.buy);
    lv_image_set_src(m.buy_star, &icon_star_24);
    lv_obj_set_style_image_recolor(m.buy_star, lv_color_hex(enough ? 0xFFFFFF : UI_COLOR_MUTED), 0);
    lv_obj_set_style_image_recolor_opa(m.buy_star, LV_OPA_COVER, 0);
    m.buy_price = lv_label_create(m.buy);
    lv_obj_set_style_text_font(m.buy_price, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(m.buy_price, lv_color_hex(enough ? 0xFFFFFF : UI_COLOR_MUTED), 0);
    lv_label_set_text_fmt(m.buy_price, "%d", price);
    const int missing = price - (int)s->stars;
    if (enough) {
        hint("", UI_COLOR_MUTED);
    } else if (missing == 1) {
        hint(txt(TXT_THEME_MISSING_ONE), UI_COLOR_MUTED);
    } else {
        lv_label_set_text_fmt(m.hint, txt(TXT_THEME_MISSING), missing);
        lv_obj_set_style_text_color(m.hint, lv_color_hex(UI_COLOR_MUTED), 0);
    }
}

static void tile_cb(lv_event_t *e)
{
    if (m.close_timer || m.trying >= 0) {
        return; /* closing already, or the preview is shown */
    }
    const pet_theme_t t = (pet_theme_t)(uintptr_t)lv_event_get_user_data(e);
    if (!pet_theme_unlocked(m.k.pet, t)) {
        try_look(t); /* not bought at the first tap (user, 2026-11-06) */
        return;
    }
    choose(t, false);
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
    m.trying = -1;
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
    m.try_box = m.buy = m.buy_star = m.buy_price = NULL;
    m.trying = -1;
    if (m.k.closed) {
        m.k.closed();
    }
}

int ui_kids_debug_trying(void)
{
    return m.panel ? m.trying : -1;
}

lv_obj_t *ui_kids_debug_buy(void)
{
    return m.buy;
}
