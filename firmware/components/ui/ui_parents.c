#include "ui_parents.h"
#include "ui_pin.h"

#include <stdio.h>
#include <string.h>

#include "assets/ui_icons.h"
#include "fwupdate.h"
#include "texts.h"
#include "timeutil.h"
#include "ui_fonts.h"
#include "ui_theme.h"

#define YEAR_MIN 2026
#define YEAR_MAX 2099
#define TEXT_COLOR 0xE8E8F0

static struct {
    lv_obj_t *panel, *page1, *page2;
    lv_obj_t *day, *month, *year, *hour, *minute, *auto_dst, *offset, *offset_row;
    lv_obj_t *ns_hour, *ns_min, *ne_hour, *ne_min;
    ui_parents_done_cb_t done;
    ui_parents_admin_cb_t admin;
    ui_parents_info_cb_t info;
    void (*volume_preview)(uint8_t volume);
    lv_obj_t *volume, *volume_label;
    lv_obj_t *page3, *info_label, *page4, *page5, *timer_roller;
    lv_timer_t *admin_timer; /* keeps the admin info current (e.g. battery log status) */
    ui_parents_timer_cb_t timer;
    void (*pin_changed)(bool on, uint16_t pin);
    void (*lang_changed)(uint8_t lang);
    lv_obj_t *page6, *page7, *page8, *page9; /* 6 "Gerät", 8 update files, 9 when */
    ui_parents_update_t update;
    ui_update_file_t files[UI_UPDATE_FILES], chosen;
    lv_obj_t *copy_label;
    lv_timer_t *copy_timer;                /* while a file is copied into the free slot */
    bool copy_now;                         /* switch to it when copied, else keep it for tonight */
    pet_diary_day_t diary[PET_DIARY_DAYS]; /* the star diary when the menu was opened */
    int pin_first; /* the new PIN while it is typed a second time, -1 = none */
    int64_t now_utc, timer_end_utc;
    uint8_t title_taps;
    uint32_t last_title_tap;
    ui_settings_t settings;
    uint32_t opened[5]; /* roller positions (day, month, year, hour, minute) when opened */
} p;

/* Roller option strings: "a\nb\n..." */
static char s_days[31 * 3], s_months[12 * 3], s_years[(YEAR_MAX - YEAR_MIN + 1) * 5];
static char s_hours[24 * 3], s_minutes[60 * 3], s_quarters[4 * 3], s_offsets[27 * 7];

static void fill(char *buf, size_t len, int from, int to, int step, const char *fmt)
{
    size_t o = 0;
    for (int v = from; v <= to && o < len; v += step) {
        o += (size_t)snprintf(buf + o, len - o, v == from ? fmt : "\n%02d", v);
    }
}

static void build_options(void)
{
    if (s_days[0]) {
        return;
    }
    fill(s_days, sizeof(s_days), 1, 31, 1, "%02d");
    fill(s_months, sizeof(s_months), 1, 12, 1, "%02d");
    size_t o = 0;
    for (int y = YEAR_MIN; y <= YEAR_MAX; y++) {
        o += (size_t)snprintf(s_years + o, sizeof(s_years) - o, y == YEAR_MIN ? "%d" : "\n%d", y);
    }
    fill(s_hours, sizeof(s_hours), 0, 23, 1, "%02d");
    fill(s_minutes, sizeof(s_minutes), 0, 59, 1, "%02d");
    fill(s_quarters, sizeof(s_quarters), 0, 45, 15, "%02d");
    o = 0;
    for (int h = -12; h <= 14; h++) {
        o += (size_t)snprintf(s_offsets + o, sizeof(s_offsets) - o, /* not translated */
                              h == -12 ? "UTC%+d" : "\nUTC%+d", h);
    }
}

static lv_obj_t *label(lv_obj_t *parent, const char *text)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text(l, text);
    return l;
}

/* A symbol and a text from the table, for a button at once (the label copies it). */
static const char *sym(const char *symbol, const char *text)
{
    static char s[48];
    snprintf(s, sizeof(s), "%s %s", symbol, text);
    return s;
}

static lv_obj_t *page(lv_obj_t *parent)
{
    lv_obj_t *pg = lv_obj_create(parent);
    lv_obj_remove_style_all(pg);
    lv_obj_set_scrollable(pg, false);
    lv_obj_set_size(pg, LV_PCT(100), LV_PCT(100));
    /* keep clear of the rounded display corners */
    lv_obj_set_style_pad_hor(pg, 48, 0);
    lv_obj_set_style_pad_ver(pg, 32, 0);
    lv_obj_set_style_pad_row(pg, 14, 0);
    lv_obj_set_flex_flow(pg, LV_FLEX_FLOW_COLUMN);
    return pg;
}

static void next_cb(lv_event_t *e)
{
    (void)e;
    lv_obj_set_hidden(p.page1, true);
    lv_obj_set_hidden(p.page2, false);
}

static void back_cb(lv_event_t *e)
{
    (void)e;
    lv_obj_set_hidden(p.page2, true);
    lv_obj_set_hidden(p.page1, false);
}

