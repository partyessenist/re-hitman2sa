#ifndef REH2_ZSNDOBJ_H
#define REH2_ZSNDOBJ_H

#include "engine/ref.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/timetype.h"
#include "engine/zstdlib/zmath_types.h"

// Partial Windows layouts. The definition type and field names are provisional.
struct SSoundBase
{
    int kind;
    int nameOffset;
};

struct SoundDefinition : SSoundBase
{
    int waveOffset;
    float minDistance;
    float volume;
    int loop;
    float unknown_0018;  // 0.0 or 1.0 in both scene sets.
    int event;
};

// Windows pool stride is 0xe0. The named flag setters occur in PS2 zsndobj.h.
class ZSoundObject
{
public:
    // Provisional names for the independent playback flags at +0x3c.
    enum
    {
        RoomFilter = 1,
        AutoDelete = 2,
        AutoCull = 4,
        Looping = 8,
        DistanceDelay = 0x10,
        ActiveInRoot = 0x20,
        Paused = 0x40
    };

    void CopyData(ZSoundObject* source);
    void AddCanPlayIn(REF ref);
    void AddDontPlayIn(REF ref);
    void AddNotifyTarget(REF ref);
    ~ZSoundObject();
    void operator delete(void* pointer);

    void ResetTime() { SetTime(TIMETYPE()); }
    void SetTime(TIMETYPE time) { m_time = time; }

    void AddDistDelay(bool enable) { SetFlag(DistanceDelay, enable); }
    void SetAutoDelete(bool enable) { SetFlag(AutoDelete, enable); }
    void SetAutoCull(bool enable) { SetFlag(AutoCull, enable); }
    void SetActiveInRoot(bool enable) { SetFlag(ActiveInRoot, enable); }
    void SetLooping(bool enable) { SetFlag(Looping, enable); }

    void SetFlag(unsigned int mask, bool enable)
    {
        if (enable)
            m_flags |= mask;
        else
            m_flags &= ~mask;
    }

    void SetPitch(int pitch)
    {
        int delta = pitch - m_pitch;
        m_pitchDelta = delta;
        m_pitch = pitch;
    }

    void SetMinDistance(float value)
    {
        if (m_volume == 0.0f)
        {
            m_minDistance = 1.0f;
            m_maxDistance = 2.0f;
        }
        else
        {
            m_minDistance = value * 100.0f;
            m_maxDistance = m_minDistance * m_volume * 1.28f;
        }
    }

    REF m_owner;
    unsigned int m_state;
    int m_type;
    SREF m_ref;
    V3 m_position;
    V3 m_direction;
    int m_group;
    unsigned int m_canPlayIn;
    unsigned int m_dontPlayIn;
    unsigned int m_notify;
    REF m_parent;
    unsigned int m_flags;
    float m_hotSpot;
    float m_fallOff;
    float m_coneOutsideVolume;
    float m_lpCutOffFreq;
    float m_minDistance;
    float m_maxDistance;
    int m_pitchDelta;
    int m_pitch;
    int m_pan;
    TIMETYPE m_time;
    float m_duration;
    float m_delay;
    int m_wave;
    int m_originalWave;
    float m_level;
    float m_volume;
    unsigned int m_pathCount;
    unsigned int m_paths[16];
    unsigned int m_priority;
    V3 m_rootPosition;
    V3 m_rootDirection;
};

// NotifyStopped receives this pair on the Windows stack.
struct SSndMsg
{
    SREF ref;
    int wave;
};

#pragma pack(push, 1)
class ZSNDOBJ : public ZSTDOBJ
{
private:
    static unsigned short m_msgActivateSound;
    static unsigned short m_msgDeactivateSound;

public:
    enum { TypeID = 0x200012 };
    ZSNDOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZSNDOBJ();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual void Activate(bool active);
    virtual bool DisableParentBoundAdjust();
    virtual eGlobalTreeType GetBoundTreeType();
    virtual void Select(bool enable);
    virtual void ClassInit();
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void ModifyGeomCon(int add, int remove);

    virtual void SetPitch(int pitch);

    virtual void StartPitchShift(float, float, float);
    virtual int GetFrequency();
    virtual void SetFrequency(int);

    virtual int GetPitch();

    virtual void CalcCenSize();
    virtual void Draw(ZRender* render, ZCAMERA* view, const float* matrix, const float* position);
    virtual void PrintStatus(int indent, int flags) const;
    void SetMinDistance(float value);
    void Free();
    void Start();
    void SetRealPosition(float* position);
    void Stop();
    void SetNewParent(REF parent);

    ZSoundObject* m_sound;
    SREF m_ref;
    bool m_playing;
};
#pragma pack(pop)

inline int ZSNDOBJ::GetPitch()
{
    return m_sound->m_pitch;
}

inline void ZSNDOBJ::SetPitch(int pitch)
{
    m_sound->SetPitch(pitch);
}

// Keep the engine lookup at each call site. A second inline function
// changes evaluation and inlining in the event controllers.
#define REH2_RESOLVE_SOUND(ref) (g_pSysInterface->m_engine->SRefToPtr((ref)))

#endif
