/* Firmware update from the TF card (ADR 0021, user 2026-11-01): the parents' menu shows the
 * running version on the page "Gerät", lists the files on the card and copies the chosen one
 * into the free app slot at once (the card may come out then); it switches to it "now" or
 * "tonight" (night rest, dark screen, nothing open, USB or at least half a battery). */
#include <string.h>

#include "fwupdate.h"
#include "sim.h"

#define HOUR 3600

static const ui_update_file_t k_files[] = {
    {"V0_11_0.BIN", "v0.11.0", FWU_OK},
    {"OLD.BIN", "v0.9.0", FWU_NOT_NEWER},
    {"NOTES.BIN", "", FWU_NOT_FIRMWARE},
};

static void open_device_page(void)
{
    sim_update_card(k_files, 3);
    ui_input_activity();
    hold_bar();
    EXPECT(ui_debug_parents_is_open(), "holding the bar did not open the parents' menu");
    EXPECT(tap_text(LV_SYMBOL_SETTINGS), "no gear button for the page \"Gerät\"");
}

static void choose_new_file(void)
{
    open_device_page();
    EXPECT(tap_text("Update …"), "no \"Update …\" on the page \"Gerät\"");
    EXPECT(tap_text("V0_11_0.BIN  v0.11.0"), "the fitting file is not offered");
}

static void ok_battery(bool usb, uint8_t pct)
{
    const ui_battery_t b = {.pct = pct, .usb = usb};
    ui_set_battery(&b);
}

/* the copy into the free slot runs and ends (the board reports its progress) */
static void copy_done(const char *shot_name)
{
    EXPECT(sim_update_prepared() && strcmp(sim_update_prepared(), "V0_11_0.BIN") == 0,
           "the chosen file is not copied");
    run_for(300);
    EXPECT(find_text("Wird vorbereitet … 0 %") != NULL, "no progress while copying");
    sim_update_progress(55);
    run_for(500);
    EXPECT(find_text("Wird vorbereitet … 55 %") != NULL, "the progress does not move");
    if (shot_name) {
        shot(shot_name);
    }
    sim_update_progress(100);
    run_for(500);
}

/* the page "Gerät": version, the update, the PIN */
SIM_TEST(update_device_page)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_device_page();
    run_for(300);
    shot("15a-eltern-geraet");
    EXPECT(find_text("Firmware " SIM_FIRMWARE_VERSION) != NULL, "the running version is missing");
    EXPECT(find_text("Update …") != NULL && find_text("PIN festlegen") != NULL,
           "update and PIN are not both on the page");
    EXPECT(tap_text("Update …"), "no \"Update …\"");
    run_for(300);
    shot("15b-eltern-update");
    EXPECT(find_text("V0_11_0.BIN  v0.11.0") != NULL, "the fitting file is not listed");
    EXPECT(find_text("OLD.BIN  v0.9.0: nicht neuer") != NULL, "an older file without its reason");
    EXPECT(find_text("NOTES.BIN: keine Firmware") != NULL, "a foreign file without its reason");
    tap_text("OLD.BIN  v0.9.0: nicht neuer"); /* only words, no button */
    EXPECT(find_text("v0.9.0 einspielen?") == NULL, "an older file can be chosen");
    EXPECT(sim_update_prepared() == NULL, "something was copied");
    EXPECT(tap_text(LV_SYMBOL_LEFT " Gerät"), "no way back to \"Gerät\"");
    EXPECT(find_text("Update …") != NULL, "back did not lead to \"Gerät\"");
}

SIM_TEST(update_no_card)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_device_page();
    sim_update_card(NULL, -1);
    tap_text("Update …");
    EXPECT(find_text("Keine TF-Karte gefunden.") != NULL, "no note that the card is missing");
    sim_update_card(NULL, 0);
    tap_text(LV_SYMBOL_LEFT " Gerät");
    tap_text("Update …");
    EXPECT(find_text("Keine Firmware-Datei (*.BIN) auf der Karte.") != NULL,
           "no note that the card holds no firmware");
}

/* "Jetzt": copied, then the screen goes dark and it switches at once */
SIM_TEST(update_now)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ok_battery(false, 80);
    choose_new_file();
    run_for(300);
    shot("15c-eltern-update-wann");
    EXPECT(find_text("v0.11.0 einspielen?") != NULL, "no question which version");
    EXPECT(tap_text("Jetzt"), "no \"Jetzt\"");
    EXPECT(!sim_update_switched(), "switched before the copy was done");
    copy_done("15e-eltern-update-kopiert");
    EXPECT(sim_update_switched(), "\"Jetzt\" did not switch to the new firmware");
    EXPECT(!ui_debug_parents_is_open() && !ui_screen_is_on(), "the menu or the screen stayed on");
}

SIM_TEST(update_cancel)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    choose_new_file();
    EXPECT(tap_text("Abbrechen"), "no \"Abbrechen\"");
    EXPECT(find_text("V0_11_0.BIN  v0.11.0") != NULL, "cancel did not go back to the list");
    run_for(1000);
    EXPECT(sim_update_prepared() == NULL && !sim_update_switched(), "cancel installed the file");
}

