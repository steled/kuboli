/* The rules of the mini games (ADR 0020), on the host. */
#include <string.h>

#include "minigame.h"
#include "test_common.h"

#define ABS(v) ((v) < 0 ? -(v) : (v))

static int32_t max_abs(int32_t a, int32_t b)
{
    a = a < 0 ? -a : a;
    b = b < 0 ? -b : b;
    return a > b ? a : b;
}

/* plays a whole game: taps the right place (hit) or the next one (miss) */
static void play(mg_hide_t *h, bool hit, int *swaps_seen)
{
    for (int r = 0; r < MG_HIDE_ROUNDS; r++) {
        CHECK(h->round == r && !mg_hide_done(h));
        CHECK(h->kuboli_bush < MG_HIDE_BUSHES);
        /* the planned swaps: none in rounds 1-2, one in 3-4, two in round 5 */
        const uint8_t want = r < 2 ? 0 : r < 4 ? 1 : 2;
        CHECK(h->swaps == want);
        if (want) { /* no tapping while bushes still have to change places */
            CHECK(mg_hide_tap(h, mg_hide_kuboli_place(h)) == MG_HIDE_INVALID);
        }
        int n = 0;
        while (mg_hide_swap_done(h)) {
            n++;
        }
        CHECK(n == want);
        *swaps_seen += n;
        const uint8_t place = mg_hide_kuboli_place(h);
        const uint8_t tap = hit ? place : (uint8_t)((place + 1) % MG_HIDE_BUSHES);
        CHECK(mg_hide_tap(h, tap) == (hit ? MG_HIDE_HIT : MG_HIDE_MISS));
        CHECK(mg_hide_tap(h, place) == MG_HIDE_INVALID); /* once per round */
        mg_hide_next(h);
    }
    CHECK(mg_hide_done(h));
    CHECK(!mg_hide_next(h));
    CHECK(mg_hide_tap(h, 0) == MG_HIDE_INVALID);
}

static void test_hide_rounds(void)
{
    mg_hide_t h;
    int swaps = 0;
    mg_hide_init(&h, 1);
    play(&h, true, &swaps);
    CHECK(h.hits == MG_HIDE_ROUNDS);
    CHECK(swaps == 4);
    mg_hide_init(&h, 2);
    swaps = 0;
    play(&h, false, &swaps);
    CHECK(h.hits == 0);
}

/* Kuboli is followed through every swap: the bushes are a permutation, and Kuboli's place is
 * where its bush stands */
static void test_hide_tracks_through_swaps(void)
{
    for (uint32_t seed = 1; seed <= 500; seed++) {
        mg_hide_t h;
        mg_hide_init(&h, seed);
        while (!mg_hide_done(&h)) {
            const uint8_t bush = h.kuboli_bush;
            for (;;) {
                uint8_t before[MG_HIDE_BUSHES];
                memcpy(before, h.bush_at, sizeof(before));
                const uint8_t k = h.swaps_done, a = h.swap[k % MG_HIDE_MAX_SWAPS][0],
                              b = h.swap[k % MG_HIDE_MAX_SWAPS][1];
                if (!mg_hide_swap_done(&h)) {
                    break;
                }
                /* the two places really changed bushes, the third stayed */
                CHECK(h.bush_at[a] == before[b] && h.bush_at[b] == before[a]);
                CHECK(h.bush_at[3 - a - b] == before[3 - a - b]);
                bool seen[MG_HIDE_BUSHES] = {false, false, false};
                for (int p = 0; p < MG_HIDE_BUSHES; p++) {
                    CHECK(h.bush_at[p] < MG_HIDE_BUSHES && !seen[h.bush_at[p]]);
                    seen[h.bush_at[p] % MG_HIDE_BUSHES] = true;
                }
                CHECK(h.bush_at[mg_hide_kuboli_place(&h)] == bush);
            }
            for (int s = 0; s < h.swaps; s++) {
                CHECK(h.swap[s][0] < 3 && h.swap[s][1] < 3 && h.swap[s][0] != h.swap[s][1]);
            }
            CHECK(mg_hide_tap(&h, mg_hide_kuboli_place(&h)) == MG_HIDE_HIT);
            mg_hide_next(&h);
        }
    }
}

/* the same seed plays the same game; Kuboli uses every bush, not always the same */
static void test_hide_seed_and_spread(void)
{
    mg_hide_t a, b;
    mg_hide_init(&a, 77);
    mg_hide_init(&b, 77);
    CHECK(memcmp(&a, &b, sizeof(a)) == 0);
    int count[MG_HIDE_BUSHES] = {0, 0, 0};
    for (uint32_t seed = 1; seed <= 300; seed++) {
        mg_hide_t h;
        mg_hide_init(&h, seed);
        count[mg_hide_kuboli_place(&h)]++;
    }
    for (int p = 0; p < MG_HIDE_BUSHES; p++) {
        CHECK(count[p] > 60); /* roughly a third each */
    }
    mg_hide_init(&a, 0); /* seed 0 must not get stuck */
    CHECK(a.kuboli_bush < MG_HIDE_BUSHES);
    CHECK(mg_hide_tap(&a, 3) == MG_HIDE_INVALID);
}

/* ---- throwing the ball ---------------------------------------------------------------------- */

static bool in_field(const mg_ball_t *b)
{
    const int32_t x = mg_ball_px(b->x), y = mg_ball_px(b->y);
    return x >= MG_BALL_X1 + MG_BALL_R && x <= MG_BALL_X2 - MG_BALL_R &&
           y >= MG_BALL_Y1 + MG_BALL_R && y <= MG_BALL_Y2 - MG_BALL_R;
}

/* runs until the ball is home again (or limit ms); returns the time it took */
static uint32_t until_home(mg_ball_t *b, uint32_t limit, bool *left_field, int *catches)
{
    uint32_t t = 0;
    do {
        mg_ball_step(b, 20);
        t += 20;
        *left_field |= !in_field(b);
        *catches += b->caught;
    } while (b->phase != MG_BALL_READY && b->phase != MG_BALL_DONE && t < limit);
    return t;
}

