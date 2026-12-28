#ifndef REH2_SOUND_ENVIRONMENT_H
#define REH2_SOUND_ENVIRONMENT_H

#include "third_party/eax/eax-util.h"

// Provisional Windows property names. The compact record omits the two pan vectors.
struct SoundEnvironment
{
    unsigned int kind;
    unsigned int nameOffset;
    unsigned int environment;
    float environmentSize;
    float diffusion;
    int room;
    int roomHF;
    int roomLF;
    float decayTime;
    float decayHFRatio;
    float decayLFRatio;
    int reflections;
    float reflectionsDelay;
    int reverb;
    float reverbDelay;
    float echoTime;
    float echoDepth;
    float modulationTime;
    float modulationDepth;
    float airAbsorptionHF;
    float hfReference;
    float lfReference;
    float roomRolloff;
    unsigned int flags;
};

#endif
