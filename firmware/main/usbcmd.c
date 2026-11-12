#include "usbcmd.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "board_display.h"
#include "board_imu.h"
#include "board_keys.h"
#include "board_pins.h"
#include "board_pmu.h"
#include "boardcheck.h"
#include "crashinfo.h"
#include "deepexp.h"
#include "driver/gpio.h"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_pm.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "inject.h"
#include "lvgl.h"
#include "measure.h"
#include "perf.h"
#include "pet_core.h"
#include "power.h"
#include "powerlog.h"
#include "sdkconfig.h"
#include "timeutil.h"
#include "ui.h"

static const char *TAG = "usbcmd";

#define CMD_LINE_MAX 48
#define UTC_MIN 1767225600LL /* 2026-01-01 00:00 UTC */
#define UTC_MAX 4102444799LL /* 2099-12-31 23:59:59 UTC */

static void (*s_set_utc)(int64_t utc);
static int64_t (*s_now_utc)(void);

static void report(const char *what, int64_t utc)
{
    const timeutil_civil_t c = timeutil_from_utc(utc);
    ESP_LOGI(TAG, "OK %s %lld = %04d-%02u-%02u %02u:%02u:%02u UTC", what, (long long)utc,
             (int)c.year, c.month, c.day, c.hour, c.minute, c.second);
}

static void append(char *buf, size_t cap, size_t *len, const char *fmt, ...)
{
    if (*len >= cap) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(buf + *len, cap - *len, fmt, ap);
    va_end(ap);
    *len = n < 0 ? cap : *len + (size_t)n;
}

/* One evening of the star diary, e.g. "2026-10-28 no star: sad from 15:40 (sat fun!), low at
 * bedtime (energy)"; "!" marks a need that was very low. */
static void report_diary_day(const pet_diary_day_t *e)
{
    static const char *const k_need[PET_NEED_COUNT] = {"sat", "energy", "fun", "hyg"};
    char buf[160];
    size_t len = 0;
    const timeutil_civil_t c = timeutil_from_utc((int64_t)e->day * 86400);
    append(buf, sizeof(buf), &len, "%04d-%02u-%02u ", (int)c.year, c.month, c.day);
    if (e->flags & PET_DIARY_STAR) {
        append(buf, sizeof(buf), &len, "star");
    } else if (e->flags & PET_DIARY_FULL) {
        append(buf, sizeof(buf), &len, "earned, but %u stars were waiting",
               (unsigned)PET_STAR_PENDING_MAX);
    } else {
        append(buf, sizeof(buf), &len, "no star:");
    }
    if (e->flags & PET_DIARY_SAD) {
        append(buf, sizeof(buf), &len, "%s sad from %02u:%02u (",
               e->flags & (PET_DIARY_STAR | PET_DIARY_FULL) ? ", comforted:" : "", e->sad_min / 60u,
               e->sad_min % 60u);
        const char *sep = "";
        for (int n = 0; n < PET_NEED_COUNT; n++) {
            if ((e->sad_needs >> n) & 1u) {
                append(buf, sizeof(buf), &len, "%s%s%s", sep, k_need[n],
                       (e->sad_needs >> (4 + n)) & 1u ? "!" : "");
                sep = " ";
            }
        }
        append(buf, sizeof(buf), &len, ")");
    }
    if (e->flags & PET_DIARY_UNCARED) {
        append(buf, sizeof(buf), &len, " no care");
    }
    if (e->flags & PET_DIARY_LOW) {
        append(buf, sizeof(buf), &len, " low at bedtime (");
        const char *sep = "";
        for (int n = 0; n < PET_NEED_COUNT; n++) {
            if ((e->low_needs >> n) & 1u) {
                append(buf, sizeof(buf), &len, "%s%s", sep, k_need[n]);
                sep = " ";
            }
        }
        append(buf, sizeof(buf), &len, ")");
    }
    ESP_LOGI(TAG, "DIARY %s", buf);
}

#if CONFIG_KUBOLI_DEV_COMMANDS
/* Developer commands (phase 8 measurements and tests): only in a developer build
 * (tools/build.sh --dev). They act until the next reset, e.g. CHARGE 0 stops charging, so a
 * child's device does not have them (finding B4, docs/security-report.md). */
