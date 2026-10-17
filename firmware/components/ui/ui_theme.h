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

#endif
