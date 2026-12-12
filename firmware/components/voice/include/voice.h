#ifndef VOICE_H
#define VOICE_H

#include <stdbool.h>

#include "esp_err.h"

/* The voice trial (ADR 0029, a developer build on device 2 only): MultiNet7 (ESP-SR, English
 * model) listens only after a key press, for a few seconds, without a wake word. The samples go
 * straight from the microphone into the recogniser and are never stored. */

typedef enum {
    VOICE_NONE = 0,
    VOICE_GOOD_NIGHT = 1,
    VOICE_GOOD_MORNING = 2,
} voice_command_t;

/* Loads the model from the "model" partition and the command list. Once, after
 * board_audio_init(). */
esp_err_t voice_init(void);

/* Listens for up to timeout_ms (blocking): microphone on, recognise, microphone off. Returns the
 * command heard or VOICE_NONE; *prob gets the recogniser's probability (0 if nothing). Logs every
 * result for the trial's measurements. */
voice_command_t voice_listen(int timeout_ms, float *prob);

#endif
