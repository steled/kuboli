#include <math.h>
#include <stdio.h>
#include <string.h>

#include "board_audio.h"
#include "board_display.h"
#include "board_i2c.h"
#include "board_imu.h"
#include "board_keys.h"
#include "board_pmu.h"
#include "board_rtc.h"
#include "board_sd.h"
#include "board_touch.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gesture_shake.h"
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

#define IMU_PERIOD_MS 20 /* 50 Hz, as in the recordings used to tune gesture_shake */

static volatile uint32_t s_shakes;
static volatile uint32_t s_key_presses[BOARD_KEY_COUNT]; /* press edges, polled with the IMU */
static volatile uint32_t s_max_dev_mg; /* largest | |a| - 1 g | since the last log line */
static board_imu_sample_t s_imu;       /* latest sample; torn reads acceptable for diagnostics */

static void imu_task(void *arg)
{
    (void)arg;
    const gesture_shake_cfg_t cfg = GESTURE_SHAKE_DEFAULT_CFG;
    gesture_shake_t shake;
    gesture_shake_init(&shake, &cfg);
    bool was_pressed[BOARD_KEY_COUNT] = {0};
    for (;;) {
        for (int k = 0; k < BOARD_KEY_COUNT; k++) {
            bool p = board_key_pressed((board_key_t)k);
            if (p && !was_pressed[k]) {
                s_key_presses[k]++;
            }
            was_pressed[k] = p;
        }
        board_imu_sample_t a;
        if (board_imu_read(&a) == ESP_OK) {
            s_imu = a;
            float mag =
                sqrtf((float)a.x_mg * a.x_mg + (float)a.y_mg * a.y_mg + (float)a.z_mg * a.z_mg);
            uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
            uint32_t dev = (uint32_t)fabsf(mag - 1000.0f);
            if (dev > s_max_dev_mg) {
                s_max_dev_mg = dev;
            }
            uint8_t peaks_before = shake.peaks;
            bool shaken = gesture_shake_update(&shake, now_ms, dev);
            if (shake.peaks != peaks_before) { /* tuning aid: one line per counted peak */
                ESP_LOGD(TAG, "peak %u dev=%u mg", shake.peaks, (unsigned)dev);
            }
            if (shaken) {
                s_shakes++;
                ESP_LOGI(TAG, "shake #%u", (unsigned)s_shakes);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(IMU_PERIOD_MS));
    }
}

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
    err = board_imu_init();
    ESP_LOGI(TAG, "imu init: %s", esp_err_to_name(err));
    if (err == ESP_OK) {
        xTaskCreate(imu_task, "imu", 3072, NULL, 5, NULL);
    }

    board_rtc_time_t now;
    bool valid = false;
    err = board_rtc_get(&now, &valid);
    if (err == ESP_OK && (!valid || !board_rtc_plausible(&now, 2026))) {
        ESP_LOGW(TAG, "rtc invalid (os flag %d), setting build time", !valid);
        board_rtc_time_t bt = build_time();
        err = board_rtc_set(&bt);
    }
    ESP_LOGI(TAG, "rtc init: %s", esp_err_to_name(err));

    err = board_audio_init(16000);
    ESP_LOGI(TAG, "audio init: %s", esp_err_to_name(err));
    board_sd_info_t sd = {0};
    esp_err_t sd_err = board_sd_mount(&sd);
    ESP_LOGI(TAG, "sd: %s, card '%s', %llu MB, %u root entries", esp_err_to_name(sd_err), sd.name,
             (unsigned long long)(sd.capacity_bytes / (1024 * 1024)), (unsigned)sd.root_entries);
    uint32_t key3_seen = 0;
    uint32_t boot_seen = 0;
    int volume = BOARD_AUDIO_DEFAULT_VOLUME;

    lv_display_t *disp = NULL;
    err = board_display_init(&disp);
    ESP_LOGI(TAG, "display init: %s", esp_err_to_name(err));
    if (err == ESP_OK) {
        esp_err_t terr = board_touch_init(disp, NULL);
        ESP_LOGI(TAG, "touch init: %s", esp_err_to_name(terr));
        if (board_display_lock(0)) {
            diag_screen_create();
            if (terr == ESP_OK) {
                touch_test_create();
            }
            board_display_unlock();
        }
    }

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
        board_imu_sample_t a = s_imu;
        float pitch = atan2f(-a.x_mg, sqrtf((float)a.y_mg * a.y_mg + (float)a.z_mg * a.z_mg));
        float roll = atan2f(a.y_mg, a.z_mg);
        ESP_LOGI(TAG,
                 "imu: x=%d y=%d z=%d mg pitch=%.0f roll=%.0f deg temp=%.1f C shakes=%u maxdev=%u",
                 a.x_mg, a.y_mg, a.z_mg, pitch * 57.2958f, roll * 57.2958f, a.temp_c,
                 (unsigned)s_shakes, (unsigned)s_max_dev_mg);
        s_max_dev_mg = 0;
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
                 valid ? "" : " (ungueltig)", a.x_mg, a.y_mg, a.z_mg, (unsigned)s_shakes, a.temp_c,
                 (unsigned)s_key_presses[BOARD_KEY_BOOT], (unsigned)s_key_presses[BOARD_KEY_PWR],
                 (unsigned)s_key_presses[BOARD_KEY_3], volume, sd_line);
        diag_screen_update(text);

        /* Volume tuning: BOOT steps the volume 30..100 in steps of 10. */
        if (s_key_presses[BOARD_KEY_BOOT] != boot_seen) {
            boot_seen = s_key_presses[BOARD_KEY_BOOT];
            volume = volume >= BOARD_AUDIO_MAX_VOLUME ? 30 : volume + 10;
            ESP_LOGI(TAG, "volume %d: %s", volume, esp_err_to_name(board_audio_set_volume(volume)));
        }
        /* Audio test: each KEY3 press plays a short 440 Hz beep. */
        if (s_key_presses[BOARD_KEY_3] != key3_seen) {
            key3_seen = s_key_presses[BOARD_KEY_3];
            ESP_LOGI(TAG, "tone: %s", esp_err_to_name(board_audio_tone(440, 300)));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
