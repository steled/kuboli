#ifndef GESTURE_KEYS_H
#define GESTURE_KEYS_H

#include <stdbool.h>
#include <stdint.h>

/* The two keys BOOT and KEY3 (hardware independent, ADR 0027). Held together for
 * GESTURE_KEYS_COMBO_MS they start or end the silly mode (once per hold). KEY3 alone acts when
 * it is let go, and only if BOOT was not down meanwhile, so the combination never steps the
 * night light or puts Kuboli to bed. */

#define GESTURE_KEYS_COMBO_MS 2000

#define GESTURE_KEYS_COMBO (1u << 0) /* both held long enough */
#define GESTURE_KEYS_KEY3 (1u << 1)  /* KEY3 pressed and let go alone */

typedef struct {
    uint32_t both_since; /* when both keys were last pressed together */
    bool both;           /* both are down */
    bool fired;          /* the combination counted for this hold */
    bool key3;           /* KEY3 is down */
    bool key3_spoiled;   /* BOOT was down during this press of KEY3 */
} gesture_keys_t;

void gesture_keys_init(gesture_keys_t *k);

/* Feed both keys' state at now_ms (monotonic, may wrap); returns GESTURE_KEYS_* bits. */
uint32_t gesture_keys_update(gesture_keys_t *k, uint32_t now_ms, bool boot, bool key3);

#endif