/* five throws in all directions, hard and soft: the ball stays in the field, every throw is
 * caught once and brought home within 12 s, then the game is done */
static void test_ball_game(void)
{
    static const int32_t k_v[][2] = {
        {0, -1500}, {1600, -900}, {-1600, 300}, {900, 1200}, {-40, -60}};
    for (uint32_t seed = 1; seed <= 50; seed++) {
        mg_ball_t b;
        mg_ball_init(&b, seed);
        CHECK(b.phase == MG_BALL_READY && b.throws == 0 && in_field(&b));
        for (int i = 0; i < MG_BALL_THROWS; i++) {
            const int k = (int)((seed + (uint32_t)i) % 5);
            CHECK(mg_ball_throw(&b, MG_BALL_HOME_X, MG_BALL_HOME_Y, k_v[k][0], k_v[k][1]));
            CHECK(b.phase == MG_BALL_FLYING);
            CHECK(!mg_ball_throw(&b, 240, 240, 500, 500)); /* not while it flies */
            bool left = false;
            int catches = 0;
            const uint32_t t = until_home(&b, 20000, &left, &catches);
            CHECK(!left);
            CHECK(catches == 1);
            CHECK(t <= 12000);
            CHECK(b.throws == i + 1);
        }
        CHECK(mg_ball_done(&b) && b.phase == MG_BALL_DONE);
        CHECK(!mg_ball_throw(&b, 240, 240, 500, 500));
    }
}

/* a throw without movement is no throw; a throw from outside the field starts inside it; a
 * crazy speed is capped */
static void test_ball_odd_throws(void)
{
    mg_ball_t b;
    mg_ball_init(&b, 3);
    CHECK(!mg_ball_throw(&b, 240, 300, 0, 0) && b.phase == MG_BALL_READY);
    CHECK(mg_ball_throw(&b, -50, 900, 100000, -100000));
    CHECK(in_field(&b));
    CHECK(b.vx <= 1600 * 16 && b.vy >= -1600 * 16 && b.vx > 0 && b.vy < 0);
    bool left = false;
    int catches = 0;
    until_home(&b, 20000, &left, &catches);
    CHECK(!left && catches == 1 && b.throws == 1);
}

/* left alone at home for 15 s, Kuboli nudges the ball itself: a hint ("come and play"), it
 * brings it back but it is no throw (user, 2026-10-22) */
static void test_ball_idle_nudge(void)
{
    mg_ball_t b;
    mg_ball_init(&b, 9);
    for (uint32_t t = 0; t < MG_BALL_IDLE_MS - 100; t += 100) {
        mg_ball_step(&b, 100);
    }
    CHECK(b.phase == MG_BALL_READY);
    mg_ball_step(&b, 200);
    CHECK(b.phase != MG_BALL_READY && b.nudged); /* Kuboli is on its way to push it */
    bool left = false;
    int catches = 0;
    until_home(&b, 20000, &left, &catches);
    CHECK(!left && catches == 1 && b.throws == 0 && b.phase == MG_BALL_READY);
    CHECK(mg_ball_throw(&b, 240, 300, 0, -900)); /* the child's own throw counts */
    until_home(&b, 20000, &left, &catches);
    CHECK(b.throws == 1);
    /* the same seed nudges the same way */
    mg_ball_t c, d;
    mg_ball_init(&c, 4);
    mg_ball_init(&d, 4);
    mg_ball_step(&c, MG_BALL_IDLE_MS + 20);
    mg_ball_step(&d, MG_BALL_IDLE_MS + 20);
    CHECK(c.vx == d.vx && c.vy == d.vy);
}

/* long steps (a slow frame on the board) must not let the ball tunnel through an edge */
static void test_ball_big_steps(void)
{
    mg_ball_t b;
    mg_ball_init(&b, 5);
    CHECK(mg_ball_throw(&b, 240, 300, 1600, -1600));
    for (int i = 0; i < 40 && b.phase == MG_BALL_FLYING; i++) {
        mg_ball_step(&b, 250);
        CHECK(in_field(&b));
    }
}

/* the ball really bounces: thrown hard to the right, it comes back leftwards, a bit slower */
static void test_ball_bounces(void)
{
    mg_ball_t b;
    mg_ball_init(&b, 6);
    CHECK(mg_ball_throw(&b, 380, 200, 1200, 0));
    int32_t before = b.vx;
    bool turned = false;
    for (int i = 0; i < 30 && !turned; i++) {
        before = b.vx;
        mg_ball_step(&b, 10);
        turned = b.vx < 0;
    }
    CHECK(turned);
    CHECK(-b.vx < before && -b.vx > before / 2);
    CHECK(mg_ball_px(b.x) <= MG_BALL_X2 - MG_BALL_R);
}

/* ---- catching hearts --------------------------------------------------------------------- */

/* plays a game: the finger swipes Kuboli under the lowest heart (perfect), or nothing */
static void catch_play(mg_catch_t *c, bool perfect, bool *left_field)
{
    uint32_t t = 0;
    if (perfect) {
        mg_catch_press(c); /* the finger stays down and swipes to and fro */
    }
    while (!c->done && t < 40000) {
        if (perfect && c->drag == 0) {
            int32_t best = -1, best_y = -1;
            for (int i = 0; i < MG_CATCH_HEARTS; i++) {
                if (c->heart[i].on && c->heart[i].y > best_y) {
                    best_y = c->heart[i].y;
                    best = i;
                }
            }
            if (best >= 0) {
                mg_catch_drag(c, (c->heart[best].x - c->kx) / 16);
            }
        }
        const int32_t before = c->kx;
        mg_catch_step(c, 20);
        t += 20;
        const int32_t kx = c->kx / 16;
        *left_field |= kx < MG_CATCH_KX1 || kx > MG_CATCH_KX2;
        *left_field |= ABS(c->kx - before) / 16 > 1200 * 20 / 1000 + 1; /* no jump */
        for (int i = 0; i < MG_CATCH_HEARTS; i++) {
            const int32_t hx = c->heart[i].x / 16;
            *left_field |= c->heart[i].on && (hx < MG_CATCH_X1 || hx > MG_CATCH_X2);
        }
    }
}

