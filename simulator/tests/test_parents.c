/* The parents' menu: opening it by holding the need bar, its pages and the admin page. */
#include "sim.h"

/* the parents' menu opens after holding the need bar for 3 s, wherever on the bar, also while
 * the controls are hidden (user, 2026-10-21: "harder to open again") */
SIM_TEST(parents_hold)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    static const lv_point_t k_hold[] = {{240, 40}, {240, 64}, {240, 92}, {140, 60},
                                        {340, 60}, {200, 30}, {280, 30}};
    for (size_t i = 0; i < sizeof(k_hold) / sizeof(k_hold[0]); i++) {
        for (int hidden = 0; hidden < 2; hidden++) {
            ui_input_activity();
            run_for(hidden ? 9000 : 300); /* the controls fade out after 8 s */
            press(k_hold[i].x, k_hold[i].y);
            run_for(3300);
            release();
            run_for(300);
            EXPECT(ui_debug_parents_is_open(), "holding the need bar at %d,%d (%s) did not open it",
                   (int)k_hold[i].x, (int)k_hold[i].y, hidden ? "controls hidden" : "shown");
            ui_debug_close_parents();
            run_for(300);
        }
    }
}

SIM_TEST(parents_pages)
{
    pet_state_t s = pet_with(15, 80, 60, 65, 80, false);
    set_pet(&s);
    ui_input_activity();
    ui_debug_open_parents();
    run_for(500);
    shot("11-eltern-uhr");
    lv_obj_t *panel = lv_obj_get_child(lv_layer_top(), -1);
    lv_obj_t *page1 = lv_obj_get_child(panel, 0);
    lv_obj_t *next = lv_obj_get_child(lv_obj_get_child(page1, -1), -1);
    lv_obj_send_event(next, LV_EVENT_CLICKED, NULL);
    run_for(300);
    shot("12-eltern-nachtruhe");
    lv_obj_t *page2 = lv_obj_get_child(panel, 1);
    lv_obj_t *page2_row = lv_obj_get_child(page2, -1); /* [Timer] [New Kuboli] */
    lv_obj_send_event(lv_obj_get_child(page2_row, 1), LV_EVENT_CLICKED, NULL);
    run_for(300);
    shot("12b-eltern-neues-kuboli");
    lv_obj_t *page4 = lv_obj_get_child(panel, -1);
    lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(page4, -1), 0), LV_EVENT_CLICKED, NULL);
    run_for(300);
    lv_obj_send_event(lv_obj_get_child(page2_row, 0), LV_EVENT_CLICKED, NULL); /* timer page */
    run_for(300);
    shot("12c-eltern-timer");
    lv_obj_t *page5 = lv_obj_get_child(panel, -1);
    lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(page5, -1), 0), LV_EVENT_CLICKED, NULL);
    run_for(300); /* back to page 2 */
    lv_obj_t *title = lv_obj_get_child(page1, 0);
    press(120, 345); /* "< Uhr": back to page 1 with the title */
    run_for(60);
    release();
    run_for(300);
    for (int i = 0; i < 5; i++) { /* real taps just below the text (margin) */
        lv_area_t ta;
        lv_obj_get_coords(title, &ta);
        press((ta.x1 + ta.x2) / 2, ta.y2 + 12);
        run_for(60);
        release();
        run_for(250);
    }
    run_for(300);
    shot("13-admin");
}
