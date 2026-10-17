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
} ui_react_t;

lv_obj_t *ui_kuboli_create(lv_obj_t *parent);
/* Applies face, size and thought bubble; cheap if nothing changed. */
void ui_kuboli_update(pet_mood_t mood, pet_stage_t stage, pet_need_t lowest_need);
void ui_kuboli_react(ui_react_t r);
/* Blinking on/off (off for reproducible simulator screenshots). */
void ui_kuboli_set_blink(bool on);

#endif
