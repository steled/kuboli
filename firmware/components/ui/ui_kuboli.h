#ifndef UI_KUBOLI_H
#define UI_KUBOLI_H

#include "lvgl.h"
#include "pet_core.h"

/* The character, built from LVGL objects like branding/kuboli-symbol.svg (ADR 0016). */

typedef enum {
    UI_REACT_EAT = 0,
    UI_REACT_PLAY,
    UI_REACT_WASH,
    UI_REACT_PET,
    UI_REACT_NO, /* shakes its "head" */
    UI_REACT_WAKE,
    UI_REACT_STROKE, /* swiped over: content, hearts rise */
    UI_REACT_TICKLE, /* tapped quickly: giggles and wriggles */
} ui_react_t;

lv_obj_t *ui_kuboli_create(lv_obj_t *parent);
/* Applies face, size and thought bubble; cheap if nothing changed. */
void ui_kuboli_update(pet_mood_t mood, pet_stage_t stage, pet_need_t lowest_need);
void ui_kuboli_react(ui_react_t r);
/* Where Kuboli looks: x -1000 (left) .. 1000 (right), y -1000 (up) .. 1000 (down), and how far
 * it slides (px) towards the low side. */
void ui_kuboli_set_gaze(int16_t gaze, int16_t gaze_y, int16_t slide_x, int16_t slide_y);
/* Upside-down pose (wide eyes, "oh" mouth, wriggling) while the device is held upside down. */
void ui_kuboli_set_upside(bool upside);
/* Blinking on/off (off for reproducible simulator screenshots). */
void ui_kuboli_set_blink(bool on);

#endif
