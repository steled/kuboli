/* The silly mode's rules (ADR 0027), on the host: the shuffle bag of faces, the parents' key
 * combination, and shaking that goes on. */
#include <string.h>

#include "gesture_keys.h"
#include "gesture_shake.h"
#include "minigame.h"
#include "sounds.h"
#include "test_common.h"

/* every face once per round of eight; never the same face twice in a row, also across rounds */
static void test_bag_rounds(void)
{
    for (uint32_t seed = 0; seed < 200; seed++) {
        mg_silly_t b;
        mg_silly_init(&b, seed);
        int last = -1;
        for (int round = 0; round < 12; round++) {
            bool seen[MG_SILLY_FACES] = {false};
            for (int i = 0; i < MG_SILLY_FACES; i++) {
                const uint8_t f = mg_silly_next(&b);
                CHECK(f < MG_SILLY_FACES);
                if (f >= MG_SILLY_FACES) {
                    return;
                }
                CHECK(!seen[f]);
                seen[f] = true;
                CHECK(f != last);
                last = f;
            }
        }
    }
}

/* the seed decides the order: the same seed the same faces, different seeds different ones;
 * no face is always first */
static void test_bag_seed(void)
{
    mg_silly_t a, b;
    mg_silly_init(&a, 7);
    mg_silly_init(&b, 7);
    for (int i = 0; i < 40; i++) {
        CHECK(mg_silly_next(&a) == mg_silly_next(&b));
    }
    int first[MG_SILLY_FACES] = {0};
    int differ = 0;
    for (uint32_t seed = 1; seed <= 400; seed++) {
        mg_silly_init(&a, seed);
        mg_silly_init(&b, seed + 1);
        uint8_t fa[MG_SILLY_FACES], fb[MG_SILLY_FACES];
        for (int i = 0; i < MG_SILLY_FACES; i++) {
            fa[i] = mg_silly_next(&a);
            fb[i] = mg_silly_next(&b);
        }
        first[fa[0]]++;
        differ += memcmp(fa, fb, sizeof(fa)) != 0;
    }
    CHECK(differ >= 390);
    for (int f = 0; f < MG_SILLY_FACES; f++) {
        CHECK(first[f] >= 20); /* 400 / 8 = 50 expected */
    }
}

/* BOOT and KEY3 held together for GESTURE_KEYS_COMBO_MS: once, not again while held */
static void test_combo(void)
{
    gesture_keys_t k;
    gesture_keys_init(&k);
    CHECK(gesture_keys_update(&k, 1000, true, false) == 0);
    CHECK(gesture_keys_update(&k, 1100, true, true) == 0); /* both from now */
    CHECK(gesture_keys_update(&k, 1100 + GESTURE_KEYS_COMBO_MS - 20, true, true) == 0);
    CHECK(gesture_keys_update(&k, 1100 + GESTURE_KEYS_COMBO_MS, true, true) == GESTURE_KEYS_COMBO);
    CHECK(gesture_keys_update(&k, 1100 + 3 * GESTURE_KEYS_COMBO_MS, true, true) == 0);
    /* released: KEY3 was part of the combination, so no night light step */
    CHECK(gesture_keys_update(&k, 9000, false, false) == 0);
    /* again: a new combination */
    CHECK(gesture_keys_update(&k, 10000, true, true) == 0);
    CHECK(gesture_keys_update(&k, 10000 + GESTURE_KEYS_COMBO_MS, true, true) == GESTURE_KEYS_COMBO);
    /* letting one key go for a moment starts the time again */
    gesture_keys_init(&k);
    CHECK(gesture_keys_update(&k, 0, true, true) == 0);
    CHECK(gesture_keys_update(&k, 1500, true, false) == 0);
    CHECK(gesture_keys_update(&k, 1520, true, true) == 0);
    CHECK(gesture_keys_update(&k, 1520 + GESTURE_KEYS_COMBO_MS - 20, true, true) == 0);
    CHECK(gesture_keys_update(&k, 1520 + GESTURE_KEYS_COMBO_MS, true, true) == GESTURE_KEYS_COMBO);
    /* across the 32-bit millisecond wrap */
    gesture_keys_init(&k);
    CHECK(gesture_keys_update(&k, UINT32_MAX - 1000, true, true) == 0);
    CHECK(gesture_keys_update(&k, GESTURE_KEYS_COMBO_MS - 1000, true, true) == GESTURE_KEYS_COMBO);
}

