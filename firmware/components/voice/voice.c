#include "voice.h"

#include <stdlib.h>
#include <string.h>

#include "board_audio.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mn_iface.h"
#include "esp_mn_models.h"
#include "esp_mn_speech_commands.h"
#include "esp_pm.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "model_path.h"

static const char *TAG = "voice";

/* German through the English model (ADR 0029): the German words spelled as English sounds, next
 * to the English phrases; the runtime G2P turns every spelling into phonemes. Tuned on device 2,
 * results in docs/voice.md. */
static const struct {
    voice_command_t cmd;
    const char *text;
} k_phrases[] = {
    {VOICE_GOOD_NIGHT, "good night"},      {VOICE_GOOD_NIGHT, "gooteh nakt"},
    {VOICE_GOOD_NIGHT, "goota nakt"},      {VOICE_GOOD_NIGHT, "gooter nakht"},
    {VOICE_GOOD_MORNING, "good morning"},  {VOICE_GOOD_MORNING, "gooten morgen"},
    {VOICE_GOOD_MORNING, "gooten morgan"}, {VOICE_GOOD_MORNING, "gootn morgn"},
};

static const esp_mn_iface_t *s_mn;
static model_iface_data_t *s_model;
static int16_t *s_buf;
static int s_chunk; /* samples per detect() call */
/* The first trial (2026-12-12): a frame took 30-36 ms for its 32 ms, the CPU at 100 % and the
 * task watchdog fired twice in ten listens (once for the core drawing the screen). The CPU ran
 * at its power-saving clock. Now: full clock while listening and one tick for the idle task
 * after every frame. */
static esp_pm_lock_handle_t s_cpu_lock;

esp_err_t voice_init(void)
{
    if (s_model) {
        return ESP_OK;
    }
    srmodel_list_t *models = esp_srmodel_init("model");
    if (!models) {
        ESP_LOGE(TAG, "no models in the partition \"model\"");
        return ESP_ERR_NOT_FOUND;
    }
    char *name = esp_srmodel_filter(models, ESP_MN_PREFIX, ESP_MN_ENGLISH);
    if (!name) {
        ESP_LOGE(TAG, "no English MultiNet model");
        return ESP_ERR_NOT_FOUND;
    }
    s_mn = esp_mn_handle_from_name(name);
    /* duration: the longest a phrase may take, in ms */
    s_model = s_mn->create(name, 6000);
    if (!s_model) {
        return ESP_ERR_NO_MEM;
    }
    /* no switch_loader_mode(): MultiNet7 leaves it NULL (a boot loop on device 2, 2026-12-12) */
    esp_err_t err = esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX, 0, "voice", &s_cpu_lock);
    if (err != ESP_OK && err != ESP_ERR_NOT_SUPPORTED) {
        return err;
    }
    if (esp_mn_commands_alloc(s_mn, s_model) != ESP_OK) {
        return ESP_ERR_NO_MEM;
    }
    for (size_t i = 0; i < sizeof(k_phrases) / sizeof(k_phrases[0]); i++) {
        esp_mn_commands_add(k_phrases[i].cmd, k_phrases[i].text);
    }
    esp_mn_error_t *errs = esp_mn_commands_update();
    if (errs && errs->num > 0) {
        for (int i = 0; i < errs->num; i++) {
            ESP_LOGW(TAG, "phrase refused: %s", errs->phrases[i]->string);
        }
    }
    esp_mn_active_commands_print();
    s_chunk = s_mn->get_samp_chunksize(s_model);
    s_buf = heap_caps_calloc((size_t)s_chunk, sizeof(int16_t), MALLOC_CAP_INTERNAL);
    if (!s_buf) {
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "model %s, %d Hz, %d samples per frame", name, s_mn->get_samp_rate(s_model),
             s_chunk);
    return ESP_OK;
}

voice_command_t voice_listen(int timeout_ms, float *prob)
{
    *prob = 0;
    if (!s_model || board_mic_open() != ESP_OK) {
        return VOICE_NONE;
    }
    if (s_cpu_lock) {
        esp_pm_lock_acquire(s_cpu_lock);
    }
    s_mn->clean(s_model);
    voice_command_t heard = VOICE_NONE;
    int rate = s_mn->get_samp_rate(s_model);
    int frames = timeout_ms * (rate / 1000) / s_chunk;
    /* the trial's measurements (docs/voice.md): how long one frame takes, against its 32 ms */
    int64_t busy_us = 0, max_us = 0, read_us = 0;
    int done = 0;
    for (int f = 0; f < frames; f++) {
        const int64_t t0 = esp_timer_get_time();
        if (board_mic_read(s_buf, (size_t)s_chunk) != ESP_OK) {
            ESP_LOGW(TAG, "microphone read failed");
            break;
        }
        const int64_t t1 = esp_timer_get_time();
        esp_mn_state_t st = s_mn->detect(s_model, s_buf);
        const int64_t d = esp_timer_get_time() - t1;
        read_us += t1 - t0;
        busy_us += d;
        max_us = d > max_us ? d : max_us;
        done++;
        vTaskDelay(1); /* the idle task's turn (task watchdog); the I2S DMA keeps the samples */
        if (st == ESP_MN_STATE_DETECTED) {
            esp_mn_results_t *r = s_mn->get_results(s_model);
            for (int i = 0; i < r->num; i++) {
                ESP_LOGI(TAG, "VOICE result %d: command %d phrase %d prob %.3f", i,
                         r->command_id[i], r->phrase_id[i], (double)r->prob[i]);
            }
            ESP_LOGI(TAG, "VOICE string \"%s\"", r->string); /* which spelling was heard */
            if (r->num > 0) {
                heard = (voice_command_t)r->command_id[0];
                *prob = r->prob[0];
            }
            break;
        }
        if (st == ESP_MN_STATE_TIMEOUT) {
            break;
        }
    }
    board_mic_close();
    if (s_cpu_lock) {
        esp_pm_lock_release(s_cpu_lock);
    }
    ESP_LOGI(TAG,
             "VOICE frames %d, detect avg %lld us max %lld us, waiting for samples avg %lld us",
             done, done ? busy_us / done : 0, max_us, done ? read_us / done : 0);
    memset(s_buf, 0, (size_t)s_chunk * sizeof(int16_t)); /* nothing of the voice stays */
    ESP_LOGI(TAG, "VOICE heard %d prob %.3f", (int)heard, (double)*prob);
    return heard;
}
