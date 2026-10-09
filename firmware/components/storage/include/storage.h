#ifndef STORAGE_H
#define STORAGE_H

#include <stddef.h>
#include <stdint.h>

/* CRC-32 (IEEE 802.3, reflected, poly 0xEDB88320) as used for save slot checksums. */
uint32_t storage_crc32(const uint8_t *data, size_t len);

#endif
