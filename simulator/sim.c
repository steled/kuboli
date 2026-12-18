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
#include "texts.h"

#ifdef KUBOLI_SIM_COVERAGE
void __gcov_dump(void); /* the test processes end with _exit(): write the counters first */
#define COVERAGE_DUMP() __gcov_dump()
#else
#define COVERAGE_DUMP() ((void)0)
#endif

/* ---- platform --------------------------------------------------------------------------------
 */

static struct {
    int64_t utc_base;      /* simulated UTC at sim_ms == 0 */
    uint32_t sim_ms;       /* simulated milliseconds since start (wall clock) */
    uint32_t lv_ms;        /* LVGL's clock: stands still while the board pauses LVGL */
    bool paused;           /* screen off: the board stops LVGL (power.c, lvgl_port_stop) */
    bool still;            /* a still picture on a lit screen (night light): LVGL paused too */
    bool no_pause;         /* tests of the UI alone: LVGL runs on in the dark */
    uint32_t dark_tick_ms; /* wall time since the last background tick */
    struct {
        int16_t x, y, z;
        bool on;         /* a test tilted the board: from then on it is read at 10 Hz as there */
        uint32_t due;    /* sim_ms of the next sample */
        uint32_t period; /* ms between samples, 0: 100 */
    } accel;
    uint8_t brightness; /* last value the UI asked for */
    bool display_on;
    lv_point_t finger; /* virtual touch */
    bool finger_down;
    struct {
        lv_point_t from, to;
        uint32_t t0, t1;
        bool on;
    } move; /* the finger moves by the clock, so slow frames read it less often */
    bool board_timing;
    uint64_t flushed_px;       /* drawn during one lv_timer_handler() */
    uint64_t frames, frame_px; /* frames drawn and their pixels since sim_frames_reset() */
    int refreshes;             /* every frame sent to the panel since sim_frames_reset() */
    uint64_t run_ms;           /* time LVGL ran (not paused) since sim_lvgl_run_reset() */
    bool in_lvgl;              /* drawing allowed: the LVGL task (or the test's own pictures) */
    uint32_t off_at;           /* sim_ms when the panel was last switched off */
    const char *out_dir;       /* PNG output, NULL = none */
    bool layout_only;          /* --layout-only: only the automatic checks count (notes else) */
    const char *test;          /* the running test */
    int failures;
    char trace[16384];
} g = {.brightness = 255, .display_on = true};

