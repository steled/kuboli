/* The rules of the mini games (ADR 0020), on the host. */
#include <string.h>

#include "minigame.h"
#include "test_common.h"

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

void test_games(void)
{
    test_hide_rounds();
    test_hide_tracks_through_swaps();
    test_hide_seed_and_spread();
}
