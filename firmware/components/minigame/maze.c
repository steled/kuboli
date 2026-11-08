/* The marble maze (user, 2026-11-08, mockup L2 with three rounds): tilting the device rolls
 * Kuboli through a labyrinth; hearts lie on the way, the goal at the bottom right opens once all
 * are collected. Three rounds, 4 x 4, 5 x 5 and 6 x 6 fields with 1, 2 and 3 hearts. No LVGL:
 * the UI draws what this decides (ADR 0020). */
#include "minigame.h"

#include <string.h>

#define ACCEL 14         /* 1/16 px per s^2 per mg: about 875 px/s^2 at 1 g, as in the mockup */
#define FRICTION_PER_S 5 /* the speed falls by about this share per second */
#define MAX_SPEED (420 * 16)
#define SUB_MS 10 /* steps at most this long: never further than a fraction of Kuboli per step */

static uint32_t rnd(mg_maze_t *m)
{
    m->rng = m->rng * 1103515245u + 12345u;
    return m->rng >> 16;
}

static int32_t cell16(const mg_maze_t *m)
{
    return mg_maze_cell(m) * 16;
}

/* the field a coordinate (1/16 px) lies in, clamped to the maze */
static int field(const mg_maze_t *m, int32_t v, int32_t origin)
{
    const int32_t f = (v - origin * 16) / cell16(m);
    return f < 0 ? 0 : f >= m->n ? m->n - 1 : (int)f;
}

/* a perfect maze by depth-first search with backtracking: one way between any two fields */
static void build(mg_maze_t *m)
{
    const int n = m->n;
    uint8_t seen[MG_MAZE_MAX] = {0};
    int sx[MG_MAZE_MAX * MG_MAZE_MAX], sy[MG_MAZE_MAX * MG_MAZE_MAX], top = 0;
    memset(m->open_r, 0, sizeof(m->open_r));
    memset(m->open_d, 0, sizeof(m->open_d));
    seen[0] = 1;
    sx[top] = 0, sy[top++] = 0;
    while (top > 0) {
        const int x = sx[top - 1], y = sy[top - 1];
        static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        int next[4], count = 0;
        for (int i = 0; i < 4; i++) {
            const int a = x + d[i][0], b = y + d[i][1];
            if (a >= 0 && b >= 0 && a < n && b < n && !(seen[b] & (1u << a))) {
                next[count++] = i;
            }
        }
        if (count == 0) {
            top--;
            continue;
        }
        const int i = next[rnd(m) % (uint32_t)count];
        const int a = x + d[i][0], b = y + d[i][1];
        if (d[i][0] == 1) {
            m->open_r[y] |= (uint8_t)(1u << x);
        } else if (d[i][0] == -1) {
            m->open_r[y] |= (uint8_t)(1u << a);
        } else if (d[i][1] == 1) {
            m->open_d[y] |= (uint8_t)(1u << x);
        } else {
            m->open_d[b] |= (uint8_t)(1u << x);
        }
        seen[b] |= (uint8_t)(1u << a);
        sx[top] = a, sy[top++] = b;
    }
}

/* round m->round: its size, maze, hearts; Kuboli still on the start field */
static void plan(mg_maze_t *m)
{
    m->n = (uint8_t)(4 + m->round);
    build(m);
    m->hearts = (uint8_t)(m->round + 1);
    m->heart_on = 0;
    for (int i = 0; i < m->hearts; i++) {
        for (;;) { /* not on the start, the goal or another heart */
            const uint8_t x = (uint8_t)(rnd(m) % m->n), y = (uint8_t)(rnd(m) % m->n);
            bool taken = (x == 0 && y == 0) || (x == m->n - 1 && y == m->n - 1);
            for (int j = 0; j < i; j++) {
                taken |= m->heart_x[j] == x && m->heart_y[j] == y;
            }
            if (!taken) {
                m->heart_x[i] = x, m->heart_y[i] = y;
                break;
            }
        }
        m->heart_on |= (uint8_t)(1u << i);
    }
    m->x = (MG_MAZE_X1 * 16) + cell16(m) / 2;
    m->y = (MG_MAZE_Y1 * 16) + cell16(m) / 2;
    m->vx = m->vy = 0;
    m->round_won = false;
    m->collected_now = 0;
}

void mg_maze_init(mg_maze_t *m, uint32_t seed)
{
    memset(m, 0, sizeof(*m));
    m->rng = seed ? seed : 1;
    plan(m);
}

bool mg_maze_open(const mg_maze_t *m, int x, int y, int dx, int dy)
{
    if (x < 0 || y < 0 || x >= m->n || y >= m->n || (dx != 0) == (dy != 0)) {
        return false;
    }
    if (dx == 1) {
        return x < m->n - 1 && (m->open_r[y] & (1u << x));
    }
    if (dx == -1) {
        return x > 0 && (m->open_r[y] & (1u << (x - 1)));
    }
    if (dy == 1) {
        return y < m->n - 1 && (m->open_d[y] & (1u << x));
    }
    return dy == -1 && y > 0 && (m->open_d[y - 1] & (1u << x));
}

