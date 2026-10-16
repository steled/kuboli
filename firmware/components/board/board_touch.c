#include "board_touch.h"

#include "board_i2c.h"
#include "board_pins.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_touch_cst9217.h"
#include "esp_lvgl_port.h"

#define I2C_FREQ_HZ 400000

/* Touch orientation matching the display orientation in board_display.c (keys on top),
 * determined on the board, see docs/hardware.md. */
#define TOUCH_SWAP_XY true
#define TOUCH_MIRROR_X false
#define TOUCH_MIRROR_Y true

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
    const lvgl_port_touch_cfg_t touch_cfg = {.disp = disp, .handle = tp};
    lv_indev_t *indev = lvgl_port_add_touch(&touch_cfg);
    if (!indev) {
        return ESP_FAIL;
    }
    if (out) {
        *out = indev;
    }
    return ESP_OK;
}
