/* Kuboli PC simulator (ADR 0016).
 *   kuboli_sim [--speed N]      SDL window; mouse = touch, keys: s shake, h hard shake,
 *                               a / w / d tilt left / level / right,
 *                               + / - change the speed of the simulated clock (default 1x)
 *   kuboli_sim --scenes DIR     headless: renders reference scenes as PNG files into DIR */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "lvgl.h"
#include "png_write.h"
#include "ui.h"
#include "ui_pin.h"

#define W 480
#define H 480
#define DAY 86400LL
/* Monday 2026-10-19 08:00 UTC; the simulator uses UTC as local time (offset 0) */
#define SCENE_T0 (1792368000LL + 8 * 3600)

static struct {
    int64_t utc_base;   /* simulated UTC at sim_ms == 0 */
    uint32_t sim_ms;    /* simulated milliseconds since start */
    uint32_t speed;     /* simulated seconds per real second (interactive) */
    uint8_t brightness; /* last value the UI asked for */
    bool display_on;
    lv_point_t finger; /* virtual touch for headless scenes */
    bool finger_down;
} g = {.speed = 1, .brightness = 255, .display_on = true};

static uint32_t mono_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

static uint32_t tick_headless(void)
{
    return g.sim_ms;
}

static int64_t plat_now(void *ctx)
{
    (void)ctx;
    return g.utc_base + (int64_t)g.sim_ms * g.speed / 1000;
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

static void plat_sound(void *ctx, ui_sound_t s)
{
    (void)ctx;
    static const char *const names[UI_SOUND_COUNT] = {"ok",   "no",  "happy", "giggle",
                                                      "call", "sad", "alarm", "star"};
    printf("sound: %s\n", s < UI_SOUND_COUNT ? names[s] : "?");
}

static void plat_set_utc(void *ctx, int64_t utc)
{
    (void)ctx;
    g.utc_base = utc - (int64_t)g.sim_ms * g.speed / 1000;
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

/* UI events since the last trace_clear(), for the scenes' checks */
static char trace_buf[8192];

static void plat_trace(void *ctx, const char *event)
{
    (void)ctx;
    printf("ui: %s\n", event);
    const size_t n = strlen(trace_buf);
    if (n + strlen(event) + 2 < sizeof(trace_buf)) {
        snprintf(trace_buf + n, sizeof(trace_buf) - n, "%s\n", event);
    }
}

static void trace_clear(void)
{
    trace_buf[0] = '\0';
}

/* true if this exact event line was traced since the last trace_clear() */
static bool traced(const char *event)
{
    char line[128];
    snprintf(line, sizeof(line), "%s\n", event);
    for (const char *p = strstr(trace_buf, line); p; p = strstr(p + 1, line)) {
        if (p == trace_buf || p[-1] == '\n') {
            return true;
        }
    }
    return false;
}

static const ui_platform_t k_platform = {
    .trace = plat_trace,
    .diag_info = plat_diag_info,
    .set_utc = plat_set_utc,
    .now_utc = plat_now,
    .set_brightness = plat_brightness,
    .set_display_on = plat_display_on,
    .play_sound = plat_sound,
};

/* ---- headless scenes ---------------------------------------------------------------------- */

static uint16_t fb[W * H];

static void flush_cb(lv_display_t *d, const lv_area_t *area, uint8_t *px)
{
    (void)area;
    (void)px;
    lv_display_flush_ready(d);
}

static void run_for(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 5) {
        g.sim_ms += 5;
        lv_timer_handler();
    }
    lv_refr_now(NULL);
}

static int save(const char *dir, const char *name)
{
    static uint8_t rgb[W * H * 3];
    const uint32_t level = g.display_on ? g.brightness : 0;
    for (int i = 0; i < W * H; i++) {
        const uint16_t c = fb[i];
        rgb[i * 3 + 0] = (uint8_t)((((c >> 11) & 0x1F) * 255 / 31) * level / 255);
        rgb[i * 3 + 1] = (uint8_t)((((c >> 5) & 0x3F) * 255 / 63) * level / 255);
        rgb[i * 3 + 2] = (uint8_t)(((c & 0x1F) * 255 / 31) * level / 255);
    }
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.png", dir, name);
    if (png_write_rgb(path, rgb, W, H) != 0) {
        fprintf(stderr, "cannot write %s\n", path);
        return 1;
    }
    printf("wrote %s\n", path);
    return 0;
}

static pet_state_t pet_with(int64_t age_days, int sat, int energy, int fun, int hyg, bool asleep)
{
    pet_state_t s = *ui_pet_state();
    s.unhatched = 0; /* scenes of a Kuboli that has left its gift box */
    s.hatch_utc = SCENE_T0 - (age_days + 3) * DAY; /* no birthday unless a scene sets one */
    s.age_s = age_days * DAY;
    s.grown = 0; /* stage from the age (old rule): scenes pick baby, child or adult by age */
    s.need[PET_NEED_SATIETY] = sat * 1000;
    s.need[PET_NEED_ENERGY] = energy * 1000;
    s.need[PET_NEED_FUN] = fun * 1000;
    s.need[PET_NEED_HYGIENE] = hyg * 1000;
    s.asleep = asleep;
    s.dizzy_until_utc = 0;
    s.comfort_ready_utc = INT64_MAX; /* keep scenes free of the comfort bonus */
    s.last_utc = plat_now(NULL);
    return s;
}

static void at(int64_t utc)
{
    g.utc_base = utc - (int64_t)g.sim_ms / 1000;
}

static void finger_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    data->point = g.finger;
    data->state = g.finger_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

/* Drags the virtual finger from a to b in steps, like a child pulling something across. */
static void drag(lv_point_t a, lv_point_t b, uint32_t ms, bool release)
{
    g.finger = a;
    g.finger_down = true;
    run_for(60);
    for (uint32_t t = 0; t <= ms; t += 20) {
        g.finger.x = a.x + (b.x - a.x) * (int32_t)t / (int32_t)ms;
        g.finger.y = a.y + (b.y - a.y) * (int32_t)t / (int32_t)ms;
        run_for(20);
    }
    if (release) {
        g.finger_down = false;
        run_for(40);
    }
}

/* Moves the pressed virtual finger on to b. */
static void move_to(lv_point_t b, uint32_t ms)
{
    const lv_point_t a = g.finger;
    for (uint32_t t = 20; t <= ms; t += 20) {
        g.finger.x = a.x + (b.x - a.x) * (int32_t)t / (int32_t)ms;
        g.finger.y = a.y + (b.y - a.y) * (int32_t)t / (int32_t)ms;
        run_for(20);
    }
}

static void tap(int32_t x, int32_t y)
{
    g.finger = (lv_point_t){x, y};
    g.finger_down = true;
    run_for(80);
    g.finger_down = false;
    run_for(40);
}

/* centre of a tile in the children's menu (4 + 3 tiles of 98 px, 10 px apart, from y 118) */
static lv_point_t kids_tile(int t)
{
    const int row = t < 4 ? 0 : 1, col = t < 4 ? t : t - 4, n = row ? 3 : 4;
    return (lv_point_t){240 + (2 * col - (n - 1)) * 108 / 2, 118 + row * 108 + 49};
}

/* the PIN pad: types four digits on its keypad (keys follow the title, hint and 4 dots) */
static void pin_type(int pin)
{
    const int d[4] = {pin / 1000 % 10, pin / 100 % 10, pin / 10 % 10, pin % 10};
    for (int i = 0; i < 4; i++) {
        lv_obj_t *pad = lv_obj_get_child(lv_layer_top(), -1);
        lv_obj_send_event(lv_obj_get_child(pad, 6 + (d[i] == 0 ? 10 : d[i] - 1)), LV_EVENT_CLICKED,
                          NULL);
        run_for(80);
    }
}

/* one key of the PIN pad, 0..11 in screen order (1-9, cancel, 0, back), with a real tap */
static void tap_key(int k)
{
    tap(240 + (k % 3 - 1) * 104, 148 + (k / 3) * 66 + 29);
    run_for(150);
}

/* the first n digits of pin (four digits), tapped */
static void pin_tap_digits(int pin, int n)
{
    const int d[4] = {pin / 1000 % 10, pin / 100 % 10, pin / 10 % 10, pin % 10};
    for (int i = 0; i < n; i++) {
        tap_key(d[i] == 0 ? 10 : d[i] - 1);
    }
}

static void pin_tap(int pin)
{
    pin_tap_digits(pin, 4);
}

/* how many of the PIN pad's dots are filled (children 2-5: title, hint, dots, keys) */
static int pin_dots(void)
{
    if (!ui_pin_is_open()) {
        return -1;
    }
    lv_obj_t *pad = lv_obj_get_child(lv_layer_top(), -1);
    int n = 0;
    for (int i = 0; i < 4; i++) {
        n += lv_obj_get_style_bg_opa(lv_obj_get_child(pad, 2 + i), 0) == LV_OPA_COVER;
    }
    return n;
}

static int expect(bool ok, const char *what)
{
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", what);
    }
    return ok ? 0 : 1;
}

