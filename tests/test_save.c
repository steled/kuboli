/* Save game (ADR 0018): format, A/B slots, power loss while writing. */
#include <stdint.h>
#include <string.h>

#include <stdio.h>

#include "save.h"
#include "save_sample.h"
#include "storage.h"
#include "test_common.h"

#define SECTOR 4096

/* NOR flash in RAM: erase sets 0xFF, writing can only clear bits. A power cut after `budget`
 * byte operations leaves the rest untouched (the byte at the cut becomes garbage), and every
 * later operation fails until the "reboot" restores power. */
typedef struct {
    uint8_t mem[SAVE_SLOTS * SECTOR];
    long budget; /* < 0: unlimited */
    bool dead;
    long ops;
} fake_flash_t;

static bool spend(fake_flash_t *f)
{
    if (f->dead) {
        return false;
    }
    if (f->budget == 0) {
        f->dead = true;
        return false;
    }
    if (f->budget > 0) {
        f->budget--;
    }
    f->ops++;
    return true;
}

static int ff_read(void *ctx, uint32_t off, void *buf, size_t len)
{
    fake_flash_t *f = ctx;
    if (f->dead || off + len > sizeof(f->mem)) {
        return -1;
    }
    memcpy(buf, f->mem + off, len);
    return 0;
}

static int ff_erase(void *ctx, uint32_t off, size_t len)
{
    fake_flash_t *f = ctx;
    if (off % SECTOR || len % SECTOR || off + len > sizeof(f->mem)) {
        return -1;
    }
    for (size_t i = 0; i < len; i++) {
        if (!spend(f)) {
            f->mem[off + i] = 0x5A; /* half-erased byte */
            return -1;
        }
        f->mem[off + i] = 0xFF;
    }
    return 0;
}

static int ff_write(void *ctx, uint32_t off, const void *buf, size_t len)
{
    fake_flash_t *f = ctx;
    const uint8_t *b = buf;
    if (off + len > sizeof(f->mem)) {
        return -1;
    }
    for (size_t i = 0; i < len; i++) {
        if (!spend(f)) {
            f->mem[off + i] &= 0xA5; /* half-written byte */
            return -1;
        }
        f->mem[off + i] &= b[i];
    }
    return 0;
}

static save_flash_t flash_of(fake_flash_t *f)
{
    const save_flash_t sf = {f, SECTOR, ff_read, ff_erase, ff_write};
    return sf;
}

static void fresh(fake_flash_t *f)
{
    memset(f->mem, 0xFF, sizeof(f->mem));
    f->budget = -1;
    f->dead = false;
    f->ops = 0;
}

