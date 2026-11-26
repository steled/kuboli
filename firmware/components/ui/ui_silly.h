#ifndef UI_SILLY_H
#define UI_SILLY_H

#include <stdbool.h>

#include "lvgl.h"
#include "pet_core.h"

/* The silly mode's picture (ADR 0027, mockup (not public)):
 * Kuboli's body in the look's colours and size on black over the whole screen, with one of the
 * eight silly faces drawn from LVGL shapes and a short movement. A press anywhere calls
 * pressed(). The faces are numbered as UI_SOUND_SILLY_* and sounds.h. */
void ui_silly_show(lv_obj_t *parent, pet_theme_t theme, pet_stage_t stage, void (*pressed)(void));
/* -1: the waiting face (smiling); 0 .. UI_SILLY_FACES - 1: that face with its movement */
void ui_silly_face(int face);
void ui_silly_hide(void);

#endif
