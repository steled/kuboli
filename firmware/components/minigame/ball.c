/* Throwing the ball (ADR 0020): the child flings the ball, it bounces off the edges of the field
 * and slows down; Kuboli runs after it, catches it once it is slow and brings it home. Fixed
 * point (1/16 px), substeps of at most 10 ms so a slow frame cannot let it pass an edge. */
#include "minigame.h"

#define FP 16
#define MAX_SPEED (1600 * FP)  /* px/s */
#define MIN_THROW (20 * FP)    /* slower: no throw */
#define STOP_SPEED (30 * FP)   /* slower: it lies still */
#define CATCH_SPEED (400 * FP) /* Kuboli can catch it once it is this slow */
#define FRICTION_PER_S 150     /* % of the speed lost per second: v' = -1.5 v */
#define BOUNCE_KEEP 80         /* % of the speed kept at an edge */
#define KUBOLI_SPEED (280 * FP)
#define CATCH_DIST (MG_BALL_R + 36)
#define CARRY 64 /* Kuboli carries the ball this far to its left, and waits so beside it */
#define KUBOLI_HOME_X (MG_BALL_HOME_X + CARRY)
#define CONTACT (MG_BALL_R + 30) /* Kuboli (64 px wide) touches the ball: a step from its place */
#define NUDGE_SPEED (600 * FP)   /* a short kick, away from Kuboli: the ball rolls off */
#define GLIDE_SPEED (500 * FP)   /* the caught ball glides to Kuboli's side, no jump */
#define CATCH_AFTER_MS 400       /* no catch at once: the push must be seen, also a soft throw */
#define SUBSTEP_MS 10

static uint32_t next_rand(mg_ball_t *b)
{
    uint32_t x = b->rng ? b->rng : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    b->rng = x;
    return x;
}

