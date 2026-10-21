/* Feeding, brushing teeth, washing and playing, with real drags of the virtual finger. */
#include "sim.h"

#define APPLE_BTN ((lv_point_t){87, 410})
#define WASH_BTN ((lv_point_t){293, 410})
#define SOAP_BTN ((lv_point_t){291, 410})

SIM_TEST(feeding)
{
    pet_state_t s = pet_with(15, 50, 80, 80, 80, false);
    set_pet(&s);
    ui_debug_action(PET_ACTION_FEED);
    run_for(250);
    shot("05-gross-frisst");
    s = pet_with(15, 50, 80, 80, 80, false); /* feeding by dragging (backlog #8) */
    set_pet(&s);
    ui_input_activity(); /* buttons shown, as after a first touch */
    run_for(2500);       /* the munching before is over */
    /* the apple counts, not the finger below it: held over Kuboli it opens its mouth, at the
     * mouth it is eaten at once (user, 2026-10-19) */
    drag(APPLE_BTN, (lv_point_t){240, 300}, 600, false);
    shot("05b-apfel-ziehen");
    move_to((lv_point_t){240, 400}, 300);
    run_for(250);
    shot("05c-apfel-gefressen");
    release();
    run_for(100);
    EXPECT(ui_pet_state()->need[PET_NEED_SATIETY] > 50 * 1000,
           "dragging the apple to Kuboli did not feed it");
    s = pet_with(0, 50, 80, 80, 80, false); /* the baby opens its mouth for the apple, too */
    set_pet(&s);
    ui_input_activity();
    run_for(1500);
    drag(APPLE_BTN, (lv_point_t){240, 300}, 600, false);
    shot("05h-baby-apfel");
    move_to((lv_point_t){240, 390}, 300);
    run_for(450);
    shot("05i-baby-frisst");
    release();
    run_for(250);
    shot("05j-baby-kaut");
}

SIM_TEST(feeding_declined)
{
    pet_state_t s = pet_with(15, 95, 80, 80, 80, false); /* full: declined on the way */
    set_pet(&s);
    ui_input_activity();
    run_for(1500);
    drag(APPLE_BTN, (lv_point_t){240, 250}, 600, false);
    shot("05g-satt-lehnt-ab");
    release();
    run_for(400);
    s = pet_with(15, 50, 80, 80, 80, false); /* let go beside Kuboli: nothing is eaten */
    set_pet(&s);
    run_for(1500);
    drag(APPLE_BTN, (lv_point_t){430, 120}, 400, true);
    run_for(400);
    EXPECT(ui_pet_state()->need[PET_NEED_SATIETY] == 50 * 1000,
           "an apple dropped beside Kuboli fed it");
}

/* teeth brushing (user, 2026-10-18/19): due in the morning and after a big meal; the wash
 * button and the thought bubble show the toothbrush; it is scrubbed at the mouth */
SIM_TEST(teeth)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 60, false);
    s.teeth_due = 1;
    set_pet(&s);
    ui_input_activity();
    run_for(2500);
    shot("05k-zaehne-dran");
    drag(WASH_BTN, (lv_point_t){240, 400}, 500, false);
    for (int i = 0; i < 9; i++) { /* back and forth at the mouth */
        move_to((lv_point_t){i % 2 ? 200 : 280, 400}, 120);
    }
    shot("05l-zaehne-putzen");
    for (int i = 0; i < 40 && ui_pet_state()->teeth_due; i++) {
        move_to((lv_point_t){i % 2 ? 200 : 280, 400}, 120);
    }
    run_for(400);
    shot("05m-zaehne-sauber");
    release();
    run_for(100);
    EXPECT(!ui_pet_state()->teeth_due, "brushing at the mouth did not clean the teeth");
}

SIM_TEST(washing)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 15, false); /* dirty (backlog #9) */
    set_pet(&s);
    ui_input_activity();
    run_for(1500);
    shot("05d-schmutzig");
    drag(SOAP_BTN, (lv_point_t){200, 300}, 500, false); /* soap over */
    for (int i = 0; i < 3; i++) {                       /* rub back and forth */
        move_to((lv_point_t){290, 290}, 200);
        move_to((lv_point_t){200, 300}, 200);
    }
    shot("05e-einseifen");
    for (int i = 0; i < 6; i++) {
        move_to((lv_point_t){290, 290}, 200);
        move_to((lv_point_t){200, 300}, 200);
    }
    release();
    run_for(400);
    shot("05f-sauber");
    EXPECT(ui_pet_state()->need[PET_NEED_HYGIENE] == PET_NEED_MAX,
           "rubbing Kuboli with the soap did not wash it");
    s = pet_with(15, 80, 80, 80, 15, false); /* rubbed a little: the progress is kept */
    set_pet(&s);
    run_for(1500);
    drag(SOAP_BTN, (lv_point_t){200, 300}, 500, false);
    move_to((lv_point_t){290, 290}, 200);
    move_to((lv_point_t){200, 300}, 200);
    release();
    run_for(400);
    const int32_t h = ui_pet_state()->need[PET_NEED_HYGIENE];
    EXPECT(h > 15 * 1000 && h < PET_NEED_MAX, "partial rubbing did not keep its progress (%d)",
           (int)h);
    s = pet_with(15, 80, 80, 80, 95, false); /* already clean: the soap is declined */
    set_pet(&s);
    run_for(1500);
    drag(SOAP_BTN, (lv_point_t){200, 300}, 500, false);
    move_to((lv_point_t){290, 290}, 200);
    release();
    run_for(400);
    EXPECT(ui_pet_state()->need[PET_NEED_HYGIENE] == 95 * 1000, "a clean Kuboli was washed again");
}

SIM_TEST(playing)
{
    pet_state_t s = pet_with(15, 80, 80, 50, 80, false);
    set_pet(&s);
    run_for(1500);
    ui_debug_action(PET_ACTION_PLAY);
    run_for(280);
    shot("06-gross-spielt");
    for (int i = 0; i < 3; i++) { /* the fourth play in a row starts the rest (backlog #7) */
        run_for(1500);
        ui_debug_action(PET_ACTION_PLAY);
    }
    run_for(3000);
    ui_debug_action(PET_ACTION_PLAY); /* declined */
    run_for(800);
    shot("06b-muss-ausruhen");
}
