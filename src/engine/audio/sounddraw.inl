#ifndef REH2_AUDIO_SOUNDDRAW_INL
#define REH2_AUDIO_SOUNDDRAW_INL

#include "engine/geomsbase/zsndobj.h"
#include "engine/audio/audio.h"
#include "engine/system/sysinterface.h"

// The ZSNDOBJ constructor reloads its pointer for the levels but shares
// one load for both cone angles. The module passes a local pointer.
static inline void SetSoundLevels(ZSoundObject* const& sound)
{
    sound->m_level = 1.0f;
    sound->m_volume = 1.0f;
    ZSoundObject* source = sound;
    source->m_fallOff = source->m_hotSpot = 360.0f;
    sound->m_coneOutsideVolume = 0;
    sound->m_lpCutOffFreq = 0;
}

// Keep each pointer read and the named flag setters at the call site.
// ZSNDOBJ passes a member, the module passes a local. Inlining through
// another function leaves out-of-line SetFlag calls in the constructor.
#define REH2_RESET_SOUND_PITCH(sound) \
    do { \
        (sound)->SetPitch(0); \
        (sound)->m_pitchDelta = 0; \
    } while (0)

#define REH2_INIT_PLAYBACK(sound) \
    do { \
        (sound)->m_group = SoundGroup::Effects; \
        (sound)->m_delay = 0; \
        (sound)->AddDistDelay(false); \
        (sound)->m_pathCount = 0; \
        REH2_RESET_SOUND_PITCH(sound); \
        (sound)->SetAutoDelete(true); \
        (sound)->SetAutoCull(true); \
        (sound)->SetActiveInRoot(false); \
    } while (0)

// Keep the object pointer inside the sound-module test, including when it is a member.
static inline void SoundRanges(ZSoundObject* const& sound, float& farRange, float& nearRange,
                               float& hotSpot, float& fallOff)
{
    farRange = 200.0f;
    nearRange = 100.0f;
    hotSpot = 360.0f;
    fallOff = 360.0f;
    if (g_pSysInterface->m_sound)
    {
        farRange = 2.0f * sound->m_minDistance;
        nearRange = sound->m_minDistance;
        hotSpot = sound->m_hotSpot;
        fallOff = sound->m_fallOff;
    }
    hotSpot *= 3.14159265f / 360.0f;
    fallOff *= 3.14159265f / 360.0f;
    if (hotSpot == 0.0f)
        hotSpot = 3.14159265f;
    if (fallOff == 0.0f)
        fallOff = 3.14159265f;
}

#endif
