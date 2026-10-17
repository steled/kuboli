#include "ui.h"

#include "assets/ui_icons.h"
#include "ui_kuboli.h"
#include "ui_theme.h"

#define TICK_MS 1000
#define PIXEL_SHIFT_MS 60000 /* AMOLED: move the whole screen by a few pixels every minute */
#define PARENTS_HOLD_MS 3000 /* ADR 0004: parents' menu behind a long press */
#define BTN_SIZE 88
#define BTN_STEP 102
#define CONTROLS_HIDE_MS 8000 /* buttons and bars fade out without touch (ADR 0016) */
#define FADE_MS 300

typedef enum { BTN_FEED = 0, BTN_PLAY, BTN_CLEAN, BTN_SLEEP, BTN_COUNT } btn_t;

static struct {
    ui_platform_t p;
    pet_config_t cfg;
    pet_state_t s;
    lv_obj_t *root, *kuboli, *wake_layer, *reveal_layer, *parents, *btn_box;
    lv_obj_t *need_cell[PET_NEED_COUNT], *need_icon[PET_NEED_COUNT], *need_bar[PET_NEED_COUNT];
    bool need_pulsing[PET_NEED_COUNT], cell_visible[PET_NEED_COUNT];
    bool screen_on, night, brightness_set, controls_shown;
    uint8_t shift;
    uint32_t hold_start;
} u;

static int64_t now_utc(void)
{
    return u.p.now_utc ? u.p.now_utc(u.p.ctx) : 0;
}

static void sound(ui_sound_t s)
{
    if (u.p.play_sound && !u.night) { /* no sounds during night rest (ADR 0016) */
        u.p.play_sound(u.p.ctx, s);
    }
}

static void saved(void)
{
    if (u.p.state_changed) {
        u.p.state_changed(u.p.ctx, &u.s);
    }
}

static void brightness(void)
{
    if (u.p.set_brightness && u.screen_on) {
        u.p.set_brightness(u.p.ctx, u.night ? UI_BRIGHTNESS_NIGHT : UI_BRIGHTNESS_DAY);
    }
}

static pet_need_t lowest_need(void)
{
    pet_need_t low = PET_NEED_SATIETY;
    for (int n = 1; n < PET_NEED_COUNT; n++) {
        if (u.s.need[n] < u.s.need[low]) {
            low = (pet_need_t)n;
        }
    }
    return low;
}

static void set_opa(void *obj, int32_t v)
{
    lv_obj_set_style_image_opa(obj, (lv_opa_t)v, 0);
}

static void fade(lv_obj_t *obj, bool in)
{
    if (in) {
        lv_obj_fade_in(obj, FADE_MS, 0);
    } else {
        lv_obj_fade_out(obj, FADE_MS, 0);
    }
}

/* Need cells stay visible while their need is low, even with the controls hidden. */
static void update_cells(void)
{
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        const bool visible = u.controls_shown || u.need_pulsing[n];
        if (visible != u.cell_visible[n]) {
            u.cell_visible[n] = visible;
            fade(u.need_cell[n], visible);
        }
    }
}

static void controls_show(bool show)
{
    if (show == u.controls_shown) {
        return;
    }
    u.controls_shown = show;
    fade(u.btn_box, show);
    update_cells();
    if (show) {
        lv_obj_add_flag(u.reveal_layer, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_remove_flag(u.reveal_layer, LV_OBJ_FLAG_HIDDEN); /* next tap only reveals */
    }
}

static void refresh(void)
{
    const int64_t now = now_utc();
    if (u.p.utc_offset_min) { /* follows summer/winter time automatically */
        u.cfg.utc_offset_min = u.p.utc_offset_min(u.p.ctx, now);
    }
    const bool night = pet_is_night(&u.cfg, now);
    if (night != u.night || !u.brightness_set) {
        u.night = night;
        u.brightness_set = true;
        brightness();
    }
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        const uint8_t pct = pet_need_percent(&u.s, (pet_need_t)n);
        lv_bar_set_value(u.need_bar[n], pct, LV_ANIM_ON);
        const bool low = pct < 30;
        if (low != u.need_pulsing[n]) { /* low needs pulse gently */
            u.need_pulsing[n] = low;
            lv_anim_delete(u.need_icon[n], set_opa);
            set_opa(u.need_icon[n], LV_OPA_COVER);
            if (low) {
                lv_anim_t a;
                lv_anim_init(&a);
                lv_anim_set_var(&a, u.need_icon[n]);
                lv_anim_set_exec_cb(&a, set_opa);
                lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_30);
                lv_anim_set_duration(&a, 700);
                lv_anim_set_reverse_duration(&a, 700);
                lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
                lv_anim_start(&a);
            }
        }
    }
    update_cells();
    ui_kuboli_update(pet_mood(&u.s, now), pet_stage(&u.s), lowest_need());
}