/* a perfect player catches every heart; the game ends after 30 s with about 12 hearts */
static void test_catch_perfect(void)
{
    for (uint32_t seed = 1; seed <= 30; seed++) {
        mg_catch_t c;
        mg_catch_init(&c, seed);
        bool left = false;
        catch_play(&c, true, &left);
        CHECK(c.done && !left);
        CHECK(c.elapsed_ms >= MG_CATCH_MS && c.elapsed_ms <= MG_CATCH_MS + 3000);
        CHECK(c.spawned >= 11 && c.spawned <= 13);
        CHECK(c.caught == c.spawned && c.missed == 0);
    }
}

/* nobody plays: Kuboli stays in the middle, only hearts falling right onto it are caught; every
 * heart is either caught or missed */
static void test_catch_idle(void)
{
    mg_catch_t c;
    mg_catch_init(&c, 7);
    bool left = false;
    catch_play(&c, false, &left);
    CHECK(c.done && !left);
    CHECK(c.caught + c.missed == c.spawned);
    CHECK(c.caught < c.spawned);
}

/* tilting: right side down, Kuboli slides right until the edge, and stays inside */
static void test_catch_tilt(void)
{
    mg_catch_t c;
    mg_catch_init(&c, 3);
    const int32_t start = c.kx;
    mg_catch_tilt(&c, 600);
    mg_catch_step(&c, 300);
    CHECK(c.kx > start);
    mg_catch_tilt(&c, 2000); /* hard: no flying out */
    for (int i = 0; i < 100; i++) {
        mg_catch_step(&c, 20);
    }
    CHECK(c.kx / 16 == MG_CATCH_KX2);
    mg_catch_tilt(&c, -1500);
    for (int i = 0; i < 200; i++) {
        mg_catch_step(&c, 20);
    }
    CHECK(c.kx / 16 == MG_CATCH_KX1);
    mg_catch_tilt(&c, 60); /* almost level: Kuboli keeps still */
    const int32_t still = c.kx;
    mg_catch_step(&c, 500);
    CHECK(c.kx == still);
}

/* a swipe anywhere moves Kuboli by the finger's way sideways (user, 2026-10-23: the finger
 * covered Kuboli), quickly but without a jump; past the edge nothing is kept for later */
static void test_catch_swipe(void)
{
    mg_catch_t c;
    mg_catch_init(&c, 4);
    CHECK(c.kx / 16 == 240);
    mg_catch_press(&c);
    mg_catch_drag(&c, 60);
    mg_catch_drag(&c, 40); /* one swipe in two reports */
    int32_t last = c.kx;
    for (int i = 0; i < 5; i++) { /* 100 ms */
        mg_catch_step(&c, 20);
        CHECK(ABS(c.kx - last) / 16 <= 1200 * 20 / 1000 + 1);
        last = c.kx;
    }
    CHECK(c.kx / 16 == 340);
    mg_catch_drag(&c, 1000); /* far beyond the edge */
    for (int i = 0; i < 5; i++) {
        mg_catch_step(&c, 20);
    }
    CHECK(c.kx / 16 == MG_CATCH_KX2);
    mg_catch_drag(&c, -50); /* back at once: nothing left over from beyond the edge */
    for (int i = 0; i < 10; i++) {
        mg_catch_step(&c, 20);
    }
    CHECK(c.kx / 16 == MG_CATCH_KX2 - 50);
    mg_catch_release(&c, -1); /* lifted after a swipe: Kuboli stays */
    mg_catch_step(&c, 500);
    CHECK(c.kx / 16 == MG_CATCH_KX2 - 50);
}

/* a tap without a swipe: Kuboli runs there; a new touch stops it */
static void test_catch_tap(void)
{
    mg_catch_t c;
    mg_catch_init(&c, 6);
    mg_catch_press(&c);
    mg_catch_release(&c, 100);
    mg_catch_step(&c, 100);
    CHECK(c.kx / 16 < 240 && c.kx / 16 > 100); /* on its way, no jump */
    mg_catch_step(&c, 300);
    CHECK(c.kx / 16 == 100 || c.kx / 16 == MG_CATCH_KX1);
    CHECK(c.kx / 16 >= MG_CATCH_KX1);
    mg_catch_press(&c);
    mg_catch_release(&c, 470); /* beyond Kuboli's way: to the edge */
    mg_catch_step(&c, 200);
    mg_catch_press(&c); /* touched again on the way: it stops */
    const int32_t stopped = c.kx;
    mg_catch_step(&c, 300);
    CHECK(c.kx == stopped && c.kx / 16 < MG_CATCH_KX2);
    mg_catch_release(&c, 470);
    mg_catch_step(&c, 1000);
    CHECK(c.kx / 16 == MG_CATCH_KX2);
}

/* the finger wins over the tilt while it touches, also when it holds still; the same seed drops
 * the same hearts */
static void test_catch_finger_and_seed(void)
{
    mg_catch_t c;
    mg_catch_init(&c, 5);
    mg_catch_tilt(&c, -1500);
    mg_catch_press(&c);
    mg_catch_step(&c, 1000);
    CHECK(c.kx / 16 == 240);
    mg_catch_drag(&c, 80);
    mg_catch_step(&c, 1000);
    CHECK(c.kx / 16 == 320);
    mg_catch_release(&c, -1); /* let go: the tilt again */
    mg_catch_step(&c, 2000);
    CHECK(c.kx / 16 == MG_CATCH_KX1);
    mg_catch_t a, b;
    mg_catch_init(&a, 11);
    mg_catch_init(&b, 11);
    for (int i = 0; i < 300; i++) {
        mg_catch_step(&a, 20);
        mg_catch_step(&b, 20);
    }
    CHECK(memcmp(&a, &b, sizeof(a)) == 0);
}

