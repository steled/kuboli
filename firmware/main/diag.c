/* Phase 4 diagnostic mode: live sensor values on the display and the console. Started by holding
 * KEY3 while the board boots (see main.c). */
#include <math.h>
#include <stdio.h>

#include "app.h"
#include "board_audio.h"
#include "board_display.h"
#include "board_keys.h"
#include "board_pmu.h"
#include "board_rtc.h"
#include "board_sd.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "diag";

/* Phase 4 diagnostic screen: live sensor values, refreshed once per second. */
static lv_obj_t *s_diag_label;

static void diag_screen_create(void)
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    /* Edge test: 2 px cyan frame on the outermost pixels, magenta square in the top-left corner */
    lv_obj_t *frame = lv_obj_create(scr);
    lv_obj_remove_style_all(frame);
    lv_obj_set_size(frame, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_border_color(frame, lv_color_hex(0x00FFFF), 0);
    lv_obj_set_style_border_width(frame, 2, 0);
    lv_obj_set_style_border_opa(frame, LV_OPA_COVER, 0);
    lv_obj_remove_flag(frame, LV_OBJ_FLAG_CLICKABLE); /* let touches reach the screen */
    lv_obj_t *corner = lv_obj_create(scr);
    lv_obj_remove_style_all(corner);
    lv_obj_set_size(corner, 20, 20);
    lv_obj_set_style_bg_color(corner, lv_color_hex(0xFF00FF), 0);
    lv_obj_set_style_bg_opa(corner, LV_OPA_COVER, 0);
    lv_obj_align(corner, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_remove_flag(corner, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Kuboli Diagnose");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFD24D), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 40);
    s_diag_label = lv_label_create(scr);
    lv_obj_set_style_text_font(s_diag_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(s_diag_label, lv_color_white(), 0);
    lv_obj_align(s_diag_label, LV_ALIGN_TOP_LEFT, 60, 100);
    lv_label_set_text(s_diag_label, "...");
}

/* Touch test: a dot follows the finger, the last position is shown and logged. */
static lv_obj_t *s_touch_dot;
static lv_obj_t *s_touch_label;

static void touch_event_cb(lv_event_t *e)
{
    lv_indev_t *indev = lv_indev_active();
    if (!indev) {
        return;
    }
    lv_point_t p;
    lv_indev_get_point(indev, &p);
    lv_obj_set_pos(s_touch_dot, p.x - 15, p.y - 15);
    lv_obj_remove_flag(s_touch_dot, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text_fmt(s_touch_label, "Touch: %d / %d", (int)p.x, (int)p.y);
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
        ESP_LOGI(TAG, "touch pressed at x=%d y=%d", (int)p.x, (int)p.y);
    }
}

static void touch_test_create(void)
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_add_flag(scr, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(scr, touch_event_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(scr, touch_event_cb, LV_EVENT_PRESSING, NULL);
    s_touch_label = lv_label_create(scr);
    lv_obj_set_style_text_font(s_touch_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(s_touch_label, lv_color_hex(0x00FFFF), 0);
    lv_obj_align(s_touch_label, LV_ALIGN_BOTTOM_MID, 0, -40);
    lv_label_set_text(s_touch_label, "Touch: -");
    s_touch_dot = lv_obj_create(scr);
    lv_obj_remove_style_all(s_touch_dot);
    lv_obj_set_size(s_touch_dot, 30, 30);
    lv_obj_set_style_radius(s_touch_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_touch_dot, lv_color_hex(0xFF4040), 0);
    lv_obj_set_style_bg_opa(s_touch_dot, LV_OPA_COVER, 0);
    lv_obj_add_flag(s_touch_dot, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(s_touch_dot, LV_OBJ_FLAG_CLICKABLE);
}

static void diag_screen_update(const char *text)
{
    if (s_diag_label && board_display_lock(100)) {
        lv_label_set_text(s_diag_label, text);
        board_display_unlock();
    }
}

void diag_run(bool touch_ok)
{
    if (board_display_lock(0)) {
        diag_screen_create();
        if (touch_ok) {
            touch_test_create();
        }
        board_display_unlock();
    }
    board_sd_info_t sd = {0};
    esp_err_t sd_err = board_sd_mount(&sd);
    ESP_LOGI(TAG, "sd: %s, card '%s', %llu MB, %u root entries", esp_err_to_name(sd_err), sd.name,
             (unsigned long long)(sd.capacity_bytes / (1024 * 1024)), (unsigned)sd.root_entries);
    uint32_t key3_seen = g_key_presses[BOARD_KEY_3];
    uint32_t boot_seen = g_key_presses[BOARD_KEY_BOOT];
    int volume = BOARD_AUDIO_DEFAULT_VOLUME;
    esp_err_t err;
    board_rtc_time_t now = {0};
    bool valid = false;

    /* Phase 4 diagnostics on the console and on the display. */
    for (;;) {
        board_pmu_status_t pmu = {0};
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
        board_imu_sample_t a = g_imu;
        float pitch = atan2f(-a.x_mg, sqrtf((float)a.y_mg * a.y_mg + (float)a.z_mg * a.z_mg));
        float roll = atan2f(a.y_mg, a.z_mg);
        ESP_LOGI(TAG,
                 "imu: x=%d y=%d z=%d mg pitch=%.0f roll=%.0f deg temp=%.1f C shakes=%u maxdev=%u",
                 a.x_mg, a.y_mg, a.z_mg, pitch * 57.2958f, roll * 57.2958f, a.temp_c,
                 (unsigned)g_shakes, (unsigned)g_max_dev_mg);
        g_max_dev_mg = 0;
        ESP_LOGI(TAG, "keys: BOOT=%d PWR=%d KEY3=%d", board_key_pressed(BOARD_KEY_BOOT),
                 board_key_pressed(BOARD_KEY_PWR), board_key_pressed(BOARD_KEY_3));

        char sd_line[48];
        if (sd_err == ESP_OK) {
            snprintf(sd_line, sizeof(sd_line), "%llu MB, %u Eintraege",
                     (unsigned long long)(sd.capacity_bytes / (1024 * 1024)),
                     (unsigned)sd.root_entries);
        } else {
            snprintf(sd_line, sizeof(sd_line), "%s", esp_err_to_name(sd_err));
        }
        char text[384];
        snprintf(text, sizeof(text),
                 "Akku: %u mV  %u %%\nUSB: %s  Laden: %s\n"
                 "Zeit: %02u:%02u:%02u UTC%s\n"
                 "Lage: x %d  y %d  z %d mg\nSchuetteln: %u\nTemp: %.1f C\n"
                 "Tasten: BOOT %u  PWR %u  K3 %u\nLautstaerke: %d\nSD: %s",
                 pmu.vbat_mv, pmu.battery_pct, pmu.vbus_good ? "ja" : "nein",
                 board_pmu_charge_name(pmu.charge), now.hour, now.minute, now.second,
                 valid ? "" : " (ungueltig)", a.x_mg, a.y_mg, a.z_mg, (unsigned)g_shakes, a.temp_c,
                 (unsigned)g_key_presses[BOARD_KEY_BOOT], (unsigned)g_key_presses[BOARD_KEY_PWR],
                 (unsigned)g_key_presses[BOARD_KEY_3], volume, sd_line);
        diag_screen_update(text);

        /* Volume tuning: BOOT steps the volume 30..100 in steps of 10. */
        if (g_key_presses[BOARD_KEY_BOOT] != boot_seen) {
            boot_seen = g_key_presses[BOARD_KEY_BOOT];
            volume = volume >= BOARD_AUDIO_MAX_VOLUME ? 30 : volume + 10;
            ESP_LOGI(TAG, "volume %d: %s", volume, esp_err_to_name(board_audio_set_volume(volume)));
        }
        /* Audio test: each KEY3 press plays a short 440 Hz beep. */
        if (g_key_presses[BOARD_KEY_3] != key3_seen) {
            key3_seen = g_key_presses[BOARD_KEY_3];
            ESP_LOGI(TAG, "tone: %s", esp_err_to_name(board_audio_tone(440, 300)));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
