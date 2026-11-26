/* The silly mode's faces (ADR 0027): a shuffle bag, so that every face comes once before one
 * comes again (the user, 2026-11-26: no fast repeats). */
#include <string.h>

#include "minigame.h"

static uint32_t next_rand(mg_silly_t *b)
{
    /* xorshift32; a zero state would stay zero */
    uint32_t x = b->rng ? b->rng : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    b->rng = x;
    return x;
}

void mg_silly_init(mg_silly_t *b, uint32_t seed)
{
    memset(b, 0, sizeof(*b));
    b->rng = seed * 2654435761u ^ 0x5BD1E995u; /* close seeds would start alike (hide.c) */
    for (int i = 0; i < 4; i++) {
        next_rand(b);
    }
    b->next = MG_SILLY_FACES;
    b->last = MG_SILLY_FACES;
}

/* a new round: all faces shuffled (Fisher-Yates); the round's first is not the last one shown */
static void shuffle(mg_silly_t *b)
{
    for (uint8_t i = 0; i < MG_SILLY_FACES; i++) {
        b->order[i] = i;
    }
    for (uint8_t i = MG_SILLY_FACES - 1; i > 0; i--) {
        const uint8_t j = (uint8_t)(next_rand(b) % (i + 1u));
        const uint8_t t = b->order[i];
        b->order[i] = b->order[j];
        b->order[j] = t;
    }
    if (b->order[0] == b->last) { /* swap it with a random other place of the round */
        const uint8_t j = (uint8_t)(1 + next_rand(b) % (MG_SILLY_FACES - 1u));
        b->order[0] = b->order[j];
        b->order[j] = b->last;
    }
    b->next = 0;
}

uint8_t mg_silly_next(mg_silly_t *b)
{
    if (b->next >= MG_SILLY_FACES) {
        shuffle(b);
    }
    b->last = b->order[b->next++];
    return b->last;
}
