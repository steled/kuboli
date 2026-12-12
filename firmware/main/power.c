#include "power.h"

#include <stdarg.h>
#include <stdio.h>

#include "board_display.h"
#include "board_pins.h"
#include "board_pmu.h"
#include "board_touch.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_pm.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nightsleep.h"
#include "persist.h"
#include "ui.h"

static const char *TAG = "power";

#define FREQ_MAX_MHZ 240
#define FREQ_MIN_MHZ 80
#define CHECK_MS 2000         /* USB plugged in or not: the "thanks" comes within 2 s */
#define BG_TICK_MS 30000      /* game tick while LVGL is paused */
#define BG_TICK_TIMER_MS 5000 /* ... while the parents' timer runs: the alarm comes within 5 s */
#define INPUT_ON_MS 20        /* 50 Hz, as gesture_shake was tuned */
#define INPUT_OFF_MS 100      /* 10 Hz while dark: pick-up still wakes, sleep fits in between */
/* the night's deep sleep only once the cable has been off this long: a PC waking up switched
 * its USB port off for a moment, and the board slept on the cable all night (2026-11-13) */
#define NIGHT_USB_OFF_MS 60000

static esp_pm_lock_handle_t s_screen_lock; /* full speed and no sleep while the screen is on */
#define EVENTS 24
static char s_events[EVENTS][80];
static uint8_t s_event_next;
static portMUX_TYPE s_event_mux = portMUX_INITIALIZER_UNLOCKED;

static volatile bool s_save = true, s_screen_on = true, s_paused, s_usb, s_sleep_on;
static volatile bool s_sleep_on_usb; /* power measurement: light sleep also on the cable */
static volatile bool s_deep;         /* panel deep standby and touch asleep (long darkness) */
static volatile bool s_still;        /* a lit still picture (night light): drawing may pause */
#if CONFIG_KUBOLI_MICROPHONE
static bool s_listening; /* the voice trial: a still picture while the microphone is on */
#endif
static bool s_lock_held = true;     /* s_screen_lock, taken in power_init() */
static volatile uint32_t s_dark_ms; /* how long the screen has been dark */

