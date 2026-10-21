/* Test harness of the PC simulator (ADR 0019): platform, virtual finger and clock, and the
 * runner that starts every test in its own process. */
#define _GNU_SOURCE
#include "sim.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "png_write.h"
#include "sim_check.h"

/* ---- platform --------------------------------------------------------------------------------
 */

static struct {
    int64_t utc_base;   /* simulated UTC at sim_ms == 0 */
    uint32_t sim_ms;    /* simulated milliseconds since start */
    uint8_t brightness; /* last value the UI asked for */
    bool display_on;
    lv_point_t finger; /* virtual touch */
    bool finger_down;
    const char *out_dir; /* PNG output, NULL = none */
    const char *test;    /* the running test */
    int failures;
    char trace[16384];
} g = {.brightness = 255, .display_on = true};

static uint32_t tick_cb(void)
{
    return g.sim_ms;
}

static int64_t plat_now(void *ctx)
{
    (void)ctx;
    return g.utc_base + (int64_t)g.sim_ms / 1000;
}

static void plat_brightness(void *ctx, uint8_t level)
{
    (void)ctx;
    g.brightness = level;
}

static void plat_display_on(void *ctx, bool on)
{
    (void)ctx;
    g.display_on = on;
}

static void plat_trace(void *ctx, const char *event)
{
    (void)ctx;
    printf("ui: %s\n", event);
    const size_t n = strlen(g.trace);
    if (n + strlen(event) + 2 < sizeof(g.trace)) {
        snprintf(g.trace + n, sizeof(g.trace) - n, "%s\n", event);
    }
}

static void plat_sound(void *ctx, ui_sound_t s)
{
    static const char *const names[UI_SOUND_COUNT] = {"ok",   "no",  "happy", "giggle",
                                                      "call", "sad", "alarm", "star"};
    char line[32];
    snprintf(line, sizeof(line), "sound %s", s < UI_SOUND_COUNT ? names[s] : "?");
    plat_trace(ctx, line);
}

static void plat_set_utc(void *ctx, int64_t utc)
{
    (void)ctx;
    g.utc_base = utc - (int64_t)g.sim_ms / 1000;
    printf("clock set to %lld\n", (long long)utc);
}

static void plat_diag_info(void *ctx, char *buf, size_t len)
{
    (void)ctx;
    /* as long as the board's text (main.c plat_diag_info), so the admin page layout is tested */
    snprintf(
        buf, len,
        "FW sim (LVGL %d.%d.%d)  Akku 4036 mV 81%% (USB)\nRAM frei 148 KB  PSRAM frei 7300 KB\n"
        "Neustart: Watchdog  Gespeichert: 12\nAkku-Log: an  Stromsparen: an\n"
        "WDT hing: input IDLE0 | lief: taskLVGL IDLE1 | LVGL: No memory: 98x22, cf: 16",
        LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH);
}

const ui_platform_t sim_platform = {
    .diag_info = plat_diag_info,
    .set_utc = plat_set_utc,
    .now_utc = plat_now,
    .set_brightness = plat_brightness,
    .set_display_on = plat_display_on,
    .play_sound = plat_sound,
    .trace = plat_trace,
};

/* ---- time and input ------------------------------------------------------------------------- */

static uint16_t fb[W * H];

static void flush_cb(lv_display_t *d, const lv_area_t *area, uint8_t *px)
{
    (void)area;
    (void)px;
    lv_display_flush_ready(d);
}

void run_for(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 5) {
        g.sim_ms += 5;
        lv_timer_handler();
    }
    lv_refr_now(NULL);
}

void at(int64_t utc)
{
    g.utc_base = utc - (int64_t)g.sim_ms / 1000;
}

int64_t sim_now(void)
{
    return plat_now(NULL);
}

static void finger_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    data->point = g.finger;
    data->state = g.finger_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void press(int32_t x, int32_t y)
{
    g.finger = (lv_point_t){x, y};
    g.finger_down = true;
}

void release(void)
{
    g.finger_down = false;
}

void tap(int32_t x, int32_t y)
{
    press(x, y);
    run_for(80);
    release();
    run_for(40);
}

/* Drags the virtual finger from a to b in steps, like a child pulling something across. */
void drag(lv_point_t a, lv_point_t b, uint32_t ms, bool up)
{
    press(a.x, a.y);
    run_for(60);
    for (uint32_t t = 0; t <= ms; t += 20) {
        g.finger.x = a.x + (b.x - a.x) * (int32_t)t / (int32_t)ms;
        g.finger.y = a.y + (b.y - a.y) * (int32_t)t / (int32_t)ms;
        run_for(20);
    }
    if (up) {
        release();
        run_for(40);
    }
}

