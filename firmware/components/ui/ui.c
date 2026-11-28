#include "ui.h"
#include "ui_fonts.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "assets/ui_icons.h"
#include "minigame.h"
#include "texts.h"
#include "timeutil.h"
#include "ui_games.h"
#include "ui_kids.h"
#include "ui_kuboli.h"
#include "ui_nightlight.h"
#include "ui_parents.h"
#include "ui_pin.h"
#include "ui_silly.h"
#include "ui_theme.h"

#define TICK_MS 1000
#define PIXEL_SHIFT_MS 60000 /* AMOLED: move the whole screen by a few pixels every minute */
#define PARENTS_HOLD_MS 3000 /* ADR 0004: parents' menu behind a long press */
#define BTN_SIZE 88
#define BTN_STEP 102
#define CONTROLS_HIDE_MS 8000 /* buttons and bars fade out without touch (ADR 0016) */
#define FADE_MS 300
#define SPEECH_MS 3500    /* how long a spoken line stays */
#define SPEECH_Y 14       /* over the need bar: Kuboli and its bubble stay free */
#define DRAG_START_PX 24  /* a press on the apple that travels this far becomes a drag */
#define DRAG_LIFT_PX 85   /* the dragged apple floats above the finger, so it stays visible */
#define DRAG_OVER_PX 20   /* the dragged item counts as over Kuboli this close to its body */
#define MOUTH_REACH_PX 45 /* the apple this close to the mouth is eaten at once (user) */
#define DRAG_BACK_MS 250
#define RUB_PATH_PX 2000 /* rubbing this far washes 0 % to 100 % (user: 900 felt too quick) */
#define BUBBLES 8
#define BUBBLE_EVERY_PX 60
#define BRUSH_PATH_PX                                                                              \
    3000 /* brushing at the mouth this far: teeth clean (user: more than washing) */
#define BRUSH_REACH_PX 70 /* the toothbrush counts as at the mouth this close */
#define CONFETTI 12
/* the timer ran out (user, 2026-11-06): it rings every 5 s in the first minute, then every
 * 10 s; after 5 minutes only visibly, until the child taps Kuboli */
#define ALARM_FAST_MS 5000
#define ALARM_FAST_RINGS 12 /* the first minute */
#define ALARM_SLOW_MS 10000
#define ALARM_QUIET_MS 300000
#define HATCH_DAY 1000 /* birthday code for the hatching day itself: hat only */
#define CONFETTI_EVERY_MS                                                                          \
    9000                    /* birthday: a burst of confetti this often while the screen is on     \
                             */
#define HATCH_ALONE_MS 4000 /* the new baby alone on the screen before bar and buttons (user) */
#define BUBBLE_MS 700
#define BUBBLE_RISE_PX 50
#define STROKE_PATH_PX 50      /* a press that travels this far over Kuboli is a stroke */
#define TICKLE_TAPS 3          /* this many taps ... */
#define TICKLE_GAP_MS 400      /* ... each within this time of the previous one: tickling */
#define PET_MIN_MS 3000        /* the game core counts stroking at most every 3 s */
#define PARENTS_IDLE_MS 120000 /* the parents' menu closes after 2 min without a touch */
#define IDLE_MIN_MS 8000       /* idle actions (look, hop, yawn, wiggle) every 8..20 s */
#define IDLE_MAX_MS 20000
#define CALL_MIN_S 7200 /* a soft call for attention at most every 2 h */
/* the star is at risk (user, 2026-11-15, mockup W1): sad in one go this many minutes, before the
 * star is lost after pet_balance.sad_comfort_min (120); the screen then lights for a short time */
static const uint8_t k_warn_min[] = {30, 60, 75, 85, 90};
#define WARN_COUNT (sizeof(k_warn_min) / sizeof(k_warn_min[0]))
#define WARN_SCREEN_MS 8000
/* more insistent towards the end: the call once, twice, three times (user: no alarm) */
static const uint8_t k_warn_calls[] = {1, 1, 2, 2, 3};
#define WARN_CALL_GAP_MS 700
#define GREET_SOUND_MS 60000
/* Board +X points to the screen's right (to be confirmed on the board, docs/hardware.md);
 * flip to -1 if the eyes look uphill. */
#define TILT_SIGN_X 1
#define TILT_FULL_PERMILLE 500 /* lateral tilt of 0.5 g (~30 degrees) looks fully sideways */
#define TILT_SMOOTH 4          /* exponential smoothing: new = old + (target - old) / N */
#define TILT_STEP 40           /* redraw only for gaze changes above 4 % */
#define TILT_PITCH_FULL 300    /* 0.3 g change along the screen vertical: fully up/down */
#define TILT_BASE_FOLLOW 50    /* at 10 Hz the up/down reference follows within ~5 s */
#define SLIDE_X_MAX_PX 60      /* sideways slide at 90 degrees, growing with the tilt */
#define SLIDE_Y_MAX_PX 20      /* up/down slide, limited by the needs bar and the buttons */
#define UPSIDE_MG -600         /* screen-vertical gravity below this: held upside down */
#define UPSIDE_MS 400          /* held so: surprised before it falls onto its head */
#define UPSIDE_GIGGLE_MS 30000 /* relief giggle and sound at most every 30 s */
#define FALL_MG 600            /* gravity along the screen above this: standing on that edge */
#define FALL_FLAT_MG 800       /* through the screen above this: lying flat, counts as upright */
/* on one edge this long, Kuboli falls over onto it; onto its head (seen from Kuboli) later, so
 * it looks surprised first (user, 2026-10-30: 3 s was too late). Times, not samples: the board
 * delivers fewer while drawing keeps the display lock (2026-11-01: the fall took up to 3.6 s). */
#define FALL_MS 1000
#define FALL_HEAD_MS 1500
#define STAND_MS 1000   /* upright again: it gets back up */
#define STAR_FLY_MS 700 /* the claimed star flies into the top bar (user, 2026-10-19) */
#define STAR_BIG_Y 92   /* the big star waits above Kuboli's head */
#define STAR_ZOOM 256   /* LVGL image scale 1:1 */

typedef enum { BTN_FEED = 0, BTN_PLAY, BTN_CLEAN, BTN_SLEEP, BTN_COUNT } btn_t;

static struct {
    ui_platform_t p;
    pet_config_t cfg;
    ui_settings_t settings;
    pet_state_t s;
    lv_obj_t *root, *kuboli, *wake_layer, *reveal_layer, *btn_box, *btn[BTN_COUNT];
    lv_obj_t *speech, *speech_label, *speech_icon, *speech_cross;
    lv_obj_t *batt, *batt_fill, *batt_bolt; /* battery drawn in the speech bubble (phase 8) */
    ui_battery_t battery;
    bool batt_known, batt_low, batt_low_pending, batt_full_pending;
    int64_t batt_said_utc, batt_critical_utc;
    lv_obj_t *batt_hud; /* small red battery at the top while the battery is low */
    /* while charging: a battery that fills up, the percent in it, a bolt beside it */
    lv_obj_t *charge_hud, *charge_fill, *charge_label, *charge_bolt;
    int16_t charge_pct;  /* shown, -1: not yet */
    lv_obj_t *drag_icon; /* the apple or soap that follows the finger (care by dragging) */
    lv_obj_t *bubble[BUBBLES];
    lv_point_t drag_start, drag_last;
    btn_t drag_btn;
    int32_t rub_path;   /* px rubbed over Kuboli with the soap */
    int32_t wash_from;  /* hygiene when the soap was picked up */
    int32_t brush_path; /* px brushed at the mouth; kept until the teeth are clean */
    bool teeth_shown;   /* the wash button shows the toothbrush */
    bool hatch_alone;   /* just unwrapped: the baby is shown alone for a moment */
    lv_obj_t *confetti[CONFETTI];
    int64_t timer_end_utc; /* parents' timer (0 = off); RAM only */
    bool alarm;            /* the timer ran out and Kuboli calls until it is tapped */
    uint32_t alarm_start;  /* tick of the first ring */
    uint32_t alarm_rings;  /* rings so far (sounded or, after 5 minutes, due) */
    lv_obj_t *timer_hud, *timer_icon, *timer_label;
    int birthday;          /* today: 0 none, -1..-4 weeks old, 1..11 months, 12, 24 (years) */
    int32_t birthday_said; /* local date (yyyymmdd) the birthday note was shown */
    uint32_t last_confetti;
    uint8_t next_bubble;
    bool dragging, drag_done;
    lv_timer_t *speech_timer;
    bool speech_on; /* a bubble is shown: the star counter steps aside */
    bool play_resting;
    lv_obj_t *need_cell[PET_NEED_COUNT], *need_icon[PET_NEED_COUNT], *need_bar[PET_NEED_COUNT];
    bool need_pulsing[PET_NEED_COUNT], cell_visible[PET_NEED_COUNT];
    bool ready; /* ui_init() done; inputs before that are ignored */
    bool screen_on, night, brightness_set, controls_shown;
    uint32_t turned_tick; /* Kuboli was last turned onto another edge (keeps the screen on) */
    uint32_t last_relief; /* the relieved "ooh" when off its head, at most every 30 s */
    bool relieved;        /* last_relief is set (the first one may come right after boot) */
    uint8_t fell_from;    /* the orientation it last fell over from */
    uint8_t nl_level;     /* night light: 0 off, 1..3 */
    bool nl_fading, nl_root_was_hidden, nl_changing, nl_shown;
    bool nl_forced;    /* power measurement: the night light by day (ui_debug_nightlight) */
    bool nl_day;       /* lit outside the night rest by KEY3: Kuboli was put to bed */
    uint32_t nl_night; /* a number per night: where moon and stars sit (burn-in) */
    int64_t nl_start_utc, nl_shift_utc, nl_change_utc;
    uint8_t shift;
    uint32_t hold_start, last_pet, last_tap;
    bool hold_armed;
    lv_obj_t *hud;
    uint8_t pin_tries; /* wrong PINs in a row */
    bool pin_locked;
    int64_t pin_locked_utc;          /* real time: the board pauses LVGL's clock while dark */
    lv_timer_t *pin_lock_timer;      /* countdown while the locked pad is open */
    lv_obj_t *star_btn, *star_label; /* stars collected; opens the children's menu */
    lv_obj_t *claim;                 /* a star earned yesterday, waiting to be tapped */
    bool claim_shown, claim_flying, star_visible;
    uint8_t theme_before; /* theme when the children's menu opened */
    int32_t stroke_path;
    uint8_t taps;
    bool pet_counted, greet_pending, called_once, call_test;
    uint8_t warn_next;  /* the next of k_warn_min to warn at in this sad spell */
    bool warn_short;    /* the screen was lit by a warning: dark again after WARN_SCREEN_MS */
    uint32_t warn_tick; /* when */
    int64_t last_call_utc;
    uint32_t last_greet_sound;
    /* the silly mode (ADR 0027): on, the face shown (-1 none yet), the last shaking or tapping,
     * the last new face, the shuffle bag */
    bool silly;
    int8_t silly_face;
    uint32_t silly_input, silly_shown;
    mg_silly_t silly_bag;
} u;

static int64_t now_utc(void)
{
    return u.p.now_utc ? u.p.now_utc(u.p.ctx) : 0;
}