/* a heart is caught when it reaches Kuboli's head, not before and not inside its body */
static void test_catch_at_head(void)
{
    for (uint32_t seed = 1; seed <= 10; seed++) {
        mg_catch_t c;
        mg_catch_init(&c, seed);
        int checked = 0;
        mg_catch_press(&c);
        while (!c.done) {
            int32_t y[MG_CATCH_HEARTS];
            int32_t best = -1, best_y = -1;
            for (int i = 0; i < MG_CATCH_HEARTS; i++) {
                y[i] = c.heart[i].on ? c.heart[i].y / 16 : -1;
                if (c.heart[i].on && c.heart[i].y > best_y) {
                    best_y = c.heart[i].y;
                    best = i;
                }
            }
            if (best >= 0 && c.drag == 0) {
                mg_catch_drag(&c, (c.heart[best].x - c.kx) / 16);
            }
            const uint8_t before = c.caught;
            mg_catch_step(&c, 20);
            for (int i = 0; c.caught > before && i < MG_CATCH_HEARTS; i++) {
                if (y[i] >= 0 && !c.heart[i].on) { /* this one was caught: just at the head */
                    CHECK(y[i] < MG_CATCH_KUBOLI_Y - MG_CATCH_KUBOLI_R &&
                          y[i] >= MG_CATCH_KUBOLI_Y - MG_CATCH_KUBOLI_R - 4);
                    checked++;
                }
            }
        }
        CHECK(checked >= 11);
    }
}

/* from the side (user, 2026-10-23): a heart beside Kuboli can still be caught while it falls
 * past its body, down to its lower edge, when Kuboli moves under it late; below that it is gone */
static void test_catch_side(void)
{
    static const int32_t k_at[3] = {
        MG_CATCH_KUBOLI_Y - MG_CATCH_KUBOLI_R + 4, /* at its head */
        MG_CATCH_KUBOLI_Y + MG_CATCH_KUBOLI_R - 8, /* nearly past its body: still */
        MG_CATCH_KUBOLI_Y + MG_CATCH_KUBOLI_R + 6, /* past it: no more */
    };
    for (int k = 0; k < 3; k++) {
        mg_catch_t c;
        mg_catch_init(&c, 2);
        mg_catch_step(&c, 1000); /* the first heart appears */
        int h = 0;
        while (h < MG_CATCH_HEARTS && !c.heart[h].on) {
            h++;
        }
        CHECK(h < MG_CATCH_HEARTS);
        h %= MG_CATCH_HEARTS;
        const int32_t hx = c.heart[h].x / 16;
        /* Kuboli waits well beside the heart */
        mg_catch_press(&c);
        mg_catch_drag(&c, hx + (hx > 240 ? -140 : 140) - c.kx / 16);
        for (int i = 0; i < 1000 && c.heart[h].on && c.heart[h].y / 16 < k_at[k]; i++) {
            mg_catch_step(&c, 10);
        }
        CHECK(c.heart[h].on && c.caught == 0);
        mg_catch_drag(&c, hx - c.kx / 16); /* now under it, from the side */
        for (int i = 0; i < 300 && c.caught + c.missed == 0; i++) {
            mg_catch_step(&c, 10);
        }
        CHECK(k < 2 ? c.caught == 1 : c.missed == 1 && c.caught == 0);
    }
}

/* the layout: every heart can be reached, and Kuboli with its ears stays on the screen */
static void test_catch_layout(void)
{
    CHECK(MG_CATCH_KX1 - MG_CATCH_REACH < MG_CATCH_X1);
    CHECK(MG_CATCH_KX2 + MG_CATCH_REACH > MG_CATCH_X2);
    CHECK(MG_CATCH_KX1 - MG_CATCH_KUBOLI_R * 3 / 2 >= 0); /* the figure is 1.5 bodies wide */
    CHECK(MG_CATCH_KX2 + MG_CATCH_KUBOLI_R * 3 / 2 <= 480);
    CHECK(MG_CATCH_REACH >= MG_CATCH_KUBOLI_R); /* a heart on Kuboli's shoulder counts */
}

/* the reach: a heart just inside it beside Kuboli's centre is caught, one just outside falls
 * past */
static void test_catch_reach(void)
{
    for (int k = 0; k < 2; k++) {
        const int32_t off = k ? MG_CATCH_REACH + 8 : MG_CATCH_REACH - 4;
        mg_catch_t c;
        mg_catch_init(&c, 2);
        mg_catch_step(&c, 1000); /* the first heart appears */
        int h = 0;
        while (h < MG_CATCH_HEARTS && !c.heart[h].on) {
            h++;
        }
        CHECK(h < MG_CATCH_HEARTS);
        const int32_t hx = c.heart[h % MG_CATCH_HEARTS].x / 16;
        mg_catch_press(&c);
        mg_catch_drag(&c, hx + (hx > 240 ? -off : off) - c.kx / 16);
        mg_catch_release(&c, -1);
        for (int i = 0; i < 250 && c.caught + c.missed == 0; i++) {
            mg_catch_step(&c, 20);
        }
        CHECK(k == 0 ? c.caught == 1 : c.missed == 1);
    }
}

/* a soft throw far away from Kuboli: the ball lies still before Kuboli gets there; it walks
 * over, catches it and brings it home */
static void test_ball_lies_still(void)
{
    mg_ball_t b;
    mg_ball_init(&b, 8);
    CHECK(mg_ball_throw(&b, 60, 90, 40, 0));
    for (int i = 0; i < 100 && b.phase == MG_BALL_FLYING; i++) {
        mg_ball_step(&b, 20);
    }
    CHECK(b.phase == MG_BALL_FETCHING && b.vx == 0 && b.vy == 0);
    bool left = false;
    int catches = 0;
    until_home(&b, 20000, &left, &catches);
    CHECK(!left && catches == 1 && b.throws == 1);
}

/* Nothing jumps (user, 2026-10-23: the nudge looked unclean): in every 20 ms step the ball moves
 * at most as far as its speed allows (also when caught and carried home), Kuboli at most as far
 * as it runs. Whole games with Kuboli's own nudges in between. */
