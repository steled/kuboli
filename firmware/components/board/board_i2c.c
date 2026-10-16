#include "board_i2c.h"

#include <stdbool.h>

#include "board_pins.h"
#include "esp_log.h"

#define PROBE_TIMEOUT_MS 20

static const char *TAG = "board_i2c";
static i2c_master_bus_handle_t s_bus;

static const struct {
    uint8_t addr;
    const char *name;
} k_expected[] = {
    {BOARD_I2C_ADDR_ES8311, "ES8311"}, {BOARD_I2C_ADDR_AXP2101, "AXP2101"},
    {BOARD_I2C_ADDR_ES7210, "ES7210"}, {BOARD_I2C_ADDR_PCF85063, "PCF85063"},
    {BOARD_I2C_ADDR_TOUCH, "CST9220"}, {BOARD_I2C_ADDR_QMI8658, "QMI8658"},
};

esp_err_t board_i2c_init(void)
{
    if (s_bus) {
        return ESP_OK;
    }
    const i2c_master_bus_config_t cfg = {
        .i2c_port = -1,
        .sda_io_num = BOARD_I2C_SDA,
        .scl_io_num = BOARD_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false, /* external pull-ups on the board */
    };
    return i2c_new_master_bus(&cfg, &s_bus);
}

i2c_master_bus_handle_t board_i2c_bus(void)
{
    return s_bus;
}

size_t board_i2c_scan(uint8_t *found, size_t max)
{
    size_t n = 0;
    if (!s_bus) {
        return 0;
    }
    for (uint8_t addr = 0x08; addr < 0x78; addr++) {
        if (i2c_master_probe(s_bus, addr, PROBE_TIMEOUT_MS) == ESP_OK) {
            if (n < max) {
                found[n] = addr;
            }
            n++;
        }
    }
    return n;
}

static const char *expected_name(uint8_t addr)
{
    for (size_t i = 0; i < sizeof(k_expected) / sizeof(k_expected[0]); i++) {
        if (k_expected[i].addr == addr) {
            return k_expected[i].name;
        }
    }
    return NULL;
}

esp_err_t board_i2c_check(void)
{
    uint8_t found[112];
    size_t n = board_i2c_scan(found, sizeof(found));
    ESP_LOGI(TAG, "scan (SDA %d, SCL %d): %u device(s)", BOARD_I2C_SDA, BOARD_I2C_SCL, (unsigned)n);
    for (size_t i = 0; i < n && i < sizeof(found); i++) {
        const char *name = expected_name(found[i]);
        ESP_LOGI(TAG, "  0x%02x %s", found[i], name ? name : "(unexpected)");
    }
    esp_err_t rc = ESP_OK;
    for (size_t e = 0; e < sizeof(k_expected) / sizeof(k_expected[0]); e++) {
        bool seen = false;
        for (size_t i = 0; i < n && i < sizeof(found); i++) {
            seen = seen || found[i] == k_expected[e].addr;
        }
        if (!seen) {
            ESP_LOGW(TAG, "  missing 0x%02x %s", k_expected[e].addr, k_expected[e].name);
            rc = ESP_ERR_NOT_FOUND;
        }
    }
    return rc;
}