/* one line per UI event for the serial log and the simulator's checks */
static void trace(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void trace(const char *fmt, ...)
{
    if (!u.p.trace) {
        return;
    }
    char line[96];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    u.p.trace(u.p.ctx, line);
}

static bool menu_open(void)
{
    return ui_parents_is_open() || ui_kids_is_open() || ui_pin_is_open() || ui_games_is_open();
}

static void silly_end(const char *why);
static void silly_input(void);
static void silly_tick(void);

static void sound(ui_sound_t s)
{
    /* no sounds during night rest (ADR 0016); the silly mode has only its own (ADR 0027) */
    if (u.p.play_sound && !u.night && !u.silly) {
        u.p.play_sound(u.p.ctx, s);
    }
}

/* fallen over: the plop on landing (user, 2026-10-30: at the start of the slower tip it came
 * half a second early); back on its feet as well (user, 2026-10-31: turned back it was silent,
 * since falling over after 1 s leaves no time for the relief giggle) */
static bool relief_due(void)
{
    if (u.relieved && lv_tick_elaps(u.last_relief) < UPSIDE_GIGGLE_MS) {
        return false;
    }
    u.relieved = true;
    u.last_relief = lv_tick_get();
    return true;
}

static void landed_cb(uint8_t quarter_turns, bool settled)
{
    if (!settled) {
        sound(UI_SOUND_GIGGLE);
        return;
    }
    /* back on its feet from its head: relieved, as when turned back before the fall (user,
     * 2026-10-31: the "ooh" was missing since it falls onto its head after 1.5 s); only once
     * the landing is over, which then looks as from any side (user: "completely different") */
    if (quarter_turns == 0 && u.fell_from == 2 && relief_due()) {
        ui_kuboli_react(UI_REACT_PET);
        sound(UI_SOUND_HAPPY);
    }
}

static void sound_later_cb(lv_timer_t *t)
{
    sound((ui_sound_t)(uintptr_t)lv_timer_get_user_data(t));
}

static void sound_later(ui_sound_t s, uint32_t delay_ms)
{
    lv_timer_t *t = lv_timer_create(sound_later_cb, delay_ms, (void *)(uintptr_t)s);
    lv_timer_set_repeat_count(t, 1); /* deletes itself after running once */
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

static void set_opa(void *obj, int32_t v)
{
    lv_obj_set_style_image_opa(obj, (lv_opa_t)v, 0);
}

static void set_label_opa(void *obj, int32_t v)
{
    lv_obj_set_style_text_opa(obj, (lv_opa_t)v, 0);
}

static void update_offset(int64_t now)
{
    u.cfg.utc_offset_min =
        u.settings.auto_dst ? timeutil_cet_offset_min(now) : u.settings.fixed_offset_min;
}

static void apply_settings(const ui_settings_t *st)
{
    u.settings = *st;
    txt_set_lang((txt_lang_t)st->lang);
    if (u.p.set_volume) {
        u.p.set_volume(u.p.ctx, st->volume);
    }
    u.cfg.night_start_min = st->night_start_min;
    u.cfg.night_end_min = st->night_end_min;
    update_offset(now_utc());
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
    /* nothing to look after while still wrapped, and the new baby first appears alone */
    const bool gift = pet_unhatched(&u.s) || u.hatch_alone;
    const bool star = !gift && u.controls_shown && !u.speech_on; /* it peeked over the bubble */
    if (star != u.star_visible) {
        u.star_visible = star;
        fade(u.star_btn, star);
    }
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        const bool visible = !gift && (u.controls_shown || u.need_pulsing[n]);
        if (visible != u.cell_visible[n]) {
            u.cell_visible[n] = visible;
            fade(u.need_cell[n], visible);
        }
    }
}

static void controls_show(bool show)
{
    if (show && u.alarm) {
        return; /* while it rings the buttons stay hidden: picking it up or a key showed them
                 * (user, 2026-11-07); the first tap switches the alarm off, then they show */
    }
    if (show == u.controls_shown) {
        return;
    }
    u.controls_shown = show;
    fade(u.btn_box, show);
    update_cells();
    if (show) {
        lv_obj_set_hidden(u.reveal_layer, true);
    } else {
        lv_obj_set_hidden(u.reveal_layer, false); /* next tap only reveals */
    }
}

/* Dirt shown on Kuboli (backlog #9): none while it is still fairly clean, clearly visible when
 * dirty (user, 2026-10-18). Piecewise linear. While rubbing, see rub(). */
static lv_opa_t dirt_for(int32_t h)
{
    static const struct {
        uint8_t pct;
        lv_opa_t opa;
    } k_curve[] = {{100, 0}, {70, 0}, {50, 110}, {30, 185}, {10, 255}, {0, 255}};
    for (size_t i = 1; i < sizeof(k_curve) / sizeof(k_curve[0]); i++) {
        const int32_t hi = PET_NEED_MAX * k_curve[i - 1].pct / 100;
        const int32_t lo = PET_NEED_MAX * k_curve[i].pct / 100;
        if (h >= lo) {
            if (h >= hi) {
                return k_curve[i - 1].opa;
            }
            return (lv_opa_t)(k_curve[i].opa -
                              (k_curve[i].opa - k_curve[i - 1].opa) * (h - lo) / (hi - lo));
        }
    }
    return LV_OPA_COVER;
}

static void charge_hud(void);

static void refresh(void)
{
    const int64_t now = now_utc();
    update_offset(now);
    const bool night = pet_is_night(&u.cfg, now);
    if (night != u.night || !u.brightness_set) {
        u.night = night;
        u.brightness_set = true;
        brightness();
    }
    charge_hud();
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        const uint8_t pct = pet_need_percent(&u.s, (pet_need_t)n);
        lv_bar_set_value(u.need_bar[n], pct, LV_ANIM_ON);
        const bool low = pet_need_low(&u.s, (pet_need_t)n); /* same test as the mood */
        if (low != u.need_pulsing[n]) {                     /* low needs pulse gently */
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
    const bool resting = pet_play_resting(&u.s, now); /* the ball fades while Kuboli rests */
    if (resting != u.play_resting) {
        u.play_resting = resting;
        lv_obj_set_style_opa(u.btn[BTN_PLAY], resting ? LV_OPA_40 : LV_OPA_COVER, 0);
    }
    if (!u.dragging) { /* while the soap rubs, the dirt fades with the rubbing */
        ui_kuboli_set_dirt(dirt_for(u.s.need[PET_NEED_HYGIENE]));
    }
    /* teeth due (user, 2026-10-18/19): the wash button offers the toothbrush, the bubble asks */
    const bool teeth = pet_teeth_due(&u.s);
    if (!teeth) {
        u.brush_path = 0;
    }
    if (teeth != u.teeth_shown && !u.dragging) {
        u.teeth_shown = teeth;
        lv_obj_t *img = lv_obj_get_child(u.btn[BTN_CLEAN], 0);
        lv_image_set_src(img, teeth ? &icon_toothbrush_64 : &icon_soap_64);
    }
    ui_kuboli_set_teeth(teeth && !u.s.asleep);
    ui_kuboli_set_gift(pet_unhatched(&u.s));
    ui_kuboli_set_theme((pet_theme_t)u.s.theme);
    const bool gift = pet_unhatched(&u.s) || u.hatch_alone;
    if (gift != lv_obj_is_hidden(u.btn_box)) {
        if (gift) {
            lv_obj_set_hidden(u.btn_box, true);
        } else {
            lv_obj_set_hidden(u.btn_box, false);
        }
    }
    update_cells();
    if (!u.claim_flying) { /* while a star flies, the counter goes up when it arrives */
        lv_label_set_text_fmt(u.star_label, "%u", (unsigned)u.s.stars);
    }
    ui_kuboli_update(pet_mood(&u.s, now), pet_stage(&u.s), pet_need_to_show(&u.s));
}

static void battery_hud(void);
static void timer_hud(int64_t now);

/* A short spoken line above Kuboli; with an icon so children who cannot read get it too. */
static void speech_hide_cb(lv_timer_t *t)
{
    (void)t;
    u.speech_timer = NULL;
    lv_obj_fade_out(u.speech, FADE_MS, 0);
    u.speech_on = false;
    update_cells();
    battery_hud();
    timer_hud(now_utc());
}

/* the bubble goes at once (a new Kuboli must not hear the old one's last words) */
static void speech_stop(void)
{
    if (u.speech_timer) {
        lv_timer_delete(u.speech_timer);
        u.speech_timer = NULL;
    }
    lv_obj_fade_out(u.speech, FADE_MS, 0);
    u.speech_on = false;
    update_cells();
    battery_hud();
    timer_hud(now_utc());
}

/* icon: a crossed-out button symbol for children who cannot read yet (user, 2026-10-17) */
static void say_icon(const char *text, const lv_image_dsc_t *icon, uint32_t color,
                     uint32_t delay_ms, bool crossed)
{
    lv_label_set_text(u.speech_label, text);
    lv_obj_set_hidden(u.batt, true);
    if (icon) {
        lv_image_set_src(u.speech_icon, icon);
        lv_obj_set_style_image_recolor(u.speech_icon, lv_color_hex(color), 0);
        lv_obj_set_hidden(u.speech_icon, false);
        if (crossed) {
            lv_obj_set_hidden(u.speech_cross, false); /* "not now" */
        } else {
            lv_obj_set_hidden(u.speech_cross, true);
        }
        lv_obj_set_hidden(lv_obj_get_parent(u.speech_icon), false);
    } else {
        lv_obj_set_hidden(lv_obj_get_parent(u.speech_icon), true);
    }
    lv_obj_fade_in(u.speech, FADE_MS, delay_ms);
    u.speech_on = true;
    update_cells();
    battery_hud();
    timer_hud(now_utc());
    if (u.speech_timer) {
        lv_timer_delete(u.speech_timer);
    }
    u.speech_timer = lv_timer_create(speech_hide_cb, delay_ms + SPEECH_MS, NULL);
    lv_timer_set_repeat_count(u.speech_timer, 1);
}

static void say(const char *text, const lv_image_dsc_t *icon, uint32_t color, uint32_t delay_ms)
{
    say_icon(text, icon, color, delay_ms, true); /* icons say "not now" */
}

/* Battery notes (phase 8): a drawn battery instead of the icon, for children who cannot read. */
#define BATT_LOW_PCT 20
#define BATT_OK_PCT 25 /* hysteresis: the fuel gauge jumps by a few percent */
#define BATT_REPEAT_S (30 * 60)
#define BATT_FILL_W 40
#define BATT_CRITICAL_PCT 10
#define BATT_CRITICAL_REPEAT_S (10 * 60) /* critical: screen on and a call, every 10 min */
#define CHARGE_W 70 /* the charging indicator's battery (user, 2026-11-03, mockup B2) */
#define CHARGE_H 26
#define CHARGE_BOLT_W 24
#define CHARGE_LEFT 48 /* clear of the round display corner, radius ~78 px (hardware.md) */
#define UI_COLOR_CHARGE_FILL                                                                       \
    0x2F7D32 /* darker than the star green: the white percent stays                                \
              * readable on the fill and on the empty part */

static void say_battery(const char *text, uint8_t pct, bool charging)
{
    say(text, NULL, 0, 0);
    lv_obj_t *box = lv_obj_get_parent(u.speech_icon);
    lv_obj_set_hidden(box, false);
    lv_obj_set_hidden(u.speech_icon, true);
    lv_obj_set_hidden(u.speech_cross, true);
    lv_obj_set_hidden(u.batt, false);
    const uint32_t color = charging || pct > BATT_LOW_PCT ? UI_COLOR_FUN : UI_COLOR_NO;
    lv_obj_set_width(u.batt_fill, BATT_FILL_W * (pct < 8 ? 8 : pct) / 100);
    lv_obj_set_style_bg_color(u.batt_fill, lv_color_hex(color), 0);
    if (charging) {
        lv_obj_set_hidden(u.batt_bolt, false);
    } else {
        lv_obj_set_hidden(u.batt_bolt, true);
    }
}

/* Shown when the screen comes on (or right away if it is on): low battery, or full on the
 * charger, at most every 30 min each. */
static void battery_note(void)
{
    if (!u.screen_on || !u.batt_known || menu_open()) {
        return;
    }
    const int64_t now = now_utc();
    const bool due = now - u.batt_said_utc >= BATT_REPEAT_S;
    if (u.batt_low_pending || (u.batt_low && !u.battery.usb && due)) {
        u.batt_low_pending = false;
        u.batt_said_utc = now;
        char text[40]; /* with the percent left (user, 2026-11-03) */
        snprintf(text, sizeof text, txt(TXT_BATTERY_LOW), (unsigned)u.battery.pct);
        say_battery(text, u.battery.pct, false);
    } else if (u.batt_full_pending || (u.battery.usb && u.battery.full && due)) {
        u.batt_full_pending = false;
        u.batt_said_utc = now;
        say_battery(txt(TXT_BATTERY_FULL), 100, false);
    }
}

void ui_set_battery(const ui_battery_t *b)
{
    if (!u.ready || !b) {
        return;
    }
    const ui_battery_t old = u.battery;
    const bool first = !u.batt_known;
    u.battery = *b;
    u.batt_known = true;
    if (!b->usb && b->pct <= BATT_LOW_PCT && !u.batt_low) {
        u.batt_low = true;
        u.batt_low_pending = true;
    } else if (b->usb || b->pct >= BATT_OK_PCT) {
        u.batt_low = false;
        u.batt_low_pending = false;
    }
    if (!first && b->usb && !old.usb) {
        ui_set_screen_on(true); /* plugging in shows the screen (user, 2026-10-18) */
        say_battery(txt(TXT_BATTERY_THANKS), b->pct, true);
        u.batt_said_utc = now_utc();
        if (b->full) {
            u.batt_full_pending = true; /* not over the thanks: "full" on the next screen-on */
        }
        return;
    }
    if (b->usb && b->full && !(old.usb && old.full)) {
        u.batt_full_pending = true;
        if (!first && !u.night) {
            ui_set_screen_on(true); /* charging finished: show it (user); not during night rest */
        }
    }
    if (!b->usb) {
        u.batt_full_pending = false;
    }
    battery_hud();
    battery_note();
}

/* The charging indicator (user, 2026-11-03, mockup B2): while the cable is in, also in the night
 * rest since 2026-11-07 (the night light hides the whole screen anyway), and out of a bubble's way
 * like the low battery. The charge limit counts as full: 100 %, no bolt. */
static void charge_hud(void)
{
    /* also in the night rest, like every symbol: only while the screen is on anyway (user,
     * 2026-11-07); it never switches the screen on itself */
    const bool show = u.batt_known && u.battery.usb && !u.speech_on;
    if (show == lv_obj_is_hidden(u.charge_hud)) {
        lv_obj_set_hidden(u.charge_hud, !show);
    }
    const int16_t pct = u.battery.full ? 100 : (int16_t)LV_MIN(u.battery.pct, 100);
    if (!show || pct == u.charge_pct) {
        return;
    }
    u.charge_pct = pct;
    lv_label_set_text_fmt(u.charge_label, "%d %%", (int)pct);
    lv_obj_set_width(u.charge_fill,
                     lv_obj_get_content_width(lv_obj_get_parent(u.charge_fill)) * pct / 100);
    lv_obj_set_hidden(u.charge_bolt, pct >= 100);
}

/* Low battery stays visible: a small red battery above the need bar (not only a short note). */
static void battery_hud(void)
{
    charge_hud();
    /* out of the bubble's way (it peeked over it); the bubble says it anyway */
    const bool show = u.batt_known && u.batt_low && !u.battery.usb && !u.speech_on;
    if (show == !lv_obj_is_hidden(u.batt_hud)) {
        return;
    }
    if (show) {
        lv_obj_set_hidden(u.batt_hud, false);
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, u.batt_hud);
        lv_anim_set_exec_cb(&a, set_label_opa);
        lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_30);
        lv_anim_set_duration(&a, 900);
        lv_anim_set_reverse_duration(&a, 900);
        lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
        lv_anim_start(&a);
    } else {
        lv_anim_delete(u.batt_hud, set_label_opa);
        lv_obj_set_hidden(u.batt_hud, true);
    }
}

/* Critical battery on its own (user, 2026-10-19): every BATT_CRITICAL_REPEAT_S the screen comes
 * on, Kuboli calls softly and asks for power; never during night rest. Called every tick. */
static void battery_critical(int64_t now)
{
    if (!u.batt_known || u.battery.usb || u.battery.pct > BATT_CRITICAL_PCT || u.night ||
        now - u.batt_critical_utc < BATT_CRITICAL_REPEAT_S) {
        return;
    }
    ui_games_close(); /* the power matters more than a game (ADR 0020) */
    if (menu_open()) {
        return;
    }
    u.batt_critical_utc = now;
    u.batt_said_utc = now;
    ui_set_screen_on(true);
    sound(UI_SOUND_CALL);
    ui_kuboli_react(UI_REACT_YAWN);
    char text[48]; /* with the percent left (user, 2026-11-03) */
    snprintf(text, sizeof text, txt(TXT_BATTERY_CRITICAL), (unsigned)u.battery.pct);
    say_battery(text, u.battery.pct, false);
}

const ui_battery_t *ui_battery(void)
{
    return u.batt_known ? &u.battery : NULL;
}

static const char *action_name(pet_action_t a)
{
    /* not shown: trace names */
    static const char *const k_name[PET_ACTION_COUNT] = {
        "feed",       "play",       "wash",         "pet",   "shake",
        "shake hard", "good night", "good morning", "brush", "hatch"};
    return a < PET_ACTION_COUNT ? k_name[a] : "?";
}

/* "ok", "full", "tired", "night", "resting", "invalid", ..., "napping" */
static const char *result_name(pet_result_t r)
{
    /* not shown: trace names */
    static const char *const k_name[] = {"ok",      "full",     "tired",    "night",  "resting",
                                         "invalid", "no stars", "tomorrow", "napping"};
    return (size_t)r < sizeof(k_name) / sizeof(k_name[0]) ? k_name[r] : "?";
}

static void do_action(pet_action_t a)
{
    const int64_t now = now_utc();
    pet_advance(&u.s, &u.cfg, now);
    const bool was_asleep = u.s.asleep;
    const pet_result_t r = pet_action(&u.s, &u.cfg, a, now);
    trace("action %s %s", action_name(a), result_name(r));
    if (r == PET_RESULT_OK) {
        static const ui_react_t k_react[PET_ACTION_COUNT] = {
            [PET_ACTION_FEED] = UI_REACT_EAT,       [PET_ACTION_PLAY] = UI_REACT_PLAY,
            [PET_ACTION_CLEAN] = UI_REACT_WASH,     [PET_ACTION_PET] = UI_REACT_PET,
            [PET_ACTION_SHAKE] = UI_REACT_WAKE,     [PET_ACTION_SHAKE_HARD] = UI_REACT_WAKE,
            [PET_ACTION_GOOD_NIGHT] = UI_REACT_PET, [PET_ACTION_GOOD_MORNING] = UI_REACT_WAKE,
            [PET_ACTION_BRUSH] = UI_REACT_BRUSHED,
        };
        if (a != PET_ACTION_GOOD_NIGHT && a != PET_ACTION_SHAKE_HARD &&
            !(a == PET_ACTION_PET && was_asleep)) {
            ui_kuboli_react(k_react[a]);
        }
        sound(a == PET_ACTION_PET ? UI_SOUND_HAPPY : UI_SOUND_OK);
        if (a == PET_ACTION_PLAY && pet_play_resting(&u.s, now)) {
            say(txt(TXT_PLAYED_ENOUGH), &icon_ball_64, UI_COLOR_FUN, 1500);
            sound_later(UI_SOUND_SAD, 1500); /* after the play reaction */
        }
    } else if (r == PET_RESULT_NAPPING) { /* no head shaking and no sound: it sleeps on */
        say_icon(txt(TXT_ASLEEP_MOON), &icon_moon_64, UI_COLOR_ENERGY, 0, false);
    } else if (r == PET_RESULT_RESTING) {
        ui_kuboli_react(UI_REACT_YAWN);
        say(txt(TXT_MUST_REST), &icon_ball_64, UI_COLOR_FUN, 0);
        sound(UI_SOUND_SAD);
    } else {
        ui_kuboli_react(UI_REACT_NO);
        sound(UI_SOUND_NO);
    }
    saved();
    refresh();
}

/* Care by dragging (backlog #8, #9): the apple and the soap button can be pulled over to
 * Kuboli. The apple is eaten when let go over Kuboli, who opens its mouth when it comes close.
 * The soap is rubbed back and forth over Kuboli: bubbles rise, the dirt fades and after enough
 * rubbing Kuboli is clean. Let go elsewhere (or the soap too early), the item flies back.
 * A plain tap on either button still works as before. */
static lv_point_t drag_icon_centre(const lv_point_t *p)
{
    return (lv_point_t){p->x, p->y - DRAG_LIFT_PX}; /* above the finger, so it stays visible */
}

/* What counts is where the dragged apple or soap is, not the finger below it (user,
 * 2026-10-19): p is the finger, the item floats DRAG_LIFT_PX above it. */
static bool over_kuboli(const lv_point_t *p)
{
    const lv_point_t c = drag_icon_centre(p);
    lv_area_t a;
    ui_kuboli_body_area(&a);
    lv_area_increase(&a, DRAG_OVER_PX, DRAG_OVER_PX);
    return c.x >= a.x1 && c.x <= a.x2 && c.y >= a.y1 && c.y <= a.y2;
}

static bool near_mouth(const lv_point_t *p, int32_t reach)
{
    const lv_point_t c = drag_icon_centre(p), m = ui_kuboli_mouth();
    const int32_t dx = c.x - m.x, dy = c.y - m.y;
    return dx * dx + dy * dy <= reach * reach;
}

static bool at_mouth(const lv_point_t *p)
{
    return near_mouth(p, MOUTH_REACH_PX);
}

static void drag_place(const lv_point_t *p)
{
    const int32_t half = lv_obj_get_width(u.drag_icon) / 2;
    const lv_point_t c = drag_icon_centre(p);
    lv_obj_set_pos(u.drag_icon, c.x - half, c.y - half);
}

static void drag_back_x(void *obj, int32_t v)
{
    lv_obj_set_x(obj, v);
}

static void drag_back_y(void *obj, int32_t v)
{
    lv_obj_set_y(obj, v);
}

static void drag_back_done(lv_anim_t *a)
{
    lv_obj_set_hidden(a->var, true);
}

static void bubble_y(void *obj, int32_t v)
{
    lv_obj_set_style_translate_y(obj, v, 0);
}

static void bubble_opa(void *obj, int32_t v)
{
    lv_obj_set_style_opa(obj, (lv_opa_t)v, 0);
}

static void bubble_done(lv_anim_t *a)
{
    lv_obj_set_hidden(a->var, true);
}