static save_data_t sample(int k)
{
    save_data_t d;
    memset(&d, 0, sizeof(d));
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        d.pet.need[n] = (k * 7919 + n * 1000) % (PET_NEED_MAX + 1);
    }
    d.pet.last_utc = 1792368000LL + k * 60;
    d.pet.age_s = 86400LL * k;
    d.pet.dizzy_until_utc = k;
    d.pet.comfort_ready_utc = -k;
    d.pet.play_window_utc = INT64_MAX - k;
    d.pet.play_rest_until_utc = INT64_MIN + k;
    d.pet.asleep = (uint8_t)(k & 1);
    d.pet.put_to_bed = (uint8_t)((k >> 1) & 1);
    d.pet.play_count = (uint8_t)k;
    d.pet.teeth_due = (uint8_t)((k >> 2) & 1);
    d.pet.meal_apples = (uint8_t)(k % 4);
    d.pet.unhatched = (uint8_t)((k >> 3) & 1);
    d.pet.hatch_utc = 1790000000LL + k;
    d.pet.meal_window_utc = 1792368000LL - k;
    d.pet.stars = (uint16_t)(k * 3);
    d.pet.themes = (uint16_t)((k * 37) & 0x7E);
    d.pet.theme = (uint8_t)(d.pet.themes & 0x02 ? PET_THEME_HAMSTER : PET_THEME_CLASSIC);
    d.pet.star_pending = (uint8_t)(k % (PET_STAR_PENDING_MAX + 1));
    d.pet.day_sad = (uint8_t)((k >> 4) & 1);
    d.pet.day_cared = (uint8_t)((k >> 5) & 1);
    d.pet.theme_day = 20740 + k;
    d.pet.color = (uint8_t)(d.pet.themes & 0x20 ? PET_COLOR_GREEN : PET_COLOR_ORANGE);
    d.pet.theme_changes = (uint8_t)(k % (PET_LOOK_CHANGES + 1));
    d.pet.grown = (uint8_t)(k % (PET_STAGE_COUNT + 1));
    d.pet.teeth_eve = (uint8_t)(1 + k % 254);
    d.pet.day_sad_min = (uint16_t)(k * 97 % 1440);
    d.pet.day_sad_needs = (uint8_t)(k * 29);
    d.pet.sad_run_min = (uint8_t)(k % 121);
    d.pet.day_sad_long = (uint8_t)((k >> 6) & 1);
    for (int i = 0; i < k % PET_DIARY_DAYS; i++) { /* the older entries stay empty */
        d.pet.diary[i].day = 20740 + k - i;
        d.pet.diary[i].sad_min = (uint16_t)((k * 13 + i) % 1440);
        d.pet.diary[i].flags = (uint8_t)(1 + (k + i) % PET_DIARY_FLAGS);
        d.pet.diary[i].sad_needs = (uint8_t)(k * 31 + i);
        d.pet.diary[i].low_needs = (uint8_t)((k + i) & 0x0F);
    }
    d.settings.auto_dst = k & 1;
    d.settings.fixed_offset_min = (int16_t)(k % 2 ? -720 : 840);
    d.settings.night_start_min = (uint16_t)(19 * 60 + 30 + k % 60);
    d.settings.night_end_min = 7 * 60;
    d.settings.volume = (uint8_t)(k % 101);
    d.settings.pin_on = (k & 1) != 0;
    d.settings.pin = (uint16_t)(k * 37 % 10000);
    d.settings.lang = (uint8_t)(k & 1);
    d.saved_utc = 1792368000LL + k;
    return d;
}

static bool same_diary(const pet_state_t *a, const pet_state_t *b)
{
    for (int i = 0; i < PET_DIARY_DAYS; i++) {
        const pet_diary_day_t *x = &a->diary[i], *y = &b->diary[i];
        if (x->day != y->day || x->sad_min != y->sad_min || x->flags != y->flags ||
            x->sad_needs != y->sad_needs || x->low_needs != y->low_needs) {
            return false;
        }
    }
    return a->day_sad_min == b->day_sad_min && a->day_sad_needs == b->day_sad_needs &&
           a->sad_run_min == b->sad_run_min && a->day_sad_long == b->day_sad_long;
}

static bool same(const save_data_t *a, const save_data_t *b)
{
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        if (a->pet.need[n] != b->pet.need[n]) {
            return false;
        }
    }
    if (!same_diary(&a->pet, &b->pet)) {
        return false;
    }
    return a->pet.last_utc == b->pet.last_utc && a->pet.age_s == b->pet.age_s &&
           a->pet.dizzy_until_utc == b->pet.dizzy_until_utc &&
           a->pet.comfort_ready_utc == b->pet.comfort_ready_utc &&
           a->pet.play_window_utc == b->pet.play_window_utc &&
           a->pet.play_rest_until_utc == b->pet.play_rest_until_utc &&
           a->pet.asleep == b->pet.asleep && a->pet.put_to_bed == b->pet.put_to_bed &&
           a->pet.play_count == b->pet.play_count && a->pet.teeth_due == b->pet.teeth_due &&
           a->pet.meal_apples == b->pet.meal_apples && a->pet.unhatched == b->pet.unhatched &&
           a->pet.hatch_utc == b->pet.hatch_utc &&
           a->pet.meal_window_utc == b->pet.meal_window_utc && a->pet.stars == b->pet.stars &&
           a->pet.themes == b->pet.themes && a->pet.theme == b->pet.theme &&
           a->pet.color == b->pet.color && a->pet.theme_changes == b->pet.theme_changes &&
           a->pet.star_pending == b->pet.star_pending && a->pet.day_sad == b->pet.day_sad &&
           a->pet.day_cared == b->pet.day_cared && a->pet.theme_day == b->pet.theme_day &&
           a->pet.grown == b->pet.grown && a->pet.teeth_eve == b->pet.teeth_eve &&
           a->settings.auto_dst == b->settings.auto_dst &&
           a->settings.fixed_offset_min == b->settings.fixed_offset_min &&
           a->settings.night_start_min == b->settings.night_start_min &&
           a->settings.night_end_min == b->settings.night_end_min &&
           a->settings.volume == b->settings.volume && a->settings.pin_on == b->settings.pin_on &&
           a->settings.pin == b->settings.pin && a->settings.lang == b->settings.lang &&
           a->saved_utc == b->saved_utc;
}

