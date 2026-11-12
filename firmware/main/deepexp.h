#ifndef DEEPEXP_H
#define DEEPEXP_H

#include "esp_err.h"

/* Real deep sleep experiment (issue #26, developer builds; deepexp.c). */
#include <stdint.h>

/* USB command DEEPEXP [s]: a line every s seconds (0: 30 min); ESP_ERR_INVALID_STATE unless dark */
esp_err_t deepexp_start(uint32_t period_s);
void deepexp_boot(void); /* early in app_main: a timer wake logs and sleeps again */

#endif