/* KEY3 alone acts when it is let go (the night light); not if BOOT was down meanwhile, in
 * either order, so starting the silly mode never steps the night light or puts Kuboli to bed */
static void test_key3(void)
{
    gesture_keys_t k;
    gesture_keys_init(&k);
    CHECK(gesture_keys_update(&k, 0, false, true) == 0); /* not on the press */
    CHECK(gesture_keys_update(&k, 120, false, true) == 0);
    CHECK(gesture_keys_update(&k, 140, false, false) == GESTURE_KEYS_KEY3);
    CHECK(gesture_keys_update(&k, 160, false, false) == 0);
    /* KEY3 first, then BOOT */
    CHECK(gesture_keys_update(&k, 1000, false, true) == 0);
    CHECK(gesture_keys_update(&k, 1100, true, true) == 0);
    CHECK(gesture_keys_update(&k, 1200, true, false) == 0);
    CHECK(gesture_keys_update(&k, 1300, false, false) == 0);
    /* BOOT first, then KEY3, let go before the combination counts */
    CHECK(gesture_keys_update(&k, 2000, true, false) == 0);
    CHECK(gesture_keys_update(&k, 2100, true, true) == 0);
    CHECK(gesture_keys_update(&k, 2300, true, false) == 0);
    CHECK(gesture_keys_update(&k, 2400, false, false) == 0);
    /* KEY3 held long alone still steps once on release */
    CHECK(gesture_keys_update(&k, 3000, false, true) == 0);
    CHECK(gesture_keys_update(&k, 9000, false, false) == GESTURE_KEYS_KEY3);
    /* BOOT alone: nothing here (it wakes the screen at its press, in the firmware) */
    CHECK(gesture_keys_update(&k, 10000, true, false) == 0);
    CHECK(gesture_keys_update(&k, 10100, false, false) == 0);
}

/* shaking that goes on reports again after every further min_peaks peaks (a new face while the
 * child keeps shaking); the normal detector reports a burst once */
static void test_shake_repeat(void)
{
    const gesture_shake_cfg_t cfg = GESTURE_SHAKE_DEFAULT_CFG;
    gesture_shake_t once, again;
    gesture_shake_init(&once, &cfg);
    gesture_shake_init(&again, &cfg);
    int n_once = 0, n_again = 0;
    for (uint32_t t = 0; t < 10000; t += 20) { /* a peak every 400 ms for 10 s */
        const uint32_t dev = t % 400 == 0 ? 900 : 100;
        n_once += gesture_shake_update(&once, t, dev);
        n_again += gesture_shake_update_repeat(&again, t, dev);
    }
    CHECK(n_once == 1);
    CHECK(n_again == 25 / cfg.min_peaks); /* 25 peaks: at the 3rd, 6th ... 24th */
    /* after a quiet time a new burst starts from the beginning */
    gesture_shake_init(&again, &cfg);
    CHECK(!gesture_shake_update_repeat(&again, 0, 900));
    CHECK(!gesture_shake_update_repeat(&again, 400, 900));
    CHECK(!gesture_shake_update_repeat(&again, 5000, 900));
    CHECK(!gesture_shake_update_repeat(&again, 5400, 900));
    CHECK(gesture_shake_update_repeat(&again, 5800, 900));
}

/* the recordings a few steps louder than the setting, never above the tested maximum, muted
 * stays muted (user, 2026-11-26) */
static void test_volume(void)
{
    CHECK(sounds_silly_volume(60, 100) == 60 + SOUNDS_SILLY_BOOST);
    CHECK(sounds_silly_volume(1, 100) == 1 + SOUNDS_SILLY_BOOST);
    CHECK(sounds_silly_volume(0, 100) == 0);
    CHECK(sounds_silly_volume(75, 100) == 100);
    CHECK(sounds_silly_volume(95, 100) == 100);
    CHECK(sounds_silly_volume(100, 100) == 100);
    CHECK(sounds_silly_volume(85, 90) == 90);
    CHECK(sounds_silly_volume(-5, 100) == 0);
    CHECK(SOUNDS_SILLY_BOOST > 0 && SOUNDS_SILLY_BOOST <= 30);
}

void test_silly(void)
{
    test_volume();
    test_bag_rounds();
    test_bag_seed();
    test_combo();
    test_key3();
    test_shake_repeat();
}
