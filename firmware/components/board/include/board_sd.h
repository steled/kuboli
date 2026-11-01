#ifndef BOARD_SD_H
#define BOARD_SD_H

#include <stdint.h>

#include "esp_err.h"

#define BOARD_SD_MOUNT_POINT "/sdcard"

typedef struct {
    uint64_t capacity_bytes;
    uint32_t root_entries; /* files and directories in the root directory */
    char name[8];          /* card product name from CID */
} board_sd_info_t;

/* Mounts the FAT file system of the TF card (SDMMC 1-bit). Never formats the card. A card that
 * no longer answers (pulled, maybe put back) is mounted again. */
esp_err_t board_sd_mount(board_sd_info_t *info);

/* Write test: creates BOARD_SD_TEST_FILE, syncs, reads back, compares and deletes it.
 * Aborts with ESP_ERR_INVALID_STATE without touching anything if the file already exists.
 * Writes to the card: call only on purpose, not on every boot. */
#define BOARD_SD_TEST_FILE BOARD_SD_MOUNT_POINT "/KUBOLI_T.TXT"
esp_err_t board_sd_write_test(void);

#endif
