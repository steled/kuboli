#include <math.h>
#include <stdio.h>
#include <string.h>

#include "app.h"
#include "board_audio.h"
#include "board_display.h"
#include "board_i2c.h"
#include "board_imu.h"
#include "board_keys.h"
#include "board_pins.h"
#include "board_pmu.h"
#include "board_rtc.h"
#include "board_touch.h"
#include "boardcheck.h"
#include "crashinfo.h"
#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "gesture_shake.h"
#include "inject.h"
#include "nightsleep.h"
#include "perf.h"
#include "persist.h"
#include "pet_core.h"
#include "power.h"
#include "powerlog.h"
#include "timeutil.h"
#include "ui.h"
#include "update.h"
#include "usbcmd.h"
#if CONFIG_KUBOLI_MICROPHONE
#include "voice.h"
#endif

static const char *TAG = "kuboli";

#define CHARGE_MV 4100
#define SOUND_IDLE_MS 2000 /* audio closes this long after the last sound */
#define INPUT_PERIOD_MS 20 /* 50 Hz, as in the recordings used to tune gesture_shake */
#define HARD_SHAKE_MG 3000 /* burst peak above this counts as "too hard" (provisional) */
#define REST_DEV_MG 60     /* |a| within 1 g +- this counts as lying still */
#define REST_MIN_MS 20000  /* still for this long, then ... */
#define PICKUP_DEV_MG 150  /* ... a movement above this is "picked up" */
/* long darkness (issue #26): the IMU signals a movement itself (Wake on Motion) and the keys
 * wake the chip, instead of polling them 10 times a second */
#define WOM_MG 100        /* a movement this strong (slope, mg) wakes the input task */
#define WOM_AWAKE_MS 4000 /* after a wake: measure normally this long, then WoM again */
#define WOM_WAIT_MS 2000  /* the longest sleep of the input task (its watchdog) */

volatile uint32_t g_shakes;
volatile uint32_t g_key_presses[BOARD_KEY_COUNT];
volatile uint32_t g_max_dev_mg;
board_imu_sample_t g_imu;

static bool s_game; /* false in diagnostic mode */
/* set once ui_init() ran: the input task starts earlier, and a key held while booting must not
 * reach the UI before it exists (white screen and watchdog, 2026-10-18) */
static volatile bool s_ui_ready;
static int64_t s_utc_at_boot;
static QueueHandle_t s_sounds;
static volatile uint8_t s_volume = 60; /* set by the UI (parents' menu) */

/* Build time (__DATE__/__TIME__: the commit's time via SOURCE_DATE_EPOCH, so builds are
 * bit-identical; UTC) as a fallback for an RTC that lost power, until the parents' menu can set
 * the clock. */
static board_rtc_time_t build_time(void)
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char *d = __DATE__, *tm = __TIME__; /* "Mmm dd yyyy", "hh:mm:ss" */
    char mon[4] = {d[0], d[1], d[2], 0};
    timeutil_civil_t c = {
        .year = (d[7] - '0') * 1000 + (d[8] - '0') * 100 + (d[9] - '0') * 10 + (d[10] - '0'),
        .month = (uint8_t)((strstr(months, mon) - months) / 3 + 1),
        .day = (uint8_t)((d[4] == ' ' ? 0 : d[4] - '0') * 10 + (d[5] - '0')),
        .hour = (uint8_t)((tm[0] - '0') * 10 + (tm[1] - '0')),
        .minute = (uint8_t)((tm[3] - '0') * 10 + (tm[4] - '0')),
        .second = (uint8_t)((tm[6] - '0') * 10 + (tm[7] - '0')),
    };
    c = timeutil_from_utc(timeutil_to_utc(&c)); /* fills the weekday */
    const board_rtc_time_t t = {.year = (uint16_t)c.year,
                                .month = c.month,
                                .day = c.day,
                                .hour = c.hour,
                                .minute = c.minute,
                                .second = c.second,
                                .weekday = c.weekday};
    return t;
}

static int64_t rtc_to_utc(const board_rtc_time_t *t)
{
    const timeutil_civil_t c = {.year = t->year,
                                .month = t->month,
                                .day = t->day,
                                .hour = t->hour,
                                .minute = t->minute,
                                .second = t->second};
    return timeutil_to_utc(&c);
}