/* Recomputes the CRC after a test changed header or payload bytes. */
static void reseal(uint8_t *rec)
{
    const size_t plen = (size_t)(rec[6] | (rec[7] << 8));
    uint8_t tmp[SAVE_RECORD_MAX];
    memcpy(tmp, rec, 12);
    memcpy(tmp + 12, rec + SAVE_HEADER_LEN, plen);
    const uint32_t crc = storage_crc32(tmp, 12 + plen);
    for (int i = 0; i < 4; i++) {
        rec[12 + i] = (uint8_t)(crc >> (8 * i));
    }
}

static void test_format(void)
{
    uint8_t buf[SAVE_RECORD_MAX];
    save_data_t d = sample(3), out;
    uint32_t seq = 0;
    const size_t len = save_encode(&d, 42, buf, sizeof(buf));
    CHECK(len == SAVE_HEADER_LEN + SAVE_PAYLOAD_LEN);
    CHECK(save_encode(&d, 1, buf, len - 1) == 0);
    CHECK(save_decode(buf, len, &out, &seq) == SAVE_OK && same(&d, &out) && seq == 42);

    /* every truncation is rejected without reading past the end (ASan) */
    for (size_t l = 0; l < len; l++) {
        CHECK(save_decode(buf, l, &out, NULL) != SAVE_OK);
    }
    /* every single bit flip is caught */
    int caught = 0;
    for (size_t i = 0; i < len; i++) {
        for (int bit = 0; bit < 8; bit++) {
            buf[i] ^= (uint8_t)(1u << bit);
            caught += save_decode(buf, len, &out, NULL) != SAVE_OK;
            buf[i] ^= (uint8_t)(1u << bit);
        }
    }
    CHECK(caught == (int)len * 8);

    uint8_t erased[SAVE_RECORD_MAX];
    memset(erased, 0xFF, sizeof(erased));
    CHECK(save_decode(erased, sizeof(erased), &out, NULL) == SAVE_EMPTY);

    /* unknown major version: not understood */
    uint8_t v2[SAVE_RECORD_MAX];
    memcpy(v2, buf, len);
    v2[4] = 2;
    reseal(v2);
    CHECK(save_decode(v2, len, &out, NULL) == SAVE_INVALID);

    /* a newer firmware appended fields: the known part is read, the tail ignored */
    uint8_t longer[SAVE_RECORD_MAX];
    memset(longer, 0, sizeof(longer));
    memcpy(longer, buf, len);
    longer[6] = SAVE_PAYLOAD_LEN + 20;
    reseal(longer);
    CHECK(save_decode(longer, len + 20, &out, NULL) == SAVE_OK && same(&d, &out));
    CHECK(save_decode(longer, len + 19, &out, NULL) == SAVE_INVALID); /* tail cut off */

    /* a record of the first v1 layout (84-byte payload) still loads; the teeth fields are 0 */
    uint8_t old[SAVE_RECORD_MAX];
    memcpy(old, buf, SAVE_HEADER_LEN + SAVE_PAYLOAD_V1_LEN);
    old[6] = SAVE_PAYLOAD_V1_LEN;
    reseal(old);
    CHECK(save_decode(old, SAVE_HEADER_LEN + SAVE_PAYLOAD_V1_LEN, &out, NULL) == SAVE_OK);
    CHECK(out.pet.teeth_due == 0 && out.pet.meal_apples == 0 && out.pet.meal_window_utc == 0 &&
          out.pet.unhatched == 0 && out.pet.hatch_utc == 0);
    /* a record from the morning (96-byte payload): teeth fields read, hatch time unknown */
    uint8_t mid[SAVE_RECORD_MAX];
    memcpy(mid, buf, SAVE_HEADER_LEN + 96);
    mid[6] = 96;
    reseal(mid);
    CHECK(save_decode(mid, SAVE_HEADER_LEN + 96, &out, NULL) == SAVE_OK);
    CHECK(out.pet.teeth_due == d.pet.teeth_due && out.pet.hatch_utc == 0);
    CHECK(out.pet.need[0] == d.pet.need[0] && out.saved_utc == d.saved_utc);
    CHECK(out.pet.stars == 0 && out.pet.themes == 0 && out.pet.theme == PET_THEME_CLASSIC);
    /* a record with the hatch time (104-byte payload): stars and themes start at 0 */
    memcpy(mid, buf, SAVE_HEADER_LEN + 104);
    mid[6] = 104;
    reseal(mid);
    CHECK(save_decode(mid, SAVE_HEADER_LEN + 104, &out, NULL) == SAVE_OK);
    CHECK(out.pet.hatch_utc == d.pet.hatch_utc && out.pet.stars == 0 && out.pet.star_pending == 0 &&
          out.pet.theme_day == 0);
    /* a record with stars and themes (116-byte payload): the stage is unknown (0) */
    memcpy(mid, buf, SAVE_HEADER_LEN + 116);
    mid[6] = 116;
    reseal(mid);
    CHECK(save_decode(mid, SAVE_HEADER_LEN + 116, &out, NULL) == SAVE_OK);
    CHECK(out.pet.stars == d.pet.stars && out.pet.theme_day == d.pet.theme_day &&
          out.pet.grown == 0 && out.pet.teeth_eve == 0);
    /* a record with the stage (120-byte payload): no PIN */
    memcpy(mid, buf, SAVE_HEADER_LEN + 120);
    mid[6] = 120;
    reseal(mid);
    CHECK(save_decode(mid, SAVE_HEADER_LEN + 120, &out, NULL) == SAVE_OK);
    CHECK(out.pet.grown == d.pet.grown && !out.settings.pin_on && out.settings.pin == 0);
    /* a record with the PIN (124-byte payload): the star diary starts empty */
    memcpy(mid, buf, SAVE_HEADER_LEN + 124);
    mid[6] = 124;
    reseal(mid);
    CHECK(save_decode(mid, SAVE_HEADER_LEN + 124, &out, NULL) == SAVE_OK);
    CHECK(out.settings.pin == d.settings.pin && out.pet.day_sad_min == 0 &&
          out.pet.day_sad_needs == 0 && out.pet.diary[0].flags == 0 && out.pet.diary[0].day == 0);

    /* a record with the diary (198-byte payload): orange, one change on theme_day */
    memcpy(mid, buf, SAVE_HEADER_LEN + 198);
    mid[6] = 198;
    reseal(mid);
    CHECK(save_decode(mid, SAVE_HEADER_LEN + 198, &out, NULL) == SAVE_OK);
    CHECK(out.pet.theme_day != 0 && out.pet.theme_changes == 1 &&
          out.pet.color == PET_COLOR_ORANGE);
    memset(mid + SAVE_HEADER_LEN + 112, 0, 4); /* never changed */
    reseal(mid);
    CHECK(save_decode(mid, SAVE_HEADER_LEN + 198, &out, NULL) == SAVE_OK &&
          out.pet.theme_changes == 0);

    /* the colours of 2026-12-03 and the firmware before (after a failed update it runs again and
     * refuses a game whose theme it does not know or that is not owned) */
    for (int a = 0; a < PET_ANIMALS; a++) {
        for (int col = 0; col < PET_COLOR_COUNT; col++) {
            save_data_t w = d;
            w.pet.themes = 0x7E;
            w.pet.theme = (uint8_t)a;
            w.pet.color = (uint8_t)col;
            uint8_t r[SAVE_RECORD_MAX];
            const size_t n = save_encode(&w, 1, r, sizeof(r));
            CHECK(save_decode(r, n, &out, NULL) == SAVE_OK && out.pet.theme == a &&
                  out.pet.color == col);
            const uint8_t th = r[SAVE_HEADER_LEN + 108]; /* what the old one reads */
            CHECK(th == (a == 0 && col ? PET_THEME_BLUE + col - 1 : a));
            r[6] = 198; /* the old one saves again: its colour as a theme comes back */
            reseal(r);
            CHECK(save_decode(r, SAVE_HEADER_LEN + 198, &out, NULL) == SAVE_OK &&
                  out.pet.theme == a && out.pet.color == (a == 0 ? col : 0));
        }
    }
    /* a colour that is not known or not owned never costs the game */
    for (int v = 1; v < 256; v++) {
        save_data_t w = d;
        w.pet.themes = 1u << PET_THEME_HAMSTER;
        w.pet.theme = PET_THEME_HAMSTER;
        uint8_t r[SAVE_RECORD_MAX];
        const size_t n = save_encode(&w, 1, r, sizeof(r));
        r[SAVE_HEADER_LEN + 198] = (uint8_t)v;
        r[SAVE_HEADER_LEN + 199] = (uint8_t)v;
        reseal(r);
        CHECK(save_decode(r, n, &out, NULL) == SAVE_OK && out.pet.color == PET_COLOR_ORANGE &&
              out.pet.theme == PET_THEME_HAMSTER && out.pet.theme_changes <= PET_LOOK_CHANGES);
    }

    /* values out of range are rejected even with a correct CRC */
    static const struct {
        size_t off;
        uint8_t v;
    } bad[] = {
        {SAVE_HEADER_LEN + 3, 0x80},              /* need[0] negative */
        {SAVE_HEADER_LEN + 2, 0x02},              /* need[0] = 131072 + ... > PET_NEED_MAX */
        {SAVE_HEADER_LEN + 31, 0x80},             /* age negative */
        {SAVE_HEADER_LEN + 64, 2},                /* asleep */
        {SAVE_HEADER_LEN + 65, 2},                /* put_to_bed */
        {SAVE_HEADER_LEN + 68, 2},                /* auto_dst */
        {SAVE_HEADER_LEN + 69, 101},              /* volume */
        {SAVE_HEADER_LEN + 73, 0x06},             /* night start >= 1440 */
        {SAVE_HEADER_LEN + 75, 0x06},             /* night end >= 1440 */
        {SAVE_HEADER_LEN + 71, 0x04},             /* offset 1024+ minutes */
        {SAVE_HEADER_LEN + 84, 2},                /* teeth_due */
        {SAVE_HEADER_LEN + 86, 2},                /* unhatched */
        {SAVE_HEADER_LEN + 106, 0x80},            /* themes: unknown theme bit */
        {SAVE_HEADER_LEN + 108, PET_THEME_COUNT}, /* theme out of range */
        {SAVE_HEADER_LEN + 109, PET_STAR_PENDING_MAX + 1}, /* star_pending */
        {SAVE_HEADER_LEN + 108, PET_THEME_BLUE},      /* selected but not unlocked (sample 3) */
        {SAVE_HEADER_LEN + 110, 2},                   /* day_sad */
        {SAVE_HEADER_LEN + 111, 2},                   /* day_cared */
        {SAVE_HEADER_LEN + 116, PET_STAGE_COUNT + 1}, /* grown */
        {SAVE_HEADER_LEN + 120, 2},                   /* pin_on */
        {SAVE_HEADER_LEN + 123, 0x28},                /* pin 10240 > 9999 */
        {SAVE_HEADER_LEN + 125, 0x06},                /* day_sad_min >= 1440 */
        {SAVE_HEADER_LEN + 133, 0x06},                /* diary[0].sad_min >= 1440 */
        {SAVE_HEADER_LEN + 134, 0x20},                /* diary[0].flags: unknown bit */
        {SAVE_HEADER_LEN + 136, 0x10},                /* diary[0].low_needs: no such need */
        {SAVE_HEADER_LEN + 188, 1},                   /* diary[6] empty but has a day */
        {SAVE_HEADER_LEN + 195, 1},                   /* diary[6] empty but has needs */
    };
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        uint8_t r[SAVE_RECORD_MAX];
        memcpy(r, buf, len);
        r[bad[i].off] = bad[i].v;
        reseal(r);
        if (save_decode(r, len, &out, NULL) != SAVE_INVALID) {
            printf("  bad value case %zu accepted\n", i);
            failures++;
        }
    }
}

