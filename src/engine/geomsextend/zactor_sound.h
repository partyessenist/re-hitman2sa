#ifndef REH2_ZACTOR_SOUND_H
#define REH2_ZACTOR_SOUND_H

#include "engine/audio/soundengine/eventcontroller.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

// Shared six-word payload sent to scripts by the three OnSound handlers.
struct ActorSoundMessage
{
    float position[3];
    float distance;
    REF source;
    unsigned int data;

    void Set(const CEVENTCONTROLLER::Notification* sound)
    {
        vcpy(position, sound->position);
        distance = sound->distance * 0.01;
        source = sound->source;
        data = sound->data;
    }
};

#endif
