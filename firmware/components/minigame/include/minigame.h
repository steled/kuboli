#ifndef MINIGAME_H
#define MINIGAME_H

#include <stdbool.h>
#include <stdint.h>

/* The rules of the mini games behind the ball button (ADR 0020), without LVGL: the UI draws,
 * these functions decide. Hardware independent, tested on the host. */

/* ---- hide and seek: Kuboli hides behind one of three bushes ------------------------------- */

#define MG_HIDE_BUSHES 3
#define MG_HIDE_ROUNDS 5
#define MG_HIDE_MAX_SWAPS 2

typedef enum {
    MG_HIDE_HIT = 0, /* found */
    MG_HIDE_MISS,    /* wrong bush: Kuboli peeks out of the right one */
    MG_HIDE_INVALID, /* no such place, or not the moment to tap */
} mg_hide_result_t;

typedef struct {
    uint32_t rng;
    uint8_t round; /* 0 .. MG_HIDE_ROUNDS (done) */
    uint8_t hits;
    uint8_t bush_at[MG_HIDE_BUSHES];    /* which bush stands at each place (left to right) */
    uint8_t kuboli_bush;                /* the bush Kuboli is behind */
    uint8_t swaps;                      /* swaps planned for this round */
    uint8_t swap[MG_HIDE_MAX_SWAPS][2]; /* the two places each swap exchanges */
    uint8_t swaps_done;
    bool waiting; /* all swaps shown: the child may tap */
} mg_hide_t;

/* A new game; the seed makes it reproducible. Plans round 1. */
void mg_hide_init(mg_hide_t *h, uint32_t seed);
/* Where Kuboli is now (place 0..2). */
uint8_t mg_hide_kuboli_place(const mg_hide_t *h);
/* The next swap of this round has been shown: the bushes at its two places change places.
 * Returns false when no swap is left (then the child may tap). */
bool mg_hide_swap_done(mg_hide_t *h);
/* The child taps a place: HIT or MISS counts the round; INVALID while swaps are still to come. */
mg_hide_result_t mg_hide_tap(mg_hide_t *h, uint8_t place);
/* After the reveal: plans the next round. Returns false when all rounds are played. */
bool mg_hide_next(mg_hide_t *h);
bool mg_hide_done(const mg_hide_t *h);

#endif