/* A soap bubble rises from the soap and pops (fades). */
static void bubble_at(const lv_point_t *c)
{
    lv_obj_t *b = u.bubble[u.next_bubble];
    u.next_bubble = (uint8_t)((u.next_bubble + 1) % BUBBLES);
    const int32_t d = (int32_t)lv_rand(16, 34);
    lv_anim_delete(b, NULL);
    lv_obj_set_size(b, d, d);
    lv_obj_set_pos(b, c->x - d / 2 + (int32_t)lv_rand(0, 50) - 25, c->y - d / 2 - 20);
    lv_obj_set_style_translate_y(b, 0, 0);
    lv_obj_set_style_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_hidden(b, false);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, b);
    lv_anim_set_duration(&a, BUBBLE_MS);
    lv_anim_set_exec_cb(&a, bubble_y);
    lv_anim_set_values(&a, 0, -BUBBLE_RISE_PX);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
    lv_anim_set_exec_cb(&a, bubble_opa);
    lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_TRANSP);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_set_completed_cb(&a, bubble_done);
    lv_anim_start(&a);
}

static void drag_fly_back(lv_obj_t *btn)
{
    lv_area_t b;
    lv_obj_get_coords(btn, &b);
    const int32_t half = lv_obj_get_width(u.drag_icon) / 2;
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, u.drag_icon);
    lv_anim_set_duration(&a, DRAG_BACK_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&a, drag_back_x);
    lv_anim_set_values(&a, lv_obj_get_x(u.drag_icon), (b.x1 + b.x2) / 2 - half);
    lv_anim_start(&a);
    lv_anim_set_exec_cb(&a, drag_back_y);
    lv_anim_set_values(&a, lv_obj_get_y(u.drag_icon), (b.y1 + b.y2) / 2 - half);
    lv_anim_set_completed_cb(&a, drag_back_done);
    lv_anim_start(&a);
}

/* Hygiene gained by the rubbing so far: RUB_PATH_PX of rubbing wash from 0 % to 100 %. */
static int32_t rub_gain(void)
{
    return (int32_t)((int64_t)u.rub_path * PET_NEED_MAX / RUB_PATH_PX);
}

/* Would the game core accept the item right now? Asked on a copy of the state, so the rules
 * (full, clean, night) live in one place only (user, 2026-10-18: apple and soap alike). */
static bool wanted(btn_t b)
{
    pet_state_t probe = u.s;
    const int64_t now = now_utc();
    pet_advance(&probe, &u.cfg, now);
    const pet_action_t a = b == BTN_FEED   ? PET_ACTION_FEED
                           : u.teeth_shown ? PET_ACTION_BRUSH
                                           : PET_ACTION_CLEAN;
    return pet_action(&probe, &u.cfg, a, now) == PET_RESULT_OK;
}

/* Ends the drag; the item is used (eaten, washed) or flies back to its button. */
static void drag_end(lv_obj_t *btn, bool used)
{
    u.dragging = false;
    u.drag_done = true; /* the CLICKED that follows must not act a second time */
    lv_obj_set_hidden(lv_obj_get_child(btn, 0), false);
    ui_kuboli_set_anticipate(UI_ANTICIPATE_NONE);
    if (used) {
        lv_obj_set_hidden(u.drag_icon, true);
        do_action(u.drag_btn == BTN_FEED ? PET_ACTION_FEED
                  : u.teeth_shown        ? PET_ACTION_BRUSH
                                         : PET_ACTION_CLEAN);
    } else {
        drag_fly_back(btn);
        if (u.drag_btn == BTN_CLEAN && !u.teeth_shown && u.rub_path > 0) { /* keep progress */
            const int64_t now = now_utc();
            pet_advance(&u.s, &u.cfg, now);
            const pet_result_t r = pet_wash(&u.s, &u.cfg, rub_gain(), now);
            trace("action rub %s", result_name(r));
            if (r == PET_RESULT_OK) {
                ui_kuboli_react(UI_REACT_WASH);
                sound(UI_SOUND_OK);
            } else if (r == PET_RESULT_NAPPING) {
                say_icon(txt(TXT_ASLEEP), &icon_moon_64, UI_COLOR_ENERGY, 0, false);
            } else {
                ui_kuboli_react(UI_REACT_NO);
                sound(UI_SOUND_NO);
            }
            saved();
        }
        refresh();
    }
}

static void rub(const lv_point_t *p)
{
    const int32_t step = LV_ABS(p->x - u.drag_last.x) + LV_ABS(p->y - u.drag_last.y);
    u.rub_path += step;
    if (u.rub_path / BUBBLE_EVERY_PX != (u.rub_path - step) / BUBBLE_EVERY_PX) {
        const lv_point_t c = drag_icon_centre(p);
        bubble_at(&c);
    }
    /* the dirt there was at pick-up fades evenly over the whole wash up to 100 %, so the last
     * strokes show too (user, 2026-10-18) */
    const int32_t left = PET_NEED_MAX - LV_MIN(u.wash_from + rub_gain(), PET_NEED_MAX);
    const int32_t span = LV_MAX(PET_NEED_MAX - u.wash_from, 1);
    ui_kuboli_set_dirt((lv_opa_t)(dirt_for(u.wash_from) * left / span));
}

/* Brushing the teeth (user, 2026-10-18/19): the toothbrush is scrubbed back and forth at the
 * mouth; foam rises; after BRUSH_PATH_PX the teeth are clean. Letting go early keeps the
 * progress for the next try. */
static void brush(lv_obj_t *btn, const lv_point_t *p)
{
    const bool at = near_mouth(p, BRUSH_REACH_PX);
    if (at) {
        const int32_t step = LV_ABS(p->x - u.drag_last.x) + LV_ABS(p->y - u.drag_last.y);
        u.brush_path += step;
        if (u.brush_path / BUBBLE_EVERY_PX != (u.brush_path - step) / BUBBLE_EVERY_PX) {
            const lv_point_t m = ui_kuboli_mouth();
            bubble_at(&m); /* toothpaste foam */
        }
    }
    /* the teeth show as soon as and as long as the brush is held, with the dirt still on them
     * (user, 2026-11-04); they get cleaner with the brushing at the mouth (user, 2026-11-03) */
    const int32_t left = BRUSH_PATH_PX - LV_MIN(u.brush_path, BRUSH_PATH_PX);
    ui_kuboli_set_teeth_dirt((uint8_t)(255 * left / BRUSH_PATH_PX));
    ui_kuboli_set_anticipate(UI_ANTICIPATE_BRUSH);
    if (!at) {
        return;
    }
    if (u.brush_path >= BRUSH_PATH_PX) {
        drag_end(btn, true);
    }
}

static void tool_drag_cb(lv_event_t *e)
{
    const lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *btn = lv_event_get_target(e);
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    if (code == LV_EVENT_PRESSED) {
        u.drag_start = u.drag_last = p;
        u.drag_btn = (btn_t)(uintptr_t)lv_event_get_user_data(e);
        u.dragging = false;
        u.drag_done = false;
        u.rub_path = 0;
        u.wash_from = u.s.need[PET_NEED_HYGIENE];
        lv_anim_delete(u.drag_icon, NULL);
        lv_obj_set_hidden(u.drag_icon, true);
        return;
    }
    if (code == LV_EVENT_PRESSING) {
        if (u.drag_done) {
            return; /* already washed while still pressing */
        }
        const int32_t moved = LV_ABS(p.x - u.drag_start.x) + LV_ABS(p.y - u.drag_start.y);
        if (!u.dragging && moved >= DRAG_START_PX) {
            const bool feed = u.drag_btn == BTN_FEED;
            u.dragging = true;
            lv_image_set_src(u.drag_icon, feed            ? &icon_apple_112
                                          : u.teeth_shown ? &icon_toothbrush_112
                                                          : &icon_soap_112); /* big (user) */
            lv_obj_set_style_image_recolor(
                u.drag_icon, lv_color_hex(feed ? UI_COLOR_SATIETY : UI_COLOR_HYGIENE), 0);
            lv_obj_set_hidden(lv_obj_get_child(btn, 0), true); /* lends its item */
            lv_obj_set_hidden(u.drag_icon, false);
        }
        if (u.dragging) {
            drag_place(&p);
            const bool over = over_kuboli(&p);
            if (over && !wanted(u.drag_btn)) {
                drag_end(btn, true); /* full, clean or night: Kuboli shakes its head at once */
                return;
            }
            if (u.drag_btn == BTN_CLEAN && u.teeth_shown) {
                brush(btn, &p); /* scrubbed at the mouth, back and forth */
                u.drag_last = p;
                return;
            }
            if (u.drag_btn == BTN_FEED) {
                if (at_mouth(&p)) {
                    drag_end(btn, true); /* the apple reached the mouth: eaten right away */
                    return;
                }
                ui_kuboli_set_anticipate(over ? UI_ANTICIPATE_FOOD : UI_ANTICIPATE_NONE);
            } else {
                ui_kuboli_set_anticipate(over ? UI_ANTICIPATE_SOAP : UI_ANTICIPATE_NONE);
                if (over) {
                    rub(&p);
                }
                if (u.wash_from + rub_gain() >= PET_NEED_MAX) {
                    drag_end(btn, true); /* clean: no need to let go */
                }
            }
        }
        u.drag_last = p;
        return;
    }
    if (u.dragging) { /* RELEASED or PRESS_LOST */
        const bool released = code == LV_EVENT_RELEASED;
        drag_end(btn, released && u.drag_btn == BTN_FEED && over_kuboli(&p));
    }
}

/* ---- mini games behind the ball button (ADR 0020) ---------------------------------------- */

static void ring(void);

static void games_sound(int which)
{
    static const ui_sound_t k_sound[] = {[UI_GAME_SOUND_HIT] = UI_SOUND_HAPPY,
                                         [UI_GAME_SOUND_MISS] = UI_SOUND_GIGGLE,
                                         [UI_GAME_SOUND_DONE] = UI_SOUND_STAR,
                                         [UI_GAME_SOUND_TAP] = UI_SOUND_OK};
    if (which >= 0 && (size_t)which < sizeof(k_sound) / sizeof(k_sound[0])) {
        sound(k_sound[which]);
    }
}

static void games_trace(const char *event)
{
    trace("%s", event);
}

/* a game ended: one "play" if a round was played (rest, sound and reaction as before) */
static void games_done(bool played)
{
    lv_obj_set_hidden(u.root, false);
    if (played && pet_is_night(&u.cfg, now_utc())) {
        /* played before bedtime, ended in the night rest: no "no" for it, it is simply night */
        trace("game played into the night");
        refresh();
    } else if (played) {
        do_action(PET_ACTION_PLAY);
    } else {
        refresh();
    }
}

/* The ball button: the games, if playing is allowed now; otherwise Kuboli says why, as before
 * (night, nap, too tired, resting) */
static void games_request(void)
{
    if (u.alarm) { /* the parents' time is up: no new game, the clock again */
        trace("game refused (alarm)");
        ring();
        return;
    }
    pet_state_t probe = u.s;
    const int64_t now = now_utc();
    pet_advance(&probe, &u.cfg, now);
    if (menu_open() || pet_action(&probe, &u.cfg, PET_ACTION_PLAY, now) != PET_RESULT_OK) {
        do_action(PET_ACTION_PLAY);
        return;
    }
    lv_obj_set_hidden(u.root, true); /* nothing animates under the game */
    const ui_games_ctx_t ctx = {.stage = pet_stage(&u.s),
                                .theme = (pet_theme_t)u.s.theme,
                                .seed = lv_rand(1, UINT32_MAX - 1),
                                .done = games_done,
                                .sound = games_sound,
                                .trace = games_trace};
    ui_games_open(&ctx);
}

static void btn_cb(lv_event_t *e)
{
    switch ((btn_t)(uintptr_t)lv_event_get_user_data(e)) {
    case BTN_FEED:
        if (u.drag_done) {
            u.drag_done = false; /* already handled by the drag */
            break;
        }
        do_action(PET_ACTION_FEED);
        break;
    case BTN_PLAY:
        games_request();
        break;
    case BTN_CLEAN:
        if (u.drag_done) {
            u.drag_done = false; /* already handled by the drag */
            break;
        }
        if (u.teeth_shown && !u.s.asleep && !u.night) { /* brushing needs the brush at the mouth */
            say_icon(txt(TXT_BRUSH_ME), &icon_toothbrush_64, UI_COLOR_HYGIENE, 0, false);
            ui_kuboli_react(UI_REACT_WIGGLE);
            break;
        }
        do_action(u.teeth_shown ? PET_ACTION_BRUSH : PET_ACTION_CLEAN);
        break;
    case BTN_SLEEP:
    default:
        do_action(u.s.asleep ? PET_ACTION_GOOD_MORNING : PET_ACTION_GOOD_NIGHT);
        break;
    }
}

/* Stroking and tickling: the animation always plays, the game core counts it at most every
 * PET_MIN_MS so that endless stroking cannot fill the fun bar (ADR 0016). */
static void pet_gesture(ui_react_t r, ui_sound_t snd)
{
    if (!u.pet_counted || lv_tick_elaps(u.last_pet) >= PET_MIN_MS) {
        u.pet_counted = true;
        u.last_pet = lv_tick_get();
        const int64_t now = now_utc();
        pet_advance(&u.s, &u.cfg, now);
        trace("action pet %s", result_name(pet_action(&u.s, &u.cfg, PET_ACTION_PET, now)));
        saved();
    } else {
        trace("action pet again"); /* the animation, not counted */
    }
    if (!u.s.asleep) { /* a sleeping Kuboli is stroked silently and keeps sleeping */
        ui_kuboli_react(r);
    }
    sound(snd);
    refresh();
}

static void timer_stop(void);
static void alarm_off(void);
static void claim_tick(void);
static void grow_tick(void);
static void grow_tapped(void);

/* Pre-stage (user, 2026-10-19): a tap on the gift box or picking it up unwraps it. */
static void hatch_alone_end_cb(lv_timer_t *t)
{
    (void)t;
    u.hatch_alone = false;
    lv_display_trigger_activity(lv_display_get_default());
    refresh();
    controls_show(true);
}

static void unwrapped_cb(void)
{
    const int64_t now = now_utc();
    pet_action(&u.s, &u.cfg, PET_ACTION_HATCH, now);
    saved();
    sound(UI_SOUND_HAPPY);
    u.hatch_alone = true; /* the baby alone for a moment, then bar and buttons (user) */
    lv_display_trigger_activity(lv_display_get_default());
    refresh();
    ui_kuboli_debug_next_greeting(0); /* a clear wave hello, not a random greeting (user) */
    ui_kuboli_react(UI_REACT_GREET);
    say_icon(txt(TXT_HELLO), NULL, 0, 0, false); /* introduces itself (user) */
    lv_timer_t *t = lv_timer_create(hatch_alone_end_cb, HATCH_ALONE_MS, NULL);
    lv_timer_set_repeat_count(t, 1);
}

static bool unwrap(void)
{
    if (!pet_unhatched(&u.s)) {
        return false;
    }
    if (!ui_kuboli_unwrapping()) {
        sound(UI_SOUND_GIGGLE);
        ui_kuboli_unwrap(unwrapped_cb);
    }
    return true;
}

static void kuboli_cb(lv_event_t *e)
{
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_RELEASED && unwrap()) {
        return;
    }
    if (code == LV_EVENT_RELEASED && u.alarm) { /* tapping Kuboli switches the alarm off */
        alarm_off();
        return;
    }
    if (pet_unhatched(&u.s)) {
        return;
    }
    if (code == LV_EVENT_RELEASED && ui_kuboli_growing()) { /* tapping Kuboli works like the cake */
        grow_tapped();
        return;
    }
    if (code == LV_EVENT_PRESSED) {
        u.stroke_path = 0;
    } else if (code == LV_EVENT_PRESSING) {
        lv_point_t v;
        lv_indev_get_vect(lv_indev_active(), &v);
        u.stroke_path += LV_ABS(v.x) + LV_ABS(v.y);
    } else if (code == LV_EVENT_RELEASED) {
        if (u.stroke_path >= STROKE_PATH_PX) {
            u.taps = 0;
            pet_gesture(UI_REACT_STROKE, UI_SOUND_HAPPY);
            return;
        }
        u.taps = lv_tick_elaps(u.last_tap) <= TICKLE_GAP_MS ? (uint8_t)(u.taps + 1) : 1;
        u.last_tap = lv_tick_get();
        if (u.taps >= TICKLE_TAPS && !u.s.asleep) {
            u.taps = 0;
            pet_gesture(UI_REACT_TICKLE, UI_SOUND_GIGGLE);
        } else {
            pet_gesture(UI_REACT_PET, UI_SOUND_HAPPY);
        }
    }
}

/* The greeting follows the mood (backlog #19): happy and content Kuboli beam, a low need shows
 * in a slow wave with the bubble bouncing, a sad Kuboli only waves tiredly. */
static ui_react_t greet_react(void)
{
    switch (pet_mood(&u.s, now_utc())) {
    case PET_MOOD_HUNGRY:
    case PET_MOOD_TIRED:
    case PET_MOOD_BORED:
    case PET_MOOD_DIRTY:
        return UI_REACT_GREET_NEEDY;
    case PET_MOOD_SAD:
        return UI_REACT_GREET_SAD;
    default:
        return UI_REACT_GREET;
    }
}

static void greet(void)
{
    const ui_react_t r = greet_react();
    ui_kuboli_react(r);
    if (lv_tick_elaps(u.last_greet_sound) >= GREET_SOUND_MS || !u.last_greet_sound) {
        u.last_greet_sound = lv_tick_get();
        sound(r == UI_REACT_GREET_SAD     ? UI_SOUND_SAD
              : r == UI_REACT_GREET_NEEDY ? UI_SOUND_CALL
                                          : UI_SOUND_HAPPY);
    }
}

