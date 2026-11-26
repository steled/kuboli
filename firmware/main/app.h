#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>

#include "board_imu.h"
#include "board_keys.h"
#include "ui.h"

/* Shared between main.c (input task) and diag.c. Written by the input task only; torn reads
 * are acceptable for display purposes. */
extern volatile uint32_t g_shakes;
extern volatile uint32_t g_key_presses[BOARD_KEY_COUNT];
extern volatile uint32_t g_max_dev_mg;
extern board_imu_sample_t g_imu;

/* Queues a UI sound for the sound task, as the UI does (developer commands). */
void app_sound(ui_sound_t s);

/* Diagnostic mode (phase 4 screen); never returns. */
void diag_run(bool touch_ok);

#endif
