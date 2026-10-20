#include "board_touch.h"

#include "board_i2c.h"
#include "board_pins.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_touch_cst9217.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define I2C_FREQ_HZ 400000

/* Touch orientation matching the display orientation in board_display.c (keys on top),
 * determined on the board, see docs/hardware.md. */
#define TOUCH_SWAP_XY true
#define TOUCH_MIRROR_X false
#define TOUCH_MIRROR_Y true
#define CMD_MODE 0x01  /* 0xD101: command (debug info) mode */
#define CMD_SLEEP 0x05 /* 0xD105: sleep */

static esp_lcd_panel_io_handle_t s_io;
static lv_indev_t *s_indev;
static bool s_asleep;

esp_err_t board_touch_init(lv_display_t *disp, lv_indev_t **out)
{
    i2c_master_bus_handle_t bus = board_i2c_bus();
    if (!bus || !disp) {
        return ESP_ERR_INVALID_STATE;
    }
    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_CST9217_CONFIG();
    io_cfg.scl_speed_hz = I2C_FREQ_HZ;
    esp_err_t err = esp_lcd_new_panel_io_i2c(bus, &io_cfg, &io);
    if (err != ESP_OK) {
        return err;
    }
    const esp_lcd_touch_config_t cfg = {
        .x_max = BOARD_LCD_H_RES,
        .y_max = BOARD_LCD_V_RES,
        .rst_gpio_num = BOARD_TOUCH_RST,
        .int_gpio_num = BOARD_TOUCH_INT,
        .levels = {.reset = 0, .interrupt = 0},
        .flags = {.swap_xy = TOUCH_SWAP_XY, .mirror_x = TOUCH_MIRROR_X, .mirror_y = TOUCH_MIRROR_Y},
    };
    esp_lcd_touch_handle_t tp = NULL;
    err = esp_lcd_touch_new_i2c_cst9217(io, &cfg, &tp);
    if (err != ESP_OK) {
        return err;
    }
    s_io = io;
    const lvgl_port_touch_cfg_t touch_cfg = {.disp = disp, .handle = tp};
    lv_indev_t *indev = lvgl_port_add_touch(&touch_cfg);
    if (!indev) {
        return ESP_FAIL;
    }
    s_indev = indev;
    if (out) {
        *out = indev;
    }
    return ESP_OK;
}

esp_err_t board_touch_sleep(bool sleep)
{
    if (!s_io) {
        return ESP_ERR_INVALID_STATE;
    }
    if (sleep == s_asleep) {
        return ESP_OK;
    }
    if (sleep) {
        /* a sleeping controller does not answer: its INT edge would make the LVGL port read it,
         * and the port aborts on the failed read (seen 2026-10-20) */
        gpio_intr_disable(BOARD_TOUCH_INT);
        lv_indev_enable(s_indev, false);
        uint8_t cmd = CMD_MODE; /* two-byte commands 0xD1xx, written like the driver does */
        esp_err_t err = esp_lcd_panel_io_tx_param(s_io, 0xD1, &cmd, 1);
        vTaskDelay(pdMS_TO_TICKS(10));
        cmd = CMD_SLEEP;
        if (err == ESP_OK) {
            err = esp_lcd_panel_io_tx_param(s_io, 0xD1, &cmd, 1);
        }
        s_asleep = err == ESP_OK;
        return err;
    }
    /* wake: hardware reset; the controller starts in report mode (as after power-up) */
    gpio_set_level(BOARD_TOUCH_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(BOARD_TOUCH_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(100));
    s_asleep = false;
    lv_indev_enable(s_indev, true);
    gpio_intr_enable(BOARD_TOUCH_INT);
    return ESP_OK;
}