static void test_ball_no_jumps(void)
{
    const int32_t max_ball = 1600 * 20 / 1000 + 2, max_kub = 280 * 20 / 1000 + 2; /* px */
    for (uint32_t seed = 1; seed <= 40; seed++) {
        mg_ball_t b;
        mg_ball_init(&b, seed);
        int nudges = 0;
        for (int t = 0; t < 120000 / 20 && !mg_ball_done(&b); t++) {
            if (b.phase == MG_BALL_READY && b.idle_ms > 5000 && t % 3 == 0 && nudges >= 1) {
                mg_ball_throw(&b, mg_ball_px(b.x), mg_ball_px(b.y),
                              (int32_t)(seed * 37 % 900) - 450, -700);
            }
            const int32_t bx = mg_ball_px(b.x), by = mg_ball_px(b.y);
            const int32_t kx = mg_ball_px(b.kx), ky = mg_ball_px(b.ky);
            const mg_ball_phase_t was = b.phase;
            mg_ball_step(&b, 20);
            nudges += was == MG_BALL_READY && b.phase != MG_BALL_READY && b.nudged;
            const int32_t db = max_abs(mg_ball_px(b.x) - bx, mg_ball_px(b.y) - by);
            const int32_t dk = max_abs(mg_ball_px(b.kx) - kx, mg_ball_px(b.ky) - ky);
            CHECK(db <= max_ball);
            CHECK(dk <= max_kub);
        }
        CHECK(nudges >= 1);
    }
}

/* the nudge: Kuboli first walks to the ball, then pushes it away from itself */
static void test_ball_nudge_by_kuboli(void)
{
    mg_ball_t b;
    mg_ball_init(&b, 12);
    mg_ball_step(&b, MG_BALL_IDLE_MS + 20);
    CHECK(b.nudged && b.vx == 0 && b.vy == 0); /* it does not roll off by itself */
    int32_t dist = 0;
    for (int i = 0; i < 200 && b.vx == 0 && b.vy == 0; i++) {
        mg_ball_step(&b, 20);
        const int32_t dx = mg_ball_px(b.x - b.kx), dy = mg_ball_px(b.y - b.ky);
        dist = dx * dx + dy * dy;
    }
    CHECK(b.vx != 0 || b.vy != 0);
    CHECK(dist <= (MG_BALL_R + 40) * (MG_BALL_R + 40)); /* Kuboli was at the ball */
    /* away from Kuboli: the velocity points from Kuboli to the ball */
    CHECK((int64_t)b.vx * (b.x - b.kx) + (int64_t)b.vy * (b.y - b.ky) > 0);
}

/* Kuboli runs after the ball but never into it; its own push rolls out before it fetches it */
static void test_ball_no_overlap(void)
{
    for (uint32_t seed = 1; seed <= 30; seed++) {
        mg_ball_t b;
        mg_ball_init(&b, seed);
        bool rolled_out = false;
        for (int i = 0; i < 3000 && b.throws < 2; i++) {
            if (b.phase == MG_BALL_READY && i > 1000) {
                mg_ball_throw(&b, mg_ball_px(b.x), mg_ball_px(b.y),
                              (int32_t)(seed * 53 % 600) - 300, -500);
            }
            const mg_ball_phase_t was = b.phase;
            const bool nudged = b.nudged;
            const int32_t v = max_abs(mg_ball_px(b.vx), mg_ball_px(b.vy));
            mg_ball_step(&b, 20);
            if (was == MG_BALL_FLYING || was == MG_BALL_FETCHING) {
                /* touching is 60 px; rounding and Kuboli's step leave a little */
                const int32_t dx = mg_ball_px(b.x - b.kx), dy = mg_ball_px(b.y - b.ky);
                CHECK(dx * dx + dy * dy >= (MG_BALL_R + 24) * (MG_BALL_R + 24));
            }
            if (b.caught && nudged) {
                rolled_out = v < 40; /* it lay still, or stopped in this very step */
                CHECK(rolled_out);
            }
        }
        CHECK(rolled_out); /* the first 1000 steps (20 s) bring a nudge */
        CHECK(b.throws == 2);
    }
}

/* the nudge is a short kick (user, 2026-10-23: it looked like pushing the ball along): Kuboli
 * stays where it kicked while the ball rolls well away, and only then fetches it */
static void test_ball_kick_then_fetch(void)
{
    for (uint32_t seed = 1; seed <= 20; seed++) {
        mg_ball_t b;
        mg_ball_init(&b, seed);
        mg_ball_step(&b, MG_BALL_IDLE_MS);
        for (int i = 0; i < 100 && b.phase == MG_BALL_NUDGING; i++) {
            mg_ball_step(&b, 20);
        }
        CHECK(b.phase == MG_BALL_FLYING);
        const int32_t bx = b.x, by = b.y;
        int32_t far = 0, apart = 0;
        while (b.phase == MG_BALL_FLYING) {
            const int32_t kx = b.kx, ky = b.ky;
            const int32_t ex = mg_ball_px(b.x - b.kx), ey = mg_ball_px(b.y - b.ky);
            mg_ball_step(&b, 20);
            const int32_t dx = mg_ball_px(b.x - b.kx), dy = mg_ball_px(b.y - b.ky);
            if (ex * ex + ey * ey > (MG_BALL_R + 40) * (MG_BALL_R + 40) &&
                b.phase == MG_BALL_FLYING) {
                CHECK(b.kx == kx && b.ky == ky); /* it watches the ball roll */
            }
            const int32_t d = max_abs(mg_ball_px(b.x - bx), mg_ball_px(b.y - by));
            far = d > far ? d : far;
            const int32_t sep = max_abs(dx, dy);
            apart = sep > apart ? sep : apart;
        }
        CHECK(far >= 150);   /* rolled well away */
        CHECK(apart >= 120); /* away from Kuboli too: it did not push it along */
        CHECK(b.phase == MG_BALL_FETCHING || b.phase == MG_BALL_BRINGING);
    }
}

