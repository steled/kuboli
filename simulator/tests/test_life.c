/* Gift box, moods, turning over and the reactions (ADR 0019). */
#include <stdio.h>
#include <string.h>

#include "sim.h"
#include "ui_kuboli.h"

#define BTN_X(i) (240 + (2 * (i) - 3) * 102 / 2) /* the four buttons, apple first */
#define BTN_Y 410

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
    tilt_for(0, 1000, 0, 1700); /* turned back from the head: it falls onto its feet, lands */
    shot("04m1-zurueck-landet");
    run_for(100);
    tilt_for(0, -1000, 0, 4000); /* and onto its head again */
    tilt_for(-1000, 0, 0, 1300); /* right edge down: falls after 1 s (user, 2026-10-30) */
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

/* Speed streaks when falling over (user, 2026-10-29, after the mockup): while Kuboli tips, three
 * streaks trail on the side it falls away from, along the fall; on landing short impact lines at
 * the new floor; then nothing is left. All four directions. */
static const int k_dx[4] = {0, -1, 0, 1}, k_dy[4] = {1, 0, -1, 0}; /* floor per orientation */

static int shown_count(lv_obj_t *const *o)
{
    return (o[0] != NULL) + (o[1] != NULL) + (o[2] != NULL);
}

/* tilts until the fall to orientation `to` starts, checks the streaks, the impact and the end */
static void fall_with_streaks(int16_t x, int16_t y, uint8_t to, const char *tip_shot,
                              const char *land_shot)
{
    ui_kuboli_parts_t p;
    int waited = 0;
    do {
        tilt_for(x, y, 0, 20);
        ui_kuboli_debug_parts(&p);
        waited += 20;
    } while (shown_count(p.streak) < 3 && waited < 6000); /* they grow in one by one */
    EXPECT(shown_count(p.streak) == 3, "orient %u: no speed streaks while tipping", to);
    EXPECT(waited <= 1400, "orient %u: it fell only after %d ms (user: about 1 s)", to, waited);
    char fell[24]; /* the board self-test follows falls in the trace (ADR 0019 step 9) */
    snprintf(fell, sizeof(fell), "fell over %u", to);
    EXPECT(traced(fell), "orient %u: no '%s' in the trace", to, fell);
    trace_clear(); /* the plop belongs to the landing (user, 2026-10-30: it came too early) */
    tilt_for(x, y, 0, 120); /* well into the tip */
    ui_kuboli_debug_parts(&p);
    if (tip_shot) {
        shot(tip_shot);
    }
    lv_area_t b;
    lv_obj_get_coords(p.body, &b);
    for (int i = 0; i < 3 && p.streak[i]; i++) {
        lv_area_t s;
        lv_obj_get_coords(p.streak[i], &s);
        const int32_t w = lv_area_get_width(&s), h = lv_area_get_height(&s);
        const bool behind = (k_dx[to] == 1 && s.x2 <= b.x1) || (k_dx[to] == -1 && s.x1 >= b.x2) ||
                            (k_dy[to] == 1 && s.y2 <= b.y1) || (k_dy[to] == -1 && s.y1 >= b.y2);
        const bool along = k_dx[to] != 0 ? w > 3 * h : h > 3 * w;
        EXPECT(behind && along, "orient %u: streak %d not behind Kuboli along the fall", to, i);
    }
    int landed = 0;
    bool early = false;
    for (int t = 0; t < 1000 && !landed; t += 20) {
        early |= traced("sound giggle") && shown_count(p.impact) == 0;
        tilt_for(x, y, 0, 20);
        ui_kuboli_debug_parts(&p);
        landed = p.orient == to && shown_count(p.impact) == 3;
    }
    EXPECT(!early, "orient %u: the plop came before the landing", to);
    /* back on its feet too (user, 2026-10-31: turned back it stayed silent) */
    EXPECT(traced("sound giggle"), "orient %u: no plop on landing:\n%s", to, trace_text());
    EXPECT(landed, "orient %u: no impact lines on landing", to);
    /* the landing looks the same from every side: nothing else starts on top of it (user,
     * 2026-10-31: back on its feet from its head it looked completely different) */
    EXPECT(!p.reacting && !traced("sound happy"), "orient %u: a reaction during the landing", to);
    if (land_shot) {
        shot(land_shot);
    }
    lv_obj_get_coords(p.body, &b);
    for (int i = 0; i < 3 && p.impact[i]; i++) {
        lv_area_t s;
        lv_obj_get_coords(p.impact[i], &s);
        const bool at_floor =
            (k_dx[to] == 1 && s.x1 >= b.x2 - 4) || (k_dx[to] == -1 && s.x2 <= b.x1 + 4) ||
            (k_dy[to] == 1 && s.y1 >= b.y2 - 4) || (k_dy[to] == -1 && s.y2 <= b.y1 + 4);
        EXPECT(at_floor, "orient %u: impact line %d not at the new floor", to, i);
    }
    for (int t = 0; t < 5000 && !kuboli_settled(); t += 100) { /* it wonders a moment, too */
        tilt_for(x, y, 0, 100);
    }
    ui_kuboli_debug_parts(&p);
    EXPECT(shown_count(p.streak) == 0 && shown_count(p.impact) == 0,
           "orient %u: streaks or impact lines left over", to);
    EXPECT(kuboli_settled(), "orient %u: not settled after the fall: %s", to, kuboli_unrest());
}

