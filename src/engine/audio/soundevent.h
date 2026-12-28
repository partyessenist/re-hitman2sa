#ifndef REH2_AUDIO_SOUNDEVENT_H
#define REH2_AUDIO_SOUNDEVENT_H

// Provisional names from the three OnSound receivers. A zero event
// on AddSound3d lets the resolved sound definition supply its type.
namespace SoundEvent
{
    enum
    {
        FromDefinition = 0,
        Shot = 1,
        Empty = 2,
        Pain = 3,
        FootStep = 4,
        Door = 5,
        Impact = 6,
        Die = 7,
        Strangulated = 8,
        SilentShot = 9,
        SilentShot10 = 10,
        SilentShotLongRange = 11,
        Suppress = (int)0x80000000
    };
}

#endif
