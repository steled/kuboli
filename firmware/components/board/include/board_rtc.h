#ifndef BOARD_RTC_H
#define BOARD_RTC_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/* PCF85063A real-time clock, kept in UTC, 24-hour mode.
 * Register map: NXP PCF85063A data sheet Rev. 7 (2018-03-30), section 8. */

typedef struct {
    uint16_t year; /* 2000..2099 */
    uint8_t month; /* 1..12 */
    uint8_t day;   /* 1..31 */
    uint8_t hour;  /* 0..23 */
    uint8_t minute;
    uint8_t second;
    uint8_t weekday; /* 0..6, 0 = Sunday */
} board_rtc_time_t;

/* Registers the RTC on the shared I2C bus (requires board_i2c_init()). */
esp_err_t board_rtc_init(void);

/* Reads the time in one access. *valid is false if the oscillator-stop flag is set,
 * i.e. the clock lost power or never ran since it was last set. */
esp_err_t board_rtc_get(board_rtc_time_t *t, bool *valid);

/* Sets the time in one access and clears the oscillator-stop flag. */
esp_err_t board_rtc_set(const board_rtc_time_t *t);

/* Basic plausibility of a decoded time (ranges, year >= min_year). */
bool board_rtc_plausible(const board_rtc_time_t *t, uint16_t min_year);

#endif
