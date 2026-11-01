#ifndef FWUPDATE_H
#define FWUPDATE_H

#include <stddef.h>
#include <stdint.h>

/* Firmware update from the TF card (ADR 0021): is a file a Kuboli firmware newer than the
 * running one? Hardware-independent, tested on the PC. The image itself (checksum, SHA-256) is
 * checked by esp_ota_end() after writing. */

/* Bytes of a file's start that fwu_check() needs: image header, first segment header and the
 * app description up to the project name. */
#define FWU_HEAD_BYTES 112

typedef enum {
    FWU_OK = 0,
    FWU_NOT_FIRMWARE, /* no ESP image or no app description */
    FWU_WRONG_CHIP,   /* built for another chip than the ESP32-S3 */
    FWU_WRONG_PROJECT,
    FWU_BAD_VERSION, /* its version is not vMAJOR.MINOR.PATCH[-N-gHASH] */
    FWU_NOT_NEWER,
    FWU_TOO_BIG, /* does not fit into the app slot */
} fwu_result_t;

/* Compares two versions as `git describe` writes them (v0.10.0, v0.10.0-38-gf054e66, with an
 * optional -dirty): <0 a is older, 0 the same, >0 a is newer. *ok false if one cannot be read. */
int fwu_version_cmp(const char *a, const char *b, int *ok);

/* Checks a file's first n bytes (at least FWU_HEAD_BYTES) and its size against the slot and the
 * running version; version (33 bytes) receives the file's version when it could be read. */
fwu_result_t fwu_check(const uint8_t *head, size_t n, uint32_t file_size, uint32_t slot_size,
                       const char *running, char version[33]);

/* A few words for the parents' menu, German. */
const char *fwu_result_text(fwu_result_t r);

#endif
