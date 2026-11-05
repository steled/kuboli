#include "update.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "board_sd.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "fwupdate.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "persist.h"
#include "texts.h"

static const char *TAG = "update";

#define NVS_NS "update"
#define KEY_TONIGHT "tonight" /* the copied version, switched to in the night rest */
#define KEY_SWITCH "switch"   /* the version a restart switched to: checked at the next boot */
#define CHUNK 4096

static char s_result[128], s_tonight[33], s_name[13];
static volatile int s_progress = 100; /* -1 only right after a failed copy */
static bool s_quiet, s_nvs;

static const char *running(void)
{
    return esp_app_get_description()->version;
}

static void set_result(const char *fmt, const char *a, const char *b)
{
    snprintf(s_result, sizeof(s_result), fmt, a, b);
    ESP_LOGI(TAG, "%s", s_result);
}

static bool nvs_get(const char *key, char *out, size_t len)
{
    nvs_handle_t h;
    out[0] = 0;
    if (!s_nvs || nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) {
        return false;
    }
    const bool ok = nvs_get_str(h, key, out, &len) == ESP_OK;
    nvs_close(h);
    return ok;
}

static void nvs_put(const char *key, const char *value)
{
    nvs_handle_t h;
    if (!s_nvs || nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) {
        return;
    }
    if (value) {
        nvs_set_str(h, key, value);
    } else {
        nvs_erase_key(h, key);
    }
    nvs_commit(h);
    nvs_close(h);
}

void update_boot(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        /* the partition was never used (Kuboli kept nothing in NVS before) */
        nvs_flash_erase();
        err = nvs_flash_init();
    }
    s_nvs = err == ESP_OK;
    ESP_LOGI(TAG, "nvs: %s", esp_err_to_name(err));
    char expected[33];
    if (nvs_get(KEY_SWITCH, expected, sizeof(expected))) {
        nvs_put(KEY_SWITCH, NULL);
        s_quiet = true; /* the update's restart: Kuboli sleeps on (ADR 0021) */
        if (strcmp(expected, running()) == 0) {
            set_result(txt(TXT_UPDATE_DONE), expected, "");
        } else { /* the new one did not start (rollback) */
            set_result(txt(TXT_UPDATE_ROLLED_BACK), expected, running());
        }
    }
    nvs_get(KEY_TONIGHT, s_tonight, sizeof(s_tonight));
}

bool update_quiet_start(void)
{
    return s_quiet;
}

const char *update_version(void)
{
    return running();
}

const char *update_result(void)
{
    return s_result[0] ? s_result : NULL;
}

static uint32_t slot_size(void)
{
    const esp_partition_t *next = esp_ota_get_next_update_partition(NULL);
    return next ? next->size : 0;
}

/* checks a file's start; version receives what it says */
static fwu_result_t check_file(FILE *f, uint32_t size, char version[33])
{
    uint8_t head[FWU_HEAD_BYTES];
    const size_t n = fread(head, 1, sizeof(head), f);
    return fwu_check(head, n, size, slot_size(), running(), version);
}

static bool is_bin(const char *name)
{
    const size_t n = strlen(name);
    return n > 4 && n < 13 && strcasecmp(name + n - 4, ".BIN") == 0;
}

int update_files(ui_update_file_t *out, int max)
{
    if (board_sd_mount(NULL) != ESP_OK) {
        return -1;
    }
    DIR *dir = opendir(BOARD_SD_MOUNT_POINT);
    if (!dir) {
        return -1;
    }
    int n = 0;
    const struct dirent *e;
    while (n < max && (e = readdir(dir)) != NULL) {
        if (e->d_type == DT_DIR || !is_bin(e->d_name)) {
            continue;
        }
        char path[32];
        snprintf(path, sizeof(path), BOARD_SD_MOUNT_POINT "/%s", e->d_name);
        struct stat st;
        FILE *f = fopen(path, "rb");
        if (!f || stat(path, &st) != 0) {
            if (f) {
                fclose(f);
            }
            continue;
        }
        ui_update_file_t *u = &out[n++];
        snprintf(u->name, sizeof(u->name), "%s", e->d_name);
        u->result = (uint8_t)check_file(f, (uint32_t)st.st_size, u->version);
        fclose(f);
        ESP_LOGI(TAG, "file %d: %s %s, %ld bytes: %s", n - 1, u->name, u->version, (long)st.st_size,
                 fwu_result_text((fwu_result_t)u->result));
    }
    closedir(dir);
    return n;
}