static void test_slots(void)
{
    static fake_flash_t ff;
    fresh(&ff);
    const save_flash_t f = flash_of(&ff);
    save_slots_t sl;
    save_data_t out;
    CHECK(save_load(&f, &sl, &out) == SAVE_EMPTY && sl.newest == -1);

    for (int k = 1; k <= 5; k++) {
        const save_data_t d = sample(k);
        CHECK(save_store(&f, &sl, &d) == SAVE_OK);
        CHECK(sl.newest == (k - 1) % 2 && sl.seq == (uint32_t)k); /* A, B, A, ... */
        save_slots_t again;
        CHECK(save_load(&f, &again, &out) == SAVE_OK && same(&d, &out));
        CHECK(again.newest == sl.newest && again.seq == sl.seq);
    }

    /* the newest slot is damaged: the previous record is used, and the next store replaces the
     * damaged slot instead of the good one */
    ff.mem[(size_t)sl.newest * SECTOR + SAVE_HEADER_LEN + 5] ^= 0x10;
    const save_data_t prev = sample(4);
    CHECK(save_load(&f, &sl, &out) == SAVE_OK && same(&prev, &out) && sl.seq == 4);
    const save_data_t d6 = sample(6);
    CHECK(save_store(&f, &sl, &d6) == SAVE_OK && sl.seq == 5);
    CHECK(save_load(&f, &sl, &out) == SAVE_OK && same(&d6, &out));

    /* reset */
    CHECK(save_erase_all(&f, &sl) == SAVE_OK);
    CHECK(save_load(&f, &sl, &out) == SAVE_EMPTY);

    /* sequence numbers wrap around */
    fresh(&ff);
    uint8_t rec[SAVE_RECORD_MAX];
    const save_data_t old = sample(7), young = sample(8);
    save_encode(&old, 0xFFFFFFFFu, rec, sizeof(rec));
    memcpy(ff.mem, rec, SAVE_HEADER_LEN + SAVE_PAYLOAD_LEN);
    save_encode(&young, 0, rec, sizeof(rec));
    memcpy(ff.mem + SECTOR, rec, SAVE_HEADER_LEN + SAVE_PAYLOAD_LEN);
    CHECK(save_load(&f, &sl, &out) == SAVE_OK && same(&young, &out) && sl.newest == 1);

    /* read errors */
    ff.dead = true;
    CHECK(save_load(&f, &sl, &out) == SAVE_IO);
    const save_flash_t none = {&ff, 64, ff_read, ff_erase, ff_write}; /* sector too small */
    CHECK(save_load(&none, &sl, &out) == SAVE_INVALID);
}