static int32_t clamp(int32_t v, int32_t lo, int32_t hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

static void go_home(mg_ball_t *b)
{
    b->x = MG_BALL_HOME_X * FP;
    b->y = MG_BALL_HOME_Y * FP;
    b->vx = b->vy = 0;
    b->kx = KUBOLI_HOME_X * FP;
    b->ky = MG_BALL_HOME_Y * FP;
    b->idle_ms = 0;
    b->phase = MG_BALL_READY;
}

void mg_ball_init(mg_ball_t *b, uint32_t seed)
{
    *b = (mg_ball_t){.rng = seed * 2654435761u ^ 0x5BD1E995u};
    for (int i = 0; i < 4; i++) {
        next_rand(b);
    }
    go_home(b);
}

static int64_t speed2(int32_t vx, int32_t vy)
{
    return (int64_t)vx * vx + (int64_t)vy * vy;
}

bool mg_ball_throw(mg_ball_t *b, int32_t x, int32_t y, int32_t vx, int32_t vy)
{
    if (b->phase != MG_BALL_READY) {
        return false;
    }
    int64_t v2 = speed2(vx * FP, vy * FP);
    if (v2 < (int64_t)MIN_THROW * MIN_THROW) {
        return false;
    }
    /* cap the speed, keeping the direction (integer square root by halving) */
    while (v2 > (int64_t)MAX_SPEED * MAX_SPEED) {
        vx = vx * 3 / 4;
        vy = vy * 3 / 4;
        v2 = speed2(vx * FP, vy * FP);
    }
    b->x = clamp(x, MG_BALL_X1 + MG_BALL_R, MG_BALL_X2 - MG_BALL_R) * FP;
    b->y = clamp(y, MG_BALL_Y1 + MG_BALL_R, MG_BALL_Y2 - MG_BALL_R) * FP;
    b->vx = vx * FP;
    b->vy = vy * FP;
    b->flight_ms = 0;
    b->nudged = false;
    b->phase = MG_BALL_FLYING;
    return true;
}

/* one coordinate: move, bounce off [lo, hi] (reflected, a little slower) */
static void axis(int32_t *p, int32_t *v, int32_t lo, int32_t hi, uint32_t ms)
{
    *p += (int32_t)((int64_t)*v * (int32_t)ms / 1000);
    if (*p < lo) {
        *p = lo + (lo - *p);
        *v = -*v * BOUNCE_KEEP / 100;
    } else if (*p > hi) {
        *p = hi - (*p - hi);
        *v = -*v * BOUNCE_KEEP / 100;
    }
    *p = clamp(*p, lo, hi);
}

/* |d| without a square root, within ~6 % */
static int32_t approx_len(int32_t dx, int32_t dy)
{
    const int32_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    return ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8;
}

/* Kuboli walks towards (tx, ty); true once there */
static bool walk(mg_ball_t *b, int32_t tx, int32_t ty, uint32_t ms)
{
    const int32_t dx = tx - b->kx, dy = ty - b->ky;
    const int64_t d2 = speed2(dx, dy);
    const int32_t step = (int32_t)((int64_t)KUBOLI_SPEED * (int32_t)ms / 1000);
    if (d2 <= (int64_t)step * step) {
        b->kx = tx;
        b->ky = ty;
        return true;
    }
    const int32_t len = approx_len(dx, dy);
    b->kx += (int32_t)((int64_t)dx * step / len);
    b->ky += (int32_t)((int64_t)dy * step / len);
    return false;
}

/* Kuboli runs after the ball to touching distance, never into it (it steps back if the ball rolls
 * towards it) */
static void follow(mg_ball_t *b, uint32_t ms)
{
    const int32_t dx = b->kx - b->x, dy = b->ky - b->y;
    const int32_t len = approx_len(dx, dy);
    if (len == 0) {
        return;
    }
    walk(b, b->x + (int32_t)((int64_t)dx * CONTACT * FP / len),
         b->y + (int32_t)((int64_t)dy * CONTACT * FP / len), ms);
}

static void substep(mg_ball_t *b, uint32_t ms)
{
    switch (b->phase) {
    case MG_BALL_READY:
        b->idle_ms += ms;
        if (b->idle_ms >= MG_BALL_IDLE_MS) { /* "come and play": Kuboli goes to push it */
            b->nudged = true;
            b->phase = MG_BALL_NUDGING;
        }
        return;
    case MG_BALL_NUDGING: {
        const int32_t dx = b->x - b->kx, dy = b->y - b->ky;
        if (speed2(dx, dy) > (int64_t)CONTACT * FP * CONTACT * FP) {
            walk(b, b->x, b->y, ms); /* on its way to the ball */
            return;
        }
        /* at the ball: a push away from Kuboli, a little up or down by chance */
        const int32_t len = approx_len(dx, dy);
        b->vx = (int32_t)((int64_t)NUDGE_SPEED * dx / (len ? len : 1));
        b->vy = (int32_t)((int64_t)NUDGE_SPEED * dy / (len ? len : 1)) +
                ((int32_t)(next_rand(b) % 301) - 150) * FP;
        b->flight_ms = 0;
        b->phase = MG_BALL_FLYING;
        return;
    }
    case MG_BALL_FLYING:
    case MG_BALL_FETCHING: {
        if (b->phase == MG_BALL_FLYING) {
            b->vx -= (int32_t)((int64_t)b->vx * FRICTION_PER_S * (int32_t)ms / 100000);
            b->vy -= (int32_t)((int64_t)b->vy * FRICTION_PER_S * (int32_t)ms / 100000);
            axis(&b->x, &b->vx, (MG_BALL_X1 + MG_BALL_R) * FP, (MG_BALL_X2 - MG_BALL_R) * FP, ms);
            axis(&b->y, &b->vy, (MG_BALL_Y1 + MG_BALL_R) * FP, (MG_BALL_Y2 - MG_BALL_R) * FP, ms);
            if (speed2(b->vx, b->vy) < (int64_t)STOP_SPEED * STOP_SPEED) {
                b->vx = b->vy = 0;
                b->phase = MG_BALL_FETCHING;
            }
        }
        if (!b->nudged || b->phase == MG_BALL_FETCHING ||
            speed2(b->x - b->kx, b->y - b->ky) < (int64_t)(CONTACT - 4) * FP * (CONTACT - 4) * FP) {
            follow(b, ms); /* after its own kick it watches the ball roll, unless it comes back */
        }
        b->flight_ms += ms;
        const int64_t d2 = speed2(b->x - b->kx, b->y - b->ky);
        /* its own push rolls out first: the hint is to be seen */
        const bool may = b->nudged ? b->phase == MG_BALL_FETCHING
                                   : speed2(b->vx, b->vy) <= (int64_t)CATCH_SPEED * CATCH_SPEED;
        if (b->flight_ms >= CATCH_AFTER_MS && d2 <= (int64_t)CATCH_DIST * FP * CATCH_DIST * FP &&
            may) {
            b->caught = true;
            b->vx = b->vy = 0;
            b->phase = MG_BALL_BRINGING;
        }
        return;
    }
    case MG_BALL_BRINGING: {
        const bool kuboli_home = walk(b, KUBOLI_HOME_X * FP, MG_BALL_HOME_Y * FP, ms);
        /* the ball glides to Kuboli's left side and is carried there: no jump, and it arrives
         * exactly at its home when Kuboli is at its own */
        const int32_t tx =
            clamp(b->kx - CARRY * FP, (MG_BALL_X1 + MG_BALL_R) * FP, (MG_BALL_X2 - MG_BALL_R) * FP);
        const int32_t step = GLIDE_SPEED * (int32_t)ms / 1000;
        b->x = b->x < tx ? (b->x + step > tx ? tx : b->x + step)
                         : (b->x - step < tx ? tx : b->x - step);
        b->y = b->y < b->ky ? (b->y + step > b->ky ? b->ky : b->y + step)
                            : (b->y - step < b->ky ? b->ky : b->y - step);
        const bool home = kuboli_home && b->x == MG_BALL_HOME_X * FP && b->y == MG_BALL_HOME_Y * FP;
        if (home) {
            if (b->nudged) { /* Kuboli's own nudge was a hint, no throw (user, 2026-10-22) */
                go_home(b);
                return;
            }
            b->throws++;
            if (b->throws >= MG_BALL_THROWS) {
                b->phase = MG_BALL_DONE;
            } else {
                go_home(b);
            }
        }
        return;
    }
    case MG_BALL_DONE:
    default:
        return;
    }
}

void mg_ball_step(mg_ball_t *b, uint32_t dt_ms)
{
    b->caught = false;
    while (dt_ms > 0 && b->phase != MG_BALL_DONE) {
        const uint32_t ms = dt_ms < SUBSTEP_MS ? dt_ms : SUBSTEP_MS;
        substep(b, ms);
        dt_ms -= ms;
    }
}

bool mg_ball_done(const mg_ball_t *b)
{
    return b->phase == MG_BALL_DONE;
}
