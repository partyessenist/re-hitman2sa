#ifndef REH2_AUDIO_SOUNDLEVELS_INLINE_H
#define REH2_AUDIO_SOUNDLEVELS_INLINE_H

#include "engine/zstdlib/zmath.h"

// These source levels use decibels. Keep the reciprocal on the two
// scales to match the order of the floating-point operations.
static inline float LevelFromAttenuation(float loss)
{
    return 1.0f / SignedPower(10.0f, loss * 0.05f);
}

static inline float VolumeFromGain(float gain)
{
    return 100.0f / SignedPower(10.0f, gain * -0.05f);
}

#endif
