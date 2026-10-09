#ifndef PET_CORE_H
#define PET_CORE_H

#include <stdint.h>

/* Platform independent game core. No ESP-IDF dependency; time is passed in (UTC seconds). */

int pet_core_api_version(void);

/* Seconds of offline time to account for: 0 if the clock went backwards, capped at max_seconds. */
int64_t pet_core_clamp_offline_seconds(int64_t last_utc, int64_t now_utc, int64_t max_seconds);

#endif
