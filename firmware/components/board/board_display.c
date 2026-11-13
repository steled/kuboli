#include "board_display.h"

#include "board_pins.h"
#include "driver/spi_master.h"
#include "esp_lcd_co5300.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "src/display/lv_display_private.h" /* the flushing flag (flush_wait_cb) */

static const char *TAG = "display";

#define LCD_SPI_HOST SPI2_HOST
#define LCD_BITS_PER_PIXEL 16
/* Two full-screen buffers in PSRAM (DMA capable on the S3): a moving object is rendered and sent
 * in one piece instead of 48-line strips, which showed as visible redrawing (user, phase 6). */
#define LVGL_BUF_LINES BOARD_LCD_V_RES
/* Orientation for Kuboli (keys on top, USB at the bottom), determined on the board, see
 * docs/hardware.md. esp_lvgl_port writes MADCTL from these flags when the display is added, so
 * the 0x36 value of the init sequence is overwritten. */
#define LCD_SWAP_XY true
#define LCD_MIRROR_X false
#define LCD_MIRROR_Y true

static esp_lcd_panel_io_handle_t s_io;
static esp_lcd_panel_handle_t s_panel;

/* Panel init sequence and area rounding taken from the Waveshare BSP
 * waveshare/esp32_s3_touch_amoled_2_16 v2.0.1 (esp32_s3_touch_amoled_2_16.c, lcd_init_cmds and
 * rounder_event_cb), Copyright Waveshare, licensed under the Apache License 2.0. Unchanged
 * except for formatting. See THIRD_PARTY_NOTICES.md. */
static const co5300_lcd_init_cmd_t k_init_cmds[] = {
    {0x11, (uint8_t[]){0x00}, 0, 600}, /* sleep out */
    {0xFE, (uint8_t[]){0x20}, 1, 0},
    {0x19, (uint8_t[]){0x10}, 1, 0},
    {0x1C, (uint8_t[]){0xA0}, 1, 0},
    {0xFE, (uint8_t[]){0x00}, 1, 0},
    {0xC4, (uint8_t[]){0x80}, 1, 0},
    {0x3A, (uint8_t[]){0x55}, 1, 0}, /* 16 bit/pixel */
    {0x35, (uint8_t[]){0x00}, 1, 0},
    {0x53, (uint8_t[]){0x20}, 1, 0},
    {0x51, (uint8_t[]){0xFF}, 1, 0}, /* brightness */
    {0x63, (uint8_t[]){0xFF}, 1, 0},
    {0x2A, (uint8_t[]){0x00, 0x00, 0x01, 0xDF}, 4, 0}, /* columns 0..479 */
    {0x2B, (uint8_t[]){0x00, 0x00, 0x01, 0xDF}, 4, 0}, /* rows 0..479 */
    {0x36, (uint8_t[]){0xA0}, 1, 0},   /* overwritten by esp_lvgl_port, see LCD_SWAP_XY */
    {0x29, (uint8_t[]){0x00}, 0, 600}, /* display on */
};

/* Starting dark: the same commands without "display on", so the panel shows nothing before the
 * first picture is drawn (a white flash at every wake from the night, ADR 0025) or at all on a
 * quiet start (ADR 0021); board_display_set_on(true) switches it on. */
static bool s_start_dark;
#define INIT_CMDS (sizeof(k_init_cmds) / sizeof(k_init_cmds[0]))
static co5300_lcd_init_cmd_t s_dark_cmds[INIT_CMDS];

void board_display_start_dark(bool dark)
{
    s_start_dark = dark;
}

static size_t dark_cmds(void)
{
    size_t n = 0;
    for (size_t i = 0; i < INIT_CMDS; i++) {
        if (k_init_cmds[i].cmd == 0x29) {
            continue; /* display on */
        }
        s_dark_cmds[n++] = k_init_cmds[i];
    }
    return n;
}

/* The CO5300 needs areas starting on even and ending on odd coordinates. */
static void rounder_cb(lv_area_t *area)
{
    area->x1 = (area->x1 >> 1) << 1;
    area->y1 = (area->y1 >> 1) << 1;
    area->x2 = ((area->x2 >> 1) << 1) + 1;
    area->y2 = ((area->y2 >> 1) << 1) + 1;
}