/* Idle life (backlog #5): small actions while Kuboli is awake and visible. Yawning is more
 * likely in the evening (90 min before the night rest) or with little energy. */
static void idle_cb(lv_timer_t *t)
{
    lv_timer_set_period(t, lv_rand(IDLE_MIN_MS, IDLE_MAX_MS));
    if (!u.screen_on || u.s.asleep || menu_open() || ui_kuboli_busy() || u.dragging ||
        pet_unhatched(&u.s)) {
        return;
    }
    const pet_mood_t mood = pet_mood(&u.s, now_utc());
    if (mood == PET_MOOD_SAD || mood == PET_MOOD_DIZZY) {
        return;
    }
    const int64_t local = now_utc() + (int64_t)u.cfg.utc_offset_min * 60;
    const int32_t min_of_day = (int32_t)(((local % 86400) + 86400) % 86400 / 60);
    const int32_t to_night = ((int32_t)u.cfg.night_start_min - min_of_day + 1440) % 1440;
    const bool sleepy = to_night <= 90 || pet_need_percent(&u.s, PET_NEED_ENERGY) < 40;
    const uint32_t r = lv_rand(0, 99);
    if (sleepy && r < 50) {
        ui_kuboli_react(UI_REACT_YAWN);
    } else if (r < 45) {
        ui_kuboli_react(UI_REACT_LOOK);
    } else if (r < 70) {
        ui_kuboli_react(UI_REACT_HOP);
    } else if (r < 88) {
        ui_kuboli_react(UI_REACT_WIGGLE);
    } else {
        ui_kuboli_react(UI_REACT_YAWN);
    }
}

/* ---- birthday (user, 2026-10-19) ------------------------------------------------------ */

static uint8_t days_in_month(int32_t y, uint8_t m)
{
    static const uint8_t k_days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    return (uint8_t)(k_days[m - 1] + (m == 2 && leap));
}

/* Weekly in the first four weeks (user, 2026-10-19), then monthly in the first year on the
 * hatching day (the last day if the month is shorter), then yearly. Returns -1..-4 (weeks) or
 * the age in months on a birthday, else 0. Local dates. */
static int birthday_months(int64_t now)
{
    if (pet_unhatched(&u.s)) {
        return 0;
    }
    const int64_t off = (int64_t)u.cfg.utc_offset_min * 60;
    const timeutil_civil_t t = timeutil_from_utc(now + off);
    const timeutil_civil_t h = timeutil_from_utc(pet_hatch_utc(&u.s) + off);
    const timeutil_civil_t t0 = {.year = t.year, .month = t.month, .day = t.day};
    const timeutil_civil_t h0 = {.year = h.year, .month = h.month, .day = h.day};
    const int64_t days = (timeutil_to_utc(&t0) - timeutil_to_utc(&h0)) / 86400;
    if (days == 0) {
        return HATCH_DAY; /* the day it hatched: the party hat all day (user) */
    }
    if (days > 0 && days <= 28 && days % 7 == 0) {
        return -(int)(days / 7);
    }
    const int months = (t.year - h.year) * 12 + (t.month - h.month);
    if (months < 1) {
        return 0;
    }
    const uint8_t last = days_in_month(t.year, t.month);
    const bool day = t.day == h.day || (h.day > last && t.day == last);
    if (!day || (months >= 12 && months % 12 != 0)) {
        return 0;
    }
    return months;
}

static void confetti_done(lv_anim_t *a)
{
    lv_obj_set_hidden(a->var, true);
}

/* The confetti falls to the real floor (user, 2026-11-07): lying on a side, towards that side.
 * Each piece's fall and its sway across it are kept apart and added up. */
static const int8_t k_floor_dx[4] = {0, -1, 0, 1}, k_floor_dy[4] = {1, 0, -1, 0};
static int16_t s_fall[CONFETTI], s_sway[CONFETTI];
static uint8_t s_confetti_orient;
static int32_t s_confetti_delay[CONFETTI]; /* tests: the last burst's start delays */

static void confetti_move(lv_obj_t *c)
{
    const int i = (int)(uintptr_t)lv_obj_get_user_data(c);
    const int32_t fx = k_floor_dx[s_confetti_orient], fy = k_floor_dy[s_confetti_orient];
    /* the sway runs across the fall, (fy, -fx): upright as before, sideways on the screen */
    lv_obj_set_style_translate_x(c, fx * s_fall[i] + fy * s_sway[i], 0);
    lv_obj_set_style_translate_y(c, fy * s_fall[i] - fx * s_sway[i], 0);
}

static void confetti_x(void *obj, int32_t v)
{
    s_sway[(int)(uintptr_t)lv_obj_get_user_data(obj)] = (int16_t)v;
    confetti_move(obj);
}

static void confetti_y(void *obj, int32_t v)
{
    s_fall[(int)(uintptr_t)lv_obj_get_user_data(obj)] = (int16_t)v;
    confetti_move(obj);
}

static void confetti_stop(void)
{
    for (int i = 0; i < CONFETTI; i++) {
        lv_anim_delete(u.confetti[i], NULL);
        lv_obj_set_hidden(u.confetti[i], true);
    }
}

/* a burst of coloured paper bits falling across the screen, from the edge above Kuboli's head */
static void confetti(void)
{
    static const uint32_t k_col[] = {UI_COLOR_SATIETY, UI_COLOR_FUN,   UI_COLOR_HYGIENE,
                                     UI_COLOR_ENERGY,  UI_COLOR_HEART, UI_COLOR_BODY_TOP};
    const uint8_t o = s_confetti_orient = ui_kuboli_orient() & 3;
    /* spread evenly (user, 2026-11-14: it trickled along a line): each piece its own stripe of
     * the width, and its start from a stripe of the time shuffled by a stride of 5, so that place
     * and moment never go together (|r| <= 0.38 for any offset) */
    const uint32_t offset = lv_rand(0, CONFETTI - 1);
    for (int i = 0; i < CONFETTI; i++) {
        lv_obj_t *c = u.confetti[i];
        lv_anim_delete(c, NULL);
        lv_obj_set_style_bg_color(c, lv_color_hex(k_col[i % 6]), 0);
        const int32_t w = (i & 1) ? 10 : 7, h = (i & 1) ? 6 : 11;
        lv_obj_set_size(c, o & 1 ? h : w, o & 1 ? w : h);
        const int32_t along = 60 + i * (360 / CONFETTI) + (int32_t)lv_rand(0, 360 / CONFETTI - 1);
        /* the edge across from the floor: x or y there, the other one along it (user,
         * 2026-11-28: a start of -12 was taken for "along", so upright each piece started at
         * y = x, a diagonal that looked like trickling) */
        static const int16_t k_edge[4] = {-12, 492, 492, -12};
        lv_obj_set_pos(c, o & 1 ? k_edge[o] : along, o & 1 ? along : k_edge[o]);
        s_fall[i] = s_sway[i] = 0;
        confetti_move(c);
        lv_obj_set_hidden(c, false);
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, c);
        const uint32_t slot = ((uint32_t)i * 5 + offset) % CONFETTI;
        s_confetti_delay[i] = (int32_t)(slot * (900 / CONFETTI) + lv_rand(0, 900 / CONFETTI - 1));
        lv_anim_set_delay(&a, (uint32_t)s_confetti_delay[i]);
        lv_anim_set_duration(&a, lv_rand(1800, 2600));
        lv_anim_set_exec_cb(&a, confetti_y);
        lv_anim_set_values(&a, 0, 500);
        lv_anim_set_path_cb(&a, lv_anim_path_linear);
        lv_anim_set_completed_cb(&a, confetti_done);
        lv_anim_start(&a);
        lv_anim_t w2; /* a gentle sway while falling */
        lv_anim_init(&w2);
        lv_anim_set_var(&w2, c);
        lv_anim_set_exec_cb(&w2, confetti_x);
        lv_anim_set_values(&w2, -14, 14);
        lv_anim_set_duration(&w2, lv_rand(350, 600));
        lv_anim_set_reverse_duration(&w2, lv_rand(350, 600));
        lv_anim_set_repeat_count(&w2, 3);
        lv_anim_start(&w2);
    }
}

/* Called every tick: hat on/off, the note once a day, confetti now and then. */
static void birthday_tick(int64_t now)
{
    const int months = birthday_months(now);
    if (months != u.birthday) {
        u.birthday = months;
        ui_kuboli_set_party(months != 0);
    }
    /* costumes for special days (user, 2026-10-31), local time (ui_costume_days()): Halloween,
     * Nikolaus, Christmas, New Year's Eve, Easter; a birthday wins */
    {
        const timeutil_civil_t d = timeutil_from_utc(now + (int64_t)u.cfg.utc_offset_min * 60);
        const timeutil_civil_t today = {.year = d.year, .month = d.month, .day = d.day};
        ui_costume_t c = UI_COSTUME_NONE;
        for (int i = UI_COSTUME_NONE + 1; i < UI_COSTUME_COUNT && months == 0; i++) {
            timeutil_civil_t from = {.year = d.year};
            uint8_t days;
            if (ui_costume_days((ui_costume_t)i, d.year, &from.month, &from.day, &days)) {
                const int64_t n = (timeutil_to_utc(&today) - timeutil_to_utc(&from)) / 86400;
                if (n >= 0 && n < days) {
                    c = (ui_costume_t)i;
                }
            }
        }
        ui_kuboli_set_costume(c);
    }
    if (months == 0 || months == HATCH_DAY || !u.screen_on || u.s.asleep || menu_open() ||
        u.alarm) {
        return; /* on the hatching day the hat is enough: it said hello when it hatched; while
                 * the alarm rings it has the stage (user, 2026-11-07: both drew slowly) */
    }
    const int64_t off = (int64_t)u.cfg.utc_offset_min * 60;
    const timeutil_civil_t t = timeutil_from_utc(now + off);
    const int32_t today = t.year * 10000 + t.month * 100 + t.day;
    if (today != u.birthday_said) {
        u.birthday_said = today;
        static char text[48];
        if (months < 0) {
            snprintf(text, sizeof(text), txt(TXT_BIRTHDAY_AGE), -months,
                     months == -1 ? txt(TXT_WEEK) : txt(TXT_WEEKS));
        } else if (months >= 12) {
            snprintf(text, sizeof(text), txt(TXT_BIRTHDAY_YEARS), months / 12);
        } else {
            snprintf(text, sizeof(text), txt(TXT_BIRTHDAY_AGE), months,
                     months == 1 ? txt(TXT_MONTH) : txt(TXT_MONTHS));
        }
        say_icon(text, &icon_partyhat_64, UI_COLOR_HEART, 0, false);
        sound(UI_SOUND_HAPPY);
        ui_kuboli_react(UI_REACT_HOP);
        confetti();
        u.last_confetti = lv_tick_get();
    } else if (lv_tick_elaps(u.last_confetti) >= CONFETTI_EVERY_MS && !u.dragging &&
               !ui_kuboli_busy()) {
        /* not while an apple, the soap or the toothbrush is dragged or Kuboli reacts: the
         * falling confetti got in the way of washing (user, 2026-10-21) */
        u.last_confetti = lv_tick_get();
        confetti();
    }
}

/* ---- parents' timer (user, 2026-10-19), e.g. for tablet time ----------------------------- */

static void timer_hud(int64_t now)
{
    /* out of the bubble's way like the star counter (it peeked over it) */
    const bool show = u.timer_end_utc != 0 && !u.alarm && !u.speech_on;
    if (show) {
        const int64_t left = u.timer_end_utc - now;
        if (left >= 60) {
            lv_label_set_text_fmt(u.timer_label, "%d", (int)((left + 59) / 60));
        } else {
            lv_label_set_text_fmt(u.timer_label, "0:%02d", (int)(left > 0 ? left : 0));
        }
    }
    if (show == lv_obj_is_hidden(u.timer_hud)) {
        if (show) {
            lv_obj_set_hidden(u.timer_hud, false);
        } else {
            lv_obj_set_hidden(u.timer_hud, true);
        }
    }
}

/* ms after the first ring when ring number n is due */
static uint32_t alarm_due(uint32_t n)
{
    return n < ALARM_FAST_RINGS
               ? n * ALARM_FAST_MS
               : ALARM_FAST_RINGS * ALARM_FAST_MS + (n - ALARM_FAST_RINGS) * ALARM_SLOW_MS;
}

/* one ring: the sound while it is still loud, the screen on */
static void ring(void)
{
    ui_set_screen_on(true);
    if (u.p.play_sound && alarm_due(u.alarm_rings) < ALARM_QUIET_MS) {
        u.p.play_sound(u.p.ctx, UI_SOUND_ALARM); /* parents set it: also during night rest */
    }
    ui_kuboli_ring_burst(); /* also when silent: then only visibly */
    u.alarm_rings++;
}

static void alarm_start(void)
{
    silly_end("silly off (alarm)"); /* not shown; the parents' timer must be heard and seen */
    u.alarm = true;
    u.alarm_start = lv_tick_get();
    u.alarm_rings = 0;
    ui_games_close(); /* the time is up: also for a game (ADR 0020) */
    ui_kids_close();  /* the children's menu too: it covered Kuboli, which could not be tapped */
    ui_kuboli_set_ringing(true);
    confetti_stop(); /* the alarm has the stage: drawing both was too slow (user, 2026-11-07) */
    ring();
    controls_show(false); /* the clock's feet in full view; the first tap switches it off */
    say_icon(txt(TXT_TIME_UP), &icon_alarm_64, UI_COLOR_ENERGY, 0, false);
    if (u.speech_timer) { /* the note stays until the alarm is switched off (user) */
        lv_timer_delete(u.speech_timer);
        u.speech_timer = NULL;
    }
}

static void timer_tick(int64_t now)
{
    if (u.timer_end_utc != 0 && !u.alarm && now >= u.timer_end_utc) {
        alarm_start();
    } else if (u.alarm && lv_tick_elaps(u.alarm_start) >= alarm_due(u.alarm_rings)) {
        ring(); /* again and again until someone taps Kuboli (user) */
    }
    timer_hud(now);
}

static void timer_stop(void)
{
    u.timer_end_utc = 0;
    u.alarm = false;
    ui_kuboli_set_ringing(false);
    timer_hud(now_utc());
}

/* a tap while the timer rings: off, with a short confirmation (user) */
static void alarm_off(void)
{
    trace("alarm off");
    timer_stop();
    ui_kuboli_react(UI_REACT_PET);
    sound(UI_SOUND_HAPPY);
    say_icon(txt(TXT_TIMER_OFF), &icon_alarm_64, UI_COLOR_ENERGY, 0, true); /* crossed-out clock */
}

bool ui_timer_active(void)
{
    return u.timer_end_utc != 0 || u.alarm;
}

/* from the parents' timer page: minutes > 0 starts, 0 stops */
static void parents_timer(int minutes)
{
    timer_stop();
    if (minutes > 0) {
        u.timer_end_utc = now_utc() + (int64_t)minutes * 60;
    }
    timer_hud(now_utc());
}

static void parents_done(bool saved, bool clock_set, int64_t new_utc, const ui_settings_t *st);
/* ---- night light (user, 2026-10-24) ---------------------------------------------------- */

static void dark_ui(void);

#define NL_STEP_S 120 /* every 2 min the moon wanes a bit and the picture moves (burn-in) */
#define NL_STEPS ((UI_NIGHTLIGHT_MIN - 2) * 60 / NL_STEP_S) /* full moon to thin crescent */
#define NL_FADE_MS 120000

static void nl_still(bool still)
{
    if (u.p.set_still) {
        u.p.set_still(u.p.ctx, still);
    }
}

static void nl_brightness(void *obj, int32_t v)
{
    (void)obj;
    if (u.p.set_brightness) {
        u.p.set_brightness(u.p.ctx, (uint8_t)v);
    }
}

static uint8_t nl_value(uint8_t level)
{
    static const uint8_t k_value[4] = {0, UI_NIGHTLIGHT_DIM, UI_NIGHTLIGHT_MEDIUM,
                                       UI_NIGHTLIGHT_BRIGHT};
    return k_value[level <= 3 ? level : 3];
}

/* ends the night light; dark: the screen goes off (else something else switches it on) */
static void nl_off(const char *why, bool dark)
{
    if (!u.nl_level) {
        return;
    }
    u.nl_level = 0;
    u.nl_fading = u.nl_changing = u.nl_shown = u.nl_forced = u.nl_day = false;
    lv_anim_delete(&u.nl_level, nl_brightness);
    ui_nightlight_hide();
    lv_obj_set_hidden(u.root, u.nl_root_was_hidden);
    nl_still(false);
    trace("%s", why);
    if (dark) {
        lv_display_enable_invalidation(lv_display_get_default(), false);
        if (u.p.set_display_on) {
            u.p.set_display_on(u.p.ctx, false);
        }
        nl_brightness(NULL, 0);
    }
}

/* Draws the changed picture in the LVGL task, then lets it stand still. Never lv_refr_now() from
 * the caller: keys come from the input task, the background tick from the power task, and their
 * small stacks overflow while drawing (board test 2026-10-24). */
