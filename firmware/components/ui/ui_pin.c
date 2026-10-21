#include "ui_pin.h"

#include "lvgl.h"
#include "ui_fonts.h"
#include "ui_theme.h"

#define KEY_W 96
#define KEY_H 58
#define KEY_GAP 8
#define DOT 22

static struct {
    lv_obj_t *panel, *title, *hint, *dot[4];
    ui_pin_done_cb_t done;
    char digits[4];
    uint8_t count;
} q;

static void show_dots(void)
{
    for (int i = 0; i < 4; i++) {
        lv_obj_set_style_bg_opa(q.dot[i], i < q.count ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
}

static void key_cb(lv_event_t *e)
{
    const int key = (int)(intptr_t)lv_event_get_user_data(e); /* 0-9, 10 cancel, 11 back */
    if (!q.panel) {
        return;
    }
    if (key == 10) {
        const ui_pin_done_cb_t done = q.done;
        ui_pin_close();
        if (done) {
            done(-1);
        }
        return;
    }
    if (key == 11) {
        if (q.count > 0) {
            q.count--;
        }
        show_dots();
        return;
    }
    if (q.count >= 4) {
        return; /* waiting for the caller */
    }
    q.digits[q.count++] = (char)key;
    show_dots();
    if (q.count == 4 && q.done) {
        q.done(q.digits[0] * 1000 + q.digits[1] * 100 + q.digits[2] * 10 + q.digits[3]);
    }
}

static lv_obj_t *key(lv_obj_t *parent, const char *text, int id)
{
    lv_obj_t *b = lv_button_create(parent);
    lv_obj_set_size(b, KEY_W, KEY_H);
    lv_obj_set_style_bg_color(b, lv_color_hex(UI_COLOR_PANEL), 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(UI_COLOR_LINE), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(b, lv_color_hex(UI_COLOR_LINE), 0);
    lv_obj_set_style_border_width(b, 2, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_add_event_cb(b, key_cb, LV_EVENT_CLICKED, (void *)(intptr_t)id);
    lv_obj_t *l = lv_label_create(b);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(l);
    return b;
}

void ui_pin_open(const char *title, const char *hint, ui_pin_done_cb_t done)
{
    if (q.panel) {
        ui_pin_close();
    }
    q.done = done;
    q.count = 0;
    q.panel = lv_obj_create(lv_layer_top()); /* above the parents' menu */
    lv_obj_remove_style_all(q.panel);
    lv_obj_set_scrollable(q.panel, false);
    lv_obj_set_size(q.panel, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(q.panel, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_opa(q.panel, LV_OPA_COVER, 0);
    q.title = lv_label_create(q.panel);
    lv_obj_set_style_text_font(q.title, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(q.title, lv_color_hex(UI_COLOR_BODY_TOP), 0);
    lv_obj_align(q.title, LV_ALIGN_TOP_MID, 0, 28);
    q.hint = lv_label_create(q.panel);
    lv_obj_set_width(q.hint, 360);
    lv_label_set_long_mode(q.hint, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_align(q.hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(q.hint, &kuboli_font_14, 0);
    lv_obj_align(q.hint, LV_ALIGN_TOP_MID, 0, 62);
    ui_pin_retry(title, hint, UI_COLOR_MUTED);
    for (int i = 0; i < 4; i++) { /* the digits typed so far, as dots */
        lv_obj_t *d = q.dot[i] = lv_obj_create(q.panel);
        lv_obj_remove_style_all(d);
        lv_obj_set_size(d, DOT, DOT);
        lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_color(d, lv_color_hex(UI_COLOR_BODY_TOP), 0);
        lv_obj_set_style_border_width(d, 2, 0);
        lv_obj_set_style_bg_color(d, lv_color_hex(UI_COLOR_BODY_TOP), 0);
        lv_obj_align(d, LV_ALIGN_TOP_MID, (2 * i - 3) * (DOT + 16) / 2, 104);
    }
    static const char *const k_label[12] = {
        "1", "2", "3", "4", "5", "6", "7", "8", "9", LV_SYMBOL_CLOSE, "0", LV_SYMBOL_BACKSPACE};
    static const int k_id[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0, 11};
    for (int i = 0; i < 12; i++) {
        lv_obj_t *b = key(q.panel, k_label[i], k_id[i]);
        lv_obj_align(b, LV_ALIGN_TOP_MID, (i % 3 - 1) * (KEY_W + KEY_GAP),
                     148 + (i / 3) * (KEY_H + KEY_GAP));
    }
    show_dots();
}

void ui_pin_retry(const char *title, const char *hint, uint32_t hint_color)
{
    if (!q.panel) {
        return;
    }
    if (title) {
        lv_label_set_text(q.title, title);
    }
    if (hint) {
        lv_label_set_text(q.hint, hint);
    }
    lv_obj_set_style_text_color(q.hint, lv_color_hex(hint_color), 0);
    q.count = 0;
    if (q.dot[0]) {
        show_dots();
    }
}

bool ui_pin_is_open(void)
{
    return q.panel != NULL;
}

void ui_pin_close(void)
{
    if (q.panel) {
        lv_obj_delete(q.panel);
    }
    q.panel = NULL;
    for (int i = 0; i < 4; i++) {
        q.dot[i] = NULL;
    }
}

bool ui_pin_weak(uint16_t pin)
{
    const int d[4] = {pin / 1000 % 10, pin / 100 % 10, pin / 10 % 10, pin % 10};
    bool up = true, down = true;
    for (int i = 1; i < 4; i++) {
        up &= d[i] == d[i - 1] + 1;
        down &= d[i] == d[i - 1] - 1;
    }
    const bool same = d[0] == d[1] && d[1] == d[2] && d[2] == d[3];
    const bool abab = d[0] == d[2] && d[1] == d[3];
    const bool aabb = d[0] == d[1] && d[2] == d[3];
    const bool year = pin >= 1900 && pin <= 2099;
    return same || up || down || abab || aabb || year;
}
