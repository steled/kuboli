#ifndef PERSIST_H
#define PERSIST_H

#include <stdbool.h>
#include <stdint.h>

#include "save.h"

/* Save game on the board (phase 7, ADR 0018): the "save" partition, written by a low-priority
 * task. Writes are limited to protect the flash: settings at once, the pet when the screen goes
 * off, before switching off (PWR key) or after SAVE_MAX_DIRTY_S at the latest. */

/* Loads the save game. Returns true and fills out if one was found. now_utc stamps saves. */
bool persist_init(save_data_t *out, int64_t (*now_utc)(void));

/* Starts the save task (after the clock is set). */
void persist_start(void);

/* Called from any task; they copy the data and return at once. */
void persist_pet_changed(const pet_state_t *s);
void persist_settings_changed(const save_settings_t *s);
void persist_screen(bool on);
void persist_flush(void); /* save now if anything changed (PWR key: switching off) */

/* Statistics for the admin page. */
uint32_t persist_write_count(void);

#endif
