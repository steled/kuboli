/* Birthdays and growing up. */
#include "sim.h"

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
    for (int i = 0; i < 40; i++) {
        ui_input_tilt(-1000, 0, 0); /* right edge down */
        run_for(100);
        if (i == 31) {
            shot("07f-hut-kippt");
        }
    }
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
