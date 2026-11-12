/* Experiment for issue #26 (developer builds only, user 2026-11-12): how much does the ESP32's
 * real deep sleep save against its light sleep? Started by the USB command DEEPEXP while the
 * board is already in its long-darkness sleep (panel deep standby, touch asleep, IMU in Wake on
 * Motion). The chip then sleeps for real; every 30 min a timer wakes it, it appends one line to
 * the battery log (same CSV as powerlog.c) without display or game, and sleeps again. A key
 * (BOOT, KEY3 low; PWR high) ends the experiment: the board starts normally. */
#include "deepexp.h"

#include <stdio.h>
#include <unistd.h>

#include "board_pins.h"
#include "board_pmu.h"
#include "board_rtc.h"
#include "board_sd.h"
#include "driver/rtc_io.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "persist.h"
#include "power.h"
#include "powerlog.h"
#include "timeutil.h"

#if CONFIG_KUBOLI_DEV_COMMANDS

static const char *TAG = "deepexp";

#define DEEPEXP_PERIOD_S 1800 /* one line every 30 min, as the battery log */

static RTC_DATA_ATTR uint32_t s_magic;    /* DEEPEXP_MAGIC while the experiment runs */
static RTC_DATA_ATTR int64_t s_start_utc; /* when it started */
static RTC_DATA_ATTR uint32_t s_wakes;    /* timer wakes so far */
static RTC_DATA_ATTR uint32_t s_period_s; /* between two log lines */
#define DEEPEXP_MAGIC 0x4b444550u

static int64_t rtc_utc(void)
{
    board_rtc_time_t t;
    bool valid = false;
    if (board_rtc_get(&t, &valid) != ESP_OK) {
        return 0;
    }
    const timeutil_civil_t c = {.year = t.year,
                                .month = t.month,
                                .day = t.day,
                                .hour = t.hour,
                                .minute = t.minute,
                                .second = t.second};
    return timeutil_to_utc(&c);
}

/* the battery log's line; uptime_s is the time since the experiment started, direction as the
 * PMU says, screen 0 */
static void log_line(int64_t utc)
{
    board_sd_info_t info;
    if (board_sd_mount(&info) != ESP_OK) {
        ESP_LOGE(TAG, "no TF card");
        return;
    }
    board_pmu_status_t pmu = {0};
    const esp_err_t perr = board_pmu_read(&pmu);
    FILE *f = fopen(POWERLOG_FILE, "a");
    if (!f) {
        ESP_LOGE(TAG, "cannot open %s", POWERLOG_FILE);
        return;
    }
    fprintf(f, "%lld,%lld,%u,%u,%d,%s,0,%d,1\n", (long long)utc, (long long)(utc - s_start_utc),
            pmu.vbat_mv, pmu.battery_pct, pmu.vbus_good, board_pmu_dir_name(pmu.direction),
            perr == ESP_OK);
    fflush(f);
    fsync(fileno(f));
    fclose(f);
    ESP_LOGI(TAG, "logged %u mV %u %% (wake %u)", pmu.vbat_mv, pmu.battery_pct, (unsigned)s_wakes);
}

static void sleep_now(void)
{
    /* keys: BOOT and KEY3 pulled up, low when pressed; PWR driven low at rest, high pressed */
    rtc_gpio_pullup_en((gpio_num_t)BOARD_KEY_BOOT_GPIO);
    rtc_gpio_pulldown_dis((gpio_num_t)BOARD_KEY_BOOT_GPIO);
    rtc_gpio_pullup_en((gpio_num_t)BOARD_KEY_3_GPIO);
    rtc_gpio_pulldown_dis((gpio_num_t)BOARD_KEY_3_GPIO);
    esp_sleep_enable_ext1_wakeup_io((1ULL << BOARD_KEY_BOOT_GPIO) | (1ULL << BOARD_KEY_3_GPIO),
                                    ESP_EXT1_WAKEUP_ANY_LOW);
    esp_sleep_enable_ext0_wakeup((gpio_num_t)BOARD_KEY_PWR_GPIO, 1);
    esp_sleep_enable_timer_wakeup((uint64_t)s_period_s * 1000000ULL);
    esp_deep_sleep_start();
}

esp_err_t deepexp_start(uint32_t period_s)
{
    if (!power_deep()) {
        return ESP_ERR_INVALID_STATE; /* first DEEP: panel and touch asleep */
    }
    persist_flush();
    s_magic = DEEPEXP_MAGIC;
    s_start_utc = rtc_utc();
    s_wakes = 0;
    s_period_s = period_s ? period_s : DEEPEXP_PERIOD_S;
    log_line(s_start_utc);
    ESP_LOGI(TAG, "real deep sleep until a key");
    vTaskDelay(pdMS_TO_TICKS(200)); /* the log line out over USB */
    sleep_now();
    return ESP_OK; /* not reached */
}

void deepexp_boot(void)
{
    if (s_magic != DEEPEXP_MAGIC) {
        return;
    }
    const esp_sleep_wakeup_cause_t why = esp_sleep_get_wakeup_cause();
    if (why == ESP_SLEEP_WAKEUP_TIMER) {
        s_wakes++;
        board_rtc_init();
        log_line(rtc_utc());
        sleep_now(); /* not reached */
    }
    s_magic = 0; /* a key (or anything else): the experiment is over, start normally */
    ESP_LOGI(TAG, "ended after %u timer wakes (cause %d)", (unsigned)s_wakes, (int)why);
}

#else

esp_err_t deepexp_start(uint32_t period_s)
{
    (void)period_s;
    return ESP_ERR_NOT_SUPPORTED;
}

void deepexp_boot(void)
{
}

#endif
