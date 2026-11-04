#include "powerlog.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "board_pmu.h"
#include "board_sd.h"
#include "crashinfo.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "power.h"
#include "sdkconfig.h"

static const char *TAG = "powerlog";

static volatile bool s_on, s_mounted;
static volatile bool s_screen_on = true;
static int64_t s_screen_since_us, s_screen_total_us;
static int64_t (*s_now)(void);
static TaskHandle_t s_task;
static const char *s_status = "aus";

void powerlog_screen(bool on)
{
    const int64_t now = esp_timer_get_time();
    if (s_screen_on && !on) {
        s_screen_total_us += now - s_screen_since_us;
    } else if (!s_screen_on && on) {
        s_screen_since_us = now;
    }
    s_screen_on = on;
}

static int64_t screen_total_s(void)
{
    int64_t t = s_screen_total_us;
    if (s_screen_on) {
        t += esp_timer_get_time() - s_screen_since_us;
    }
    return t / 1000000;
}

static void write_line(void)
{
    board_pmu_status_t pmu = {0};
    crashinfo_step("pmu read");
    const esp_err_t perr = board_pmu_read(&pmu);
    crashinfo_step("sd open");
    FILE *f = fopen(POWERLOG_FILE, "a");
    if (!f) {
        s_status = "Schreibfehler";
        ESP_LOGE(TAG, "cannot open %s", POWERLOG_FILE);
        crashinfo_step(NULL);
        return;
    }
    if (ftell(f) == 0) {
        fputs(
            "utc,uptime_s,vbat_mv,battery_pct,vbus,direction,screen_on_total_s,pmu_ok,power_save\n",
            f);
    }
    fprintf(f, "%lld,%lld,%u,%u,%d,%s,%lld,%d,%d\n", (long long)(s_now ? s_now() : 0),
            (long long)(esp_timer_get_time() / 1000000), pmu.vbat_mv, pmu.battery_pct,
            pmu.vbus_good, board_pmu_dir_name(pmu.direction), (long long)screen_total_s(),
            perr == ESP_OK, power_saving());
    crashinfo_step("sd write");
    fflush(f);
    fsync(fileno(f)); /* the last line must survive the battery running empty */
    fclose(f);
    crashinfo_step(NULL);
    s_status = "an";
    ESP_LOGI(TAG, "logged: %u mV, %u %%", pmu.vbat_mv, pmu.battery_pct);
}

/* Mounting can take a while (a slow card): never from the LVGL task, whose blocking tripped the
 * task watchdog when the log was switched on (2026-10-19). Serialized with the USB dump. */
static bool ensure_mounted(void)
{
    static StaticSemaphore_t s_lock_buf;
    static SemaphoreHandle_t s_lock;
    if (!s_lock) {
        s_lock = xSemaphoreCreateMutexStatic(&s_lock_buf); /* first use comes from one task */
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (!s_mounted) {
        board_sd_info_t info;
        crashinfo_step("sd mount");
        const esp_err_t err = board_sd_mount(&info);
        crashinfo_step(NULL);
        if (err == ESP_OK) {
            s_mounted = true;
        } else {
            ESP_LOGE(TAG, "mount: %s", esp_err_to_name(err));
        }
    }
    xSemaphoreGive(s_lock);
    return s_mounted;
}

static void log_task(void *arg)
{
    (void)arg;
    for (;;) {
        if (s_on && !ensure_mounted()) {
            s_on = false;
            s_status = "keine TF-Karte";
        }
        if (s_on) {
            write_line();
        }
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(POWERLOG_PERIOD_S * 1000));
    }
}

void powerlog_toggle(int64_t (*now_utc)(void))
{
    s_now = now_utc;
    if (s_on) {
        s_on = false;
        s_status = "aus";
        ESP_LOGI(TAG, "off");
        return;
    }
    s_on = true;
    s_status = "startet …"; /* the task mounts the card and writes the first line */
    ESP_LOGI(TAG, "on, every %d s to %s", POWERLOG_PERIOD_S, POWERLOG_FILE);
    if (!s_task) {
        xTaskCreate(log_task, "powerlog", 4096, NULL, 2, &s_task);
    } else {
        xTaskNotifyGive(s_task); /* first line right away */
    }
}

void powerlog_dump(void)
{
    if (!ensure_mounted()) {
        ESP_LOGW("usbcmd", "ERR LOG no TF card");
        return;
    }
    FILE *f = fopen(POWERLOG_FILE, "r");
    if (!f) {
        ESP_LOGW("usbcmd", "ERR LOG no file");
        return;
    }
    char line[128];
    unsigned n = 0;
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        ESP_LOGI("usbcmd", "LOG %s", line);
        n++;
        if (n % 20 == 0) {
            vTaskDelay(pdMS_TO_TICKS(20)); /* let the USB console drain */
        }
    }
    fclose(f);
    ESP_LOGI("usbcmd", "OK LOG %u lines", n);
}

#if CONFIG_KUBOLI_DEV_COMMANDS
void powerlog_clear(void)
{
    if (s_on) {
        ESP_LOGW("usbcmd", "ERR LOG CLEAR while the log is on");
        return;
    }
    if (!ensure_mounted()) {
        ESP_LOGW("usbcmd", "ERR LOG CLEAR no TF card");
        return;
    }
    if (unlink(POWERLOG_FILE) != 0 && access(POWERLOG_FILE, F_OK) == 0) {
        ESP_LOGW("usbcmd", "ERR LOG CLEAR cannot delete");
        return;
    }
    ESP_LOGI("usbcmd", "OK LOG CLEAR");
}
#endif

bool powerlog_enabled(void)
{
    return s_on;
}

const char *powerlog_status(void)
{
    return s_status;
}