/* Moves the pressed virtual finger on to b. */
void move_to(lv_point_t b, uint32_t ms)
{
    const lv_point_t a = g.finger;
    for (uint32_t t = 20; t <= ms; t += 20) {
        g.finger.x = a.x + (b.x - a.x) * (int32_t)t / (int32_t)ms;
        g.finger.y = a.y + (b.y - a.y) * (int32_t)t / (int32_t)ms;
        run_for(20);
    }
}

void hold_bar(void)
{
    run_for(300);
    press(240, 64);
    run_for(3300);
    release();
    run_for(300);
}

void tilt_for(int16_t x, int16_t y, int16_t z, uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 100) {
        ui_input_tilt(x, y, z);
        run_for(100);
    }
}

bool sim_display_on(void)
{
    return g.display_on;
}

uint8_t sim_brightness(void)
{
    return g.brightness;
}

/* ---- state ---------------------------------------------------------------------------------- */

pet_state_t pet_with(int64_t age_days, int sat, int energy, int fun, int hyg, bool asleep)
{
    pet_state_t s = *ui_pet_state();
    s.unhatched = 0;                               /* a Kuboli that has left its gift box */
    s.hatch_utc = SCENE_T0 - (age_days + 3) * DAY; /* no birthday unless a test sets one */
    s.age_s = age_days * DAY;
    s.grown = 0; /* stage from the age (old rule): tests pick baby, child or adult by age */
    s.need[PET_NEED_SATIETY] = sat * 1000;
    s.need[PET_NEED_ENERGY] = energy * 1000;
    s.need[PET_NEED_FUN] = fun * 1000;
    s.need[PET_NEED_HYGIENE] = hyg * 1000;
    s.asleep = asleep;
    s.dizzy_until_utc = 0;
    s.comfort_ready_utc = INT64_MAX; /* keep tests free of the comfort bonus */
    s.last_utc = plat_now(NULL);
    return s;
}

void set_pet(const pet_state_t *s)
{
    ui_debug_set_state(s);
}

/* ---- output and checks ---------------------------------------------------------------------- */

void sim_fail(const char *file, int line, const char *fmt, ...)
{
    const char *base = strrchr(file, '/');
    if (line > 0) {
        fprintf(stderr, "FAIL %s:%d: ", base ? base + 1 : file, line);
    } else { /* an automatic check: file is the screenshot */
        fprintf(stderr, "FAIL [%s] ", file);
    }
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    g.failures++;
}

void shot(const char *name)
{
    lv_refr_now(NULL);
    sim_check_screen(name);
    if (!g.out_dir) {
        return;
    }
    static uint8_t rgb[W * H * 3];
    const uint32_t level = g.display_on ? g.brightness : 0;
    for (int i = 0; i < W * H; i++) {
        const uint16_t c = fb[i];
        rgb[i * 3 + 0] = (uint8_t)((((c >> 11) & 0x1F) * 255 / 31) * level / 255);
        rgb[i * 3 + 1] = (uint8_t)((((c >> 5) & 0x3F) * 255 / 63) * level / 255);
        rgb[i * 3 + 2] = (uint8_t)(((c & 0x1F) * 255 / 31) * level / 255);
    }
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.png", g.out_dir, name);
    if (png_write_rgb(path, rgb, W, H) != 0) {
        sim_fail(__FILE__, __LINE__, "cannot write %s", path);
    }
}

void trace_clear(void)
{
    g.trace[0] = '\0';
}

bool traced(const char *event)
{
    char line[128];
    snprintf(line, sizeof(line), "%s\n", event);
    for (const char *p = strstr(g.trace, line); p; p = strstr(p + 1, line)) {
        if (p == g.trace || p[-1] == '\n') {
            return true;
        }
    }
    return false;
}

const char *trace_text(void)
{
    return g.trace;
}

/* LVGL warnings fail the test (e.g. "No memory", the board had them) */
static void lvgl_log(lv_log_level_t level, const char *buf)
{
    fputs(buf, stderr);
    if (level >= LV_LOG_LEVEL_WARN) {
        sim_fail("lvgl", 0, "LVGL warning: %s", buf);
    }
}

/* ---- runner --------------------------------------------------------------------------------- */

#define MAX_TESTS 256
static struct {
    const char *name;
    sim_test_fn_t fn;
} s_tests[MAX_TESTS];
static int s_count;

void sim_register(const char *name, sim_test_fn_t fn)
{
    if (s_count < MAX_TESTS) {
        s_tests[s_count].name = name;
        s_tests[s_count].fn = fn;
        s_count++;
    }
}