/* Largest single SPI transfer. The SPI driver copies a PSRAM frame buffer chunk by chunk into
 * internal DMA RAM before sending (DMA straight from PSRAM underflows at this bus speed,
 * "DMA TX underflow", 2026-10-20). With whole-frame chunks (450 KB) a full redraw needed one
 * huge internal block; with the TF card mounted it failed, the transfer was lost and LVGL hung.
 * 16 lines = 15 KB per chunk, at most 3 queued. */
#define LCD_CHUNK_BYTES (BOARD_LCD_H_RES * 16 * 2)

static esp_err_t panel_init(void)
{
    const spi_bus_config_t bus = CO5300_PANEL_BUS_QSPI_CONFIG(
        BOARD_LCD_SCLK, BOARD_LCD_D0, BOARD_LCD_D1, BOARD_LCD_D2, BOARD_LCD_D3, LCD_CHUNK_BYTES);
    esp_err_t err = spi_bus_initialize(LCD_SPI_HOST, &bus, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        return err;
    }
    esp_lcd_panel_io_spi_config_t io_cfg = CO5300_PANEL_IO_QSPI_CONFIG(BOARD_LCD_CS, NULL, NULL);
    io_cfg.trans_queue_depth = 3;
    err = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_SPI_HOST, &io_cfg, &s_io);
    if (err != ESP_OK) {
        return err;
    }
    co5300_vendor_config_t vendor = {
        .init_cmds = s_start_dark ? s_dark_cmds : k_init_cmds,
        .init_cmds_size = s_start_dark ? dark_cmds() : INIT_CMDS,
        .flags = {.use_qspi_interface = 1},
    };
    const esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = BOARD_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = LCD_BITS_PER_PIXEL,
        .vendor_config = &vendor,
    };
    err = esp_lcd_new_panel_co5300(s_io, &panel_cfg, &s_panel);
    if (err == ESP_OK) {
        err = esp_lcd_panel_reset(s_panel);
    }
    if (err == ESP_OK) {
        err = esp_lcd_panel_init(s_panel);
    }
    if (err == ESP_OK && !s_start_dark) {
        err = esp_lcd_panel_disp_on_off(s_panel, true);
    }
    return err;
}

#define FLUSH_TIMEOUT_MS 500

static volatile uint32_t s_flush_timeouts;

/* LVGL waits for the end of a transfer to the panel in a bare busy loop. Once a transfer's
 * "done" callback never came (core dump 2026-10-20, while switching the battery log): the
 * LVGL task spun forever and the task watchdog reset the board. This wait yields and gives up
 * after FLUSH_TIMEOUT_MS; LVGL then carries on (one frame may stay incomplete). */
static void flush_wait_cb(lv_display_t *disp)
{
    const int64_t until = esp_timer_get_time() + (int64_t)FLUSH_TIMEOUT_MS * 1000;
    for (;;) {
        if (!disp->flushing) { /* cleared by lv_display_flush_ready() from the done callback */
            return;
        }
        if (esp_timer_get_time() > until) {
            s_flush_timeouts++;
            ESP_LOGW(TAG, "flush did not finish within %d ms (%u so far)", FLUSH_TIMEOUT_MS,
                     (unsigned)s_flush_timeouts);
            return;
        }
        vTaskDelay(1);
    }
}

/* The panel shows its memory as soon as it is switched on. After a start, a quiet start or the
 * deep standby that memory is empty (white) or old: so "display on" waits for the first
 * picture drawn after board_display_set_on(true) (white flashes, ADR 0025). Runs in the LVGL
 * task, after the refresh; the command queues behind the picture's transfers. */
static volatile bool s_light_pending;

static void refr_ready_cb(lv_event_t *e)
{
    (void)e;
    if (s_light_pending && s_panel) {
        s_light_pending = false;
        esp_lcd_panel_disp_on_off(s_panel, true);
    }
}

uint32_t board_display_flush_timeouts(void)
{
    return s_flush_timeouts;
}

/* LVGL time from esp_timer: keeps running while the port is paused (phase 8), so timeouts and
 * animations measure real time. */
static uint32_t tick_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