/* the copy fails (card pulled, a broken file): the reason is shown, nothing switches */
SIM_TEST(update_copy_fails)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    choose_new_file();
    tap_text("Heute Nacht");
    sim_update_result("Kopieren fehlgeschlagen: Datei beschädigt");
    sim_update_progress(-1);
    run_for(500);
    shot("15f-eltern-update-fehler");
    EXPECT(find_text("Kopieren fehlgeschlagen: Datei beschädigt") != NULL, "no reason shown");
    EXPECT(sim_update_tonight() == NULL && !sim_update_switched(), "a failed copy is kept");
}

/* "Heute Nacht": copied at once, the card may come out; it switches only in the night rest, with
 * the screen dark, nothing open, enough power */
SIM_TEST(update_tonight)
{
    at(SCENE_T0); /* 10:00 local */
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ok_battery(false, 80);
    choose_new_file();
    EXPECT(tap_text("Heute Nacht"), "no \"Heute Nacht\"");
    copy_done(NULL);
    run_for(300);
    shot("15d-eltern-update-nachts");
    EXPECT(find_text("Heute Nacht: v0.11.0. Die Karte darf raus.") != NULL,
           "the page does not say what waits and that the card may come out");
    EXPECT(sim_update_tonight() && strcmp(sim_update_tonight(), "v0.11.0") == 0,
           "the board was not told to keep it for tonight");
    sim_update_card(NULL, -1); /* the card comes out */
    tap_text(LV_SYMBOL_LEFT " Zurück");
    tap_text("Abbrechen");
    run_for(UI_SCREEN_TIMEOUT_MS + 5000); /* dark by day */
    EXPECT(!sim_update_switched(), "switched by day");

    ok_battery(false, 40);              /* night, dark, but little battery and no cable */
    at(SCENE_T0 + 12 * HOUR + 30 * 60); /* 22:30 */
    run_for(60 * 1000);
    EXPECT(!sim_update_switched(), "switched on a low battery without a cable");

    ok_battery(true, 40); /* the cable */
    run_for(60 * 1000);
    EXPECT(sim_update_switched(), "not switched in the night rest with the cable");
}

SIM_TEST(update_tonight_waits_for_dark)
{
    at(SCENE_T0 + 12 * HOUR + 30 * 60); /* 22:30, in the night rest */
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    set_pet(&s);
    ok_battery(false, 60);
    choose_new_file();
    tap_text("Heute Nacht");
    copy_done(NULL);
    run_for(10 * 1000); /* the menu is open, the screen on */
    EXPECT(!sim_update_switched(), "switched while the parents' menu was open");
    tap_text(LV_SYMBOL_LEFT " Zurück");
    tap_text("Abbrechen");
    ui_input_activity();
    run_for(5000); /* screen on in the night */
    EXPECT(!sim_update_switched(), "switched while the screen was on");
    run_for(UI_SCREEN_TIMEOUT_MS + 60 * 1000);
    EXPECT(sim_update_switched(), "not switched once dark");
}

/* the parents change their mind */
SIM_TEST(update_tonight_called_off)
{
    at(SCENE_T0);
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ok_battery(true, 80);
    choose_new_file();
    tap_text("Heute Nacht");
    copy_done(NULL);
    EXPECT(tap_text("Nicht einspielen"), "no way to call it off");
    EXPECT(find_text("Heute Nacht: v0.11.0. Die Karte darf raus.") == NULL,
           "still waiting after calling it off");
    EXPECT(sim_update_tonight() == NULL, "the board still keeps it for tonight");
    tap_text(LV_SYMBOL_LEFT " Zurück");
    tap_text("Abbrechen");
    at(SCENE_T0 + 12 * HOUR + 30 * 60);
    run_for(UI_SCREEN_TIMEOUT_MS + 60 * 1000);
    EXPECT(!sim_update_switched(), "switched after it was called off");
}

/* kept for tonight by the board (also over a restart): the night switch needs no menu */
SIM_TEST(update_tonight_from_the_board)
{
    at(SCENE_T0 + 12 * HOUR + 30 * 60);
    pet_state_t s = pet_with(15, 80, 80, 80, 80, true);
    set_pet(&s);
    ok_battery(true, 60);
    sim_update_keep("v0.11.0");
    open_device_page();
    EXPECT(find_text("Heute Nacht: v0.11.0. Die Karte darf raus.") != NULL,
           "what the board keeps is not shown");
    tap_text(LV_SYMBOL_LEFT " Zurück");
    tap_text("Abbrechen");
    run_for(UI_SCREEN_TIMEOUT_MS + 60 * 1000);
    EXPECT(sim_update_switched(), "what the board kept was not switched to at night");
}

/* the last update's result, as the board reports it after the restart */
SIM_TEST(update_result_shown)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    sim_update_result("Update auf v0.11.0 eingespielt");
    open_device_page();
    EXPECT(find_text("Update auf v0.11.0 eingespielt") != NULL, "the result is not shown");
    /* not as a failure on the list of files (board, 2026-11-01: it stood there in red) */
    tap_text("Update …");
    EXPECT(find_text("Update auf v0.11.0 eingespielt") == NULL,
           "a successful update shows as a failed copy");
}