SIM_TEST(fall_streaks)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    run_for(1500);
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(shown_count(p.streak) == 0 && shown_count(p.impact) == 0, "streaks while upright");
    fall_with_streaks(-1000, 0, 3, "04q-faellt-streifen", "04r-landet-aufprall"); /* right */
    fall_with_streaks(0, -1000, 2, NULL, NULL);                                   /* on its head */
    fall_with_streaks(1000, 0, 1, NULL, NULL);                                    /* left */
    fall_with_streaks(0, 1000, 0, NULL, NULL);                                    /* on its feet */
}

/* Turning Kuboli is using it (user, 2026-10-30: the screen went dark while waiting for it to
 * fall onto its head): after 29 s without a touch, turned and held on its head, the screen stays
 * on until it has fallen and settled. */
SIM_TEST(turning_keeps_screen_on)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    trace_clear();
    run_for(UI_SCREEN_TIMEOUT_MS + 1000); /* the screen state is in the trace (self-test) */
    EXPECT(traced("screen off") && !sim_display_on(), "no 'screen off' in the trace");
    run_for(1000);
    ui_input_activity();
    run_for(300);
    EXPECT(traced("screen on"), "no 'screen on' in the trace");
    run_for(29000);
    EXPECT(sim_display_on(), "dark before the test");
    for (int t = 0; t < 8000; t += 100) {
        tilt_for(0, -1000, 0, 100);
        EXPECT(sim_display_on(), "dark %d ms after turning it onto its head", t);
        if (!sim_display_on()) {
            break;
        }
    }
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.orient == 2, "it did not fall onto its head");
}

/* Turned back from its head (user, 2026-11-07): seen from its face it stands on its head again,
 * so the surprised "ooh" comes before it falls back onto its feet, as when it was turned onto
 * its head in the first place (it was missing on the way back). */
SIM_TEST(head_back_surprise)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    run_for(1500);
    tilt_for(0, -1000, 0, 3000); /* onto its head, fallen */
    for (int t = 0; t < 5000 && !kuboli_settled(); t += 100) {
        tilt_for(0, -1000, 0, 100);
    }
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.orient == 2 && !ui_kuboli_upside(), "not settled on its head");
    trace_clear();
    bool surprised = false;
    for (int t = 0; t < 900 && !traced("fell over 0"); t += 50) {
        tilt_for(0, 1000, 0, 50); /* turned back: upright again */
        surprised |= ui_kuboli_upside();
    }
    EXPECT(surprised, "no surprised ooh before it falls back onto its feet");
    for (int t = 0; t < 3000 && !traced("fell over 0"); t += 100) {
        tilt_for(0, 1000, 0, 100);
    }
    EXPECT(traced("fell over 0"), "it did not get back onto its feet");
    for (int t = 0; t < 3000 && !kuboli_settled(); t += 100) {
        tilt_for(0, 1000, 0, 100);
    }
    EXPECT(!ui_kuboli_upside(), "still surprised after landing");
}

/* Back on its feet after falling onto its head (user, 2026-10-31): the plop, then the relieved
 * "ooh" as when turned back before the fall. */
