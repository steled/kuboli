/* libFuzzer target for the save game parser (phase 7, ADR 0018). The input is the raw content
 * of both slots; loading must never crash, read out of bounds or accept invalid values, and a
 * loaded record must survive encoding and decoding unchanged. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "save.h"
#include "storage.h"

#define SECTOR 4096

static uint8_t mem[SAVE_SLOTS * SECTOR];

static int f_read(void *ctx, uint32_t off, void *buf, size_t len)
{
    (void)ctx;
    if (off + len > sizeof(mem)) {
        return -1;
    }
    memcpy(buf, mem + off, len);
    return 0;
}

static int f_erase(void *ctx, uint32_t off, size_t len)
{
    (void)ctx;
    (void)off;
    (void)len;
    return -1; /* loading never writes */
}

static int f_write(void *ctx, uint32_t off, const void *buf, size_t len)
{
    (void)ctx;
    (void)off;
    (void)buf;
    (void)len;
    return -1;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    save_data_t d;
    uint32_t seq;
    /* the parser on its own, with the exact input length */
    uint8_t *copy = malloc(size ? size : 1);
    if (!copy) {
        return 0;
    }
    memcpy(copy, data, size);
    (void)save_decode(copy, size, &d, &seq);
    /* the same bytes with a matching CRC, so the fuzzer also reaches the field checks */
    if (size >= SAVE_HEADER_LEN) {
        const size_t plen = (size_t)(copy[6] | (copy[7] << 8));
        if (plen <= SAVE_RECORD_MAX - SAVE_HEADER_LEN && SAVE_HEADER_LEN + plen <= size) {
            uint8_t tmp[SAVE_RECORD_MAX];
            memcpy(tmp, copy, 12);
            memcpy(tmp + 12, copy + SAVE_HEADER_LEN, plen);
            const uint32_t crc = storage_crc32(tmp, 12 + plen);
            for (int i = 0; i < 4; i++) {
                copy[12 + i] = (uint8_t)(crc >> (8 * i));
            }
            if (save_decode(copy, size, &d, &seq) == SAVE_OK) {
                for (int n = 0; n < PET_NEED_COUNT; n++) {
                    if (d.pet.need[n] < 0 || d.pet.need[n] > PET_NEED_MAX) {
                        abort();
                    }
                }
            }
        }
    }
    free(copy);

    /* both slots: the input fills slot A and then slot B, the rest stays erased */
    memset(mem, 0xFF, sizeof(mem));
    const size_t half = size / 2 < SAVE_RECORD_MAX ? size / 2 : SAVE_RECORD_MAX;
    memcpy(mem, data, half);
    memcpy(mem + SECTOR, data + half,
           size - half < SAVE_RECORD_MAX ? size - half : SAVE_RECORD_MAX);
    const save_flash_t f = {NULL, SECTOR, f_read, f_erase, f_write};
    save_slots_t slots;
    if (save_load(&f, &slots, &d) == SAVE_OK) {
        for (int n = 0; n < PET_NEED_COUNT; n++) {
            if (d.pet.need[n] < 0 || d.pet.need[n] > PET_NEED_MAX) {
                abort();
            }
        }
        uint8_t rec[SAVE_RECORD_MAX];
        save_data_t again;
        const size_t len = save_encode(&d, slots.seq, rec, sizeof(rec));
        uint8_t rec2[SAVE_RECORD_MAX];
        if (len == 0 || save_decode(rec, len, &again, &seq) != SAVE_OK || seq != slots.seq ||
            save_encode(&again, seq, rec2, sizeof(rec2)) != len || memcmp(rec, rec2, len) != 0) {
            abort();
        }
    }
    return 0;
}
