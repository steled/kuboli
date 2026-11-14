/* The ESP32's real deep sleep in the night rest (ADR 0025, user 2026-11-13). In light sleep the
 * chip drew about ten times what it does in deep sleep (power.md, 2026-11-12/13). Each wake is a
 * restart: by a key (all three) or by a timer a minute after the end of the night rest. The
 * timer's start is quiet; a key is handed on as if it had been pressed after the start. */
#include "nightsleep.h"

#include <stdio.h>

#include "board_keys.h"
#include "board_pins.h"
#include "driver/rtc_io.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "persist.h"

static const char *TAG = "nightsleep";

/* what survives the deep sleep (RTC memory); a magic number and a version, so that another
 * firmware after an update does not misread it (ADR 0025 point 5) */
#define NS_MAGIC 0x4b4e5332u /* "KNS2" */
#define NS_HISTORY 4
typedef struct {
    int64_t asleep_utc; /* when the sleep began */
    uint8_t why;        /* esp_sleep_wakeup_cause_t */
    int8_t key;         /* board_key_t that woke it, -1 none */
    uint8_t reset;      /* esp_reset_reason_t of that start */
} ns_wake_t;
typedef struct {
    uint32_t magic;
    uint32_t sleeps;               /* nights slept so far (since power-on) */
    int64_t asleep_utc;            /* when the last one began */
    int64_t timer_s;               /* its wake timer */
    uint32_t wakes;                /* wakes written to the history so far */
    ns_wake_t history[NS_HISTORY]; /* why the board woke in a night (2026-11-14) */
} ns_rtc_t;
static RTC_DATA_ATTR ns_rtc_t s_rtc;

static bool s_quiet;
static int s_key = -1;
static bool s_woken_by_key;
static char s_wake[64] = "";

void nightsleep_boot(void)
{
    if (s_rtc.magic != NS_MAGIC) {
        s_rtc = (ns_rtc_t){.magic = NS_MAGIC};
        return; /* power-on or another firmware's memory: no night behind us */
    }
    if (s_rtc.asleep_utc == 0) {
        return; /* a restart that was no wake from the night sleep */
    }
    const esp_sleep_wakeup_cause_t why = esp_sleep_get_wakeup_cause();
    ns_wake_t *h = &s_rtc.history[s_rtc.wakes++ % NS_HISTORY];
    h->asleep_utc = s_rtc.asleep_utc;
    h->why = (uint8_t)why;
    h->reset = (uint8_t)esp_reset_reason();
    if (why == ESP_SLEEP_WAKEUP_TIMER) {
        s_quiet = true;
    } else if (why == ESP_SLEEP_WAKEUP_EXT0) {
        s_key = BOARD_KEY_PWR;
    } else if (why == ESP_SLEEP_WAKEUP_EXT1) {
        const uint64_t pins = esp_sleep_get_ext1_wakeup_status();
        s_key = (pins & (1ULL << BOARD_KEY_3_GPIO)) ? BOARD_KEY_3 : BOARD_KEY_BOOT;
    }
    snprintf(s_wake, sizeof(s_wake), "night wake %u: %s, slept from %lld", (unsigned)s_rtc.sleeps,
             s_quiet      ? "timer"
             : s_key >= 0 ? "key"
                          : "other",
             (long long)s_rtc.asleep_utc);
    s_woken_by_key = s_key >= 0;
    h->key = (int8_t)s_key;
    s_rtc.asleep_utc = 0;
}

bool nightsleep_quiet_start(void)
{
    return s_quiet;
}

bool nightsleep_woken_by_key(void)
{
    return s_woken_by_key;
}

int nightsleep_take_key(void)
{
    const int k = s_key;
    s_key = -1;
    return k;
}

int nightsleep_history(int i, char *buf, size_t len)
{
    const uint32_t n = s_rtc.magic == NS_MAGIC ? s_rtc.wakes : 0;
    if (i < 0 || i >= NS_HISTORY || (uint32_t)i >= n) {
        return 0;
    }
    const ns_wake_t *h = &s_rtc.history[(n - 1 - (uint32_t)i) % NS_HISTORY]; /* newest first */
    return snprintf(buf, len, "wake -%d: slept from %lld, cause %u, key %d, reset %u", i,
                    (long long)h->asleep_utc, h->why, h->key, h->reset);
}

const char *nightsleep_wake_note(void)
{
    return s_wake[0] ? s_wake : NULL;
}

bool nightsleep_app_confirmed(void)
{
    esp_ota_img_states_t st;
    const esp_partition_t *running = esp_ota_get_running_partition();
    if (!running || esp_ota_get_state_partition(running, &st) != ESP_OK) {
        return true; /* no OTA state (a flashed factory image): nothing to roll back */
    }
    return st != ESP_OTA_IMG_PENDING_VERIFY && st != ESP_OTA_IMG_NEW;
}

void nightsleep_enter(int64_t now_utc, int64_t left_s)
{
    persist_flush(); /* the restart loses RAM: the save first */
    s_rtc.sleeps++;
    s_rtc.asleep_utc = now_utc;
    s_rtc.timer_s = left_s + 60; /* the game core counts whole minutes: after the end minute */
    ESP_LOGI(TAG, "until a key or %lld s", (long long)s_rtc.timer_s);
    /* BOOT and KEY3 pulled up, low when pressed; PWR driven low at rest, high when pressed */
    rtc_gpio_pullup_en((gpio_num_t)BOARD_KEY_BOOT_GPIO);
    rtc_gpio_pulldown_dis((gpio_num_t)BOARD_KEY_BOOT_GPIO);
    rtc_gpio_pullup_en((gpio_num_t)BOARD_KEY_3_GPIO);
    rtc_gpio_pulldown_dis((gpio_num_t)BOARD_KEY_3_GPIO);
    esp_sleep_enable_ext1_wakeup_io((1ULL << BOARD_KEY_BOOT_GPIO) | (1ULL << BOARD_KEY_3_GPIO),
                                    ESP_EXT1_WAKEUP_ANY_LOW);
    esp_sleep_enable_ext0_wakeup((gpio_num_t)BOARD_KEY_PWR_GPIO, 1);
    esp_sleep_enable_timer_wakeup((uint64_t)s_rtc.timer_s * 1000000ULL);
    vTaskDelay(pdMS_TO_TICKS(100)); /* the log line out */
    esp_deep_sleep_start();
}
