#include "measure.h"

#include <stdbool.h>

#include "board_display.h"
#include "board_pmu.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "power.h"
#include "ui.h"

static const char *TAG = "measure";

typedef enum {
    SCREEN_DAY = 0, /* the screen on at day brightness */
    SCREEN_NIGHT,   /* ... at night brightness */
    DARK_AWAKE,     /* dark, LVGL paused, no light sleep (as on the cable so far) */
    DARK_SLEEP,     /* dark with light sleep (as on the battery) */
    DEEP,           /* panel in deep standby, touch asleep (after 30 min dark) */
    DEEP_NO_AUDIO,  /* ... and the audio rail (ALDO1) off */
    NIGHT_DIM,      /* the night light, dim, a still picture */
    NIGHT_BRIGHT,   /* ... bright */
    STEPS
} step_t;

static const char *const k_name[STEPS] = {
    "screen day", "screen night",  "dark awake",      "dark sleep",
    "deep",       "deep no audio", "night light dim", "night light bright"};

static bool s_running;

static void ui_do(void (*fn)(void))
{
    if (board_display_lock(1000)) {
        fn();
        board_display_unlock();
    }
}

static void screen_on(void)
{
    ui_input_activity();
}

static void screen_off(void)
{
    ui_set_screen_on(false);
}

static void night_dim(void)
{
    ui_debug_nightlight(1);
}

static void night_bright(void)
{
    ui_debug_nightlight(3);
}

static void night_off(void)
{
    ui_debug_nightlight(0);
}

static void measure_task(void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "start: charging off, %d steps of %d s after %d s", STEPS, MEASURE_STEP_S,
             MEASURE_LEAD_S);
    board_pmu_set_charging(false);
    vTaskDelay(pdMS_TO_TICKS(MEASURE_LEAD_S * 1000));
    for (int s = 0; s < STEPS; s++) {
        ESP_LOGI(TAG, "step %d: %s", s + 1, k_name[s]);
        switch ((step_t)s) {
        case SCREEN_DAY:
        case SCREEN_NIGHT:
            ui_do(screen_on);
            if (s == SCREEN_NIGHT && board_display_lock(1000)) {
                board_display_set_brightness(UI_BRIGHTNESS_NIGHT);
                board_display_unlock();
            }
            break;
        case DARK_AWAKE:
            ui_do(screen_off);
            break;
        case DARK_SLEEP:
            power_test_sleep_on_usb(true);
            break;
        case DEEP:
            power_deep_soon();
            break;
        case DEEP_NO_AUDIO:
            board_pmu_set_aldo1(false);
            break;
        case NIGHT_DIM:
            board_pmu_set_aldo1(true);
            ui_do(night_dim);
            break;
        case NIGHT_BRIGHT:
            ui_do(night_bright);
            break;
        default:
            break;
        }
        for (int t = 0; t < MEASURE_STEP_S; t += 10) {
            vTaskDelay(pdMS_TO_TICKS(10 * 1000));
            if (s <= SCREEN_NIGHT) { /* the screen stays on (no 30 s timeout) */
                ui_do(screen_on);
            }
        }
    }
    ui_do(night_off);
    power_test_sleep_on_usb(false);
    board_pmu_set_aldo1(true);
    board_pmu_set_charging(true);
    ui_do(screen_on);
    ESP_LOGI(TAG, "done: charging on again");
    s_running = false;
    vTaskDelete(NULL);
}

void measure_start(void)
{
    if (s_running) {
        ESP_LOGW(TAG, "already running");
        return;
    }
    s_running = true;
    xTaskCreate(measure_task, "measure", 4096, NULL, 2, NULL);
}
