#ifndef NIGHTSLEEP_H
#define NIGHTSLEEP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The ESP32's real deep sleep in the night rest (ADR 0025; nightsleep.c). */
void nightsleep_boot(void);             /* early in app_main: was this a wake from the night? */
bool nightsleep_quiet_start(void);      /* woken by the timer: the screen stays dark */
bool nightsleep_woken_by_key(void);     /* a key woke it (KEY3 then is no diagnostic mode) */
int nightsleep_take_key(void);          /* the key that woke it (board_key_t), once; -1 none */
const char *nightsleep_wake_note(void); /* for the event log, NULL if no wake */
/* The i-th last wake from a night (0 = newest) as a line, kept over restarts; 0 if none. */
int nightsleep_history(int i, char *buf, size_t len);
bool nightsleep_app_confirmed(void); /* the running app may not be rolled back any more */
/* Saves, arms the keys and a timer at left_s + 60 s, and sleeps; does not return. */
void nightsleep_enter(int64_t now_utc, int64_t left_s);

#endif
