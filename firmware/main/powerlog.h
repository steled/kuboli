#ifndef POWERLOG_H
#define POWERLOG_H

#include <stdbool.h>
#include <stdint.h>

/* Battery log for discharge tests (phase 8, docs/power.md): while enabled on the admin page,
 * one CSV line every POWERLOG_PERIOD_S is appended to POWERLOG_FILE on the TF card and synced,
 * so the last line survives the battery running empty. Off after every restart. */

#define POWERLOG_FILE "/sdcard/KUBOPWR.CSV"
/* every 30 min: writing and syncing every 5 min cost ~10 mA itself (2026-11-07) */
#define POWERLOG_PERIOD_S 1800

void powerlog_toggle(int64_t (*now_utc)(void));
bool powerlog_enabled(void);
void powerlog_screen(bool on); /* counts the screen-on time */
const char *powerlog_status(void);
/* Prints POWERLOG_FILE as log lines "usbcmd: LOG <line>" and "usbcmd: OK LOG <n> lines"
 * (mounts the card if needed). */
void powerlog_dump(void);
/* Deletes POWERLOG_FILE for the next test (developer build): "usbcmd: OK LOG CLEAR", refused
 * while the log is on (the task may be writing). */
void powerlog_clear(void);

#endif
