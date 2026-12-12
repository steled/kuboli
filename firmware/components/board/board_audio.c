#include "board_audio.h"

#include <math.h>
#include <stdbool.h>

#include "board_i2c.h"
#include "board_pins.h"
#include "driver/i2s_std.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "sdkconfig.h"

#define I2S_PORT I2S_NUM_0
#define TONE_AMPLITUDE 8192 /* -12 dBFS, the level the volume was tuned with */
#define TONE_CHUNK 256      /* samples per write */
#define FADE_SAMPLES 160    /* short fade in/out against clicks */
#define SETTLE_MS 40        /* silence after opening: the amplifier settles, no cut-off tone */

/* Child safety (ADR 0014, README checklist): the level the volume was tried out with on the
 * device; louder tones or a higher volume must not slip in unnoticed. */
_Static_assert(TONE_AMPLITUDE <= 8192, "tones at most -12 dBFS");
_Static_assert(BOARD_AUDIO_MAX_VOLUME <= 100, "volume at most 100");

#if CONFIG_KUBOLI_MICROPHONE && !CONFIG_KUBOLI_DEV_COMMANDS
#error "the microphone only in the voice trial, a developer build (ADR 0029)"
#endif

#if !CONFIG_KUBOLI_MICROPHONE
/* The microphone lock (phase 11, ADR 0024): the linker sends every call of i2s_channel_read here,
 * also those inside esp_codec_dev (its I2S data interface links the read path although we only
 * play). Nothing reads audio; the receive channel is never created either. */
esp_err_t __wrap_i2s_channel_read(i2s_chan_handle_t handle, void *dest, size_t size,
                                  size_t *bytes_read, uint32_t timeout_ms);
esp_err_t __wrap_i2s_channel_read(i2s_chan_handle_t handle, void *dest, size_t size,
                                  size_t *bytes_read, uint32_t timeout_ms)
{
    (void)handle;
    (void)dest;
    (void)size;
    (void)timeout_ms;
    if (bytes_read) {
        *bytes_read = 0;
    }
    return ESP_ERR_NOT_SUPPORTED;
}
#endif

static esp_codec_dev_handle_t s_dev;
static uint32_t s_rate;
static bool s_open;
static int s_volume = BOARD_AUDIO_DEFAULT_VOLUME;
#if CONFIG_KUBOLI_MICROPHONE
static const audio_codec_data_if_t *s_data_if; /* shared by speaker and microphone */
static esp_codec_dev_handle_t s_mic;
static bool s_mic_open;
#endif

/* Audio is only open while sounds play (phase 8): an enabled I2S channel holds an APB_FREQ_MAX
 * power lock and keeps the chip out of light sleep (measured: 100 % of the time, ~73 mA on
 * standby); closing also switches the codec and the amplifier off. */
static esp_err_t audio_open(void)
{
    if (s_open) {
        return ESP_OK;
    }
#if CONFIG_KUBOLI_MICROPHONE
    if (s_mic_open) {
        return ESP_ERR_INVALID_STATE; /* listening: one clock for both, no sound meanwhile */
    }
#endif
    esp_codec_dev_sample_info_t fs = {.bits_per_sample = 16, .channel = 1, .sample_rate = s_rate};
    if (esp_codec_dev_open(s_dev, &fs) != ESP_CODEC_DEV_OK) {
        return ESP_FAIL;
    }
    s_open = true;
    if (esp_codec_dev_set_out_vol(s_dev, s_volume) != ESP_CODEC_DEV_OK) {
        return ESP_FAIL;
    }
    static const int16_t k_silence[TONE_CHUNK];
    for (uint32_t n = 0; n < s_rate * SETTLE_MS / 1000; n += TONE_CHUNK) {
        esp_codec_dev_write(s_dev, (void *)k_silence, sizeof(k_silence));
    }
    return ESP_OK;
}

void board_audio_idle(void)
{
    if (s_dev && s_open) {
        esp_codec_dev_close(s_dev);
        s_open = false;
    }
}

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
    i2s_chan_handle_t rx = NULL;
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_PORT, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true;
#if CONFIG_KUBOLI_MICROPHONE
    /* the voice trial (ADR 0029): duplex like the Waveshare BSP v2.0.1, one clock for both */
    esp_err_t err = i2s_new_channel(&chan_cfg, &tx, &rx);
