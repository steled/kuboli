/* Birthdays and growing up. */
#include <math.h>
#include <stdio.h>

#include "sim.h"
#include "ui_kuboli.h"

/* birthday (user, 2026-10-19): monthly in the first year, then yearly; hat, note, confetti */
SIM_TEST(birthdays)
{
    pet_state_t s = pet_with(92, 80, 80, 80, 80, false);
    s.hatch_utc = SCENE_T0 - 92 * DAY; /* 2026-07-19: three months old today */
    set_pet(&s);
    ui_input_activity();
    run_for(1300);
    shot("07b-geburtstag-monat");
    s.hatch_utc = SCENE_T0 - 365 * DAY; /* 2025-10-19: first birthday */
    s.age_s = 365 * DAY;
    set_pet(&s);
    ui_debug_reset_birthday();
    run_for(1300);
    shot("07c-geburtstag-jahr");
    s.hatch_utc = SCENE_T0 - 14 * DAY; /* first weeks: weekly, two weeks old today */
    s.age_s = 14 * DAY;
    set_pet(&s);
    ui_debug_reset_birthday();
    run_for(1300);
    shot("07d-geburtstag-woche");
}

/* the baby on its hatching day: party hat with the curl beside it, and the hat turns with the
 * face when it has fallen over (user, 2026-10-21) */
SIM_TEST(party_hat_turning)
{
    pet_state_t s = pet_with(0, 80, 80, 80, 80, false);
    s.hatch_utc = SCENE_T0 - 2 * 3600;
    s.age_s = 2 * 3600;
    set_pet(&s);
    ui_debug_reset_birthday();
    ui_input_activity();
    run_for(1300);
    shot("07e-schluepftag-baby-hut");
    tilt_for(-1000, 0, 0, 1300); /* right edge down: falls after 1 s, tipping */
    shot("07f-hut-kippt");
    run_for(800);
    run_for(800);
    shot("07g-hut-umgefallen");
    tilt_for(0, -1000, 0, 4000);
    run_for(9000); /* the controls fade out: the whole hat must be visible */
    shot("07h-hut-kopfstand");
    s = *ui_pet_state();
    s.age_s = 20 * DAY; /* the big Kuboli on its head with the hat */
    s.hatch_utc = SCENE_T0 - 2 * 3600;
    set_pet(&s);
    run_for(1500);
    shot("07i-hut-gross-kopfstand");
    tilt_for(-1000, 0, 0, 4000); /* the big one on its side with the hat */
    run_for(1500);
    shot("07j-hut-gross-seite");
}

/* growing up (user, 2026-10-21): on the 7th day a three-tier cake waits beside the baby; a tap
 * blows out the candle, sparks swirl and it grows into a child; the same again from child to
 * adult on the first monthly birthday */
SIM_TEST(growing_up)
{
    for (int step = 0; step < 2; step++) {
        /* on the birthday itself: 7 days, and one month (2026-09-19 -> 2026-10-19) */
        pet_state_t s = pet_with(step ? 30 : 7, 80, 80, 80, 80, false);
        s.hatch_utc = SCENE_T0 - (step ? 30 : 7) * DAY - 3600;
        s.grown = step ? PET_STAGE_CHILD + 1 : PET_STAGE_BABY + 1;
        set_pet(&s);
        ui_input_activity();
        run_for(5500); /* the birthday note first, then "Ich glaube, ich wachse!" */
        shot(step ? "45d-wachsen-torte-kind" : "45a-wachsen-torte");
        EXPECT(ui_debug_growing(), "growing step %d: no cake on the birthday", step);
        tap(240, 260); /* the child taps Kuboli (or the cake) */
        run_for(600);
        shot(step ? "45e-wachsen-funken-kind" : "45b-wachsen-funken");
        run_for(2000);
        shot(step ? "45f-gewachsen-gross" : "45c-gewachsen-kind");
        /* the pulsing glow stopped at its last value once */
        EXPECT(ui_debug_halo_opa() == 38, "growing step %d: glow left at %u", step,
               ui_debug_halo_opa());
        EXPECT(pet_stage(ui_pet_state()) == (step ? PET_STAGE_ADULT : PET_STAGE_CHILD) &&
                   !ui_debug_growing(),
               "growing step %d: stage %d after the tap", step, pet_stage(ui_pet_state()));
        run_for(3000);
    }
}

static void cake_day(void)
{
    pet_state_t s = pet_with(7, 80, 80, 80, 80, false);
    s.hatch_utc = SCENE_T0 - 7 * DAY - 3600;
    s.grown = PET_STAGE_BABY + 1;
    set_pet(&s);
    ui_input_activity();
    run_for(5500);
}

