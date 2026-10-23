/* Catching hearts (ADR 0020): for 30 s hearts fall from the top, a little faster after 10 and
 * 20 s; Kuboli at the bottom slides with the tilt and moves with a swipe. Fixed point
 * (1/16 px), substeps of at most 10 ms. */
#include "minigame.h"

#define FP 16
#define FINGER_SPEED (500 * FP) /* px/s, to a tapped place */
#define DRAG_SPEED (1200 * FP)  /* px/s at most along a swipe: quick, without a jump */
#define TILT_DEAD_MG 120        /* almost level: no sliding */
#define TILT_FULL_MG 1000
#define TILT_SPEED (450 * FP)                              /* at TILT_FULL_MG */
#define CATCH_LINE (MG_CATCH_KUBOLI_Y - MG_CATCH_KUBOLI_R) /* a heart here meets Kuboli's head */
#define SUBSTEP_MS 10

static uint32_t next_rand(mg_catch_t *c)
{
    uint32_t x = c->rng ? c->rng : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    c->rng = x;
    return x;
}

static int32_t clamp(int32_t v, int32_t lo, int32_t hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

void mg_catch_init(mg_catch_t *c, uint32_t seed)
{
    *c = (mg_catch_t){.rng = seed * 2654435761u ^ 0x5BD1E995u};
    for (int i = 0; i < 4; i++) {
        next_rand(c);
    }
    c->kx = 240 * FP;
    c->target_x = -1;
    c->spawn_ms = 1000; /* the first heart soon */
}

void mg_catch_press(mg_catch_t *c)
{
    c->touching = true;
    c->target_x = -1; /* a new touch stops the run to a tapped place */
}

void mg_catch_drag(mg_catch_t *c, int32_t dx)
{
    c->drag += dx * FP;
}

void mg_catch_release(mg_catch_t *c, int32_t tap_x)
{
    c->touching = false;
    c->target_x = tap_x;
}

void mg_catch_tilt(mg_catch_t *c, int32_t lateral_mg)
{
    c->tilt = lateral_mg;
}

static int32_t fall_speed(const mg_catch_t *c)
{
    return (c->elapsed_ms < 10000 ? 90 : c->elapsed_ms < 20000 ? 120 : 150) * FP;
}

static void substep(mg_catch_t *c, uint32_t ms)
{
    c->elapsed_ms += ms;
    /* Kuboli: a swipe first, then a tapped place, otherwise the tilt (not while touched) */
    const int32_t lo = MG_CATCH_KX1 * FP, hi = MG_CATCH_KX2 * FP;
    if (c->drag != 0) {
        const int32_t step =
            clamp(c->drag, -DRAG_SPEED * (int32_t)ms / 1000, DRAG_SPEED * (int32_t)ms / 1000);
        c->kx += step;
        c->drag -= step;
        if (c->kx <= lo || c->kx >= hi) {
            c->drag = 0; /* at the edge: the rest of the swipe is not kept for later */
        }
    } else if (c->target_x >= 0) {
        const int32_t target = clamp(c->target_x * FP, lo, hi);
        const int32_t step = FINGER_SPEED * (int32_t)ms / 1000;
        c->kx = c->kx < target ? (c->kx + step > target ? target : c->kx + step)
                               : (c->kx - step < target ? target : c->kx - step);
        if (c->kx == target) {
            c->target_x = -1;
        }
    } else if (!c->touching && (c->tilt > TILT_DEAD_MG || c->tilt < -TILT_DEAD_MG)) {
        const int32_t t = clamp(c->tilt, -TILT_FULL_MG, TILT_FULL_MG);
        c->kx += (int32_t)((int64_t)TILT_SPEED * t / TILT_FULL_MG * (int32_t)ms / 1000);
    }
    c->kx = clamp(c->kx, lo, hi);

    /* a new heart now and then, while the time runs */
    if (c->elapsed_ms <= MG_CATCH_MS) {
        c->spawn_ms = c->spawn_ms > ms ? c->spawn_ms - ms : 0;
        if (c->spawn_ms == 0) {
            c->spawn_ms = MG_CATCH_EVERY_MS;
            for (int i = 0; i < MG_CATCH_HEARTS; i++) {
                if (!c->heart[i].on) {
                    const uint32_t span = MG_CATCH_X2 - MG_CATCH_X1;
                    c->heart[i] =
                        (mg_heart_t){.on = true,
                                     .x = (MG_CATCH_X1 + (int32_t)(next_rand(c) % (span + 1))) * FP,
                                     .y = (MG_BALL_Y1 + MG_CATCH_HEART_R) * FP};
                    c->spawned++;
                    break;
                }
            }
        }
    }

    /* the hearts fall; at Kuboli's head they are caught, past the bottom they are missed */
    const int32_t dy = fall_speed(c) * (int32_t)ms / 1000;
    bool any = false;
    for (int i = 0; i < MG_CATCH_HEARTS; i++) {
        mg_heart_t *h = &c->heart[i];
        if (!h->on) {
            continue;
        }
        h->y += dy;
        const int32_t dx = h->x > c->kx ? h->x - c->kx : c->kx - h->x;
        /* from its head down to the lower edge of its body: a heart beside Kuboli can still be
         * caught from the side while it falls past (user, 2026-10-23) */
        if (h->y >= CATCH_LINE * FP && h->y <= (MG_CATCH_KUBOLI_Y + MG_CATCH_KUBOLI_R) * FP &&
            dx <= MG_CATCH_REACH * FP) {
            h->on = false;
            c->caught++;
            c->caught_now++;
        } else if (h->y > (MG_BALL_Y2 + MG_CATCH_HEART_R) * FP) {
            h->on = false;
            c->missed++;
        }
        any |= h->on;
    }
    c->done = c->elapsed_ms >= MG_CATCH_MS && !any;
}

void mg_catch_step(mg_catch_t *c, uint32_t dt_ms)
{
    c->caught_now = 0;
    while (dt_ms > 0 && !c->done) {
        const uint32_t ms = dt_ms < SUBSTEP_MS ? dt_ms : SUBSTEP_MS;
        substep(c, ms);
        dt_ms -= ms;
    }
}
