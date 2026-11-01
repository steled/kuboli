#ifndef INJECT_H
#define INJECT_H

#include <stdbool.h>
#include <stdint.h>

#include "board_imu.h"

/* Board self-test (ADR 0019 step 9, developer build): position and keys given over USB for a
 * while, as if the board were held so or a key pressed. The input task asks here first. */
void inject_tilt(int16_t x_mg, int16_t y_mg, int16_t z_mg, uint32_t ms);
/* A finger on the screen at x, y (pixels) until released (x, y then ignored: lifted in place). Its
 * own LVGL pointer, created at the first touch (the real touch reads only on the controller's
 * interrupt); takes the display lock, so not from the LVGL task. */
void inject_touch(bool pressed, int16_t x, int16_t y);
void inject_key(int key, uint32_t ms);
/* Replaces the sample while a position is given; true if it did. */
bool inject_imu(board_imu_sample_t *s);
bool inject_key_pressed(int key);

#endif