/* the moon at a step: from the full moon to a thin crescent (user, 2026-10-24) */
static int nl_moon(int32_t step)
{
    return 1000 - 750 * LV_MIN(step, NL_STEPS) / NL_STEPS;
}

static void nl_settle_cb(lv_timer_t *t)
{
    (void)t;
    const bool first = u.nl_level && !u.nl_shown;
    if (first) { /* the scene is built here too: ~45 objects are too much for the input task */
        ui_nightlight_show(lv_layer_top(), u.nl_night);
        /* switched on again the same night: the moon's steps so far (user, 2026-11-01) */
        const int32_t steps = (int32_t)((u.nl_shift_utc - u.nl_start_utc) / NL_STEP_S);
        for (int32_t i = 1; i <= steps; i++) {
            ui_nightlight_step(nl_moon(i));
        }
        u.nl_shown = true;
    }
    lv_refr_now(NULL);
    if (first) {
        nl_brightness(NULL, nl_value(u.nl_level)); /* light only once the sky is drawn */
    }
    if (u.nl_level && !u.nl_fading && !u.nl_changing) {
        nl_still(true);
    }
}

static void nl_settle(void)
{
    nl_still(false); /* LVGL runs until the frame is drawn */
    lv_timer_t *t = lv_timer_create(nl_settle_cb, 40, NULL);
    lv_timer_set_repeat_count(t, 1);
}

/* the stars' change is over: the picture stands still again */
static void nl_change_done(void)
{
    u.nl_changing = false;
    if (u.nl_level && !u.nl_fading) {
        nl_still(true);
    }
}

static void nl_fade_done(lv_anim_t *a)
{
    (void)a;
    nl_off("nightlight off (time)", true);
}

/* from the clock tick (also the background tick while the picture stands still) */
static void nl_tick(int64_t now)
{
    if (!u.nl_level) {
        return;
    }
    const bool critical = u.batt_known && !u.battery.usb && u.battery.pct <= BATT_CRITICAL_PCT;
    if (critical) {
        /* the warning first: it switches the screen on and ends the night light; going dark
         * here and on again for it in the same tick showed a grey picture on the board
         * (monkey test, 2026-11-06) */
        battery_critical(now);
    }
    if (!u.nl_level) {
        return;
    }
    if ((!pet_is_night(&u.cfg, now) && !u.nl_forced && !u.nl_day) || critical) {
        nl_off(critical ? "nightlight off (battery)" : "nightlight off (morning)", true);
        return;
    }
    if (!u.nl_fading && now - u.nl_shift_utc >= NL_STEP_S) {
        const int32_t step = (int32_t)((now - u.nl_start_utc) / NL_STEP_S);
        u.nl_shift_utc = u.nl_start_utc + (int64_t)step * NL_STEP_S; /* when it was due */
        /* the 30 min can be seen: from the full moon to a thin crescent (user, 2026-10-24) */
        ui_nightlight_step(nl_moon(step));
        nl_settle(); /* one frame, then the picture stands still again */
    }
    /* a minute after each moon step: three stars go, three new ones come (user, 2026-10-24);
     * LVGL runs only for the cross-fade */
    if (!u.nl_fading && !u.nl_changing && now - u.nl_change_utc >= NL_STEP_S) {
        u.nl_change_utc = now;
        nl_still(false);
        u.nl_changing = ui_nightlight_change_stars(nl_change_done);
        if (!u.nl_changing) {
            nl_still(true);
        }
    }
    if (!u.nl_fading && now - u.nl_start_utc >= (UI_NIGHTLIGHT_MIN - 2) * 60) {
        u.nl_fading = true; /* LVGL runs again for the gentle fade */
        nl_still(false);
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, &u.nl_level);
        lv_anim_set_exec_cb(&a, nl_brightness);
        lv_anim_set_values(&a, nl_value(u.nl_level), 0);
        lv_anim_set_duration(&a, NL_FADE_MS);
        lv_anim_set_completed_cb(&a, nl_fade_done);
        lv_anim_start(&a);
    }
}

static void nl_key(bool any_time);

void ui_input_nightlight_key(void)
{
    nl_key(false);
}

void ui_debug_nightlight(uint8_t level)
{
    for (int i = 0; i < 4 && u.ready && u.nl_level != level; i++) {
        u.nl_forced = true;
        nl_key(true);
    }
    u.nl_forced = u.nl_level != 0;
}

static void nl_key(bool any_time)
{
    if (!u.ready || u.silly) { /* KEY3 belongs to the silly mode's combination (ADR 0027) */
        return;
    }
    const int64_t now = now_utc();
    if (!u.nl_level && (ui_parents_is_open() || ui_pin_is_open() || u.alarm)) {
        ui_input_activity(); /* for the parents or the alarm: a key like any other */
        return;
    }
    bool panel_on = false;
    if (!u.nl_level && u.screen_on) {
        /* in the night rest at once, no waiting for the dark (user, 2026-10-24): the UI goes
         * dark as usual (closing the children's menu or a game), but the panel stays on;
         * sleeping and waking it in one go showed a grey picture on the board */
        u.screen_on = false;
        dark_ui();
        panel_on = true;
    }
    if (u.nl_level == 3) {
        if (u.nl_day && !pet_is_night(&u.cfg, now)) {
            ui_set_screen_on(true); /* switched off by day: Kuboli wakes and is seen again */
            return;
        }
        nl_off("nightlight off", true);
        return;
    }
    if (!u.nl_level) {
        /* the same night and its time not run out: the moon goes on where it was (user,
         * 2026-11-01: stepping through off made it a full moon again) */
        const uint32_t night = (uint32_t)((now + u.cfg.utc_offset_min * 60) / 86400);
        if (night != u.nl_night || !u.nl_start_utc ||
            now - u.nl_start_utc >= (UI_NIGHTLIGHT_MIN - 2) * 60) {
            u.nl_start_utc = u.nl_shift_utc = now;
            u.nl_change_utc = now - NL_STEP_S / 2; /* the stars change between the moon's steps */
        }
        u.nl_fading = u.nl_changing = u.nl_shown = false;
        u.nl_night = night;
        /* also by day (user, 2026-11-04: "jederzeit"): Kuboli is put to bed, quietly */
        u.nl_day = !pet_is_night(&u.cfg, now) && !any_time;
        if (u.nl_day) {
            pet_advance(&u.s, &u.cfg, now);
            trace("action good night %s",
                  result_name(pet_action(&u.s, &u.cfg, PET_ACTION_GOOD_NIGHT, now)));
            saved();
        }
        u.nl_root_was_hidden = lv_obj_is_hidden(u.root);
        lv_obj_set_hidden(u.root, true); /* nothing of Kuboli is drawn below the sky */
        lv_display_enable_invalidation(lv_display_get_default(), true);
        nl_brightness(NULL, 0); /* the panel's old picture must not flash up */
        if (u.p.set_display_on && !panel_on) {
            u.p.set_display_on(u.p.ctx, true);
        }
        u.nl_level = 1;
    } else {
        u.nl_level++;
        u.nl_fading = false;
        lv_anim_delete(&u.nl_level, nl_brightness);
        if (u.nl_shown) {
            nl_brightness(NULL, nl_value(u.nl_level));
        }
    }
    trace("nightlight %d", u.nl_level);
    /* built and drawn in the LVGL task; a change of stars under way stills it when done */
    nl_settle();
}

uint8_t ui_nightlight_level(void)
{
    return u.nl_level;
}

lv_point_t ui_nightlight_debug_offset(void)
{
    return ui_nightlight_offset();
}

int ui_nightlight_debug_moon(void)
{
    return ui_nightlight_moon();
}

int ui_nightlight_debug_stars(lv_point_t *out, int max)
{
    return ui_nightlight_stars(out, max);
}

lv_point_t ui_nightlight_debug_moon_at(void)
{
    return ui_nightlight_moon_at();
}

static void update_tick(int64_t now);

/* the warning itself: the screen on first (the repeated calls are LVGL timers, paused while
 * dark), the call 1-3 times, Kuboli greeting as when picked up */
static void star_warning(uint32_t level)
{
    if (!u.screen_on) {
        ui_set_screen_on(true);
        u.warn_short = true;
        u.warn_tick = lv_tick_get();
    }
    const uint32_t calls = k_warn_calls[LV_MIN(level, WARN_COUNT - 1)];
    sound(UI_SOUND_WARN);
    for (uint32_t i = 1; i < calls; i++) {
        sound_later(UI_SOUND_WARN, i * WARN_CALL_GAP_MS);
    }
    ui_kuboli_react(greet_react());
}

/* Sad in one go for 30, 60, 75, 85, 90 min: a clearer call while the star can still be saved.
 * Missed thresholds (a restart, a timer) are not caught up: at most one warning per tick. */
static void star_warning_tick(int64_t now)
{
    if (u.s.sad_run_min == 0) {
        u.warn_next = 0;
        return;
    }
    if (u.warn_next >= WARN_COUNT || u.s.sad_run_min < k_warn_min[u.warn_next]) {
        return;
    }
    while (u.warn_next < WARN_COUNT && u.s.sad_run_min >= k_warn_min[u.warn_next]) {
        u.warn_next++;
    }
    if (u.s.day_sad_long || u.s.asleep || pet_is_night(&u.cfg, now) || ui_timer_active()) {
        return;
    }
    trace("warn %u min", (unsigned)u.s.sad_run_min);
    star_warning(u.warn_next - 1);
}

