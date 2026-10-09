#include "pet_core.h"

int pet_core_api_version(void)
{
    return 1;
}

int64_t pet_core_clamp_offline_seconds(int64_t last_utc, int64_t now_utc, int64_t max_seconds)
{
    if (now_utc <= last_utc || max_seconds <= 0) {
        return 0;
    }
    /* Unsigned subtraction is well defined and exact because now_utc > last_utc. */
    uint64_t elapsed = (uint64_t)now_utc - (uint64_t)last_utc;
    return elapsed > (uint64_t)max_seconds ? max_seconds : (int64_t)elapsed;
}
