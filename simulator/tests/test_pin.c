/* The PIN for the parents' menu (user, 2026-10-21): off by default, set on page 1; three wrong
 * tries lock it for a minute; PIN OFF over USB clears it. */
#include <string.h>

#include "sim.h"
#include "ui_pin.h"

#define PROMPT "Bitte die PIN fürs Eltern-Menü eingeben."

static lv_obj_t *pad(void)
{
    return lv_obj_get_child(lv_layer_top(), -1);
}

/* one key of the pad, 0..11 in screen order (1-9, cancel, 0, back), with a real tap
 * (3 x 4 keys of 96 x 58 px, 8 px apart, from y 148) */
static void tap_key(int k)
{
    tap(240 + (k % 3 - 1) * 104, 148 + (k / 3) * 66 + 29);
    run_for(150);
}

/* the first n digits of a four-digit PIN, tapped */
static void pin_tap_digits(int pin, int n)
{
    const int d[4] = {pin / 1000 % 10, pin / 100 % 10, pin / 10 % 10, pin % 10};
    for (int i = 0; i < n; i++) {
        tap_key(d[i] == 0 ? 10 : d[i] - 1);
    }
}

static void pin_tap(int pin)
{
    pin_tap_digits(pin, 4);
}

/* filled dots (children 2-5 of the pad: title, hint, dots, keys), -1 without a pad */
static int pin_dots(void)
{
    if (!ui_pin_is_open()) {
        return -1;
    }
    int n = 0;
    for (int i = 0; i < 4; i++) {
        n += lv_obj_get_style_bg_opa(lv_obj_get_child(pad(), 2 + i), 0) == LV_OPA_COVER;
    }
    return n;
}

static const char *hint(void)
{
    return ui_pin_is_open() ? lv_label_get_text(lv_obj_get_child(pad(), 1)) : "(no pad)";
}

#define EXPECT_HINT(want)                                                                          \
    EXPECT(strcmp(hint(), want) == 0, "PIN hint '%s', expected '%s'", hint(), want)

/* sets PIN 1234 in the parents' menu (weak: a hint, but allowed) */
static void set_pin_1234(bool shots)
{
    ui_input_activity();
    ui_debug_open_parents();
    run_for(300);
    lv_obj_t *panel = pad();
    lv_obj_t *page1 = lv_obj_get_child(panel, 0);
    lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(page1, -1), 1), LV_EVENT_CLICKED, NULL);
    run_for(300);
    if (shots) {
        shot("14a-pin-seite");
    }
    tap_text("PIN festlegen"); /* on the page "Gerät" (2026-11-01) */
    run_for(300);
    if (shots) {
        shot("14b-pin-neu");
    }
    pin_tap(1234);
    run_for(300);
    if (shots) {
        shot("14c-pin-leicht");
    }
    EXPECT(strstr(hint(), "Leicht zu erraten"), "no hint for an easy PIN: '%s'", hint());
    pin_tap(1234);
    run_for(300);
    if (shots) {
        shot("14d-pin-an");
    }
    ui_debug_close_parents();
    run_for(300);
}

SIM_TEST(pin_set_and_reset)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    set_pin_1234(true);
    ui_input_activity();
    hold_bar();
    shot("14e-pin-abfrage");
    EXPECT(ui_pin_is_open(), "holding the bar does not ask for the PIN");
    pin_tap(1234);
    run_for(400);
    EXPECT(ui_debug_parents_is_open(), "the right PIN did not open the parents' menu");
    ui_debug_close_parents();
    ui_pin_reset(); /* what PIN OFF over USB does */
    run_for(300);
    ui_input_activity();
    hold_bar();
    EXPECT(ui_debug_parents_is_open(), "after the PIN reset the menu did not open by holding");
}

/* every step must show (user, 2026-10-21: the second wrong PIN showed no hint, the 4th dot never
 * lit up, "no minute to wait") */
