#ifndef REH2_AUDIO_SOUNDSTATE_H
#define REH2_AUDIO_SOUNDSTATE_H

// Sound pack record tags. The directory uses its own zero-based groups.
struct SoundKind
{
    enum { Wave = 1, Sound = 2, SoundSet = 3, Material = 4, Mapping = 5, WaveHeader = 6, Room = 16 };
};

struct SoundType
{
    // Provisional source names. Both middle values use pan and room tests.
    // The distinction between them is unresolved.
    enum { Unassigned = -1, Spatial3D = 1, Panned2 = 2, Panned3 = 3, Global2D = 4 };
};

struct SoundState
{
    // State values observed in the playback list and command paths.
    enum
    {
        Playing = 1,
        Waiting = 2,
        Idle = 3,
        StartPending = 5,
        GroupMuted = 7,
        Queued = 10,
        Stopped = 11
    };
};

#endif
