#ifndef UI_NIGHTLIGHT_H
#define UI_NIGHTLIGHT_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"

/* The night light's picture: moon and stars on black over the whole screen (user, 2026-10-24).
 * night (a number per night) decides where moon and stars sit and where the shifting starts.
 * It starts with a full moon. */
void ui_nightlight_show(lv_obj_t *parent, uint32_t night);
/* one step: the moon wanes to moon (1000 = full, 250 = thin crescent) and the whole picture moves
 * by up to 2 px (pixel shift against burn-in) */
void ui_nightlight_step(int moon);
int ui_nightlight_moon(void);
lv_point_t ui_nightlight_moon_at(void); /* the moon's centre in the scene */
/* a few random stars fade out and as many new ones fade in elsewhere (about 1.5 s; LVGL must run
 * meanwhile); done() is called at the end. false if no change could start. */
bool ui_nightlight_change_stars(void (*done)(void));
int ui_nightlight_stars(lv_point_t *out, int max); /* the shown stars' centres in the scene */
void ui_nightlight_hide(void);
/* simulator checks: the picture's offset */
lv_point_t ui_nightlight_offset(void);

#endif