static void tick_cb(lv_timer_t *t)
{
    (void)t;
    const int64_t now = now_utc();
    const uint32_t ev = pet_advance(&u.s, &u.cfg, now);
    if (ev != 0) {
        saved();
    }
    nl_tick(now);
    update_tick(now);
    /* gentle call: one soft sound when a need runs low, at most every 2 h, never at night or
     * while asleep; the screen stays as it is, Kuboli greets when it is next switched on */
    if (((ev & PET_EVENT_NEED_LOW) || u.call_test) && !u.s.asleep && !pet_is_night(&u.cfg, now) &&
        (!u.called_once || now - u.last_call_utc >= CALL_MIN_S)) {
        u.called_once = true;
        u.last_call_utc = now;
        sound(UI_SOUND_CALL);
        if (u.screen_on) {
            ui_kuboli_react(greet_react());
        } else {
            u.greet_pending = true;
        }
    }
    u.call_test = false; /* a test call blocked by sleep or night is dropped, not kept for later */
    star_warning_tick(now);
    silly_tick();
    refresh();
    claim_tick();
    grow_tick();
    birthday_tick(now);
    timer_tick(now);
    battery_critical(now);
    /* the parents' and admin menus keep the screen on (user, 2026-10-17), but not forever: left
     * open 2 min without a touch, the menu closes as with "Abbrechen", so a child picking
     * Kuboli up later does not find it open without the PIN (user, 2026-10-22) */
    const uint32_t inactive = lv_display_get_inactive_time(lv_display_get_default());
    if (ui_parents_is_open() && inactive > PARENTS_IDLE_MS) {
        trace("parents closed (idle)");
        ui_parents_close();
        parents_done(false, false, 0, &u.settings); /* not saved: st is not used */
    }
    /* a running game keeps the screen on too (user, 2026-10-22); a forgotten one ends after
     * 2 min without input: the screen goes dark first, which closes the game as with the close
     * button, so the main screen does not flash up before (user, 2026-10-23) */
    if (ui_games_playing() && inactive > UI_GAME_IDLE_MS) {
        trace("game idle");
        ui_set_screen_on(false);
    }
    const uint32_t idle = ui_parents_is_open() || ui_games_playing() ? 0 : inactive;
    if (u.controls_shown && idle > CONTROLS_HIDE_MS) {
        controls_show(false);
    }
    if (u.warn_short && (!u.screen_on || inactive + 50 < lv_tick_elaps(u.warn_tick))) {
        u.warn_short = false; /* dark again, or touched since the warning: the normal time */
    }
    const uint32_t timeout = u.warn_short ? WARN_SCREEN_MS
                             : u.s.asleep ? UI_SCREEN_TIMEOUT_ASLEEP_MS
                                          : UI_SCREEN_TIMEOUT_MS;
    const uint32_t untouched = LV_MIN(idle, lv_tick_elaps(u.turned_tick)); /* turned counts */
    /* not in the middle of an animation: it would freeze half-way while dark (user, 2026-10-21) */
    /* ringing: on until the child taps Kuboli (user, 2026-11-06) */
    /* the silly mode keeps it on until it ends (ADR 0027) */
    if (u.screen_on && untouched > timeout && !ui_kuboli_animating() && !u.alarm && !u.silly) {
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
    if (u.alarm) { /* the first tap while the timer rings switches it off */
        alarm_off();
    }
    controls_show(true);
}

static void parents_done(bool saved, bool clock_set, int64_t new_utc, const ui_settings_t *st)
{
    lv_obj_set_hidden(u.root, false);
    if (!saved) {
        apply_settings(&u.settings); /* undo a volume preview */
        return;
    }
    if (clock_set && u.p.set_utc) { /* unchanged rollers leave the running clock alone */
        u.p.set_utc(u.p.ctx, new_utc);
    }
    apply_settings(st);
    if (u.p.settings_changed) {
        u.p.settings_changed(u.p.ctx, &u.settings);
    }
    pet_advance(&u.s, &u.cfg, now_utc()); /* a clock set backwards rebases the pet */
    refresh();
}

/* Admin page actions (developer tools, docs/backlog.md). */
static void parents_admin(ui_admin_action_t a)
{
    switch (a) {
    case UI_ADMIN_NEEDS_LOW:
        for (int n = 0; n < PET_NEED_COUNT; n++) {
            u.s.need[n] = PET_NEED_MAX / 4; /* all low at once: every symbol pulses right away */
        }
        u.called_once = false;
        u.call_test = true; /* no threshold crossing happens, so fire the call on the next tick */
        break;
    case UI_ADMIN_PLUS_HOUR:
        u.s.last_utc -= 3600; /* the next advance lets one hour pass */
        pet_advance(&u.s, &u.cfg, now_utc());
        break;
    case UI_ADMIN_PLUS_DAY:
        u.s.age_s += 86400;
        /* birthdays follow the hatching date: it moves back with the age (user, 2026-10-21:
         * no party hat at 7 days after "+1 Tag Alter") */
        u.s.hatch_utc = pet_hatch_utc(&u.s) - 86400;
        u.birthday_said = 0;
        break;
    case UI_ADMIN_POWER_LOG:
        if (u.p.toggle_power_log) {
            u.p.toggle_power_log(u.p.ctx);
        }
        return; /* the pet is unchanged */
    case UI_ADMIN_POWER_SAVE:
        if (u.p.toggle_power_save) {
            u.p.toggle_power_save(u.p.ctx);
        }
        return;
    case UI_ADMIN_STAR: /* shown big once the menu is closed (and it is day) */
        if (u.s.star_pending < PET_STAR_PENDING_MAX) {
            u.s.star_pending++;
        }
        break;
    case UI_ADMIN_RESET:
        pet_init(&u.s, &u.cfg, now_utc());
        u.called_once = false;
        speech_stop();
        break;
    }
    saved();
    refresh();
}

static void parents_info(char *buf, size_t len)
{
    size_t o = 0;
    if (u.p.diag_info) {
        u.p.diag_info(u.p.ctx, buf, len);
        o = strlen(buf);
    }
    const int64_t now = now_utc();
    lv_mem_monitor_t mon; /* LVGL's own heap: 64 KB on the board (menus, layers) */
    lv_mem_monitor(&mon);
    snprintf(buf + o, len - o, txt(TXT_ADMIN_STATUS), o ? "\n" : "",
             pet_need_percent(&u.s, PET_NEED_SATIETY), pet_need_percent(&u.s, PET_NEED_ENERGY),
             pet_need_percent(&u.s, PET_NEED_FUN), pet_need_percent(&u.s, PET_NEED_HYGIENE),
             pet_mood_name(pet_mood(&u.s, now)), pet_stage_name(pet_stage(&u.s)),
             (int)(u.s.age_s / 86400), u.s.put_to_bed ? txt(TXT_ADMIN_PUT_TO_BED) : "",
             (unsigned)u.s.stars, (unsigned)u.s.star_pending,
             (unsigned)((mon.total_size - mon.free_size) / 1024), (unsigned)(mon.total_size / 1024),
             (unsigned)(mon.max_used / 1024));
}

/* Volume preview while the slider moves; "cancel" restores the saved value. */
static void parents_volume(uint8_t volume)
{
    if (u.p.set_volume) {
        u.p.set_volume(u.p.ctx, volume);
    }
    if (u.p.play_sound && volume > 0) {
        u.p.play_sound(u.p.ctx, UI_SOUND_OK); /* also at night: a parent is listening */
    }
}

/* ---- stars and the children's menu (user, 2026-10-19) ---------------------------------- */

static void kids_changed(void)
{
    refresh();
    saved();
}

static void kids_closed(void)
{
    lv_obj_set_hidden(u.root, false);
    refresh();
    if (u.s.theme != u.theme_before) {
        ui_kuboli_transform((pet_theme_t)u.theme_before); /* turns into its new look */
    }
}

static void kids_open(void)
{
    if (menu_open() || pet_unhatched(&u.s)) {
        return;
    }
    u.theme_before = u.s.theme;
    lv_obj_set_hidden(u.root, true); /* nothing animates under the menu */
    const ui_kids_t k = {.pet = &u.s,
                         .cfg = &u.cfg,
                         .now_utc = now_utc(),
                         .changed = kids_changed,
                         .sound = sound,
                         .closed = kids_closed};
    ui_kids_open(&k);
}

static void star_btn_cb(lv_event_t *e)
{
    (void)e;
    kids_open();
}

static void claim_x(void *obj, int32_t v)
{
    lv_obj_set_x(obj, v);
}

static void claim_y(void *obj, int32_t v)
{
    lv_obj_set_y(obj, v);
}

static void claim_zoom(void *obj, int32_t v)
{
    lv_image_set_scale(obj, (uint32_t)v);
}

static void counter_pop(void *obj, int32_t v)
{
    lv_obj_set_style_translate_y(obj, -v, 0);
}

static void claim_landed(lv_anim_t *a)
{
    (void)a;
    lv_obj_set_hidden(u.claim, true);
    u.claim_flying = false;
    u.claim_shown = false;
    lv_label_set_text_fmt(u.star_label, "%u", (unsigned)u.s.stars);
    lv_anim_t p; /* the counter hops once */
    lv_anim_init(&p);
    lv_anim_set_var(&p, u.star_btn);
    lv_anim_set_exec_cb(&p, counter_pop);
    lv_anim_set_values(&p, 0, 10);
    lv_anim_set_duration(&p, 140);
    lv_anim_set_reverse_duration(&p, 160);
    lv_anim_start(&p);
    sound(UI_SOUND_STAR);
}

/* The child taps the big star: it is counted and flies into the top bar (user). */
static void claim_cb(lv_event_t *e)
{
    (void)e;
    if (u.claim_flying || pet_claim_star(&u.s) != PET_RESULT_OK) {
        return;
    }
    saved();
    u.claim_flying = true;
    controls_show(true); /* the counter it flies to, and the bubble out of its way */
    speech_stop();
    lv_anim_delete(u.claim, NULL);
    /* it waited aligned to the top middle, where set_x() would be an offset from the middle */
    const int32_t x0 = lv_obj_get_x(u.claim), y0 = lv_obj_get_y(u.claim);
    lv_obj_set_align(u.claim, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(u.claim, x0, y0);
    lv_area_t to;
    lv_obj_get_coords(lv_obj_get_child(u.star_btn, 0), &to); /* the small star */
    const int32_t big = icon_star_112.header.w;
    /* a scaled image keeps its size and zooms around its centre */
    const int32_t tx = (to.x1 + to.x2) / 2 - big / 2, ty = (to.y1 + to.y2) / 2 - big / 2;
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, u.claim);
    lv_anim_set_duration(&a, STAR_FLY_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_set_exec_cb(&a, claim_x);
    lv_anim_set_values(&a, x0, tx);
    lv_anim_start(&a);
    lv_anim_set_exec_cb(&a, claim_zoom);
    lv_anim_set_values(&a, (int32_t)lv_image_get_scale(u.claim),
                       STAR_ZOOM * (int32_t)icon_star_24.header.w / big);
    lv_anim_start(&a);
    lv_anim_set_exec_cb(&a, claim_y);
    lv_anim_set_values(&a, y0, ty);
    lv_anim_set_completed_cb(&a, claim_landed);
    lv_anim_start(&a);
    sound(UI_SOUND_OK);
}

/* A star earned yesterday appears big in the morning and waits until it is tapped. */
/* Growing up (user, 2026-10-21): on the 7th day and on the first monthly birthday a cake waits
 * beside Kuboli until the child taps it; then Kuboli grows one stage. */
static void grow_step(void)
{
    const int64_t now = now_utc();
    if (pet_grow(&u.s, &u.cfg, now) == PET_RESULT_OK) {
        saved();
        refresh(); /* the new stage: Kuboli takes its new size */
        say_icon(pet_stage(&u.s) == PET_STAGE_ADULT ? txt(TXT_GROWN_UP) : txt(TXT_GREW),
                 &icon_partyhat_64, UI_COLOR_HEART, 600, false);
        sound_later(UI_SOUND_HAPPY, 600);
    }
}

static void grow_tapped(void)
{
    trace("grow tapped");
    ui_input_activity();
    sound(UI_SOUND_STAR);
    ui_kuboli_grow(grow_step);
}

static void grow_say_cb(lv_timer_t *t)
{
    (void)t;
    if (ui_kuboli_growing()) {
        say_icon(txt(TXT_GROWING), &icon_partyhat_64, UI_COLOR_HEART, 0, false);
        sound(UI_SOUND_HAPPY);
    }
}

static void grow_tick(void)
{
    static bool said;
    const int64_t now = now_utc();
    const bool due = pet_stage_due(&u.s, &u.cfg, now) > pet_stage(&u.s);
    const bool show = due && u.screen_on && !u.night && !u.s.asleep && !menu_open() &&
                      !pet_unhatched(&u.s) && !u.hatch_alone && !u.alarm && !u.claim_shown;
    if (!due) {
        said = false; /* grown: the next birthday may say it again */
    }
    if (show == ui_kuboli_growing()) {
        return;
    }
    ui_kuboli_set_growing(show, grow_tapped);
    if (show && !said) { /* once per wait, after the birthday note of the same moment */
        said = true;
        lv_timer_t *t = lv_timer_create(grow_say_cb, SPEECH_MS + 800, NULL);
        lv_timer_set_repeat_count(t, 1);
    }
}

static void claim_tick(void)
{
    if (u.claim_flying) {
        return;
    }
    const bool show = u.s.star_pending > 0 && u.screen_on && !u.night && !u.s.asleep &&
                      !menu_open() && !pet_unhatched(&u.s) && !u.hatch_alone && !u.alarm;
    if (show == u.claim_shown) {
        return;
    }
    u.claim_shown = show;
    lv_anim_delete(u.claim, NULL);
    if (!show) {
        lv_obj_set_hidden(u.claim, true);
        return;
    }
    lv_obj_align(u.claim, LV_ALIGN_TOP_MID, 0, STAR_BIG_Y);
    lv_obj_update_layout(u.claim);
    lv_obj_set_hidden(u.claim, false);
    lv_anim_t a; /* pops up, then breathes gently */
    lv_anim_init(&a);
    lv_anim_set_var(&a, u.claim);
    lv_anim_set_exec_cb(&a, claim_zoom);
    lv_anim_set_values(&a, STAR_ZOOM * 85 / 100, STAR_ZOOM);
    lv_anim_set_duration(&a, 600);
    lv_anim_set_reverse_duration(&a, 600);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
    say_icon(txt(TXT_STAR_FOR_YOU), &icon_star_64, UI_COLOR_ENERGY, 0, false);
    sound(UI_SOUND_STAR);
}

static void parents_pin_changed(bool on, uint16_t pin)
{
    u.settings.pin_on = on;
    u.settings.pin = pin;
    if (u.p.settings_changed) {
        u.p.settings_changed(u.p.ctx, &u.settings);
    }
}

/* The language (user, 2026-11-05): saved at once like the PIN; the menu is built again in the
 * new language, back on the page "Gerät" (not from within the button's own event). */
static void parents_open(void);

static void parents_reopen_cb(void *arg)
{
    (void)arg;
    ui_parents_close();
    parents_open();
    ui_parents_show_device();
}

static void parents_lang_changed(uint8_t lang)
{
    u.settings.lang = lang;
    txt_set_lang((txt_lang_t)lang);
    if (u.p.settings_changed) {
        u.p.settings_changed(u.p.ctx, &u.settings);
    }
    lv_async_call(parents_reopen_cb, NULL);
}

/* ---- firmware update from the TF card (ADR 0021, user 2026-11-01) ---------------------- */

static int update_files(ui_update_file_t *out, int max)
{
    return u.p.update_files ? u.p.update_files(u.p.ctx, out, max) : -1;
}

static void update_prepare(const char *name)
{
    trace("update copy %s", name);
    if (u.p.update_prepare) {
        u.p.update_prepare(u.p.ctx, name);
    }
}

static int update_progress(void)
{
    return u.p.update_progress ? u.p.update_progress(u.p.ctx) : -1;
}

static void update_keep(const char *version)
{
    trace(version ? "update tonight %s" : "update called off%s", version ? version : "");
    if (u.p.update_keep) {
        u.p.update_keep(u.p.ctx, version);
    }
}

static const char *update_result(void)
{
    return u.p.update_result ? u.p.update_result(u.p.ctx) : NULL;
}

static const char *update_tonight(void)
{
    return u.p.update_tonight ? u.p.update_tonight(u.p.ctx) : NULL;
}

static void update_switch(void)
{
    trace("update switch");
    ui_set_screen_on(false); /* dark while it restarts; the board ignores all inputs */
    if (u.p.update_switch) {
        u.p.update_switch(u.p.ctx);
    }
}

/* tonight's update: in the night rest with the screen dark, nothing open, no alarm, and with
 * the cable or at least half a battery */
static void update_tick(int64_t now)
{
    const ui_battery_t *b = ui_battery();
    if (update_tonight() && pet_is_night(&u.cfg, now) && !u.screen_on && !menu_open() && !u.alarm &&
        b && (b->usb || b->pct >= 50)) {
        if (u.p.update_keep) { /* once: whatever happens, it is not tried again */
            u.p.update_keep(u.p.ctx, NULL);
        }
        update_switch();
    }
}

static void parents_open(void)
{
    lv_obj_set_hidden(u.root, true); /* nothing animates under the menu */
    const ui_parents_update_t update = {
        .version = u.p.firmware_version ? u.p.firmware_version(u.p.ctx) : NULL,
        .tonight = update_tonight(),
        .result = update_result,
        .files = update_files,
        .prepare = update_prepare,
        .progress = update_progress,
        .keep = update_keep,
        .switch_now = update_switch,
    };
    ui_parents_open(now_utc(), &u.settings, &u.s, parents_done,
                    u.p.admin_page ? parents_admin : NULL, parents_info, parents_volume,
                    u.timer_end_utc, parents_timer, parents_pin_changed, parents_lang_changed,
                    &update);
}

/* The PIN in front of the parents' menu (user, 2026-10-21): three wrong tries lock it for a
 * minute, so children cannot simply try all numbers. Every step is visible (user: the second
 * wrong PIN looked like nothing happened): tries left, shaking dots, a countdown. */
#define PIN_TRIES 3
#define PIN_LOCK_S 60
#define PIN_PROMPT txt(TXT_PIN_PROMPT)

static uint32_t pin_lock_left_s(void)
{
    if (!u.pin_locked) {
        return 0;
    }
    const int64_t gone = now_utc() - u.pin_locked_utc;
    if (gone < 0 || gone >= PIN_LOCK_S) { /* also when the clock was set back */
        u.pin_locked = false;
        return 0;
    }
    return (uint32_t)(PIN_LOCK_S - gone);
}

/* while the pad is open and locked: the seconds left, then the normal prompt */
static void pin_lock_show(void)
{
    const uint32_t left = pin_lock_left_s();
    if (left == 0) {
        ui_pin_set_locked(false);
        ui_pin_retry(txt(TXT_PIN), PIN_PROMPT, UI_COLOR_MUTED);
        trace("pin unlocked");
        return;
    }
    char hint[64];
    snprintf(hint, sizeof(hint), txt(TXT_PIN_LOCKED_WAIT), (unsigned)left);
    ui_pin_retry(txt(TXT_PIN_LOCKED), hint, UI_COLOR_NO);
    ui_pin_set_locked(true);
}

static void pin_lock_tick_cb(lv_timer_t *t)
{
    if (ui_pin_is_open()) {
        pin_lock_show();
    }
    if (!ui_pin_is_open() || !u.pin_locked) {
        lv_timer_delete(t);
        u.pin_lock_timer = NULL;
    }
}

static void pin_lock_watch(void)
{
    pin_lock_show();
    if (u.pin_locked && !u.pin_lock_timer) {
        u.pin_lock_timer = lv_timer_create(pin_lock_tick_cb, 1000, NULL);
    }
}

static void pin_entered(int pin)
{
    if (pin < 0) { /* cancelled */
        trace("pin cancelled");
        lv_obj_set_hidden(u.root, false);
        return;
    }
    if (pin == u.settings.pin) {
        trace("pin ok");
        u.pin_tries = 0;
        ui_pin_close();
        parents_open();
        return;
    }
    ui_pin_shake();
    if (++u.pin_tries >= PIN_TRIES) {
        trace("pin locked");
        u.pin_tries = 0;
        u.pin_locked_utc = now_utc();
        u.pin_locked = true;
        pin_lock_watch();
        return;
    }
    const unsigned left = PIN_TRIES - u.pin_tries;
    trace("pin wrong %u", (unsigned)u.pin_tries);
    char hint[64];
    snprintf(hint, sizeof(hint), txt(TXT_PIN_WRONG), left,
             left == 1 ? txt(TXT_PIN_TRY) : txt(TXT_PIN_TRIES));
    ui_pin_retry(NULL, hint, UI_COLOR_NO);
}

static void parents_request(void)
{
    if (!u.settings.pin_on) {
        parents_open();
        return;
    }
    lv_obj_set_hidden(u.root, true);
    trace("pin asked");
    ui_pin_open(txt(TXT_PIN), PIN_PROMPT, pin_entered);
    if (pin_lock_left_s() > 0) {
        pin_lock_watch();
    }
}

void ui_pin_reset(void)
{
    u.settings.pin_on = false;
    u.settings.pin = 0;
    u.pin_locked = false;
    u.pin_tries = 0;
    if (u.p.settings_changed) {
        u.p.settings_changed(u.p.ctx, &u.settings);
    }
}

/* The long press on the need bar opens the parents' menu. It also counts when the buttons
 * are hidden and the reveal layer gets the press, as long as it starts over the bar. */
static void hud_hold_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
        lv_point_t pt;
        lv_area_t a;
        lv_indev_get_point(lv_indev_active(), &pt);
        lv_obj_get_coords(u.hud, &a);
        u.hold_armed = pt.x >= a.x1 && pt.x <= a.x2 && pt.y >= a.y1 && pt.y <= a.y2;
        /* the star counter above the bar reaches into it: holding it counts too (user,
         * 2026-10-21: "harder to open again"); a short tap there opens the children's menu */
        u.hold_armed |= lv_event_get_target_obj(e) == u.star_btn;
        u.hold_start = lv_tick_get();
    } else if (u.hold_armed && lv_tick_elaps(u.hold_start) >= PARENTS_HOLD_MS) {
        u.hold_armed = false; /* once per press */
        parents_request();
    }
}

