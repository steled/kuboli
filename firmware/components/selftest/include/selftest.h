#ifndef SELFTEST_H
#define SELFTEST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Board self-test (ADR 0019 step 9, user 2026-11-01): the judgement of what the board
 * measured, hardware independent and tested on the host. The firmware collects the values
 * (developer build, USB command SELFTEST) and prints one line per check. */

typedef enum { ST_PASS = 0, ST_FAIL, ST_SKIP } st_result_t;

#define ST_DETAIL 72

typedef struct {
    const char *name;
    st_result_t result;
    char detail[ST_DETAIL]; /* what was measured, and why it failed */
} st_item_t;

/* A driver's start-up result (0 = ESP_OK); err_name for the detail. */
st_item_t st_init(const char *name, int err, const char *err_name);
/* I2C: the scan now decides; a device missing only at boot (the touch chip still in deep sleep
 * after a reset) is noted in the detail */
st_item_t st_i2c(int boot_err, const char *boot_name, int now_err, const char *now_name);
/* Lying still: gravity 850..1150 mg, the chip's temperature -10..70 C. */
st_item_t st_imu(int err, int16_t x_mg, int16_t y_mg, int16_t z_mg, float temp_c);
/* The clock runs (two reads ~1.5 s apart differ by 1..2 s), its oscillator never stopped, and
 * the date is not before 2026. */
st_item_t st_rtc(int err, bool valid, int year, int advanced_s);
/* The battery: present, 3300..4250 mV (charged to 4.1 V at most); without one only on USB. */
st_item_t st_battery(int err, bool present, bool vbus, uint16_t vbat_mv);
/* No key is held (a stuck key would look like a press). pressed: bit per key. */
st_item_t st_keys(uint32_t pressed, int keys);
/* 8 MB PSRAM. */
st_item_t st_psram(size_t bytes);
/* The partitions of ADR 0021: bit per expected one (nvs, otadata, ota_0, save, coredump, ota_1). */
#define ST_PARTITIONS 6
st_item_t st_partitions(uint32_t found);
/* No display transfer timed out since start. */
st_item_t st_display(uint32_t flush_timeouts);
/* The TF card: mounted, or not inserted (skipped: it is optional). */
st_item_t st_sd(int err, bool not_inserted);

/* The summary line's counts. */
int st_failed(const st_item_t *items, size_t n);

#endif