/* after its kick Kuboli watches, but a ball rolling back at it makes it step aside */
static void test_ball_kick_rolls_back(void)
{
    mg_ball_t b;
    mg_ball_init(&b, 1);
    b.phase = MG_BALL_FLYING;
    b.nudged = true;
    b.flight_ms = 1000;
    b.x = 200 * 16;
    b.y = b.ky = 300 * 16;
    b.kx = 300 * 16;
    b.vx = 250 * 16; /* back towards Kuboli, gently */
    b.vy = 0;
    for (int i = 0; i < 200 && b.phase == MG_BALL_FLYING; i++) {
        mg_ball_step(&b, 20);
        CHECK(mg_ball_px(b.kx - b.x) >= MG_BALL_R + 20);
    }
    CHECK(b.kx > 300 * 16); /* it stepped back */
}

/* ---- the marble maze (user, 2026-11-08) ---------------------------------------------------- */

static int maze_fx(const mg_maze_t *m, int32_t v, int32_t origin)
{
    return (int)((v / 16 - origin) / mg_maze_cell(m));
}

/* number of fields reachable from the start, and the open passages */
static int maze_reach(const mg_maze_t *m, int *passages)
{
    bool seen[MG_MAZE_MAX][MG_MAZE_MAX] = {{false}};
    int qx[MG_MAZE_MAX * MG_MAZE_MAX], qy[MG_MAZE_MAX * MG_MAZE_MAX], h = 0, t = 0;
    static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    seen[0][0] = true;
    qx[t] = 0, qy[t++] = 0;
    while (h < t) {
        const int x = qx[h], y = qy[h++];
        for (int i = 0; i < 4; i++) {
            const int a = x + d[i][0], b = y + d[i][1];
            if (a >= 0 && b >= 0 && a < m->n && b < m->n && !seen[b][a] &&
                mg_maze_open(m, x, y, d[i][0], d[i][1])) {
                seen[b][a] = true;
                qx[t] = a, qy[t++] = b;
            }
        }
    }
    *passages = 0;
    for (int y = 0; y < m->n; y++) {
        for (int x = 0; x < m->n; x++) {
            *passages += mg_maze_open(m, x, y, 1, 0) + mg_maze_open(m, x, y, 0, 1);
            CHECK(!mg_maze_open(m, x, y, x == m->n - 1 ? 1 : 0, y == m->n - 1 ? 1 : 0) ||
                  (x < m->n - 1 && y < m->n - 1)); /* never out of the maze */
        }
    }
    return t;
}

/* every maze, for many seeds and all sizes, is perfect: all fields reachable, no loops */
static void test_maze_perfect(void)
{
    for (uint32_t seed = 1; seed <= 300; seed++) {
        mg_maze_t m;
        mg_maze_init(&m, seed);
        for (int r = 0; r < MG_MAZE_ROUNDS; r++) {
            CHECK(m.round == r && m.n == 4 + r);
            int passages = 0;
            CHECK(maze_reach(&m, &passages) == m.n * m.n);
            CHECK(passages == m.n * m.n - 1); /* a tree: exactly one way between two fields */
            CHECK(!mg_maze_open(&m, 0, 0, -1, 0) && !mg_maze_open(&m, 0, 0, 0, -1));
            /* hearts: 1, 2, 3, on different fields, not on the start or the goal */
            CHECK(m.hearts == r + 1 && mg_maze_hearts_left(&m) == r + 1);
            for (int i = 0; i < m.hearts; i++) {
                CHECK(m.heart_x[i] < m.n && m.heart_y[i] < m.n);
                CHECK(!(m.heart_x[i] == 0 && m.heart_y[i] == 0));
                CHECK(!(m.heart_x[i] == m.n - 1 && m.heart_y[i] == m.n - 1));
                for (int j = 0; j < i; j++) {
                    CHECK(m.heart_x[i] != m.heart_x[j] || m.heart_y[i] != m.heart_y[j]);
                }
            }
            /* Kuboli on the start field, still */
            CHECK(maze_fx(&m, m.x, MG_MAZE_X1) == 0 && maze_fx(&m, m.y, MG_MAZE_Y1) == 0);
            CHECK(m.vx == 0 && m.vy == 0 && !m.round_won);
            m.round_won = true;
            CHECK(mg_maze_next(&m) == (r < MG_MAZE_ROUNDS - 1));
        }
        CHECK(mg_maze_done(&m));
    }
}

/* the same seed gives the same mazes, other seeds others */
static void test_maze_seed(void)
{
    mg_maze_t a, b, c;
    mg_maze_init(&a, 7);
    mg_maze_init(&b, 7);
    CHECK(memcmp(a.open_r, b.open_r, sizeof(a.open_r)) == 0 &&
          memcmp(a.open_d, b.open_d, sizeof(a.open_d)) == 0 && a.heart_x[0] == b.heart_x[0] &&
          a.heart_y[0] == b.heart_y[0]);
    int differ = 0;
    for (uint32_t seed = 8; seed < 40; seed++) {
        mg_maze_init(&c, seed);
        differ += memcmp(a.open_r, c.open_r, sizeof(a.open_r)) != 0 ||
                  memcmp(a.open_d, c.open_d, sizeof(a.open_d)) != 0;
    }
    CHECK(differ >= 28);
}

/* wild tilting for a long time: Kuboli only ever moves to a neighbouring field through an open
 * passage, and never leaves the maze */
static void test_maze_walls(void)
{
    for (uint32_t seed = 1; seed <= 20; seed++) {
        mg_maze_t m;
        mg_maze_init(&m, seed);
        uint32_t r = seed * 2654435761u;
        int fx = 0, fy = 0, moves = 0;
        for (int t = 0; t < 60000; t += 20) {
            if (t % 300 == 0) {
                r = r * 1103515245u + 12345u;
                mg_maze_tilt(&m, (int32_t)(r >> 16) % 2001 - 1000, (int32_t)(r >> 4) % 2001 - 1000);
            }
            mg_maze_step(&m, 20);
            m.heart_on = 0x7; /* keep it rolling: the goal stays locked */
            const int nx = maze_fx(&m, m.x, MG_MAZE_X1), ny = maze_fx(&m, m.y, MG_MAZE_Y1);
            CHECK(m.x / 16 >= MG_MAZE_X1 && m.y / 16 >= MG_MAZE_Y1);
            CHECK(m.x / 16 < MG_MAZE_X1 + MG_MAZE_SIZE && m.y / 16 < MG_MAZE_Y1 + MG_MAZE_SIZE);
            if (nx != fx || ny != fy) {
                CHECK(ABS(nx - fx) + ABS(ny - fy) == 1);
                CHECK(mg_maze_open(&m, fx, fy, nx - fx, ny - fy));
                moves++;
            }
            fx = nx, fy = ny;
        }
        CHECK(moves > 0); /* it does roll */
    }
}

