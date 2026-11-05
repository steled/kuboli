#ifndef UI_PARENTS_H
#define UI_PARENTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "pet_core.h"
#include "ui.h"

/* Parents' menu (ADR 0004, ADR 0016): clock, summer time, night rest. Opened by a 3 s hold.
 * Shows the local time (UTC + current offset) and returns the new UTC time and settings. */

/* clock_set: the date/time rollers were changed; only then new_utc is meant to set the clock
 * (saving unchanged rollers must not set the clock back to the time the menu was opened). */
typedef void (*ui_parents_done_cb_t)(bool saved, bool clock_set, int64_t new_utc,
                                     const ui_settings_t *s);
/* Admin page (developer tools, docs/backlog.md): reached by tapping the title 5 times. */
typedef enum {
    UI_ADMIN_NEEDS_LOW = 0, /* all needs ~25 %, satiety just above the low threshold */
    UI_ADMIN_PLUS_HOUR,     /* let one hour pass for the pet at once */
    UI_ADMIN_PLUS_DAY,      /* age + 1 day (stages) */
    UI_ADMIN_RESET,         /* parents' page: a new Kuboli after the safety question */
    UI_ADMIN_POWER_LOG,     /* battery log on the TF card on/off (phase 8 discharge tests) */
    UI_ADMIN_POWER_SAVE,    /* sleep and clock scaling on/off (phase 8 comparisons) */
    UI_ADMIN_STAR,          /* a reward star waits to be tapped (tests without waiting a day) */
} ui_admin_action_t;
typedef void (*ui_parents_admin_cb_t)(ui_admin_action_t a);
typedef void (*ui_parents_info_cb_t)(char *buf, size_t len); /* text for the admin page */

/* Timer page (user, 2026-10-19): minutes > 0 starts the timer, 0 stops it. */
typedef void (*ui_parents_timer_cb_t)(int minutes);
/* PIN page (user, 2026-10-21): pin_changed(on, pin) is applied and saved at once. */

/* Firmware update (ADR 0021, user 2026-11-01) on the page "Gerät": texts may be NULL. files()
 * lists the card (-1: no card); prepare() copies a file into the free slot and progress() tells
 * how far (0..99, 100 done, -1 failed: then result() says why); keep() remembers the copy for
 * tonight (NULL forgets it); switch_now() boots it (the menu is closed first). */
typedef struct {
    const char *version;         /* running */
    const char *tonight;         /* the version kept for tonight */
    const char *(*result)(void); /* the last update's result */
    int (*files)(ui_update_file_t *out, int max);
    void (*prepare)(const char *name);
    int (*progress)(void);
    void (*keep)(const char *version);
    void (*switch_now)(void);
} ui_parents_update_t;

void ui_parents_open(int64_t now_utc, const ui_settings_t *current, const pet_state_t *pet,
                     ui_parents_done_cb_t done, ui_parents_admin_cb_t admin,
                     ui_parents_info_cb_t info, void (*volume_preview)(uint8_t volume),
                     int64_t timer_end_utc, ui_parents_timer_cb_t timer,
                     void (*pin_changed)(bool on, uint16_t pin), void (*lang_changed)(uint8_t lang),
                     const ui_parents_update_t *update);
/* the page "Gerät" at once (the menu built again after the language changed) */
void ui_parents_show_device(void);
bool ui_parents_is_open(void);
/* closes the menu without saving (simulator scenes) */
void ui_parents_close(void);

#endif
