/* Hide and seek (ADR 0020): Kuboli hides behind one of three bushes; from round 3 two bushes
 * change places (round 5: twice), then the child taps where Kuboli is. */
#include "minigame.h"

static uint32_t next_rand(mg_hide_t *h)
{
    /* xorshift32; a zero state would stay zero */
    uint32_t x = h->rng ? h->rng : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    h->rng = x;
    return x;
}

static void plan_round(mg_hide_t *h)
{
    h->kuboli_bush = h->bush_at[next_rand(h) % MG_HIDE_BUSHES];
    h->swaps = h->round < 2 ? 0 : h->round < 4 ? 1 : 2;
    for (uint8_t s = 0; s < h->swaps; s++) {
        const uint8_t a = (uint8_t)(next_rand(h) % MG_HIDE_BUSHES);
        const uint8_t b = (uint8_t)((a + 1 + next_rand(h) % (MG_HIDE_BUSHES - 1)) % MG_HIDE_BUSHES);
        h->swap[s][0] = a;
        h->swap[s][1] = b;
    }
    h->swaps_done = 0;
    h->waiting = h->swaps == 0;
}

void mg_hide_init(mg_hide_t *h, uint32_t seed)
{
    /* mix the seed: close seeds (1, 2, 3 ...) gave xorshift similar first numbers, and Kuboli
     * hid behind the same bush far too often (host test) */
    *h = (mg_hide_t){.rng = seed * 2654435761u ^ 0x5BD1E995u};
    for (int i = 0; i < 4; i++) {
        next_rand(h);
    }
    for (uint8_t p = 0; p < MG_HIDE_BUSHES; p++) {
        h->bush_at[p] = p;
    }
    plan_round(h);
}

uint8_t mg_hide_kuboli_place(const mg_hide_t *h)
{
    for (uint8_t p = 0; p < MG_HIDE_BUSHES; p++) {
        if (h->bush_at[p] == h->kuboli_bush) {
            return p;
        }
    }
    return 0;
}

bool mg_hide_swap_done(mg_hide_t *h)
{
    if (mg_hide_done(h) || h->swaps_done >= h->swaps) {
        return false;
    }
    const uint8_t a = h->swap[h->swaps_done][0], b = h->swap[h->swaps_done][1];
    const uint8_t t = h->bush_at[a];
    h->bush_at[a] = h->bush_at[b];
    h->bush_at[b] = t;
    h->swaps_done++;
    h->waiting = h->swaps_done == h->swaps;
    return true;
}

mg_hide_result_t mg_hide_tap(mg_hide_t *h, uint8_t place)
{
    if (mg_hide_done(h) || !h->waiting || place >= MG_HIDE_BUSHES) {
        return MG_HIDE_INVALID;
    }
    h->waiting = false; /* one tap per round */
    if (h->bush_at[place] == h->kuboli_bush) {
        h->hits++;
        return MG_HIDE_HIT;
    }
    return MG_HIDE_MISS;
}

bool mg_hide_next(mg_hide_t *h)
{
    if (mg_hide_done(h)) {
        return false;
    }
    h->round++;
    if (mg_hide_done(h)) {
        return false;
    }
    plan_round(h);
    return true;
}

bool mg_hide_done(const mg_hide_t *h)
{
    return h->round >= MG_HIDE_ROUNDS;
}
