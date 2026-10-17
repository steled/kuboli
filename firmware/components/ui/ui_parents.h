#ifndef UI_PARENTS_H
#define UI_PARENTS_H

#include <stdbool.h>
#include <stdint.h>

#include "pet_core.h"
#include "ui.h"

/* Parents' menu (ADR 0004, ADR 0016): clock, summer time, night rest. Opened by a 3 s hold.
 * Shows the local time (UTC + current offset) and returns the new UTC time and settings. */

typedef void (*ui_parents_done_cb_t)(bool saved, int64_t new_utc, const ui_settings_t *s);

void ui_parents_open(int64_t now_utc, const ui_settings_t *current, const pet_state_t *pet,
                     ui_parents_done_cb_t done);
bool ui_parents_is_open(void);

#endif
