/* Firmware update from the TF card (ADR 0021): which files are accepted. */
#include <string.h>

#include "fwupdate.h"
#include "test_common.h"

/* the start of an ESP32-S3 app image as ESP-IDF 5.5 writes it (layout checked against
 * firmware/build/kuboli.bin with esptool image-info, 2026-11-01) */
static void image(uint8_t *b, const char *project, const char *version, uint16_t chip)
{
    memset(b, 0, FWU_HEAD_BYTES);
    b[0] = 0xE9; /* image magic */
    b[1] = 7;    /* segments */
    b[12] = (uint8_t)chip;
    b[13] = (uint8_t)(chip >> 8);
    static const uint8_t k_desc_magic[4] = {0x32, 0x54, 0xCD, 0xAB}; /* 0xABCD5432 */
    memcpy(b + 32, k_desc_magic, 4);
    strncpy((char *)b + 48, version, 32);
    strncpy((char *)b + 80, project, 32);
}

static void test_fwupdate_versions(void)
{
    int ok;
    CHECK(fwu_version_cmp("v0.11.0", "v0.10.0", &ok) > 0 && ok);
    CHECK(fwu_version_cmp("v0.10.0", "v0.11.0", &ok) < 0 && ok);
    CHECK(fwu_version_cmp("v0.10.0", "v0.10.0", &ok) == 0 && ok);
    CHECK(fwu_version_cmp("v1.0.0", "v0.99.99", &ok) > 0 && ok);
    CHECK(fwu_version_cmp("v0.10.1", "v0.10.0-38-gf054e66", &ok) > 0 && ok); /* release ahead */
    CHECK(fwu_version_cmp("v0.10.0-38-gf054e66", "v0.10.0", &ok) > 0 && ok); /* commits ahead */
    CHECK(fwu_version_cmp("v0.10.0-38-gf054e66", "v0.10.0-39-g1234567", &ok) < 0 && ok);
    CHECK(fwu_version_cmp("v0.10.0-38-gf054e66-dirty", "v0.10.0-38-gf054e66", &ok) == 0 && ok);
    CHECK(fwu_version_cmp("v0.10.10", "v0.10.9", &ok) > 0 && ok); /* numbers, not text */
    fwu_version_cmp("kuboli", "v0.10.0", &ok);
    CHECK(!ok);
    fwu_version_cmp("v0.10", "v0.10.0", &ok);
    CHECK(!ok);
    fwu_version_cmp("v0.10.0-x", "v0.10.0", &ok);
    CHECK(!ok);
    fwu_version_cmp("", "v0.10.0", &ok);
    CHECK(!ok);
}

static void test_fwupdate_check(void)
{
    uint8_t b[FWU_HEAD_BYTES];
    char v[33];
    const uint32_t slot = 0x400000, size = 1396400;
    const char *run = "v0.10.0-38-gf054e66";

    image(b, "kuboli", "v0.11.0", 9);
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_OK);
    CHECK(strcmp(v, "v0.11.0") == 0);

    image(b, "kuboli", "v0.10.0-38-gf054e66", 9); /* the running one again */
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_NOT_NEWER);
    CHECK(strcmp(v, "v0.10.0-38-gf054e66") == 0);
    image(b, "kuboli", "v0.9.0", 9);
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_NOT_NEWER);
    image(b, "kuboli", "test", 9);
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_BAD_VERSION);

    image(b, "blink", "v9.0.0", 9);
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_WRONG_PROJECT);
    image(b, "kuboli", "v0.11.0", 0); /* ESP32 */
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_WRONG_CHIP);
    image(b, "kuboli", "v0.11.0", 5); /* ESP32-C3 */
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_WRONG_CHIP);

    image(b, "kuboli", "v0.11.0", 9);
    CHECK(fwu_check(b, sizeof(b), slot + 1, slot, run, v) == FWU_TOO_BIG);
    CHECK(fwu_check(b, sizeof(b), slot, slot, run, v) == FWU_OK);
    CHECK(fwu_check(b, sizeof(b), FWU_HEAD_BYTES - 1, slot, run, v) == FWU_NOT_FIRMWARE);
    CHECK(fwu_check(b, FWU_HEAD_BYTES - 1, size, slot, run, v) == FWU_NOT_FIRMWARE); /* short */

    image(b, "kuboli", "v0.11.0", 9);
    b[0] = 0x50; /* a text or zip file */
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_NOT_FIRMWARE);
    image(b, "kuboli", "v0.11.0", 9);
    b[32] = 0; /* no app description: a bootloader or a partition table */
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_NOT_FIRMWARE);

    /* names and versions fill their 32 bytes: no reading past them */
    image(b, "kuboli", "v0.11.0", 9);
    memset(b + 48, '9', 32);
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_BAD_VERSION);
    CHECK(strlen(v) == 32);
    image(b, "kuboli", "v0.11.0", 9);
    memset(b + 80, 'k', 32);
    CHECK(fwu_check(b, sizeof(b), size, slot, run, v) == FWU_WRONG_PROJECT);

    for (int r = FWU_OK; r <= FWU_TOO_BIG; r++) { /* every result has words for the parents */
        CHECK(fwu_result_text((fwu_result_t)r)[0]);
    }
}

void test_fwupdate(void)
{
    test_fwupdate_versions();
    test_fwupdate_check();
}
