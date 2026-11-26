#include <stdint.h>
#include <stdio.h>

#include "gesture_shake.h"
#include "pet_core.h"
#include "storage.h"
#include "test_common.h"
#include "timeutil.h"

int failures;

static void test_offline_clamp(void)
{
    CHECK(pet_core_clamp_offline_seconds(100, 200, 1000) == 100);
    CHECK(pet_core_clamp_offline_seconds(100, 5000, 1000) == 1000); /* capped */
    CHECK(pet_core_clamp_offline_seconds(200, 100, 1000) == 0);     /* clock went back */
    CHECK(pet_core_clamp_offline_seconds(100, 100, 1000) == 0);
    CHECK(pet_core_clamp_offline_seconds(0, 4102444800LL, 28800) == 28800);      /* year 2100 */
    CHECK(pet_core_clamp_offline_seconds(INT64_MIN, INT64_MAX, 28800) == 28800); /* no overflow */
    CHECK(pet_core_clamp_offline_seconds(0, 100, 0) == 0);
}

static void test_crc32(void)
{
    CHECK(storage_crc32((const uint8_t *)"123456789", 9) == 0xCBF43926u);
    CHECK(storage_crc32((const uint8_t *)"", 0) == 0u);
}

/* Peak timeline recorded on the board on 2026-10-16 (docs/hardware.md): per row, the old
 * per-peak counter rose by n within the second ending at t_ms. One flip, then 4 shakes. */
static const struct {
    uint32_t t_ms;
    uint8_t n;
} k_recorded[] = {
    {0, 1},                                                     /* flip, not a shake */
    {34120, 2}, {35342, 3}, {36349, 3},                         /* shake 1 */
    {43203, 2}, {44216, 3}, {45704, 3}, {46919, 3}, {47721, 1}, /* shake 2 */
    {55793, 2}, {56595, 3}, {57597, 3}, {58598, 3}, {59610, 3}, /* shake 3 */
    {68504, 1}, {69724, 3}, {70731, 3}, {71736, 3}, {72538, 1}, /* shake 4 */
};

static uint32_t replay_recorded(void)
{
    const gesture_shake_cfg_t cfg = GESTURE_SHAKE_DEFAULT_CFG;
    gesture_shake_t s;
    gesture_shake_init(&s, &cfg);
    uint32_t events = 0;
    for (uint32_t t = 0; t <= 80000; t += 20) { /* 50 Hz like the firmware */
        uint32_t dev = 0;
        for (size_t r = 0; r < sizeof(k_recorded) / sizeof(k_recorded[0]); r++) {
            for (uint8_t i = 0; i < k_recorded[r].n; i++) { /* peaks 320 ms apart before t_ms */
                uint32_t pt = k_recorded[r].t_ms - (uint32_t)i * 320;
                if (pt >= t && pt < t + 20) {
                    dev = 900;
                }
            }
        }
        events += gesture_shake_update(&s, t, dev);
    }
    return events;
}

static void test_shake(void)
{
    const gesture_shake_cfg_t cfg = GESTURE_SHAKE_DEFAULT_CFG;
    gesture_shake_t s;

    CHECK(replay_recorded() == 4);

    /* two isolated peaks are no shake */
    gesture_shake_init(&s, &cfg);
    CHECK(!gesture_shake_update(&s, 1000, 900));
    CHECK(!gesture_shake_update(&s, 1400, 900));
    CHECK(!gesture_shake_update(&s, 5000, 900)); /* new burst after quiet time */

    /* peaks inside the hold-off count once */
    gesture_shake_init(&s, &cfg);
    CHECK(!gesture_shake_update(&s, 0, 900));
    CHECK(!gesture_shake_update(&s, 100, 900));
    CHECK(!gesture_shake_update(&s, 200, 900));
    CHECK(!gesture_shake_update(&s, 400, 900));
    CHECK(gesture_shake_update(&s, 800, 900));   /* third counted peak */
    CHECK(!gesture_shake_update(&s, 1200, 900)); /* same burst: no second event */

    /* deviation at the threshold is not a peak */
    gesture_shake_init(&s, &cfg);
    CHECK(!gesture_shake_update(&s, 0, cfg.threshold_mg));
    CHECK(!gesture_shake_update(&s, 400, cfg.threshold_mg));
    CHECK(!gesture_shake_update(&s, 800, cfg.threshold_mg));
    CHECK(!s.active);

    /* 32-bit millisecond wrap inside a burst */
    gesture_shake_init(&s, &cfg);
    CHECK(!gesture_shake_update(&s, UINT32_MAX - 500, 900));
    CHECK(!gesture_shake_update(&s, UINT32_MAX - 100, 900));
    CHECK(gesture_shake_update(&s, 300, 900));
}