SIM_TEST(pin_wrong_and_locked)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    set_pin_1234(false);
    ui_input_activity();
    trace_clear();
    hold_bar();
    EXPECT(ui_pin_is_open() && traced("pin asked"), "holding the bar asks for the PIN");
    EXPECT(!ui_debug_parents_is_open(), "the parents' menu waits for the PIN");
    pin_tap_digits(111, 3);
    tap_key(0); /* 4th digit: the 4th dot lights up before the PIN is checked */
    EXPECT(pin_dots() == 4, "the 4th dot does not light up (%d)", pin_dots());
    run_for(400);
    EXPECT(pin_dots() == 0 && traced("pin wrong 1"), "a wrong PIN does not clear the dots");
    EXPECT_HINT("Falsche PIN. Noch 2 Versuche.");
    tap_key(9); /* cancel; the tries are not forgotten by cancelling */
    run_for(400);
    EXPECT(!ui_pin_is_open() && traced("pin cancelled"), "cancel does not close the pad");
    ui_input_activity();
    hold_bar();
    EXPECT_HINT(PROMPT);
    pin_tap(1111);
    run_for(400);
    EXPECT(traced("pin wrong 2"), "the second wrong PIN after reopening does not count");
    EXPECT_HINT("Falsche PIN. Noch 1 Versuch.");
    pin_tap(1112);
    run_for(400);
    EXPECT(traced("pin locked"), "the third wrong PIN does not lock");
    EXPECT_HINT("Dreimal falsch. Noch 60 s warten.");
    shot("14f-pin-gesperrt");
    trace_clear();
    pin_tap(1234); /* the right PIN, but locked: ignored */
    run_for(400);
    EXPECT(pin_dots() == 0 && !ui_debug_parents_is_open() && !traced("pin ok"),
           "the locked pad takes digits");
    for (int i = 0; i < 2; i++) { /* taps keep the screen on while the parent waits */
        run_for(10000);
        tap_key(4);
    }
    run_for(9000);
    EXPECT_HINT("Dreimal falsch. Noch 29 s warten.");
    tap_key(9); /* cancel and come back: still locked */
    run_for(400);
    ui_input_activity();
    hold_bar();
    EXPECT(ui_pin_is_open(), "the locked pad does not open again");
    /* the countdown changes once a second; where in that second this check falls depends on
     * how long the steps before took */
    EXPECT(strcmp(hint(), "Dreimal falsch. Noch 25 s warten.") == 0 ||
               strcmp(hint(), "Dreimal falsch. Noch 24 s warten.") == 0,
           "PIN hint '%s', expected 25 or 24 s", hint());
    pin_tap(1234);
    run_for(400);
    EXPECT(!ui_debug_parents_is_open(), "the PIN opens the menu while locked");
    for (int i = 0; i < 2; i++) {
        run_for(9000);
        tap_key(4);
    }
    trace_clear();
    run_for(8000);
    EXPECT(traced("pin unlocked") && !strstr(trace_text(), "unlocked\npin unlocked"),
           "the lock does not run out once with the pad open");
    EXPECT_HINT(PROMPT);
    pin_tap(1234);
    run_for(400);
    EXPECT(ui_debug_parents_is_open() && traced("pin ok"), "the right PIN does not open the menu");
    ui_debug_close_parents();
    run_for(300);
    /* a right PIN forgets earlier wrong tries */
    ui_input_activity();
    trace_clear();
    hold_bar();
    pin_tap(1111);
    run_for(400);
    EXPECT(traced("pin wrong 1"), "the tries do not start again after the right PIN");
    tap_key(9);
    run_for(400);
    /* the screen going off closes the pad and shows Kuboli again later */
    ui_input_activity();
    hold_bar();
    run_for(UI_SCREEN_TIMEOUT_MS + 1000);
    EXPECT(!ui_pin_is_open(), "the screen going off does not close the pad");
    tap(240, 240);
    run_for(500);
    EXPECT(!ui_debug_root_hidden(), "Kuboli is not back after the pad closed");
}

/* the lock is a minute of real time: the board pauses LVGL and its clock while the screen is
 * dark, so a parent who put Kuboli away for a while must not find it still locked */
SIM_TEST(pin_lock_runs_in_the_dark)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    set_pin_1234(false);
    ui_input_activity();
    hold_bar();
    for (int i = 0; i < 3; i++) {
        pin_tap(1111);
        run_for(400);
    }
    EXPECT_HINT("Dreimal falsch. Noch 60 s warten.");
    run_for(UI_SCREEN_TIMEOUT_MS + 120000); /* dark for two minutes */
    EXPECT(!sim_display_on(), "the screen did not go off");
    ui_input_activity(); /* a key */
    run_for(500);
    trace_clear();
    hold_bar();
    EXPECT_HINT(PROMPT);
    pin_tap(1234);
    run_for(400);
    EXPECT(ui_debug_parents_is_open(), "still locked after two minutes in the dark");
}

/* the back key takes the last digit away; then the right PIN still opens */
SIM_TEST(pin_back_key)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    set_pin_1234(false);
    ui_input_activity();
    hold_bar();
    pin_tap_digits(1299, 3); /* 1, 2, 9 */
    EXPECT(pin_dots() == 3, "three digits, %d dots", pin_dots());
    tap_key(11); /* back */
    EXPECT(pin_dots() == 2, "back did not take a digit away (%d dots)", pin_dots());
    tap_key(11);
    tap_key(11);
    tap_key(11); /* more back than digits: nothing breaks */
    EXPECT(pin_dots() == 0, "back below zero (%d dots)", pin_dots());
    pin_tap(1234);
    run_for(400);
    EXPECT(ui_debug_parents_is_open(), "the right PIN after back did not open the menu");
}

/* the screen goes off between the 4th digit and its check: nothing is left over */
SIM_TEST(pin_dark_during_check)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    set_pin_1234(false);
    ui_input_activity();
    hold_bar();
    pin_tap_digits(1234, 3);
    tap(240 + (3 % 3 - 1) * 104, 148 + (3 / 3) * 66 + 29); /* "4": the check follows in 250 ms */
    ui_set_screen_on(false);
    run_for(2000);
    EXPECT(!ui_pin_is_open() && !ui_debug_parents_is_open(), "the pad or menu survived the dark");
    ui_input_activity();
    run_for(500);
    EXPECT(!ui_debug_root_hidden(), "Kuboli is not back");
}