#define PIN_PROMPT_TEXT "Bitte die PIN fürs Eltern-Menü eingeben."

static int expect_hint(const char *want)
{
    const char *got =
        ui_pin_is_open()
            ? lv_label_get_text(lv_obj_get_child(lv_obj_get_child(lv_layer_top(), -1), 1))
            : "(no pad)";
    if (strcmp(got, want) != 0) {
        fprintf(stderr, "FAIL: PIN hint '%s', expected '%s'\n", got, want);
        return 1;
    }
    return 0;
}

/* a real 3.3 s hold on the need bar */
static void hold_bar(void)
{
    run_for(300);
    g.finger = (lv_point_t){240, 64};
    g.finger_down = true;
    run_for(3300);
    g.finger_down = false;
    run_for(300);
}

static int scenes(const char *dir)
{
    lv_tick_set_cb(tick_headless);
    lv_display_t *d = lv_display_create(W, H);
    lv_display_set_buffers(d, fb, NULL, sizeof(fb), LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(d, flush_cb);
    lv_indev_t *finger = lv_indev_create();
    lv_indev_set_type(finger, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(finger, finger_read);
    g.utc_base = SCENE_T0;
    lv_rand_set_seed(1); /* reproducible blink timing */

    /* scenes run in UTC (fixed offset 0) so their times are easy to read */
    const ui_settings_t settings = {.auto_dst = false,
                                    .fixed_offset_min = 0,
                                    .night_start_min = 19 * 60 + 30,
                                    .night_end_min = 7 * 60,
                                    .volume = 60};
    ui_init(&k_platform, &settings, NULL);
    ui_debug_blink(false); /* screenshots must not catch a blink */
    int rc = 0;
    pet_state_t s;

    /* pre-stage (user, 2026-10-19): a new Kuboli waits in a gift box that wiggles now and then;
     * a tap unwraps it: it shakes harder, the lid flies off and the baby hops out */
    run_for(1000);
    rc |= save(dir, "00a-geschenk");
    run_for(2000);
    for (int i = 0; i < 30 && !ui_debug_gift_wiggling(); i++) {
        run_for(100);
    }
    run_for(150);
    rc |= save(dir, "00b-geschenk-wackelt");
    ui_debug_blink(true); /* as on the board: a blink once stopped the hatching (2026-10-19) */
    g.finger = (lv_point_t){240, 260};
    g.finger_down = true;
    run_for(80);
    g.finger_down = false;
    run_for(1800);
    rc |= save(dir, "00c-auspacken");
    run_for(800);
    rc |= save(dir, "00d-geschluepft");
    run_for(900);
    rc |= save(dir, "00d2-baby-winkt");
    run_for(1600);
    rc |= save(dir, "00e-baby-allein"); /* alone for a moment, waving */
    run_for(3000);
    ui_debug_blink(false);
    if (ui_pet_state()->unhatched) {
        fprintf(stderr, "a tap did not unwrap the gift box\n");
        rc = 1;
    }
    rc |= save(dir, "01-baby-froehlich");

    s = pet_with(3, 22, 80, 75, 70, false);
    ui_debug_set_state(&s);
    run_for(1500);
    rc |= save(dir, "02-kind-hungrig");

    s = pet_with(3, 25, 60, 8, 60, false);
    ui_debug_set_state(&s);
    run_for(1500);
    rc |= save(dir, "03-kind-traurig");

    s = pet_with(15, 80, 60, 65, 80, false);
    ui_debug_set_state(&s);
    run_for(1500);
    rc |= save(dir, "04-gross-zufrieden");
    for (int i = 0; i < 30; i++) {
        ui_input_tilt(-500, 860, 0); /* right side down */
    }
    run_for(200);
    rc |= save(dir, "04b-gross-schaut-rechts");
    for (int i = 0; i < 15; i++) {
        ui_input_tilt(0, -1000, 0); /* upside down */
    }
    run_for(300);
    rc |= save(dir, "04c-kopfstand");
    /* fallen over (user, 2026-10-19): after ~3 s on an edge the face stands on the new floor */
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(0, -1000, 0);
        run_for(100);
    }
    run_for(300);
    rc |= save(dir, "04m-umgefallen-kopf");
    for (int i = 0; i < 12; i++) { /* turned back from the head: it falls onto its feet */
        ui_input_tilt(0, 1000, 0);
        run_for(100);
        if (i == 10) {
            rc |= save(dir, "04m1-zurueck-landet");
        }
    }
    for (int i = 0; i < 40; i++) { /* and onto its head again for the scenes below */
        ui_input_tilt(0, -1000, 0);
        run_for(100);
    }
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(-1000, 0, 0); /* right edge down */
        run_for(100);
        if (i == 30) {
            rc |= save(dir, "04n0-kippt"); /* tips towards the right edge */
        } else if (i == 33) {
            rc |= save(dir, "04n1-landet"); /* squashed on landing */
        }
    }
    run_for(300);
    rc |= save(dir, "04n-umgefallen-rechts");
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(1000, 0, 0); /* left edge down */
        run_for(100);
    }
    run_for(300);
    rc |= save(dir, "04o-umgefallen-links");
    for (int i = 0; i < 12; i++) { /* lying on the left, turned onto the right: on its head */
        ui_input_tilt(-1000, 0, 0);
        run_for(100);
    }
    run_for(300);
    rc |= save(dir, "04p-links-nach-rechts");
    for (int i = 0; i < 15; i++) {
        ui_input_tilt(0, 1000, 0);
        run_for(100);
    }
    run_for(1500);
    ui_debug_react_stroke();
    run_for(400);
    rc |= save(dir, "04d-gestreichelt");
    run_for(1500);
    ui_debug_react(UI_DEBUG_REACT_YAWN);
    run_for(700);
    rc |= save(dir, "04e-gaehnt");
    run_for(1500);
    ui_debug_next_greeting(0); /* greetings vary at random (backlog #18): fixed here */
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(450);
    rc |= save(dir, "04f-winkt");
    run_for(2000);
    ui_debug_next_greeting(3);
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(450);
    rc |= save(dir, "04g-freudensprung");
    run_for(2000);
    ui_debug_next_greeting(2);
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(450);
    rc |= save(dir, "04h-jubelt");
    run_for(2000);
    ui_debug_next_greeting(4); /* somersault, half way round */
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(250);
    rc |= save(dir, "04k-salto");
    run_for(200);
    rc |= save(dir, "04l-salto-weiter");
    run_for(2000);
    s = pet_with(15, 20, 80, 70, 80, false); /* greeting follows the mood (backlog #19) */
    ui_debug_set_state(&s);
    run_for(2000);
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(700);
    rc |= save(dir, "04i-begruesst-hungrig");
    s = pet_with(15, 8, 60, 5, 60, false);
    ui_debug_set_state(&s);
    run_for(2000);
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(700);
    rc |= save(dir, "04j-begruesst-traurig");
    s = pet_with(15, 80, 60, 65, 80, false);
    ui_debug_set_state(&s);
    for (int i = 0; i < 30; i++) {
        ui_input_tilt(0, 1000, 0);
    }
    run_for(200);

    s = pet_with(15, 50, 80, 80, 80, false);
    ui_debug_set_state(&s);
    ui_debug_action(PET_ACTION_FEED);
    run_for(250);
    rc |= save(dir, "05-gross-frisst");
    s = pet_with(15, 50, 80, 80, 80, false); /* feeding by dragging (backlog #8) */
    ui_debug_set_state(&s);
    ui_input_activity(); /* buttons shown, as after a first touch */
    run_for(2500);       /* the munching of the scene before is over */
    /* the apple counts, not the finger below it: held over Kuboli it opens its mouth, at the
     * mouth it is eaten at once (user, 2026-10-19) */
    drag((lv_point_t){87, 410}, (lv_point_t){240, 300}, 600, false);
    rc |= save(dir, "05b-apfel-ziehen");
    move_to((lv_point_t){240, 400}, 300);
    run_for(250);
    rc |= save(dir, "05c-apfel-gefressen");
    g.finger_down = false;
    run_for(100);
    if (ui_pet_state()->need[PET_NEED_SATIETY] <= 50 * 1000) {
        fprintf(stderr, "dragging the apple to Kuboli did not feed it\n");
        rc = 1;
    }
    s = pet_with(0, 50, 80, 80, 80, false); /* the baby opens its mouth for the apple, too */
    ui_debug_set_state(&s);
    ui_input_activity();
    run_for(1500);
    drag((lv_point_t){87, 410}, (lv_point_t){240, 300}, 600, false);
    rc |= save(dir, "05h-baby-apfel");
    move_to((lv_point_t){240, 390}, 300);
    run_for(450);
    rc |= save(dir, "05i-baby-frisst");
    g.finger_down = false;
    run_for(250);
    rc |= save(dir, "05j-baby-kaut");
    /* teeth brushing (user, 2026-10-18/19): due in the morning and after a big meal; the wash
     * button and the thought bubble show the toothbrush; it is scrubbed at the mouth */
    s = pet_with(15, 80, 80, 80, 60, false);
    s.teeth_due = 1;
    ui_debug_set_state(&s);
    ui_input_activity();
    run_for(2500);
    rc |= save(dir, "05k-zaehne-dran");
    {
        const lv_point_t start = {293, 410}; /* the wash button */
        drag(start, (lv_point_t){240, 400}, 500, false);
        for (int i = 0; i < 9; i++) { /* back and forth at the mouth */
            move_to((lv_point_t){i % 2 ? 200 : 280, 400}, 120);
        }
        rc |= save(dir, "05l-zaehne-putzen");
        for (int i = 0; i < 40 && ui_pet_state()->teeth_due; i++) {
            move_to((lv_point_t){i % 2 ? 200 : 280, 400}, 120);
        }
        run_for(400);
        rc |= save(dir, "05m-zaehne-sauber");
        g.finger_down = false;
        run_for(100);
        if (ui_pet_state()->teeth_due) {
            fprintf(stderr, "brushing at the mouth did not clean the teeth\n");
            rc = 1;
        }
    }
    run_for(1500);
    s = pet_with(15, 80, 80, 80, 15, false); /* dirty (backlog #9) */
    ui_debug_set_state(&s);
    ui_input_activity();
    run_for(1500);
    rc |= save(dir, "05d-schmutzig");
    drag((lv_point_t){291, 410}, (lv_point_t){200, 300}, 500, false); /* soap over */
    for (int i = 0; i < 3; i++) {                                     /* rub back and forth */
        move_to((lv_point_t){290, 290}, 200);
        move_to((lv_point_t){200, 300}, 200);
    }
    rc |= save(dir, "05e-einseifen");
    for (int i = 0; i < 6; i++) {
        move_to((lv_point_t){290, 290}, 200);
        move_to((lv_point_t){200, 300}, 200);
    }
    g.finger_down = false;
    run_for(400);
    rc |= save(dir, "05f-sauber");
    if (ui_pet_state()->need[PET_NEED_HYGIENE] != PET_NEED_MAX) {
        fprintf(stderr, "rubbing Kuboli with the soap did not wash it\n");
        rc = 1;
    }
    s = pet_with(15, 80, 80, 80, 15, false); /* rubbed a little: the progress is kept */
    ui_debug_set_state(&s);
    run_for(1500);
    drag((lv_point_t){291, 410}, (lv_point_t){200, 300}, 500, false);
    move_to((lv_point_t){290, 290}, 200);
    move_to((lv_point_t){200, 300}, 200);
    g.finger_down = false;
    run_for(400);
    {
        const int32_t h = ui_pet_state()->need[PET_NEED_HYGIENE];
        if (h <= 15 * 1000 || h >= PET_NEED_MAX) {
            fprintf(stderr, "partial rubbing did not keep its progress (hygiene %d)\n", (int)h);
            rc = 1;
        }
    }
    s = pet_with(15, 80, 80, 80, 95, false); /* already clean: the soap is declined */
    ui_debug_set_state(&s);
    run_for(1500);
    drag((lv_point_t){291, 410}, (lv_point_t){200, 300}, 500, false);
    move_to((lv_point_t){290, 290}, 200);
    g.finger_down = false;
    run_for(400);
    if (ui_pet_state()->need[PET_NEED_HYGIENE] != 95 * 1000) {
        fprintf(stderr, "a clean Kuboli was washed again\n");
        rc = 1;
    }
    s = pet_with(15, 95, 80, 80, 80, false); /* full: the apple is declined on the way */
    ui_debug_set_state(&s);
    run_for(1500);
    drag((lv_point_t){87, 410}, (lv_point_t){240, 250}, 600, false);
    rc |= save(dir, "05g-satt-lehnt-ab");
    g.finger_down = false;
    run_for(400);
    s = pet_with(15, 50, 80, 80, 80, false); /* let go beside Kuboli: nothing is eaten */
    ui_debug_set_state(&s);
    run_for(1500);
    drag((lv_point_t){87, 410}, (lv_point_t){430, 120}, 400, true);
    run_for(400);
    if (ui_pet_state()->need[PET_NEED_SATIETY] != 50 * 1000) {
        fprintf(stderr, "an apple dropped beside Kuboli fed it\n");
        rc = 1;
    }

    run_for(1500);
    ui_debug_action(PET_ACTION_PLAY);
    run_for(280);
    rc |= save(dir, "06-gross-spielt");
    for (int i = 0; i < 3; i++) { /* the fourth play in a row starts the rest (backlog #7) */
        run_for(1500);
        ui_debug_action(PET_ACTION_PLAY);
    }
    run_for(3000);
    ui_debug_action(PET_ACTION_PLAY); /* declined */
    run_for(800);
    rc |= save(dir, "06b-muss-ausruhen");

    run_for(1500);
    ui_input_shake(true);
    run_for(400);
    rc |= save(dir, "07-verwirrt");

    /* birthday (user, 2026-10-19): monthly in the first year, then yearly; hat, note, confetti */
    run_for(11000); /* the dizziness and the speech before are over */
    s = pet_with(92, 80, 80, 80, 80, false);
    s.hatch_utc = SCENE_T0 - 92 * DAY; /* 2026-07-19: three months old today */
    ui_debug_set_state(&s);
    ui_input_activity();
    run_for(1300);
    rc |= save(dir, "07b-geburtstag-monat");
    s.hatch_utc = SCENE_T0 - 365 * DAY; /* 2025-10-19: first birthday */
    s.age_s = 365 * DAY;
    ui_debug_set_state(&s);
    ui_debug_reset_birthday();
    run_for(1300);
    rc |= save(dir, "07c-geburtstag-jahr");
    s.hatch_utc = SCENE_T0 - 14 * DAY; /* first weeks: weekly, two weeks old today */
    s.age_s = 14 * DAY;
    ui_debug_set_state(&s);
    ui_debug_reset_birthday();
    run_for(1300);
    rc |= save(dir, "07d-geburtstag-woche");
    /* the baby on its hatching day: party hat with the curl beside it, and the hat turns with
     * the face when it has fallen over (user, 2026-10-21) */
    s = pet_with(0, 80, 80, 80, 80, false);
    s.hatch_utc = SCENE_T0 - 2 * 3600;
    s.age_s = 2 * 3600;
    ui_debug_set_state(&s);
    ui_debug_reset_birthday();
    run_for(1300);
    rc |= save(dir, "07e-schluepftag-baby-hut");
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(-1000, 0, 0); /* right edge down */
        run_for(100);
        if (i == 31) {
            rc |= save(dir, "07f-hut-kippt");
        }
    }
    run_for(800);
    rc |= save(dir, "07g-hut-umgefallen");
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(0, -1000, 0);
        run_for(100);
    }
    run_for(9000); /* the controls fade out: the whole hat must be visible */
    rc |= save(dir, "07h-hut-kopfstand");
    s = *ui_pet_state();
    s.age_s = 20 * DAY; /* the big Kuboli on its head with the hat */
    s.hatch_utc = SCENE_T0 - 2 * 3600;
    ui_debug_set_state(&s);
    run_for(1500);
    rc |= save(dir, "07i-hut-gross-kopfstand");
    for (int i = 0; i < 40; i++) { /* the big one on its side with the hat */
        ui_input_tilt(-1000, 0, 0);
        run_for(100);
    }
    run_for(1500);
    rc |= save(dir, "07j-hut-gross-seite");
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(0, 1000, 0);
        run_for(100);
    }
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(0, 1000, 0);
        run_for(100);
    }
    s.hatch_utc = SCENE_T0 - 10 * DAY; /* no birthday: no hat */
    s.age_s = 10 * DAY;
    ui_debug_set_state(&s);
    run_for(4000);

    at(SCENE_T0 + 14 * 3600); /* 22:00, night rest */
    s = pet_with(15, 70, 40, 60, 70, true);
    ui_debug_set_state(&s);
    run_for(1500);
    rc |= save(dir, "08-nacht-schlaeft");

    /* a nap by day (user, 2026-10-21): feeding is declined, it sleeps on */
    at(SCENE_T0 + 3600);
    s = pet_with(15, 40, 30, 80, 80, true);
    ui_debug_set_state(&s);
    ui_input_activity();
    run_for(800);
    tap(240 + (0 * 2 - 3) * 102 / 2, 480 - 26 - 44); /* the apple button */
    run_for(600);
    rc |= save(dir, "08b-nickerchen-pssst");
    if (!ui_pet_state()->asleep || ui_pet_state()->need[PET_NEED_SATIETY] > 40 * 1000) {
        fprintf(stderr, "feeding a napping Kuboli: asleep %d, satiety %d\n", ui_pet_state()->asleep,
                (int)ui_pet_state()->need[PET_NEED_SATIETY]);
        rc = 1;
    }

    at(SCENE_T0 + 3600);
    s = pet_with(15, 22, 80, 80, 80, false); /* hungry: the apple stays visible when idle */
    ui_debug_set_state(&s);
    ui_input_activity();
    run_for(9500);
    rc |= save(dir, "09-ruhe-ausgeblendet");
    /* the parents' menu: a 3 s press on a bar of the need bar, while the buttons are hidden
     * (the bars swallowed the press before, user 2026-10-19) */
    g.finger = (lv_point_t){150, 90};
    g.finger_down = true;
    run_for(3500);
    g.finger_down = false;
    run_for(200);
    if (!ui_debug_parents_is_open()) {
        fprintf(stderr, "holding the need bar did not open the parents' menu\n");
        rc = 1;
    }
    ui_debug_close_parents();
    run_for(300);

    s = pet_with(15, 80, 80, 80, 80, false);
    ui_debug_set_state(&s);
    ui_input_activity();
    run_for(UI_SCREEN_TIMEOUT_MS + 1500);
    rc |= save(dir, "10-bildschirm-aus");

    /* battery notes (phase 8): low, plugged in, full */
    ui_input_activity();
    run_for(500);
    const ui_battery_t low = {.pct = 15, .usb = false, .full = false};
    ui_set_battery(&low);
    run_for(800);
    rc |= save(dir, "10b-akku-leer");
    const ui_battery_t plugged = {.pct = 16, .usb = true, .full = false};
    ui_set_battery(&plugged);
    run_for(800);
    rc |= save(dir, "10c-akku-laedt");
    const ui_battery_t full = {.pct = 100, .usb = true, .full = true};
    ui_set_battery(&full);
    run_for(800);
    rc |= save(dir, "10d-akku-voll");
    /* critical battery (user, 2026-10-19): with the screen off, it comes on by itself, Kuboli
     * calls and asks for power; a small red battery stays at the top while low */
    ui_set_screen_on(false);
    run_for(500);
    const ui_battery_t critical = {.pct = 8, .usb = false, .full = false};
    ui_set_battery(&critical);
    run_for(1500); /* the next tick notices it */
    rc |= save(dir, "10e-akku-kritisch");
    if (!ui_screen_is_on()) {
        fprintf(stderr, "a critical battery did not switch the screen on\n");
        rc = 1;
    }
    run_for(4000);
    rc |= save(dir, "10f-akku-symbol");
    /* the parents' timer (user, 2026-10-19): hourglass with the minutes left at the top; when it
     * runs out Kuboli holds up an alarm clock and calls until it is tapped */
    ui_debug_start_timer(14 * 60 + 20);
    run_for(1500);
    rc |= save(dir, "10g-timer-laeuft");
    ui_debug_start_timer(2);
    run_for(8000); /* the note stays until the alarm is switched off (user) */
    rc |= save(dir, "10h-timer-abgelaufen");
    g.finger = (lv_point_t){240, 240}; /* a tap on Kuboli switches it off */
    g.finger_down = true;
    run_for(80);
    g.finger_down = false;
    run_for(500);
    rc |= save(dir, "10i-timer-aus");
    if (ui_debug_timer_ringing()) {
        fprintf(stderr, "tapping Kuboli did not switch the timer alarm off\n");
        rc = 1;
    }
    const ui_battery_t unplugged = {.pct = 100, .usb = false, .full = false};
    ui_set_battery(&unplugged);
    run_for(4500);

    /* picked up after the screen went dark: Kuboli greets every time (user, 2026-10-20: the
     * greeting went missing after a few pickups, "busy") */
    s = pet_with(15, 80, 60, 65, 80, false);
    ui_debug_set_state(&s);
    for (int i = 0; i < 4; i++) {
        ui_input_activity();
        run_for(UI_SCREEN_TIMEOUT_MS + 2000);
        run_for(5000);
        const ui_pickup_t r = ui_input_pickup();
        if (r != UI_PICKUP_GREETED) {
            fprintf(stderr, "pickup %d after the screen went dark: result %d, not greeted\n", i, r);
            rc = 1;
        }
        run_for(3000);
    }
    /* on the board LVGL is paused while dark: a reaction running when the screen went off would
     * stay "running"; the screen now waits for the end of a reaction, and a pickup greets */
    ui_input_activity();
    run_for(UI_SCREEN_TIMEOUT_MS - 300);
    ui_debug_react(UI_DEBUG_REACT_YAWN); /* a yawn starts just before the screen timeout: */
    for (int i = 0; i < 50 && ui_screen_is_on(); i++) { /* the screen waits for its end */
        run_for(100);
    }
    {
        const ui_pickup_t r = ui_screen_is_on() ? UI_PICKUP_SCREEN_ON : ui_input_pickup();
        if (r != UI_PICKUP_GREETED) {
            fprintf(stderr, "pickup during a frozen reaction: result %d, not greeted\n", r);
            rc = 1;
        }
    }
    run_for(3000);

    /* growing up (user, 2026-10-21): on the 7th day a three-tier cake waits beside the baby; a
     * tap blows out the candle, sparks swirl and it grows into a child; the same again from
     * child to adult on the first monthly birthday */
    for (int step = 0; step < 2; step++) {
        /* on the birthday itself: 7 days, and one month (2026-09-19 -> 2026-10-19) */
        s = pet_with(step ? 30 : 7, 80, 80, 80, 80, false);
        s.hatch_utc = SCENE_T0 - (step ? 30 : 7) * DAY - 3600;
        s.grown = step ? PET_STAGE_CHILD + 1 : PET_STAGE_BABY + 1;
        ui_debug_set_state(&s);
        ui_input_activity();
        run_for(5500); /* the birthday note first, then "Ich glaube, ich wachse!" */
        rc |= save(dir, step ? "45d-wachsen-torte-kind" : "45a-wachsen-torte");
        if (!ui_debug_growing()) {
            fprintf(stderr, "growing step %d: no cake on the birthday\n", step);
            rc = 1;
        }
        tap(240, 260); /* the child taps Kuboli (or the cake) */
        run_for(600);
        rc |= save(dir, step ? "45e-wachsen-funken-kind" : "45b-wachsen-funken");
        run_for(2000);
        rc |= save(dir, step ? "45f-gewachsen-gross" : "45c-gewachsen-kind");
        if (ui_debug_halo_opa() != 38) { /* the pulsing glow stopped at its last value once */
            fprintf(stderr, "growing step %d: glow left at %u\n", step, ui_debug_halo_opa());
            rc = 1;
        }
        if (pet_stage(ui_pet_state()) != (step ? PET_STAGE_ADULT : PET_STAGE_CHILD) ||
            ui_debug_growing()) {
            fprintf(stderr, "growing step %d: stage %d after the tap\n", step,
                    pet_stage(ui_pet_state()));
            rc = 1;
        }
        run_for(3000);
    }

    /* themes (user, 2026-10-19): ears, nose, teeth or tongue, or new colours */
    static const char *const k_theme_name[PET_THEME_COUNT] = {
        "klassisch", "hamster", "kaetzchen", "huendchen", "blau", "gruen", "lila"};
    for (int t = 1; t < PET_THEME_COUNT; t++) {
        s = pet_with(t == 1 ? 1 : 15, 80, 60, 65, 80, false);
        s.themes = 0x7E;
        s.theme = (uint8_t)t;
        ui_debug_set_state(&s);
        run_for(1500);
        char name[64];
        snprintf(name, sizeof(name), "40-theme-%s", k_theme_name[t]);
        rc |= save(dir, name);
    }
    s = pet_with(4, 80, 60, 65, 80, false);
    s.themes = 0x7E;
    s.theme = PET_THEME_KITTEN;
    ui_debug_set_state(&s);
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(-1000, 0, 0); /* fallen onto its right side: the ears turn along */
        run_for(100);
    }
    run_for(800);
    rc |= save(dir, "40h-kaetzchen-umgefallen");
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(0, -1000, 0);
        run_for(100);
    }
    run_for(800);
    rc |= save(dir, "40i-kaetzchen-kopf");
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(0, 1000, 0);
        run_for(100);
    }
    s.theme = PET_THEME_CLASSIC;
    ui_debug_set_state(&s);
    run_for(500);

    /* reward stars (user, 2026-10-19): a star earned yesterday waits big above Kuboli, a tap
     * claims it and it flies into the top bar; the counter there opens the children's menu */
    s = pet_with(15, 80, 60, 65, 80, false);
    s.stars = 3;
    s.star_pending = 1;
    s.themes = 0;
    s.theme = PET_THEME_CLASSIC;
    s.theme_day = 0;
    ui_debug_set_state(&s);
    ui_input_activity();
    run_for(1500);
    rc |= save(dir, "41a-stern-wartet");
    tap(240, 92 + 56);
    run_for(300);
    rc |= save(dir, "41b-stern-fliegt");
    run_for(800);
    rc |= save(dir, "41c-stern-angekommen");
    if (ui_pet_state()->stars != 4 || ui_pet_state()->star_pending != 0) {
        fprintf(stderr, "tapping the star did not claim it\n");
        rc = 1;
    }
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    printf("LVGL heap before the children's menu: %u bytes used\n",
           (unsigned)(mon.total_size - mon.free_size));
    tap(240, 17); /* the star counter */
    run_for(400);
    rc |= save(dir, "41d-kinder-menue");
    lv_mem_monitor(&mon);
    printf("LVGL heap with the children's menu open: %u bytes used, peak %u\n",
           (unsigned)(mon.total_size - mon.free_size), (unsigned)mon.max_used);
    if (!ui_debug_kids_is_open()) {
        fprintf(stderr, "the star counter did not open the children's menu\n");
        rc = 1;
    }
    lv_point_t p = kids_tile(PET_THEME_PURPLE); /* 2 stars: unlocked and put on */
    tap(p.x, p.y);
    run_for(300);
    rc |= save(dir, "41e-kinder-menue-lila");
    run_for(1500);
    rc |= save(dir, "41f-lila");
    if (ui_debug_kids_is_open() || ui_pet_state()->theme != PET_THEME_PURPLE ||
        ui_pet_state()->stars != 2) {
        fprintf(stderr, "unlocking purple failed (theme %d, stars %d)\n", ui_pet_state()->theme,
                ui_pet_state()->stars);
        rc = 1;
    }
    tap(240, 17);
    run_for(300);
    p = kids_tile(PET_THEME_KITTEN); /* 6 stars: not enough */
    tap(p.x, p.y);
    run_for(400);
    rc |= save(dir, "41g-zu-wenig-sterne");
    p = kids_tile(PET_THEME_BLUE); /* unlocked, but the look changed today already */
    tap(p.x, p.y);
    run_for(400);
    rc |= save(dir, "41h-morgen-wieder");
    if (ui_pet_state()->theme != PET_THEME_PURPLE || ui_pet_state()->stars != 0 ||
        !pet_theme_unlocked(ui_pet_state(), PET_THEME_BLUE)) {
        fprintf(stderr, "second change on one day: theme %d, stars %d\n", ui_pet_state()->theme,
                ui_pet_state()->stars);
        rc = 1;
    }
    tap(240, 480 - 26 - 36); /* close */
    run_for(300);
    if (ui_debug_kids_is_open()) {
        fprintf(stderr, "the close button did not close the children's menu\n");
        rc = 1;
    }
    s = *ui_pet_state();
    s.theme = PET_THEME_CLASSIC;
    ui_debug_set_state(&s);
    run_for(500);

    /* the parents' menu opens after holding the need bar for 3 s, wherever on the bar, also
     * while the controls are hidden (user, 2026-10-21: "harder to open again") */
    static const lv_point_t k_hold[] = {{240, 40}, {240, 64}, {240, 92}, {140, 60},
                                        {340, 60}, {200, 30}, {280, 30}};
    for (size_t i = 0; i < sizeof(k_hold) / sizeof(k_hold[0]); i++) {
        for (int hidden = 0; hidden < 2; hidden++) {
            ui_input_activity();
            run_for(hidden ? 9000 : 300); /* the controls fade out after 8 s */
            g.finger = k_hold[i];
            g.finger_down = true;
            run_for(3300);
            g.finger_down = false;
            run_for(300);
            if (!ui_debug_parents_is_open()) {
                fprintf(stderr, "holding the need bar at %d,%d (%s) did not open the menu\n",
                        (int)k_hold[i].x, (int)k_hold[i].y, hidden ? "controls hidden" : "shown");
                rc = 1;
            }
            ui_debug_close_parents();
            run_for(300);
        }
    }

    ui_input_activity();
    ui_debug_open_parents();
    run_for(500);
    rc |= save(dir, "11-eltern-uhr");
    lv_obj_t *page1 = lv_obj_get_child(lv_obj_get_child(lv_layer_top(), -1), 0);
    lv_obj_t *next = lv_obj_get_child(lv_obj_get_child(page1, -1), -1);
    lv_obj_send_event(next, LV_EVENT_CLICKED, NULL);
    run_for(300);
    rc |= save(dir, "12-eltern-nachtruhe");
    lv_obj_t *panel = lv_obj_get_child(lv_layer_top(), -1);
    lv_obj_t *page2 = lv_obj_get_child(panel, 1);
    lv_obj_t *page2_row = lv_obj_get_child(page2, -1); /* [Timer] [New Kuboli] */
    lv_obj_send_event(lv_obj_get_child(page2_row, 1), LV_EVENT_CLICKED, NULL);
    run_for(300);
    rc |= save(dir, "12b-eltern-neues-kuboli");
    lv_obj_t *page4 = lv_obj_get_child(panel, -1);
    lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(page4, -1), 0), LV_EVENT_CLICKED, NULL);
    run_for(300);
    lv_obj_send_event(lv_obj_get_child(page2_row, 0), LV_EVENT_CLICKED, NULL); /* timer page */
    run_for(300);
    rc |= save(dir, "12c-eltern-timer");
    lv_obj_t *page5 = lv_obj_get_child(panel, -1);
    lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(page5, -1), 0), LV_EVENT_CLICKED, NULL);
    run_for(300); /* back to page 2 */
    lv_obj_t *title = lv_obj_get_child(page1, 0);
    g.finger = (lv_point_t){120, 345}; /* "< Uhr": back to page 1 with the title */
    g.finger_down = true;
    run_for(60);
    g.finger_down = false;
    run_for(300);
    for (int i = 0; i < 5; i++) { /* real taps just below the text (margin) */
        lv_area_t ta;
        lv_obj_get_coords(title, &ta);
        g.finger = (lv_point_t){(ta.x1 + ta.x2) / 2, ta.y2 + 12};
        g.finger_down = true;
        run_for(60);
        g.finger_down = false;
        run_for(250);
    }
    run_for(300);
    rc |= save(dir, "13-admin");

    /* the PIN for the parents' menu (user, 2026-10-21): off by default; set on page 1 */
    ui_debug_close_parents();
    run_for(300);
    ui_debug_open_parents();
    run_for(300);
    panel = lv_obj_get_child(lv_layer_top(), -1);
    page1 = lv_obj_get_child(panel, 0);
    lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(page1, -1), 1), LV_EVENT_CLICKED, NULL);
    run_for(300);
    rc |= save(dir, "14a-pin-seite");
    lv_obj_t *page6 = lv_obj_get_child(panel, -1);
    lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(page6, 2), 0), LV_EVENT_CLICKED, NULL);
    run_for(300);
    rc |= save(dir, "14b-pin-neu");
    pin_type(1234); /* easy to guess: a hint, but allowed */
    run_for(300);
    rc |= save(dir, "14c-pin-leicht");
    pin_type(1234);
    run_for(300);
    rc |= save(dir, "14d-pin-an");
    ui_debug_close_parents();
    run_for(300);

    /* holding the bar now asks for the PIN; three wrong tries lock it for a minute. Real taps
     * on the keys, and every step must show (user, 2026-10-21: the second wrong PIN showed no
     * hint, the 4th dot never lit up) */
    ui_input_activity();
    trace_clear();
    hold_bar();
    rc |= save(dir, "14e-pin-abfrage");
    rc |= expect(ui_pin_is_open() && traced("pin asked"), "holding the bar asks for the PIN");
    rc |= expect(!ui_debug_parents_is_open(), "the parents' menu waits for the PIN");
    pin_tap_digits(111, 3);
    tap_key(0); /* 4th digit: the 4th dot lights up before the PIN is checked */
    rc |= expect(pin_dots() == 4, "the 4th dot lights up");
    run_for(400);
    rc |= expect(pin_dots() == 0 && traced("pin wrong 1"), "a wrong PIN clears the dots");
    rc |= expect_hint("Falsche PIN. Noch 2 Versuche.");
    tap_key(9); /* cancel; the tries are not forgotten by cancelling */
    run_for(400);
    rc |= expect(!ui_pin_is_open() && traced("pin cancelled"), "cancel closes the pad");
    ui_input_activity();
    hold_bar();
    rc |= expect_hint(PIN_PROMPT_TEXT);
    pin_tap(1111);
    run_for(400);
    rc |= expect(traced("pin wrong 2"), "the second wrong PIN after reopening counts");
    rc |= expect_hint("Falsche PIN. Noch 1 Versuch.");
    pin_tap(1112);
    run_for(400);
    rc |= expect(traced("pin locked"), "the third wrong PIN locks");
    rc |= expect_hint("Dreimal falsch. Noch 60 s warten.");
    rc |= save(dir, "14f-pin-gesperrt");
    trace_clear();
    pin_tap(1234); /* the right PIN, but locked: ignored */
    run_for(400);
    rc |= expect(pin_dots() == 0 && !ui_debug_parents_is_open() && !traced("pin ok"),
                 "the locked pad ignores digits");
    for (int i = 0; i < 2; i++) { /* taps keep the screen on while the parent waits */
        run_for(10000);
        tap_key(4);
    }
    run_for(9000);
    rc |= expect_hint("Dreimal falsch. Noch 29 s warten.");
    tap_key(9); /* cancel and come back: still locked */
    run_for(400);
    ui_input_activity();
    hold_bar();
    rc |= expect(ui_pin_is_open(), "the locked pad opens again");
    rc |= expect_hint("Dreimal falsch. Noch 25 s warten.");
    pin_tap(1234);
    run_for(400);
    rc |= expect(!ui_debug_parents_is_open(), "the PIN still does not open while locked");
    for (int i = 0; i < 2; i++) {
        run_for(9000);
        tap_key(4);
    }
    trace_clear();
    run_for(8000);
    rc |= expect(traced("pin unlocked") && !strstr(trace_buf, "unlocked\npin unlocked"),
                 "the lock runs out with the pad open, once");
    rc |= expect_hint(PIN_PROMPT_TEXT);
    pin_tap(1234);
    run_for(400);
    rc |= expect(ui_debug_parents_is_open() && traced("pin ok"), "the right PIN opens the menu");
    ui_debug_close_parents();
    run_for(300);
    /* a right PIN forgets earlier wrong tries */
    ui_input_activity();
    trace_clear();
    hold_bar();
    pin_tap(1111);
    run_for(400);
    rc |= expect(traced("pin wrong 1"), "the tries start again after the right PIN");
    tap_key(9);
    run_for(400);
    /* the screen going off closes the pad and shows Kuboli again later */
    ui_input_activity();
    hold_bar();
    run_for(UI_SCREEN_TIMEOUT_MS + 1000);
    rc |= expect(!ui_pin_is_open(), "the screen going off closes the pad");
    tap(240, 240);
    run_for(500);
    rc |= expect(!ui_debug_root_hidden(), "Kuboli is back after the pad closed");
    ui_pin_reset(); /* what PIN OFF over USB does */
    run_for(300);
    ui_input_activity();
    hold_bar();
    if (!ui_debug_parents_is_open()) {
        fprintf(stderr, "after the PIN reset the menu did not open by holding\n");
        rc = 1;
    }
    ui_debug_close_parents();
    return rc;
}

