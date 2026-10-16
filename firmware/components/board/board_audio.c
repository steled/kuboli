#include "board_audio.h"

#include <math.h>

#include "board_i2c.h"
#include "board_pins.h"
#include "driver/i2s_std.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"

#define I2S_PORT I2S_NUM_0
#define TONE_AMPLITUDE 8192 /* -12 dBFS, the level the volume was tuned with */
#define TONE_CHUNK 256      /* samples per write */
#define FADE_SAMPLES 160    /* short fade in/out against clicks */

static esp_codec_dev_handle_t s_dev;
static uint32_t s_rate;

esp_err_t board_audio_init(uint32_t sample_rate_hz)
{
    if (s_dev) {
        return ESP_OK;
    }
    i2c_master_bus_handle_t bus = board_i2c_bus();
    if (!bus) {
        return ESP_ERR_INVALID_STATE;
    }
    i2s_chan_handle_t tx = NULL;
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_PORT, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true;
    esp_err_t err = i2s_new_channel(&chan_cfg, &tx, NULL);
    if (err != ESP_OK) {
        return err;
    }
    const i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(sample_rate_hz),
        .slot_cfg =
            I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg =
            {
                .mclk = BOARD_I2S_MCLK,
                .bclk = BOARD_I2S_BCLK,
                .ws = BOARD_I2S_WS,
                .dout = BOARD_I2S_DOUT,
                .din = I2S_GPIO_UNUSED, /* ES7210 input follows in phase 13 */
            },
    };
    err = i2s_channel_init_std_mode(tx, &std_cfg);
    if (err == ESP_OK) {
        err = i2s_channel_enable(tx);
    }
    if (err != ESP_OK) {
        return err;
    }

    /* esp_codec_dev takes its config structs as non-const pointers */
    audio_codec_i2s_cfg_t i2s_cfg = {.port = I2S_PORT, .tx_handle = tx};
    const audio_codec_data_if_t *data_if = audio_codec_new_i2s_data(&i2s_cfg);
    audio_codec_i2c_cfg_t i2c_cfg = {
        .port = 0, .addr = ES8311_CODEC_DEFAULT_ADDR, .bus_handle = bus};
    const audio_codec_ctrl_if_t *ctrl_if = audio_codec_new_i2c_ctrl(&i2c_cfg);
    const audio_codec_gpio_if_t *gpio_if = audio_codec_new_gpio();
    if (!data_if || !ctrl_if || !gpio_if) {
        return ESP_ERR_NO_MEM;
    }
    /* Parameters as in the Waveshare BSP v2.0.1, except pa_voltage: the NS4150B is supplied
     * from VCC3V3 according to the schematic (docs/hardware.md), the BSP assumes 5.0 V. */
    es8311_codec_cfg_t es_cfg = {
        .ctrl_if = ctrl_if,
        .gpio_if = gpio_if,
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC,
        .pa_pin = BOARD_PA_EN,
        .pa_reverted = false,
        .master_mode = false,
        .use_mclk = true,
        .hw_gain = {.pa_voltage = 3.3f, .codec_dac_voltage = 3.3f},
    };
    const audio_codec_if_t *codec_if = es8311_codec_new(&es_cfg);
    if (!codec_if) {
        return ESP_FAIL;
    }
    esp_codec_dev_cfg_t dev_cfg = {
        .dev_type = ESP_CODEC_DEV_TYPE_OUT, .codec_if = codec_if, .data_if = data_if};
    s_dev = esp_codec_dev_new(&dev_cfg);
    if (!s_dev) {
        return ESP_FAIL;
    }
    esp_codec_dev_sample_info_t fs = {
        .bits_per_sample = 16, .channel = 1, .sample_rate = sample_rate_hz};
    if (esp_codec_dev_open(s_dev, &fs) != ESP_CODEC_DEV_OK) {
        return ESP_FAIL;
    }
    s_rate = sample_rate_hz;
    return board_audio_set_volume(BOARD_AUDIO_DEFAULT_VOLUME);
}

esp_err_t board_audio_set_volume(int volume)
{
    if (!s_dev) {
        return ESP_ERR_INVALID_STATE;
    }
    if (volume < 0) {
        volume = 0;
    }
    if (volume > BOARD_AUDIO_MAX_VOLUME) {
        volume = BOARD_AUDIO_MAX_VOLUME;
    }
    return esp_codec_dev_set_out_vol(s_dev, volume) == ESP_CODEC_DEV_OK ? ESP_OK : ESP_FAIL;
}

esp_err_t board_audio_tone(uint16_t freq_hz, uint16_t duration_ms)
{
    if (!s_dev || freq_hz == 0) {
        return ESP_ERR_INVALID_STATE;
    }
    int16_t buf[TONE_CHUNK];
    const uint32_t total = s_rate * duration_ms / 1000;
    const float step = 2.0f * (float)M_PI * freq_hz / (float)s_rate;
    uint32_t n = 0;
    while (n < total) {
        size_t len = 0;
        for (; len < TONE_CHUNK && n < total; len++, n++) {
            float env = 1.0f;
            if (n < FADE_SAMPLES) {
                env = (float)n / FADE_SAMPLES;
            } else if (total - n < FADE_SAMPLES) {
                env = (float)(total - n) / FADE_SAMPLES;
            }
            buf[len] = (int16_t)(TONE_AMPLITUDE * env * sinf(step * (float)n));
        }
        if (esp_codec_dev_write(s_dev, buf, (int)(len * sizeof(buf[0]))) != ESP_CODEC_DEV_OK) {
            return ESP_FAIL;
        }
    }
    return ESP_OK;
}