static board_rtc_time_t utc_to_rtc(int64_t utc)
{
    const timeutil_civil_t c = timeutil_from_utc(utc);
    const board_rtc_time_t t = {.year = (uint16_t)c.year,
                                .month = c.month,
                                .day = c.day,
                                .hour = c.hour,
                                .minute = c.minute,
                                .second = c.second,
                                .weekday = c.weekday};
    return t;
}

#define CLOCK_BACK_TOLERANCE_S 3600 /* RTC this far behind the last save counts as wrong */

/* Reads the RTC once; afterwards UTC = boot value + monotonic esp_timer (no I2C per call).
 * RTC plausibility (phase 7): after a power loss the RTC restarts at a fantasy time. Then, and
 * when it is clearly behind the last save, Kuboli continues from the saved time (or the build
 * time, whichever is later) instead of computing with the wrong clock. */
static void clock_init(int64_t saved_utc)
{
    board_rtc_time_t t;
    bool valid = false;
    esp_err_t err = board_rtc_get(&t, &valid);
    if (err == ESP_OK) {
        const bool behind = saved_utc > 0 && rtc_to_utc(&t) < saved_utc - CLOCK_BACK_TOLERANCE_S;
        if (!valid || !board_rtc_plausible(&t, 2026) || behind) {
            const board_rtc_time_t built = build_time();
            const int64_t fallback =
                saved_utc > rtc_to_utc(&built) ? saved_utc : rtc_to_utc(&built);
            ESP_LOGW(TAG, "rtc implausible (os flag %d, behind save %d), using %s time", !valid,
                     behind, fallback == saved_utc ? "saved" : "build");
            t = utc_to_rtc(fallback);
            err = board_rtc_set(&t);
        }
    }
    s_utc_at_boot = rtc_to_utc(&t) - esp_timer_get_time() / 1000000;
    ESP_LOGI(TAG, "rtc: %s, %04u-%02u-%02u %02u:%02u:%02u UTC", esp_err_to_name(err), t.year,
             t.month, t.day, t.hour, t.minute, t.second);
}

static int64_t plat_now(void *ctx)
{
    (void)ctx;
    return s_utc_at_boot + esp_timer_get_time() / 1000000;
}

static int64_t save_now(void)
{
    return plat_now(NULL);
}

/* Parents' menu: set the RTC and rebase the monotonic clock. */
static void plat_set_utc(void *ctx, int64_t utc)
{
    (void)ctx;
    const board_rtc_time_t t = utc_to_rtc(utc);
    const esp_err_t err = board_rtc_set(&t);
    s_utc_at_boot = utc - esp_timer_get_time() / 1000000;
    ESP_LOGI(TAG, "clock set to %04u-%02u-%02u %02u:%02u UTC: %s", t.year, t.month, t.day, t.hour,
             t.minute, esp_err_to_name(err));
}

static const char *reset_reason_name(esp_reset_reason_t r)
{
    switch (r) {
    case ESP_RST_POWERON:
        return "Einschalten";
    case ESP_RST_SW:
        return "Software";
    case ESP_RST_PANIC:
        return "Absturz";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:
        return "Watchdog";
    case ESP_RST_BROWNOUT:
        return "Unterspannung";
    case ESP_RST_USB:
    case ESP_RST_JTAG:
        return "USB";
    default:
        return "sonstiger";
    }
}

static void set_utc_from_usb(int64_t utc)
{
    plat_set_utc(NULL, utc); /* the pet rebases on its next tick if the clock went back */
}

/* UI events on the console (and later the board self-test) */
static void plat_trace(void *ctx, const char *event)
{
    (void)ctx;
    ESP_LOGI("ui", "%s", event);
}

static void lvgl_log(lv_log_level_t level, const char *buf)
{
    crashinfo_lvgl_log(level, buf);
}

