#include "boardcheck.h"

#include <stdbool.h>

#include "board_display.h"
#include "board_i2c.h"
#include "board_imu.h"
#include "board_keys.h"
#include "board_pmu.h"
#include "board_rtc.h"
#include "board_sd.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "esp_psram.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "selftest.h"
#include "timeutil.h"

static const char *TAG = "selftest";

boardcheck_boot_t g_boardcheck_boot;

static int64_t rtc_utc(board_rtc_time_t *t, bool *valid, esp_err_t *err)
{
    *err = board_rtc_get(t, valid);
    const timeutil_civil_t c = {.year = t->year,
                                .month = t->month,
                                .day = t->day,
                                .hour = t->hour,
                                .minute = t->minute,
                                .second = t->second};
    return timeutil_to_utc(&c);
}

void boardcheck_run(void)
{
    const boardcheck_boot_t *b = &g_boardcheck_boot;
    static st_item_t
        it[16]; /* static: 1.4 KB overflowed the USB task's stack (board, 2026-11-01) */
    size_t n = 0;
    const esp_err_t i2c_now = board_i2c_check(); /* the touch chip woke since the boot scan */
    it[n++] = st_i2c(b->i2c, esp_err_to_name(b->i2c), i2c_now, esp_err_to_name(i2c_now));
    it[n++] = st_init("display start", b->display, esp_err_to_name(b->display));
    it[n++] = st_display(board_display_flush_timeouts());
    it[n++] = st_init("touch", b->touch, esp_err_to_name(b->touch));
    it[n++] = st_init("audio", b->audio, esp_err_to_name(b->audio));

    board_imu_sample_t s = {0};
    const esp_err_t ierr = b->imu == ESP_OK ? board_imu_read(&s) : b->imu;
    it[n++] = st_imu(ierr, s.x_mg, s.y_mg, s.z_mg, s.temp_c);

    board_rtc_time_t t0, t1;
    bool v0 = false, v1 = false;
    esp_err_t e0, e1;
    const int64_t u0 = rtc_utc(&t0, &v0, &e0);
    vTaskDelay(pdMS_TO_TICKS(1500));
    const int64_t u1 = rtc_utc(&t1, &v1, &e1);
    it[n++] = st_rtc(e0 != ESP_OK ? e0 : e1, v0 && v1, t1.year, (int)(u1 - u0));

    board_pmu_status_t p = {0};
    const esp_err_t perr = board_pmu_read(&p);
    it[n++] = st_battery(perr, p.battery_present, p.vbus_good, p.vbat_mv);

    uint32_t pressed = 0;
    for (int k = 0; k < BOARD_KEY_COUNT; k++) {
        pressed |= (uint32_t)board_key_pressed((board_key_t)k) << k;
    }
    it[n++] = st_keys(pressed, BOARD_KEY_COUNT);
    it[n++] = st_psram(esp_psram_get_size());

    static const char *const k_part[ST_PARTITIONS] = {"nvs",  "otadata",  "ota_0",
                                                      "save", "coredump", "ota_1"};
    uint32_t found = 0;
    for (int i = 0; i < ST_PARTITIONS; i++) {
        found |= (uint32_t)(esp_partition_find_first(ESP_PARTITION_TYPE_ANY,
                                                     ESP_PARTITION_SUBTYPE_ANY, k_part[i]) != NULL)
                 << i;
    }
    it[n++] = st_partitions(found);

    const esp_err_t serr = board_sd_mount(NULL);
    /* no card: the SD host gets no answer (timeout) or none it understands */
    const bool absent =
        serr == ESP_ERR_TIMEOUT || serr == ESP_ERR_NOT_FOUND || serr == ESP_ERR_INVALID_RESPONSE;
    it[n++] = st_sd(serr, absent);

    static const char *const k_res[] = {"PASS", "FAIL", "SKIP"};
    for (size_t i = 0; i < n; i++) {
        ESP_LOGI(TAG, "SELFTEST %s %s %s", it[i].name, k_res[it[i].result], it[i].detail);
    }
    ESP_LOGI(TAG, "SELFTEST DONE %d failed", st_failed(it, n));
}
