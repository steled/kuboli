#include <stdint.h>
#include <stdio.h>

#include "pet_core.h"
#include "storage.h"

static int failures;

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                 \
            failures++;                                                                            \
        }                                                                                          \
    } while (0)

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

int main(void)
{
    test_offline_clamp();
    test_crc32();
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
