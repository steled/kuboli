#ifndef UI_KIDS_H
#define UI_KIDS_H

#include "pet_core.h"
#include "ui.h"

/* The children's menu (user, 2026-10-19 and 2026-12-03): the stars collected, the look changes left
 * today, a row of animals and a row of colours; a tap tries on, the tick puts on or buys. */
typedef struct {
    pet_state_t *pet; /* changed in place (unlock, select) */
    const pet_config_t *cfg;
    int64_t now_utc;
    void (*changed)(void);       /* stars or theme changed: apply and save */
    void (*sound)(ui_sound_t s); /* optional */
    void (*closed)(void);        /* the menu is gone */
} ui_kids_t;

void ui_kids_open(const ui_kids_t *k);
bool ui_kids_is_open(void);
void ui_kids_close(void);
/* simulator checks: the tick (NULL: closed), the pick, the green dots (changes left) */
lv_obj_t *ui_kids_debug_ok(void);
void ui_kids_debug_pick(pet_theme_t *animal, pet_color_t *color);
int ui_kids_debug_dots(void);
bool ui_kids_debug_can(void); /* the tick is green */

#endif
