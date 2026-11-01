#include "board_sd.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "board_pins.h"
#include "driver/sdmmc_host.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

static sdmmc_card_t *s_card;

esp_err_t board_sd_mount(board_sd_info_t *info)
{
    if (s_card && sdmmc_get_status(s_card) != ESP_OK) { /* pulled (and maybe put back) */
        esp_vfs_fat_sdcard_unmount(BOARD_SD_MOUNT_POINT, s_card);
        s_card = NULL;
    }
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
        snprintf(info->name, sizeof(info->name), "%.*s", (int)sizeof(info->name) - 1,
                 s_card->cid.name);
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

esp_err_t board_sd_write_test(void)
{
    static const char k_payload[] = "Kuboli TF card write test\n";
    if (!s_card) {
        return ESP_ERR_INVALID_STATE;
    }
    struct stat st;
    if (stat(BOARD_SD_TEST_FILE, &st) == 0) {
        return ESP_ERR_INVALID_STATE; /* never overwrite an existing file */
    }
    FILE *f = fopen(BOARD_SD_TEST_FILE, "wx");
    if (!f) {
        return ESP_FAIL;
    }
    size_t n = fwrite(k_payload, 1, sizeof(k_payload) - 1, f);
    int synced = fflush(f) == 0 && fsync(fileno(f)) == 0;
    fclose(f);
    esp_err_t err = (n == sizeof(k_payload) - 1 && synced) ? ESP_OK : ESP_FAIL;
    if (err == ESP_OK) {
        char back[sizeof(k_payload)] = {0};
        f = fopen(BOARD_SD_TEST_FILE, "r");
        if (!f) {
            err = ESP_FAIL;
        } else {
            size_t r = fread(back, 1, sizeof(back) - 1, f);
            fclose(f);
            if (r != sizeof(k_payload) - 1 || memcmp(back, k_payload, r) != 0) {
                err = ESP_ERR_INVALID_CRC;
            }
        }
    }
    if (unlink(BOARD_SD_TEST_FILE) != 0 && err == ESP_OK) {
        err = ESP_FAIL;
    }
    return err;
}
