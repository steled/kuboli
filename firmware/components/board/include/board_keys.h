#ifndef BOARD_KEYS_H
#define BOARD_KEYS_H

#include <stdbool.h>

#include "esp_err.h"

typedef enum {
    BOARD_KEY_BOOT = 0, /* GPIO0 */
    BOARD_KEY_PWR = 1,  /* AXP2101 PWRON, mirrored on GPIO16 */
    BOARD_KEY_3 = 2,    /* GPIO18 */
    BOARD_KEY_COUNT
} board_key_t;

esp_err_t board_keys_init(void);

/* true while the key is held down */
bool board_key_pressed(board_key_t key);

const char *board_key_name(board_key_t key);

#endif
