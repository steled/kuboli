#ifndef PNG_WRITE_H
#define PNG_WRITE_H

#include <stdint.h>

/* Writes an 8-bit RGB image (w * h * 3 bytes, row-major). Returns 0 on success. */
int png_write_rgb(const char *path, const uint8_t *rgb, uint32_t w, uint32_t h);

#endif