int32_t mg_maze_cell(const mg_maze_t *m)
{
    return m->n ? MG_MAZE_SIZE / m->n : MG_MAZE_SIZE;
}

void mg_maze_tilt(mg_maze_t *m, int32_t x_mg, int32_t y_mg)
{
    m->tilt_x = x_mg < -1000 ? -1000 : x_mg > 1000 ? 1000 : x_mg;
    m->tilt_y = y_mg < -1000 ? -1000 : y_mg > 1000 ? 1000 : y_mg;
}

/* Moves along one axis (pos/vel of that axis, the other axis' position): stopped by a closed wall
 * of the field; into the next field only through an open passage and only while Kuboli fits
 * into it across (no corner cutting). */
static void move_axis(mg_maze_t *m, int32_t *pos, int32_t *vel, int32_t other, bool horizontal,
                      uint32_t dt_ms)
{
    const int32_t c = cell16(m), r = c * MG_MAZE_R_PERMILLE / 1000;
    const int32_t o_main = (horizontal ? MG_MAZE_X1 : MG_MAZE_Y1) * 16;
    const int32_t o_other = (horizontal ? MG_MAZE_Y1 : MG_MAZE_X1) * 16;
    const int f = field(m, *pos, horizontal ? MG_MAZE_X1 : MG_MAZE_Y1);
    const int g = field(m, other, horizontal ? MG_MAZE_Y1 : MG_MAZE_X1);
    const int32_t lo = o_main + f * c, hi = lo + c;
    const int32_t across = other - (o_other + g * c); /* within its own field, 0 .. c */
    const bool fits = across - r >= 0 && across + r <= c;
    const int fx = horizontal ? f : g, fy = horizontal ? g : f;
    const bool open_hi = fits && mg_maze_open(m, fx, fy, horizontal, !horizontal);
    const bool open_lo = fits && mg_maze_open(m, fx, fy, -(int)horizontal, -(int)!horizontal);
    int32_t p = *pos + (int32_t)((int64_t)*vel * (int32_t)dt_ms / 1000);
    if (p + r > hi && !open_hi) {
        p = hi - r;
        *vel = 0;
    } else if (p - r < lo && !open_lo) {
        p = lo + r;
        *vel = 0;
    }
    *pos = p;
}

void mg_maze_step(mg_maze_t *m, uint32_t dt_ms)
{
    m->collected_now = 0;
    if (m->round_won || mg_maze_done(m)) {
        return;
    }
    while (dt_ms > 0) {
        const uint32_t dt = dt_ms > SUB_MS ? SUB_MS : dt_ms;
        dt_ms -= dt;
        m->vx += m->tilt_x * ACCEL * (int32_t)dt / 1000 * 16 / 16;
        m->vy += m->tilt_y * ACCEL * (int32_t)dt / 1000 * 16 / 16;
        m->vx -= m->vx * FRICTION_PER_S * (int32_t)dt / 1000;
        m->vy -= m->vy * FRICTION_PER_S * (int32_t)dt / 1000;
        m->vx = m->vx > MAX_SPEED ? MAX_SPEED : m->vx < -MAX_SPEED ? -MAX_SPEED : m->vx;
        m->vy = m->vy > MAX_SPEED ? MAX_SPEED : m->vy < -MAX_SPEED ? -MAX_SPEED : m->vy;
        move_axis(m, &m->x, &m->vx, m->y, true, dt);
        move_axis(m, &m->y, &m->vy, m->x, false, dt);
        const int fx = field(m, m->x, MG_MAZE_X1), fy = field(m, m->y, MG_MAZE_Y1);
        for (int i = 0; i < m->hearts; i++) {
            if ((m->heart_on & (1u << i)) && m->heart_x[i] == fx && m->heart_y[i] == fy) {
                m->heart_on &= (uint8_t)~(1u << i);
                m->collected_now++;
            }
        }
        if (fx == m->n - 1 && fy == m->n - 1 && m->heart_on == 0) {
            m->round_won = true;
            m->vx = m->vy = 0;
            return;
        }
    }
}

uint8_t mg_maze_hearts_left(const mg_maze_t *m)
{
    return (uint8_t)__builtin_popcount(m->heart_on);
}

bool mg_maze_next(mg_maze_t *m)
{
    if (!m->round_won || mg_maze_done(m)) {
        return false;
    }
    m->round++;
    if (mg_maze_done(m)) {
        m->round_won = false;
        return false;
    }
    plan(m);
    return true;
}

bool mg_maze_done(const mg_maze_t *m)
{
    return m->round >= MG_MAZE_ROUNDS;
}
