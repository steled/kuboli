#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lvgl.h"
#include "pet_core.h"

/* Kuboli user interface (ADR 0016). Depends only on LVGL and pet_core, so the same code runs on
 * the board and in the PC simulator. The platform plugs in through ui_platform_t. */

typedef enum {
    UI_SOUND_OK = 0, /* action accepted */
    UI_SOUND_NO,     /* action declined (full, too tired, night) */
    UI_SOUND_HAPPY,  /* stroked, comforted */
    UI_SOUND_GIGGLE, /* tickled */
    UI_SOUND_CALL,   /* soft call when a need runs low (at most every 2 h, never at night) */
    UI_SOUND_SAD,    /* tired and a bit sad: needs a break from playing */
    UI_SOUND_ALARM,  /* the parents' timer ran out (also during night rest) */
    UI_SOUND_STAR,   /* a reward star appears or lands in the top bar */
    UI_SOUND_WARN,   /* a clearer call: sad for long, the star at risk (2026-11-15) */
    /* the silly mode's recordings (ADR 0027), in the order of sounds.h; also during night rest */
    UI_SOUND_SILLY_TONGUE,
    UI_SOUND_SILLY_PIRATE,
    UI_SOUND_SILLY_CROSS,
    UI_SOUND_SILLY_SNEEZE,
    UI_SOUND_SILLY_CLOWN,
    UI_SOUND_SILLY_FLIP,
    UI_SOUND_SILLY_BURP,
    UI_SOUND_SILLY_FART,
    UI_SOUND_COUNT
} ui_sound_t;

/* Firmware update from the TF card (ADR 0021): one file on the card as the platform checked it */
typedef struct {
    char name[13];    /* 8.3 file name */
    char version[33]; /* its version, "" if it has none */
    uint8_t result;   /* fwu_result_t: FWU_OK (0) fits */
} ui_update_file_t;
#define UI_UPDATE_FILES 5 /* listed at most */

/* Parents' settings (ADR 0016), saved with the game (ADR 0018). */
typedef struct {
    bool auto_dst;            /* Central European time with automatic summer time */
    int16_t fixed_offset_min; /* used when auto_dst is off */
    uint16_t night_start_min; /* local minutes since midnight */
    uint16_t night_end_min;
    uint8_t volume; /* 0 (mute) .. 100 */
    bool pin_on;    /* the parents' menu asks for the PIN (user, 2026-10-21; off by default) */
    uint16_t pin;   /* 0 .. 9999 */
    uint8_t lang;   /* txt_lang_t: 0 German, 1 English (user, 2026-11-05) */
} ui_settings_t;

#define UI_SETTINGS_DEFAULT                                                                        \
    {.auto_dst = true,                                                                             \
     .fixed_offset_min = 60,                                                                       \
     .night_start_min = 19 * 60 + 30,                                                              \
     .night_end_min = 7 * 60,                                                                      \
     .volume = 60,                                                                                 \
     .pin_on = false,                                                                              \
     .pin = 0,                                                                                     \
     .lang = 0}

typedef struct {
    void *ctx;
    int64_t (*now_utc)(void *ctx);                          /* required */
    void (*set_brightness)(void *ctx, uint8_t level);       /* 0..255, optional */
    void (*set_display_on)(void *ctx, bool on);             /* panel power, optional (phase 8) */
    void (*play_sound)(void *ctx, ui_sound_t sound);        /* optional */
    void (*state_changed)(void *ctx, const pet_state_t *s); /* persistence hook (phase 7) */
    void (*set_utc)(void *ctx, int64_t utc);                /* set the clock (parents' menu) */
    void (*settings_changed)(void *ctx, const ui_settings_t *s); /* persistence (phase 7) */
    /* the admin page behind 5 taps on the title: only in a developer build (user, 2026-11-06:
     * its +1 star, +1 day are cheats a child could reach without a PIN) */
    bool admin_page;
    void (*diag_info)(void *ctx, char *buf, size_t len); /* admin page: firmware, battery ... */
    void (*set_volume)(void *ctx, uint8_t volume);       /* 0 (mute) .. 100 */
    void (*toggle_power_log)(void *ctx);  /* admin page: battery log on the TF card (phase 8) */
    void (*toggle_power_save)(void *ctx); /* admin page: sleep and clock scaling on/off */
    void (*trace)(void *ctx, const char *event); /* optional: UI events for the log and tests */
    /* the screen shows a still picture (night light): drawing may pause and the chip may sleep
     * while the panel stays lit; ui_background_tick() then keeps the UI going (optional) */
    void (*set_still)(void *ctx, bool still);
    /* firmware update (ADR 0021, optional): the running version; the last result for the
     * parents (NULL: none); the files on the card (-1: no card). update_prepare() copies a file
     * into the free app slot in the background, update_progress() tells how far (0..99, 100
     * done or nothing copied yet, -1 the last copy failed: the reason in update_result).
     * update_keep() remembers the copied version for tonight across restarts (NULL forgets it),
     * update_tonight() reports it (NULL: none). update_switch() boots the copied firmware: inputs
     * off, quiet restart. */
    const char *(*firmware_version)(void *ctx);
    const char *(*update_result)(void *ctx);
    int (*update_files)(void *ctx, ui_update_file_t *out, int max);
    void (*update_prepare)(void *ctx, const char *name);
    int (*update_progress)(void *ctx);
    void (*update_keep)(void *ctx, const char *version);
    const char *(*update_tonight)(void *ctx);
    void (*update_switch)(void *ctx);
} ui_platform_t;

