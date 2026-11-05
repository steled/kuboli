#include "fwupdate.h"

#include <stdbool.h>
#include <string.h>

#include "texts.h"

/* ESP-IDF app image (esp_image_format.h, esp_app_desc.h): image header with the chip id, the
 * first segment header, then the app description */
#define IMAGE_MAGIC 0xE9
#define CHIP_ID_AT 12
#define CHIP_ESP32S3 9
#define DESC_AT 32
#define DESC_MAGIC 0xABCD5432u
#define VERSION_AT 48
#define PROJECT_AT 80
#define NAME_LEN 32

const char *fwu_result_text(fwu_result_t r)
{
    switch (r) {
    case FWU_OK:
        return txt(TXT_FWU_OK);
    case FWU_NOT_FIRMWARE:
        return txt(TXT_FWU_NOT_FIRMWARE);
    case FWU_WRONG_CHIP:
        return txt(TXT_FWU_WRONG_CHIP);
    case FWU_WRONG_PROJECT:
        return txt(TXT_FWU_WRONG_PROJECT);
    case FWU_BAD_VERSION:
        return txt(TXT_FWU_BAD_VERSION);
    case FWU_NOT_NEWER:
        return txt(TXT_FWU_NOT_NEWER);
    case FWU_TOO_BIG:
        return txt(TXT_FWU_TOO_BIG);
    }
    return "?";
}

/* a decimal number of at most 5 digits; advances *p */
static bool number(const char **p, long *v)
{
    int digits = 0;
    *v = 0;
    while (**p >= '0' && **p <= '9' && digits < 5) {
        *v = *v * 10 + (**p - '0');
        (*p)++;
        digits++;
    }
    return digits > 0 && !(**p >= '0' && **p <= '9');
}

/* vMAJOR.MINOR.PATCH, then optionally -N-gHASH (N commits after that tag) and -dirty */
static bool parse(const char *s, long v[4])
{
    const char *p = s;
    if (*p++ != 'v') {
        return false;
    }
    for (int i = 0; i < 3; i++) {
        if (!number(&p, &v[i]) || (i < 2 && *p++ != '.')) {
            return false;
        }
    }
    v[3] = 0;
    if (p[0] == '-' && p[1] >= '0' && p[1] <= '9') {
        p++;
        if (!number(&p, &v[3]) || p[0] != '-' || p[1] != 'g') {
            return false;
        }
        p += 2;
        int hex = 0;
        while ((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f')) {
            p++;
            hex++;
        }
        if (hex == 0) {
            return false;
        }
    }
    if (strcmp(p, "-dirty") == 0) { /* not shown */
        p += 6;
    }
    return *p == 0;
}

int fwu_version_cmp(const char *a, const char *b, int *ok)
{
    long va[4], vb[4];
    *ok = parse(a, va) && parse(b, vb);
    if (!*ok) {
        return 0;
    }
    for (int i = 0; i < 4; i++) {
        if (va[i] != vb[i]) {
            return va[i] < vb[i] ? -1 : 1;
        }
    }
    return 0;
}

/* a fixed-size name field, terminated even when it fills all its bytes */
static void field(const uint8_t *head, size_t at, char out[NAME_LEN + 1])
{
    memcpy(out, head + at, NAME_LEN);
    out[NAME_LEN] = 0;
}

fwu_result_t fwu_check(const uint8_t *head, size_t n, uint32_t file_size, uint32_t slot_size,
                       const char *running, char version[33])
{
    version[0] = 0;
    if (n < FWU_HEAD_BYTES || file_size < FWU_HEAD_BYTES || head[0] != IMAGE_MAGIC) {
        return FWU_NOT_FIRMWARE;
    }
    const uint32_t magic = (uint32_t)head[DESC_AT] | (uint32_t)head[DESC_AT + 1] << 8 |
                           (uint32_t)head[DESC_AT + 2] << 16 | (uint32_t)head[DESC_AT + 3] << 24;
    if (magic != DESC_MAGIC) {
        return FWU_NOT_FIRMWARE;
    }
    if ((head[CHIP_ID_AT] | head[CHIP_ID_AT + 1] << 8) != CHIP_ESP32S3) {
        return FWU_WRONG_CHIP;
    }
    char project[NAME_LEN + 1];
    field(head, PROJECT_AT, project);
    if (strcmp(project, "kuboli") != 0) { /* not shown */
        return FWU_WRONG_PROJECT;
    }
    field(head, VERSION_AT, version);
    int ok;
    const int newer = fwu_version_cmp(version, running, &ok);
    if (!ok) {
        return FWU_BAD_VERSION;
    }
    if (newer <= 0) {
        return FWU_NOT_NEWER;
    }
    return file_size > slot_size ? FWU_TOO_BIG : FWU_OK;
}