/* Numbers of a command line, all within -lim..lim; false if anything else is in it. */
static bool numbers(const char *args, int count, long *v, long lim)
{
    const char *p = args;
    for (int i = 0; i < count; i++) {
        char *end = NULL;
        if (*p != ' ') {
            return false;
        }
        v[i] = strtol(p + 1, &end, 10);
        if (end == p + 1 || v[i] < -lim || v[i] > lim) {
            return false;
        }
        p = end;
    }
    return *p == 0;
}

static bool on_screen(long x, long y)
{
    return x >= 0 && x < 480 && y >= 0 && y < 480;
}

/* the finger from a to b in ms, a point every 20 ms like a finger (it is down already) */
static void glide(long ax, long ay, long bx, long by, long ms)
{
    const long steps = ms / 20 > 0 ? ms / 20 : 1;
    for (long i = 1; i <= steps; i++) {
        vTaskDelay(pdMS_TO_TICKS(20));
        inject_touch(true, (int16_t)(ax + (bx - ax) * i / steps),
                     (int16_t)(ay + (by - ay) * i / steps));
    }
}

static void lift(void)
{
    vTaskDelay(pdMS_TO_TICKS(20));
    inject_touch(false, 0, 0); /* lifted where it was */
}

/* Board self-test inputs (ADR 0019 step 9): touches, position and keys as if from outside. */
static bool handle_inject(const char *line)
{
    long v[7];
    if (strncmp(line, "TAP", 3) == 0 && numbers(line + 3, 2, v, 479) && on_screen(v[0], v[1])) {
        inject_touch(true, (int16_t)v[0], (int16_t)v[1]);
        vTaskDelay(pdMS_TO_TICKS(120)); /* a finger's tap; LVGL sees it even when busy */
        inject_touch(false, 0, 0);      /* lifted where it was */
        ESP_LOGI(TAG, "OK TAP %ld %ld", v[0], v[1]);
        return true;
    }
    if (strncmp(line, "HOLD", 4) == 0 && numbers(line + 4, 3, v, 10000) && on_screen(v[0], v[1]) &&
        v[2] > 0) {
        inject_touch(true, (int16_t)v[0], (int16_t)v[1]);
        vTaskDelay(pdMS_TO_TICKS(v[2]));
        inject_touch(false, 0, 0); /* lifted where it was */
        ESP_LOGI(TAG, "OK HOLD %ld %ld %ld", v[0], v[1], v[2]);
        return true;
    }
    if (strncmp(line, "DRAG", 4) == 0 && numbers(line + 4, 5, v, 10000) && on_screen(v[0], v[1]) &&
        on_screen(v[2], v[3]) && v[4] >= 20) {
        inject_touch(true, (int16_t)v[0], (int16_t)v[1]);
        glide(v[0], v[1], v[2], v[3], v[4]);
        lift();
        ESP_LOGI(TAG, "OK DRAG %ld %ld %ld %ld %ld", v[0], v[1], v[2], v[3], v[4]);
        return true;
    }
    /* RUB x0 y0 x y dx n ms: from x0 y0 (a button) to x y, there n strokes to x+dx and x-dx
     * (washing, brushing), all in ms */
    if (strncmp(line, "RUB", 3) == 0 && numbers(line + 3, 7, v, 10000) && on_screen(v[0], v[1]) &&
        on_screen(v[2] - v[4], v[3]) && on_screen(v[2] + v[4], v[3]) && v[5] >= 1 && v[5] <= 100 &&
        v[6] >= 20 * (v[5] + 1)) {
        const long seg = v[6] / (v[5] + 1);
        inject_touch(true, (int16_t)v[0], (int16_t)v[1]);
        glide(v[0], v[1], v[2], v[3], seg);
        long x = v[2];
        for (long i = 0; i < v[5]; i++) {
            const long to = v[2] + (i % 2 ? -v[4] : v[4]);
            glide(x, v[3], to, v[3], seg);
            x = to;
        }
        lift();
        ESP_LOGI(TAG, "OK RUB %ld strokes %ld ms", v[5], v[6]);
        return true;
    }
    if (strncmp(line, "TILT", 4) == 0 && numbers(line + 4, 4, v, 60000) && labs(v[0]) <= 4000 &&
        labs(v[1]) <= 4000 && labs(v[2]) <= 4000 && v[3] > 0) {
        inject_tilt((int16_t)v[0], (int16_t)v[1], (int16_t)v[2], (uint32_t)v[3]);
        ESP_LOGI(TAG, "OK TILT %ld %ld %ld %ld", v[0], v[1], v[2], v[3]);
        return true;
    }
    if (strncmp(line, "KEY", 3) == 0 && numbers(line + 3, 2, v, 10000) && v[0] >= 0 &&
        v[0] < BOARD_KEY_COUNT && v[1] > 0) {
        inject_key((int)v[0], (uint32_t)v[1]);
        ESP_LOGI(TAG, "OK KEY %ld %ld", v[0], v[1]);
        return true;
    }
    if (strcmp(line, "PERF START") == 0 || strcmp(line, "PERF?") == 0) {
        perf_t p;
        if (!perf_read(&p, line[4] == ' ')) {
            ESP_LOGW(TAG, "ERR PERF display busy");
        } else if (line[4] == ' ') {
            ESP_LOGI(TAG, "OK PERF START");
        } else {
            ESP_LOGI(TAG,
                     "OK PERF frames %lu px %llu refr_us %llu flush_us %llu max_us %lu us %lld",
                     (unsigned long)p.frames, (unsigned long long)p.px,
                     (unsigned long long)p.refr_us, (unsigned long long)p.flush_us,
                     (unsigned long)p.max_refr_us, (long long)p.elapsed_us);
        }
        return true;
    }
    if (strcmp(line, "SCREEN?") == 0) {
        ESP_LOGI(TAG, "OK SCREEN %s, view %s, buttons %s", ui_screen_is_on() ? "on" : "off",
                 ui_view(), ui_controls_shown() ? "shown" : "hidden");
        return true;
    }
    return false;
}

