#ifndef BOARD_AUDIO_H
#define BOARD_AUDIO_H

#include <stdint.h>

#include "esp_err.h"

/* Speaker output: ES8311 + NS4150B via esp_codec_dev (ADR 0014). Mono, 16 bit. */

/* Volume tuned on the device with a -12 dBFS test tone (docs/hardware.md): 80 borderline quiet,
 * 90 comfortable, 100 still acceptable. Sound assets must not exceed -12 dBFS, otherwise the
 * same setting is louder than tested (child safety, ADR 0014). */
#define BOARD_AUDIO_DEFAULT_VOLUME 90
#define BOARD_AUDIO_MAX_VOLUME 100

/* Sets up I2S (TX), the ES8311 and the amplifier. Requires board_i2c_init(). */
esp_err_t board_audio_init(uint32_t sample_rate_hz);

/* Volume 0..100, clamped to BOARD_AUDIO_MAX_VOLUME. */
esp_err_t board_audio_set_volume(int volume);

/* Plays a sine tone, blocking for duration_ms. Opens the audio path if needed. */
esp_err_t board_audio_tone(uint16_t freq_hz, uint16_t duration_ms);

/* Plays a recording, blocking until done: mono, 16 bit, at the rate given to board_audio_init().
 * Samples beyond -12 dBFS are clipped to it. Opens the audio path if needed. */
esp_err_t board_audio_pcm(const int16_t *pcm, uint32_t samples);

/* Closes the audio path after a sequence of tones: I2S off (light sleep possible again), codec
 * and amplifier off. The next tone opens it again (a few ms of I2C). */
void board_audio_idle(void);

#endif
