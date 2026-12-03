#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "pet_core.h"

/* Save game (ADR 0018): a versioned, CRC-protected record in two flash slots (A/B, ADR 0009).
 * Hardware independent; the flash is reached through save_flash_t, so the host tests can cut the
 * power at any byte and the fuzzer can feed arbitrary slot contents. */

#define SAVE_MAGIC 0x5653424Bu /* "KBSV" little endian */
#define SAVE_VERSION 1         /* major format version; newer fields are appended (ADR 0018) */
#define SAVE_HEADER_LEN 16
#define SAVE_PAYLOAD_V1_LEN 84 /* first v1 layout (phase 7): still accepted */
/* v1 + teeth (96) + hatch (104) + stars/themes (116) + stage (120) + PIN (124) + diary (198) +
 * colour and changes (200) */
#define SAVE_PAYLOAD_LEN 200
#define SAVE_RECORD_MAX 512 /* upper bound for one record, header included */
#define SAVE_SLOTS 2

/* Parents' settings, as stored (mirrors ui_settings_t without depending on the UI). */
typedef struct {
    bool auto_dst;
    int16_t fixed_offset_min; /* -720 .. 840 */
    uint16_t night_start_min; /* 0 .. 1439 */
    uint16_t night_end_min;   /* 0 .. 1439 */
    uint8_t volume;           /* 0 .. 100 */
    bool pin_on;              /* the parents' menu asks for the PIN */
    uint16_t pin;             /* 0 .. 9999 */
    uint8_t lang;             /* 0 German, 1 English (texts.h txt_lang_t); unknown: German */
} save_settings_t;

typedef struct {
    pet_state_t pet;
    save_settings_t settings;
    int64_t saved_utc; /* clock at the time of saving; RTC plausibility check after power loss */
} save_data_t;

typedef enum {
    SAVE_OK = 0,
    SAVE_EMPTY,   /* no valid slot: start a new pet */
    SAVE_INVALID, /* record damaged or not understood */
    SAVE_IO,      /* flash error */
} save_status_t;

/* Encodes d into buf (little endian, header + payload). Returns the record length, 0 if cap is
 * too small. */
size_t save_encode(const save_data_t *d, uint32_t seq, uint8_t *buf, size_t cap);

/* Decodes and validates one record from untrusted bytes. Never reads beyond len. */
save_status_t save_decode(const uint8_t *buf, size_t len, save_data_t *out, uint32_t *seq);

/* Flash access. Offsets are relative to the save partition; erase works on whole sectors.
 * Each function returns 0 on success. */
typedef struct {
    void *ctx;
    uint32_t sector_size; /* one slot per sector; >= SAVE_RECORD_MAX */
    int (*read)(void *ctx, uint32_t off, void *buf, size_t len);
    int (*erase)(void *ctx, uint32_t off, size_t len);
    int (*write)(void *ctx, uint32_t off, const void *buf, size_t len);
} save_flash_t;

/* Which slot holds the newest record; filled by save_load(), advanced by save_store(). */
typedef struct {
    int newest; /* slot index, -1 = none */
    uint32_t seq;
} save_slots_t;

/* Reads both slots and returns the valid record with the higher sequence number. */
save_status_t save_load(const save_flash_t *f, save_slots_t *slots, save_data_t *out);

/* Writes d into the other slot (erase, payload, then header as the commit) and reads it back.
 * The previous record stays intact until the new one is complete. */
save_status_t save_store(const save_flash_t *f, save_slots_t *slots, const save_data_t *d);

/* Erases both slots (reset the game). */
save_status_t save_erase_all(const save_flash_t *f, save_slots_t *slots);

#endif