/* Admin page: firmware, battery, memory and robustness at a glance. */
#if CONFIG_KUBOLI_DEV_COMMANDS /* the admin page: developer builds only (user, 2026-11-06) */
static void plat_diag_info(void *ctx, char *buf, size_t len)
{
    (void)ctx;
    board_pmu_status_t pmu = {0};
    board_pmu_read(&pmu);
    snprintf(buf, len,
             "FW %s  Akku %u mV %u%%%s\nRAM frei %u KB  PSRAM frei %u KB\nNeustart: %s  "
             "Gespeichert: %u  Flush-Timeouts: %u\nAkku-Log: %s  Stromsparen: %s%s%s%s%s",
             esp_app_get_description()->version, pmu.vbat_mv, pmu.battery_pct,
             pmu.vbus_good ? " (USB)" : "",
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
             reset_reason_name(esp_reset_reason()), (unsigned)persist_write_count(),
             (unsigned)board_display_flush_timeouts(), powerlog_status(), power_status(),
             crashinfo_last()[0] ? "\n" : "", crashinfo_last(),
             crashinfo_backtrace()[0] ? "\nBT " : "", crashinfo_backtrace());
}

#endif

static void plat_brightness(void *ctx, uint8_t level)
{
    (void)ctx;
    board_display_set_brightness(level);
}

static void plat_display_on(void *ctx, bool on)
{
    (void)ctx;
    const int64_t t0 = esp_timer_get_time();
    if (on) {
        power_wake(); /* touch controller back from deep sleep (if it was) */
    }
    board_display_set_on(on);
    TaskHandle_t lvgl = xTaskGetHandle("taskLVGL");
    power_event("screen %s, panel %lld ms, lvgl stack free %u", on ? "on" : "off",
                (long long)((esp_timer_get_time() - t0) / 1000),
                lvgl ? (unsigned)uxTaskGetStackHighWaterMark(lvgl) : 0u);
    persist_screen(on); /* screen off: the session is over, a good moment to save */
    powerlog_screen(on);
    power_screen(on); /* dark: LVGL paused, clock may drop, light sleep on battery */
}

static void plat_still(void *ctx, bool still)
{
    (void)ctx;
    power_event("still %d", still);
    power_still(still);
}

#if CONFIG_KUBOLI_DEV_COMMANDS
static void plat_toggle_power_save(void *ctx)
{
    (void)ctx;
    power_toggle_save();
}

static void plat_toggle_power_log(void *ctx)
{
    (void)ctx;
    powerlog_toggle(save_now); /* returns at once: the log task mounts the card */
}

#endif

static void plat_state_changed(void *ctx, const pet_state_t *s)
{
    (void)ctx;
    persist_pet_changed(s);
}

static save_settings_t to_save(const ui_settings_t *s)
{
    const save_settings_t o = {.auto_dst = s->auto_dst,
                               .fixed_offset_min = s->fixed_offset_min,
                               .night_start_min = s->night_start_min,
                               .night_end_min = s->night_end_min,
                               .volume = s->volume,
                               .pin_on = s->pin_on,
                               .pin = s->pin,
                               .lang = s->lang};
    return o;
}

static ui_settings_t from_save(const save_settings_t *s)
{
    const ui_settings_t o = {.auto_dst = s->auto_dst,
                             .fixed_offset_min = s->fixed_offset_min,
                             .night_start_min = s->night_start_min,
                             .night_end_min = s->night_end_min,
                             .volume = s->volume,
                             .pin_on = s->pin_on,
                             .pin = s->pin,
                             .lang = s->lang};
    return o;
}

static void plat_settings_changed(void *ctx, const ui_settings_t *s)
{
    (void)ctx;
    const save_settings_t o = to_save(s);
    persist_settings_changed(&o);
}

static void plat_volume(void *ctx, uint8_t volume)
{
    (void)ctx;
    s_volume = volume;
    board_audio_set_volume(volume);
}

static void plat_sound(void *ctx, ui_sound_t s)
{
    (void)ctx;
    if (xQueueSend(s_sounds, &s, 0) != pdTRUE) { /* never block the LVGL task */
        ESP_LOGW(TAG, "sound %d dropped: queue full", (int)s);
    }
}

#if CONFIG_KUBOLI_MICROPHONE
/* The voice trial (ADR 0029, device 2 only): BOOT held for a second (or "KEY 0 1500" over USB)
 * queues a listen into the sound task, so that speaker and microphone, which share one I2S
 * clock, never run at the same time. A bubble shows while the microphone is on. */
