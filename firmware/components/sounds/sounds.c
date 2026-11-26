#include "sounds.h"

int sounds_silly_volume(int volume, int max_volume)
{
    if (volume <= 0) {
        return 0; /* muted stays muted */
    }
    const int v = volume + SOUNDS_SILLY_BOOST;
    return v > max_volume ? max_volume : v;
}
