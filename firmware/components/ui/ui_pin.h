#ifndef UI_PIN_H
#define UI_PIN_H

#include <stdbool.h>
#include <stdint.h>

/* PIN pad for the parents' menu (user, 2026-10-21): 4 digits, a keypad 0-9 with "back" and
 * "cancel". done() gets the PIN shortly after the 4th digit (0..9999, the 4th dot shows first),
 * or -1 when cancelled; the pad stays open until the caller closes or clears it. */
typedef void (*ui_pin_done_cb_t)(int pin);

void ui_pin_open(const char *title, const char *hint, ui_pin_done_cb_t done);
/* Clears the digits for another try, with a new title and hint (NULL keeps them). */
void ui_pin_retry(const char *title, const char *hint, uint32_t hint_color);
/* Wrong PIN: the dots shake. */
void ui_pin_shake(void);
/* Locked: the digit keys are dimmed and ignored, cancel still works. */
void ui_pin_set_locked(bool locked);
bool ui_pin_is_open(void);
void ui_pin_close(void);

/* true for PINs that are easy to guess: one digit four times, a run up or down (1234, 9876),
 * two pairs (1212, 1122) or a year 1900..2099; a hint only, they are allowed */
bool ui_pin_weak(uint16_t pin);

#endif
