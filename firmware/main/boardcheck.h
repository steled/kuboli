#ifndef BOARDCHECK_H
#define BOARDCHECK_H

#include "esp_err.h"

/* Board self-test (ADR 0019 step 9, user 2026-11-01): the drivers' start-up results, noted by
 * app_main(), and the check itself (developer build, USB command SELFTEST). Prints one line per
 * check, "SELFTEST <name> PASS|FAIL|SKIP <detail>", then "SELFTEST DONE <n> failed". */
typedef struct {
    esp_err_t i2c, imu, audio, display, touch;
} boardcheck_boot_t;

extern boardcheck_boot_t g_boardcheck_boot;

/* Blocks for about 2 s (the clock must tick); run it outside the LVGL task. */
void boardcheck_run(void);

#endif