/* DoD phase 7: power lost while writing. Cut the power after every possible number of byte
 * operations of one store; after the "reboot" the old or the new record must load, never
 * anything else, and saving must work again. */
static void test_power_loss(void)
{
    static fake_flash_t ff;
    const save_flash_t f = flash_of(&ff);
    const save_data_t a = sample(11), b = sample(12), c = sample(13);
    for (int first_slot_used = 0; first_slot_used < 2; first_slot_used++) {
        /* measure one full store */
        fresh(&ff);
        save_slots_t sl;
        save_data_t out;
        save_load(&f, &sl, &out);
        for (int i = 0; i <= first_slot_used; i++) {
            save_store(&f, &sl, &a);
        }
        const long before = ff.ops;
        save_store(&f, &sl, &b);
        const long total = ff.ops - before;
        CHECK(total == SECTOR + SAVE_HEADER_LEN + SAVE_PAYLOAD_LEN);

        int got_old = 0, got_new = 0;
        for (long cut = 0; cut <= total; cut++) {
            fresh(&ff);
            save_load(&f, &sl, &out);
            for (int i = 0; i <= first_slot_used; i++) {
                save_store(&f, &sl, &a);
            }
            ff.budget = cut;
            const save_status_t st = save_store(&f, &sl, &b);
            CHECK((st == SAVE_OK) == (cut == total));

            ff.budget = -1; /* reboot */
            ff.dead = false;
            save_slots_t boot;
            const save_status_t ld = save_load(&f, &boot, &out);
            const bool is_old = ld == SAVE_OK && same(&out, &a);
            const bool is_new = ld == SAVE_OK && same(&out, &b);
            if (!is_old && !is_new) {
                printf("  power cut after %ld of %ld ops: neither old nor new record\n", cut,
                       total);
                failures++;
            }
            got_old += is_old;
            got_new += is_new;
            CHECK(save_store(&f, &boot, &c) == SAVE_OK);
            CHECK(save_load(&f, &boot, &out) == SAVE_OK && same(&out, &c));
        }
        /* old until the header is (nearly) complete; a half-written last byte may by chance
         * already hold the right value, as on real flash */
        CHECK(got_new >= 1 && got_old >= total - 1 && got_old + got_new == total + 1);
    }
}

