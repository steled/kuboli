#pragma once

/* What hung before a task watchdog reset (2026-10-20): on battery there is no console, so the
 * watchdog ISR notes the stuck and running tasks plus the last step a task marked with
 * crashinfo_step(); it survives the reset in RTC memory and shows on the admin page. */

/* Call early at boot: takes over a note from before the reset (and logs it). */
void crashinfo_boot(void);
/* Marks a step that might hang (short literal, e.g. "sd mount"); NULL clears it. */
void crashinfo_step(const char *step);
/* The note from before the last reset, "" if there was none. */
const char *crashinfo_last(void);
/* Program counters of the watchdog core before the reset, hex, "" if none (addr2line). */
const char *crashinfo_backtrace(void);
/* For lv_log_register_print_cb(): keeps the last LVGL warning or error. */
void crashinfo_lvgl_log(int level, const char *buf);