#define SOUND_LISTEN ((ui_sound_t)UI_SOUND_COUNT)
#define LISTEN_HOLD_MS 1000
#define LISTEN_MS 6000
static void voice_trial_listen(void)
{
    if (s_ui_ready && board_display_lock(1000)) {
        ui_input_activity(); /* the screen on */
        ui_voice_listening(true);
        board_display_unlock();
    }
    vTaskDelay(pdMS_TO_TICKS(400)); /* the bubble fades in (300 ms), then the picture stands */
    if (board_display_lock(1000)) {
        power_listening(true);
        board_display_unlock();
    }
    float prob = 0;
    const voice_command_t c = voice_listen(LISTEN_MS, &prob);
    power_event("voice: heard %d, prob %d %%", (int)c, (int)(prob * 100));
    if (board_display_lock(1000)) {
        power_listening(false);
        board_display_unlock();
    }
    if (s_ui_ready && board_display_lock(1000)) {
        ui_voice_listening(false);
        if (c == VOICE_GOOD_NIGHT) {
            ui_voice_command(PET_ACTION_GOOD_NIGHT);
        } else if (c == VOICE_GOOD_MORNING) {
            ui_voice_command(PET_ACTION_GOOD_MORNING);
        }
        board_display_unlock();
    }
}
#endif

/* Plays queued UI sounds; tones block, so they run here and not in the LVGL task. */
static void sound_task(void *arg)
{
    (void)arg;
    static const struct {
        uint16_t f[3], ms[3];
    } k_tunes[UI_SOUND_COUNT] = {
        [UI_SOUND_OK] = {{660, 880, 0}, {70, 110, 0}},
        [UI_SOUND_NO] = {{330, 262, 0}, {120, 180, 0}},
        [UI_SOUND_HAPPY] = {{880, 1109, 1319}, {70, 70, 120}},
        [UI_SOUND_GIGGLE] = {{1175, 1397, 1175}, {50, 50, 70}},
        [UI_SOUND_CALL] = {{784, 659, 0}, {120, 160, 0}},
        [UI_SOUND_SAD] = {{392, 330, 262}, {200, 200, 380}},      /* slow, falling G4 E4 C4 */
        [UI_SOUND_ALARM] = {{1047, 1319, 1568}, {150, 150, 260}}, /* rising C6 E6 G6 */
        [UI_SOUND_STAR] = {{1568, 2093, 2637}, {60, 60, 160}},    /* sparkle G6 C7 E7 */
        [UI_SOUND_WARN] = {{659, 880, 0}, {180, 260, 0}},         /* "hm-hmm", rising E5 A5 */
    };
    ui_sound_t s;
    for (;;) {
        /* audio stays open a moment after the last sound: closing and opening the amplifier
         * pops, and a short tone right after opening was cut off (user, 2026-10-19) */
        if (xQueueReceive(s_sounds, &s, pdMS_TO_TICKS(SOUND_IDLE_MS)) != pdTRUE) {
            board_audio_idle(); /* the open I2S channel would block light sleep */
            xQueueReceive(s_sounds, &s, portMAX_DELAY);
        }
#if CONFIG_KUBOLI_MICROPHONE
        if (s == SOUND_LISTEN) {
            voice_trial_listen();
            continue;
        }
#endif
        if (s < UI_SOUND_COUNT && s_volume > 0) {
            if (s == UI_SOUND_CALL) {
                board_audio_set_volume(s_volume * 3 / 4); /* the call is deliberately soft */
            }
            /* which sounds play and how (2026-10-31: the plop onto the head went missing now
             * and then on the board, never in the simulator) */
            const int64_t t0 = esp_timer_get_time();
            esp_err_t err = ESP_OK;
            for (int i = 0; i < 3 && k_tunes[s].f[i] && err == ESP_OK; i++) {
                err = board_audio_tone(k_tunes[s].f[i], k_tunes[s].ms[i]);
            }
            ESP_LOGI(TAG, "sound %d: %s, %lld ms, volume %d", (int)s, esp_err_to_name(err),
                     (long long)((esp_timer_get_time() - t0) / 1000), s_volume);
            if (s == UI_SOUND_CALL) {
                board_audio_set_volume(s_volume);
            }
        }
    }
}

/* ---- Wake on Motion while long dark (issue #26) ---------------------------------------- */

static TaskHandle_t s_input_handle;
static volatile int s_wake_key = -1; /* the key that woke the board from the night (ADR 0025) */
static volatile int s_wake_pin = -1; /* which source woke it last (event log) */
/* the wake sources: the IMU's INT2 (toggles at each movement), and the three keys */
static const gpio_num_t k_wake_pin[] = {
    (gpio_num_t)BOARD_IMU_INT2_GPIO, (gpio_num_t)BOARD_KEY_BOOT_GPIO, (gpio_num_t)BOARD_KEY_3_GPIO,
    (gpio_num_t)BOARD_KEY_PWR_GPIO};