/* the child taps the cake itself, not Kuboli */
SIM_TEST(growing_by_the_cake)
{
    cake_day();
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.cake != NULL, "no cake");
    if (!p.cake) {
        return;
    }
    lv_area_t a;
    lv_obj_get_coords(p.cake, &a);
    trace_clear();
    tap(a.x2 - 6, (a.y1 + a.y2) / 2); /* its right edge, beyond Kuboli's touch area */
    run_for(3000);
    EXPECT(traced("grow tapped") && pet_stage(ui_pet_state()) == PET_STAGE_CHILD,
           "tapping the cake did not let Kuboli grow:\n%s", trace_text());
}

/* the cake waits and the parents start a new Kuboli: the cake must go */
SIM_TEST(growing_cake_gone_with_new_kuboli)
{
    cake_day();
    EXPECT(ui_debug_growing(), "no cake");
    ui_debug_open_parents();
    run_for(300);
    tap_text("Weiter");
    tap_text("Neues Kuboli …");
    tap_text("Ja, neu");
    run_for(1500);
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(!ui_debug_growing() && p.cake == NULL, "the cake stayed after \"Neues Kuboli\"");
    /* nothing of the old Kuboli is said to the new gift box, also not a moment later */
    for (int i = 0; i < 8; i++) {
        EXPECT(find_text("Ich glaube, ich wachse!") == NULL,
               "the gift box says the old Kuboli's line (%d ms after the reset)", 1500 + i * 1000);
        run_for(1000);
    }
    shot("45g-neues-kuboli-statt-torte");
}

/* the birthday confetti falls to the real floor (user, 2026-11-07): lying on a side, it falls
 * towards that side, not to the screen's lower edge */
SIM_TEST(confetti_falls_to_the_floor)
{
    static const int8_t k_dx[4] = {0, -1, 0, 1}, k_dy[4] = {1, 0, -1, 0}; /* floor per orient */
    static const int16_t k_tilt[4][2] = {{0, 1000}, {1000, 0}, {0, -1000}, {-1000, 0}};
    for (int o = 0; o < 4; o++) {
        pet_state_t s = pet_with(92, 80, 80, 80, 80, false);
        s.hatch_utc = SCENE_T0 - 92 * DAY; /* three months old today */
        set_pet(&s);
        tilt_for(k_tilt[o][0], k_tilt[o][1], 0, 4000);
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        EXPECT(p.orient == o, "not lying on side %d (%d)", o, p.orient);
        ui_debug_reset_birthday();
        tilt_for(k_tilt[o][0], k_tilt[o][1], 0, 1400); /* the burst starts, pieces on their way */
        int32_t along = 0, across = 0, n = 0;
        /* measure all pieces over 400 ms */
        lv_area_t before[12];
        bool seen[12];
        for (int i = 0; i < 12; i++) {
            seen[i] = !lv_obj_is_hidden(ui_debug_confetti(i));
            n += seen[i];
            lv_obj_get_coords(ui_debug_confetti(i), &before[i]);
        }
        tilt_for(k_tilt[o][0], k_tilt[o][1], 0, 400);
        for (int i = 0; i < 12; i++) {
            if (!seen[i] || lv_obj_is_hidden(ui_debug_confetti(i))) {
                continue;
            }
            lv_area_t a;
            lv_obj_get_coords(ui_debug_confetti(i), &a);
            const int32_t dx = a.x1 - before[i].x1, dy = a.y1 - before[i].y1;
            along += dx * k_dx[o] + dy * k_dy[o];
            across += LV_ABS(dx * k_dy[o] - dy * k_dx[o]);
        }
        EXPECT(n > 0, "side %d: no confetti", o);
        EXPECT(along > 2 * across && along > 0,
               "side %d: the confetti does not fall to the floor (along %d, across %d)", o,
               (int)along, (int)across);
        char name[40];
        snprintf(name, sizeof(name), "07e-konfetti-seite-%d", o);
        if (o) {
            shot(name);
        }
    }
}

/* the confetti is spread over the whole width and does not trickle along a line (user,
 * 2026-11-14: "rieselt von links nach rechts"): in every burst six pieces on each half, and the
 * place does not go with the moment a piece starts */
