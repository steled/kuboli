#include "gesture_keys.h"

#include <string.h>

void gesture_keys_init(gesture_keys_t *k)
{
    memset(k, 0, sizeof(*k));
}

uint32_t gesture_keys_update(gesture_keys_t *k, uint32_t now_ms, bool boot, bool key3)
{
    uint32_t ev = 0;
    if (key3 && !k->key3) {
        k->key3_spoiled = false; /* a new press of KEY3 */
    }
    if (key3 && boot) {
        k->key3_spoiled = true;
    }
    if (!key3 && k->key3 && !k->key3_spoiled) {
        ev |= GESTURE_KEYS_KEY3;
    }
    k->key3 = key3;

    const bool both = boot && key3;
    if (both && !k->both) {
        k->both_since = now_ms;
        k->fired = false;
    }
    k->both = both;
    /* unsigned subtraction keeps working across the 32-bit millisecond wrap */
    if (both && !k->fired && now_ms - k->both_since >= GESTURE_KEYS_COMBO_MS) {
        k->fired = true;
        ev |= GESTURE_KEYS_COMBO;
    }
    return ev;
}
