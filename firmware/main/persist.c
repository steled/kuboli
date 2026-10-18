#include "persist.h"

#include <string.h>

#include "esp_log.h"
#include "esp_partition.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "persist";

#define SAVE_SUBTYPE 0x40    /* partitions.csv */
#define SAVE_MIN_GAP_S 10    /* at most one write per 10 s, except settings and PWR */
#define SAVE_MAX_DIRTY_S 300 /* changes reach the flash after 5 min at the latest */
#define SAVE_TASK_PRIO 2     /* below input (5) and sound (4); flash erase takes ~50 ms */

static const esp_partition_t *s_part;
static save_flash_t s_flash;
static save_slots_t s_slots;
static int64_t (*s_now)(void);
static SemaphoreHandle_t s_lock;
static TaskHandle_t s_task;
static save_data_t s_data;
static bool s_have_data, s_dirty, s_force, s_screen_off;
static int64_t s_dirty_since_us, s_last_write_us;
static volatile uint32_t s_writes;

static int p_read(void *ctx, uint32_t off, void *buf, size_t len)
{
    return esp_partition_read(ctx, off, buf, len) == ESP_OK ? 0 : -1;
}

static int p_erase(void *ctx, uint32_t off, size_t len)
{
    return esp_partition_erase_range(ctx, off, len) == ESP_OK ? 0 : -1;
}

static int p_write(void *ctx, uint32_t off, const void *buf, size_t len)
{
    return esp_partition_write(ctx, off, buf, len) == ESP_OK ? 0 : -1;
}

bool persist_init(save_data_t *out, int64_t (*now_utc)(void))
{
    s_now = now_utc;
    s_lock = xSemaphoreCreateMutex();
    s_part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, SAVE_SUBTYPE, "save");
    if (!s_part || s_part->erase_size > s_part->size / SAVE_SLOTS) {
        ESP_LOGE(TAG, "no save partition");
        s_part = NULL;
        return false;
    }
    s_flash = (save_flash_t){(void *)s_part, s_part->size / SAVE_SLOTS, p_read, p_erase, p_write};
    const save_status_t st = save_load(&s_flash, &s_slots, out);
    ESP_LOGI(TAG, "load: %s (slot %d, seq %u)",
             st == SAVE_OK      ? "ok"
             : st == SAVE_EMPTY ? "empty, new pet"
                                : "error, new pet",
             s_slots.newest, (unsigned)s_slots.seq);
    if (st == SAVE_OK) {
        s_data = *out;
        s_have_data = true;
    }
    return st == SAVE_OK;
}

static void mark(bool force)
{
    if (!s_dirty) {
        s_dirty_since_us = esp_timer_get_time();
    }
    s_dirty = true;
    s_force |= force;
}

void persist_pet_changed(const pet_state_t *s)
{
    if (!s_lock) {
        return;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_data.pet = *s;
    s_have_data = true; /* settings alone are not saved before the pet exists */
    mark(false);
    xSemaphoreGive(s_lock);
}

void persist_settings_changed(const save_settings_t *s)
{
    if (!s_lock) {
        return;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_data.settings = *s;
    mark(true);
    xSemaphoreGive(s_lock);
    if (s_task) {
        xTaskNotifyGive(s_task);
    }
}

void persist_screen(bool on)
{
    s_screen_off = !on;
    if (!on && s_task) {
        xTaskNotifyGive(s_task);
    }
}

void persist_flush(void)
{
    if (!s_lock) {
        return;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_force |= s_dirty;
    xSemaphoreGive(s_lock);
    if (s_task) {
        xTaskNotifyGive(s_task);
    }
}

uint32_t persist_write_count(void)
{
    return s_writes;
}

static void save_task(void *arg)
{
    (void)arg;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));
        const int64_t now = esp_timer_get_time();
        save_data_t d;
        bool go = false;
        xSemaphoreTake(s_lock, portMAX_DELAY);
        if (s_dirty && s_have_data) {
            const bool gap = now - s_last_write_us >= SAVE_MIN_GAP_S * 1000000LL;
            go = s_force || (s_screen_off && gap) ||
                 now - s_dirty_since_us >= SAVE_MAX_DIRTY_S * 1000000LL;
        }
        if (go) {
            d = s_data;
            s_dirty = false;
            s_force = false;
        }
        xSemaphoreGive(s_lock);
        if (!go) {
            continue;
        }
        d.saved_utc = s_now ? s_now() : 0;
        const int64_t t0 = esp_timer_get_time();
        const save_status_t st = save_store(&s_flash, &s_slots, &d);
        s_last_write_us = esp_timer_get_time();
        if (st == SAVE_OK) {
            s_writes++;
            ESP_LOGI(TAG, "saved: slot %d, seq %u, %lld ms", s_slots.newest, (unsigned)s_slots.seq,
                     (long long)((s_last_write_us - t0) / 1000));
        } else {
            ESP_LOGE(TAG, "save failed (%d), retry later", st);
            xSemaphoreTake(s_lock, portMAX_DELAY);
            if (!s_dirty) {
                s_dirty = true;
                s_dirty_since_us = s_last_write_us; /* next try after the gap, not at once */
            }
            xSemaphoreGive(s_lock);
        }
    }
}

void persist_start(void)
{
    if (s_part && !s_task) {
        xTaskCreate(save_task, "save", 4096, NULL, SAVE_TASK_PRIO, &s_task);
    }
}
