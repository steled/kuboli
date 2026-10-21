#ifndef UI_THEME_H
#define UI_THEME_H

/* Colors (ADR 0016): black background for the AMOLED, body colors from
 * branding/kuboli-symbol.svg, need colors distinct in hue and lightness. */
#define UI_COLOR_BG 0x000000
#define UI_COLOR_PANEL 0x16161C /* button and bubble fill */
#define UI_COLOR_LINE 0x3A3A46  /* outlines, empty bar */
#define UI_COLOR_MUTED 0x8A8A9A /* secondary marks (zzz) */
#define UI_COLOR_BODY_TOP 0xFFD27A
#define UI_COLOR_BODY_BOTTOM 0xFF9A3C
#define UI_COLOR_FACE 0x2A1500

#define UI_COLOR_SATIETY 0xFF6B5A /* apple */
#define UI_COLOR_ENERGY 0xFFD84A  /* bolt */
#define UI_COLOR_FUN 0x7FD36B     /* star */
#define UI_COLOR_HYGIENE 0x5AB8FF /* drop */
#define UI_COLOR_HEART 0xFF6B8A   /* stroking */
#define UI_COLOR_NO 0xFF4D4D      /* "not now" stroke */

/* Marks an object that leaves its parent or the screen on purpose (confetti falling in, the face
 * rolling round in a somersault); the simulator's checks skip it (ADR 0019). A user state, so it
 * changes no style. */
#define ui_mark_free(obj, on) lv_obj_set_state_user_1((obj), (on))
/* Marks text that lies over a picture on purpose (the price on a locked theme preview). */
#define ui_mark_overlay(obj) lv_obj_set_state_user_2((obj), true)
/* Marks an object that is moved off its place on purpose (Kuboli slides with the tilt). */
#define ui_mark_offset(obj) lv_obj_set_state_user_3((obj), true)

#endif
