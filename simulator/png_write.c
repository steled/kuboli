/* Minimal PNG writer (8-bit RGB) so the headless simulator needs no image library: deflate by
 * zlib, or stored blocks without it (32-bit test build). Byte-for-byte reproducible. */
#include "png_write.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef KUBOLI_SIM_ZLIB
#include <zlib.h>
#endif

static uint32_t crc_table[256];

static void crc_init(void)
{
    for (uint32_t n = 0; n < 256; n++) {
        uint32_t c = n;
        for (int k = 0; k < 8; k++) {
            c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        }
        crc_table[n] = c;
    }
}

static uint32_t crc(uint32_t c, const uint8_t *buf, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        c = crc_table[(c ^ buf[i]) & 0xFF] ^ (c >> 8);
    }
    return c;
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static void chunk(FILE *f, const char *type, const uint8_t *data, uint32_t len)
{
    uint8_t hdr[8];
    put32(hdr, len);
    memcpy(hdr + 4, type, 4);
    fwrite(hdr, 1, 8, f);
    if (len) {
        fwrite(data, 1, len, f);
    }
    uint32_t c = crc(0xFFFFFFFFu, (const uint8_t *)type, 4);
    c = (len ? crc(c, data, len) : c) ^ 0xFFFFFFFFu;
    uint8_t t[4];
    put32(t, c);
    fwrite(t, 1, 4, f);
}

int png_write_rgb(const char *path, const uint8_t *rgb, uint32_t w, uint32_t h)
{
    crc_init();
    const size_t raw_len = (size_t)h * (1 + (size_t)w * 3);
    uint8_t *raw = malloc(raw_len);
    if (!raw) {
        return -1;
    }
    for (uint32_t y = 0; y < h; y++) {
        raw[y * (1 + w * 3)] = 0; /* filter: none */
        memcpy(raw + y * (1 + w * 3) + 1, rgb + (size_t)y * w * 3, (size_t)w * 3);
    }
#ifdef KUBOLI_SIM_ZLIB
    uLongf z_len = compressBound((uLong)raw_len);
    uint8_t *z = malloc(z_len);
    if (!z || compress2(z, &z_len, raw, (uLong)raw_len, 6) != Z_OK) {
        free(raw);
        free(z);
        return -1;
    }
    const size_t o = z_len;

#else /* the 32-bit test build has no zlib: stored (uncompressed) deflate blocks */
    const size_t blocks = (raw_len + 65534) / 65535;
    uint8_t *z = malloc(2 + raw_len + blocks * 5 + 4);
    if (!z) {
        free(raw);
        return -1;
    }
    size_t o = 0;
    z[o++] = 0x78; /* zlib header, no compression */
    z[o++] = 0x01;
    uint32_t a = 1, b = 0;
    for (size_t pos = 0; pos < raw_len;) {
        const size_t n = raw_len - pos > 65535 ? 65535 : raw_len - pos;
        z[o++] = pos + n == raw_len ? 1 : 0;
        z[o++] = (uint8_t)n;
        z[o++] = (uint8_t)(n >> 8);
        z[o++] = (uint8_t)~n;
        z[o++] = (uint8_t)(~n >> 8);
        memcpy(z + o, raw + pos, n);
        for (size_t i = 0; i < n; i++) {
            a = (a + raw[pos + i]) % 65521;
            b = (b + a) % 65521;
        }
        o += n;
        pos += n;
    }
    put32(z + o, (b << 16) | a);
    o += 4;
#endif

    FILE *f = fopen(path, "wb");
    if (!f) {
        free(raw);
        free(z);
        return -1;
    }
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    fwrite(sig, 1, 8, f);
    uint8_t ihdr[13];
    put32(ihdr, w);
    put32(ihdr + 4, h);
    ihdr[8] = 8;  /* bit depth */
    ihdr[9] = 2;  /* RGB */
    ihdr[10] = 0; /* deflate */
    ihdr[11] = 0;
    ihdr[12] = 0;
    chunk(f, "IHDR", ihdr, 13);
    chunk(f, "IDAT", z, (uint32_t)o);
    chunk(f, "IEND", NULL, 0);
    int rc = fclose(f);
    free(raw);
    free(z);
    return rc == 0 ? 0 : -1;
}
