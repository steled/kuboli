/* Board self-test judgement (ADR 0019 step 9): the limits, at and beyond each edge. */
#include <string.h>

#include "selftest.h"
#include "test_common.h"

static st_result_t r(st_item_t i)
{
    CHECK(i.name && i.name[0] && i.detail[0]); /* every line says what it measured */
    return i.result;
}

static void test_selftest_limits(void)
{
    /* I2C: the scan now counts; after a reset in the night the touch chip may still be in deep
     * sleep at the boot scan (device 2, 2026-11-01), which is only noted */
    CHECK(r(st_i2c(0, "ESP_OK", 0, "ESP_OK")) == ST_PASS);
    CHECK(r(st_i2c(0x105, "ESP_ERR_NOT_FOUND", 0, "ESP_OK")) == ST_PASS);
    CHECK(strstr(st_i2c(0x105, "ESP_ERR_NOT_FOUND", 0, "ESP_OK").detail, "ESP_ERR_NOT_FOUND"));
    CHECK(r(st_i2c(0, "ESP_OK", 0x105, "ESP_ERR_NOT_FOUND")) == ST_FAIL);
    CHECK(r(st_i2c(0x105, "ESP_ERR_NOT_FOUND", 0x105, "ESP_ERR_NOT_FOUND")) == ST_FAIL);

    CHECK(r(st_init("touch", 0, "ESP_OK")) == ST_PASS);
    CHECK(r(st_init("touch", 0x107, "ESP_ERR_TIMEOUT")) == ST_FAIL);
    CHECK(strstr(st_init("touch", 0x107, "ESP_ERR_TIMEOUT").detail, "ESP_ERR_TIMEOUT"));

    CHECK(r(st_imu(0, 0, 0, 1000, 25)) == ST_PASS);
    CHECK(r(st_imu(0, 600, 600, 500, 25)) == ST_PASS); /* tilted: 0.98 g */
    CHECK(r(st_imu(0, 0, 0, 849, 25)) == ST_FAIL);     /* too little gravity */
    CHECK(r(st_imu(0, 0, 0, 1151, 25)) == ST_FAIL);    /* too much (moved) */
    CHECK(r(st_imu(0, 0, 0, 1000, 71)) == ST_FAIL);    /* chip too hot */
    CHECK(r(st_imu(0, 0, 0, 1000, -11)) == ST_FAIL);
    CHECK(r(st_imu(-1, 0, 0, 1000, 25)) == ST_FAIL); /* not read */

    CHECK(r(st_rtc(0, true, 2026, 1)) == ST_PASS);
    CHECK(r(st_rtc(0, true, 2026, 2)) == ST_PASS);
    CHECK(r(st_rtc(0, true, 2026, 0)) == ST_FAIL);  /* stands still */
    CHECK(r(st_rtc(0, true, 2026, 3)) == ST_FAIL);  /* runs fast */
    CHECK(r(st_rtc(0, false, 2026, 1)) == ST_FAIL); /* lost its time once */
    CHECK(r(st_rtc(0, true, 2025, 1)) == ST_FAIL);  /* not set */
    CHECK(r(st_rtc(-1, true, 2026, 1)) == ST_FAIL);

    CHECK(r(st_battery(0, true, false, 3300)) == ST_PASS);
    CHECK(r(st_battery(0, true, true, 4250)) == ST_PASS);
    CHECK(r(st_battery(0, true, false, 3299)) == ST_FAIL); /* almost empty or bad cell */
    CHECK(r(st_battery(0, true, true, 4251)) == ST_FAIL);  /* above the 4.1 V limit */
    CHECK(r(st_battery(0, false, true, 0)) == ST_FAIL);    /* none in it */
    CHECK(r(st_battery(-1, true, true, 3900)) == ST_FAIL);

    CHECK(r(st_keys(0, 3)) == ST_PASS);
    CHECK(r(st_keys(1u << 2, 3)) == ST_FAIL);
    CHECK(strstr(st_keys(1u << 2, 3).detail, "2"));

    CHECK(r(st_psram(8u * 1024 * 1024)) == ST_PASS);
    CHECK(r(st_psram(4u * 1024 * 1024)) == ST_FAIL);

    CHECK(r(st_partitions((1u << ST_PARTITIONS) - 1)) == ST_PASS);
    CHECK(r(st_partitions(((1u << ST_PARTITIONS) - 1) & ~(1u << 5))) == ST_FAIL); /* no ota_1 */
    CHECK(strstr(st_partitions(((1u << ST_PARTITIONS) - 1) & ~(1u << 5)).detail, "ota_1"));

    CHECK(r(st_display(0)) == ST_PASS);
    CHECK(r(st_display(1)) == ST_FAIL);

    CHECK(r(st_sd(0, false)) == ST_PASS);
    CHECK(r(st_sd(-1, true)) == ST_SKIP);
    CHECK(r(st_sd(-1, false)) == ST_FAIL); /* inserted but not readable */

    st_item_t items[3] = {st_display(0), st_display(1), st_sd(-1, true)};
    CHECK(st_failed(items, 3) == 1);
}

void test_selftest(void)
{
    test_selftest_limits();
}