static void build_hud(lv_obj_t *parent)
{
    static const lv_image_dsc_t *const k_icon[PET_NEED_COUNT] = {&icon_apple_40, &icon_bolt_40,
                                                                 &icon_star_40, &icon_drop_40};
    static const uint32_t k_color[PET_NEED_COUNT] = {UI_COLOR_SATIETY, UI_COLOR_ENERGY,
                                                     UI_COLOR_FUN, UI_COLOR_HYGIENE};
    lv_obj_t *hud = u.hud = lv_obj_create(parent);
    lv_obj_set_scrollable(hud, false);
    lv_obj_remove_style_all(hud);
    lv_obj_set_size(hud, 360, 72);
    lv_obj_align(hud, LV_ALIGN_TOP_MID, 0, 28);
    lv_obj_set_flex_flow(hud, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(hud, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_add_event_cb(hud, hud_hold_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(hud, hud_hold_cb, LV_EVENT_PRESSING, NULL);
    /* each symbol stands above the button that fills it: apple-apple, star-ball, drop-soap,
     * bolt-moon (user, 2026-10-17) */
    static const pet_need_t k_order[PET_NEED_COUNT] = {PET_NEED_SATIETY, PET_NEED_FUN,
                                                       PET_NEED_HYGIENE, PET_NEED_ENERGY};
    for (int i = 0; i < PET_NEED_COUNT; i++) {
        const pet_need_t n = k_order[i];
        lv_obj_t *cell = u.need_cell[n] = lv_obj_create(hud);
        u.cell_visible[n] = true;
        lv_obj_remove_style_all(cell);
        lv_obj_set_clickable(cell, false);
        lv_obj_set_size(cell, 72, 72);
        u.need_icon[n] = lv_image_create(cell);
        lv_image_set_src(u.need_icon[n], k_icon[n]);
        lv_obj_set_style_image_recolor(u.need_icon[n], lv_color_hex(k_color[n]), 0);
        lv_obj_set_style_image_recolor_opa(u.need_icon[n], LV_OPA_COVER, 0);
        lv_obj_align(u.need_icon[n], LV_ALIGN_TOP_MID, 0, 0);
        u.need_bar[n] = lv_bar_create(cell);
        /* bars are clickable by default and swallowed the long press for the parents' menu
         * (user: "harder to open", 2026-10-19) */
        lv_obj_set_clickable(u.need_bar[n], false);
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
    lv_obj_set_scrollable(u.btn_box, false);
    lv_obj_set_clickable(u.btn_box, false);
    lv_obj_set_size(u.btn_box, LV_PCT(100), BTN_SIZE + 40);
    lv_obj_align(u.btn_box, LV_ALIGN_BOTTOM_MID, 0, 0);
    for (int b = 0; b < BTN_COUNT; b++) {
        lv_obj_t *btn = lv_button_create(u.btn_box);
        u.btn[b] = btn;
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
        if (b == BTN_FEED || b == BTN_CLEAN) {
            void *const id = (void *)(uintptr_t)b;
            lv_obj_add_event_cb(btn, tool_drag_cb, LV_EVENT_PRESSED, id);
            lv_obj_add_event_cb(btn, tool_drag_cb, LV_EVENT_PRESSING, id);
            lv_obj_add_event_cb(btn, tool_drag_cb, LV_EVENT_RELEASED, id);
            lv_obj_add_event_cb(btn, tool_drag_cb, LV_EVENT_PRESS_LOST, id);
        }
        lv_obj_t *img = lv_image_create(btn);
        lv_image_set_src(img, k_icon[b]);
        lv_obj_set_style_image_recolor(img, lv_color_hex(k_color[b]), 0);
        lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
        lv_obj_center(img);
    }
}

static void build_speech(lv_obj_t *parent)
{
    u.speech = lv_obj_create(parent);
    lv_obj_remove_style_all(u.speech);
    lv_obj_set_scrollable(u.speech, false);
    lv_obj_set_clickable(u.speech, false);
    lv_obj_set_size(u.speech, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(u.speech, lv_color_hex(UI_COLOR_PANEL), 0);
    lv_obj_set_style_bg_opa(u.speech, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(u.speech, lv_color_hex(UI_COLOR_LINE), 0);
    lv_obj_set_style_border_width(u.speech, 2, 0);
    lv_obj_set_style_radius(u.speech, 20, 0);
    lv_obj_set_style_pad_hor(u.speech, 18, 0);
    lv_obj_set_style_pad_ver(u.speech, 10, 0);
    lv_obj_align(u.speech, LV_ALIGN_TOP_MID, 0, SPEECH_Y);
    lv_obj_set_flex_flow(u.speech, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(u.speech, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(u.speech, 14, 0);
    lv_obj_t *icon_box = lv_obj_create(u.speech);
    lv_obj_remove_style_all(icon_box);
    lv_obj_set_scrollable(icon_box, false);
    lv_obj_set_clickable(icon_box, false);
    lv_obj_set_size(icon_box, 64, 64);
    u.speech_icon = lv_image_create(icon_box);
    lv_obj_set_style_image_recolor_opa(u.speech_icon, LV_OPA_COVER, 0);
    lv_obj_set_style_opa(u.speech_icon, LV_OPA_60, 0);
    lv_obj_center(u.speech_icon);
    /* battery: body, contact nub, fill and a charging bolt */
    u.batt = lv_obj_create(icon_box);
    lv_obj_remove_style_all(u.batt);
    lv_obj_set_size(u.batt, 64, 64);
    lv_obj_set_scrollable(u.batt, false);
    lv_obj_set_clickable(u.batt, false);
    lv_obj_t *body = lv_obj_create(u.batt);
    lv_obj_remove_style_all(body);
    lv_obj_set_size(body, BATT_FILL_W + 14, 34);
    lv_obj_align(body, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_set_style_border_color(body, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(body, 4, 0);
    lv_obj_set_style_radius(body, 6, 0);
    lv_obj_t *nub = lv_obj_create(u.batt);
    lv_obj_remove_style_all(nub);
    lv_obj_set_size(nub, 6, 14);
    lv_obj_align_to(nub, body, LV_ALIGN_OUT_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(nub, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(nub, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(nub, 2, 0);
    u.batt_fill = lv_obj_create(body);
    lv_obj_remove_style_all(u.batt_fill);
    lv_obj_set_size(u.batt_fill, BATT_FILL_W, 20);
    lv_obj_align(u.batt_fill, LV_ALIGN_LEFT_MID, 3, 0);
    lv_obj_set_style_bg_opa(u.batt_fill, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(u.batt_fill, 3, 0);
    u.batt_bolt = lv_label_create(u.batt);
    lv_label_set_text(u.batt_bolt, LV_SYMBOL_CHARGE);
    lv_obj_set_style_text_font(u.batt_bolt, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(u.batt_bolt, lv_color_hex(UI_COLOR_ENERGY), 0);
    lv_obj_align_to(u.batt_bolt, body, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_hidden(u.batt, true);
    lv_obj_t *cross = u.speech_cross = lv_obj_create(icon_box); /* "not now" over the symbol */
    lv_obj_remove_style_all(cross);
    lv_obj_set_size(cross, 80, 7);
    lv_obj_set_style_radius(cross, 4, 0);
    lv_obj_set_style_bg_color(cross, lv_color_hex(UI_COLOR_NO), 0);
    lv_obj_set_style_bg_opa(cross, LV_OPA_COVER, 0);
    lv_obj_set_style_transform_pivot_x(cross, 40, 0);
    lv_obj_set_style_transform_pivot_y(cross, 3, 0);
    lv_obj_set_style_transform_rotation(cross, 450, 0);
    lv_obj_center(cross);
    u.speech_label = lv_label_create(u.speech);
    lv_obj_set_style_text_font(u.speech_label, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(u.speech_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_align(u.speech_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_opa(u.speech, LV_OPA_TRANSP, 0);
}

void ui_init(const ui_platform_t *platform, const ui_settings_t *settings,
             const pet_state_t *initial)
{
    static const ui_settings_t k_default = UI_SETTINGS_DEFAULT;
    u.p = *platform;
    u.cfg = pet_default_config();
    apply_settings(settings ? settings : &k_default);
    if (initial) {
        u.s = *initial;
        /* the day's fields of an evening never judged (v0.17.0 to v0.18.0): reset once */
        if (pet_repair_stale_day(&u.s, &u.cfg, now_utc())) {
            trace("stale day repaired");
            if (u.p.state_changed) {
                u.p.state_changed(u.p.ctx, &u.s);
            }
        }
    } else {
        pet_init(&u.s, &u.cfg, now_utc());
    }
    u.screen_on = true;
    u.controls_shown = true;

    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(scr, false);

    u.root = lv_obj_create(scr);
    lv_obj_remove_style_all(u.root);
    lv_obj_set_scrollable(u.root, false);
    lv_obj_set_size(u.root, LV_PCT(100), LV_PCT(100));

    /* Kuboli below the need bar: a costume's hat goes behind the symbols (user, 2026-11-02:
     * pulled down onto the head it looked worse) */
    u.kuboli = ui_kuboli_create(u.root);
    /* in front of Kuboli, behind the bar, the buttons and the bubble (user, 2026-11-28: behind
     * Kuboli and the buttons only the outer stripes were seen, it seemed to trickle down) */
    for (int i = 0; i < CONFETTI; i++) { /* birthday confetti, in front of Kuboli */
        lv_obj_t *c = u.confetti[i] = lv_obj_create(u.root);
        lv_obj_remove_style_all(c);
        lv_obj_set_user_data(c, (void *)(uintptr_t)i); /* its fall and sway */
        ui_mark_free(c, true);                         /* falls in from above the screen */
        lv_obj_set_scrollable(c, false);
        lv_obj_set_clickable(c, false);
        lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(c, 2, 0);
        lv_obj_set_hidden(c, true);
    }
    build_hud(u.root);
    u.timer_hud = lv_obj_create(u.root); /* running timer: hourglass and minutes at the top */
    lv_obj_remove_style_all(u.timer_hud);
    lv_obj_set_scrollable(u.timer_hud, false);
    lv_obj_set_clickable(u.timer_hud, false);
    lv_obj_set_size(u.timer_hud, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(u.timer_hud, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(u.timer_hud, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(u.timer_hud, 4, 0);
    lv_obj_align(u.timer_hud, LV_ALIGN_TOP_MID, 100, 2); /* right of the star counter */
    u.timer_icon = lv_image_create(u.timer_hud);
    lv_image_set_src(u.timer_icon, &icon_hourglass_24);
    lv_obj_set_style_image_recolor(u.timer_icon, lv_color_hex(UI_COLOR_ENERGY), 0);
    lv_obj_set_style_image_recolor_opa(u.timer_icon, LV_OPA_COVER, 0);
    u.timer_label = lv_label_create(u.timer_hud);
    lv_obj_set_style_text_font(u.timer_label, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(u.timer_label, lv_color_hex(UI_COLOR_ENERGY), 0);
    lv_obj_set_hidden(u.timer_hud, true);
    u.batt_hud = lv_label_create(u.root); /* above the need bar, clear of the round corners */
    lv_label_set_text(u.batt_hud, LV_SYMBOL_BATTERY_1);
    lv_obj_set_style_text_font(u.batt_hud, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(u.batt_hud, lv_color_hex(UI_COLOR_NO), 0);
    lv_obj_align(u.batt_hud, LV_ALIGN_TOP_MID, -90, 2); /* left of the star counter */
    lv_obj_set_hidden(u.batt_hud, true);
    /* while charging (user, 2026-11-03, mockup B2): a battery at the left edge (user), clear of
     * the round display corner, that fills up, the percent in white inside it, a bolt beside it */
    const int32_t charge_w = CHARGE_BOLT_W + CHARGE_W + 5;
    u.charge_hud = lv_obj_create(u.root);
    lv_obj_remove_style_all(u.charge_hud);
    lv_obj_set_scrollable(u.charge_hud, false);
    lv_obj_set_clickable(u.charge_hud, false);
    lv_obj_set_size(u.charge_hud, charge_w, CHARGE_H + 4);
    lv_obj_align(u.charge_hud, LV_ALIGN_TOP_LEFT, CHARGE_LEFT, 0);
    u.charge_bolt = lv_image_create(u.charge_hud);
    lv_image_set_src(u.charge_bolt, &icon_bolt_24);
    lv_obj_set_style_image_recolor(u.charge_bolt, lv_color_hex(UI_COLOR_ENERGY), 0);
    lv_obj_set_style_image_recolor_opa(u.charge_bolt, LV_OPA_COVER, 0);
    lv_obj_align(u.charge_bolt, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_t *cbody = lv_obj_create(u.charge_hud);
    lv_obj_remove_style_all(cbody);
    lv_obj_set_scrollable(cbody, false);
    lv_obj_set_size(cbody, CHARGE_W, CHARGE_H);
    lv_obj_align(cbody, LV_ALIGN_LEFT_MID, CHARGE_BOLT_W, 0);
    lv_obj_set_style_border_color(cbody, lv_color_hex(UI_COLOR_FUN), 0);
    lv_obj_set_style_border_width(cbody, 2, 0);
    lv_obj_set_style_radius(cbody, 5, 0);
    lv_obj_set_style_pad_all(cbody, 2, 0);
    lv_obj_t *cnub = lv_obj_create(u.charge_hud);
    lv_obj_remove_style_all(cnub);
    lv_obj_set_size(cnub, 3, 10);
    lv_obj_align_to(cnub, cbody, LV_ALIGN_OUT_RIGHT_MID, 1, 0);
    lv_obj_set_style_bg_color(cnub, lv_color_hex(UI_COLOR_FUN), 0);
    lv_obj_set_style_bg_opa(cnub, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(cnub, 1, 0);
    u.charge_fill = lv_obj_create(cbody);
    lv_obj_remove_style_all(u.charge_fill);
    lv_obj_set_size(u.charge_fill, 0, LV_PCT(100));
    lv_obj_set_style_bg_color(u.charge_fill, lv_color_hex(UI_COLOR_CHARGE_FILL), 0);
    lv_obj_set_style_bg_opa(u.charge_fill, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(u.charge_fill, 2, 0);
    u.charge_label = lv_label_create(cbody);
    lv_obj_set_style_text_font(u.charge_label, &kuboli_font_14, 0);
    lv_obj_set_style_text_color(u.charge_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(u.charge_label);
    ui_mark_overlay(u.charge_label);    /* over the fill on purpose */
    lv_obj_update_layout(u.charge_hud); /* the fill's width needs the inside's */
    u.charge_pct = -1;
    lv_obj_set_hidden(u.charge_hud, true);
    u.star_btn = lv_button_create(u.root); /* stars collected, at the top between the two */
    lv_obj_remove_style_all(u.star_btn);
    lv_obj_set_scrollable(u.star_btn, false);
    lv_obj_set_size(u.star_btn, 84, 34);
    lv_obj_set_ext_click_area(u.star_btn, 10);
    lv_obj_align(u.star_btn, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_flex_flow(u.star_btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(u.star_btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(u.star_btn, 4, 0);
    lv_obj_add_event_cb(u.star_btn, star_btn_cb, LV_EVENT_SHORT_CLICKED, NULL);
    lv_obj_add_event_cb(u.star_btn, hud_hold_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(u.star_btn, hud_hold_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_t *star_icon = lv_image_create(u.star_btn);
    lv_image_set_src(star_icon, &icon_star_24);
    lv_obj_set_style_image_recolor(star_icon, lv_color_hex(UI_COLOR_ENERGY), 0);
    lv_obj_set_style_image_recolor_opa(star_icon, LV_OPA_COVER, 0);
    u.star_label = lv_label_create(u.star_btn);
    lv_obj_set_style_text_font(u.star_label, &kuboli_font_24, 0);
    lv_obj_set_style_text_color(u.star_label, lv_color_hex(UI_COLOR_ENERGY), 0);
    lv_label_set_text(u.star_label, "0");
    u.star_visible = true;
    ui_kuboli_set_landed_cb(landed_cb);
    lv_obj_add_event_cb(u.kuboli, kuboli_cb, LV_EVENT_PRESSED, NULL);
    /* the big Kuboli's touch area reaches 12 px into the need bar: a hold there still counts */
    lv_obj_add_event_cb(u.kuboli, hud_hold_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(u.kuboli, hud_hold_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(u.kuboli, kuboli_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(u.kuboli, kuboli_cb, LV_EVENT_RELEASED, NULL);
    build_buttons(u.root);
    build_speech(u.root);
    for (int i = 0; i < BUBBLES; i++) { /* soap bubbles: light rings */
        lv_obj_t *b = u.bubble[i] = lv_obj_create(u.root);
        lv_obj_remove_style_all(b);
        lv_obj_set_scrollable(b, false);
        lv_obj_set_clickable(b, false);
        lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(b, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_20, 0);
        lv_obj_set_style_border_color(b, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_width(b, 2, 0);
        lv_obj_set_style_border_opa(b, LV_OPA_80, 0);
        lv_obj_set_hidden(b, true);
    }
    u.drag_icon = lv_image_create(u.root); /* above Kuboli and the buttons */
    lv_image_set_src(u.drag_icon, &icon_apple_112);
    lv_obj_set_style_image_recolor_opa(u.drag_icon, LV_OPA_COVER, 0);
    lv_obj_set_hidden(u.drag_icon, true);
    lv_obj_set_clickable(u.drag_icon, false);

    u.reveal_layer = lv_obj_create(scr); /* above root: catches the tap that shows the controls */
    lv_obj_remove_style_all(u.reveal_layer);
    lv_obj_set_size(u.reveal_layer, LV_PCT(100), LV_PCT(100));
    lv_obj_set_hidden(u.reveal_layer, true);
    lv_obj_add_event_cb(u.reveal_layer, reveal_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(u.reveal_layer, hud_hold_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(u.reveal_layer, hud_hold_cb, LV_EVENT_PRESSING, NULL);

    u.claim = lv_image_create(scr); /* the earned star, above the reveal layer: one tap claims */
    lv_image_set_src(u.claim, &icon_star_112);
    lv_obj_set_style_image_recolor(u.claim, lv_color_hex(UI_COLOR_ENERGY), 0);
    lv_obj_set_style_image_recolor_opa(u.claim, LV_OPA_COVER, 0);
    lv_obj_set_clickable(u.claim, true);
    lv_obj_set_hidden(u.claim, true);
    lv_obj_add_event_cb(u.claim, claim_cb, LV_EVENT_PRESSED, NULL);

    u.wake_layer = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(u.wake_layer);
    lv_obj_set_size(u.wake_layer, LV_PCT(100), LV_PCT(100));
    lv_obj_set_hidden(u.wake_layer, true);
    lv_obj_add_event_cb(u.wake_layer, wake_cb, LV_EVENT_PRESSED, NULL);

    lv_timer_create(tick_cb, TICK_MS, NULL);
    lv_timer_create(idle_cb, IDLE_MIN_MS, NULL);
    lv_timer_create(shift_cb, PIXEL_SHIFT_MS, NULL);
    pet_advance(&u.s, &u.cfg, now_utc());
    refresh();
    u.ready = true;
}

/* the UI side of a dark screen, without the panel's power */
static void dark_ui(void)
{
    lv_obj_set_hidden(u.wake_layer, false); /* next touch only wakes */
    ui_kids_close();
    ui_games_close();
    if (ui_pin_is_open()) {
        ui_pin_close();
        lv_obj_set_hidden(u.root, false);
    }
    /* nothing is visible: animations keep running, but no frame is drawn (phase 8) */
    lv_display_enable_invalidation(lv_display_get_default(), false);
}

void ui_set_screen_on(bool on)
{
    if (!u.ready) {
        return;
    }
    if (on == u.screen_on) {
        return;
    }
    /* the night light lit by day and switched off by hand: Kuboli wakes (user, 2026-11-04) */
    const bool wake = on && u.nl_level && u.nl_day && !pet_is_night(&u.cfg, now_utc());
    if (on) {
        nl_off("nightlight off", false); /* a key, the alarm, a warning: the screen as before */
    }
    u.screen_on = on;
    trace(on ? "screen on" : "screen off"); /* the board self-test follows it (ADR 0019) */
    if (on) {
        /* drawing resumes: everything is redrawn once (phase 8) */
        lv_display_enable_invalidation(lv_display_get_default(), true);
        lv_obj_invalidate(lv_screen_active());
        lv_obj_invalidate(lv_layer_top());
        lv_obj_set_hidden(u.wake_layer, true);
        lv_display_trigger_activity(lv_display_get_default());
        controls_show(true);
        if (u.greet_pending && !u.s.asleep) {
            u.greet_pending = false;
            ui_kuboli_react(greet_react());
        }
        battery_note();
    } else {
        dark_ui();
    }
    if (u.p.set_display_on) {
        u.p.set_display_on(u.p.ctx, on);
    }
    if (on) {
        brightness();
    } else if (u.p.set_brightness) {
        u.p.set_brightness(u.p.ctx, 0);
    }
    if (wake) {
        do_action(PET_ACTION_GOOD_MORNING);
    }
}

void ui_background_tick(void)
{
    if (u.ready && !u.screen_on) {
        tick_cb(NULL);
    }
}

uint32_t ui_deep_sleep_after_ms(void)
{
    return u.ready && pet_is_night(&u.cfg, now_utc()) ? UI_DEEP_AFTER_NIGHT_MS
                                                      : UI_DEEP_AFTER_DAY_MS;
}

/* ADR 0025: tonight's update goes first, unless it cannot come tonight (update_tick()) */
void ui_test_star_warning(int level)
{
    if (u.ready && level >= 1 && level <= (int)WARN_COUNT) {
        trace("warn test %d", level);
        star_warning((uint32_t)level - 1);
    }
}

/* ---- the silly mode (ADR 0027) -------------------------------------------------------------- */

/* not shown: the trace's names of the faces */
static const char *const k_silly_name[UI_SILLY_FACES] = {
    "tongue", "pirate", "cross", "sneeze", /* not shown */
    "clown",  "flip",   "burp",  "fart"};  /* not shown */

static void silly_show(int face)
{
    u.silly_face = (int8_t)face;
    u.silly_shown = lv_tick_get();
    ui_silly_face(face);
    trace("silly face %s", k_silly_name[face]);
    if (u.p.play_sound) { /* also in the night rest: the parents started it (user, 2026-11-26) */
        u.p.play_sound(u.p.ctx, (ui_sound_t)(UI_SOUND_SILLY_TONGUE + face));
    }
}

/* shaken or tapped: the next face, unless the last one is still playing */
static void silly_input(void)
{
    u.silly_input = lv_tick_get();
    lv_display_trigger_activity(lv_display_get_default());
    if (u.silly_face >= 0 && lv_tick_elaps(u.silly_shown) < UI_SILLY_GAP_MS) {
        return;
    }
    silly_show(mg_silly_next(&u.silly_bag));
}

static void silly_start(void)
{
    ui_parents_close();
    ui_kids_close();
    ui_games_close();
    if (ui_pin_is_open()) {
        ui_pin_close();
    }
    ui_set_screen_on(true); /* ends the night light too */
    u.silly = true;
    u.silly_face = -1;
    u.silly_input = lv_tick_get();
    mg_silly_init(&u.silly_bag, (uint32_t)now_utc() ^ lv_tick_get());
    lv_obj_set_hidden(u.root, true); /* nothing of the main screen is drawn below it */
    ui_silly_show(lv_layer_top(), (pet_theme_t)u.s.theme, pet_stage(&u.s), silly_input);
    trace("silly on");
}

static void silly_end(const char *why)
{
    if (!u.silly) {
        return;
    }
    u.silly = false;
    ui_silly_hide();
    lv_obj_set_hidden(u.root, false);
    trace("%s", why);
    if (pet_is_night(&u.cfg, now_utc())) {
        ui_set_screen_on(false); /* Kuboli sleeps on */
    } else {
        lv_display_trigger_activity(lv_display_get_default()); /* the normal time from now */
        controls_show(true);
    }
}

static void silly_tick(void)
{
    if (u.silly && lv_tick_elaps(u.silly_input) >= UI_SILLY_IDLE_MS) {
        silly_end("silly off (idle)"); /* not shown */
    }
}

void ui_input_silly_keys(void)
{
    if (!u.ready) {
        return;
    }
    if (u.silly) {
        silly_end("silly off"); /* not shown */
    } else {
        silly_start();
    }
}

bool ui_silly_on(void)
{
    return u.silly;
}

int ui_silly_debug_face(void)
{
    return u.silly ? u.silly_face : -1;
}

void ui_silly_debug_show(int face)
{
    if (u.silly && face >= 0 && face < UI_SILLY_FACES) {
        silly_show(face);
    }
}

bool ui_night_deep_sleep_ok(void)
{
    const ui_battery_t *b = ui_battery();
    if (!u.ready || !b || b->usb || u.screen_on || u.silly || menu_open() || ui_timer_active() ||
        ui_nightlight_level() > 0 || !pet_is_night(&u.cfg, now_utc())) {
        return false;
    }
    return !(update_tonight() && b->pct >= 50);
}

int64_t ui_night_left_s(void)
{
    const int64_t now = now_utc();
    pet_config_t c = u.cfg;
    int64_t left = pet_night_left_s(&c, now);
    if (left > 0 && u.settings.auto_dst) {
        /* the end in the time valid then: summer time may begin or end in the night */
        c.utc_offset_min = timeutil_cet_offset_min(now + left);
        const int64_t at_end = pet_night_left_s(&c, now);
        if (at_end > 0) {
            left = at_end;
        }
    }
    return left;
}

bool ui_screen_is_on(void)
{
    return u.screen_on;
}

const char *ui_view(void)
{
    /* not shown: names for the board self-test (SCREEN?) */
    return u.silly                ? "silly"
           : ui_pin_is_open()     ? "pin"
           : ui_parents_is_open() ? "parents"
           : ui_kids_is_open()    ? "kids"
           : ui_games_is_open()   ? "game"
           : u.nl_level           ? "nightlight"
                                  : "home";
}

bool ui_controls_shown(void)
{
    return u.controls_shown;
}

void ui_input_activity(void)
{
    if (!u.ready) {
        return;
    }
    lv_display_trigger_activity(lv_display_get_default());
    ui_set_screen_on(true);
    controls_show(true);
}

void ui_input_shake(bool hard)
{
    if (!u.ready) {
        return;
    }
    if (u.silly) { /* a face, never dizziness (ADR 0027) */
        silly_input();
        return;
    }
    if (!u.screen_on && u.s.asleep) {
        return; /* a sleeping Kuboli is woken by a key only */
    }
    ui_input_activity();
    do_action(hard ? PET_ACTION_SHAKE_HARD : PET_ACTION_SHAKE);
}

static int32_t smooth_step(int32_t v, int32_t target)
{
    v += (target - v) / TILT_SMOOTH;
    if (v - target < TILT_SMOOTH && target - v < TILT_SMOOTH) {
        v = target; /* integer smoothing stalls a few units short of the target */
    }
    return v;
}

static int32_t clamp1000(int32_t v)
{
    return v > 1000 ? 1000 : v < -1000 ? -1000 : v;
}

/* Left/right: the eyes look towards the low side as long as the device is tilted.
 * Up/down: only changes count (tilting forward or back); the reference follows the way the
 * device is held within a few seconds, so a child holding it at an angle sees Kuboli look
 * straight ahead again. */
void ui_input_tilt(int16_t x_mg, int16_t y_mg, int16_t z_mg)
{
    if (!u.ready || u.silly) { /* Kuboli is hidden: no falling over meanwhile */
        return;
    }
    if (ui_games_is_open()) { /* the tilt steers the game; no falling over meanwhile (ADR 0020) */
        if (ui_games_tilt(-TILT_SIGN_X * (int32_t)x_mg, (int32_t)y_mg, (int32_t)z_mg)) {
            lv_display_trigger_activity(lv_display_get_default());
        }
        return;
    }
    static int32_t sx, sy, ssx, ssy, base_y, shown_x, shown_y, shown_sx, shown_sy;
    static bool have_base, upside, upside_held;
    static uint32_t upside_since;
    int32_t tx = 0, ty = 0, tsx = 0, tsy = 0;
    const int64_t mag2 = (int64_t)x_mg * x_mg + (int64_t)y_mg * y_mg + (int64_t)z_mg * z_mg;
    const bool active = u.screen_on && !u.s.asleep && mag2 > 250000; /* skip free fall */
    if (active) {
        const int32_t lat = -TILT_SIGN_X * (int32_t)x_mg; /* towards the low side, mg */
        tx = clamp1000(lat * 1000 / TILT_FULL_PERMILLE);
        tsx = clamp1000(lat) * SLIDE_X_MAX_PX / 1000; /* keeps growing up to 90 degrees */
        if (!have_base) {
            base_y = y_mg;
            have_base = true;
        }
        base_y += ((int32_t)y_mg - base_y) / TILT_BASE_FOLLOW;
        ty = clamp1000(((int32_t)y_mg - base_y) * 1000 / TILT_PITCH_FULL);
        tsy = ty * SLIDE_Y_MAX_PX / 1000;
    } else {
        have_base = false;
    }

    /* fallen over (user, 2026-10-19): standing on one edge for FALL_MS, Kuboli plops onto
     * it and turns its face to stand on the new floor; upright again, it gets back up. Until
     * then the usual tilt behaviour applies (sliding, upside-down surprise). */
    static uint8_t orient, cand;
    static uint32_t cand_since;
    uint8_t now_o = 0;
    if (active && LV_ABS(z_mg) < FALL_FLAT_MG) {
        const int32_t lat = -TILT_SIGN_X * (int32_t)x_mg; /* > 0: right edge down */
        if (y_mg < -FALL_MG) {
            now_o = 2;
        } else if (lat > FALL_MG) {
            now_o = 3;
        } else if (lat < -FALL_MG) {
            now_o = 1;
        }
    }
    if (now_o != cand) {
        cand = now_o;
        cand_since = lv_tick_get();
        /* turning Kuboli is using it: the screen stays on while it waits to fall over (user,
         * 2026-10-30: it went dark while waiting for the fall onto its head); only the screen,
         * the buttons still hide as before */
        u.turned_tick = cand_since;
    } else if (cand != orient) {
        const uint32_t need = cand == 0                    ? STAND_MS
                              : ((cand - orient) & 3) == 2 ? FALL_HEAD_MS
                                                           : FALL_MS;
        if (lv_tick_elaps(cand_since) >= need) {
            u.fell_from = orient;
            orient = cand;
            if (upside) { /* settled on the new floor (also back upright): no more surprise */
                upside = upside_held = false;
                ui_kuboli_set_upside(false);
            }
            ui_kuboli_set_orient(orient); /* the plop comes on landing (landed_cb) */
            trace("fell over %u", orient);
        }
    }
    if (orient != 0) { /* fallen: the face stands on the new floor, no sliding or staring */
        tx = ty = tsx = tsy = 0;
    }

    /* upside down: wide eyes while held so, a giggle when turned back. Upside down is meant
     * from Kuboli's view: fallen onto one side and turned onto the opposite one, it stands on
     * its head as well (user, 2026-10-19). */
    /* fallen onto its head and turned back upright, it stands on its head from its view too: the
     * surprise before it gets back up (user, 2026-11-07: it was missing on the way back, since
     * now_o is 0 for upright as well as for no edge at all) */
    const bool upright = active && LV_ABS(z_mg) < FALL_FLAT_MG && y_mg > FALL_MG;
    const bool on_head =
        orient == 0 ? y_mg < UPSIDE_MG
                    : (now_o != 0 && ((now_o - orient) & 3) == 2) || (orient == 2 && upright);
    const bool off_head = orient == 0 ? y_mg > 0 : ((now_o - orient) & 3) != 2;
    if (active && on_head) {
        if (!upside_held) {
            upside_held = true;
            upside_since = lv_tick_get();
        }
        if (!upside && lv_tick_elaps(upside_since) >= UPSIDE_MS) {
            upside = true;
            ui_kuboli_set_upside(true);
        }
    } else if (off_head || !active) {
        upside_held = false;
        if (upside) {
            upside = false;
            ui_kuboli_set_upside(false);
            if (active && relief_due()) {
                ui_kuboli_react(UI_REACT_PET);
                sound(UI_SOUND_HAPPY);
            }
        }
    }

    sx = smooth_step(sx, tx);
    sy = smooth_step(sy, ty);
    ssx = smooth_step(ssx, tsx);
    ssy = smooth_step(ssy, tsy);
    const bool moved = sx - shown_x > TILT_STEP || shown_x - sx > TILT_STEP ||
                       sy - shown_y > TILT_STEP || shown_y - sy > TILT_STEP || ssx != shown_sx ||
                       ssy != shown_sy;
    const bool settled = sx == tx && sy == ty && (shown_x != tx || shown_y != ty);
    if (moved || settled) {
        shown_x = sx;
        shown_y = sy;
        shown_sx = ssx;
        shown_sy = ssy;
        ui_kuboli_set_gaze((int16_t)shown_x, (int16_t)shown_y, (int16_t)ssx, (int16_t)ssy);
    }
}

ui_pickup_t ui_input_pickup(void)
{
    if (!u.ready) {
        return UI_PICKUP_NOT_READY;
    }
    if (u.silly) {
        return UI_PICKUP_SCREEN_ON;
    }
    if (pet_unhatched(&u.s)) { /* picking up the gift box unwraps it */
        ui_input_activity();
        unwrap();
        return UI_PICKUP_GREETED;
    }
    if (u.s.asleep) {
        return UI_PICKUP_ASLEEP; /* a sleeping Kuboli is woken by a key only */
    }
    const bool was_off = !u.screen_on;
    ui_input_activity();
    u.greet_pending = false;
    if (!was_off) {
        return UI_PICKUP_SCREEN_ON;
    }
    /* A reaction that was running when the screen went dark froze with LVGL (paused while
     * dark, phase 8) and still counts as running; nothing of it was visible, so it must not
     * swallow the greeting (user, 2026-10-20: "the greeting is gone"). Upside down cannot be
     * the case here: the tilt input only counts while the screen is on; held on its head
     * afterwards, Kuboli looks surprised as usual. */
    greet();
    return UI_PICKUP_GREETED;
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

int ui_debug_confetti_shown(void)
{
    int n = 0;
    for (int i = 0; i < CONFETTI; i++) {
        n += !lv_obj_is_hidden(u.confetti[i]);
    }
    return n;
}

int32_t ui_debug_confetti_delay(int i)
{
    return s_confetti_delay[LV_CLAMP(0, i, CONFETTI - 1)];
}

lv_obj_t *ui_debug_confetti(int i)
{
    return u.confetti[LV_CLAMP(0, i, CONFETTI - 1)];
}

void ui_debug_set_admin_page(bool on)
{
    u.p.admin_page = on;
}

bool ui_debug_kids_is_open(void)
{
    return ui_kids_is_open();
}

bool ui_debug_parents_is_open(void)
{
    return ui_parents_is_open();
}

void ui_debug_close_parents(void)
{
    ui_parents_close();
    lv_obj_set_hidden(u.root, false);
}

bool ui_debug_root_hidden(void)
{
    return lv_obj_is_hidden(u.root);
}

void ui_debug_open_parents(void)
{
    parents_open();
}

void ui_debug_react_stroke(void)
{
    pet_gesture(UI_REACT_STROKE, UI_SOUND_HAPPY);
}

void ui_debug_start_timer(int seconds)
{
    parents_timer(0);
    u.timer_end_utc = now_utc() + seconds;
    timer_hud(now_utc());
}

bool ui_debug_timer_ringing(void)
{
    return u.alarm;
}

void ui_debug_reset_birthday(void)
{
    u.birthday_said = 0;
    tick_cb(NULL);
}

bool ui_debug_gift_wiggling(void)
{
    return ui_kuboli_gift_wiggling();
}

void ui_debug_next_greeting(int variant)
{
    ui_kuboli_debug_next_greeting(variant);
}

void ui_debug_react(int which)
{
    ui_kuboli_react(which == UI_DEBUG_REACT_GREET ? greet_react() : UI_REACT_YAWN);
}

bool ui_debug_growing(void)
{
    return ui_kuboli_growing();
}

lv_obj_t *ui_debug_need_bar(void)
{
    return u.hud;
}

lv_obj_t *ui_debug_star_button(void)
{
    return u.star_btn;
}

void ui_debug_charge(lv_obj_t **hud, lv_obj_t **fill, lv_obj_t **label, lv_obj_t **bolt)
{
    *hud = u.charge_hud;
    *fill = u.charge_fill;
    *label = u.charge_label;
    *bolt = u.charge_bolt;
}

uint8_t ui_debug_halo_opa(void)
{
    return ui_kuboli_debug_halo_opa();
}