#define UI_SCREEN_TIMEOUT_MS 30000
/* a running game keeps the screen on; without input for this long it ends (ADR 0020) */
#define UI_GAME_IDLE_MS 120000
#define UI_SCREEN_TIMEOUT_ASLEEP_MS 10000 /* while Kuboli sleeps */
#define UI_BRIGHTNESS_DAY 255
#define UI_BRIGHTNESS_NIGHT 51 /* 20 % during night rest */
/* night light levels (user, 2026-10-24): dim, medium, bright; at most about half (burn-in, power)
 */
#define UI_NIGHTLIGHT_DIM 10
#define UI_NIGHTLIGHT_MEDIUM 45 /* board test 2026-10-24: the brightest was a little dark at 80 */
#define UI_NIGHTLIGHT_BRIGHT 140
#define UI_NIGHTLIGHT_MIN 30 /* on for so long, the last 2 of them fading out */

/* Builds the main screen on the default display. settings == NULL uses UI_SETTINGS_DEFAULT,
 * initial == NULL starts a new pet. */
void ui_init(const ui_platform_t *platform, const ui_settings_t *settings,
             const pet_state_t *initial);

/* Inputs from the platform. A key press (ui_input_activity) always wakes the screen; shaking
 * and touch wake it only while Kuboli is awake. */
void ui_input_shake(bool hard);
/* The device was picked up after lying still: wakes the screen and Kuboli greets (only awake). */
typedef enum {
    UI_PICKUP_GREETED = 0,
    UI_PICKUP_NOT_READY,
    UI_PICKUP_ASLEEP,    /* a sleeping Kuboli is woken by a key only */
    UI_PICKUP_SCREEN_ON, /* already on: no greeting while playing */
    UI_PICKUP_BUSY,      /* unused since 2026-10-22 (upside down never counts while dark) */
} ui_pickup_t;
ui_pickup_t ui_input_pickup(void);
/* Accelerometer sample (board axes, mg) for "eyes follow the tilt"; call at ~10 Hz. */
void ui_input_tilt(int16_t x_mg, int16_t y_mg, int16_t z_mg);
void ui_input_activity(void);
/* The night light key (KEY3, the right key seen from the front; user, 2026-10-24): in the
 * night rest it steps off -> dim -> medium -> bright -> off (moon and stars, a still picture);
 * by day it wakes the screen like any key. */
void ui_input_nightlight_key(void);
uint8_t ui_nightlight_level(void);           /* 0 = off, 1..3 */
lv_point_t ui_nightlight_debug_offset(void); /* simulator checks: the picture's pixel shift */
int ui_nightlight_debug_moon(void);          /* simulator checks: the moon left, 1000 = full */
/* power measurement (firmware measure.c): the night light at a level 0..3, also by day */
void ui_debug_nightlight(uint8_t level);
int ui_nightlight_debug_stars(lv_point_t *out, int max); /* the shown stars' centres */
lv_point_t ui_nightlight_debug_moon_at(void);            /* the moon's centre in the picture */
#define UI_NIGHTLIGHT_MOON_R 66                          /* the moon's radius, px */
#define UI_NIGHTLIGHT_STARS 40      /* stars on the sky (user, 2026-10-24: a few more) */
#define UI_NIGHTLIGHT_STAR_CHANGE 4 /* stars that go and come per change */

/* Screen power: off after UI_SCREEN_TIMEOUT_MS (UI_SCREEN_TIMEOUT_ASLEEP_MS while Kuboli
 * sleeps) without input; the waking touch itself triggers no action. */
void ui_set_screen_on(bool on);
/* The game tick for a paused LVGL (screen off, phase 8): call every few seconds under the
 * display lock. */
void ui_background_tick(void);
/* true while the parents' timer runs or rings: the background tick should be frequent */
bool ui_timer_active(void);
bool ui_screen_is_on(void);
/* What is open (board self-test, ADR 0019 step 9): "home", "parents", "pin", "kids", "game"
 * or "nightlight". */