static void test_timeutil(void)
{
    static const struct {
        int64_t utc;
        int32_t y;
        uint8_t mo, d, h, mi, s, wd;
    } k[] = {
        {0, 1970, 1, 1, 0, 0, 0, 4},
        {946684800, 2000, 1, 1, 0, 0, 0, 6},
        {951782400, 2000, 2, 29, 0, 0, 0, 2},   /* leap day */
        {1792195200, 2026, 10, 17, 0, 0, 0, 6}, /* pet_core tests' T0 */
        {1792368000 + 8 * 3600 + 61, 2026, 10, 19, 8, 1, 1, 1},
        {4102444799LL, 2099, 12, 31, 23, 59, 59, 4}, /* PCF85063 range end */
        {-1, 1969, 12, 31, 23, 59, 59, 3},
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); i++) {
        timeutil_civil_t c = timeutil_from_utc(k[i].utc);
        CHECK(c.year == k[i].y && c.month == k[i].mo && c.day == k[i].d);
        CHECK(c.hour == k[i].h && c.minute == k[i].mi && c.second == k[i].s);
        CHECK(c.weekday == k[i].wd);
        CHECK(timeutil_to_utc(&c) == k[i].utc);
    }
    /* summer time switches at 01:00 UTC (SoZV § 2): 2026-03-29, 2026-10-25, 2027-03-28,
     * 2027-10-31 */
    static const int64_t k_switch[] = {1774746000LL, 1792890000LL, 1806195600LL, 1824944400LL};
    for (size_t i = 0; i < 4; i++) {
        const bool to_summer = i % 2 == 0;
        CHECK(timeutil_cet_offset_min(k_switch[i] - 1) == (to_summer ? 60 : 120));
        CHECK(timeutil_cet_offset_min(k_switch[i]) == (to_summer ? 120 : 60));
    }
    CHECK(timeutil_cet_offset_min(1792195200LL) == 120); /* 2026-10-17: summer time */
    CHECK(timeutil_cet_offset_min(1798761600LL) == 60);  /* 2027-01-01: winter time */
    CHECK(timeutil_cet_offset_min(0) == 60);

    /* Easter Sunday (Gregorian computus, the Christmas-to-Easter costumes, 2026-11-02): known
     * dates incl. the earliest (22 March) and latest (25 April) possible, and 2024 whose Monday
     * falls in April */
    static const struct {
        int32_t y;
        uint8_t mo, d;
    } k_easter[] = {{2000, 4, 23}, {2008, 3, 23}, {2019, 4, 21}, {2024, 3, 31}, {2025, 4, 20},
                    {2026, 4, 5},  {2027, 3, 28}, {2028, 4, 16}, {2038, 4, 25}, {2285, 3, 22}};
    for (size_t i = 0; i < sizeof(k_easter) / sizeof(k_easter[0]); i++) {
        uint8_t mo = 0, d = 0;
        timeutil_easter(k_easter[i].y, &mo, &d);
        CHECK(mo == k_easter[i].mo && d == k_easter[i].d);
    }
    for (int32_t y = 1900; y <= 2099; y++) { /* always a Sunday, 22 March .. 25 April */
        timeutil_civil_t c = {.year = y};
        timeutil_easter(y, &c.month, &c.day);
        CHECK((c.month == 3 && c.day >= 22) || (c.month == 4 && c.day <= 25));
        CHECK(timeutil_from_utc(timeutil_to_utc(&c)).weekday == 0);
    }

    /* round trip over ~150 years in odd steps */
    for (int64_t t = -86400LL * 365; t < 4102444800LL; t += 7777777) {
        timeutil_civil_t c = timeutil_from_utc(t);
        CHECK(timeutil_to_utc(&c) == t);
    }
}

int main(void)
{
    test_offline_clamp();
    test_crc32();
    test_shake();
    test_pet();
    test_save();
    test_selftest();
    test_fwupdate();
    test_texts();
    test_props();
    test_games();
    test_silly();
    test_timeutil();
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