static void do_action(pet_action_t a)
{
    const int64_t now = now_utc();
    pet_advance(&u.s, &u.cfg, now);
    const bool was_asleep = u.s.asleep;
    const pet_result_t r = pet_action(&u.s, &u.cfg, a, now);
    if (r == PET_RESULT_OK) {
        static const ui_react_t k_react[PET_ACTION_COUNT] = {
            [PET_ACTION_FEED] = UI_REACT_EAT,       [PET_ACTION_PLAY] = UI_REACT_PLAY,
            [PET_ACTION_CLEAN] = UI_REACT_WASH,     [PET_ACTION_PET] = UI_REACT_PET,
            [PET_ACTION_SHAKE] = UI_REACT_WAKE,     [PET_ACTION_SHAKE_HARD] = UI_REACT_WAKE,
            [PET_ACTION_GOOD_NIGHT] = UI_REACT_PET, [PET_ACTION_GOOD_MORNING] = UI_REACT_WAKE,
        };
        if (a != PET_ACTION_GOOD_NIGHT && a != PET_ACTION_SHAKE_HARD &&
            !(a == PET_ACTION_PET && was_asleep)) {
            ui_kuboli_react(k_react[a]);
        }
        sound(a == PET_ACTION_PET ? UI_SOUND_HAPPY : UI_SOUND_OK);
    } else {
        ui_kuboli_react(UI_REACT_NO);
        sound(UI_SOUND_NO);
    }
    saved();
    refresh();
}

static void btn_cb(lv_event_t *e)
{
    switch ((btn_t)(uintptr_t)lv_event_get_user_data(e)) {
    case BTN_FEED:
        do_action(PET_ACTION_FEED);
        break;
    case BTN_PLAY:
        do_action(PET_ACTION_PLAY);
        break;
    case BTN_CLEAN:
        do_action(PET_ACTION_CLEAN);
        break;
    case BTN_SLEEP:
    default:
        do_action(u.s.asleep ? PET_ACTION_GOOD_MORNING : PET_ACTION_GOOD_NIGHT);
        break;
    }
}

static void kuboli_cb(lv_event_t *e)
{
    (void)e;
    do_action(PET_ACTION_PET);
}

static void tick_cb(lv_timer_t *t)
{
    (void)t;
    if (pet_advance(&u.s, &u.cfg, now_utc()) != 0) {
        saved();
    }
    refresh();
    const uint32_t idle = lv_display_get_inactive_time(NULL);
    if (u.controls_shown && idle > CONTROLS_HIDE_MS) {
        controls_show(false);
    }
    const uint32_t timeout = u.s.asleep ? UI_SCREEN_TIMEOUT_ASLEEP_MS : UI_SCREEN_TIMEOUT_MS;
    if (u.screen_on && idle > timeout) {
        ui_set_screen_on(false);
    }
}

static void shift_cb(lv_timer_t *t)
{
    (void)t;
    static const int8_t k_dx[4] = {0, 2, 2, 0}, k_dy[4] = {0, 0, 2, 2};
    u.shift = (uint8_t)((u.shift + 1) % 4);
    lv_obj_set_pos(u.root, k_dx[u.shift], k_dy[u.shift]);
}

static void wake_cb(lv_event_t *e)
{
    (void)e;
    if (!u.s.asleep) { /* while Kuboli sleeps, only a key wakes the screen */
        ui_set_screen_on(true);
    }
}

static void reveal_cb(lv_event_t *e)
{
    (void)e;
    controls_show(true);
}

static void parents_close_cb(lv_event_t *e)
{
    (void)e;
    if (u.parents) {
        lv_obj_delete(u.parents);
        u.parents = NULL;
    }
}

