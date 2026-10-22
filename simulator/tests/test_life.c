/* Gift box, moods, turning over and the reactions (ADR 0019). */
#include <stdio.h>

#include "sim.h"
#include "ui_kuboli.h"

/* pre-stage (user, 2026-10-19): a new Kuboli waits in a gift box that wiggles now and then; a tap
 * unwraps it: it shakes harder, the lid flies off and the baby hops out */
SIM_TEST(gift_box)
{
    run_for(1000);
    shot("00a-geschenk");
    run_for(2000);
    for (int i = 0; i < 30 && !ui_debug_gift_wiggling(); i++) {
        run_for(100);
    }
    run_for(150);
    shot("00b-geschenk-wackelt");
    ui_debug_blink(true); /* as on the board: a blink once stopped the hatching (2026-10-19) */
    tap(240, 260);
    run_for(1680);
    shot("00c-auspacken");
    run_for(800);
    shot("00d-geschluepft");
    run_for(900);
    shot("00d2-baby-winkt");
    run_for(1600);
    shot("00e-baby-allein"); /* alone for a moment, waving */
    run_for(3000);
    ui_debug_blink(false);
    EXPECT(!ui_pet_state()->unhatched, "a tap did not unwrap the gift box");
    shot("01-baby-froehlich");
}

SIM_TEST(moods)
{
    pet_state_t s = pet_with(3, 22, 80, 75, 70, false);
    set_pet(&s);
    run_for(1500);
    shot("02-kind-hungrig");
    s = pet_with(3, 25, 60, 8, 60, false);
    set_pet(&s);
    run_for(1500);
    shot("03-kind-traurig");
    s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    run_for(1500);
    shot("04-gross-zufrieden");
}

/* fallen over (user, 2026-10-19): after ~3 s on an edge the face stands on the new floor */
SIM_TEST(turning_over)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    run_for(1500);
    tilt_for(-500, 860, 0, 2000); /* right side down: it looks there */
    shot("04b-gross-schaut-rechts");
    tilt_for(0, -1000, 0, 1500); /* upside down, not yet fallen over */
    shot("04c-kopfstand");
    tilt_for(0, -1000, 0, 4000);
    run_for(300);
    shot("04m-umgefallen-kopf");
    tilt_for(0, 1000, 0, 1100); /* turned back from the head: it falls onto its feet */
    shot("04m1-zurueck-landet");
    run_for(100);
    tilt_for(0, -1000, 0, 4000); /* and onto its head again */
    tilt_for(-1000, 0, 0, 3100); /* right edge down */
    shot("04n0-kippt");          /* tips towards the right edge */
    run_for(300);
    shot("04n1-landet"); /* squashed on landing */
    run_for(600);
    run_for(300);
    shot("04n-umgefallen-rechts");
    tilt_for(1000, 0, 0, 4000); /* left edge down */
    run_for(300);
    shot("04o-umgefallen-links");
    tilt_for(-1000, 0, 0, 1200); /* lying on the left, turned onto the right: on its head */
    run_for(300);
    shot("04p-links-nach-rechts");
}

SIM_TEST(reactions)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    run_for(1500);
    ui_debug_react_stroke();
    run_for(400);
    shot("04d-gestreichelt");
    run_for(1500);
    ui_debug_react(UI_DEBUG_REACT_YAWN);
    run_for(700);
    shot("04e-gaehnt");
    run_for(1500);
    ui_debug_next_greeting(0); /* greetings vary at random (backlog #18): fixed here */
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(450);
    shot("04f-winkt");
    run_for(2000);
    ui_debug_next_greeting(3);
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(450);
    shot("04g-freudensprung");
    run_for(2000);
    ui_debug_next_greeting(2);
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(450);
    shot("04h-jubelt");
    run_for(2000);
    ui_debug_next_greeting(4); /* somersault, half way round */
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(250);
    shot("04k-salto");
    run_for(200);
    shot("04l-salto-weiter");
    run_for(2000);
    s = pet_with(15, 20, 80, 70, 80, false); /* greeting follows the mood (backlog #19) */
    set_pet(&s);
    run_for(2000);
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(700);
    shot("04i-begruesst-hungrig");
    s = pet_with(15, 8, 60, 5, 60, false);
    set_pet(&s);
    run_for(2000);
    ui_debug_react(UI_DEBUG_REACT_GREET);
    run_for(700);
    shot("04j-begruesst-traurig");
}

SIM_TEST(dizzy)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    run_for(1500);
    ui_input_shake(true);
    run_for(400);
    shot("07-verwirrt");
}

/* the layout is renewed while the body shakes (a new look during "no"): "z Z" must not take
 * over the shake's offset (random test, 2026-10-22: it lay on the body) */
SIM_TEST(layout_during_a_shake)
{
    for (int delay = 0; delay <= 400; delay += 20) {
        pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
        s.themes = 0x7E;
        s.theme = (uint8_t)(delay / 20 % 2 ? PET_THEME_GREEN : PET_THEME_BLUE);
        set_pet(&s);
        ui_input_activity();
        run_for(2500);
        ui_kuboli_react(UI_REACT_NO);
        run_for((uint32_t)delay);
        s = *ui_pet_state();
        s.theme = (uint8_t)(delay / 20 % 2 ? PET_THEME_BLUE : PET_THEME_GREEN); /* new layout */
        set_pet(&s);
        run_for(3000);
        s = *ui_pet_state();
        s.asleep = 1;
        s.need[PET_NEED_ENERGY] = 30 * 1000;
        set_pet(&s);
        run_for(1500);
        char name[48];
        snprintf(name, sizeof(name), "zzz after %d ms of shaking", delay);
        check_screen(name);
    }
    shot("08c-zzz-nach-wackeln");
}
