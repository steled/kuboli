#ifndef BOARD_TOUCH_H
#define BOARD_TOUCH_H

#include "esp_err.h"
#include "lvgl.h"

/* CST9220 touch controller (driver esp_lcd_touch_cst9217, ADR 0013) as LVGL pointer input.
 * Requires board_i2c_init() and board_display_init(). */
esp_err_t board_touch_init(lv_display_t *disp, lv_indev_t **out);
/* Sleep (phase 8): the controller stops scanning and touches no longer wake anything; waking
 * is a hardware reset. Commands from SensorLib TouchDrvCST92xx::sleep()/wakeup() (Waveshare
 * repo, docs/hardware.md); there is no datasheet for the CST9220. Call with the display (LVGL)
 * lock held: the LVGL input device is switched off while asleep. */
esp_err_t board_touch_sleep(bool sleep);

#endif