/* ---- interactive SDL window --------------------------------------------------------------- */

static void key_cb(lv_event_t *e)
{
    switch (lv_event_get_key(e)) {
    case 's':
        ui_input_shake(false);
        break;
    case 'h':
        ui_input_shake(true);
        break;
    case 'a': /* tilt left / level / right (lateral 0.5 g) */
    case 'w':
    case 'd': {
        const int16_t x = lv_event_get_key(e) == 'a' ? 500 : lv_event_get_key(e) == 'd' ? -500 : 0;
        for (int i = 0; i < 30; i++) {
            ui_input_tilt(x, 860, 0);
        }
        break;
    }
    case '+':
        g.utc_base = plat_now(NULL) - (int64_t)g.sim_ms * g.speed * 60 / 1000;
        g.speed *= 60;
        printf("speed %ux\n", g.speed);
        break;
    case '-':
        if (g.speed >= 60) {
            g.utc_base = plat_now(NULL) - (int64_t)g.sim_ms * (g.speed / 60) / 1000;
            g.speed /= 60;
        }
        printf("speed %ux\n", g.speed);
        break;
    default:
        break;
    }
}

static uint32_t tick_real(void)
{
    static uint32_t start;
    if (!start) {
        start = mono_ms();
    }
    return mono_ms() - start;
}

