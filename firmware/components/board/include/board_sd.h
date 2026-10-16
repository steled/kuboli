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

/* Mounts the FAT file system of the TF card (SDMMC 1-bit). Never formats the card. */
esp_err_t board_sd_mount(board_sd_info_t *info);

#endif