SIM_TEST(head_back_relief)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    run_for(1500);
    tilt_for(0, -1000, 0, 3000); /* onto its head, fallen */
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.orient == 2, "it did not fall onto its head");
    for (int t = 0; t < 5000 && !kuboli_settled(); t += 100) {
        tilt_for(0, -1000, 0, 100);
    }
    fall_with_streaks(0, 1000, 0, NULL, NULL); /* lands like from any side, then: */
    for (int t = 0; t < 2000 && !traced("sound happy"); t += 100) {
        tilt_for(0, 1000, 0, 100);
    }
    ui_kuboli_debug_parts(&p);
    EXPECT(p.orient == 0, "it did not get back onto its feet");
    const char *t = trace_text();
    const char *plop = strstr(t, "sound giggle"), *ooh = strstr(t, "sound happy");
    EXPECT(plop && ooh && plop < ooh, "not the plop and then the relieved ooh:\n%s", t);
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

/* the open view, for the board self-test: its scenarios start on Kuboli's home screen and say
 * what was open instead (ADR 0019 step 9) */
SIM_TEST(view_names)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    s.stars = 1;
    set_pet(&s);
    ui_input_activity();
    run_for(300);
    EXPECT(strcmp(ui_view(), "home") == 0, "view %s, not home", ui_view());
    EXPECT(ui_controls_shown(), "the buttons are hidden after a key");
    run_for(9000); /* the buttons fade out after 8 s; the next tap only shows them */
    EXPECT(!ui_controls_shown(), "the buttons are still shown after 9 s");
    ui_input_activity();
    EXPECT(ui_controls_shown(), "a key did not show the buttons");
    ui_debug_open_parents();
    run_for(300);
    EXPECT(strcmp(ui_view(), "parents") == 0, "view %s, not parents", ui_view());
    ui_debug_close_parents();
    run_for(300);
    tap(240, 17); /* the star counter */
    run_for(400);
    EXPECT(strcmp(ui_view(), "kids") == 0, "view %s, not kids", ui_view());
    run_for(UI_SCREEN_TIMEOUT_MS + 2000); /* dark closes it */
    ui_input_activity();
    run_for(300);
    tap(BTN_X(1), BTN_Y); /* the ball button */
    run_for(400);
    EXPECT(strcmp(ui_view(), "game") == 0, "view %s, not game", ui_view());
}

/* falling over goes by time, not by samples: the board delivers fewer while drawing keeps the
 * display lock busy (2026-11-01: 4 to 6 a second, the fall came after 1.7 to 3.6 s instead of
 * 1 s); the surprise, the fall onto the head and getting up keep their times too */
SIM_TEST(fall_timing_slow_samples)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    sim_tilt_period(200);
    run_for(1500);
    trace_clear();
    tilt_for(-1000, 0, 0, 1000);
    EXPECT(!traced("fell over"), "fell over before 1 s");
    tilt_for(-1000, 0, 0, 300);
    EXPECT(traced("fell over 3"), "not fallen 1.3 s after tipping onto the edge");
    trace_clear();
    tilt_for(0, 1000, 0, 1300);
    EXPECT(traced("fell over 0"), "not back up 1.3 s after standing upright");
    run_for(2000);
    trace_clear();
    tilt_for(0, -1000, 0, 1400);
    EXPECT(!traced("fell over"), "fell onto its head before 1.5 s");
    tilt_for(0, -1000, 0, 400);
    EXPECT(traced("fell over 2"), "not on its head 1.8 s after turning it over");
}

/* a shake ends in the middle: a playback animation from -a to a ended at -a, and Kuboli stood
 * off-centre until the reaction ended (2026-11-03, found by the interaction test) */
SIM_TEST(shake_ends_centred)
{
    static const ui_react_t k_shake[] = {UI_REACT_WASH, UI_REACT_NO, UI_REACT_TICKLE,
                                         UI_REACT_WIGGLE};
    for (size_t i = 0; i < sizeof k_shake / sizeof k_shake[0]; i++) {
        pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
        set_pet(&s);
        run_for(1500);
        ui_kuboli_react(k_shake[i]);
        run_for(1100); /* the shaking is over, the reaction (1.2 s) not yet */
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        EXPECT(p.reacting, "reaction %d already over", (int)k_shake[i]);
        EXPECT(p.body && lv_obj_get_style_translate_x(p.body, 0) == 0,
               "reaction %d left Kuboli %d px off-centre", (int)k_shake[i],
               p.body ? (int)lv_obj_get_style_translate_x(p.body, 0) : 0);
        run_for(1500);
    }
}