static void apply(void)
{
    /* light sleep only on battery: it would cut the USB console */
    const bool sleep = s_save && (!s_usb || s_sleep_on_usb);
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

/* Before the screen comes on (display lock held): the touch controller wakes up again; the
 * panel itself is re-initialised by board_display_set_on(). */
void power_wake(void)
{
    if (!s_deep) {
        return;
    }
    s_deep = false;
    board_touch_sleep(false);
    gpio_wakeup_enable(BOARD_TOUCH_INT, GPIO_INTR_LOW_LEVEL);
}

/* Long darkness (phase 8, ~28 mA asleep, 2026-10-20): the panel's deep standby and a sleeping
 * touch controller are expected to save most; waking takes ~1.4 s, which is fine after 30 min
 * of lying still (keys and pickup wake it; touch does not while asleep). */
static void deep_sleep(void)
{
    /* what the touch INT line does while the controller sleeps is unknown: no wake source */
    gpio_wakeup_disable(BOARD_TOUCH_INT);
    const esp_err_t t = board_touch_sleep(true);
    const esp_err_t d = board_display_deep_sleep();
    s_deep = true;
    power_event("deep sleep: touch %s, panel %s", esp_err_to_name(t), esp_err_to_name(d));
}

void power_deep_soon(void)
{
    s_dark_ms = UI_DEEP_AFTER_DAY_MS; /* at the next check, day or night */
}

/* Full speed only while the screen shows a moving UI; dark or a still picture: LVGL paused (with
 * power saving), the clock may drop and the chip may sleep on battery. */
static void update_display(void)
{
    const bool busy = s_screen_on && !s_still;
    if (busy != s_lock_held) {
        if (busy) {
            esp_pm_lock_acquire(s_screen_lock);
        } else {
            esp_pm_lock_release(s_screen_lock);
        }
        s_lock_held = busy;
    }
#if CONFIG_KUBOLI_MICROPHONE
    pause_display((!busy && s_save) || (s_listening && s_screen_on));
#else
    pause_display(!busy && s_save);
#endif
}

/* Called from the UI (LVGL task, display lock held). */
void power_screen(bool on)
{
    if (on == s_screen_on) {
        return;
    }
    s_screen_on = on;
    if (on) {
        s_dark_ms = 0;
    } else {
        s_still = false;
    }
    update_display();
}

/* Called from the UI (display lock held): the lit screen shows a still picture (night light,
 * user 2026-10-24); the background tick keeps the UI going meanwhile. */
void power_still(bool still)
{
    s_still = still && s_screen_on;
    update_display();
}

#if CONFIG_KUBOLI_MICROPHONE
/* The voice trial (ADR 0029, display lock held): LVGL paused while listening. Drawing on the
 * other core slowed the recogniser from 16 to 30-35 ms per 32 ms frame (both use the PSRAM;
 * measured on device 2, 2026-12-12). */
void power_listening(bool on)
{
    s_listening = on;
    update_display();
}
#endif

/* Power measurement (measure.c, 2026-10-29): light sleep also with USB, as on the battery. The
 * USB console drops while the chip sleeps. */
void power_test_sleep_on_usb(bool on)
{
    s_sleep_on_usb = on;
    apply();
}

void power_toggle_save(void)
{
    s_save = !s_save;
    apply();
    update_display();
}

bool power_saving(void)
{
    return s_save;
}

static volatile bool s_wom_sleep = true;

void power_set_wom_sleep(bool on)
{
    s_wom_sleep = on;
}

bool power_wom_sleep(void)
{
    return s_wom_sleep;
}

bool power_deep(void)
{
    return s_deep && s_save;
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

void power_dump_events(void)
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

/* Kuboli's battery notes: tell the UI when level, cable or "full" change. */
static void report_battery(const board_pmu_status_t *pmu)
{
    static ui_battery_t last;
    static bool sent;
    const ui_battery_t b = {.pct = pmu->battery_pct,
                            .usb = pmu->vbus_good,
                            .full = pmu->vbus_good && pmu->charge == BOARD_PMU_CHG_DONE};
    if (sent && b.pct == last.pct && b.usb == last.usb && b.full == last.full) {
        return;
    }
    if (board_display_lock(1000)) {
        const bool screen = ui_screen_is_on();
        ui_set_battery(&b);
        board_display_unlock();
        if (!sent || b.usb != last.usb || b.full != last.full) {
            power_event("battery %u %%, usb %d, full %d, screen %d", b.pct, b.usb, b.full, screen);
        }
        last = b;
        sent = true;
    }
}

static void power_task(void *arg)
{
    (void)arg;
    uint32_t since_tick = 0;
    uint32_t usb_off_ms = 0; /* how long the cable has been off */
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(CHECK_MS));
        board_pmu_status_t pmu = {0};
        const bool pmu_ok = board_pmu_read(&pmu) == ESP_OK;
        if (pmu_ok) {
            report_battery(&pmu);
        }
        if (pmu_ok && pmu.vbus_good != s_usb) {
            s_usb = pmu.vbus_good;
            power_event("usb %s, %u mV %u %%, stack free %u", s_usb ? "in" : "out", pmu.vbat_mv,
                        pmu.battery_pct, (unsigned)uxTaskGetStackHighWaterMark(NULL));
            apply();
            if (s_usb) {
                /* WSL needs a moment to attach the USB device again: dump twice */
                vTaskDelay(pdMS_TO_TICKS(20000));
                power_dump_events();
                esp_pm_dump_locks(stdout); /* CONFIG_PM_PROFILING: awake vs. light sleep */
                vTaskDelay(pdMS_TO_TICKS(40000));
                power_dump_events();
            }
        }
        if (!s_screen_on && s_save && !s_deep) {
            s_dark_ms += CHECK_MS;
            /* dark this long: panel deep standby, touch asleep; 30 min by day, 2 min in the
             * night rest (ui.h, user 2026-10-29) */
            if (s_dark_ms >= ui_deep_sleep_after_ms() && board_display_lock(1000)) {
                if (!s_screen_on) { /* it may have come on while waiting for the lock */
                    deep_sleep();
                }
                board_display_unlock();
            }
        }
        /* in the night rest: the ESP32's real deep sleep (ADR 0025); does not return */
        usb_off_ms = s_usb ? 0 : usb_off_ms < NIGHT_USB_OFF_MS ? usb_off_ms + CHECK_MS : usb_off_ms;
        if (s_deep && s_save && usb_off_ms >= NIGHT_USB_OFF_MS && nightsleep_app_confirmed() &&
            board_display_lock(1000)) {
            const bool ok = ui_night_deep_sleep_ok();
            const int64_t left = ok ? ui_night_left_s() : 0;
            const int64_t now = ok ? ui_pet_state()->last_utc : 0;
            if (ok) { /* the state as it is now, not only the last saved change (2026-11-21) */
                persist_pet_changed(ui_pet_state());
            }
            board_display_unlock();
            if (ok && left > 0) {
                power_event("night sleep for %lld s", (long long)left);
                nightsleep_enter(now, left);
            }
        }
        since_tick += CHECK_MS;
        const uint32_t every = ui_timer_active() ? BG_TICK_TIMER_MS : BG_TICK_MS;
        if (s_paused && since_tick >= every && board_display_lock(1000)) {
            since_tick = 0;
            ui_background_tick(); /* the pet lives on: needs, sleep, the gentle call */
            board_display_unlock();
        }
    }
}

void power_start(void)
{
    /* LVGL work runs on this stack (battery notes, background tick): give it room */
    xTaskCreate(power_task, "power", 8192, NULL, 1, NULL);
}
