/* Kuboli PC simulator (ADR 0016, ADR 0019).
 *   kuboli_sim [--speed N]       SDL window; mouse = touch, keys: s shake, h hard shake,
 *                                a / w / d tilt left / level / right,
 *                                + / - change the speed of the simulated clock (default 1x)
 *   kuboli_sim --test [-j N] [-v] [--list] [--out DIR] [NAME...]
 *                                headless tests, each in its own process (sim.c)
 *   kuboli_sim --scenes DIR      all tests, screenshots as PNG files into DIR */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "lvgl.h"
#include "sim.h"
#include "ui.h"

int sim_run_tests(int argc, char **argv);
extern const ui_platform_t sim_platform;

#if LV_USE_SDL
static struct {
    int64_t utc_base; /* real UTC at sim_ms == 0 */
    uint32_t sim_ms;
    uint32_t speed; /* simulated seconds per real second */
} g = {.speed = 1};

static uint32_t mono_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

static int64_t plat_now(void *ctx)
{
    (void)ctx;
    return g.utc_base + (int64_t)g.sim_ms * g.speed / 1000;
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

    static ui_platform_t platform; /* with the faster clock of the window */
    platform = sim_platform;
    platform.now_utc = plat_now;
    ui_init(&platform, NULL, NULL); /* default settings: CET/CEST with summer time */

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

#else
static int interactive(void)
{
    fprintf(stderr, "this build has no window (tests only): kuboli_sim --test\n");
    return 2;
}
#endif

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "--test")) {
        return sim_run_tests(argc - 2, argv + 2);
    }
    if (argc > 2 && !strcmp(argv[1], "--scenes")) {
        char *args[] = {"--out", argv[2]};
        return sim_run_tests(2, args);
    }
    lv_init();
#if LV_USE_SDL
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--speed") && i + 1 < argc) {
            g.speed = (uint32_t)strtoul(argv[i + 1], NULL, 10);
            i++;
        }
    }
#endif
    return interactive();
}
