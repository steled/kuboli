#include "board_sd.h"

#include <dirent.h>
#include <string.h>

#include "board_pins.h"
#include "driver/sdmmc_host.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

static sdmmc_card_t *s_card;

esp_err_t board_sd_mount(board_sd_info_t *info)
{
    if (!s_card) {
        /* The card may hold user data: never format, even if mounting fails. */
        const esp_vfs_fat_sdmmc_mount_config_t mount_cfg = {
            .format_if_mount_failed = false,
            .max_files = 4,
            .allocation_unit_size = 16 * 1024,
        };
        const sdmmc_host_t host = SDMMC_HOST_DEFAULT();
        sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
        slot.clk = BOARD_SD_CLK;
        slot.cmd = BOARD_SD_CMD;
        slot.d0 = BOARD_SD_D0;
        slot.width = 1;
        esp_err_t err =
            esp_vfs_fat_sdmmc_mount(BOARD_SD_MOUNT_POINT, &host, &slot, &mount_cfg, &s_card);
        if (err != ESP_OK) {
            s_card = NULL;
            return err;
        }
    }
    if (info) {
        memset(info, 0, sizeof(*info));
        info->capacity_bytes = (uint64_t)s_card->csd.capacity * s_card->csd.sector_size;
        strncpy(info->name, s_card->cid.name, sizeof(info->name) - 1);
        DIR *dir = opendir(BOARD_SD_MOUNT_POINT);
        if (dir) {
            while (readdir(dir)) {
                info->root_entries++;
            }
            closedir(dir);
        }
    }
    return ESP_OK;
}