static bool handle_dev(const char *line)
{
    if (strcmp(line, "SELFTEST") == 0) { /* board self-test (ADR 0019 step 9) */
        boardcheck_run();
        return true;
    }
    if (handle_inject(line)) {
        return true;
    }
    if (strcmp(line, "SLEEPUSB 1") == 0 || strcmp(line, "SLEEPUSB 0") == 0) { /* measurement */
        power_test_sleep_on_usb(line[9] == '1');
        ESP_LOGI(TAG, "OK SLEEPUSB %c", line[9]);
        return true;
    }
    if (strcmp(line, "CHARGE 1") == 0 || strcmp(line, "CHARGE 0") == 0) { /* measurement */
        ESP_LOGI(TAG, "OK CHARGE %c: %s", line[7],
                 esp_err_to_name(board_pmu_set_charging(line[7] == '1')));
        return true;
    }
    if (strcmp(line, "MEASURE") == 0) { /* power measurement with a USB meter (measure.h) */
        measure_start();
        ESP_LOGI(TAG, "OK MEASURE");
        return true;
    }
    if (strcmp(line, "ALDO1 0") == 0 || strcmp(line, "ALDO1 1") == 0) { /* phase 8 test */
        const esp_err_t err = board_pmu_set_aldo1(line[6] == '1');
        uint8_t dcdc = 0, ldo0 = 0, ldo1 = 0;
        board_pmu_rails(&dcdc, &ldo0, &ldo1);
        ESP_LOGI(TAG, "%s %s: DCDC 0x%02x LDO 0x%02x 0x%02x", err == ESP_OK ? "OK" : "ERR", line,
                 dcdc, ldo0, ldo1);
        return true;
    }
    /* idle current test (issue #26): the IMU's Wake on Motion. WOM 1 on (100 mg), WOM 0 off,
     * WOM? the INT2 line, whether a movement was seen (reading it sets INT2 low again) */
    if (strcmp(line, "WOM 1") == 0 || strcmp(line, "WOM 0") == 0) {
        const gpio_config_t io = {.pin_bit_mask = 1ULL << BOARD_IMU_INT2_GPIO,
                                  .mode = GPIO_MODE_INPUT};
        gpio_config(&io);
        const esp_err_t err = board_imu_wom(line[4] == '1', 100);
        ESP_LOGI(TAG, "%s WOM %c: %s, INT2 %d", err == ESP_OK ? "OK" : "ERR", line[4],
                 esp_err_to_name(err), gpio_get_level(BOARD_IMU_INT2_GPIO));
        return true;
    }
    if (strcmp(line, "WOM?") == 0) {
        const int before = gpio_get_level(BOARD_IMU_INT2_GPIO);
        const bool moved = board_imu_wom_event();
        ESP_LOGI(TAG, "OK WOM? INT2 %d, moved %d, INT2 now %d", before, moved,
                 gpio_get_level(BOARD_IMU_INT2_GPIO));
        return true;
    }
    if (strcmp(line, "RAILS 0") == 0) { /* phase 8 test: unused PMU outputs off */
        const esp_err_t err = board_pmu_unused_rails_off();
        uint8_t dcdc = 0, ldo0 = 0, ldo1 = 0, pwm = 0;
        board_pmu_rails(&dcdc, &ldo0, &ldo1);
        board_pmu_dcdc_pwm(&pwm);
        ESP_LOGI(TAG, "%s RAILS 0: DCDC 0x%02x LDO 0x%02x 0x%02x PWM 0x%02x",
                 err == ESP_OK ? "OK" : "ERR", dcdc, ldo0, ldo1, pwm);
        return true;
    }
    if (strcmp(line, "LOG") == 0) { /* developer builds only: the log is switched on there */
        powerlog_dump();            /* the battery log from the TF card, line by line */
        return true;
    }
    if (strcmp(line, "LOG ON") == 0) { /* a discharge curve without the admin page */
        if (!powerlog_enabled()) {
            powerlog_toggle(s_now_utc);
        }
        ESP_LOGI(TAG, "OK LOG ON");
        return true;
    }
    if (strcmp(line, "WOMSLEEP 0") == 0 || strcmp(line, "WOMSLEEP 1") == 0) { /* issue #26 */
        power_set_wom_sleep(line[9] == '1');
        ESP_LOGI(TAG, "OK WOMSLEEP %c", line[9]);
        return true;
    }
    if (strncmp(line, "DEEPEXP", 7) == 0) { /* issue #26: the ESP32's real deep sleep */
        const char *arg = line + 7;
        uint32_t period_s = 0; /* DEEPEXP: every 30 min; DEEPEXP 60: a quick test */
        if (*arg == ' ') {
            char *end = NULL;
            const unsigned long v = strtoul(arg + 1, &end, 10);
            if (end == arg + 1 || *end != '\0' || v < 10 || v > 86400) {
                ESP_LOGW(TAG, "ERR DEEPEXP: 10..86400 s");
                return true;
            }
            period_s = (uint32_t)v;
        } else if (*arg != '\0') {
            return false;
        }
        ESP_LOGW(TAG, "ERR DEEPEXP: %s", esp_err_to_name(deepexp_start(period_s)));
        return true; /* only reached when refused */
    }
    if (strcmp(line, "LOG CLEAR") == 0) { /* next discharge test starts with an empty file */
        powerlog_clear();
        return true;
    }
    if (strcmp(line, "DEEP") == 0) { /* tests: deep sleep at the next check, once it is dark */
        power_deep_soon();
        ESP_LOGI(TAG, "OK DEEP");
        return true;
    }
    return false;
}
#endif

