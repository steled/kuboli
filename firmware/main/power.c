#include "power.h"

#include <stdarg.h>
#include <stdio.h>

#include "board_display.h"
#include "board_pins.h"
#include "board_pmu.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_pm.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ui.h"

static const char *TAG = "power";

#define FREQ_MAX_MHZ 240
#define FREQ_MIN_MHZ 80
#define CHECK_MS 5000    /* USB plugged in or not */
#define BG_TICK_MS 30000 /* game tick while LVGL is paused */
#define INPUT_ON_MS 20   /* 50 Hz, as gesture_shake was tuned */
#define INPUT_OFF_MS 100 /* 10 Hz while dark: pick-up still wakes, sleep fits in between */

static esp_pm_lock_handle_t s_screen_lock; /* full speed and no sleep while the screen is on */
#define EVENTS 24
static char s_events[EVENTS][80];
static uint8_t s_event_next;
static portMUX_TYPE s_event_mux = portMUX_INITIALIZER_UNLOCKED;

static volatile bool s_save = true, s_screen_on = true, s_paused, s_usb, s_sleep_on;

static void apply(void)
{
    /* light sleep only on battery: it would cut the USB console */
    const bool sleep = s_save && !s_usb;
    const esp_pm_config_t cfg = {.max_freq_mhz = FREQ_MAX_MHZ,
                                 .min_freq_mhz = s_save ? FREQ_MIN_MHZ : FREQ_MAX_MHZ,
                                 .light_sleep_enable = sleep};
    const esp_err_t err = esp_pm_configure(&cfg);
    s_sleep_on = sleep && err == ESP_OK;
    ESP_LOGI(TAG, "save %d, usb %d: %d-%d MHz, light sleep %d (%s)", s_save, s_usb,
             cfg.min_freq_mhz, cfg.max_freq_mhz, cfg.light_sleep_enable, esp_err_to_name(err));
}

static void pause_display(bool pause)
{
    if (pause != s_paused) {
        s_paused = pause;
        board_display_pause(pause);
    }
}

void power_init(void)
{
    esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX, 0, "screen", &s_screen_lock);
    esp_pm_lock_acquire(s_screen_lock);
    /* a touch wakes the chip from light sleep; the LVGL port then reads it */
    gpio_wakeup_enable(BOARD_TOUCH_INT, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    board_pmu_status_t pmu = {0};
    s_usb = board_pmu_read(&pmu) == ESP_OK && pmu.vbus_good;
    apply();
}

/* Called from the UI (LVGL task, display lock held). */
void power_screen(bool on)
{
    if (on == s_screen_on) {
        return;
    }
    s_screen_on = on;
    if (on) {
        esp_pm_lock_acquire(s_screen_lock);
        pause_display(false);
    } else {
        esp_pm_lock_release(s_screen_lock);
        pause_display(s_save);
    }
}

void power_toggle_save(void)
{
    s_save = !s_save;
    apply();
    if (!s_screen_on) {
        pause_display(s_save);
    }
}

bool power_saving(void)
{
    return s_save;
}

uint32_t power_input_period_ms(void)
{
    return s_screen_on || !s_save ? INPUT_ON_MS : INPUT_OFF_MS;
}

const char *power_status(void)
{
    if (!s_save) {
        return "aus";
    }
    return s_sleep_on ? "an (Light Sleep)" : "an (USB: ohne Light Sleep)";
}

void power_event(const char *fmt, ...)
{
    char text[48];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    ESP_LOGI(TAG, "event: %s", text);
    taskENTER_CRITICAL(&s_event_mux);
    snprintf(s_events[s_event_next], sizeof(s_events[0]), "%7lld ms %s",
             (long long)(esp_timer_get_time() / 1000), text);
    s_event_next = (uint8_t)((s_event_next + 1) % EVENTS);
    taskEXIT_CRITICAL(&s_event_mux);
}

static void dump_events(void)
{
    ESP_LOGI(TAG, "last events:");
    for (int i = 0; i < EVENTS; i++) {
        char line[80];
        taskENTER_CRITICAL(&s_event_mux);
        const int at = (s_event_next + i) % EVENTS;
        snprintf(line, sizeof(line), "%s", s_events[at]);
        taskEXIT_CRITICAL(&s_event_mux);
        if (line[0]) {
            ESP_LOGI(TAG, "  %s", line);
        }
    }
}

static void power_task(void *arg)
{
    (void)arg;
    uint32_t since_tick = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(CHECK_MS));
        board_pmu_status_t pmu = {0};
        if (board_pmu_read(&pmu) == ESP_OK && pmu.vbus_good != s_usb) {
            s_usb = pmu.vbus_good;
            power_event("usb %s, %u mV %u %%", s_usb ? "in" : "out", pmu.vbat_mv, pmu.battery_pct);
            apply();
            if (s_usb) {
                /* WSL needs a moment to attach the USB device again: dump twice */
                vTaskDelay(pdMS_TO_TICKS(20000));
                dump_events();
                vTaskDelay(pdMS_TO_TICKS(40000));
                dump_events();
            }
        }
        since_tick += CHECK_MS;
        if (s_paused && since_tick >= BG_TICK_MS && board_display_lock(1000)) {
            since_tick = 0;
            ui_background_tick(); /* the pet lives on: needs, sleep, the gentle call */
            board_display_unlock();
        }
    }
}

void power_start(void)
{
    xTaskCreate(power_task, "power", 3072, NULL, 1, NULL);
}
