#include "save.h"

#include <string.h>

#include "storage.h"

/* Record layout, little endian (ADR 0018):
 *   0 magic u32 | 4 version u16 | 6 payload length u16 | 8 sequence u32 | 12 CRC-32 u32
 *   16 payload; the CRC covers bytes 0..11 and the payload.
 * Payload v1 (84 bytes):
 *   0 need[4] i32 | 16 last_utc, age_s, dizzy_until_utc, comfort_ready_utc, play_window_utc,
 *   play_rest_until_utc i64 | 64 asleep, put_to_bed, play_count u8, reserved u8
 *   68 auto_dst u8, volume u8, fixed_offset_min i16, night_start_min u16, night_end_min u16
 *   76 saved_utc i64
 * Appended 2026-10-19 (payload 96 bytes; a payload of 84 bytes reads these as 0):
 *   84 teeth_due u8, meal_apples u8, unhatched u8, reserved u8 | 88 meal_window_utc i64
 *   96 hatch_utc i64 (payload 104; shorter payloads read it as 0 = unknown)
 *   104 stars u16, themes u16 | 108 theme, star_pending, day_sad, day_cared u8
 *   112 theme_day i32 (payload 116, stars and themes; shorter payloads read 0 = classic look)
 *   116 grown u8, 3 reserved (payload 120; shorter payloads read 0: stage from the age)
 *   117 teeth_eve u8 (2026-10-24, was reserved: older saves read 0 = no evening yet)
 *   120 pin_on u8, reserved u8, pin u16 (payload 124; shorter payloads: no PIN)
 *   121 lang u8 (2026-11-05, was reserved: older saves read 0 = German; an unknown value reads
 *   as German too, so a later firmware's language never costs the game)
 *   124 day_sad_min u16, day_sad_needs u8 | 127 sad_run_min (bits 0-6), day_sad_long (bit 7)
 *   (2026-11-02, was reserved: older saves read 0) | 128 star diary, PET_DIARY_DAYS x 10:
 *   day i32, sad_min u16, flags, sad_needs, low_needs, reserved u8 (payload 198, 2026-10-29;
 *   shorter payloads: an empty diary)
 *   198 color u8, theme_changes u8 (payload 200, 2026-12-03). 108 theme keeps what a firmware
 *   before understands: a coloured cube is still stored as its theme (blue ...), a coloured
 *   animal as the animal. Shorter payloads: the colour from such a theme, one change.
 * A newer firmware may append fields; longer payloads are accepted and the tail is ignored. */

static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void put32(uint8_t *p, uint32_t v)
{
    put16(p, (uint16_t)v);
    put16(p + 2, (uint16_t)(v >> 16));
}

static void put64(uint8_t *p, uint64_t v)
{
    put32(p, (uint32_t)v);
    put32(p + 4, (uint32_t)(v >> 32));
}

static uint16_t get16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)get16(p) | ((uint32_t)get16(p + 2) << 16);
}

static uint64_t get64(const uint8_t *p)
{
    return (uint64_t)get32(p) | ((uint64_t)get32(p + 4) << 32);
}

#define DIARY_OFF 128 /* star diary in the payload */
#define DIARY_LEN 10  /* bytes per day */
_Static_assert(DIARY_OFF + DIARY_LEN * PET_DIARY_DAYS == 198 && SAVE_PAYLOAD_LEN == 200,
               "the diary, then colour and changes");

static uint32_t record_crc(const uint8_t *rec, size_t payload_len)
{
    uint8_t tmp[SAVE_RECORD_MAX];
    memcpy(tmp, rec, 12);
    memcpy(tmp + 12, rec + SAVE_HEADER_LEN, payload_len);
    return storage_crc32(tmp, 12 + payload_len);
}