/* Placeholder (ADR 0016): settings follow in a later phase. */
static void parents_open(void)
{
    if (u.parents) {
        return;
    }
    u.parents = lv_obj_create(lv_layer_top());
    lv_obj_set_size(u.parents, 400, 300);
    lv_obj_center(u.parents);
    lv_obj_set_style_bg_color(u.parents, lv_color_hex(UI_COLOR_PANEL), 0);
    lv_obj_set_style_border_color(u.parents, lv_color_hex(UI_COLOR_LINE), 0);
    lv_obj_set_style_text_color(u.parents, lv_color_hex(0xE8E8F0), 0);
    lv_obj_set_style_text_font(u.parents, &lv_font_montserrat_24, 0);
    lv_obj_t *l = lv_label_create(u.parents);
    const pet_state_t *s = &u.s;
    lv_label_set_text_fmt(l, "Eltern\n\nAlter: %d Tage\nPhase: %s\n(Einstellungen folgen)",
                          (int)(s->age_s / 86400), pet_stage_name(pet_stage(s)));
    lv_obj_align(l, LV_ALIGN_TOP_LEFT, 8, 8);
    lv_obj_t *b = lv_button_create(u.parents);
    lv_obj_set_size(b, 96, 64);
    lv_obj_align(b, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_add_event_cb(b, parents_close_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *x = lv_label_create(b);
    lv_label_set_text(x, LV_SYMBOL_CLOSE);
    lv_obj_center(x);
}

static void hud_hold_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
        u.hold_start = lv_tick_get();
    } else if (lv_tick_elaps(u.hold_start) >= PARENTS_HOLD_MS) {
        parents_open();
        u.hold_start = lv_tick_get() + 100000; /* once per press */
    }
}