#else
    esp_err_t err = i2s_new_channel(&chan_cfg, &tx, NULL);
#endif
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
#if CONFIG_KUBOLI_MICROPHONE
                .din = BOARD_I2S_DIN, /* ES7210 SDOUT1, voice trial only */
#else
                .din = I2S_GPIO_UNUSED, /* no receive path: the microphone lock (ADR 0024) */
#endif
            },
    };
    err = i2s_channel_init_std_mode(tx, &std_cfg); /* enabled by esp_codec_dev_open() */
    if (err == ESP_OK && rx) {
        err = i2s_channel_init_std_mode(rx, &std_cfg);
    }
    if (err != ESP_OK) {
        return err;
    }

    /* esp_codec_dev takes its config structs as non-const pointers */
    audio_codec_i2s_cfg_t i2s_cfg = {.port = I2S_PORT, .tx_handle = tx, .rx_handle = rx};
    const audio_codec_data_if_t *data_if = audio_codec_new_i2s_data(&i2s_cfg);
#if CONFIG_KUBOLI_MICROPHONE
    s_data_if = data_if;
#endif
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
    s_rate = sample_rate_hz;
    err = audio_open(); /* once, to check the codec answers; then idle until a sound plays */
    board_audio_idle();
    return err;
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
    s_volume = volume; /* applied on the next open */
    if (!s_open) {
        return ESP_OK;
    }
    return esp_codec_dev_set_out_vol(s_dev, volume) == ESP_CODEC_DEV_OK ? ESP_OK : ESP_FAIL;
}

esp_err_t board_audio_tone(uint16_t freq_hz, uint16_t duration_ms)
{
    if (!s_dev || freq_hz == 0) {
        return ESP_ERR_INVALID_STATE;
    }
    if (audio_open() != ESP_OK) {
        return ESP_FAIL;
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

#if CONFIG_KUBOLI_MICROPHONE
/* The voice trial (ADR 0029): ES7210 with the driver defaults the Waveshare BSP v2.0.1 uses
 * (MIC1 + MIC2, slave mode). Mono 16 bit at the speaker's rate: the I2S mono slot carries MIC1.
 * Speaker and microphone share one I2S clock, so the speaker is closed while listening. */
esp_err_t board_mic_open(void)
{
    if (!s_data_if) {
        return ESP_ERR_INVALID_STATE;
    }
    if (s_mic_open) {
        return ESP_OK;
    }
    board_audio_idle();
    if (!s_mic) {
        audio_codec_i2c_cfg_t i2c_cfg = {
            .port = 0, .addr = ES7210_CODEC_DEFAULT_ADDR, .bus_handle = board_i2c_bus()};
        const audio_codec_ctrl_if_t *ctrl_if = audio_codec_new_i2c_ctrl(&i2c_cfg);
        if (!ctrl_if) {
            return ESP_ERR_NO_MEM;
        }
        es7210_codec_cfg_t es_cfg = {.ctrl_if = ctrl_if};
        const audio_codec_if_t *codec_if = es7210_codec_new(&es_cfg);
        if (!codec_if) {
            return ESP_FAIL;
        }
        esp_codec_dev_cfg_t dev_cfg = {
            .dev_type = ESP_CODEC_DEV_TYPE_IN, .codec_if = codec_if, .data_if = s_data_if};
        s_mic = esp_codec_dev_new(&dev_cfg);
        if (!s_mic) {
            return ESP_FAIL;
        }
    }
    esp_codec_dev_sample_info_t fs = {.bits_per_sample = 16, .channel = 1, .sample_rate = s_rate};
    if (esp_codec_dev_open(s_mic, &fs) != ESP_CODEC_DEV_OK) {
        return ESP_FAIL;
    }
    s_mic_open = true;
    return ESP_OK;
}

esp_err_t board_mic_read(int16_t *buf, size_t samples)
{
    if (!s_mic_open) {
        return ESP_ERR_INVALID_STATE;
    }
    return esp_codec_dev_read(s_mic, buf, (int)(samples * sizeof(buf[0]))) == ESP_CODEC_DEV_OK
               ? ESP_OK
               : ESP_FAIL;
}

void board_mic_close(void)
{
    if (s_mic_open) {
        esp_codec_dev_close(s_mic); /* ES7210 powered down, I2S receive disabled */
        s_mic_open = false;
    }
}
#endif
