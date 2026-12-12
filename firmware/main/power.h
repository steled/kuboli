#ifndef POWER_H
#define POWER_H

#include <stdbool.h>
#include <stdint.h>

#include "sdkconfig.h"

/* Power management (phase 8, docs/power.md): clock scaling 80-240 MHz, automatic light sleep on
 * battery while the screen is off, LVGL paused while dark. Power saving can be switched off on
 * the admin page to compare both states with the same firmware. */

void power_init(void);
void power_start(void); /* after the UI exists: background tick and USB check */
void power_screen(bool on);
/* the lit screen shows a still picture (night light): pause drawing as when dark */
void power_still(bool still);
#if CONFIG_KUBOLI_MICROPHONE
void power_listening(bool on); /* the voice trial: a still picture while listening (ADR 0029) */
#endif
/* power measurement: light sleep also on the cable (the USB console drops meanwhile) */
void power_test_sleep_on_usb(bool on);
/* Before the screen comes on: undoes the deep sleep of long darkness (touch controller). */
void power_wake(void);
/* Tests (USB command DEEP): the deep sleep follows within 2 s of darkness. */
void power_deep_soon(void);
void power_toggle_save(void);
bool power_saving(void);
uint32_t power_input_period_ms(void); /* sensor polling: slower while the screen is off */
/* long darkness (panel deep standby, touch asleep): the input task waits for interrupts */
bool power_deep(void);
/* Tests (USB command WOMSLEEP 0): the input task polls in the deep sleep as before the IMU's
 * Wake on Motion, for comparing nights (issue #26). On again after a restart. */
void power_set_wom_sleep(bool on);
bool power_wom_sleep(void);
const char *power_status(void);

/* Event memory for tests on battery (no console): the last events with a timestamp, printed to
 * the console when USB is plugged in again. Also logged at once. */
void power_event(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void power_dump_events(void);

#endif