/* copies s_name into the free slot; s_progress 0..99 meanwhile, 100 done, -1 failed */
static void copy_task(void *arg)
{
    (void)arg;
    static uint8_t buf[CHUNK];
    char path[32], version[33];
    snprintf(path, sizeof(path), BOARD_SD_MOUNT_POINT "/%s", s_name);
    const esp_partition_t *next = esp_ota_get_next_update_partition(NULL);
    struct stat st;
    FILE *f = board_sd_mount(NULL) == ESP_OK ? fopen(path, "rb") : NULL;
    esp_ota_handle_t ota = 0;
    const char *why = NULL;
    if (!f || stat(path, &st) != 0 || !next) {
        why = txt(TXT_UPDATE_UNREADABLE);
    } else if (check_file(f, (uint32_t)st.st_size, version) != FWU_OK) {
        why = txt(TXT_UPDATE_NO_MATCH);
    } else if (fseek(f, 0, SEEK_SET) != 0 ||
               esp_ota_begin(next, (size_t)st.st_size, &ota) != ESP_OK) {
        why = txt(TXT_UPDATE_SLOT);
    }
    size_t done = 0;
    while (!why && done < (size_t)st.st_size) {
        const size_t n = fread(buf, 1, sizeof(buf), f);
        if (n == 0) {
            why = txt(TXT_UPDATE_CARD_PULLED);
        } else if (esp_ota_write(ota, buf, n) != ESP_OK) {
            why = txt(TXT_UPDATE_WRITE);
        } else {
            done += n;
            s_progress = (int)(done * 99 / (size_t)st.st_size);
        }
    }
    if (f) {
        fclose(f);
    }
    if (ota) {
        const esp_err_t err = why ? esp_ota_abort(ota) : esp_ota_end(ota);
        if (!why && err != ESP_OK) { /* checksum or SHA-256 of the image (ADR 0021) */
            why = err == ESP_ERR_OTA_VALIDATE_FAILED ? txt(TXT_UPDATE_DAMAGED)
                                                     : txt(TXT_UPDATE_VERIFY);
        }
    }
    if (why) {
        set_result(txt(TXT_UPDATE_COPY_FAILED), why, "");
        s_progress = -1;
    } else {
        ESP_LOGI(TAG, "copied %s (%s) into %s", s_name, version, next->label);
        s_progress = 100;
    }
    vTaskDelete(NULL);
}

void update_prepare(const char *name)
{
    if (s_progress >= 0 && s_progress < 100) {
        return; /* one copy at a time */
    }
    snprintf(s_name, sizeof(s_name), "%s", name);
    s_result[0] = 0;
    s_progress = 0;
    update_keep(NULL); /* the free slot is overwritten: nothing waits any more */
    if (xTaskCreate(copy_task, "update", 4096, NULL, 2, NULL) != pdPASS) {
        set_result(txt(TXT_UPDATE_COPY_FAILED), txt(TXT_UPDATE_NO_MEMORY), "");
        s_progress = -1;
    }
}

int update_progress(void)
{
    return s_progress;
}

void update_keep(const char *version)
{
    snprintf(s_tonight, sizeof(s_tonight), "%s", version ? version : "");
    nvs_put(KEY_TONIGHT, version);
}

const char *update_tonight(void)
{
    return s_tonight[0] ? s_tonight : NULL;
}

/* boots the copied firmware: the game saved, a note for the next boot, restart */
void update_switch(void)
{
    const esp_partition_t *next = esp_ota_get_next_update_partition(NULL);
    esp_app_desc_t desc;
    int ok = 0;
    if (!next || esp_ota_get_partition_description(next, &desc) != ESP_OK ||
        fwu_version_cmp(desc.version, running(), &ok) <= 0 || !ok) {
        /* never back to an older one: after an update the other slot holds the previous */
        set_result(txt(TXT_UPDATE_NOT_READY), "", "");
        return;
    }
    persist_flush();
    nvs_put(KEY_SWITCH, desc.version);
    const esp_err_t err = esp_ota_set_boot_partition(next);
    if (err != ESP_OK) {
        nvs_put(KEY_SWITCH, NULL);
        set_result(txt(TXT_UPDATE_SWITCH_FAILED), esp_err_to_name(err), "");
        return;
    }
    ESP_LOGI(TAG, "switching to %s (%s), restart", desc.version, next->label);
    vTaskDelay(pdMS_TO_TICKS(200)); /* the log line out */
    esp_restart();
}