const char *ui_view(void);
/* the buttons are shown; hidden, a tap only shows them again */
bool ui_controls_shown(void);
/* How long the screen must be dark before panel and touch go to deep sleep (waking then takes
 * about 1.4 s): 30 min by day, 2 min in the night rest (user, 2026-10-29). */
#define UI_DEEP_AFTER_DAY_MS (30u * 60 * 1000)
#define UI_DEEP_AFTER_NIGHT_MS (2u * 60 * 1000)
uint32_t ui_deep_sleep_after_ms(void);
/* The ESP32's real deep sleep (ADR 0025): allowed by the UI only in the night rest with a dark
 * screen, on battery (known), with no parents' timer or alarm, nothing open and no update that
 * can still be installed tonight. The board adds its own conditions (the app confirmed). */
bool ui_night_deep_sleep_ok(void);
/* Board tests (USB command WARN 1..5): the star warning of that level at once. */
void ui_test_star_warning(int level);
/* The silly mode (ADR 0027, on trial): a distraction during a tantrum. The parents start and end
 * it with BOOT and KEY3 held about 2 s (the platform calls ui_input_silly_keys()); shaking or a
 * tap anywhere shows the next silly face with its sound, also in the night rest. It ends by
 * itself after UI_SILLY_IDLE_MS without shaking or tapping; in the night rest the screen goes
 * dark and Kuboli sleeps on. The pet is not touched. */
#define UI_SILLY_IDLE_MS 120000
#define UI_SILLY_GAP_MS 1500 /* a new face at most this often: the last one's sound has played */
#define UI_SILLY_FACES 8     /* tongue, pirate, cross-eyed, sneeze, clown, headstand, burp, fart */
void ui_input_silly_keys(void);
bool ui_silly_on(void);
int ui_silly_debug_face(void);      /* the face shown, -1 none yet */
void ui_silly_debug_show(int face); /* simulator checks: this face now (every look) */
/* Seconds until the night rest ends in local time (summer time included), 0 by day. */
int64_t ui_night_left_s(void);

/* Battery state from the platform (phase 8); call when it changes. Kuboli says when it needs
 * power, thanks for the cable and says when the cable may come off. */
typedef struct {
    uint8_t pct; /* fuel gauge 0..100 */
    bool usb;    /* power supply connected */
    bool full;   /* charging finished */
} ui_battery_t;
void ui_set_battery(const ui_battery_t *b);
const ui_battery_t *ui_battery(void); /* NULL until the platform reported it */

const pet_state_t *ui_pet_state(void);
/* Forgotten PIN (USB command PIN OFF from a PC, docs/power.md): switches the PIN off and saves.
 * Call under the display lock. */
void ui_pin_reset(void);

/* Simulator/test hooks: replace the pet state, or trigger an action as if a button was used. */
void ui_debug_set_state(const pet_state_t *s);
void ui_debug_action(pet_action_t a);
void ui_debug_blink(bool on);
void ui_debug_open_parents(void);
bool ui_debug_parents_is_open(void);
bool ui_debug_root_hidden(void); /* the main screen is hidden behind a menu */
void ui_debug_close_parents(void);
void ui_debug_react_stroke(void);
#define UI_DEBUG_REACT_YAWN 0
#define UI_DEBUG_REACT_GREET 1
void ui_debug_react(int which);
/* the variant of the next greeting (0..4, see ui_kuboli_debug_next_greeting) */
void ui_debug_next_greeting(int variant);
/* true while the waiting gift box wiggles (scenes catch that moment) */
bool ui_debug_gift_wiggling(void);
/* forget that today's birthday note was shown (scenes show it twice) */
void ui_debug_reset_birthday(void);
/* start the parents' timer for the given seconds; is its alarm ringing? */
bool ui_debug_kids_is_open(void);
/* simulator tests: confetti pieces falling now */
int ui_debug_confetti_shown(void);
lv_obj_t *ui_debug_confetti(int i);
int32_t ui_debug_confetti_delay(int i); /* its start delay in the last burst, ms */
/* simulator tests: a release build without the admin page */
void ui_debug_set_admin_page(bool on);
bool ui_debug_growing(void);     /* the birthday cake waits for a tap */
uint8_t ui_debug_halo_opa(void); /* the glow behind Kuboli (38 normally) */
/* the need bar (symbols and bars) */
lv_obj_t *ui_debug_need_bar(void);
/* the star counter at the top */
lv_obj_t *ui_debug_star_button(void);
/* the charging indicator (user, 2026-11-03): its box, the fill, the percent, the bolt */
void ui_debug_charge(lv_obj_t **hud, lv_obj_t **fill, lv_obj_t **label, lv_obj_t **bolt);
void ui_debug_start_timer(int seconds);
bool ui_debug_timer_ringing(void);

#endif