SIM_TEST(confetti_spread)
{
    pet_state_t s = pet_with(92, 80, 80, 80, 80, false);
    s.hatch_utc = SCENE_T0 - 92 * DAY;
    set_pet(&s);
    for (int burst = 0; burst < 10; burst++) {
        ui_debug_reset_birthday();
        run_for(60); /* the burst has started */
        double x[12], d[12], mx = 0, md = 0;
        int left = 0;
        for (int i = 0; i < 12; i++) {
            /* the place it starts from, without its sway (a translation) */
            x[i] = lv_obj_get_x(ui_debug_confetti(i)) -
                   lv_obj_get_style_translate_x(ui_debug_confetti(i), 0);
            d[i] = ui_debug_confetti_delay(i);
            left += x[i] < 240; /* the stripes are 30 px from x = 60 */
            mx += x[i] / 12;
            md += d[i] / 12;
        }
        double sxy = 0, sxx = 0, syy = 0;
        for (int i = 0; i < 12; i++) {
            sxy += (x[i] - mx) * (d[i] - md);
            sxx += (x[i] - mx) * (x[i] - mx);
            syy += (d[i] - md) * (d[i] - md);
        }
        const double r = sxx > 0 && syy > 0 ? sxy / sqrt(sxx * syy) : 0;
        EXPECT(left == 6, "burst %d: %d of 12 pieces on the left half", burst, left);
        EXPECT(fabs(r) <= 0.4, "burst %d: place and start go together (r = %.2f)", burst, r);
        run_for(3500);
    }
}

/* the confetti is seen where it falls, also over Kuboli (user, 2026-11-28, video: upright it
 * still seemed to trickle down the left; it fell behind Kuboli and the buttons, so only the
 * outer stripes were seen; lying on a side, with more free room, it looked right) */
SIM_TEST(confetti_in_front_of_kuboli)
{
    pet_state_t s = pet_with(92, 80, 80, 80, 80, false);
    s.hatch_utc = SCENE_T0 - 92 * DAY;
    set_pet(&s);
    int over = 0, seen = 0;
    for (int burst = 0; burst < 4; burst++) {
        ui_debug_reset_birthday();
        for (int step = 0; step < 20; step++) {
            run_for(100);
            sim_refr_now();
            lv_area_t body;
            ui_kuboli_body_area(&body);
            for (int i = 0; i < 12; i++) {
                lv_obj_t *c = ui_debug_confetti(i);
                if (lv_obj_is_hidden(c)) {
                    continue;
                }
                lv_area_t a;
                lv_obj_get_coords(c, &a);
                const int32_t x = (a.x1 + a.x2) / 2, y = (a.y1 + a.y2) / 2;
                /* well inside the body, where nothing else of the screen lies */
                if (x < body.x1 + 20 || x > body.x2 - 20 || y < body.y1 + 20 || y > body.y2 - 20) {
                    continue;
                }
                over++;
                const lv_color_t want = lv_obj_get_style_bg_color(c, 0);
                const lv_color_t got = sim_pixel(x, y);
                seen += LV_ABS(got.red - want.red) + LV_ABS(got.green - want.green) +
                            LV_ABS(got.blue - want.blue) <
                        40;
            }
        }
        run_for(3500);
    }
    EXPECT(over >= 10, "only %d pieces over Kuboli's body (test setup)", over);
    EXPECT(seen == over, "%d of %d pieces over Kuboli were hidden behind it", over - seen, over);
}

/* every piece starts at the edge across from the floor, spread along it (user, 2026-11-28: it
 * still fell along a diagonal; a start of -12 was taken for "along the edge", so upright each
 * piece started at y = x, and lying on the left side at x = y) */
SIM_TEST(confetti_starts_at_the_edge)
{
    static const int16_t k_tilt[4][2] = {{0, 1000}, {1000, 0}, {0, -1000}, {-1000, 0}};
    for (int o = 0; o < 4; o++) {
        pet_state_t s = pet_with(92, 80, 80, 80, 80, false);
        s.hatch_utc = SCENE_T0 - 92 * DAY;
        set_pet(&s);
        tilt_for(k_tilt[o][0], k_tilt[o][1], 0, 4000);
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        EXPECT(p.orient == o, "not lying on side %d (%d)", o, p.orient);
        ui_debug_reset_birthday();
        run_for(20); /* started, not moved yet */
        int bad = 0;
        for (int i = 0; i < 12; i++) {
            lv_obj_t *c = ui_debug_confetti(i);
            /* the place it starts from, without its fall and sway (translations) */
            const int32_t x = lv_obj_get_x(c), y = lv_obj_get_y(c);
            const bool at_edge = o == 0 ? y < 0 : o == 1 ? x >= W : o == 2 ? y >= H : x < 0;
            const int32_t along = o & 1 ? y : x;
            bad += !at_edge || along < 0 || along >= (o & 1 ? H : W);
        }
        EXPECT(bad == 0, "side %d: %d of 12 pieces do not start at the edge across the floor", o,
               bad);
    }
}
