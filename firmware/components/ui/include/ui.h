#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"
#include "pet_core.h"

/* Kuboli user interface (ADR 0016). Depends only on LVGL and pet_core, so the same code runs on
 * the board and in the PC simulator. The platform plugs in through ui_platform_t. */

typedef enum {
    UI_SOUND_OK = 0, /* action accepted */
    UI_SOUND_NO,     /* action declined (full, too tired, night) */
    UI_SOUND_HAPPY,  /* stroked, comforted */
    UI_SOUND_COUNT
} ui_sound_t;

typedef struct {
    void *ctx;
    int64_t (*now_utc)(void *ctx);                          /* required */
    void (*set_brightness)(void *ctx, uint8_t level);       /* 0..255, optional */
    void (*set_display_on)(void *ctx, bool on);             /* panel power, optional (phase 8) */
    void (*play_sound)(void *ctx, ui_sound_t sound);        /* optional */
    void (*state_changed)(void *ctx, const pet_state_t *s); /* persistence hook (phase 7) */
    int16_t (*utc_offset_min)(void *ctx, int64_t utc);      /* local time offset, e.g. CET/CEST;
                                                                optional, else cfg's fixed value */
} ui_platform_t;

#define UI_SCREEN_TIMEOUT_MS 30000
#define UI_SCREEN_TIMEOUT_ASLEEP_MS 10000 /* while Kuboli sleeps */
#define UI_BRIGHTNESS_DAY 255
#define UI_BRIGHTNESS_NIGHT 51 /* 20 % during night rest */

/* Builds the main screen on the default display. initial == NULL starts a new pet. */
void ui_init(const ui_platform_t *platform, const pet_config_t *cfg, const pet_state_t *initial);

/* Inputs from the platform. A key press (ui_input_activity) always wakes the screen; shaking
 * and touch wake it only while Kuboli is awake. */
void ui_input_shake(bool hard);
void ui_input_activity(void);

/* Screen power: off after UI_SCREEN_TIMEOUT_MS (UI_SCREEN_TIMEOUT_ASLEEP_MS while Kuboli
 * sleeps) without input; the waking touch itself triggers no action. */
void ui_set_screen_on(bool on);
bool ui_screen_is_on(void);

const pet_state_t *ui_pet_state(void);

/* Simulator/test hooks: replace the pet state, or trigger an action as if a button was used. */
void ui_debug_set_state(const pet_state_t *s);
void ui_debug_action(pet_action_t a);
void ui_debug_blink(bool on);

#endif
