/* Gift box, moods, turning over and the reactions (ADR 0019). */
#include "sim.h"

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
    for (int i = 0; i < 30; i++) {
        ui_input_tilt(-500, 860, 0); /* right side down */
    }
    run_for(200);
    shot("04b-gross-schaut-rechts");
    for (int i = 0; i < 15; i++) {
        ui_input_tilt(0, -1000, 0); /* upside down */
    }
    run_for(300);
    shot("04c-kopfstand");
    tilt_for(0, -1000, 0, 4000);
    run_for(300);
    shot("04m-umgefallen-kopf");
    for (int i = 0; i < 12; i++) { /* turned back from the head: it falls onto its feet */
        ui_input_tilt(0, 1000, 0);
        run_for(100);
        if (i == 10) {
            shot("04m1-zurueck-landet");
        }
    }
    tilt_for(0, -1000, 0, 4000); /* and onto its head again */
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(-1000, 0, 0); /* right edge down */
        run_for(100);
        if (i == 30) {
            shot("04n0-kippt"); /* tips towards the right edge */
        } else if (i == 33) {
            shot("04n1-landet"); /* squashed on landing */
        }
    }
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
