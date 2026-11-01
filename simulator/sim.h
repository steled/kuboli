/* Test harness of the PC simulator (ADR 0016, ADR 0019): every test runs in its own process
 * on a fresh LVGL and UI, with a virtual finger, a simulated clock and automatic checks. */
#ifndef SIM_H
#define SIM_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"
#include "ui.h"

#define W 480
#define H 480
#define DAY 86400LL
/* Monday 2026-10-19 08:00 UTC; the simulator uses UTC as local time (offset 0) */
#define SCENE_T0 (1792368000LL + 8 * 3600)

/* ---- tests ---------------------------------------------------------------------------------- */

typedef void (*sim_test_fn_t)(void);
void sim_register(const char *name, sim_test_fn_t fn, bool boots);

/* SIM_TEST(feeding) { ... } defines and registers a test */
#define SIM_TEST(name)                                                                             \
    static void test_##name(void);                                                                 \
    __attribute__((constructor)) static void register_##name(void)                                 \
    {                                                                                              \
        sim_register(#name, test_##name, false);                                                   \
    }                                                                                              \
    static void test_##name(void)

/* SIM_TEST_BOOT(name) { ... sim_boot(...) ... }: the test starts the UI itself, as the board
 * does after a restart (saved settings and game) */
#define SIM_TEST_BOOT(name)                                                                        \
    static void test_##name(void);                                                                 \
    __attribute__((constructor)) static void register_##name(void)                                 \
    {                                                                                              \
        sim_register(#name, test_##name, true);                                                    \
    }                                                                                              \
    static void test_##name(void)
void sim_boot(const ui_settings_t *settings, const pet_state_t *initial);

void sim_fail(const char *file, int line, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));
/* a failed check is reported and the test goes on; the test fails at its end */
#define EXPECT(cond, ...)                                                                          \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            sim_fail(__FILE__, __LINE__, __VA_ARGS__);                                             \
        }                                                                                          \
    } while (0)

/* ---- time and input ------------------------------------------------------------------------- */

void run_for(uint32_t ms);
/* draws now, as the LVGL task would (for the test's own pixel checks); the UI itself must never
 * draw outside the LVGL task: on the board that overflows the input or power task's stack */
void sim_refr_now(void);
void at(int64_t utc); /* sets the simulated clock */
int64_t sim_now(void);
void tap(int32_t x, int32_t y);
void press(int32_t x, int32_t y); /* finger down and held (release with release()) */
void release(void);
void drag(lv_point_t a, lv_point_t b, uint32_t ms, bool release);
void move_to(lv_point_t b, uint32_t ms);
void hold_bar(void); /* a real 3.3 s hold on the need bar */
/* the board lies so from now on (accelerometer in mg, read at 10 Hz like the board), then
 * runs ms */
void tilt_for(int16_t x, int16_t y, int16_t z, uint32_t ms);
/* ms between accelerometer samples (100 by default); the board delivers fewer when the display
 * lock is busy (2026-11-01: 4 to 6 per second) */
void sim_tilt_period(uint32_t ms);
/* Board timing: drawing costs simulated time as on the board, so busy screens read the finger
 * less often (confetti made washing harder on the board, user 2026-10-21). Off by default. */
void sim_board_timing(bool on);
/* drawing: the mean share of the screen drawn per frame since sim_frames_reset() */
void sim_frames_reset(void);
double sim_frames_mean_share(void);
/* every frame sent to the panel since sim_frames_reset(), also outside the LVGL timer */
int sim_frames_count(void);
/* LVGL paused: screen off, or a still picture (night light) */
bool sim_lvgl_paused(void);
/* how long LVGL ran (the chip awake at full speed on the board) since sim_lvgl_run_reset() */
void sim_lvgl_run_reset(void);
uint64_t sim_lvgl_run_ms(void);
/* By default the screen going off pauses LVGL as on the board; this keeps it running (only for
 * tests of something else). */
