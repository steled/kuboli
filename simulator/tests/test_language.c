/* The language (user, 2026-11-05, variant A): the page "Gerät" has a row with "DE" and "EN".
 * The choice works at once, the menu comes back in the new language on the same page, and it is
 * saved with the settings. */
#include <string.h>

#include "sim.h"
#include "texts.h"
#include "ui_theme.h"

static void open_device_page(void)
{
    ui_input_activity();
    hold_bar();
    EXPECT(ui_debug_parents_is_open(), "holding the bar did not open the parents' menu");
    EXPECT(tap_text(LV_SYMBOL_SETTINGS), "no gear button for the page \"Gerät\"");
    run_for(300);
}

/* the language button that shows as chosen (in colour, the other one grey) */
static bool chosen(const char *code)
{
    lv_obj_t *l = find_text(code);
    return l && lv_color_to_u32(lv_obj_get_style_border_color(lv_obj_get_parent(l), 0)) ==
                    lv_color_to_u32(lv_color_hex(UI_COLOR_HYGIENE));
}

SIM_TEST(language_switch)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_device_page();
    EXPECT(find_text("Gerät") && find_text("Sprache"), "no language row on the page \"Gerät\"");
    EXPECT(chosen("DE") && !chosen("EN"), "German is not shown as chosen");
    shot("15g-eltern-sprache");
    EXPECT(tap_text("EN"), "no button \"EN\"");
    run_for(500);
    EXPECT(txt_lang() == TXT_LANG_EN, "the language did not change");
    EXPECT(ui_debug_parents_is_open(), "the menu closed");
    EXPECT(find_text("Device") && find_text("Language"), "the page \"Gerät\" is not in English");
    EXPECT(chosen("EN") && !chosen("DE"), "English is not shown as chosen");
    shot("15h-parents-language");
    const ui_settings_t *saved = sim_saved_settings();
    EXPECT(saved && saved->lang == TXT_LANG_EN, "English was not saved");
    tap_text(LV_SYMBOL_LEFT " Back");
    run_for(300);
    EXPECT(find_text("Next") && find_text("Cancel"), "the first page is not in English");
    tap_text("Cancel");
    run_for(500);
    EXPECT(!ui_debug_parents_is_open(), "the menu did not close");
    ui_battery_t b = {.pct = 15};
    ui_set_battery(&b);
    run_for(800);
    EXPECT(find_text("I need power!\n15 % left"), "Kuboli does not speak English");
    open_device_page();
    EXPECT(tap_text("DE"), "no button \"DE\"");
    run_for(500);
    EXPECT(txt_lang() == TXT_LANG_DE && find_text("Gerät"), "not back in German");
    saved = sim_saved_settings();
    EXPECT(saved && saved->lang == TXT_LANG_DE, "German was not saved");
}

/* tapping the language already chosen changes nothing */
SIM_TEST(language_same_again)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    open_device_page();
    EXPECT(tap_text("DE"), "no button \"DE\"");
    run_for(500);
    EXPECT(txt_lang() == TXT_LANG_DE && find_text("Gerät"), "German changed");
    EXPECT(sim_saved_settings() == NULL, "saved although nothing changed");
}

/* after a restart the saved language is back */
SIM_TEST_BOOT(language_from_the_save)
{
    ui_settings_t st = UI_SETTINGS_DEFAULT;
    st.lang = TXT_LANG_EN;
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    sim_boot(&st, &s);
    run_for(500);
    EXPECT(txt_lang() == TXT_LANG_EN, "the saved language was not applied");
    ui_input_activity();
    hold_bar();
    EXPECT(find_text("Next"), "the parents' menu is not in English");
}