size_t save_encode(const save_data_t *d, uint32_t seq, uint8_t *buf, size_t cap)
{
    const size_t len = SAVE_HEADER_LEN + SAVE_PAYLOAD_LEN;
    if (!d || !buf || cap < len) {
        return 0;
    }
    memset(buf, 0, len);
    uint8_t *p = buf + SAVE_HEADER_LEN;
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        put32(p + 4 * n, (uint32_t)d->pet.need[n]);
    }
    const int64_t times[6] = {d->pet.last_utc,        d->pet.age_s,
                              d->pet.dizzy_until_utc, d->pet.comfort_ready_utc,
                              d->pet.play_window_utc, d->pet.play_rest_until_utc};
    for (int i = 0; i < 6; i++) {
        put64(p + 16 + 8 * i, (uint64_t)times[i]);
    }
    p[64] = d->pet.asleep;
    p[65] = d->pet.put_to_bed;
    p[66] = d->pet.play_count;
    p[68] = d->settings.auto_dst ? 1 : 0;
    p[69] = d->settings.volume;
    put16(p + 70, (uint16_t)d->settings.fixed_offset_min);
    put16(p + 72, d->settings.night_start_min);
    put16(p + 74, d->settings.night_end_min);
    put64(p + 76, (uint64_t)d->saved_utc);
    p[84] = d->pet.teeth_due;
    p[85] = d->pet.meal_apples;
    p[86] = d->pet.unhatched;
    put64(p + 88, (uint64_t)d->pet.meal_window_utc);
    put64(p + 96, (uint64_t)d->pet.hatch_utc);
    put16(p + 104, d->pet.stars);
    put16(p + 106, d->pet.themes);
    p[108] = d->pet.theme == PET_THEME_CLASSIC ? pet_color_theme((pet_color_t)d->pet.color)
                                               : d->pet.theme;
    p[109] = d->pet.star_pending;
    p[110] = d->pet.day_sad;
    p[111] = d->pet.day_cared;
    put32(p + 112, (uint32_t)d->pet.theme_day);
    p[116] = d->pet.grown;
    p[117] = d->pet.teeth_eve;
    p[120] = d->settings.pin_on ? 1 : 0;
    p[121] = d->settings.lang;
    put16(p + 122, d->settings.pin);
    put16(p + 124, d->pet.day_sad_min);
    p[126] = d->pet.day_sad_needs;
    p[127] = (uint8_t)((d->pet.sad_run_min & 0x7F) | (d->pet.day_sad_long ? 0x80 : 0));
    for (int i = 0; i < PET_DIARY_DAYS; i++) {
        const pet_diary_day_t *e = &d->pet.diary[i];
        uint8_t *q = p + DIARY_OFF + DIARY_LEN * i;
        put32(q, (uint32_t)e->day);
        put16(q + 4, e->sad_min);
        q[6] = e->flags;
        q[7] = e->sad_needs;
        q[8] = e->low_needs;
    }
    p[198] = d->pet.color;
    p[199] = d->pet.theme_changes;

    put32(buf, SAVE_MAGIC);
    put16(buf + 4, SAVE_VERSION);
    put16(buf + 6, SAVE_PAYLOAD_LEN);
    put32(buf + 8, seq);
    put32(buf + 12, record_crc(buf, SAVE_PAYLOAD_LEN));
    return len;
}

/* An entry is empty (all zero) or has a verdict; times inside a day, needs that exist. */
static bool valid_diary(const pet_state_t *p)
{
    if (p->day_sad_min >= 1440 || p->sad_run_min > 120 || p->day_sad_long > 1) {
        return false;
    }
    for (int i = 0; i < PET_DIARY_DAYS; i++) {
        const pet_diary_day_t *e = &p->diary[i];
        if (e->flags & ~PET_DIARY_FLAGS || e->sad_min >= 1440 || e->low_needs >> PET_NEED_COUNT ||
            (!e->flags && (e->day || e->sad_min || e->sad_needs || e->low_needs))) {
            return false;
        }
    }
    return true;
}