/* The line comes from the cable: untrusted, parsed strictly. */
static void handle(const char *line)
{
#if CONFIG_KUBOLI_DEV_COMMANDS
    if (handle_dev(line)) {
        return;
    }
#endif
    if (strcmp(line, "TIME?") == 0) {
        report("TIME", s_now_utc());
        return;
    }
    if (strncmp(line, "TIME ", 5) == 0) {
        const char *num = line + 5;
        bool digits = *num != 0;
        for (const char *p = num; *p; p++) {
            digits &= isdigit((unsigned char)*p) != 0;
        }
        const long long v = digits && strlen(num) <= 12 ? strtoll(num, NULL, 10) : -1;
        if (v < UTC_MIN || v > UTC_MAX) {
            ESP_LOGW(TAG, "ERR TIME out of range (2026..2099 as unix seconds)");
            return;
        }
        s_set_utc(v);
        report("TIME SET", v);
        return;
    }
    if (strcmp(line, "STATE") == 0) { /* why no star? (2026-10-29): the pet's day as saved */
        if (board_display_lock(1000)) {
            const pet_state_t p = *ui_pet_state(); /* a copy: log outside the lock */
            board_display_unlock();
            for (int i = PET_DIARY_DAYS - 1; i >= 0; i--) { /* oldest first */
                if (p.diary[i].flags) {
                    report_diary_day(&p.diary[i]);
                }
            }
            ESP_LOGI(TAG,
                     "OK STATE needs %u/%u/%u/%u %% (sat/energy/fun/hyg), asleep %u, "
                     "today sad %u (from %02u:%02u) cared %u, stars %u waiting %u, teeth due %u",
                     pet_need_percent(&p, PET_NEED_SATIETY), pet_need_percent(&p, PET_NEED_ENERGY),
                     pet_need_percent(&p, PET_NEED_FUN), pet_need_percent(&p, PET_NEED_HYGIENE),
                     p.asleep, p.day_sad, p.day_sad_min / 60u, p.day_sad_min % 60u, p.day_cared,
                     p.stars, p.star_pending, p.teeth_due);
        }
        return;
    }
    if (strcmp(line, "PM") == 0) { /* time awake vs. light sleep since boot, power locks */
        esp_pm_dump_locks(stdout);
        ESP_LOGI(TAG, "OK PM");
        return;
    }
    if (strcmp(line, "MEM") == 0) { /* free memory now and at its lowest since the start */
        lv_mem_monitor_t lv = {0};
        if (board_display_lock(1000)) {
            lv_mem_monitor(&lv);
            board_display_unlock();
        }
        ESP_LOGI(TAG,
                 "OK MEM internal %u KB free, lowest %u KB, largest block %u KB; DMA %u KB "
                 "free, lowest %u KB, largest block %u KB; PSRAM %u KB free, lowest %u KB; "
                 "LVGL %u of %u KB, peak %u KB",
                 (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
                 (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024),
                 (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024),
                 (unsigned)(heap_caps_get_free_size(MALLOC_CAP_DMA) / 1024),
                 (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_DMA) / 1024),
                 (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_DMA) / 1024),
                 (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
                 (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM) / 1024),
                 (unsigned)((lv.total_size - lv.free_size) / 1024),
                 (unsigned)(lv.total_size / 1024), (unsigned)(lv.max_used / 1024));
        return;
    }
    if (strcmp(line, "EVENTS") == 0) {
        power_dump_events();
        ESP_LOGI(TAG, "OK EVENTS");
        return;
    }
    if (strcmp(line, "PIN OFF") == 0) { /* forgotten PIN: only with a cable and a PC (user) */
        if (board_display_lock(1000)) {
            ui_pin_reset();
            board_display_unlock();
            ESP_LOGI(TAG, "OK PIN OFF");
        } else {
            ESP_LOGW(TAG, "ERR PIN OFF busy");
        }
        return;
    }
    if (strcmp(line, "CRASH") == 0) { /* the watchdog note from before the last reset */
        ESP_LOGI(TAG, "CRASH %s", crashinfo_last());
        ESP_LOGI(TAG, "CRASH backtrace %s", crashinfo_backtrace());
        ESP_LOGI(TAG, "OK CRASH");
        return;
    }
    ESP_LOGW(TAG, "ERR unknown command");
}