#define WAKE_PINS (sizeof(k_wake_pin) / sizeof(k_wake_pin[0]))

/* a wake source fired: off until armed again (a level stays), the input task goes on */
static void wake_isr(void *arg)
{
    gpio_intr_disable((gpio_num_t)(uintptr_t)arg);
    s_wake_pin = (int)(uintptr_t)arg;
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(s_input_handle, &woken);
    portYIELD_FROM_ISR(woken);
}

static void wake_setup(void)
{
    const gpio_config_t io = {.pin_bit_mask = 1ULL << BOARD_IMU_INT2_GPIO, .mode = GPIO_MODE_INPUT};
    gpio_config(&io);
    const esp_err_t err = gpio_install_isr_service(0);
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) { /* another driver installed it */
        ESP_LOGE(TAG, "gpio isr service: %s", esp_err_to_name(err));
    }
    for (size_t i = 0; i < WAKE_PINS; i++) {
        gpio_intr_disable(k_wake_pin[i]);
        gpio_isr_handler_add(k_wake_pin[i], wake_isr, (void *)(uintptr_t)k_wake_pin[i]);
    }
}

/* Each source on the level that means "something happened": INT2 the opposite of now (it only
 * toggles, hardware.md), BOOT and key 3 low, PWR high. Interrupt and light-sleep wake alike. */
static void wake_arm(bool on)
{
    for (size_t i = 0; i < WAKE_PINS; i++) {
        const gpio_num_t p = k_wake_pin[i];
        if (!on) {
            gpio_intr_disable(p);
            gpio_wakeup_disable(p);
            continue;
        }
        const bool high = i == 0 ? gpio_get_level(p) == 0 : p == BOARD_KEY_PWR_GPIO;
        const gpio_int_type_t t = high ? GPIO_INTR_HIGH_LEVEL : GPIO_INTR_LOW_LEVEL;
        gpio_set_intr_type(p, t);
        gpio_wakeup_enable(p, t);
        gpio_intr_enable(p);
    }
}