static bool valid(const save_data_t *d)
{
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        if (d->pet.need[n] < 0 || d->pet.need[n] > PET_NEED_MAX) {
            return false;
        }
    }
    const pet_state_t *p = &d->pet;
    if (p->themes >> PET_THEME_COUNT || p->theme >= PET_THEME_COUNT ||
        (p->theme != PET_THEME_CLASSIC && !((p->themes >> p->theme) & 1u)) ||
        p->star_pending > PET_STAR_PENDING_MAX || p->day_sad > 1 || p->day_cared > 1 ||
        p->grown > PET_STAGE_COUNT || !valid_diary(p)) {
        return false;
    }
    const save_settings_t *s = &d->settings;
    return d->pet.age_s >= 0 && d->pet.asleep <= 1 && d->pet.put_to_bed <= 1 &&
           d->pet.teeth_due <= 1 && d->pet.unhatched <= 1 && s->fixed_offset_min >= -720 &&
           s->fixed_offset_min <= 840 && s->night_start_min < 1440 && s->night_end_min < 1440 &&
           s->volume <= 100 && s->pin <= 9999;
}

save_status_t save_decode(const uint8_t *buf, size_t len, save_data_t *out, uint32_t *seq)
{
    if (!buf || !out || len < SAVE_HEADER_LEN) {
        return SAVE_INVALID;
    }
    const uint32_t magic = get32(buf);
    if (magic != SAVE_MAGIC) {
        return magic == 0xFFFFFFFFu ? SAVE_EMPTY : SAVE_INVALID; /* erased flash reads as 0xFF */
    }
    const size_t plen = get16(buf + 6);
    if (get16(buf + 4) != SAVE_VERSION || plen < SAVE_PAYLOAD_V1_LEN ||
        plen > SAVE_RECORD_MAX - SAVE_HEADER_LEN || SAVE_HEADER_LEN + plen > len) {
        return SAVE_INVALID;
    }
    if (record_crc(buf, plen) != get32(buf + 12)) {
        return SAVE_INVALID;
    }
    const uint8_t *p = buf + SAVE_HEADER_LEN;
    save_data_t d;
    memset(&d, 0, sizeof(d));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        d.pet.need[n] = (int32_t)get32(p + 4 * n);
    }
    int64_t *times[6] = {&d.pet.last_utc,        &d.pet.age_s,
                         &d.pet.dizzy_until_utc, &d.pet.comfort_ready_utc,
                         &d.pet.play_window_utc, &d.pet.play_rest_until_utc};
    for (int i = 0; i < 6; i++) {
        *times[i] = (int64_t)get64(p + 16 + 8 * i);
    }
    d.pet.asleep = p[64];
    d.pet.put_to_bed = p[65];
    d.pet.play_count = p[66];
    if (plen >= 96) { /* older records leave the teeth fields at 0 */
        d.pet.teeth_due = p[84];
        d.pet.meal_apples = p[85];
        d.pet.unhatched = p[86]; /* older records: 0, an existing pet has hatched */
        d.pet.meal_window_utc = (int64_t)get64(p + 88);
    }
    if (plen >= 104) {
        d.pet.hatch_utc = (int64_t)get64(p + 96);
    }
    if (plen >= 116) {
        d.pet.stars = get16(p + 104);
        d.pet.themes = get16(p + 106);
        d.pet.theme = p[108];
        d.pet.star_pending = p[109];
        d.pet.day_sad = p[110];
        d.pet.day_cared = p[111];
        d.pet.theme_day = (int32_t)get32(p + 112);
    }
    if (plen >= 120) {
        d.pet.grown = p[116];
        d.pet.teeth_eve = p[117];
    }
    if (plen >= 124) {
        if (p[120] > 1) {
            return SAVE_INVALID;
        }
        d.settings.pin_on = p[120] == 1;
        d.settings.lang = p[121] <= 1 ? p[121] : 0;
        d.settings.pin = get16(p + 122);
    }
    if (plen >= DIARY_OFF + DIARY_LEN * PET_DIARY_DAYS) {
        d.pet.day_sad_min = get16(p + 124);
        d.pet.day_sad_needs = p[126];
        d.pet.sad_run_min = p[127] & 0x7F;
        d.pet.day_sad_long = p[127] >> 7;
        for (int i = 0; i < PET_DIARY_DAYS; i++) {
            pet_diary_day_t *e = &d.pet.diary[i];
            const uint8_t *q = p + DIARY_OFF + DIARY_LEN * i;
            e->day = (int32_t)get32(q);
            e->sad_min = get16(q + 4);
            e->flags = q[6];
            e->sad_needs = q[7];
            e->low_needs = q[8];
        }
    }
    if (plen >= 200) {
        d.pet.color = p[198];
        d.pet.theme_changes = p[199];
    } else { /* once a day before */
        d.pet.theme_changes = d.pet.theme_day ? 1 : 0;
    }
    if (p[68] > 1) {
        return SAVE_INVALID;
    }
    d.settings.auto_dst = p[68] == 1;
    d.settings.volume = p[69];
    d.settings.fixed_offset_min = (int16_t)get16(p + 70);
    d.settings.night_start_min = get16(p + 72);
    d.settings.night_end_min = get16(p + 74);
    d.saved_utc = (int64_t)get64(p + 76);
    if (!valid(&d)) {
        return SAVE_INVALID;
    }
    pet_look_normalize(&d.pet); /* after valid(): a theme that is not owned is refused */
    *out = d;
    if (seq) {
        *seq = get32(buf + 8);
    }
    return SAVE_OK;
}

