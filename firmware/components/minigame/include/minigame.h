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

/* ---- throwing the ball: Kuboli fetches it --------------------------------------------------- */

#define MG_BALL_THROWS 5
#define MG_BALL_R 30 /* ball radius, px */
/* the field the ball flies in (screen px): below the round dots, above the close button */
#define MG_BALL_X1 24
#define MG_BALL_Y1 64
#define MG_BALL_X2 456
#define MG_BALL_Y2 368
#define MG_BALL_HOME_X 240 /* where the ball waits, and where Kuboli brings it back to */
#define MG_BALL_HOME_Y 300
#define MG_BALL_IDLE_MS 15000 /* no throw for so long: Kuboli nudges the ball itself */

typedef enum {
    MG_BALL_READY = 0, /* the ball waits at home for the child */
    MG_BALL_FLYING,    /* thrown, bouncing off the edges, slowing down */
    MG_BALL_FETCHING,  /* it lies still; Kuboli is on its way (it runs after it while flying) */
    MG_BALL_BRINGING,  /* caught: Kuboli carries it home */
    MG_BALL_DONE,
} mg_ball_phase_t;

typedef struct {
    uint32_t rng;
    mg_ball_phase_t phase;
    uint8_t throws;   /* finished throws (brought back) */
    int32_t x, y;     /* ball centre, 1/16 px */
    int32_t vx, vy;   /* 1/16 px per second */
    int32_t kx, ky;   /* Kuboli's centre, 1/16 px */
    uint32_t idle_ms; /* time at home without a throw */
    bool caught;      /* the moment of the catch (one step), for the sound */
    bool nudged;      /* the last throw was Kuboli's own nudge */
} mg_ball_t;

void mg_ball_init(mg_ball_t *b, uint32_t seed);
/* The child let the ball go at (x, y) px with (vx, vy) px/s. Only while READY; a throw without
 * movement is no throw (false). Speeds above the maximum are capped. */
bool mg_ball_throw(mg_ball_t *b, int32_t x, int32_t y, int32_t vx, int32_t vy);
/* Advances the flight, Kuboli's run and the way home by dt_ms (the UI calls it every frame). */
void mg_ball_step(mg_ball_t *b, uint32_t dt_ms);
bool mg_ball_done(const mg_ball_t *b);
/* positions in px (centres) */
static inline int32_t mg_ball_px(int32_t v)
{
    return v / 16;
}

#endif
