#ifndef USBCMD_H
#define USBCMD_H

#include <stdint.h>

/* Commands from a PC over the USB cable (phase 8, docs/power.md): one text line each.
 *   TIME <unix seconds UTC>   set the clock (2026..2099), e.g. tools/set-clock.py
 *   TIME?                     report the clock
 * Replies are log lines "usbcmd: OK ..." or "usbcmd: ERR ...". No network involved. */
void usbcmd_start(void (*set_utc)(int64_t utc), int64_t (*now_utc)(void));

#endif