/* hearts are collected on their field; the goal opens only when none are left */
static void test_maze_hearts_and_goal(void)
{
    mg_maze_t m;
    mg_maze_init(&m, 3);
    mg_maze_next(&m); /* not won: stays in round 1 */
    CHECK(m.round == 0);
    const int32_t cell = mg_maze_cell(&m);
    m.x = (MG_MAZE_X1 + m.heart_x[0] * cell + cell / 2) * 16;
    m.y = (MG_MAZE_Y1 + m.heart_y[0] * cell + cell / 2) * 16;
    mg_maze_step(&m, 20);
    CHECK(mg_maze_hearts_left(&m) == 0 && m.collected_now == 1);
    mg_maze_step(&m, 20);
    CHECK(m.collected_now == 0);
    m.heart_on = 1; /* a heart left: the goal stays shut */
    m.x = m.y = 0;
    m.x = (MG_MAZE_X1 + (m.n - 1) * cell + cell / 2) * 16;
    m.y = (MG_MAZE_Y1 + (m.n - 1) * cell + cell / 2) * 16;
    mg_maze_step(&m, 20);
    CHECK(!m.round_won);
    m.heart_on = 0;
    mg_maze_step(&m, 20);
    CHECK(m.round_won);
}

/* a test child that only tilts: along the shortest way to the next heart, then the goal; every
 * round is done in reasonable time, so the game can be played by tilting alone */
static void test_maze_solvable(void)
{
    for (uint32_t seed = 1; seed <= 30; seed++) {
        mg_maze_t m;
        mg_maze_init(&m, seed);
        for (int round = 0; round < MG_MAZE_ROUNDS; round++) {
            int t = 0;
            for (; t < 90000 && !m.round_won; t += 20) {
                const int32_t cell = mg_maze_cell(&m);
                const int fx = maze_fx(&m, m.x, MG_MAZE_X1), fy = maze_fx(&m, m.y, MG_MAZE_Y1);
                /* target: the nearest heart left, else the goal */
                int tx = m.n - 1, ty = m.n - 1;
                for (int i = 0; i < m.hearts; i++) {
                    if (m.heart_on & (1u << i)) {
                        tx = m.heart_x[i], ty = m.heart_y[i];
                        break;
                    }
                }
                /* the first step of the shortest way (breadth-first search from the target) */
                int dist[MG_MAZE_MAX][MG_MAZE_MAX];
                for (int y = 0; y < m.n; y++) {
                    for (int x = 0; x < m.n; x++) {
                        dist[y][x] = -1;
                    }
                }
                int qx[36], qy[36], h = 0, e = 0;
                static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                dist[ty][tx] = 0;
                qx[e] = tx, qy[e++] = ty;
                while (h < e) {
                    const int x = qx[h], y = qy[h++];
                    for (int i = 0; i < 4; i++) {
                        const int a = x + d[i][0], b = y + d[i][1];
                        if (a >= 0 && b >= 0 && a < m.n && b < m.n && dist[b][a] < 0 &&
                            mg_maze_open(&m, x, y, d[i][0], d[i][1])) {
                            dist[b][a] = dist[y][x] + 1;
                            qx[e] = a, qy[e++] = b;
                        }
                    }
                }
                int nx = fx, ny = fy;
                for (int i = 0; i < 4; i++) {
                    const int a = fx + d[i][0], b = fy + d[i][1];
                    if (a >= 0 && b >= 0 && a < m.n && b < m.n &&
                        mg_maze_open(&m, fx, fy, d[i][0], d[i][1]) &&
                        dist[b][a] == dist[fy][fx] - 1) {
                        nx = a, ny = b;
                    }
                }
                const int32_t cx = (MG_MAZE_X1 + nx * cell + cell / 2) * 16;
                const int32_t cy = (MG_MAZE_Y1 + ny * cell + cell / 2) * 16;
                /* about half a g for one field away, at most 0.7 g (some 45 degrees) */
                int32_t ax = (cx - m.x) / 2, ay = (cy - m.y) / 2;
                ax = ax > 700 ? 700 : ax < -700 ? -700 : ax;
                ay = ay > 700 ? 700 : ay < -700 ? -700 : ay;
                mg_maze_tilt(&m, ax, ay);
                mg_maze_step(&m, 20);
            }
            CHECK(m.round_won);
            CHECK(t < 60000); /* within a minute per round */
            mg_maze_next(&m);
        }
        CHECK(mg_maze_done(&m));
    }
}

/* ---- memory (user, 2026-11-08) ------------------------------------------------------------ */

static int mem_cards(const mg_memory_t *m)
{
    return m->pairs * 2;
}

/* the partner of card i (same motif) */
static int mem_partner(const mg_memory_t *m, int i)
{
    for (int j = 0; j < mem_cards(m); j++) {
        if (j != i && m->motif[j] == m->motif[i]) {
            return j;
        }
    }
    return -1;
}

/* each round: 3, 4, 6 pairs in 3x2, 4x2, 4x3; every motif twice or not at all; all face down;
 * whoever knows the pairs finds them all without a mistake */
