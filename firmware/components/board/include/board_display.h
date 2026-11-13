#ifndef BOARD_DISPLAY_H
#define BOARD_DISPLAY_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "lvgl.h"

/* CO5300 AMOLED (480x480, QSPI) with LVGL via esp_lvgl_port (ADR 0013). */

/* Initializes panel, LVGL and the LVGL task. Returns the LVGL display. */
esp_err_t board_display_init(lv_display_t **out);
/* Before board_display_init(): the panel stays dark until board_display_set_on(true). That
 * lights it only after the next picture LVGL draws (no white or old picture first). */
void board_display_start_dark(bool dark);

/* LVGL is not thread-safe: wrap every LVGL call outside the LVGL task in lock/unlock.
 * timeout_ms = 0 waits forever. Returns false on timeout. */
bool board_display_lock(uint32_t timeout_ms);
void board_display_unlock(void);

/* Panel on/off (DCS display on/off; the AMOLED shows black and draws less power when off). */
esp_err_t board_display_set_on(bool on);
/* While off: deep standby of the panel (phase 8, long darkness). The next
 * board_display_set_on(true) resets and re-initialises it (~1.4 s instead of 117 ms). */
esp_err_t board_display_deep_sleep(void);
/* Transfers to the panel whose end never came; LVGL waited 500 ms and went on (diagnosis). */
uint32_t board_display_flush_timeouts(void);
/* Stops (true) or resumes the LVGL tick and timers. Touch input is interrupt driven and still
 * reaches LVGL while paused. */
void board_display_pause(bool pause);

/* Panel brightness 0..255 (DCS command 0x51; the board has no backlight GPIO). */
esp_err_t board_display_set_brightness(uint8_t level);

#endif