/* A worn flash (ADR 0019, step 11): a bit that stays 1 makes the read-back differ from what
 * was written. The store must report it and the previous record must stay the newest. */
static int stuck_write(void *ctx, uint32_t off, const void *buf, size_t len)
{
    const int rc = ff_write(ctx, off, buf, len);
    fake_flash_t *f = ctx;
    if (rc == 0 && off + len > SECTOR + SAVE_HEADER_LEN + 20 &&
        off <= SECTOR + SAVE_HEADER_LEN + 20) {
        f->mem[SECTOR + SAVE_HEADER_LEN + 20] |= 0x01; /* slot B, a payload byte: bit stuck */
    }
    return rc;
}

static int failing_erase(void *ctx, uint32_t off, size_t len)
{
    (void)ctx;
    (void)off;
    (void)len;
    return -1;
}

static void test_bad_flash(void)
{
    static fake_flash_t ff;
    fresh(&ff);
    save_flash_t f = flash_of(&ff);
    save_slots_t slots = {.newest = -1};
    const save_data_t a = sample(3), b = sample(4);
    CHECK(save_store(&f, &slots, &a) == SAVE_OK); /* slot A */
    f.write = stuck_write;
    CHECK(save_store(&f, &slots, &b) == SAVE_IO); /* slot B reads back wrong */
    CHECK(slots.newest == 0);
    save_slots_t again = {.newest = -1};
    save_data_t got;
    CHECK(save_load(&f, &again, &got) == SAVE_OK && again.newest == 0);
    CHECK(got.pet.need[0] == a.pet.need[0] && got.pet.stars == a.pet.stars);
    /* erasing everything when the flash refuses: reported, and the slots forget their state */
    f.erase = failing_erase;
    CHECK(save_erase_all(&f, &slots) == SAVE_IO);
    CHECK(slots.newest == -1 && slots.seq == 0);
    /* nonsense arguments */
    CHECK(save_store(NULL, &slots, &a) == SAVE_INVALID);
    CHECK(save_store(&f, NULL, &a) == SAVE_INVALID);
    CHECK(save_store(&f, &slots, NULL) == SAVE_INVALID);
    CHECK(save_erase_all(NULL, &slots) == SAVE_INVALID);
    CHECK(save_erase_all(&f, NULL) == SAVE_INVALID);
}