static lv_obj_t *row(lv_obj_t *parent, const char *title)
{
    lv_obj_t *r = lv_obj_create(parent);
    lv_obj_remove_style_all(r);
    lv_obj_set_scrollable(r, false);
    lv_obj_set_size(r, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(r, 8, 0);
    lv_obj_set_style_pad_row(r, 4, 0);
    if (title) {
        lv_obj_t *t = label(r, title);
        lv_obj_set_width(t, LV_PCT(100));
        lv_obj_set_style_text_color(t, lv_color_hex(UI_COLOR_MUTED), 0);
    }
    return r;
}

static lv_obj_t *roller(lv_obj_t *parent, const char *options, uint32_t selected, int32_t w)
{
    lv_obj_t *r = lv_roller_create(parent);
    lv_roller_set_options(r, options, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(r, 3);
    lv_roller_set_selected(r, selected, LV_ANIM_OFF);
    lv_obj_set_width(r, w);
    lv_obj_set_style_bg_color(r, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_text_color(r, lv_color_hex(TEXT_COLOR), 0);
    lv_obj_set_style_border_color(r, lv_color_hex(UI_COLOR_LINE), 0);
    lv_obj_set_style_bg_color(r, lv_color_hex(UI_COLOR_LINE), LV_PART_SELECTED);
    lv_obj_set_style_text_color(r, lv_color_hex(UI_COLOR_BODY_TOP), LV_PART_SELECTED);
    return r;
}

static int16_t offset_for(const ui_settings_t *s, int64_t utc)
{
    return s->auto_dst ? timeutil_cet_offset_min(utc) : s->fixed_offset_min;
}

static void auto_dst_cb(lv_event_t *e)
{
    (void)e;
    if (lv_obj_has_state(p.auto_dst, LV_STATE_CHECKED)) {
        lv_obj_set_hidden(p.offset_row, true);
    } else {
        lv_obj_set_hidden(p.offset_row, false);
    }
}

static void close_panel(void)
{
    if (p.copy_timer) {
        lv_timer_delete(p.copy_timer);
        p.copy_timer = NULL;
    }
    if (p.admin_timer) {
        lv_timer_delete(p.admin_timer);
        p.admin_timer = NULL;
    }
    if (p.panel) {
        lv_obj_delete(p.panel);
        p.panel = NULL;
    }
}

#define ADMIN_TAPS 5
#define ADMIN_TAP_GAP_MS 900 /* user: hard to hit with 600 ms (2026-10-20) */

static void admin_refresh(void)
{
    static char buf[448];
    buf[0] = 0;
    if (p.info) {
        p.info(buf, sizeof(buf));
    }
    lv_label_set_text(p.info_label, buf);
}

static void admin_action_cb(lv_event_t *e)
{
    if (p.admin) {
        p.admin((ui_admin_action_t)(uintptr_t)lv_event_get_user_data(e));
    }
    admin_refresh();
}

static void admin_tick_cb(lv_timer_t *t)
{
    (void)t;
    if (p.page3 && !lv_obj_is_hidden(p.page3)) {
        admin_refresh();
    }
}

static void admin_back_cb(lv_event_t *e)
{
    (void)e;
    lv_obj_set_hidden(p.page3, true);
    lv_obj_set_hidden(p.page1, false);
}

static lv_obj_t *button(lv_obj_t *parent, const char *text, uint32_t color, lv_event_cb_t cb);

static void admin_open(void)
{
    if (!p.page3) {
        p.page3 = page(p.panel);
        lv_obj_set_style_pad_row(p.page3, 8, 0);
        /* back button beside the title: at the bottom it ended up in the rounded corner once the
         * info grew (watchdog note, 2026-10-20) */
        lv_obj_t *head = row(p.page3, NULL);
        lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                              LV_FLEX_ALIGN_CENTER);
        lv_obj_t *t = label(head, txt(TXT_ADMIN));
        lv_obj_set_style_text_color(t, lv_color_hex(UI_COLOR_SATIETY), 0);
        lv_obj_set_size(
            button(head, sym(LV_SYMBOL_LEFT, txt(TXT_PARENTS)), UI_COLOR_MUTED, admin_back_cb), 150,
            48);
        p.info_label = label(p.page3, "");
        lv_obj_set_width(p.info_label, LV_PCT(100)); /* long lines wrap */
        lv_label_set_long_mode(p.info_label, LV_LABEL_LONG_MODE_WRAP);
        lv_obj_set_style_text_font(p.info_label, &kuboli_font_14, 0);
        lv_obj_t *r = row(p.page3, NULL);
        static const struct {
            txt_t text;
            ui_admin_action_t a;
        } k_btn[] = {
            {TXT_ADMIN_NEEDS_LOW, UI_ADMIN_NEEDS_LOW},   {TXT_ADMIN_PLUS_HOUR, UI_ADMIN_PLUS_HOUR},
            {TXT_ADMIN_PLUS_DAY, UI_ADMIN_PLUS_DAY},     {TXT_ADMIN_POWER_LOG, UI_ADMIN_POWER_LOG},
            {TXT_ADMIN_POWER_SAVE, UI_ADMIN_POWER_SAVE}, {TXT_ADMIN_STAR, UI_ADMIN_STAR},
        };
        for (size_t i = 0; i < sizeof(k_btn) / sizeof(k_btn[0]); i++) {
            lv_obj_t *b = button(r, txt(k_btn[i].text), UI_COLOR_SATIETY, admin_action_cb);
            lv_obj_remove_event_cb(b, admin_action_cb);
            lv_obj_add_event_cb(b, admin_action_cb, LV_EVENT_CLICKED,
                                (void *)(uintptr_t)k_btn[i].a);
            lv_obj_set_size(b, 188, 52);
        }
    }
    admin_refresh();
    if (!p.admin_timer) {
        p.admin_timer = lv_timer_create(admin_tick_cb, 1000, NULL);
    }
    lv_obj_set_hidden(p.page1, true);
    lv_obj_set_hidden(p.page2, true);
    lv_obj_set_hidden(p.page3, false);
}

/* Admin page behind 5 quick taps on the title (harder to reach than the parents' menu); only in a
 * developer build (no admin callback in a release). */
static void title_cb(lv_event_t *e)
{
    (void)e;
    if (!p.admin) {
        return; /* a release build: no admin page */
    }
    p.title_taps = lv_tick_elaps(p.last_title_tap) <= ADMIN_TAP_GAP_MS ? p.title_taps + 1 : 1;
    p.last_title_tap = lv_tick_get();
    if (p.title_taps >= ADMIN_TAPS) {
        p.title_taps = 0;
        admin_open();
    }
}

static void volume_label_cb(lv_event_t *e)
{
    (void)e;
    const int32_t v = lv_slider_get_value(p.volume) * 10;
    if (v == 0) {
        lv_label_set_text(p.volume_label, txt(TXT_VOLUME_OFF));
    } else {
        lv_label_set_text_fmt(p.volume_label, txt(TXT_VOLUME), (int)v);
    }
}

/* preview on release: one test tone at the new volume */
static void volume_cb(lv_event_t *e)
{
    (void)e;
    if (p.volume_preview) {
        p.volume_preview((uint8_t)(lv_slider_get_value(p.volume) * 10));
    }
}

/* Reset (backlog, user 2026-10-18): a new Kuboli, behind a safety question. Settings stay. */
static void reset_no_cb(lv_event_t *e)
{
    (void)e;
    lv_obj_set_hidden(p.page4, true);
    lv_obj_set_hidden(p.page2, false);
}

static void reset_yes_cb(lv_event_t *e)
{
    (void)e;
    ui_parents_admin_cb_t admin = p.admin;
    ui_parents_done_cb_t done = p.done;
    close_panel();
    if (admin) {
        admin(UI_ADMIN_RESET);
    }
    if (done) {
        done(false, false, 0, NULL); /* the other settings stay as they were */
    }
}

static void reset_ask_cb(lv_event_t *e)
{
    (void)e;
    if (!p.page4) {
        p.page4 = page(p.panel);
        lv_obj_set_style_pad_top(p.page4, 90, 0);
        lv_obj_set_style_pad_row(p.page4, 24, 0);
        lv_obj_t *q = label(p.page4, txt(TXT_RESET_ASK));
        lv_obj_set_width(q, LV_PCT(100));
        lv_label_set_long_mode(q, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_align(q, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_t *r = row(p.page4, NULL);
        lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        button(r, txt(TXT_NO), UI_COLOR_FUN, reset_no_cb);
        button(r, txt(TXT_RESET_YES), UI_COLOR_NO, reset_yes_cb);
    }
    lv_obj_set_hidden(p.page2, true);
    lv_obj_set_hidden(p.page4, false);
}

/* ---- the page "Gerät": PIN (user, 2026-10-21), firmware update (2026-11-01) ------------ */

static void device_page_show(void);

static void pin_set_second(int pin)
{
    if (pin < 0) { /* cancelled */
        p.pin_first = -1;
        return;
    }
    if (pin != p.pin_first) {
        p.pin_first = -1;
        ui_pin_retry(txt(TXT_PIN_NEW), txt(TXT_PIN_MISMATCH), UI_COLOR_NO);
        return;
    }
    p.settings.pin_on = true;
    p.settings.pin = (uint16_t)pin;
    p.pin_first = -1;
    ui_pin_close();
    if (p.pin_changed) {
        p.pin_changed(true, (uint16_t)pin);
    }
    device_page_show();
}

static void pin_set_first(int pin)
{
    if (pin < 0) {
        return;
    }
    if (p.pin_first >= 0) { /* this is the repetition */
        pin_set_second(pin);
        return;
    }
    p.pin_first = pin;
    ui_pin_retry(txt(TXT_PIN_REPEAT),
                 ui_pin_weak((uint16_t)pin) ? txt(TXT_PIN_WEAK) : txt(TXT_PIN_CONFIRM),
                 ui_pin_weak((uint16_t)pin) ? UI_COLOR_ENERGY : UI_COLOR_MUTED);
}

static void pin_new_cb(lv_event_t *e)
{
    (void)e;
    p.pin_first = -1;
    ui_pin_open(txt(TXT_PIN_NEW), txt(TXT_PIN_NEW_HINT), pin_set_first);
}

static void pin_off_cb(lv_event_t *e)
{
    (void)e;
    p.settings.pin_on = false;
    p.settings.pin = 0;
    if (p.pin_changed) {
        p.pin_changed(false, 0);
    }
    device_page_show();
}

static void lang_cb(lv_event_t *e)
{
    const uint8_t lang = (uint8_t)(uintptr_t)lv_obj_get_user_data(lv_event_get_target_obj(e));
    if (lang != p.settings.lang && p.lang_changed) {
        p.settings.lang = lang;
        p.lang_changed(lang); /* builds the menu again in that language */
    }
}

static void pin_back_cb(lv_event_t *e)
{
    (void)e;
    lv_obj_set_hidden(p.page6, true);
    lv_obj_set_hidden(p.page1, false);
}

static lv_obj_t *wrapped(lv_obj_t *parent, const char *text, uint32_t color)
{
    lv_obj_t *l = label(parent, text);
    lv_obj_set_width(l, LV_PCT(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    return l;
}

/* title on the left, a back button on the right (at the bottom it ends in the rounded corner) */
static void head(lv_obj_t *pg, const char *title, const char *back, lv_event_cb_t cb)
{
    lv_obj_t *r = row(pg, NULL);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_t *t = label(r, title);
    lv_obj_set_style_text_color(t, lv_color_hex(UI_COLOR_BODY_TOP), 0);
    lv_obj_set_size(button(r, back, UI_COLOR_MUTED, cb), 150, 48);
}

/* ---- firmware update from the TF card (ADR 0021, user 2026-11-01) --------------------- */

static void update_page_show(void);

static void update_back_cb(lv_event_t *e)
{
    (void)e;
    device_page_show();
}

static void when_back_cb(lv_event_t *e)
{
    (void)e;
    update_page_show();
}

/* copying into the free slot: a progress line until it is done, then switch or keep */
static void copy_tick_cb(lv_timer_t *t)
{
    const int pc = p.update.progress ? p.update.progress() : -1;
    if (pc >= 0 && pc < 100) {
        lv_label_set_text_fmt(p.copy_label, txt(TXT_UPDATE_PREPARING), pc);
        return;
    }
    lv_timer_delete(t);
    p.copy_timer = NULL;
    if (pc < 0) { /* failed: the reason on the list of files */
        update_page_show();
        return;
    }
    if (p.copy_now) {
        void (*switch_now)(void) = p.update.switch_now;
        ui_parents_done_cb_t done = p.done;
        close_panel();
        if (done) {
            done(false, false, 0, NULL); /* the settings stay as they were */
        }
        if (switch_now) {
            switch_now();
        }
        return;
    }
    static char tonight[33];
    snprintf(tonight, sizeof(tonight), "%s", p.chosen.version);
    p.update.tonight = tonight;
    if (p.update.keep) {
        p.update.keep(tonight);
    }
    device_page_show();
}

static void copy_start(bool now)
{
    p.copy_now = now;
    if (p.update.prepare) {
        p.update.prepare(p.chosen.name);
    }
    lv_obj_clean(p.page9); /* no buttons while it copies */
    lv_obj_t *q = label(p.page9, "");
    lv_label_set_text_fmt(q, "%s", p.chosen.version);
    lv_obj_set_style_text_color(q, lv_color_hex(UI_COLOR_BODY_TOP), 0);
    p.copy_label = wrapped(p.page9, "", UI_COLOR_MUTED);
    lv_label_set_text_fmt(p.copy_label, txt(TXT_UPDATE_PREPARING), 0);
    wrapped(p.page9, txt(TXT_UPDATE_KEEP_CARD), UI_COLOR_MUTED);
    p.copy_timer = lv_timer_create(copy_tick_cb, 250, NULL);
}

static void tonight_cb(lv_event_t *e)
{
    (void)e;
    copy_start(false);
}

static void now_cb(lv_event_t *e)
{
    (void)e;
    copy_start(true);
}

static void call_off_cb(lv_event_t *e)
{
    (void)e;
    p.update.tonight = NULL;
    if (p.update.keep) {
        p.update.keep(NULL);
    }
    device_page_show();
}

static void file_cb(lv_event_t *e)
{
    p.chosen = p.files[(uintptr_t)lv_obj_get_user_data(lv_event_get_current_target_obj(e))];
    if (p.page9) {
        lv_obj_delete(p.page9);
    }
    p.page9 = page(p.panel);
    lv_obj_set_style_pad_top(p.page9, 64, 0);
    lv_obj_t *q = label(p.page9, "");
    lv_label_set_text_fmt(q, txt(TXT_UPDATE_ASK), p.chosen.version);
    lv_obj_set_style_text_color(q, lv_color_hex(UI_COLOR_BODY_TOP), 0);
    wrapped(p.page9, txt(TXT_UPDATE_RESTART_HINT), UI_COLOR_MUTED);
    lv_obj_t *r = row(p.page9, NULL);
    lv_obj_set_width(button(r, txt(TXT_UPDATE_TONIGHT), UI_COLOR_ENERGY, tonight_cb), 190);
    button(r, txt(TXT_UPDATE_NOW), UI_COLOR_FUN, now_cb);
    r = row(p.page9, NULL);
    button(r, txt(TXT_CANCEL), UI_COLOR_MUTED, when_back_cb);
    lv_obj_set_hidden(p.page8, true);
    lv_obj_set_hidden(p.page9, false);
}

static void update_page_show(void)
{
    if (p.page8) {
        lv_obj_delete(p.page8);
    }
    if (p.page9) {
        lv_obj_delete(p.page9);
        p.page9 = NULL;
    }
    p.page8 = page(p.panel);
    lv_obj_set_style_pad_row(p.page8, 10, 0);
    head(p.page8, txt(TXT_UPDATE), sym(LV_SYMBOL_LEFT, txt(TXT_DEVICE)), update_back_cb);
    const char *result = p.update.result ? p.update.result() : NULL;
    if (result && p.update.progress && p.update.progress() < 0) { /* the copy just failed */
        wrapped(p.page8, result, UI_COLOR_NO);
    }
    const int n = p.update.files ? p.update.files(p.files, UI_UPDATE_FILES) : -1;
    if (n < 0) {
        wrapped(p.page8, txt(TXT_UPDATE_NO_CARD), UI_COLOR_MUTED);
    } else if (n == 0) {
        wrapped(p.page8, txt(TXT_UPDATE_NO_FILE), UI_COLOR_MUTED);
    }
    for (int i = 0; i < n; i++) {
        const ui_update_file_t *f = &p.files[i];
        char text[64];
        if (f->result == FWU_OK) {
            snprintf(text, sizeof(text), "%s  %s", f->name, f->version);
            lv_obj_t *b = button(p.page8, text, UI_COLOR_FUN, file_cb);
            lv_obj_set_size(b, LV_PCT(100), 52);
            lv_obj_set_user_data(b, (void *)(uintptr_t)i);
        } else {
            snprintf(text, sizeof(text), f->version[0] ? "%s  %s: %s" : "%s: %s", f->name,
                     f->version[0] ? f->version : fwu_result_text((fwu_result_t)f->result),
                     fwu_result_text((fwu_result_t)f->result));
            wrapped(p.page8, text, UI_COLOR_MUTED);
        }
    }
    lv_obj_set_hidden(p.page6, true);
    lv_obj_set_hidden(p.page8, false);
}

static void update_page_cb(lv_event_t *e)
{
    (void)e;
    update_page_show();
}

/* the page "Gerät" (user, 2026-11-01): firmware and update, the PIN (user, 2026-10-21) */
static void device_page_show(void)
{
    lv_obj_t *const old[] = {p.page6, p.page8, p.page9};
    for (size_t i = 0; i < sizeof(old) / sizeof(old[0]); i++) {
        if (old[i]) {
            lv_obj_delete(old[i]);
        }
    }
    p.page8 = p.page9 = NULL;
    p.page6 = page(p.panel);
    lv_obj_set_style_pad_row(p.page6, 10, 0);
    head(p.page6, txt(TXT_DEVICE), sym(LV_SYMBOL_LEFT, txt(TXT_BACK)), pin_back_cb);
    lv_obj_t *v = label(p.page6, "");
    lv_label_set_text_fmt(v, txt(TXT_FIRMWARE), p.update.version ? p.update.version : "?");
    lv_obj_set_style_text_font(v, &kuboli_font_14, 0);
    lv_obj_set_style_text_color(v, lv_color_hex(UI_COLOR_MUTED), 0);
    const char *result = p.update.result ? p.update.result() : NULL;
    if (p.update.tonight) {
        lv_obj_t *t = wrapped(p.page6, "", UI_COLOR_ENERGY);
        lv_label_set_text_fmt(t, txt(TXT_UPDATE_TONIGHT_SET), p.update.tonight);
    } else if (result) {
        wrapped(p.page6, result, UI_COLOR_MUTED);
    }
    lv_obj_t *r = row(p.page6, NULL);
    lv_obj_set_size(button(r, txt(TXT_UPDATE_BUTTON), UI_COLOR_HYGIENE, update_page_cb), 160, 56);
    if (p.update.tonight) {
        lv_obj_set_size(button(r, txt(TXT_UPDATE_CALL_OFF), UI_COLOR_NO, call_off_cb), 216, 56);
    }
    /* the language (user, 2026-11-05: "DE" and "EN" are enough), the chosen one in colour */
    r = row(p.page6, NULL);
    lv_obj_t *lang = label(r, txt(TXT_LANGUAGE));
    lv_obj_set_style_text_color(lang, lv_color_hex(UI_COLOR_MUTED), 0);
    static const char *const k_code[TXT_LANG_COUNT] = {"DE", "EN"}; /* not translated */
    for (int l = 0; l < TXT_LANG_COUNT; l++) {
        const bool chosen = l == p.settings.lang;
        lv_obj_t *b = button(r, k_code[l], chosen ? UI_COLOR_HYGIENE : UI_COLOR_MUTED, lang_cb);
        lv_obj_set_size(b, 84, 48);
        lv_obj_set_user_data(b, (void *)(uintptr_t)l);
    }
    lv_obj_t *pin_hint = wrapped(
        p.page6, p.settings.pin_on ? txt(TXT_PIN_ON_HINT) : txt(TXT_PIN_OFF_HINT), UI_COLOR_MUTED);
    lv_obj_set_style_text_font(pin_hint, &kuboli_font_14, 0); /* room for the language row */
    r = row(p.page6, NULL);
    if (p.settings.pin_on) {
        lv_obj_set_width(button(r, txt(TXT_PIN_CHANGE), UI_COLOR_HYGIENE, pin_new_cb), 170);
        button(r, txt(TXT_PIN_OFF), UI_COLOR_NO, pin_off_cb);
    } else {
        lv_obj_set_width(button(r, txt(TXT_PIN_SET), UI_COLOR_FUN, pin_new_cb), 200);
    }
    lv_obj_t *forgot = wrapped(p.page6, txt(TXT_PIN_FORGOT), UI_COLOR_MUTED);
    lv_obj_set_style_text_font(forgot, &kuboli_font_14, 0);
    lv_obj_set_hidden(p.page1, true);
    lv_obj_set_hidden(p.page6, false);
}

static void pin_page_cb(lv_event_t *e)
{
    (void)e;
    device_page_show();
}

static void cancel_cb(lv_event_t *e)
{
    (void)e;
    ui_parents_done_cb_t done = p.done;
    close_panel();
    if (done) {
        done(false, false, 0, NULL);
    }
}

static void save_cb(lv_event_t *e)
{
    (void)e;
    static const uint8_t k_mdays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    timeutil_civil_t c = {
        .year = YEAR_MIN + (int32_t)lv_roller_get_selected(p.year),
        .month = (uint8_t)(lv_roller_get_selected(p.month) + 1),
        .day = (uint8_t)(lv_roller_get_selected(p.day) + 1),
        .hour = (uint8_t)lv_roller_get_selected(p.hour),
        .minute = (uint8_t)lv_roller_get_selected(p.minute),
    };
    const bool leap = (c.year % 4 == 0 && c.year % 100 != 0) || c.year % 400 == 0;
    const uint8_t mdays = (uint8_t)(k_mdays[c.month - 1] + (c.month == 2 && leap));
    if (c.day > mdays) {
        c.day = mdays; /* e.g. 31.02. becomes 28./29.02. */
    }
    ui_settings_t s = p.settings;
    s.volume = (uint8_t)(lv_slider_get_value(p.volume) * 10);
    s.auto_dst = lv_obj_has_state(p.auto_dst, LV_STATE_CHECKED);
    s.fixed_offset_min = (int16_t)(((int32_t)lv_roller_get_selected(p.offset) - 12) * 60);
    s.night_start_min =
        (uint16_t)(lv_roller_get_selected(p.ns_hour) * 60 + lv_roller_get_selected(p.ns_min) * 15);
    s.night_end_min =
        (uint16_t)(lv_roller_get_selected(p.ne_hour) * 60 + lv_roller_get_selected(p.ne_min) * 15);

    /* local -> UTC: the offset depends on the UTC time itself (summer time), so take the offset
     * valid one standard offset earlier and check it once more */
    const int64_t local = timeutil_to_utc(&c);
    int64_t utc = local - (int64_t)offset_for(&s, local - 3600) * 60;
    utc = local - (int64_t)offset_for(&s, utc) * 60;

    lv_obj_t *const time_rollers[5] = {p.day, p.month, p.year, p.hour, p.minute};
    bool clock_set = false;
    for (int i = 0; i < 5; i++) {
        clock_set |= lv_roller_get_selected(time_rollers[i]) != p.opened[i];
    }
    ui_parents_done_cb_t done = p.done;
    close_panel();
    if (done) {
        done(true, clock_set, utc, &s);
    }
}

static lv_obj_t *button(lv_obj_t *parent, const char *text, uint32_t color, lv_event_cb_t cb)
{
    lv_obj_t *b = lv_button_create(parent);
    lv_obj_set_size(b, 150, 64);
    lv_obj_set_style_bg_color(b, lv_color_hex(UI_COLOR_PANEL), 0);
    lv_obj_set_style_border_color(b, lv_color_hex(color), 0);
    lv_obj_set_style_border_width(b, 3, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *l = label(b, text);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_obj_center(l);
    return b;
}

/* ---- timer (user, 2026-10-19), e.g. for tablet time ---------------------------------- */
#define TIMER_MIN_MAX                                                                              \
    120 /* any minute from 1 to 2 h (user, 2026-10-21; before: 5..60 in steps)                     \
         */
#define TIMER_MIN_DEFAULT 15

static void timer_close(int minutes)
{
    ui_parents_timer_cb_t timer = p.timer;
    ui_parents_done_cb_t done = p.done;
    close_panel();
    if (timer) {
        timer(minutes);
    }
    if (done) {
        done(false, false, 0, NULL); /* the other settings stay as they were */
    }
}

static void timer_start_cb(lv_event_t *e)
{
    (void)e;
    timer_close((int)lv_roller_get_selected(p.timer_roller) + 1);
}

static void timer_stop_cb(lv_event_t *e)
{
    (void)e;
    timer_close(0);
}

static void timer_back_cb(lv_event_t *e)
{
    (void)e;
    lv_obj_set_hidden(p.page5, true);
    lv_obj_set_hidden(p.page2, false);
}

static void timer_page_cb(lv_event_t *e)
{
    (void)e;
    if (!p.page5) {
        p.page5 = page(p.panel);
        lv_obj_set_style_pad_top(p.page5, 48, 0);
        lv_obj_t *t = label(p.page5, txt(TXT_TIMER));
        lv_obj_set_style_text_color(t, lv_color_hex(UI_COLOR_BODY_TOP), 0);
        if (p.timer_end_utc > p.now_utc) {
            lv_obj_t *run = label(p.page5, "");
            const int64_t left = (p.timer_end_utc - p.now_utc + 59) / 60;
            lv_label_set_text_fmt(run, txt(TXT_TIMER_LEFT), (int)left);
            lv_obj_t *r = row(p.page5, NULL);
            button(r, txt(TXT_STOP), UI_COLOR_NO, timer_stop_cb);
            button(r, sym(LV_SYMBOL_LEFT, txt(TXT_BACK)), UI_COLOR_MUTED, timer_back_cb);
        } else {
            lv_obj_t *r = row(p.page5, txt(TXT_TIMER_AFTER));
            static char opts[TIMER_MIN_MAX * 8];
            size_t o = 0;
            for (int m = 1; m <= TIMER_MIN_MAX; m++) {
                o += (size_t)snprintf(opts + o, sizeof(opts) - o, "%s", m > 1 ? "\n" : "");
                o += (size_t)snprintf(opts + o, sizeof(opts) - o, txt(TXT_MINUTES), m);
            }
            p.timer_roller = roller(r, opts, TIMER_MIN_DEFAULT - 1, 150);
            r = row(p.page5, NULL);
            button(r, sym(LV_SYMBOL_LEFT, txt(TXT_BACK)), UI_COLOR_MUTED, timer_back_cb);
            button(r, txt(TXT_START), UI_COLOR_FUN, timer_start_cb);
        }
    }
    lv_obj_set_hidden(p.page2, true);
    lv_obj_set_hidden(p.page5, false);
}

/* ---- star diary (user, 2026-10-29, after the mockup): why a star was missing ------------ */

static void diary_back_cb(lv_event_t *e)
{
    (void)e;
    lv_obj_set_hidden(p.page7, true);
    lv_obj_set_hidden(p.page2, false);
}

static lv_obj_t *icon(lv_obj_t *parent, const lv_image_dsc_t *src, uint32_t color)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_image_set_src(img, src);
    lv_obj_set_style_image_recolor(img, lv_color_hex(color), 0);
    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
    return img;
}

/* One evening: weekday, star (yellow) or none (dark), one short reason with the needs it
 * names. No care is the root cause, then sad (it came before bedtime), then low at bedtime;
 * STATE over USB has every reason. Fun is the ball here, not the star of the needs bar: next
 * to the reward star they were mixed up (user). */
static void diary_row(lv_obj_t *parent, const pet_diary_day_t *e)
{
    static const txt_t k_wday[7] = {TXT_MON, TXT_TUE, TXT_WED, TXT_THU, TXT_FRI, TXT_SAT, TXT_SUN};
    static const lv_image_dsc_t *const k_need_icon[PET_NEED_COUNT] = {&icon_apple_24, &icon_bolt_24,
                                                                      &icon_ball_24, &icon_drop_24};
    static const uint32_t k_need_color[PET_NEED_COUNT] = {UI_COLOR_SATIETY, UI_COLOR_ENERGY,
                                                          UI_COLOR_FUN, UI_COLOR_HYGIENE};
    lv_obj_t *r = row(parent, NULL);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_height(r, 40);
    lv_obj_set_style_pad_column(r, 4, 0);
    lv_obj_t *day = label(r, txt(k_wday[((e->day % 7) + 10) % 7])); /* 1970-01-01 was a Thursday */
    lv_obj_set_width(day, LV_SIZE_CONTENT); /* at least 40 px; "We" is wider (English) */
    lv_obj_set_style_min_width(day, 40, 0);
    lv_obj_set_style_text_color(day, lv_color_hex(UI_COLOR_MUTED), 0);
    const bool star = (e->flags & PET_DIARY_STAR) != 0;
    icon(r, &icon_star_24, star ? UI_COLOR_BODY_TOP : UI_COLOR_LINE);
    char text[32];
    uint8_t needs = 0;
    uint32_t color = TEXT_COLOR;
    if (star && (e->flags & PET_DIARY_SAD)) { /* sad, comforted in time (user, 2026-11-02) */
        snprintf(text, sizeof(text), txt(TXT_DIARY_COMFORTED), e->sad_min / 60u, e->sad_min % 60u);
        needs = e->sad_needs & 0x0Fu;
    } else if (star) {
        snprintf(text, sizeof(text), "%s", txt(TXT_DIARY_CARED));
    } else if (e->flags & PET_DIARY_FULL) {
        snprintf(text, sizeof(text), txt(TXT_DIARY_STARS_WAITING), PET_STAR_PENDING_MAX);
        color = UI_COLOR_MUTED;
    } else if (e->flags & PET_DIARY_UNCARED) {
        snprintf(text, sizeof(text), "%s", txt(TXT_DIARY_UNCARED));
    } else if (e->flags & PET_DIARY_SAD) {
        snprintf(text, sizeof(text), txt(TXT_DIARY_SAD), e->sad_min / 60u, e->sad_min % 60u);
        needs = e->sad_needs & 0x0Fu;
    } else {
        needs = e->low_needs;
        /* shorter for the others: up to four symbols must fit beside it */
        snprintf(text, sizeof(text), "%s",
                 needs == 1u << PET_NEED_ENERGY ? txt(TXT_DIARY_TIRED) : txt(TXT_DIARY_LOW));
    }
    lv_obj_t *why = label(r, text);
    lv_obj_set_style_text_color(why, lv_color_hex(color), 0);
    bool first = true;
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        if ((needs >> n) & 1u) {
            lv_obj_t *img = icon(r, k_need_icon[n], k_need_color[n]);
            lv_obj_set_style_margin_left(img, first ? 0 : -2, 0); /* symbols close together */
            first = false;
        }
    }
}

static void diary_page_cb(lv_event_t *e)
{
    (void)e;
    if (!p.page7) {
        p.page7 = page(p.panel);
        lv_obj_set_style_pad_row(p.page7, 4, 0);
        lv_obj_t *t = label(p.page7, txt(TXT_DIARY_TITLE));
        lv_obj_set_style_text_color(t, lv_color_hex(UI_COLOR_BODY_TOP), 0);
        lv_obj_set_style_margin_bottom(t, 6, 0);
        int shown = 0;
        for (int i = 0; i < PET_DIARY_DAYS; i++) {
            if (p.diary[i].flags) {
                diary_row(p.page7, &p.diary[i]);
                shown++;
            }
        }
        if (!shown) {
            lv_obj_t *none = label(p.page7, txt(TXT_DIARY_EMPTY));
            lv_obj_set_width(none, LV_PCT(100));
            lv_label_set_long_mode(none, LV_LABEL_LONG_MODE_WRAP);
            lv_obj_set_style_text_color(none, lv_color_hex(UI_COLOR_MUTED), 0);
        }
        lv_obj_t *r = row(p.page7, NULL);
        lv_obj_set_style_margin_top(r, 8, 0);
        lv_obj_set_size(
            button(r, sym(LV_SYMBOL_LEFT, txt(TXT_BACK)), UI_COLOR_MUTED, diary_back_cb), 160, 56);
    }
    lv_obj_set_hidden(p.page2, true);
    lv_obj_set_hidden(p.page7, false);
}

void ui_parents_open(int64_t now_utc, const ui_settings_t *current, const pet_state_t *pet,
                     ui_parents_done_cb_t done, ui_parents_admin_cb_t admin,
                     ui_parents_info_cb_t info, void (*volume_preview)(uint8_t volume),
                     int64_t timer_end_utc, ui_parents_timer_cb_t timer,
                     void (*pin_changed)(bool on, uint16_t pin), void (*lang_changed)(uint8_t lang),
                     const ui_parents_update_t *update)
{
    if (p.panel) {
        return;
    }
    build_options();
    p.done = done;
    p.admin = admin;
    p.info = info;
    p.volume_preview = volume_preview;
    p.page3 = NULL;
    p.page4 = NULL;
    p.page5 = NULL;
    p.page6 = NULL;
    p.page7 = NULL;
    p.page8 = NULL;
    p.page9 = NULL;
    p.update = update ? *update : (ui_parents_update_t){0};
    memcpy(p.diary, pet->diary, sizeof(p.diary));
    p.pin_changed = pin_changed;
    p.lang_changed = lang_changed;
    p.timer = timer;
    p.now_utc = now_utc;
    p.timer_end_utc = timer_end_utc;
    p.title_taps = 0;
    p.settings = *current;
    const timeutil_civil_t now =
        timeutil_from_utc(now_utc + (int64_t)offset_for(current, now_utc) * 60);

    /* Two pages that fit without scrolling: scrolling redraws the whole screen every frame,
     * which stutters on the board (user test, 2026-10-17). */
    p.panel = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(p.panel);
    lv_obj_set_scrollable(p.panel, false);
    lv_obj_set_size(p.panel, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(p.panel, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_opa(p.panel, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(p.panel, lv_color_hex(TEXT_COLOR), 0);
    lv_obj_set_style_text_font(p.panel, &kuboli_font_24, 0);
    p.page1 = page(p.panel);
    p.page2 = page(p.panel);
    lv_obj_set_hidden(p.page2, true);

    lv_obj_t *title = label(p.page1, "");
    lv_label_set_text_fmt(title, txt(TXT_PARENTS_TITLE), (int)(pet->age_s / 86400),
                          pet_stage(pet) == PET_STAGE_BABY    ? txt(TXT_STAGE_BABY)
                          : pet_stage(pet) == PET_STAGE_CHILD ? txt(TXT_STAGE_CHILD)
                                                              : txt(TXT_STAGE_ADULT));
    lv_obj_set_style_text_color(title, lv_color_hex(UI_COLOR_BODY_TOP), 0);
    lv_obj_set_clickable(title, true);
    /* a tap counts when the finger lands (no clean release on the thin text needed), in a
     * margin around the text */
    lv_obj_set_ext_click_area(title, 20);
    lv_obj_add_event_cb(title, title_cb, LV_EVENT_PRESSED, NULL);
    /* one row: day, month, year | hour, minute (fits 384 px between the corner margins) */
    lv_obj_t *r = row(p.page1, txt(TXT_DATE_TIME));
    p.day = roller(r, s_days, now.day - 1, 62);
    p.month = roller(r, s_months, now.month - 1, 62);
    const int32_t y = now.year < YEAR_MIN ? YEAR_MIN : now.year > YEAR_MAX ? YEAR_MAX : now.year;
    p.year = roller(r, s_years, (uint32_t)(y - YEAR_MIN), 92);
    p.hour = roller(r, s_hours, now.hour, 62);
    lv_obj_set_style_margin_left(p.hour, 8, 0);
    p.minute = roller(r, s_minutes, now.minute, 62);
    lv_obj_t *const time_rollers[5] = {p.day, p.month, p.year, p.hour, p.minute};
    for (int i = 0; i < 5; i++) {
        p.opened[i] = lv_roller_get_selected(time_rollers[i]);
    }
    lv_obj_t *hint = label(p.page1, txt(TXT_DATE_TIME_HINT));
    lv_obj_set_style_text_color(hint, lv_color_hex(UI_COLOR_MUTED), 0);
    r = row(p.page1, NULL);
    p.volume_label = label(r, "");
    lv_obj_set_width(p.volume_label, 130);
    p.volume = lv_slider_create(r);
    lv_slider_set_range(p.volume, 0, 10); /* steps of 10 */
    lv_slider_set_value(p.volume, current->volume / 10, LV_ANIM_OFF);
    lv_obj_set_size(p.volume, 220, 24);
    lv_obj_set_style_margin_hor(p.volume, 12, 0);
    lv_obj_set_style_bg_color(p.volume, lv_color_hex(UI_COLOR_LINE), LV_PART_MAIN);
    lv_obj_set_style_bg_color(p.volume, lv_color_hex(UI_COLOR_BODY_BOTTOM), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(p.volume, lv_color_hex(UI_COLOR_BODY_TOP), LV_PART_KNOB);
    lv_obj_add_event_cb(p.volume, volume_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(p.volume, volume_label_cb, LV_EVENT_VALUE_CHANGED, NULL);
    volume_label_cb(NULL);

    r = row(p.page1, NULL);
    button(r, txt(TXT_CANCEL), UI_COLOR_MUTED, cancel_cb); /* 140 px cut the word (2026-10-22) */
    lv_obj_set_width(button(r, LV_SYMBOL_SETTINGS, UI_COLOR_BODY_TOP, pin_page_cb), 64); /* Gerät */
    button(r, txt(TXT_NEXT), UI_COLOR_HYGIENE, next_cb);

    lv_obj_set_style_pad_row(p.page2, 10, 0);
    r = row(p.page2, txt(TXT_AUTO_DST));
    p.auto_dst = lv_switch_create(r);
    lv_obj_set_size(p.auto_dst, 90, 48);
    if (current->auto_dst) {
        lv_obj_add_state(p.auto_dst, LV_STATE_CHECKED);
    }
    lv_obj_add_event_cb(p.auto_dst, auto_dst_cb, LV_EVENT_VALUE_CHANGED, NULL);
    int32_t off_h = current->fixed_offset_min / 60;
    off_h = off_h < -12 ? -12 : off_h > 14 ? 14 : off_h;
    p.offset = p.offset_row = roller(r, s_offsets, (uint32_t)(off_h + 12), 130);
    lv_roller_set_visible_row_count(p.offset, 1); /* compact: leaves room for "new Kuboli" */
    auto_dst_cb(NULL);
    r = row(p.page2, txt(TXT_NIGHT_REST));
    p.ns_hour = roller(r, s_hours, current->night_start_min / 60, 76);
    p.ns_min = roller(r, s_quarters, current->night_start_min % 60 / 15, 76);
    p.ne_hour = roller(r, s_hours, current->night_end_min / 60, 76);
    p.ne_min = roller(r, s_quarters, current->night_end_min % 60 / 15, 76);
    r = row(p.page2, NULL);
    button(r, sym(LV_SYMBOL_LEFT, txt(TXT_CLOCK)), UI_COLOR_MUTED, back_cb);
    button(r, txt(TXT_SAVE), UI_COLOR_FUN, save_cb);
    lv_obj_t *diary = button(r, "", UI_COLOR_BODY_TOP, diary_page_cb); /* star diary */
    lv_obj_delete(lv_obj_get_child(diary, 0));
    lv_obj_set_width(diary, 64);
    lv_obj_center(icon(diary, &icon_star_40, UI_COLOR_BODY_TOP));
    r = row(p.page2, NULL);
    lv_obj_set_size(button(r, sym(LV_SYMBOL_BELL, txt(TXT_TIMER)), UI_COLOR_ENERGY, timer_page_cb),
                    142, 56);
    lv_obj_set_size(button(r, txt(TXT_RESET_BUTTON), UI_COLOR_NO, reset_ask_cb), 228, 56);
}

void ui_parents_show_device(void)
{
    if (p.panel) {
        device_page_show();
    }
}

bool ui_parents_is_open(void)
{
    return p.panel != NULL;
}

void ui_parents_close(void)
{
    close_panel();
}
