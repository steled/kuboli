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
#define MG_BALL_IDLE_MS 15000 /* no throw for so long: Kuboli nudges the ball itself (a hint) */

typedef enum {
    MG_BALL_READY = 0, /* the ball waits at home for the child */
    MG_BALL_NUDGING,   /* nobody threw: Kuboli walks to the ball to push it (a hint) */
    MG_BALL_FLYING,    /* thrown, bouncing off the edges, slowing down */
    MG_BALL_FETCHING,  /* it lies still; Kuboli is on its way (it runs after it while flying) */
    MG_BALL_BRINGING,  /* caught: Kuboli carries it home */
    MG_BALL_DONE,
} mg_ball_phase_t;

typedef struct {
    uint32_t rng;
    mg_ball_phase_t phase;
    uint8_t throws;     /* finished throws (brought back) */
    int32_t x, y;       /* ball centre, 1/16 px */
    int32_t vx, vy;     /* 1/16 px per second */
    int32_t kx, ky;     /* Kuboli's centre, 1/16 px */
    uint32_t idle_ms;   /* time at home without a throw */
    uint32_t flight_ms; /* time since the throw or push: Kuboli catches only after a moment */
    bool caught;        /* the moment of the catch (one step), for the sound */
    bool nudged;        /* the last throw was Kuboli's own nudge */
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

/* ---- catching hearts: Kuboli at the bottom, hearts falling --------------------------------- */

#define MG_CATCH_MS 30000      /* one game */
#define MG_CATCH_EVERY_MS 2500 /* a new heart this often: about 12 */
#define MG_CATCH_HEARTS 6      /* at most on the screen at once */
#define MG_CATCH_HEART_R 20
/* Kuboli is twice as big here as in the other games, so a finger does not cover it (user,
 * 2026-10-23) */
#define MG_CATCH_KUBOLI_R 56  /* half its body (a bit smaller than twice: user, 2026-10-23) */
#define MG_CATCH_KUBOLI_Y 312 /* its centre: at the bottom of the field, above the close button */
#define MG_CATCH_REACH 64     /* a heart this close to Kuboli's centre (sideways) is caught */
#define MG_CATCH_X1 (MG_BALL_X1 + 30) /* where hearts fall */
#define MG_CATCH_X2 (MG_BALL_X2 - 30)
#define MG_CATCH_KX1 96 /* Kuboli's centre stays here: the figure with its ears on the screen */
#define MG_CATCH_KX2 384

typedef struct {
    bool on;
    int32_t x, y; /* centre, 1/16 px */
} mg_heart_t;

typedef struct {
    uint32_t rng;
    uint32_t elapsed_ms, spawn_ms;
    mg_heart_t heart[MG_CATCH_HEARTS];
    int32_t kx;       /* Kuboli's centre x, 1/16 px */
    int32_t drag;     /* the finger's way sideways not yet followed, 1/16 px */
    int32_t target_x; /* a tap: Kuboli runs to this x (px), -1: none */
    int32_t tilt;     /* sideways tilt, mg (> 0: right side down) */
    bool touching;    /* a finger is down: the tilt waits */
    uint8_t spawned, caught, missed;
    uint8_t caught_now; /* caught in the last step (sound) */
    bool done;
} mg_catch_t;

void mg_catch_init(mg_catch_t *c, uint32_t seed);
/* The finger, anywhere on the screen (user, 2026-10-23): down; moved sideways by dx px (Kuboli
 * moves along by the same way); lifted, tap_x >= 0 for a tap without a swipe (Kuboli runs
 * there), -1 otherwise. */
void mg_catch_press(mg_catch_t *c);
void mg_catch_drag(mg_catch_t *c, int32_t dx);
void mg_catch_release(mg_catch_t *c, int32_t tap_x);
/* The accelerometer sideways (mg, > 0: right side down): Kuboli slides that way. */
void mg_catch_tilt(mg_catch_t *c, int32_t lateral_mg);
void mg_catch_step(mg_catch_t *c, uint32_t dt_ms);

/* ---- the marble maze: tilting rolls Kuboli through a labyrinth (user, 2026-11-08) ---------- */

#define MG_MAZE_ROUNDS 3 /* 4 x 4, 5 x 5, 6 x 6 fields; 1, 2, 3 hearts */
#define MG_MAZE_MAX 6
/* the maze on the screen (px), clear of the round corners and the close button below (from
 * y 382); the hearts left of it, the round dots right of it */
#define MG_MAZE_X1 64
#define MG_MAZE_Y1 24
#define MG_MAZE_SIZE 352
#define MG_MAZE_R_PERMILLE 300 /* Kuboli's half size, of a field */

typedef struct {
    uint32_t rng;
    uint8_t round;               /* 0 .. MG_MAZE_ROUNDS (done) */
    uint8_t n;                   /* fields per side this round */
    uint8_t open_r[MG_MAZE_MAX]; /* bit x of row y: the wall right of field (x, y) is open */
    uint8_t open_d[MG_MAZE_MAX]; /* bit x of row y: the wall below field (x, y) is open */
    uint8_t hearts;              /* hearts this round */
    uint8_t heart_x[MG_MAZE_ROUNDS], heart_y[MG_MAZE_ROUNDS];
    uint8_t heart_on;       /* bit i: heart i still lies there */
    uint8_t collected_now;  /* hearts collected in the last step (sound) */
    int32_t x, y;           /* Kuboli's centre, 1/16 px on the screen */
    int32_t vx, vy;         /* 1/16 px per second */
    int32_t tilt_x, tilt_y; /* mg, > 0: right side down, lower side down */
    bool round_won;         /* the open goal reached; mg_maze_next() goes on */
} mg_maze_t;

/* A new game; the seed makes it reproducible. Plans round 1: a maze of 4 x 4 fields, its hearts,
 * Kuboli on the start field (top left); the goal is the field at the bottom right. */
void mg_maze_init(mg_maze_t *m, uint32_t seed);
/* Is there a passage from field (x, y) to its neighbour in direction (dx, dy)? */
bool mg_maze_open(const mg_maze_t *m, int x, int y, int dx, int dy);
/* The size of one field this round, px. */
int32_t mg_maze_cell(const mg_maze_t *m);
/* The accelerometer along the screen (mg): Kuboli rolls the way the device leans. */
void mg_maze_tilt(mg_maze_t *m, int32_t x_mg, int32_t y_mg);
/* Rolls Kuboli by dt_ms: speed from the tilt, slowed by friction, stopped by the walls; collects
 * hearts; reaches the goal once all hearts are collected. */
void mg_maze_step(mg_maze_t *m, uint32_t dt_ms);
uint8_t mg_maze_hearts_left(const mg_maze_t *m);
/* After a round is won: the next, bigger maze. False when all rounds are played. */
bool mg_maze_next(mg_maze_t *m);
bool mg_maze_done(const mg_maze_t *m);

/* ---- memory: pairs of Kuboli cards in costumes (user, 2026-11-08, mockup M1) --------------- */

#define MG_MEMORY_ROUNDS 3 /* 3, 4 and 6 pairs */
#define MG_MEMORY_MOTIFS 6 /* witch hat, Santa hat, bunny ears, party hat, blue, green */
#define MG_MEMORY_MAX_CARDS 12

typedef enum { MG_CARD_DOWN = 0, MG_CARD_OPEN, MG_CARD_MATCHED } mg_card_t;

typedef enum {
    MG_MEMORY_FIRST = 0, /* the first card of a pair turned */
    MG_MEMORY_MATCH,     /* the second one, the same motif: both stay open */
    MG_MEMORY_MISMATCH,  /* the second one, another motif: both turn back after mg_memory_cover() */
    MG_MEMORY_INVALID,   /* no such card, already open or found, or a mismatch still shown */
} mg_memory_result_t;

typedef struct {
    uint32_t rng;
    uint8_t round; /* 0 .. MG_MEMORY_ROUNDS (done) */
    uint8_t pairs, cols, rows;
    uint8_t motif[MG_MEMORY_MAX_CARDS]; /* 0 .. MG_MEMORY_MOTIFS - 1, row by row */
    uint8_t card[MG_MEMORY_MAX_CARDS];  /* mg_card_t */
    int8_t first;                       /* the open card waiting for its partner, -1: none */
    int8_t second;                      /* a mismatched second card still shown, -1: none */
    uint8_t found;                      /* pairs found this round */
    bool round_won;
} mg_memory_t;

/* A new game; the seed makes it reproducible. Deals round 1: 3 pairs face down. */
void mg_memory_init(mg_memory_t *m, uint32_t seed);
mg_memory_result_t mg_memory_tap(mg_memory_t *m, int card);
/* After a mismatch was shown: both cards turn back. */
void mg_memory_cover(mg_memory_t *m);
/* After a round is won: the next deal. False when all rounds are played. */
bool mg_memory_next(mg_memory_t *m);
bool mg_memory_done(const mg_memory_t *m);

/* ---- the silly mode's faces (ADR 0027): a shuffle bag -----------------------------------------
 */

#define MG_SILLY_FACES 8

typedef struct {
    uint32_t rng;
    uint8_t order[MG_SILLY_FACES]; /* this round's faces */
    uint8_t next;                  /* the next of order; MG_SILLY_FACES: a new round */
    uint8_t last;                  /* the face shown last (MG_SILLY_FACES: none yet) */
} mg_silly_t;

void mg_silly_init(mg_silly_t *b, uint32_t seed);
/* The next face, 0 .. MG_SILLY_FACES - 1: every face once per round of MG_SILLY_FACES, and never
 * the same face twice in a row, also where one round ends and the next begins. */
uint8_t mg_silly_next(mg_silly_t *b);

#endif
