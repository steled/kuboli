#include "voice.h"

#include <stdlib.h>
#include <string.h>

#include "board_audio.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mn_iface.h"
#include "esp_mn_models.h"
#include "esp_mn_speech_commands.h"
#include "model_path.h"

static const char *TAG = "voice";

/* German through the English model (ADR 0029): the German words spelled as English sounds, next
 * to the English phrases; the runtime G2P turns every spelling into phonemes. Tuned on device 2,
 * results in docs/voice.md. */
static const struct {
    voice_command_t cmd;
    const char *text;
} k_phrases[] = {
    {VOICE_GOOD_NIGHT, "good night"},
    {VOICE_GOOD_NIGHT, "gooteh nakt"},
    {VOICE_GOOD_MORNING, "good morning"},
    {VOICE_GOOD_MORNING, "gooten morgen"},
};

static const esp_mn_iface_t *s_mn;
static model_iface_data_t *s_model;
static int16_t *s_buf;
static int s_chunk; /* samples per detect() call */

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
    s_mn->clean(s_model);
    voice_command_t heard = VOICE_NONE;
    int rate = s_mn->get_samp_rate(s_model);
    int frames = timeout_ms * (rate / 1000) / s_chunk;
    for (int f = 0; f < frames; f++) {
        if (board_mic_read(s_buf, (size_t)s_chunk) != ESP_OK) {
            ESP_LOGW(TAG, "microphone read failed");
            break;
        }
        esp_mn_state_t st = s_mn->detect(s_model, s_buf);
        if (st == ESP_MN_STATE_DETECTED) {
            esp_mn_results_t *r = s_mn->get_results(s_model);
            for (int i = 0; i < r->num; i++) {
                ESP_LOGI(TAG, "VOICE result %d: command %d phrase %d prob %.3f", i,
                         r->command_id[i], r->phrase_id[i], (double)r->prob[i]);
            }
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
    memset(s_buf, 0, (size_t)s_chunk * sizeof(int16_t)); /* nothing of the voice stays */
    ESP_LOGI(TAG, "VOICE heard %d prob %.3f", (int)heard, (double)*prob);
    return heard;
}
