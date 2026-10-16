#include "board_i2c.h"
#include "board_keys.h"
#include "board_pmu.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pet_core.h"
#include "storage.h"

static const char *TAG = "kuboli";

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
    ESP_ERROR_CHECK(board_keys_init());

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
        ESP_LOGI(TAG, "keys: BOOT=%d PWR=%d KEY3=%d", board_key_pressed(BOARD_KEY_BOOT),
                 board_key_pressed(BOARD_KEY_PWR), board_key_pressed(BOARD_KEY_3));
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
