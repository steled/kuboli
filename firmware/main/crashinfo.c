#include "crashinfo.h"

#include <string.h>

#include "esp_attr.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define CRASHINFO_MAGIC 0x4B57444Fu /* "KWDO" */
#define NOTE_LEN 96

static const char *TAG = "crashinfo";

RTC_NOINIT_ATTR static uint32_t s_magic;
RTC_NOINIT_ATTR static char s_note[NOTE_LEN];
static char s_lv_last[56];          /* the last LVGL warning or error (e.g. "No memory") */
static const char *volatile s_step; /* points to a literal in flash */
static char s_last[NOTE_LEN];

static void append(const char *text)
{
    const size_t used = strnlen(s_note, NOTE_LEN - 1);
    size_t n = strlen(text);
    if (n > NOTE_LEN - 1 - used) {
        n = NOTE_LEN - 1 - used;
    }
    memcpy(s_note + used, text, n);
    s_note[used + n] = '\0';
}

/* Compact for the admin page: task names only, without caption and CPU. */
static void note_task(void *opaque, const char *msg)
{
    (void)opaque;
    if (strncmp(msg, "Task watchdog", 13) == 0 || strncmp(msg, " (CPU", 5) == 0) {
        return;
    }
    append(strncmp(msg, "\n - ", 4) == 0 ? " " : msg);
}

/* Runs in the task watchdog ISR just before the panic (esp_task_wdt.h). */
void esp_task_wdt_isr_user_handler(void)
{
    s_note[0] = '\0';
    append("WDT hing:");
    esp_task_wdt_print_triggered_tasks(note_task, NULL, NULL);
    append(" | lief:");
    for (int c = 0; c < CONFIG_FREERTOS_NUMBER_OF_CORES; c++) {
        append(" ");
        append(pcTaskGetName(xTaskGetCurrentTaskHandleForCore(c)));
    }
    const char *step = s_step;
    if (step) {
        append(" | bei: ");
        append(step);
    }
    if (s_lv_last[0]) {
        append(" | LVGL: ");
        append(s_lv_last);
    }
    s_magic = CRASHINFO_MAGIC;
}

void crashinfo_boot(void)
{
    if (s_magic == CRASHINFO_MAGIC) {
        s_note[NOTE_LEN - 1] = '\0';
        memcpy(s_last, s_note, sizeof(s_last));
        ESP_LOGW(TAG, "before the reset: %s", s_last);
    }
    s_magic = 0;
}

void crashinfo_step(const char *step)
{
    s_step = step;
}

const char *crashinfo_last(void)
{
    return s_last;
}

/* LVGL log hook: remembers the last warning or error for the watchdog note. LVGL still prints
 * the line itself (LV_LOG_PRINTF). The text after "] " is kept, without the file and line. */
void crashinfo_lvgl_log(int level, const char *buf)
{
    if (level < 2) { /* LV_LOG_LEVEL_WARN */
        return;
    }
    const char *t = strstr(buf, "\t ");
    t = t ? t + 2 : buf;
    const char *colon = strchr(t, ':');
    t = colon && colon[1] == ' ' ? colon + 2 : t;
    size_t n = strcspn(t, "\n");
    if (n > sizeof(s_lv_last) - 1) {
        n = sizeof(s_lv_last) - 1;
    }
    memcpy(s_lv_last, t, n);
    s_lv_last[n] = '\0';
}
