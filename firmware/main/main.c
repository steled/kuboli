#include <string.h>

#include "board_i2c.h"
#include "board_keys.h"
#include "board_pmu.h"
#include "board_rtc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pet_core.h"
#include "storage.h"

static const char *TAG = "kuboli";

/* Build time (__DATE__/__TIME__, the build container runs in UTC) as a fallback for an
 * RTC that lost power. Phase 4 diagnostics only; a real time source follows later. */
static board_rtc_time_t build_time(void)
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char *d = __DATE__, *tm = __TIME__; /* "Mmm dd yyyy", "hh:mm:ss" */
    char mon[4] = {d[0], d[1], d[2], 0};
    board_rtc_time_t t = {
        .year = (uint16_t)((d[7] - '0') * 1000 + (d[8] - '0') * 100 + (d[9] - '0') * 10 +
                           (d[10] - '0')),
        .month = (uint8_t)((strstr(months, mon) - months) / 3 + 1),
        .day = (uint8_t)((d[4] == ' ' ? 0 : d[4] - '0') * 10 + (d[5] - '0')),
        .hour = (uint8_t)((tm[0] - '0') * 10 + (tm[1] - '0')),
        .minute = (uint8_t)((tm[3] - '0') * 10 + (tm[4] - '0')),
        .second = (uint8_t)((tm[6] - '0') * 10 + (tm[7] - '0')),
    };
    /* Sakamoto's day-of-week algorithm, 0 = Sunday */
    static const int k[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = t.year - (t.month < 3);
    t.weekday = (uint8_t)((y + y / 4 - y / 100 + y / 400 + k[t.month - 1] + t.day) % 7);
    return t;
}

void app_main(void)
{
    ESP_LOGI(TAG, "Hello Board: Kuboli firmware starting");
    ESP_LOGI(TAG, "pet_core api %d, storage crc32(\"123456789\")=0x%08x",
             (int)pet_core_api_version(), (unsigned)storage_crc32((const uint8_t *)"123456789", 9));

    esp_err_t err = board_i2c_init();
    if (err == ESP_OK) {
        err = board_i2c_check();
    }
    ESP_LOGI(TAG, "i2c check: %s", esp_err_to_name(err));
    ESP_ERROR_CHECK(board_pmu_init());
    board_pmu_power_info_t pi;
    if (board_pmu_power_info(&pi) == ESP_OK) {
        ESP_LOGI(TAG, "pmu power: on_src=0x%02x off_src=0x%02x on=%u ms off=%u ms irq=%u ms",
                 pi.pwron_src, pi.pwroff_src, pi.on_level_ms, pi.off_level_ms, pi.irq_level_ms);
    }
    ESP_ERROR_CHECK(board_keys_init());
    ESP_ERROR_CHECK(board_rtc_init());

    board_rtc_time_t now;
    bool valid = false;
    err = board_rtc_get(&now, &valid);
    if (err == ESP_OK && (!valid || !board_rtc_plausible(&now, 2026))) {
        ESP_LOGW(TAG, "rtc invalid (os flag %d), setting build time", !valid);
        board_rtc_time_t bt = build_time();
        err = board_rtc_set(&bt);
    }
    ESP_LOGI(TAG, "rtc init: %s", esp_err_to_name(err));

    /* Phase 4 diagnostics on the console until the display diagnostic screen exists. */
    for (;;) {
        board_pmu_status_t pmu;
        err = board_pmu_read(&pmu);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "pmu: vbus=%d bat=%d %u mV %u%% dir=%s chg=%s", pmu.vbus_good,
                     pmu.battery_present, pmu.vbat_mv, pmu.battery_pct,
                     board_pmu_dir_name(pmu.direction), board_pmu_charge_name(pmu.charge));
        } else {
            ESP_LOGW(TAG, "pmu read failed: %s", esp_err_to_name(err));
        }
        if (board_rtc_get(&now, &valid) == ESP_OK) {
            ESP_LOGI(TAG, "rtc: %04u-%02u-%02u %02u:%02u:%02u UTC wd=%u valid=%d plausible=%d",
                     now.year, now.month, now.day, now.hour, now.minute, now.second, now.weekday,
                     valid, board_rtc_plausible(&now, 2026));
        }
        ESP_LOGI(TAG, "keys: BOOT=%d PWR=%d KEY3=%d", board_key_pressed(BOARD_KEY_BOOT),
                 board_key_pressed(BOARD_KEY_PWR), board_key_pressed(BOARD_KEY_3));
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