static void headless_init(void)
{
    lv_init();
    lv_log_register_print_cb(lvgl_log);
    lv_tick_set_cb(tick_cb);
    lv_display_t *d = lv_display_create(W, H);
    lv_display_set_buffers(d, fb, NULL, sizeof(fb), LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(d, flush_cb);
    lv_indev_t *finger = lv_indev_create();
    lv_indev_set_type(finger, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(finger, finger_read);
    g.utc_base = SCENE_T0;
    lv_rand_set_seed(1); /* reproducible blink timing */
    /* tests run in UTC (fixed offset 0) so their times are easy to read */
    const ui_settings_t settings = {.auto_dst = false,
                                    .fixed_offset_min = 0,
                                    .night_start_min = 19 * 60 + 30,
                                    .night_end_min = 7 * 60,
                                    .volume = 60};
    ui_init(&sim_platform, &settings, NULL);
    ui_debug_blink(false); /* screenshots must not catch a blink */
}

static int run_one(int i)
{
    g.test = s_tests[i].name;
    headless_init();
    s_tests[i].fn();
    sim_check_end();
    return g.failures ? 1 : 0;
}

static double mono_s(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static bool selected(const char *name, int argc, char **filters)
{
    if (argc == 0) {
        return true;
    }
    for (int i = 0; i < argc; i++) {
        if (strstr(name, filters[i])) {
            return true;
        }
    }
    return false;
}

static void dump(FILE *f)
{
    rewind(f);
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        fwrite(buf, 1, n, stdout);
    }
}

/* kuboli_sim --test [-j N] [-v] [--out DIR] [NAME...]: runs the tests whose names contain one
 * of NAME (all without), each in its own process, N at a time */
int sim_run_tests(int argc, char **argv)
{
    int jobs = (int)sysconf(_SC_NPROCESSORS_ONLN);
    bool verbose = false, list = false;
    char *filters[64];
    int nf = 0;
    for (int i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "-j") && i + 1 < argc) {
            jobs = atoi(argv[++i]);
        } else if (!strcmp(argv[i], "-v")) {
            verbose = true;
        } else if (!strcmp(argv[i], "--list")) {
            list = true;
        } else if (!strcmp(argv[i], "--out") && i + 1 < argc) {
            g.out_dir = argv[++i];
            if (mkdir(g.out_dir, 0755) != 0 && errno != EEXIST) {
                perror(g.out_dir);
                return 2;
            }
        } else if (nf < 64) {
            filters[nf++] = argv[i];
        }
    }
    if (jobs < 1) {
        jobs = 1;
    }
    if (list) {
        for (int i = 0; i < s_count; i++) {
            if (selected(s_tests[i].name, nf, filters)) {
                puts(s_tests[i].name);
            }
        }
        return 0;
    }
    struct {
        pid_t pid;
        FILE *log;
        double start;
    } run[MAX_TESTS] = {0};
    int next = 0, running = 0, failed = 0, passed = 0;
    const double t0 = mono_s();
    fflush(stdout);
    for (;;) {
        while (running < jobs && next < s_count) {
            const int i = next++;
            if (!selected(s_tests[i].name, nf, filters)) {
                continue;
            }
            run[i].log = tmpfile();
            run[i].start = mono_s();
            const pid_t pid = fork();
            if (pid == 0) {
                dup2(fileno(run[i].log), STDOUT_FILENO);
                dup2(fileno(run[i].log), STDERR_FILENO);
                setvbuf(stdout, NULL, _IOLBF, 0);
                const int rc = run_one(i);
                fflush(stdout);
                fflush(stderr);
                _exit(rc);
            }
            run[i].pid = pid;
            running++;
        }
        if (running == 0) {
            break;
        }
        int status;
        const pid_t pid = wait(&status);
        if (pid < 0) {
            break;
        }
        running--;
        for (int i = 0; i < s_count; i++) {
            if (run[i].pid != pid) {
                continue;
            }
            const bool ok = WIFEXITED(status) && WEXITSTATUS(status) == 0;
            const double secs = mono_s() - run[i].start;
            if (ok) {
                passed++;
                printf("ok    %-28s %5.1f s\n", s_tests[i].name, secs);
            } else {
                failed++;
                printf("FAIL  %-28s %5.1f s", s_tests[i].name, secs);
                if (WIFSIGNALED(status)) {
                    printf("  (crashed: %s)", strsignal(WTERMSIG(status)));
                }
                printf("\n");
            }
            if (!ok || verbose) {
                printf("----- %s -----\n", s_tests[i].name);
                dump(run[i].log);
                printf("----- end %s -----\n", s_tests[i].name);
            }
            fclose(run[i].log);
            fflush(stdout);
            break;
        }
    }
    printf("%d passed, %d failed (%.1f s)\n", passed, failed, mono_s() - t0);
    return failed ? 1 : (passed ? 0 : 2);
}
