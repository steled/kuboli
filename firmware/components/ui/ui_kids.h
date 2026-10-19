#ifndef UI_KIDS_H
#define UI_KIDS_H

#include "pet_core.h"
#include "ui.h"

/* The children's menu (user, 2026-10-19): the stars collected and a picture of every theme.
 * Locked themes show as a dark picture with their price; a tap unlocks one if the stars suffice
 * and puts it on, changing the look is allowed once a day. */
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

#endif
