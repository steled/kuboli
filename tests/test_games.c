/* The rules of the mini games (ADR 0020), on the host. */
#include <string.h>

#include "minigame.h"
#include "test_common.h"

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

/* plays a game: every 20 ms the finger goes to the lowest heart (perfect), or nothing */
static void catch_play(mg_catch_t *c, bool perfect, bool *left_field)
{
    uint32_t t = 0;
    while (!c->done && t < 40000) {
        if (perfect) {
            int32_t best = -1, best_y = -1;
            for (int i = 0; i < MG_CATCH_HEARTS; i++) {
                if (c->heart[i].on && c->heart[i].y > best_y) {
                    best_y = c->heart[i].y;
                    best = i;
                }
            }
            mg_catch_finger(c, best >= 0 ? c->heart[best].x / 16 : -1);
        }
        mg_catch_step(c, 20);
        t += 20;
        const int32_t kx = c->kx / 16;
        *left_field |= kx < MG_CATCH_X1 || kx > MG_CATCH_X2;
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
    CHECK(c.kx / 16 == MG_CATCH_X2);
    mg_catch_tilt(&c, -1500);
    for (int i = 0; i < 200; i++) {
        mg_catch_step(&c, 20);
    }
    CHECK(c.kx / 16 == MG_CATCH_X1);
    mg_catch_tilt(&c, 60); /* almost level: Kuboli keeps still */
    const int32_t still = c.kx;
    mg_catch_step(&c, 500);
    CHECK(c.kx == still);
}

/* the finger wins over the tilt while it touches; the same seed drops the same hearts */
static void test_catch_finger_and_seed(void)
{
    mg_catch_t c;
    mg_catch_init(&c, 5);
    mg_catch_tilt(&c, -1500);
    mg_catch_finger(&c, 400);
    for (int i = 0; i < 100; i++) {
        mg_catch_step(&c, 20);
    }
    CHECK(c.kx / 16 == 400);
    mg_catch_finger(&c, 2000); /* beyond the field: to the edge */
    for (int i = 0; i < 100; i++) {
        mg_catch_step(&c, 20);
    }
    CHECK(c.kx / 16 == MG_CATCH_X2);
    mg_catch_t a, b;
    mg_catch_init(&a, 11);
    mg_catch_init(&b, 11);
    for (int i = 0; i < 300; i++) {
        mg_catch_step(&a, 20);
        mg_catch_step(&b, 20);
    }
    CHECK(memcmp(&a, &b, sizeof(a)) == 0);
}

/* the reach: a heart 30 px beside Kuboli's centre is caught, one 60 px beside falls past */
static void test_catch_reach(void)
{
    for (int off = 30; off <= 60; off += 30) {
        mg_catch_t c;
        mg_catch_init(&c, 2);
        mg_catch_step(&c, 1000); /* the first heart appears */
        int h = 0;
        while (h < MG_CATCH_HEARTS && !c.heart[h].on) {
            h++;
        }
        CHECK(h < MG_CATCH_HEARTS);
        mg_catch_finger(&c, c.heart[h % MG_CATCH_HEARTS].x / 16 +
                                (c.heart[h % MG_CATCH_HEARTS].x / 16 > 240 ? -off : off));
        for (int i = 0; i < 250 && c.caught + c.missed == 0; i++) {
            mg_catch_step(&c, 20);
        }
        CHECK(off == 30 ? c.caught == 1 : c.missed == 1);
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

void test_games(void)
{
    test_ball_no_overlap();
    test_ball_no_jumps();
    test_ball_nudge_by_kuboli();
    test_ball_lies_still();
    test_catch_reach();
    test_catch_perfect();
    test_catch_idle();
    test_catch_tilt();
    test_catch_finger_and_seed();
    test_ball_bounces();
    test_ball_game();
    test_ball_odd_throws();
    test_ball_idle_nudge();
    test_ball_big_steps();
    test_hide_rounds();
    test_hide_tracks_through_swaps();
    test_hide_seed_and_spread();
}