esp_err_t board_display_init(lv_display_t **out)
{
    esp_err_t err = panel_init();
    if (err != ESP_OK) {
        return err;
    }
    lvgl_port_cfg_t port_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    /* 7168 B overflowed while drawing the battery note (phase 8, 2026-10-18) */
    port_cfg.task_stack = 12288;
    err = lvgl_port_init(&port_cfg);
    if (err != ESP_OK) {
        return err;
    }
    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = s_io,
        .panel_handle = s_panel,
        .buffer_size = BOARD_LCD_H_RES * LVGL_BUF_LINES,
        .double_buffer = true,
        .hres = BOARD_LCD_H_RES,
        .vres = BOARD_LCD_V_RES,
        .rotation = {.swap_xy = LCD_SWAP_XY, .mirror_x = LCD_MIRROR_X, .mirror_y = LCD_MIRROR_Y},
        .rounder_cb = rounder_cb,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags = {.buff_dma = 1, .buff_spiram = 1, .swap_bytes = 1},
    };
    lv_display_t *disp = lvgl_port_add_disp(&disp_cfg);
    if (!disp) {
        return ESP_FAIL;
    }
    lv_tick_set_cb(tick_ms);
    lv_display_set_flush_wait_cb(disp, flush_wait_cb);
    lv_display_add_event_cb(disp, refr_ready_cb, LV_EVENT_REFR_READY, NULL);
    if (out) {
        *out = disp;
    }
    return ESP_OK;
}

bool board_display_lock(uint32_t timeout_ms)
{
    return lvgl_port_lock(timeout_ms);
}

void board_display_unlock(void)
{
    lvgl_port_unlock();
}

/* QSPI command framing of the CO5300 driver: 0x02 << 24 | cmd << 8 */
static esp_err_t panel_cmd(uint8_t cmd)
{
    return esp_lcd_panel_io_tx_param(s_io, (0x02 << 24) | (cmd << 8), NULL, 0);
}

#define CMD_SLPIN 0x10
#define CMD_SLPOUT 0x11
#define SLEEP_SETTLE_MS 120 /* CO5300_SLEEP_SETTLE_TIME_MS in esp_lcd_co5300 2.2.0 */

/* Off: display off and normal panel sleep (phase 8). Not esp_lcd_panel_disp_sleep(): the driver
 * puts the panel into deep standby, and waking needs a reset and a full init (1.37 s measured,
 * docs/power.md). Sleep out takes SLEEP_SETTLE_MS. */
static bool s_deep;

esp_err_t board_display_deep_sleep(void)
{
    if (!s_panel) {
        return ESP_ERR_INVALID_STATE;
    }
    /* the driver sends SLPIN (again; harmless) and DSTBON, and remembers to re-init on wake */
    const esp_err_t err = esp_lcd_panel_disp_sleep(s_panel, true);
    s_deep = err == ESP_OK;
    return err;
}

esp_err_t board_display_set_on(bool on)
{
    static int64_t s_slept_us;
    if (!s_panel || !s_io) {
        return ESP_ERR_INVALID_STATE;
    }
    if (on && s_deep) { /* reset and full init by the driver; on after the next picture */
        s_deep = false;
        const esp_err_t err = esp_lcd_panel_disp_sleep(s_panel, false);
        s_light_pending = err == ESP_OK;
        return err;
    }
    if (on) {
        const int64_t since_ms = (esp_timer_get_time() - s_slept_us) / 1000;
        if (since_ms < SLEEP_SETTLE_MS) { /* sleep in and out need 120 ms between them */
            vTaskDelay(pdMS_TO_TICKS(SLEEP_SETTLE_MS - since_ms));
        }
        esp_err_t err = panel_cmd(CMD_SLPOUT);
        vTaskDelay(pdMS_TO_TICKS(SLEEP_SETTLE_MS));
        s_light_pending = err == ESP_OK; /* on after the next picture */
        return err;
    }
    s_light_pending = false;
    esp_err_t err = esp_lcd_panel_disp_on_off(s_panel, false);
    if (err == ESP_OK) {
        err = panel_cmd(CMD_SLPIN);
        s_slept_us = esp_timer_get_time();
    }
    return err;
}

void board_display_pause(bool pause)
{
    if (pause) {
        lvgl_port_stop(); /* no LVGL ticks or timers: the CPU can sleep; touch still wakes */
    } else {
        lvgl_port_resume();
    }
}

esp_err_t board_display_set_brightness(uint8_t level)
{
    if (!s_io) {
        return ESP_ERR_INVALID_STATE;
    }
    return esp_lcd_panel_io_tx_param(s_io, (0x02 << 24) | (0x51 << 8), &level, 1);
}