static void usbcmd_task(void *arg)
{
    (void)arg;
    char line[CMD_LINE_MAX];
    size_t n = 0;
    bool overflow = false;
    for (;;) {
        uint8_t c;
        if (usb_serial_jtag_read_bytes(&c, 1, portMAX_DELAY) != 1) {
            continue;
        }
        if (c == '\r' || c == '\n') {
            if (n > 0 && !overflow) {
                line[n] = 0;
                handle(line);
            } else if (overflow) {
                ESP_LOGW(TAG, "ERR line too long");
            }
            n = 0;
            overflow = false;
        } else if (n + 1 < sizeof(line) && c >= 0x20 && c < 0x7F) {
            line[n++] = (char)c;
        } else {
            overflow = true;
        }
    }
}

void usbcmd_start(void (*set_utc)(int64_t utc), int64_t (*now_utc)(void))
{
    s_set_utc = set_utc;
    s_now_utc = now_utc;
    usb_serial_jtag_driver_config_t cfg = {.rx_buffer_size = 128, .tx_buffer_size = 256};
    const esp_err_t err = usb_serial_jtag_driver_install(&cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "driver: %s", esp_err_to_name(err));
        return;
    }
    /* the console through the driver too: written past it, a short reply stayed in the USB
     * buffer while the screen was dark until more output followed (2026-11-03) */
    usb_serial_jtag_vfs_use_driver();
    xTaskCreate(usbcmd_task, "usbcmd", 4096, NULL, 2, NULL); /* 4 KB: STATE copies the pet */
}