/* Keys and IMU at 50 Hz: counters for the diagnostic mode, events for the game. */
static void input_task(void *arg)
{
    (void)arg;
    const gesture_shake_cfg_t cfg = GESTURE_SHAKE_DEFAULT_CFG;
    gesture_shake_t shake;
    gesture_shake_init(&shake, &cfg);
    bool was_pressed[BOARD_KEY_COUNT] = {0};
#if CONFIG_KUBOLI_MICROPHONE
    uint32_t boot_down_ms = 0; /* the voice trial: since when BOOT is held */
    bool listen_queued = false;
#endif
    uint32_t burst_max = 0;
    uint8_t tilt_div = 0;
    uint32_t still_since = (uint32_t)(esp_timer_get_time() / 1000);
    esp_task_wdt_add(NULL); /* a stuck input loop restarts the board (phase 7) */
    bool armed = false;     /* lay still long enough: the next real movement is a pick-up */
    s_input_handle = xTaskGetCurrentTaskHandle();
    wake_setup();
    bool wom = false;
    uint32_t awake_until = 0;
    for (;;) {
        /* long dark: the IMU in Wake on Motion, the task asleep until a movement or a key */
        const uint32_t t_ms = (uint32_t)(esp_timer_get_time() / 1000);
        if (s_game && power_deep() && power_wom_sleep() && (int32_t)(t_ms - awake_until) >= 0) {
            if (!wom) {
                const esp_err_t err = board_imu_wom(true, WOM_MG);
                wom = err == ESP_OK;
                power_event("wom: %s", esp_err_to_name(err));
                if (!wom) { /* measure normally, try again in a while */
                    board_imu_wom(false, 0);
                    awake_until = t_ms + WOM_AWAKE_MS;
                } else {
                    ulTaskNotifyTake(pdTRUE, 0);
                    wake_arm(true);
                }
            }
            if (wom) {
                esp_task_wdt_reset();
                if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(WOM_WAIT_MS)) == 0) {
                    continue; /* nothing happened: sleep on */
                }
                /* a movement or a key: measure normally for a while; it lay still before, so
                 * a real pick-up greets at once */
                wake_arm(false);
                board_imu_wom(false, 0);
                wom = false;
                armed = true;
                power_event("wom: woken by GPIO %d", s_wake_pin);
                awake_until = (uint32_t)(esp_timer_get_time() / 1000) + WOM_AWAKE_MS;
            }
        } else if (wom) { /* the screen came on (or power saving off): measure normally */
            wake_arm(false);
            board_imu_wom(false, 0);
            wom = false;
        }
        for (int k = 0; k < BOARD_KEY_COUNT; k++) {
            bool p = board_key_pressed((board_key_t)k) || inject_key_pressed(k);
            if (s_ui_ready && k == s_wake_key) {
                s_wake_key = -1; /* pressed before the start: once now (or still held) */
                p = true;
            }
            if (p && !was_pressed[k]) {
                g_key_presses[k]++;
                if (s_game && !ui_screen_is_on()) {
                    power_event("key %d while dark", k);
                }
                if (k == BOARD_KEY_PWR && s_game) {
                    persist_flush(); /* holding PWR switches off after 4 s: save first */
                }
                if (s_ui_ready && board_display_lock(100)) {
                    if (k == BOARD_KEY_3) { /* the right key: the night light (user, 2026-10-24) */
                        ui_input_nightlight_key();
                    } else {
                        ui_input_activity();
                    }
                    board_display_unlock();
                }
            }
#if CONFIG_KUBOLI_MICROPHONE
            if (k == BOARD_KEY_BOOT) {
                const uint32_t ms = (uint32_t)(esp_timer_get_time() / 1000);
                if (p && !was_pressed[k]) {
                    boot_down_ms = ms;
                    listen_queued = false;
                } else if (p && !listen_queued && s_ui_ready &&
                           ms - boot_down_ms >= LISTEN_HOLD_MS) {
                    const ui_sound_t l = SOUND_LISTEN;
                    listen_queued = xQueueSend(s_sounds, &l, 0) == pdTRUE;
                }
            }
#endif
            was_pressed[k] = p;
        }
        board_imu_sample_t a;
        if (board_imu_read(&a) == ESP_OK || inject_imu(&a)) {
            inject_imu(&a); /* the self-test's position wins (ADR 0019 step 9) */
            g_imu = a;
            float mag =
                sqrtf((float)a.x_mg * a.x_mg + (float)a.y_mg * a.y_mg + (float)a.z_mg * a.z_mg);
            uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
            uint32_t dev = (uint32_t)fabsf(mag - 1000.0f);
            if (dev > g_max_dev_mg) {
                g_max_dev_mg = dev;
            }
            /* picked up after lying still: Kuboli greets. Lifting ramps up slowly, so once the
             * device lay still long enough the detector stays armed until a clear movement. */
            if (dev < REST_DEV_MG) {
                if (now_ms - still_since >= REST_MIN_MS) {
                    armed = true;
                }
            } else if (armed && dev > PICKUP_DEV_MG) {
                armed = false;
                still_since = now_ms;
                static const char *const k_pickup[] = {"greeted", "not ready", "asleep",
                                                       "screen on", "busy"};
                if (s_ui_ready && board_display_lock(100)) {
                    const ui_pickup_t r = ui_input_pickup();
                    board_display_unlock();
                    power_event("pickup %u mg: %s", (unsigned)dev, k_pickup[r]);
                } else {
                    power_event("pickup %u mg: no lock", (unsigned)dev);
                }
            } else if (!armed) {
                still_since = now_ms; /* movement before the still time is reached */
            }
            if (!shake.active) {
                burst_max = 0;
            }
            bool shaken = gesture_shake_update(&shake, now_ms, dev);
            if (s_ui_ready && ++tilt_div >= 5 && board_display_lock(20)) { /* 10 Hz */
                tilt_div = 0;
                ui_input_tilt(a.x_mg, a.y_mg, a.z_mg);
                board_display_unlock();
            }
            if (dev > burst_max) {
                burst_max = dev;
            }
            if (shaken) {
                g_shakes++;
                const bool hard = burst_max >= HARD_SHAKE_MG;
                ESP_LOGI(TAG, "shake #%u, burst peak %u mg%s", (unsigned)g_shakes,
                         (unsigned)burst_max, hard ? " (hard)" : "");
                if (s_ui_ready && board_display_lock(100)) {
                    ui_input_shake(hard);
                    board_display_unlock();
                }
            }
        }
        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(s_game ? power_input_period_ms() : INPUT_PERIOD_MS));
    }
}