static void test_memory_rounds(void)
{
    static const uint8_t k_pairs[MG_MEMORY_ROUNDS] = {3, 4, 6};
    static const uint8_t k_cols[MG_MEMORY_ROUNDS] = {3, 4, 4};
    for (uint32_t seed = 1; seed <= 200; seed++) {
        mg_memory_t m;
        mg_memory_init(&m, seed);
        for (int r = 0; r < MG_MEMORY_ROUNDS; r++) {
            CHECK(m.round == r && !mg_memory_done(&m));
            CHECK(m.pairs == k_pairs[r] && m.cols == k_cols[r] && m.cols * m.rows == mem_cards(&m));
            int count[MG_MEMORY_MOTIFS] = {0};
            for (int i = 0; i < mem_cards(&m); i++) {
                CHECK(m.motif[i] < MG_MEMORY_MOTIFS && m.card[i] == MG_CARD_DOWN);
                count[m.motif[i]]++;
            }
            int used = 0;
            for (int k = 0; k < MG_MEMORY_MOTIFS; k++) {
                CHECK(count[k] == 0 || count[k] == 2);
                used += count[k] == 2;
            }
            CHECK(used == m.pairs);
            for (int i = 0; i < mem_cards(&m); i++) {
                if (m.card[i] != MG_CARD_DOWN) {
                    continue;
                }
                const int j = mem_partner(&m, i);
                CHECK(mg_memory_tap(&m, i) == MG_MEMORY_FIRST);
                CHECK(mg_memory_tap(&m, j) == MG_MEMORY_MATCH);
                CHECK(m.card[i] == MG_CARD_MATCHED && m.card[j] == MG_CARD_MATCHED);
            }
            CHECK(m.round_won && m.found == m.pairs);
            CHECK(mg_memory_next(&m) == (r < MG_MEMORY_ROUNDS - 1));
        }
        CHECK(mg_memory_done(&m));
        CHECK(mg_memory_tap(&m, 0) == MG_MEMORY_INVALID);
    }
}

/* two different cards stay open until covered; meanwhile no tap counts; then both are down */
static void test_memory_mismatch_and_invalid(void)
{
    mg_memory_t m;
    mg_memory_init(&m, 5);
    int a = 0, b = 1;
    while (m.motif[b] == m.motif[a]) {
        b++;
    }
    CHECK(mg_memory_tap(&m, -1) == MG_MEMORY_INVALID);
    CHECK(mg_memory_tap(&m, mem_cards(&m)) == MG_MEMORY_INVALID);
    CHECK(mg_memory_tap(&m, a) == MG_MEMORY_FIRST);
    CHECK(mg_memory_tap(&m, a) == MG_MEMORY_INVALID); /* the same card again */
    CHECK(mg_memory_tap(&m, b) == MG_MEMORY_MISMATCH);
    CHECK(m.card[a] == MG_CARD_OPEN && m.card[b] == MG_CARD_OPEN);
    const int c = mem_partner(&m, a);
    CHECK(mg_memory_tap(&m, c) == MG_MEMORY_INVALID); /* while the mismatch is shown */
    mg_memory_cover(&m);
    CHECK(m.card[a] == MG_CARD_DOWN && m.card[b] == MG_CARD_DOWN && m.first < 0 && m.second < 0);
    CHECK(mg_memory_tap(&m, a) == MG_MEMORY_FIRST);
    CHECK(mg_memory_tap(&m, c) == MG_MEMORY_MATCH);
    CHECK(mg_memory_tap(&m, a) == MG_MEMORY_INVALID); /* found already */
    CHECK(!mg_memory_next(&m) && m.round == 0);       /* not won yet: no next round */
}

/* the same seed deals the same, other seeds differ; every motif turns up */
static void test_memory_seed(void)
{
    mg_memory_t a, b;
    mg_memory_init(&a, 9);
    mg_memory_init(&b, 9);
    CHECK(memcmp(a.motif, b.motif, sizeof(a.motif)) == 0);
    int differ = 0, seen[MG_MEMORY_MOTIFS] = {0};
    for (uint32_t seed = 10; seed < 60; seed++) {
        mg_memory_init(&b, seed);
        differ += memcmp(a.motif, b.motif, sizeof(a.motif)) != 0;
        for (int i = 0; i < 6; i++) {
            seen[b.motif[i]]++;
        }
    }
    CHECK(differ >= 40);
    for (int k = 0; k < MG_MEMORY_MOTIFS; k++) {
        CHECK(seen[k] > 0);
    }
}

/* a child tapping at random finishes every round */
static void test_memory_random_child(void)
{
    for (uint32_t seed = 1; seed <= 50; seed++) {
        mg_memory_t m;
        mg_memory_init(&m, seed);
        uint32_t r = seed * 2654435761u;
        int taps = 0;
        while (!mg_memory_done(&m) && taps < 5000) {
            if (m.round_won) {
                mg_memory_next(&m);
                continue;
            }
            r = r * 1103515245u + 12345u;
            const mg_memory_result_t res = mg_memory_tap(&m, (int)((r >> 16) % 12));
            taps++;
            if (res == MG_MEMORY_MISMATCH) {
                mg_memory_cover(&m);
            }
        }
        CHECK(mg_memory_done(&m));
    }
}

void test_games(void)
{
    test_memory_rounds();
    test_memory_mismatch_and_invalid();
    test_memory_seed();
    test_memory_random_child();
    test_maze_perfect();
    test_maze_seed();
    test_maze_walls();
    test_maze_hearts_and_goal();
    test_maze_solvable();
    test_ball_kick_rolls_back();
    test_ball_kick_then_fetch();
    test_ball_no_overlap();
    test_ball_no_jumps();
    test_ball_nudge_by_kuboli();
    test_ball_lies_still();
    test_catch_reach();
    test_catch_perfect();
    test_catch_idle();
    test_catch_tilt();
    test_catch_finger_and_seed();
    test_catch_swipe();
    test_catch_tap();
    test_catch_layout();
    test_catch_at_head();
    test_catch_side();
    test_ball_bounces();
    test_ball_game();
    test_ball_odd_throws();
    test_ball_idle_nudge();
    test_ball_big_steps();
    test_hide_rounds();
    test_hide_tracks_through_swaps();
    test_hide_seed_and_spread();
}