static void build_hud(lv_obj_t *parent)
{
    static const lv_image_dsc_t *const k_icon[PET_NEED_COUNT] = {&icon_apple_40, &icon_bolt_40,
                                                                 &icon_star_40, &icon_drop_40};
    static const uint32_t k_color[PET_NEED_COUNT] = {UI_COLOR_SATIETY, UI_COLOR_ENERGY,
                                                     UI_COLOR_FUN, UI_COLOR_HYGIENE};
    lv_obj_t *hud = lv_obj_create(parent);
    lv_obj_remove_flag(hud, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(hud);
    lv_obj_set_size(hud, 360, 72);
    lv_obj_align(hud, LV_ALIGN_TOP_MID, 0, 28);
    lv_obj_set_flex_flow(hud, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(hud, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_add_event_cb(hud, hud_hold_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(hud, hud_hold_cb, LV_EVENT_PRESSING, NULL);
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        lv_obj_t *cell = u.need_cell[n] = lv_obj_create(hud);
        u.cell_visible[n] = true;
        lv_obj_remove_style_all(cell);
        lv_obj_remove_flag(cell, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_size(cell, 72, 72);
        u.need_icon[n] = lv_image_create(cell);
        lv_image_set_src(u.need_icon[n], k_icon[n]);
        lv_obj_set_style_image_recolor(u.need_icon[n], lv_color_hex(k_color[n]), 0);
        lv_obj_set_style_image_recolor_opa(u.need_icon[n], LV_OPA_COVER, 0);
        lv_obj_align(u.need_icon[n], LV_ALIGN_TOP_MID, 0, 0);
        u.need_bar[n] = lv_bar_create(cell);
        lv_obj_set_size(u.need_bar[n], 56, 10);
        lv_obj_align(u.need_bar[n], LV_ALIGN_BOTTOM_MID, 0, -6);
        lv_bar_set_range(u.need_bar[n], 0, 100);
        lv_obj_set_style_bg_color(u.need_bar[n], lv_color_hex(UI_COLOR_LINE), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(u.need_bar[n], LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_bg_color(u.need_bar[n], lv_color_hex(k_color[n]), LV_PART_INDICATOR);
        lv_obj_set_style_radius(u.need_bar[n], 5, LV_PART_MAIN);
        lv_obj_set_style_radius(u.need_bar[n], 5, LV_PART_INDICATOR);
    }
}

static void build_buttons(lv_obj_t *parent)
{
    static const lv_image_dsc_t *const k_icon[BTN_COUNT] = {&icon_apple_64, &icon_ball_64,
                                                            &icon_soap_64, &icon_moon_64};
    /* each button wears the color of the need it fills; sleeping recharges energy */
    static const uint32_t k_color[BTN_COUNT] = {UI_COLOR_SATIETY, UI_COLOR_FUN, UI_COLOR_HYGIENE,
                                                UI_COLOR_ENERGY};
    u.btn_box = lv_obj_create(parent);
    lv_obj_remove_style_all(u.btn_box);
    lv_obj_remove_flag(u.btn_box, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(u.btn_box, LV_PCT(100), BTN_SIZE + 40);
    lv_obj_align(u.btn_box, LV_ALIGN_BOTTOM_MID, 0, 0);
    for (int b = 0; b < BTN_COUNT; b++) {
        lv_obj_t *btn = lv_button_create(u.btn_box);
        lv_obj_remove_style_all(btn);
        lv_obj_set_size(btn, BTN_SIZE, BTN_SIZE);
        lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, (b * 2 - 3) * BTN_STEP / 2, -26);
        lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(btn, lv_color_hex(UI_COLOR_PANEL), 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(btn, lv_color_hex(k_color[b]), 0);
        lv_obj_set_style_border_width(btn, 3, 0);
        lv_obj_set_style_border_opa(btn, LV_OPA_70, 0);
        lv_obj_set_style_bg_color(btn, lv_color_hex(UI_COLOR_LINE), LV_STATE_PRESSED);
        lv_obj_set_style_translate_y(btn, 3, LV_STATE_PRESSED);
        lv_obj_add_event_cb(btn, btn_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)b);
        lv_obj_t *img = lv_image_create(btn);
        lv_image_set_src(img, k_icon[b]);
        lv_obj_set_style_image_recolor(img, lv_color_hex(k_color[b]), 0);
        lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
        lv_obj_center(img);
    }
}

void ui_init(const ui_platform_t *platform, const pet_config_t *cfg, const pet_state_t *initial)
{
    u.p = *platform;
    u.cfg = *cfg;
    if (initial) {
        u.s = *initial;
    } else {
        pet_init(&u.s, &u.cfg, now_utc());
    }
    u.screen_on = true;
    u.controls_shown = true;

    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    u.root = lv_obj_create(scr);
    lv_obj_remove_style_all(u.root);
    lv_obj_remove_flag(u.root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(u.root, LV_PCT(100), LV_PCT(100));

    build_hud(u.root);
    u.kuboli = ui_kuboli_create(u.root);
    lv_obj_align(u.kuboli, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_event_cb(u.kuboli, kuboli_cb, LV_EVENT_CLICKED, NULL);
    build_buttons(u.root);

    u.reveal_layer = lv_obj_create(scr); /* above root: catches the tap that shows the controls */
    lv_obj_remove_style_all(u.reveal_layer);
    lv_obj_set_size(u.reveal_layer, LV_PCT(100), LV_PCT(100));
    lv_obj_add_flag(u.reveal_layer, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(u.reveal_layer, reveal_cb, LV_EVENT_PRESSED, NULL);

    u.wake_layer = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(u.wake_layer);
    lv_obj_set_size(u.wake_layer, LV_PCT(100), LV_PCT(100));
    lv_obj_add_flag(u.wake_layer, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(u.wake_layer, wake_cb, LV_EVENT_PRESSED, NULL);

    lv_timer_create(tick_cb, TICK_MS, NULL);
    lv_timer_create(shift_cb, PIXEL_SHIFT_MS, NULL);
    if (u.p.utc_offset_min) {
        u.cfg.utc_offset_min = u.p.utc_offset_min(u.p.ctx, now_utc());
    }
    pet_advance(&u.s, &u.cfg, now_utc());
    refresh();
}

void ui_set_screen_on(bool on)
{
    if (on == u.screen_on) {
        return;
    }
    u.screen_on = on;
    if (on) {
        lv_obj_add_flag(u.wake_layer, LV_OBJ_FLAG_HIDDEN);
        lv_display_trigger_activity(NULL);
        controls_show(true);
    } else {
        lv_obj_remove_flag(u.wake_layer, LV_OBJ_FLAG_HIDDEN); /* next touch only wakes */
    }
    if (u.p.set_display_on) {
        u.p.set_display_on(u.p.ctx, on);
    }
    if (on) {
        brightness();
    } else if (u.p.set_brightness) {
        u.p.set_brightness(u.p.ctx, 0);
    }
}

bool ui_screen_is_on(void)
{
    return u.screen_on;
}

void ui_input_activity(void)
{
    lv_display_trigger_activity(NULL);
    ui_set_screen_on(true);
    controls_show(true);
}

void ui_input_shake(bool hard)
{
    if (!u.screen_on && u.s.asleep) {
        return; /* a sleeping Kuboli is woken by a key only */
    }
    ui_input_activity();
    do_action(hard ? PET_ACTION_SHAKE_HARD : PET_ACTION_SHAKE);
}

const pet_state_t *ui_pet_state(void)
{
    return &u.s;
}

void ui_debug_set_state(const pet_state_t *s)
{
    u.s = *s;
    refresh();
}

void ui_debug_action(pet_action_t a)
{
    do_action(a);
}

void ui_debug_blink(bool on)
{
    ui_kuboli_set_blink(on);
}