/* firmware update from the TF card (ADR 0021): the UI's calls, update.c does the work */
static const char *plat_firmware_version(void *ctx)
{
    (void)ctx;
    return update_version();
}

static const char *plat_update_result(void *ctx)
{
    (void)ctx;
    return update_result();
}

static int plat_update_files(void *ctx, ui_update_file_t *out, int max)
{
    (void)ctx;
    return update_files(out, max);
}

static void plat_update_prepare(void *ctx, const char *name)
{
    (void)ctx;
    update_prepare(name);
}

static int plat_update_progress(void *ctx)
{
    (void)ctx;
    return update_progress();
}

static void plat_update_keep(void *ctx, const char *version)
{
    (void)ctx;
    update_keep(version);
}

static const char *plat_update_tonight(void *ctx)
{
    (void)ctx;
    return update_tonight();
}

static void plat_update_switch(void *ctx)
{
    (void)ctx;
    update_switch();
}

void app_main(void)
{
    ESP_LOGI(TAG, "Kuboli firmware starting (pet_core api %d)", pet_core_api_version());
    esp_err_t err = board_i2c_init();
    if (err == ESP_OK) {
        err = board_i2c_check();
    }
    ESP_LOGI(TAG, "i2c check: %s", esp_err_to_name(err));
    g_boardcheck_boot.i2c = err;
    ESP_ERROR_CHECK(board_pmu_init());
    /* battery care: about 600-1000 instead of 300-500 cycles for ~14 % less capacity
     * (docs/backlog.md, user decision 2026-10-18) */
    ESP_LOGI(TAG, "charge voltage %d mV: %s", CHARGE_MV,
             esp_err_to_name(board_pmu_set_charge_voltage(CHARGE_MV)));
    /* a power measurement switches charging off (measure.c); whatever happened, charge again */
    ESP_LOGI(TAG, "charging on: %s", esp_err_to_name(board_pmu_set_charging(true)));
    {
        uint8_t dcdc = 0, ldo0 = 0, ldo1 = 0; /* which outputs are on (phase 8, unused ones?) */
        if (board_pmu_rails(&dcdc, &ldo0, &ldo1) == ESP_OK) {
            ESP_LOGI(TAG, "pmu rails: DCDC 0x%02x, LDO 0x%02x 0x%02x", dcdc, ldo0, ldo1);
        }
    }
    board_pmu_power_info_t pi;
    if (board_pmu_power_info(&pi) == ESP_OK) {
        ESP_LOGI(TAG, "pmu power: on_src=0x%02x off_src=0x%02x on=%u ms off=%u ms irq=%u ms",
                 pi.pwron_src, pi.pwroff_src, pi.on_level_ms, pi.off_level_ms, pi.irq_level_ms);
    }
    nightsleep_boot(); /* woken from the night's deep sleep? (ADR 0025) */
    ESP_ERROR_CHECK(board_keys_init());
    power_init();
    ESP_ERROR_CHECK(board_rtc_init());
    ESP_LOGI(TAG, "reset reason: %s", reset_reason_name(esp_reset_reason()));
    crashinfo_boot();
    save_data_t saved;
    const bool have_save = persist_init(&saved, save_now);
    clock_init(have_save ? saved.saved_utc : 0);
    g_boardcheck_boot.imu = board_imu_init();
    ESP_LOGI(TAG, "imu init: %s", esp_err_to_name(g_boardcheck_boot.imu));
    g_boardcheck_boot.audio = board_audio_init(16000);
    ESP_LOGI(TAG, "audio init: %s", esp_err_to_name(g_boardcheck_boot.audio));
#if CONFIG_KUBOLI_MICROPHONE
    ESP_LOGI(TAG, "voice init: %s (VOICE TRIAL, ADR 0029)", esp_err_to_name(voice_init()));
#endif

    update_boot(); /* what the last firmware left: an update's result, a quiet start */
    /* the panel stays dark until the first picture is drawn (no white flash), on a quiet start
     * until a key (ADR 0021/0025) */
    const bool quiet = update_quiet_start() || nightsleep_quiet_start();
    board_display_start_dark(true);
    lv_display_t *disp = NULL;
    err = board_display_init(&disp);
    ESP_LOGI(TAG, "display init: %s", esp_err_to_name(err));
    lv_log_register_print_cb(lvgl_log); /* the watchdog note shows the last LVGL warning */
    const esp_err_t terr = err == ESP_OK ? board_touch_init(disp, NULL) : err;
    ESP_LOGI(TAG, "touch init: %s", esp_err_to_name(terr));
    g_boardcheck_boot.display = err;
    g_boardcheck_boot.touch = terr;
#if CONFIG_KUBOLI_DEV_COMMANDS
    if (err == ESP_OK && board_display_lock(1000)) { /* drawing counts for the self-test */
        perf_attach(disp);
        board_display_unlock();
    }
#endif

    /* hold KEY3 while booting; not when KEY3 woke it from the night (a child holding it) */
    const bool diag = board_key_pressed(BOARD_KEY_3) && !nightsleep_woken_by_key();
    if (diag && err == ESP_OK) {
        board_display_set_on(true);
    }
    s_game = !diag && err == ESP_OK;
    s_sounds = xQueueCreate(4, sizeof(ui_sound_t));
#if CONFIG_KUBOLI_MICROPHONE
    xTaskCreate(sound_task, "sound", 12288, NULL, 4, NULL); /* MultiNet runs here as well */
#else
    xTaskCreate(sound_task, "sound", 4096, NULL, 4, NULL); /* 3 KB overflowed opening audio */
#endif
    xTaskCreate(input_task, "input", 4096, NULL, 5, NULL);
    if (!s_game) {
        ESP_LOGI(TAG, "diagnostic mode");
        diag_run(terr == ESP_OK);
    }

    const ui_platform_t platform = {
        .now_utc = plat_now,
        .set_brightness = plat_brightness,
        .set_display_on = plat_display_on,
        .play_sound = plat_sound,
        .set_utc = plat_set_utc,
        .set_volume = plat_volume,
        .state_changed = plat_state_changed,
        .settings_changed = plat_settings_changed,
        .trace = plat_trace,
        .set_still = plat_still,
        .firmware_version = plat_firmware_version,
        .update_result = plat_update_result,
        .update_files = plat_update_files,
        .update_prepare = plat_update_prepare,
        .update_progress = plat_update_progress,
        .update_keep = plat_update_keep,
        .update_tonight = plat_update_tonight,
        .update_switch = plat_update_switch,
#if CONFIG_KUBOLI_DEV_COMMANDS
        .admin_page = true,
        .diag_info = plat_diag_info,
        .toggle_power_log = plat_toggle_power_log,
        .toggle_power_save = plat_toggle_power_save,
#endif
    };
    const ui_settings_t settings =
        have_save ? from_save(&saved.settings) : (ui_settings_t)UI_SETTINGS_DEFAULT;
    if (board_display_lock(0)) {
        ui_init(&platform, &settings, have_save ? &saved.pet : NULL);
        if (!have_save) {
            persist_pet_changed(ui_pet_state()); /* a new pet: keep it from the start */
            const save_settings_t s = to_save(&settings);
            persist_settings_changed(&s);
        }
        /* after an update Kuboli sleeps on (ADR 0021); after the night's deep sleep the timer
         * wakes him quietly (ADR 0025) */
        if (quiet) {
            ui_set_screen_on(false);
        } else {
            board_display_set_on(true); /* lit once the first picture is drawn */
        }
        s_wake_key = nightsleep_take_key(); /* the key that woke it counts as pressed */
        s_ui_ready = true;
        board_display_unlock();
    }
    persist_start();
    power_start();
    if (nightsleep_wake_note()) {
        power_event("%s", nightsleep_wake_note());
    }
    char wake[96];
    for (int i = 0; nightsleep_history(i, wake, sizeof(wake)) > 0; i++) {
        power_event("%s", wake);
    }
    usbcmd_start(set_utc_from_usb, save_now);
    /* the save game is loaded and the UI runs: a freshly updated app confirms itself here, else
     * the bootloader returns to the previous one after a reset (ADR 0021); harmless otherwise */
    const esp_err_t valid = esp_ota_mark_app_valid_cancel_rollback();
    ESP_LOGI(TAG, "game started (app %s, confirm: %s)", esp_ota_get_running_partition()->label,
             esp_err_to_name(valid));
}
