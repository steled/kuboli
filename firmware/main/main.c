#include "board_i2c.h"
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
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