static uint32_t tick_cb(void)
{
    return g.lv_ms;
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

/* As on the board with power saving (the default, firmware/main/power.c): screen off stops
 * LVGL, its timers and its clock; touches are not read; ui_background_tick() runs every 30 s
 * (5 s while the parents' timer runs). Keys, pickup and the background tick can switch the
 * screen on again. */
static void plat_display_on(void *ctx, bool on)
{
    (void)ctx;
    /* off and on again in one go puts the panel to sleep and wakes it at once: on the board it
     * then showed a grey picture (night light from a lit screen, 2026-10-24) */
    if (on && !g.display_on && g.sim_ms == g.off_at && g.off_at != 0) {
        sim_fail(__FILE__, __LINE__, "the UI switched the panel off and on again in one go");
    }
    if (!on && g.display_on) {
        g.off_at = g.sim_ms;
    }
    g.display_on = on;
    if (!on) {
        g.still = false;
    }
    g.paused = (!on || g.still) && !g.no_pause;
    g.dark_tick_ms = 0;
}

/* as power.c: a still picture pauses LVGL like the dark screen, the panel stays lit */
static void plat_still(void *ctx, bool still)
{
    (void)ctx;
    g.still = still && g.display_on;
    g.paused = (!g.display_on || g.still) && !g.no_pause;
    g.dark_tick_ms = 0;
}

bool sim_lvgl_paused(void)
{
    return g.paused;
}

void sim_lvgl_run_reset(void)
{
    g.run_ms = 0;
}

uint64_t sim_lvgl_run_ms(void)
{
    return g.run_ms;
}

void sim_no_pause(void)
{
    g.no_pause = true;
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
    static const char *const names[UI_SOUND_COUNT] = {"ok",  "no",    "happy", "giggle", "call",
                                                      "sad", "alarm", "star",  "warn"};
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
    /* as long as the board's text (main.c plat_diag_info), so the admin page layout is tested.
     * The LVGL version is a placeholder as long as the longest one thinkable: an LVGL update
     * must not change a screenshot by its number alone (PR 14, 9.6.1, 2026-12-18), and the
     * longest text is the strictest check of the layout. */
    snprintf(
        buf, len,
        "FW sim (LVGL 99.99.99)  Akku 4036 mV 81%% (USB)\nRAM frei 148 KB  PSRAM frei 7300 KB\n"
        "Neustart: Watchdog  Gespeichert: 12\nAkku-Log: an  Stromsparen: an\n"
        "WDT hing: input IDLE0 | lief: taskLVGL IDLE1 | LVGL: No memory: 98x22, cf: 16");
}

static ui_settings_t s_saved;
static bool s_saved_any;

static void plat_settings_changed(void *ctx, const ui_settings_t *s)
{
    (void)ctx;
    s_saved = *s;
    s_saved_any = true;
    plat_trace(ctx, "settings saved");
}

const ui_settings_t *sim_saved_settings(void)
{
    return s_saved_any ? &s_saved : NULL;
}

static pet_state_t s_stored;
static int s_stores;

/* the board's persistence hook (main.c): what would be written to the save partition */
static void plat_state_changed(void *ctx, const pet_state_t *s)
{
    (void)ctx;
    s_stored = *s;
    s_stores++;
}

const pet_state_t *sim_stored_state(int *count)
{
    if (count) {
        *count = s_stores;
    }
    return s_stores ? &s_stored : NULL;
}

static void plat_volume(void *ctx, uint8_t volume)
{
    char line[32];
    snprintf(line, sizeof(line), "volume %u", volume);
    plat_trace(ctx, line);
}

static void plat_admin_toggle(void *ctx)
{
    plat_trace(ctx, "admin toggle");
}

/* firmware update (ADR 0021): what is on the card, what the UI copies, keeps and switches to */
static struct {
    ui_update_file_t files[UI_UPDATE_FILES];
    int count; /* -1: no card */
    char prepared[13], kept[33];
    int progress; /* as on the board: 100 until something is copied */
    bool switched;
    const char *result;
} s_update;

void sim_update_card(const ui_update_file_t *files, int n)
{
    if (!s_update.prepared[0]) {
        s_update.progress = 100; /* nothing copied yet */
    }
    s_update.count = n;
    for (int i = 0; i < n && i < UI_UPDATE_FILES; i++) {
        s_update.files[i] = files[i];
    }
}

const char *sim_update_prepared(void)
{
    return s_update.prepared[0] ? s_update.prepared : NULL;
}

void sim_update_progress(int percent)
{
    s_update.progress = percent;
}

void sim_update_keep(const char *version)
{
    snprintf(s_update.kept, sizeof(s_update.kept), "%s", version ? version : "");
}

const char *sim_update_tonight(void)
{
    return s_update.kept[0] ? s_update.kept : NULL;
}

bool sim_update_switched(void)
{
    return s_update.switched;
}

void sim_update_result(const char *text)
{
    s_update.result = text;
}

static const char *plat_firmware_version(void *ctx)
{
    (void)ctx;
    return SIM_FIRMWARE_VERSION;
}

static const char *plat_update_result(void *ctx)
{
    (void)ctx;
    return s_update.result;
}

static int plat_update_files(void *ctx, ui_update_file_t *out, int max)
{
    (void)ctx;
    const int n = s_update.count < max ? s_update.count : max;
    for (int i = 0; i < n; i++) {
        out[i] = s_update.files[i];
    }
    return n;
}

static void plat_update_prepare(void *ctx, const char *name)
{
    (void)ctx;
    snprintf(s_update.prepared, sizeof(s_update.prepared), "%s", name);
    s_update.progress = 0;
}

static int plat_update_progress(void *ctx)
{
    (void)ctx;
    return s_update.progress;
}

static void plat_update_keep(void *ctx, const char *version)
{
    (void)ctx;
    sim_update_keep(version);
}

static const char *plat_update_tonight(void *ctx)
{
    (void)ctx;
    return sim_update_tonight();
}

static void plat_update_switch(void *ctx)
{
    (void)ctx;
    s_update.switched = true;
}

const ui_platform_t sim_platform = {
    .admin_page = true, /* like a developer build; tests switch it off */
    .settings_changed = plat_settings_changed,
    .state_changed = plat_state_changed,
    .set_volume = plat_volume,
    .toggle_power_log = plat_admin_toggle,
    .firmware_version = plat_firmware_version,
    .update_result = plat_update_result,
    .update_files = plat_update_files,
    .update_prepare = plat_update_prepare,
    .update_progress = plat_update_progress,
    .update_keep = plat_update_keep,
    .update_tonight = plat_update_tonight,
    .update_switch = plat_update_switch,
    .toggle_power_save = plat_admin_toggle,
    .diag_info = plat_diag_info,
    .set_utc = plat_set_utc,
    .now_utc = plat_now,
    .set_brightness = plat_brightness,
    .set_display_on = plat_display_on,
    .set_still = plat_still,
    .play_sound = plat_sound,
    .trace = plat_trace,
};

/* ---- time and input ------------------------------------------------------------------------- */

static uint16_t fb[W * H];

/* Board timing (ADR 0019): drawing and sending one pixel takes about this long on the board.
 * Measured by the board self-test on device 2 (2026-11-01, tools/selftest.py): drawing 410-740
 * ns per pixel, handing it to the panel ~150 ns; the estimate from docs/hardware.md had been
 * 250 ns together. Since LVGL draws with two threads the board needs ~430-630 ns in all; the
 * slower value stays, so the gesture tests keep their margin. */
#define BOARD_NS_PER_PX 650

static void flush_cb(lv_display_t *d, const lv_area_t *area, uint8_t *px)
{
    (void)px;
    if (!g.in_lvgl) { /* the board's input and power tasks have small stacks (2026-10-24) */
        sim_fail(__FILE__, __LINE__,
                 "a frame was drawn outside the LVGL task: on the board the calling task (keys, "
                 "background tick) has a small stack and overflows");
    }
    g.flushed_px += (uint64_t)lv_area_get_size(area);
    if (lv_display_flush_is_last(d)) {
        g.refreshes++; /* also frames drawn outside the LVGL timer (lv_refr_now) */
    }
    lv_display_flush_ready(d);
}

void sim_frames_reset(void)
{
    g.frames = g.frame_px = 0;
    g.refreshes = 0;
}

int sim_frames_count(void)
{
    return g.refreshes;
}

double sim_frames_mean_share(void)
{
    return g.frames ? (double)g.frame_px / (double)g.frames / (W * H) : 0;
}

void sim_board_timing(bool on)
{
    g.board_timing = on;
}

void sim_tilt_period(uint32_t ms)
{
    g.accel.period = ms;
}

void run_for(uint32_t ms)
{
    const uint32_t end = g.sim_ms + ms;
    while ((int32_t)(end - g.sim_ms) > 0) {
        g.sim_ms += 5;
        /* the board's input task reads the accelerometer at 10 Hz, also while it is dark */
        if (g.accel.on && (int32_t)(g.sim_ms - g.accel.due) >= 0) {
            g.accel.due = g.sim_ms + (g.accel.period ? g.accel.period : 100);
            ui_input_tilt(g.accel.x, g.accel.y, g.accel.z);
        }
        if (g.paused) { /* LVGL stands still; the pet lives on in the background tick */
            g.dark_tick_ms += 5;
            if (g.dark_tick_ms >= (ui_timer_active() ? 5000u : 30000u)) {
                g.dark_tick_ms = 0;
                ui_background_tick();
            }
            continue;
        }
        g.lv_ms += 5;
        g.run_ms += 5;
        g.flushed_px = 0;
        g.in_lvgl = true;
        lv_timer_handler();
        g.in_lvgl = false;
        if (g.flushed_px) {
            g.frames++;
            g.frame_px += g.flushed_px;
        }
        if (g.board_timing) { /* the time the board needs for what was drawn */
            const uint32_t cost = (uint32_t)(g.flushed_px * BOARD_NS_PER_PX / 1000000);
            g.sim_ms += cost;
            g.lv_ms += cost;
            if (getenv("SIM_FRAMES") && g.flushed_px) {
                printf("frame %u ms: %llu px, %u ms\n", (unsigned)g.sim_ms,
                       (unsigned long long)g.flushed_px, (unsigned)cost);
            }
        }
    }
    if (!g.paused) {
        sim_refr_now();
    }
}

void sim_refr_now(void)
{
    const bool was = g.in_lvgl;
    g.in_lvgl = true;
    lv_refr_now(NULL);
    g.in_lvgl = was;
}

void at(int64_t utc)
{
    g.utc_base = utc - (int64_t)g.sim_ms / 1000;
}

int64_t sim_now(void)
{
    return plat_now(NULL);
}

static lv_point_t finger_now(void)
{
    if (!g.move.on) {
        return g.finger;
    }
    const uint32_t t = g.sim_ms - g.move.t0, len = g.move.t1 - g.move.t0;
    if (t >= len) {
        return g.move.to;
    }
    return (lv_point_t){g.move.from.x + (g.move.to.x - g.move.from.x) * (int32_t)t / (int32_t)len,
                        g.move.from.y + (g.move.to.y - g.move.from.y) * (int32_t)t / (int32_t)len};
}

static void finger_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    const lv_point_t p = finger_now(); /* like the touch panel: never outside the screen */
    data->point = (lv_point_t){LV_CLAMP(0, p.x, W - 1), LV_CLAMP(0, p.y, H - 1)};
    data->state = g.finger_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void press(int32_t x, int32_t y)
{
    g.move.on = false;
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

/* Moves the pressed virtual finger on to b, evenly over ms of the simulated clock. */
void move_to(lv_point_t b, uint32_t ms)
{
    g.move.from = finger_now();
    g.move.to = b;
    g.move.t0 = g.sim_ms;
    g.move.t1 = g.sim_ms + ms;
    g.move.on = true;
    run_for(ms);
    g.move.on = false;
    g.finger = b;
}

/* Drags the virtual finger from a to b, like a child pulling something across. */
void drag(lv_point_t a, lv_point_t b, uint32_t ms, bool up)
{
    press(a.x, a.y);
    run_for(60);
    move_to(b, ms);
    run_for(20);
    if (up) {
        release();
        run_for(40);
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
    g.accel.x = x; /* and it stays so: run_for() goes on reading it at 10 Hz */
    g.accel.y = y;
    g.accel.z = z;
    if (!g.accel.on) {
        g.accel.on = true;
        g.accel.due = g.sim_ms;
    }
    run_for(ms);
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
    s.play_window_utc = 0;           /* no play pause left over from earlier games of the test */
    s.play_rest_until_utc = 0;
    s.play_count = 0;
    s.color = PET_COLOR_ORANGE; /* a test may set a colour as a theme (pet_look_normalize()) */
    s.theme_changes = 0;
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
    if (line > 0 && g.layout_only) { /* what a test expects, e.g. a German text: a note */
        fprintf(stderr, "note %s:%d: ", base ? base + 1 : file, line);
        va_list ap;
        va_start(ap, fmt);
        vfprintf(stderr, fmt, ap);
        va_end(ap);
        fputc('\n', stderr);
        return;
    }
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
    sim_refr_now();
    sim_check_screen(name);
    static uint8_t rgb[W * H * 3];
    const uint32_t level = g.display_on ? g.brightness : 0;
    for (int i = 0; i < W * H; i++) {
        const uint16_t c = fb[i];
        rgb[i * 3 + 0] = (uint8_t)((((c >> 11) & 0x1F) * 255 / 31) * level / 255);
        rgb[i * 3 + 1] = (uint8_t)((((c >> 5) & 0x3F) * 255 / 63) * level / 255);
        rgb[i * 3 + 2] = (uint8_t)(((c & 0x1F) * 255 / 31) * level / 255);
    }
    uint64_t h = 1469598103934665603ull; /* FNV-1a of what the screen shows */
    for (size_t i = 0; i < sizeof(rgb); i++) {
        h = (h ^ rgb[i]) * 1099511628211ull;
    }
    printf("golden %s %016llx\n", name, (unsigned long long)h); /* the runner compares it */
    if (!g.out_dir) {
        return;
    }
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.png", g.out_dir, name);
    if (png_write_rgb(path, rgb, W, H) != 0) {
        sim_fail(__FILE__, __LINE__, "cannot write %s", path);
    }
}

lv_color_t sim_pixel(int32_t x, int32_t y)
{
    const uint16_t c = fb[LV_CLAMP(0, y, H - 1) * W + LV_CLAMP(0, x, W - 1)];
    return lv_color_make((uint8_t)(((c >> 11) & 0x1F) * 255 / 31),
                         (uint8_t)(((c >> 5) & 0x3F) * 255 / 63), (uint8_t)((c & 0x1F) * 255 / 31));
}

/* ---- finding things on the screen by what they show ----------------------------------------- */

/* visible: not hidden, and not faded out (lv_obj_fade_out() leaves it unhidden at opacity 0) */
static bool shown(lv_obj_t *o)
{
    for (lv_obj_t *p = o; p; p = lv_obj_get_parent(p)) {
        if (lv_obj_is_hidden(p)) {
            return false;
        }
    }
    return lv_obj_get_style_opa_recursive(o, 0) > LV_OPA_MIN;
}

static lv_obj_t *find_in(lv_obj_t *o, const char *text)
{
    if (lv_obj_check_type(o, &lv_label_class) && shown(o) &&
        strcmp(lv_label_get_text(o), text) == 0) {
        return o;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        lv_obj_t *f = find_in(lv_obj_get_child(o, (int32_t)i), text);
        if (f) {
            return f;
        }
    }
    return NULL;
}

/* The tests name texts in German; in an English run (--lang en) a text from the table, also
 * after a symbol ("<symbol> Zurück"), is looked up in English. Texts built with numbers stay. */
static const char *in_lang(const char *text)
{
    if (txt_lang() == TXT_LANG_DE) {
        return text;
    }
    static char out[160];
    const char *rest = text;
    size_t prefix = 0;
    if ((unsigned char)text[0] >= 0xE0 && strlen(text) > 4 && text[3] == ' ') {
        prefix = 4; /* an LVGL symbol (3 bytes UTF-8) and a space */
        rest = text + 4;
    }
    for (int id = 0; id < TXT_COUNT; id++) {
        if (strcmp(txt_in(TXT_LANG_DE, (txt_t)id), rest) == 0) {
            snprintf(out, sizeof(out), "%.*s%s", (int)prefix, text, txt((txt_t)id));
            return out;
        }
    }
    return text;
}

static lv_obj_t *find_shown(const char *text)
{
    lv_obj_t *f = find_in(lv_layer_top(), text);
    return f ? f : find_in(lv_screen_active(), text);
}

lv_obj_t *find_text(const char *text)
{
    return find_shown(in_lang(text));
}

bool tap_text(const char *text)
{
    text = in_lang(text);
    lv_obj_t *l = find_shown(text);
    if (!l) {
        sim_fail(__FILE__, __LINE__, "nothing shows '%s' to tap", text);
        return false;
    }
    lv_obj_t *target =
        lv_obj_get_parent(l) && lv_obj_check_type(lv_obj_get_parent(l), &lv_button_class)
            ? lv_obj_get_parent(l)
            : l;
    lv_area_t a;
    lv_obj_get_coords(target, &a);
    tap((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
    run_for(300);
    return true;
}

static void collect(lv_obj_t *o, const lv_obj_class_t *cls, lv_obj_t **out, int *n, int max)
{
    if (!shown(o)) {
        return;
    }
    if (lv_obj_check_type(o, cls) && *n < max) {
        out[(*n)++] = o;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        collect(lv_obj_get_child(o, (int32_t)i), cls, out, n, max);
    }
}

lv_obj_t *nth_shown(const lv_obj_class_t *cls, int n)
{
    lv_obj_t *found[32];
    int count = 0;
    collect(lv_layer_top(), cls, found, &count, 32);
    return n < count ? found[n] : NULL;
}

void set_roller(lv_obj_t *roller, uint32_t index)
{
    lv_roller_set_selected(roller, index, LV_ANIM_OFF);
    lv_obj_send_event(roller, LV_EVENT_VALUE_CHANGED, NULL);
    run_for(100);
}

void check_screen(const char *ctx)
{
    sim_refr_now();
    sim_check_screen(ctx);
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

/* The look of a Kuboli that went another way: forks the still fresh test, lets setup() run there
 * and returns its kuboli_snapshot(). Call it before the test changes anything. */
char *fresh_snapshot(void (*setup)(void))
{
    int fd[2];
    if (pipe(fd) != 0) {
        return strdup("");
    }
    fflush(stdout);
    fflush(stderr);
    const pid_t pid = fork();
    if (pid == 0) {
        close(fd[0]);
        setup();
        char *snap = kuboli_snapshot();
        for (size_t off = 0, len = strlen(snap); off < len;) {
            const ssize_t n = write(fd[1], snap + off, len - off);
            if (n <= 0) {
                break;
            }
            off += (size_t)n;
        }
        fflush(stdout);
        COVERAGE_DUMP();
        _exit(0);
    }
    close(fd[1]);
    size_t len = 0, cap = 4096;
    char *buf = malloc(cap);
    for (;;) {
        if (len + 1024 > cap) {
            cap *= 2;
            buf = realloc(buf, cap);
        }
        const ssize_t n = read(fd[0], buf + len, cap - len - 1);
        if (n <= 0) {
            break;
        }
        len += (size_t)n;
    }
    buf[len] = '\0';
    close(fd[0]);
    waitpid(pid, NULL, 0);
    return buf;
}

/* ---- reference images (ADR 0019, step 7) ---------------------------------------------------- */

/* simulator/golden.txt: one line "NAME HASH" per screenshot; what the screen showed when the
 * look was last confirmed */
#define MAX_GOLDEN 4096
typedef struct {
    char name[96];
    unsigned long long hash;
    bool seen;
} golden_t;
static golden_t s_golden[MAX_GOLDEN];
static int s_golden_count;

static golden_t *golden_find(const char *name)
{
    for (int i = 0; i < s_golden_count; i++) {
        if (!strcmp(s_golden[i].name, name)) {
            return &s_golden[i];
        }
    }
    return NULL;
}

static void golden_load(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        return;
    }
    char name[96];
    unsigned long long hash;
    while (s_golden_count < MAX_GOLDEN && fscanf(f, "%95s %llx", name, &hash) == 2) {
        snprintf(s_golden[s_golden_count].name, sizeof(s_golden[0].name), "%s", name);
        s_golden[s_golden_count].hash = hash;
        s_golden_count++;
    }
    fclose(f);
}

static int golden_cmp(const void *a, const void *b)
{
    return strcmp(((const golden_t *)a)->name, ((const golden_t *)b)->name);
}

/* all: every test ran, so screenshots no test made any more are dropped */
static int golden_save(const char *path, bool all)
{
    if (all) {
        int n = 0;
        for (int i = 0; i < s_golden_count; i++) {
            if (s_golden[i].seen) {
                s_golden[n++] = s_golden[i];
            }
        }
        s_golden_count = n;
    }
    qsort(s_golden, (size_t)s_golden_count, sizeof(s_golden[0]), golden_cmp);
    FILE *f = fopen(path, "w");
    if (!f) {
        perror(path);
        return 1;
    }
    for (int i = 0; i < s_golden_count; i++) {
        fprintf(f, "%s %016llx\n", s_golden[i].name, s_golden[i].hash);
    }
    return fclose(f) ? 1 : 0;
}

/* compares the "golden NAME HASH" lines of a test's log; returns the number of differences */
static int golden_check(FILE *log, const char *test, bool update)
{
    rewind(log);
    char line[256];
    int diffs = 0;
    while (fgets(line, sizeof(line), log)) {
        char name[96];
        unsigned long long hash;
        if (sscanf(line, "golden %95s %llx", name, &hash) != 2) {
            continue;
        }
        golden_t *gd = golden_find(name);
        if (update) {
            if (!gd && s_golden_count < MAX_GOLDEN) {
                gd = &s_golden[s_golden_count++];
                snprintf(gd->name, sizeof(gd->name), "%s", name);
            }
            if (gd) {
                gd->hash = hash;
                gd->seen = true;
            }
        } else if (!gd) {
            printf("      %s: new screenshot %s (not in golden.txt)\n", test, name);
            diffs++;
        } else if (gd->hash != hash) {
            printf("      %s: screenshot %s looks different\n", test, name);
            diffs++;
        }
    }
    return diffs;
}

/* ---- runner --------------------------------------------------------------------------------- */

#define MAX_TESTS 256
static struct {
    const char *name;
    sim_test_fn_t fn;
    bool boots; /* the test calls sim_boot() itself */
} s_tests[MAX_TESTS];
static int s_count;

void sim_register(const char *name, sim_test_fn_t fn, bool boots)
{
    if (s_count < MAX_TESTS) {
        s_tests[s_count].name = name;
        s_tests[s_count].fn = fn;
        s_tests[s_count].boots = boots;
        s_count++;
    }
}

/* the settings of every test: UTC (fixed offset 0) so times are easy to read */
static const ui_settings_t k_test_settings = {.auto_dst = false,
                                              .fixed_offset_min = 0,
                                              .night_start_min = 19 * 60 + 30,
                                              .night_end_min = 7 * 60,
                                              .volume = 60};

static txt_lang_t s_lang = TXT_LANG_DE; /* --lang: the language of every boot's settings */

void sim_boot(const ui_settings_t *settings, const pet_state_t *initial)
{
    ui_settings_t st = settings ? *settings : k_test_settings;
    if (s_lang != TXT_LANG_DE) {
        st.lang = (uint8_t)s_lang;
    }
    ui_init(&sim_platform, &st, initial);
    ui_debug_blink(false); /* screenshots must not catch a blink */
}

static void headless_init(bool boot)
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
    if (boot) {
        sim_boot(NULL, NULL);
    }
}

#define LVGL_HEAP_SPARE 4096 /* bytes the worst case must leave free */

static int run_one(int i)
{
    g.test = s_tests[i].name;
    headless_init(!s_tests[i].boots);
    s_tests[i].fn();
    sim_check_end();
    lv_mem_monitor_t mem; /* the LVGL heap's peak: in the 32-bit build as on the board */
    lv_mem_monitor(&mem);
    printf("lvgl heap peak %u of %u bytes\n", (unsigned)mem.max_used, (unsigned)mem.total_size);
#if __SIZEOF_POINTER__ == 4
    /* The board draws with two threads (ADR 0013), each may hold a simple layer at the same
     * time; here one draws. Device 1 peaked at 80 of 90 KB (2026-11-04): the peak plus one more
     * layer must leave room, or LVGL leaves parts out. */
    EXPECT(mem.max_used + LV_DRAW_LAYER_SIMPLE_BUF_SIZE + LVGL_HEAP_SPARE <= mem.total_size,
           "LVGL heap: peak %u + a second layer %u leaves less than %u of %u bytes",
           (unsigned)mem.max_used, (unsigned)LV_DRAW_LAYER_SIMPLE_BUF_SIZE,
           (unsigned)LVGL_HEAP_SPARE, (unsigned)mem.total_size);
#endif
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

/* kuboli_sim --test [-j N] [-v] [--out DIR] [--lang en] [--layout-only] [NAME...]: runs the tests
 * whose names contain one of NAME (all without), each in its own process, N at a time. --lang en:
 * in English (no golden check). --layout-only: only the automatic checks (cut off, overlapping,
 * in the round corner) and crashes fail a test; what a test expects (German texts) is a note.
 * The CI runs both: every screen of every test in English must fit (ADR 0005). */
int sim_run_tests(int argc, char **argv)
{
    int jobs = (int)sysconf(_SC_NPROCESSORS_ONLN);
    bool verbose = false, list = false, update = false, golden = true;
    const char *golden_path = KUBOLI_SIM_GOLDEN;
    char *filters[64];
    int nf = 0;
    for (int i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "-j") && i + 1 < argc) {
            jobs = atoi(argv[++i]);
        } else if (!strcmp(argv[i], "-v")) {
            verbose = true;
        } else if (!strcmp(argv[i], "--list")) {
            list = true;
        } else if (!strcmp(argv[i], "--update-golden")) {
            update = true;
        } else if (!strcmp(argv[i], "--no-golden")) {
            golden = false;
        } else if (!strcmp(argv[i], "--lang") && i + 1 < argc && !strcmp(argv[i + 1], "en")) {
            s_lang = TXT_LANG_EN; /* the forked tests inherit it, sim_boot() applies it */
            txt_set_lang(s_lang);
            golden = false;
            i++;
        } else if (!strcmp(argv[i], "--layout-only")) {
            g.layout_only = true; /* forked tests inherit it */
        } else if (!strcmp(argv[i], "--golden") && i + 1 < argc) {
            golden_path = argv[++i];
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
    if (golden || update) {
        golden_load(golden_path);
    }
    struct {
        pid_t pid;
        FILE *log;
        double start;
    } run[MAX_TESTS] = {0};
    int golden_diffs = 0;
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
                COVERAGE_DUMP();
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
            const int diffs =
                golden || update ? golden_check(run[i].log, s_tests[i].name, update) : 0;
            golden_diffs += diffs;
            const bool ok = WIFEXITED(status) && WEXITSTATUS(status) == 0 && diffs == 0;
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
    if (update) {
        printf("golden.txt updated (%d screenshots)\n", s_golden_count);
        return golden_save(golden_path, nf == 0) || failed ? 1 : 0;
    }
    if (golden_diffs) {
        printf("%d screenshots differ from golden.txt: look at them (tools/sim-golden-diff.sh), "
               "then confirm with --update-golden\n",
               golden_diffs);
    }
    return failed ? 1 : (passed ? 0 : 2);
}
