#ifndef REH2_SYNTH_LISTENER_INLINE_H
#define REH2_SYNTH_LISTENER_INLINE_H

// The DirectSound path reloads the effects pointer at each store. A
// reference parameter lets VC6 keep that pointer in a register instead.
// Both backends leave the reflection and reverb pan vectors untouched.
#define SET_LISTENER_PRESET_17(target, decay, rolloff) \
    do \
    { \
        (target).environment = 17; \
        (target).environmentSize = 100; \
        (target).diffusion = 0.27f; \
        (target).room = -1000; \
        (target).roomHF = -2500; \
        (target).roomLF = 0; \
        (target).decayTime = (decay); \
        (target).decayHFRatio = 0.21f; \
        (target).decayLFRatio = 1; \
        (target).reflections = -2780; \
        (target).reflectionsDelay = 0.3f; \
        (target).reverb = -1434; \
        (target).reverbDelay = 0.1f; \
        (target).echoTime = 0.25f; \
        (target).echoDepth = 1; \
        (target).modulationTime = 0.25f; \
        (target).modulationDepth = 0; \
        (target).airAbsorptionHF = -5; \
        (target).hfReference = 5000; \
        (target).lfReference = 250; \
        (target).roomRolloff = (rolloff); \
        (target).flags = 0x1f; \
    } while (0)

#endif