static save_status_t read_slot(const save_flash_t *f, int slot, save_data_t *out, uint32_t *seq)
{
    uint8_t buf[SAVE_RECORD_MAX];
    if (f->read(f->ctx, (uint32_t)slot * f->sector_size, buf, sizeof(buf)) != 0) {
        return SAVE_IO;
    }
    return save_decode(buf, sizeof(buf), out, seq);
}

static bool flash_ok(const save_flash_t *f)
{
    return f && f->read && f->erase && f->write && f->sector_size >= SAVE_RECORD_MAX;
}

save_status_t save_load(const save_flash_t *f, save_slots_t *slots, save_data_t *out)
{
    if (!flash_ok(f) || !slots || !out) {
        return SAVE_INVALID;
    }
    slots->newest = -1;
    slots->seq = 0;
    bool io = false;
    for (int i = 0; i < SAVE_SLOTS; i++) {
        save_data_t d;
        uint32_t seq = 0;
        const save_status_t st = read_slot(f, i, &d, &seq);
        io |= st == SAVE_IO;
        /* serial number arithmetic: newer even across the 32-bit wrap */
        if (st == SAVE_OK && (slots->newest < 0 || (int32_t)(seq - slots->seq) > 0)) {
            slots->newest = i;
            slots->seq = seq;
            *out = d;
        }
    }
    if (slots->newest >= 0) {
        return SAVE_OK;
    }
    return io ? SAVE_IO : SAVE_EMPTY;
}

save_status_t save_store(const save_flash_t *f, save_slots_t *slots, const save_data_t *d)
{
    if (!flash_ok(f) || !slots || !d) {
        return SAVE_INVALID;
    }
    uint8_t buf[SAVE_RECORD_MAX];
    const uint32_t seq = slots->newest < 0 ? 1 : slots->seq + 1;
    const size_t len = save_encode(d, seq, buf, sizeof(buf));
    const int target = slots->newest < 0 ? 0 : 1 - slots->newest;
    const uint32_t off = (uint32_t)target * f->sector_size;
    /* the header is written last: until it is complete the slot reads as empty or invalid */
    if (len == 0 || f->erase(f->ctx, off, f->sector_size) != 0 ||
        f->write(f->ctx, off + SAVE_HEADER_LEN, buf + SAVE_HEADER_LEN, len - SAVE_HEADER_LEN) !=
            0 ||
        f->write(f->ctx, off, buf, SAVE_HEADER_LEN) != 0) {
        return SAVE_IO;
    }
    save_data_t check;
    uint32_t check_seq = 0;
    if (read_slot(f, target, &check, &check_seq) != SAVE_OK || check_seq != seq) {
        return SAVE_IO;
    }
    slots->newest = target;
    slots->seq = seq;
    return SAVE_OK;
}

save_status_t save_erase_all(const save_flash_t *f, save_slots_t *slots)
{
    if (!flash_ok(f) || !slots) {
        return SAVE_INVALID;
    }
    save_status_t st = SAVE_OK;
    for (int i = 0; i < SAVE_SLOTS; i++) {
        if (f->erase(f->ctx, (uint32_t)i * f->sector_size, f->sector_size) != 0) {
            st = SAVE_IO;
        }
    }
    slots->newest = -1;
    slots->seq = 0;
    return st;
}
