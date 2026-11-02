#ifndef USBCMD_H
#define USBCMD_H

#include <stdint.h>

/* Commands from a PC over the USB cable (phase 8, docs/power.md): one text line each.
 *   TIME <unix seconds UTC>   set the clock (2026..2099), e.g. tools/set-clock.py
 *   TIME?                     report the clock
 *   LOG                       print the battery log from the TF card (docs/power.md)
 *   PM                        power statistics: awake vs. light sleep, locks
 *   EVENTS                    the event memory (power.c)
 *   STATE                     the star diary (last 7 evenings), the needs, today's star checks
 *   PIN OFF                   forgotten PIN (tools/pin-reset.py)
 *   CRASH                     the watchdog note from before the last reset
 * Only in a developer build (tools/build.sh --dev, CONFIG_KUBOLI_DEV_COMMANDS; not on a child's
 * device, finding B4 in docs/security-report.md):
 *   CHARGE 0|1, SLEEPUSB 0|1  power measurement by hand: charging, light sleep on the cable
 *   MEASURE                   power measurement with a USB meter: charging off, fixed states
 *                             (measure.h), then everything as before
 *   ALDO1 0|1, RAILS 0, DEEP  phase 8 tests: PMU outputs, deep sleep at the next check
 *   SELFTEST                  board self-test, one line per part (boardcheck.h, tools/selftest.py)
 *   TAP x y, HOLD x y ms, DRAG x0 y0 x1 y1 ms    a finger on the screen (pixels)
 *   TILT x y z ms             the position in mg, for a while; KEY n ms: key n held
 *   RUB x0 y0 x y dx n ms     from x0 y0 to x y, n strokes of +-dx there (washing)
 *   SCREEN?                   whether the screen is on, the open view (ui_view), the buttons
 *   PERF START / PERF?        drawing counts from now on / so far (frames, pixels, times)
 * Replies are log lines "usbcmd: OK ..." or "usbcmd: ERR ...". No network involved. */
void usbcmd_start(void (*set_utc)(int64_t utc), int64_t (*now_utc)(void));

#endif