void sim_no_pause(void);
bool sim_display_on(void);
uint8_t sim_brightness(void);

/* ---- state ---------------------------------------------------------------------------------- */

/* a hatched pet: age in days, needs in percent */
pet_state_t pet_with(int64_t age_days, int sat, int energy, int fun, int hyg, bool asleep);
void set_pet(const pet_state_t *s);

/* ---- output and automatic checks ------------------------------------------------------------ */

/* Renders the screen; writes NAME.png into the output directory (if any) and runs the automatic
 * checks on what is shown. */
void shot(const char *name);

/* Kubolis parts belong together (sim_kuboli.c): hat on the head (want_hat: 1 a birthday, 0 none,
 * -1 either), curl, ears, eyes above the mouth, in the face's own frame. Call when Kuboli has
 * settled. */
void check_kuboli(const char *ctx, int want_hat);

/* Finding things by what they show (menus): the visible label with exactly this text; a real
 * tap on it (on its button, if it is the label of one); the n-th visible object of a class on
 * the top layer (rollers, sliders, switches in menu order); setting a roller as by scrolling. */
lv_obj_t *find_text(const char *text);
bool tap_text(const char *text);
lv_obj_t *nth_shown(const lv_obj_class_t *cls, int n);
void set_roller(lv_obj_t *roller, uint32_t index);
/* the game the UI handed to the board's persistence last (ui_platform_t.state_changed) and how
 * often; NULL if never */
const pet_state_t *sim_stored_state(int *count);
/* the settings the UI saved last (ui_platform_t.settings_changed), NULL if none */
const ui_settings_t *sim_saved_settings(void);
/* Firmware update (ADR 0021): the files on the TF card (n -1: no card; empty by default); the
 * file the UI had copied (NULL if none) and the copy's progress the board reports (0..99, 100
 * done, -1 failed); the version kept for tonight (NULL if none; sim_update_keep() as if kept
 * before a restart); whether the UI switched to the copy; the last result the board reports */
#define SIM_FIRMWARE_VERSION "v0.10.0-38-gf054e66"
void sim_update_card(const ui_update_file_t *files, int n);
const char *sim_update_prepared(void);
void sim_update_progress(int percent);
void sim_update_keep(const char *version);
const char *sim_update_tonight(void);
bool sim_update_switched(void);
void sim_update_result(const char *text);

/* the ball button, hide and seek, every round tapped (the first misses ones wrong) until the
 * game closes; false if the chooser or the game did not show up or it never ended */
bool play_hide_game(int misses);
/* the game's Kuboli wears the stage and theme of the big one (st, th: for the message) */
void expect_game_look(int st, int th);
/* the game's Kuboli (visible, standing) has a white sparkle in each eye like the big one (user,
 * 2026-10-23: the eyes looked dead) */
void expect_game_eyes_shine(int st, int th);

/* a pixel of the last rendered screen */
lv_color_t sim_pixel(int32_t x, int32_t y);

/* the automatic checks of shot() without a screenshot or reference hash (random tests) */
void check_screen(const char *ctx);

/* Everything back to normal (sim_kuboli.c): a text dump of all of Kubolis objects (visibility,
 * opacity, colours, size, turn, position unless animated); free() it. expect_same_look() fails
 * with the first differences. */
char *kuboli_snapshot(void);
bool kuboli_settled(void);
const char *kuboli_unrest(void); /* why it is not settled, "" if it is */
/* kuboli_snapshot() of a fresh copy of the test after setup() (a fork): the reference for "as
 * if it never happened"; call it before the test changes anything */
char *fresh_snapshot(
    void (*setup)(void)); /* no reaction and no finite animation of its objects is running */
void expect_same_look(const char *ctx, const char *before);

/* UI events (ui_platform_t.trace) since the last trace_clear() */
void trace_clear(void);
bool traced(const char *event);
const char *trace_text(void);
/* sounds played since the last trace_clear() are traced as "sound NAME" */

#endif