static int interactive(void)
{
    lv_tick_set_cb(tick_real);
    lv_display_t *d = lv_sdl_window_create(W, H);
    lv_sdl_window_set_title(d, "Kuboli Simulator");
    lv_sdl_mouse_create();
    lv_indev_t *kb = lv_sdl_keyboard_create();
    g.utc_base = (int64_t)time(NULL);

    ui_init(&k_platform, NULL, NULL); /* default settings: CET/CEST with summer time */

    lv_group_t *grp = lv_group_create();
    lv_obj_t *keys = lv_obj_create(lv_layer_sys());
    lv_obj_set_hidden(keys, true);
    lv_group_add_obj(grp, keys);
    lv_indev_set_group(kb, grp);
    lv_obj_add_event_cb(keys, key_cb, LV_EVENT_KEY, NULL);

    for (;;) {
        g.sim_ms = tick_real();
        uint32_t wait = lv_timer_handler();
        const struct timespec ts = {.tv_sec = 0,
                                    .tv_nsec = (long)(wait > 20 ? 20 : wait) * 1000000L};
        nanosleep(&ts, NULL);
    }
    return 0;
}

int main(int argc, char **argv)
{
    lv_init();
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--scenes") && i + 1 < argc) {
            return scenes(argv[i + 1]);
        }
        if (!strcmp(argv[i], "--speed") && i + 1 < argc) {
            g.speed = (uint32_t)strtoul(argv[i + 1], NULL, 10);
            i++;
        }
    }
    return interactive();
}