/* Every frozen sample save of a shipped version (ADR 0021) still loads: decoded, it holds the
 * sample's values, and written again by today's encoder its old bytes come out unchanged (new
 * fields appended). Add a line for every release: make -C tests fixture VERSION=... */
/* one release per line, tools/release.sh adds them */
/* clang-format off */
static const char *const k_fixtures[] = {
    "fixtures/saves/v0.9.0.bin",
    "fixtures/saves/v0.10.0.bin",
    "fixtures/saves/v0.11.0.bin",
    "fixtures/saves/v0.11.1.bin",
    "fixtures/saves/v0.12.0.bin",
    "fixtures/saves/v0.13.0.bin",
    "fixtures/saves/v0.14.0.bin",
    "fixtures/saves/v0.15.0.bin",
    "fixtures/saves/v0.16.0.bin",
    "fixtures/saves/v0.16.1.bin",
    "fixtures/saves/v0.17.0.bin",
    "fixtures/saves/v0.18.0.bin",
    "fixtures/saves/v0.18.1.bin",
    "fixtures/saves/v0.18.2.bin",
    "fixtures/saves/v0.19.0.bin",
};
/* clang-format on */

static void test_save_fixtures(void)
{
    save_data_t want;
    save_sample(&want);
    for (size_t i = 0; i < sizeof(k_fixtures) / sizeof(k_fixtures[0]); i++) {
        uint8_t old[SAVE_RECORD_MAX];
        FILE *f = fopen(k_fixtures[i], "rb");
        CHECK(f != NULL);
        if (!f) {
            continue;
        }
        const size_t n = fread(old, 1, sizeof(old), f);
        fclose(f);
        save_data_t got;
        uint32_t seq = 0;
        CHECK(save_decode(old, n, &got, &seq) == SAVE_OK);
        /* the values (fields of that version; a later one adds its new fields' defaults here) */
        for (int k = 0; k < PET_NEED_COUNT; k++) {
            CHECK(got.pet.need[k] == want.pet.need[k]);
        }
        CHECK(got.pet.last_utc == want.pet.last_utc && got.pet.age_s == want.pet.age_s);
        CHECK(got.pet.asleep == want.pet.asleep && got.pet.teeth_due == want.pet.teeth_due);
        CHECK(got.pet.hatch_utc == want.pet.hatch_utc && got.pet.stars == want.pet.stars);
        CHECK(got.pet.themes == want.pet.themes && got.pet.theme == want.pet.theme);
        CHECK(got.pet.color == PET_COLOR_ORANGE); /* since 2026-12-03 */
        /* stored since v0.19.0; before: changed on theme_day, once by the old rule */
        CHECK(got.pet.theme_changes ==
              (old[6] + (old[7] << 8) >= 200 ? want.pet.theme_changes : 1));
        CHECK(got.pet.grown == want.pet.grown && got.pet.theme_day == want.pet.theme_day);
        CHECK(got.settings.night_start_min == want.settings.night_start_min &&
              got.settings.volume == want.settings.volume && !got.settings.pin_on);
        CHECK(got.settings.lang == 0); /* German: every save before the language choice */
        CHECK(got.saved_utc == want.saved_utc);
        if (old[6] + (old[7] << 8) >= 198) { /* the star diary since v0.11.0 */
            CHECK(same_diary(&got.pet, &want.pet));
        } else {
            CHECK(got.pet.diary[0].flags == 0 && got.pet.day_sad_min == 0);
        }
        /* written again today: the old payload bytes unchanged, anything new appended */
        uint8_t now[SAVE_RECORD_MAX];
        const size_t m = save_encode(&got, seq, now, sizeof(now));
        CHECK(m >= n);
        CHECK(memcmp(now + SAVE_HEADER_LEN, old + SAVE_HEADER_LEN, n - SAVE_HEADER_LEN) == 0);
    }
}

/* The language (2026-11-05) sits in the byte after pin_on, reserved and 0 before: old saves are
 * German. An unknown language (a later firmware's third one) is German too, not a lost game. */
static void test_language(void)
{
    uint8_t buf[SAVE_RECORD_MAX];
    save_data_t d = sample(1), out;
    CHECK(d.settings.lang == 1);
    const size_t len = save_encode(&d, 7, buf, sizeof(buf));
    CHECK(buf[SAVE_HEADER_LEN + 121] == 1);
    CHECK(save_decode(buf, len, &out, NULL) == SAVE_OK && out.settings.lang == 1);
    buf[SAVE_HEADER_LEN + 121] = 0;
    reseal(buf);
    CHECK(save_decode(buf, len, &out, NULL) == SAVE_OK && out.settings.lang == 0);
    buf[SAVE_HEADER_LEN + 121] = 7;
    reseal(buf);
    CHECK(save_decode(buf, len, &out, NULL) == SAVE_OK && out.settings.lang == 0);
    CHECK(out.pet.age_s == d.pet.age_s && out.settings.pin == d.settings.pin);
}

void test_save(void)
{
    test_save_fixtures();
    test_language();
    test_format();
    test_slots();
    test_power_loss();
    test_bad_flash();
}
