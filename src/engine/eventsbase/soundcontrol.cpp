#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\soundcontrol.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/dbread_inline.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/zshape.h"
#include "engine/audio/audio.h"
#include "engine/audio/soundevent.h"
#include "engine/audio/soundstate.h"
#include "engine/eventsbase/soundrooms_inline.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/audio/subtitle.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/drawing/renderbase.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsextend/zactor.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/audio/soundlevels_inline.h"
#include "engine/geomsbase/zgroup.h"
#include <string.h>

// Both SLUS constructors and the earlier Windows unit precede
// ZSoundLimiter. The field meanings and any retail use are unknown.
class CFRAMEINFO
{
public:
    CFRAMEINFO(char* text, float a, float b, float c, int value, float d);
    ~CFRAMEINFO();

    char* m_text;
    float m_valueA;
    float m_valueB;
    float m_valueC;
    float m_valueD;
    int m_valueE;
};

inline CFRAMEINFO::CFRAMEINFO(char* text, float a, float b, float c, int value, float d)
{
    m_text = new char[strlen(text) + 1];
    strcpy(m_text, text);
    m_valueE = value;
    m_valueA = a;
    m_valueB = b;
    m_valueC = c;
    m_valueD = d;
}

inline CFRAMEINFO::~CFRAMEINFO()
{
    if (m_text)
        delete[] m_text;
}

#pragma pack(push, 1)
class ZSoundLimiter : public CBaseEvent<ZSNDOBJ>
{
public:
    virtual void Init(ZSNDOBJ*, DBREAD&);
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    bool GetValues(DBREAD&);

    unsigned int m_unknown_0072;
    float m_valueA;
    float m_valueB;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSNDOBJ_SoundLimiter_ClassInfo(
    "ZSNDOBJ_SoundLimiter", sizeof(ZSoundLimiter), 0, "SoundLimiter", "ZSNDOBJ",
    0, EventType::Init | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundLimiter>::AllocOne);

void ZSoundLimiter::Init(ZSNDOBJ*, DBREAD& input)
{
    GetValues(input);
}

void ZSoundLimiter::End()
{
}

bool ZSoundLimiter::GetValues(DBREAD& input)
{
    REFTAB32 allowed, excluded;
    input.GetRefTab(&allowed);
    input.GetRefTab(&excluded);
    if (input.GetType() == DataTag::Float)
    {
        m_valueA = input;
        m_valueB = input;
    }

    ZSNDOBJ* geom = m_geom;
    RefRun it;
    if (allowed.Count())
    {
        allowed.RunInitNxtRef(&it);
        for (REF ref = allowed.RunNxtRef(&it); it._RunPtr; ref = allowed.RunNxtRef(&it))
            geom->m_sound->AddCanPlayIn(ref);
    }
    if (excluded.Count())
    {
        excluded.RunInitNxtRef(&it);
        for (REF ref = excluded.RunNxtRef(&it); it._RunPtr; ref = excluded.RunNxtRef(&it))
            geom->m_sound->AddDontPlayIn(ref);
    }
    Remove();
    return true;
}

bool ZSoundLimiter::Load(ZLoadGame*)
{
    m_flags &= ~0x40;
    GetValues(*GetInput());
    return true;
}

bool ZSoundLimiter::Save(ZSaveGame*)
{
    m_flags &= ~0x40;
    return true;
}

class ZDefaultAcusticEnv : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init2();
    virtual void End();
    virtual void Init(ZGEOM*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_DefaultAcusticEnv_ClassInfo(
    "ZGEOM_DefaultAcusticEnv", sizeof(ZDefaultAcusticEnv), 0, "DefaultAcusticEnv", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZDefaultAcusticEnv>::AllocOne);

void ZDefaultAcusticEnv::Init(ZGEOM*, DBREAD& input)
{
    static_cast<unsigned int>(input);
}

void ZDefaultAcusticEnv::Init2()
{
    if (m_geom)
        delete m_geom;
}

void ZDefaultAcusticEnv::End()
{
}

class ZMusic : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_Music_ClassInfo(
    "ZGEOM_Music", sizeof(ZMusic), 0, "Music", "ZGEOM",
    0, EventType::Init | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZMusic>::AllocOne);

void ZMusic::Init(ZGEOM*, DBREAD& input)
{
    if (!g_pSysInterface->m_sound)
        return;

    int loop = 1;
    MYSTR name(static_cast<char*>(input));
    int wave = g_pSysInterface->m_sound->FindWave(name);
    float volume = input;
    if (input.GetType() == DataTag::Long)
        loop = static_cast<int>(input);
    SREF ref = g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
    if (sound)
    {
        sound->m_volume = volume;
        sound->SetLooping(loop != 0);
        sound->m_group = SoundGroup::IntroMusic;
    }
}

#pragma pack(push, 1)
class ZRandomSoundCon : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    void GetValues(DBREAD&);

    // Runtime entries extend the input block with two timestamps.
    struct Definition
    {
        REF geom;
        REF spline;
        int allowedCount;
        int excludedCount;
        int allowedStart;
        int excludedStart;
        SREF sound;
        int soundOffset;
        int soundSetOffset;
        float volumeRange;
        float pitchRange;
        unsigned int unknown_002c[2];
        float chance;
        float interval;
        float hotSpot;
        float fallOff;
        float lpCutOffFreq;
        float coneOutsideVolume;
        unsigned int unknown_004c[3];
        int autoCull;
        int active;
    };

    struct Entry : public Definition
    {
        TIMETYPE start;
        TIMETYPE last;
    };

    unsigned short m_activate;
    unsigned short m_deactivate;
    int m_count;
    int m_roomCount;
    Entry* m_entries;
    // The room references use DBREAD::operator int on both platforms.
    int* m_rooms;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_RandomSoundController_ClassInfo(
    "ZGEOM_RandomSoundController", sizeof(ZRandomSoundCon), 0, "RandomSoundController", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZRandomSoundCon>::AllocOne);

void ZRandomSoundCon::Init(ZGEOM*, DBREAD& input)
{
    GetValues(input);
}

void ZRandomSoundCon::GetValues(DBREAD& input)
{
    g_pSysInterface->m_engine->GetSceneCom()->SetVal("rRandomSoundCon",
        g_pSysInterface->m_engine->GeomPtrToRef(m_geom), CCOM_TYPE_GEOMREF);
    m_activate = REH2_REGISTER_MESSAGE("ActivateSound", 266);
    m_deactivate = REH2_REGISTER_MESSAGE("DeactivateSound", 267);
    m_entries = 0;
    m_rooms = 0;
    void* data = 0;
    m_count = input;
    m_roomCount = input;
    input.GetData(&data);
    m_entries = new Entry[m_count];
    for (int i = 0; i < m_count; ++i)
    {
        memcpy(&m_entries[i], static_cast<const Definition*>(data) + i, sizeof(Definition));
        m_entries[i].start = g_pSysInterface->m_frameTime +
            g_pSysInterface->FRand(REH2_SOURCE_FILE, 280) * 5.0f;
        m_entries[i].last = TIMETYPE();
        m_entries[i].geom = input;
        m_entries[i].spline = input;
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_entries[i].geom);
        if (geom)
            m_entries[i].active = geom->m_pBaseGeom->Active();
        else
            m_entries[i].active = 0;
    }
    if (m_roomCount)
    {
        m_rooms = new int[m_roomCount];
        for (i = 0; i < m_roomCount; ++i)
            m_rooms[i] = input;
    }
}

bool ZRandomSoundCon::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    GetValues(*GetInput());
    for (int i = 0; i < m_count; ++i)
        *game >> m_entries[i].sound;
    return true;
}

bool ZRandomSoundCon::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    for (int i = 0; i < m_count; ++i)
        *game << m_entries[i].sound;
    return true;
}

void ZRandomSoundCon::End()
{
    if (m_entries)
        delete[] m_entries;
    if (m_rooms)
        delete[] m_rooms;
}

int ZRandomSoundCon::Command(unsigned short command, void* data)
{
    if (command != m_activate && command != m_deactivate)
        return 0;

    for (int i = 0; i < m_count; ++i)
    {
        if (m_entries[i].geom != (REF)data)
            continue;
        Entry* entry = &m_entries[i];
        if (command == m_activate)
            entry->active = 1;
        else
        {
            entry->active = 0;
            if (entry->sound)
            {
                DeleteSoundObject(entry->sound);
                entry->sound = 0;
            }
        }
    }
    return 0;
}

static inline SREF AddParentSound(ZGEOM* const& geom, float* pos, int offset)
{
    return static_cast<ZGROUP*>(geom->Parent())->AddSound3d(
        geom->m_pBaseGeom->Mat(), pos, offset, 0, 0, 0);
}

void ZRandomSoundCon::FrameUpdate()
{
    if (!g_pSysInterface->m_sound)
        return;

    for (int i = 0; i < m_count; ++i)
    {
        Entry* entry = &m_entries[i];
        if (!entry->active)
            continue;
        if (g_pSysInterface->m_frameTime.secs - entry->last.secs <= TIMETYPE(entry->interval).secs)
            continue;
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(entry->geom);
        if (!geom)
        {
            entry->active = 0;
            continue;
        }
        if (!geom->m_pBaseGeom->Active())
            continue;
        entry->last = g_pSysInterface->m_frameTime;
        if (!(g_pSysInterface->FRand(REH2_SOURCE_FILE, 380) <= entry->chance))
            continue;

        ZSHAPE* spline = static_cast<ZSHAPE*>(g_pSysInterface->m_engine->GeomRefToPtr(entry->spline));
        if (spline)
        {
            float matrix[9], point[3];
            mreset(matrix);
            spline->GetSplinePos(point, g_pSysInterface->FRand(REH2_SOURCE_FILE, 388));
            spline->GetRootPoint(point);
            geom->SetRootTM(matrix, point);
        }

        float pos[3];
        ZBaseGeom* base = geom->m_pBaseGeom;
        vcpy(pos, base->Cen());
        vmtmul(pos, base->Mat());
        vadd(pos, geom->m_pBaseGeom->Pos());
        if (entry->sound)
        {
            DeleteSoundObject(entry->sound);
            entry->sound = 0;
        }
        SREF ref = 0;
        if (entry->soundSetOffset)
            ref = AddParentSound(geom, pos, entry->soundSetOffset);
        else if (entry->soundOffset)
            ref = AddParentSound(geom, pos, entry->soundOffset);
        if (!ref)
            continue;
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (!sound)
            continue;
        if (!entry->autoCull)
            sound->SetAutoCull(false);
        for (int j = 0; j < entry->allowedCount; ++j)
            sound->AddCanPlayIn(m_rooms[j + entry->allowedStart]);
        for (j = 0; j < entry->excludedCount; ++j)
            sound->AddDontPlayIn(m_rooms[j + entry->excludedStart]);
        float hotSpot = entry->hotSpot, fallOff = entry->fallOff;
        sound->m_hotSpot = hotSpot;
        sound->m_fallOff = fallOff;
        sound->m_coneOutsideVolume = entry->coneOutsideVolume * 100.0f;
        float cutoff = entry->lpCutOffFreq;
        sound->m_lpCutOffFreq = cutoff;
        entry->sound = ref;
        if (entry->volumeRange)
            sound->m_level = 1.0f - g_pSysInterface->FRand(REH2_SOURCE_FILE, 424) * entry->volumeRange;
        if (entry->pitchRange)
            sound->SetPitch((int)((g_pSysInterface->FRand(REH2_SOURCE_FILE, 425) - 0.5f) * entry->pitchRange));
    }
}

class ZMoveToPlayer : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init2();
    virtual void Init(ZGEOM*, DBREAD&);
};

void ZMoveToPlayer::Init(ZGEOM*, DBREAD&)
{
}

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_MoveToPlayer_ClassInfo(
    "ZGEOM_MoveToPlayer", sizeof(ZMoveToPlayer), 0, "MoveToPlayer", "ZGEOM",
    0, EventType::Init | EventType::Init2,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZMoveToPlayer>::AllocOne);

void ZMoveToPlayer::Init2()
{
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int ref = 0;
    scene->GetVal("HitmanGround", &ref);
    ZGEOM* ground = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (ground && ground->Parent()->IsDerivedFrom(ZGROUP::TypeID))
    {
        float matrix[9], pos[3];
        m_geom->GetRootTM(matrix, pos);
        ground->Parent()->GetLocalMatPos(matrix, pos);
        static_cast<ZGROUP*>(ground->Parent())->AttachGeom(m_geom->m_pBaseGeom, false, true);
    }
    Remove();
}

static inline void SetSoundVolume(ZSNDOBJ* const& geom, float level, float pan)
{
    geom->m_sound->m_level = level;
    geom->m_sound->m_pan = (int)pan;
}

static inline float GetSoundVolume(ZSNDOBJ* geom)
{
    return geom->m_sound->m_level;
}

#pragma pack(push, 1)
class ZSoundRandomVolume : public CBaseEvent<ZSNDOBJ>
{
public:
    virtual void Init(ZSNDOBJ*, DBREAD&);
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    virtual void ActivateVolume(bool);
    virtual void ActivateFrameUpdate(bool);

    enum State { Rising, Falling };
    State m_state;
    float m_base;
    float m_range;
    float m_interval;
    float m_chance;
    float m_minDuration;
    float m_maxDuration;
    int m_ticks;
    int m_step;
    float m_period;
    float m_duration;
    TIMETYPE m_last;
    bool m_active;
    float m_start;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSNDOBJ_SoundRandomVolume_ClassInfo(
    "ZSNDOBJ_SoundRandomVolume", sizeof(ZSoundRandomVolume), 0, "SoundRandomVolume", "ZSNDOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundRandomVolume>::AllocOne);

template<class T>
static inline void ReadRandomVolume(T* event, DBREAD& input)
{
    float value = input;
    if (value < 0.0f)
        value = -value;
    event->m_range = 1.0f - LevelFromAttenuation(value);
    event->m_interval = input;
    if (event->m_interval < 0.0f)
        event->m_interval = 0.0f;
    event->m_chance = input;
    event->m_minDuration = input;
    if (event->m_minDuration < 0.0f)
        event->m_minDuration = 0.0f;
    event->m_maxDuration = input;
    if (event->m_maxDuration < 0.0f)
        event->m_maxDuration = 0.0f;
    if (event->m_maxDuration < event->m_minDuration)
        event->m_maxDuration = event->m_minDuration;
    event->m_period = input;
    if (event->m_period < 0.01f)
        event->m_period = 0.01f;
}

void ZSoundRandomVolume::Init(ZSNDOBJ*, DBREAD& input)
{
    ReadRandomVolume(this, input);
    m_state = Rising;
    m_base = GetSoundVolume(m_geom);
    m_start = m_range;
    m_ticks = 1;
    m_step = 0;
    m_duration = -1.0f;
    m_last = TIMETYPE();
    m_active = true;
}

template<class T>
static inline void LoadSoundVariation(T* event, ZLoadGame* game)
{
    *game >> event->m_range;
    *game >> event->m_interval;
    *game >> event->m_chance;
    *game >> event->m_minDuration;
    *game >> event->m_maxDuration;
    *game >> event->m_ticks;
    *game >> event->m_step;
    *game >> event->m_period;
    *game >> event->m_duration;
    *game >> event->m_last;
}

template<class T>
static inline void SaveSoundVariation(T* event, ZSaveGame* game)
{
    *game << event->m_range;
    *game << event->m_interval;
    *game << event->m_chance;
    *game << event->m_minDuration;
    *game << event->m_maxDuration;
    *game << event->m_ticks;
    *game << event->m_step;
    *game << event->m_period;
    *game << event->m_duration;
    *game << event->m_last;
}

bool ZSoundRandomVolume::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    int state;
    *game >> state;
    m_state = (State)state;
    *game >> m_base;
    *game >> m_start;
    LoadSoundVariation(this, game);
    *game >> m_active;
    return true;
}

bool ZSoundRandomVolume::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << (int)m_state;
    *game << m_base;
    *game << m_start;
    SaveSoundVariation(this, game);
    *game << m_active;
    return true;
}

void ZSoundRandomVolume::End()
{
}

static inline float ClampVolume(float volume)
{
    if (volume < 0.0f)
        volume = 0.0f;
    else if (volume > 1.0f)
        volume = 1.0f;
    return volume;
}

template<class T>
static inline bool BeginSoundVariation(T* event, float dt, int chanceLine, int durationLine)
{
    if (event->m_ticks * dt >= event->m_interval)
    {
        event->m_ticks = 0;
        if (g_pSysInterface->FRand(REH2_SOURCE_FILE, chanceLine) <= event->m_chance)
        {
            event->m_step = 1;
            event->m_duration = (int)((event->m_minDuration +
                g_pSysInterface->FRand(REH2_SOURCE_FILE, durationLine) *
                (event->m_maxDuration - event->m_minDuration)) / dt) * dt;
            return true;
        }
    }
    return false;
}

void ZSoundRandomVolume::FrameUpdate()
{
    if (!g_pSysInterface->m_sound || !m_active)
        return;

    float dt = (g_pSysInterface->m_frameTime.secs - m_last.secs) / 1024.0f;
    if (dt <= 0.08f)
        return;
    m_last = g_pSysInterface->m_frameTime;
    if (m_step * dt <= m_duration)
    {
        switch (m_state)
        {
        case Rising:
            m_geom->m_sound->m_level = ClampVolume(
                m_start + ((m_base - m_start) / m_duration) * (m_ticks * dt));
            break;
        case Falling:
            m_geom->m_sound->m_level = ClampVolume(
                m_start - ((m_range - (m_base - m_start)) / m_duration) * (m_ticks * dt));
            break;
        }
        ++m_step;
    }
    if (BeginSoundVariation(this, dt, 1052, 1055))
    {
        m_start = GetSoundVolume(m_geom);
        switch (m_state)
        {
        case Rising:
            m_state = Falling;
            break;
        case Falling:
            m_state = Rising;
            break;
        }
    }
    ++m_ticks;
}

void ZSoundRandomVolume::ActivateVolume(bool active)
{
    m_active = active;
}

void ZSoundRandomVolume::ActivateFrameUpdate(bool active)
{
    if (active)
        Activate(EventType::FrameUpdate);
    else
        Deactivate(EventType::FrameUpdate, false);
}

#pragma pack(push, 1)
class ZSoundVolumetricSource : public CBaseEvent<ZSNDOBJ>
{
public:
    virtual void Init(ZSNDOBJ*, DBREAD&);
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    virtual void VolumeUpdate();
    virtual float StereoHeadModel(float);
    virtual void SetSourceVolume(float, float);
    virtual void ActivateVolume(bool);
    virtual void ActivateFrameUpdate(bool);
    virtual void Plot();
    bool GetValues(DBREAD&);

    unsigned char m_unknown_0072[12];
    float m_extent[3];
    int m_outside;
    int m_previous;
    float m_start;
    float m_delta;
    int m_mode;
    float m_insideLevel;
    float m_distance;
    float m_limit;
    float m_rolloff;
    float m_stereo;
    // The earlier parameter descriptor names these four inputs.
    // Both Windows and SLUS keep the reads in this order.
    int m_visible;
    int m_maxVisibilityPoints;
    float m_dampWeight;
    float m_visibleUpdate;
    float m_interval;
    float m_time;
    float m_fade;
    TIMETYPE m_last;
    int m_type;
    int m_direct;
    int m_intValue;
    int m_step;
    float m_duration;
    float m_width;
    float m_length;
    float m_floatValue;
    float m_widthLog;
    float m_lengthLog;
    bool m_active;
    float m_pan;
    float m_level;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSNDOBJ_SoundVolumetricSource_ClassInfo(
    "ZSNDOBJ_SoundVolumetricSource", sizeof(ZSoundVolumetricSource), 0, "SoundVolumetricSource", "ZSNDOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundVolumetricSource>::AllocOne);

void ZSoundVolumetricSource::Init(ZSNDOBJ*, DBREAD& input)
{
    GetValues(input);
}

bool ZSoundVolumetricSource::GetValues(DBREAD& input)
{
    m_extent[0] = input;
    m_extent[1] = input;
    m_extent[2] = input;
    m_mode = input;
    m_insideLevel = input;
    if (m_insideLevel < 0.0f)
        m_insideLevel = -m_insideLevel;
    m_insideLevel = LevelFromAttenuation(m_insideLevel);
    m_distance = input;
    if (m_distance == 0.0f)
        m_distance = 1.0f;
    m_distance *= 100.0f;
    m_rolloff = input;
    if (m_rolloff < 0.0f)
        m_rolloff = -m_rolloff;
    m_stereo = input;
    if (m_stereo < 0.0f)
        m_stereo = -m_stereo;
    m_visible = input;
    m_maxVisibilityPoints = input;
    m_dampWeight = input;
    m_visibleUpdate = input;
    m_fade = input;
    if (m_fade < 0.1f)
        m_fade = 0.1f;
    m_interval = input;
    m_limit = 0.0f;
    if (input.GetType() == DataTag::Float)
        m_limit = input;

    m_type = m_geom->m_sound->m_type;
    m_previous = m_outside = 1;
    m_intValue = 0;
    m_direct = 1;
    m_duration = m_fade;
    m_pan = m_level = 0.0f;
    if (m_interval < 0.01f)
        m_direct = 1;
    else
    {
        m_direct = 0;
        m_step = (int)(m_duration / m_interval + 1.0f);
    }

    m_length = 0.0f;
    m_width = 0.0f;
    // Both targets assume that at least one extent is positive.
    int longest;
    for (int i = 0; i < 3; ++i)
        if (m_extent[i] > m_length)
        {
            m_length = m_extent[i];
            longest = i;
        }
    for (i = 0; i < 3; ++i)
        if ((m_extent[i] > m_width) & (i != longest))
            m_width = m_extent[i];

    // Convert the base-ten logarithms to octaves.
    m_widthLog = SoundLog10((m_width * 0.318309886f + m_distance) / m_distance) * 3.321928f;
    m_lengthLog = SoundLog10((m_length * 0.318309886f + m_distance) / m_distance) * 3.321928f;
    if (m_limit == 0.0f)
    {
        if (m_distance <= 100.0f)
            m_limit = 1600.0f;
        else
            m_limit = SignedPower(m_distance * 0.01f, 4.0f / m_rolloff) * 100.0f;
    }

    m_last = TIMETYPE();
    m_time = 0.0f;
    m_geom->m_sound->m_level = 0.0f;
    m_active = true;
    return true;
}

void ZSoundVolumetricSource::End()
{
}

#define REH2_SOUND_LOG10
#include "engine/zstdlib/zmath_logarithms.h"

void ZSoundVolumetricSource::FrameUpdate()
{
    if (!g_pSysInterface->m_sound)
        return;
    if (!m_direct)
        VolumeUpdate();
    if (g_pSysInterface->m_frameTime.secs - m_last.secs <= 81)
    {
        SetSourceVolume(m_level, m_pan);
        return;
    }
    m_last = g_pSysInterface->m_frameTime;
    ZGEOM* listener = g_pSysInterface->m_sound->GetListener();
    if (!listener)
        return;

    float matrix[9];
    float pos[3] = {0, 0, 0};
    float axis[3] = {0, 0, 0};
    float point[3] = {0, 0, 0};
    float offset[3] = {0, 0, 0};
    listener->GetRootTM(matrix, pos);
    m_geom->GetLocalMatPos(matrix, pos);
    vcpy(axis, matrix + 6);
    float pan = 0.0f;
    float loss = 0.0f;
    float sign[3] = {-1.0f, -1.0f, -1.0f};
    float inside[3] = {1.0f, 1.0f, 1.0f};
    if (pos[0] >= 0.0f)
        sign[0] = 1.0f;
    if (pos[1] >= 0.0f)
        sign[1] = 1.0f;
    if (pos[2] >= 0.0f)
        sign[2] = 1.0f;
    if (fast_fabs(pos[0]) > m_extent[0])
        inside[0] = 0.0f;
    if (fast_fabs(pos[1]) > m_extent[1])
        inside[1] = 0.0f;
    if (fast_fabs(pos[2]) > m_extent[2])
        inside[2] = 0.0f;
    if (inside[0] && inside[1] && inside[2])
    {
        m_outside = 0;
        vcpy(point, pos);
        if (m_mode)
            m_level = m_insideLevel;
        else
            m_level = 0.0f;
        m_pan = 0.0f;
    }
    else
    {
        m_outside = 1;
        point[0] = inside[0] ? pos[0] : sign[0] * m_extent[0];
        point[1] = inside[1] ? pos[1] : sign[1] * m_extent[1];
        point[2] = inside[2] ? pos[2] : sign[2] * m_extent[2];
        vsub(offset, pos, point);
        float angle = vangle(offset, axis);
        float dist = vdist(pos, point);
        if (dist > 0.0f)
        {
            if (dist < m_limit)
            {
                float scale;
                if (dist <= m_width * 0.318309886f)
                {
                    scale = SoundLog10((dist + m_distance) / m_distance) * 3.321928f;
                    loss = 0.0f;
                    pan = StereoHeadModel(angle) * m_stereo * scale;
                }
                if (dist > m_width * 0.318309886f && dist <= m_length * 0.318309886f)
                {
                    scale = SoundLog10((dist + m_distance - m_width * 0.318309886f) / m_distance) * 3.321928f;
                    loss = scale * m_rolloff * 3.0f;
                    pan = StereoHeadModel(angle) * (scale + m_widthLog) * m_stereo;
                }
                if (dist > m_length * 0.318309886f)
                {
                    scale = SoundLog10((dist + m_distance - m_length * 0.318309886f) / m_distance) * 3.321928f;
                    float midRolloff = m_rolloff;
                    loss = midRolloff * m_lengthLog * 3.0f + scale * (m_rolloff * 6.0f);
                    pan = StereoHeadModel(angle) * (m_lengthLog + (m_widthLog + scale)) * m_stereo;
                }
                if (loss > 100.0f)
                    loss = 100.0f;
                m_level = LevelFromAttenuation(loss);
                m_pan = pan * 100.0f;
            }
            else
            {
                m_level = 0.0f;
                m_pan = 0.0f;
            }
        }
    }
    if (m_direct)
    {
        switch (m_type)
        {
        case SoundType::Spatial3D:
            m_geom->SetPos(point);
            break;
        case SoundType::Panned2:
            SetSourceVolume(m_level, m_pan);
            break;
        case SoundType::Panned3:
            SetSourceVolume(m_level, m_pan);
            break;
        }
    }
}

void ZSoundVolumetricSource::VolumeUpdate()
{
    if (!g_pSysInterface->m_sound)
        return;

    float dt = (g_pSysInterface->m_frameTime.secs - TIMETYPE(m_time).secs) / 1024.0f;
    if (dt <= m_interval)
        return;
    m_time = g_pSysInterface->m_frameTime.secs / 1024.0f;

    switch (m_outside)
    {
    case 0:
        if (m_previous == 1)
        {
            m_previous = 0;
            m_start = GetSoundVolume(m_geom);
            m_delta = m_level - m_start;
            m_step = 0;
        }
        break;
    case 1:
        if (m_previous == 0)
        {
            m_previous = 1;
            m_start = GetSoundVolume(m_geom);
            m_delta = m_level - m_start;
            m_step = 0;
        }
        break;
    }

    if (m_step * dt <= m_duration)
    {
        float level = m_start + (m_delta / m_duration) * (m_step * dt);
        switch (m_outside)
        {
        case 0:
            m_geom->m_sound->m_level = level;
            break;
        case 1:
            if (level < m_level)
                m_geom->m_sound->m_level = level;
            else
                m_step = (int)(m_duration / dt + 1.0f);
            break;
        }
        ++m_step;
    }
    else
    {
        switch (m_type)
        {
        case SoundType::Panned2:
            SetSourceVolume(m_level, m_pan);
            break;
        case SoundType::Panned3:
            SetSourceVolume(m_level, m_pan);
            break;
        }
    }
}

void ZSoundVolumetricSource::Plot()
{
}

void ZSoundVolumetricSource::SetSourceVolume(float level, float pan)
{
    if (m_active)
        SetSoundVolume(m_geom, level, pan);
}

// The Windows spline event uses this same six-segment response.
static inline float StereoPan(float angle)
{
    float pan = 0.0f;
    if (angle >= 1.5708f && angle < 1.7454f)
        pan = (angle - 1.5708f) * (2.0f / (1.7454f - 1.5708f));
    if (angle >= 1.7454f && angle < 2.0944f)
        pan = (angle - 1.7454f) * (6.0f / (2.0944f - 1.7454f)) + 2.0f;
    if (angle >= 2.0944f && angle <= 3.1416f)
        pan = (angle - 2.0944f) * (2.0f / (3.1416f - 2.0944f)) + 8.0f;
    if (angle < 1.5708f && angle > 1.3962f)
        pan = (1.5708f - angle) * (-2.0f / (1.5708f - 1.3962f));
    if (angle <= 1.3962f && angle > 1.0471f)
        pan = -((1.3962f - angle) * (6.0f / (1.3962f - 1.0471f)) + 2.0f);
    if (angle <= 1.0471f && angle >= 0.0f)
        pan = -((1.0471f - angle) * (2.0f / 1.0471f) + 8.0f);
    return pan;
}

float ZSoundVolumetricSource::StereoHeadModel(float angle)
{
    return StereoPan(angle);
}

bool ZSoundVolumetricSource::Load(ZLoadGame*)
{
    m_flags &= ~0x40;
    GetValues(*GetInput());
    return true;
}

bool ZSoundVolumetricSource::Save(ZSaveGame*)
{
    m_flags &= ~0x40;
    return true;
}

void ZSoundVolumetricSource::ActivateVolume(bool active)
{
    m_active = active;
}

void ZSoundVolumetricSource::ActivateFrameUpdate(bool active)
{
    if (active)
    {
        Activate(EventType::FrameUpdate);
        m_level = 0.0f;
    }
    else
        Deactivate(EventType::FrameUpdate, false);
}

#pragma pack(push, 1)
class ZSoundSpline : public CBaseEvent<ZSNDOBJ>
{
public:
    ZSoundSpline();
    virtual void Init(ZSNDOBJ*, DBREAD&);
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    virtual float StereoHeadModel(float);
    virtual void SetSplineVolume(float, float);
    virtual void ActivateVolume(bool);
    virtual void ActivateFrameUpdate(bool);
    bool GetValues(DBREAD&);

    REFTAB* m_splines;
    unsigned int m_splineRef;
    float m_length;
    float m_spacing;
    float m_halfStep;
    float m_step;
    TIMETYPE m_last;
    int m_count;
    float m_halfSpacing;
    float m_value;
    float m_rolloff;
    float m_stereo;
    float m_scale;
    bool m_active;
    float m_level;
    float m_pan;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSNDOBJ_SoundSpline_ClassInfo(
    "ZSNDOBJ_SoundSpline", sizeof(ZSoundSpline), 0, "SoundSpline", "ZSNDOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundSpline>::AllocOne);

ZSoundSpline::ZSoundSpline()
{
    m_splines = 0;
}

void ZSoundSpline::Init(ZSNDOBJ*, DBREAD& input)
{
    GetValues(input);
}

bool ZSoundSpline::GetValues(DBREAD& input)
{
    if (input.GetType() == DataTag::GeomRefTab)
    {
        m_splines = new REFTAB(1, 0);
        input.GetRefTab(m_splines);
    }
    m_splineRef = input;
    if (m_splineRef)
    {
        if (!m_splines)
            m_splines = new REFTAB(1, 0);
        m_splines->Add(m_splineRef);
    }

    m_spacing = input;
    m_rolloff = input;
    m_stereo = input;
    if (input.GetType() == DataTag::Float)
        m_value = input;
    m_last = TIMETYPE();
    m_level = 0.0f;
    m_pan = 0.0f;
    m_active = true;
    return true;
}

bool ZSoundSpline::Load(ZLoadGame*)
{
    m_flags &= ~0x40;
    GetValues(*GetInput());
    return true;
}

bool ZSoundSpline::Save(ZSaveGame*)
{
    m_flags &= ~0x40;
    return true;
}

void ZSoundSpline::End()
{
    if (m_splines)
        delete m_splines;
    m_splines = 0;
}

// SOURCE_SUMMATION[i] = 10 * log10(1 + 10^(-i/50)), rounded to four places.
extern __declspec(selectany) const float SOURCE_SUMMATION[76] =
{
    3.0103f, 2.9115f, 2.8149f, 2.7207f, 2.6287f, 2.5390f, 2.4516f, 2.3665f,
    2.2836f, 2.2029f, 2.1244f, 2.0481f, 1.9740f, 1.9020f, 1.8322f, 1.7643f,
    1.6986f, 1.6349f, 1.5731f, 1.5133f, 1.4554f, 1.3994f, 1.3452f, 1.2928f,
    1.2422f, 1.1933f, 1.1461f, 1.1005f, 1.0565f, 1.0141f, 0.9732f, 0.9338f,
    0.8958f, 0.8592f, 0.8240f, 0.7901f, 0.7575f, 0.7261f, 0.6959f, 0.6668f,
    0.6389f, 0.6121f, 0.5863f, 0.5616f, 0.5378f, 0.5150f, 0.4931f, 0.4720f,
    0.4519f, 0.4325f, 0.4139f, 0.3961f, 0.3790f, 0.3627f, 0.3470f, 0.3320f,
    0.3175f, 0.3037f, 0.2905f, 0.2779f, 0.2657f, 0.2541f, 0.2430f, 0.2323f,
    0.2221f, 0.2124f, 0.2030f, 0.1941f, 0.1856f, 0.1774f, 0.1695f, 0.1621f,
    0.1549f, 0.1480f, 0.1415f, 0.1352f
};

// The Windows loop truncates the difference directly, without rescaling it.
static inline float CombineSoundLoss(float a, float b)
{
    if (a > b)
    {
        if (a - b > 15.0f)
            return b;
        return b - SOURCE_SUMMATION[(int)(a - b)];
    }
    if (b - a < 15.0f)
        return a - SOURCE_SUMMATION[(int)(b - a)];
    return a;
}

void ZSoundSpline::FrameUpdate()
{
    float (__fastcall &logVolume)(float) = SoundLog10;
    if (!g_pSysInterface->m_sound)
        return;
    if (g_pSysInterface->m_frameTime.secs - m_last.secs <= (int)(0.08f * 1024.0f))
    {
        SetSplineVolume(m_level, m_pan);
        return;
    }
    m_last = g_pSysInterface->m_frameTime;
    if (!m_splines)
        return;
    ZGEOM* listener = g_pSysInterface->m_sound->GetListener();
    if (!listener)
        return;

    float left = 100.0f;
    float right = 100.0f;
    float loss = 0.0f;
    float pan = 0.0f;
    // The sample index carries across every reference in the list.
    int index = 0;
    float matrix[9];
    float point[3] = {0, 0, 0};
    float pos[3] = {0, 0, 0};
    float axis[3] = {0, 0, 0};
    float offset[3] = {0, 0, 0};
    listener->GetRootTM(matrix, pos);
    if (m_splines)
    {
        RefRun it;
        m_splines->RunInitNxtRef(&it);
        for (unsigned int ref = m_splines->RunNxtRef(&it); it._RunPtr; ref = m_splines->RunNxtRef(&it))
        {
            ZSHAPE* shape = static_cast<ZSHAPE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            shape->GetLocalPoint(pos);
            vcpy(axis, matrix + 6);
            m_length = shape->GetShapeLen() * 0.01f;
            m_count = (int)(m_length / m_spacing);
            m_halfStep = 0.5f / m_count;
            m_step = 2.0f * m_halfStep;
            m_halfSpacing = 0.5f * m_spacing;
            m_scale = logVolume((m_spacing * 0.318309886f) / m_halfSpacing) * 3.321928f;
            do
            {
                shape->GetSplinePos(point, index * m_step + m_halfStep);
                vsub(offset, pos, point);
                float angle = vangle(offset, axis);
                float dist = vdist(pos, point) * 0.01f;
                if (dist > m_halfSpacing && dist <= m_spacing * 0.318309886f + m_halfSpacing)
                {
                    float scale = logVolume(dist / m_halfSpacing) * 3.321928f;
                    loss = scale * m_rolloff * 3.0f;
                    pan = StereoHeadModel(angle) * m_stereo;
                }
                else if (dist > m_spacing * 0.318309886f + m_halfSpacing)
                {
                    float scale = logVolume(
                        (dist - (m_spacing * 0.318309886f + m_halfSpacing)) / m_halfSpacing) * 3.321928f;
                    loss = 3.0f * (m_rolloff * m_scale) + 6.0f * (m_rolloff * scale);
                    pan = StereoHeadModel(angle) * m_stereo;
                }

                if (pan > 0.0f)
                {
                    right = CombineSoundLoss(right, loss);
                    left = CombineSoundLoss(left, loss + pan);
                }
                else if (pan < 0.0f)
                {
                    left = CombineSoundLoss(left, loss);
                    right = CombineSoundLoss(right, loss - pan);
                }
                if (right < 0.0f)
                    right = 0.0f;
                if (left < 0.0f)
                    left = 0.0f;
                ++index;
            } while (index < m_count);
        }
    }

    float attenuation = left < right ? left : right;
    if (attenuation < 0.0f)
        attenuation = 0.0f;
    else if (attenuation >= 100.0f)
    {
        SetSplineVolume(0.0f, 0.0f);
        return;
    }
    m_level = LevelFromAttenuation(attenuation);
    float balance = (left - right) * 100.0f;
    m_pan = balance;
    SetSplineVolume(m_level, m_pan);
}

void ZSoundSpline::SetSplineVolume(float level, float pan)
{
    if (m_active)
        SetSoundVolume(m_geom, level, pan);
}

float ZSoundSpline::StereoHeadModel(float angle)
{
    return StereoPan(angle);
}

void ZSoundSpline::ActivateVolume(bool active)
{
    m_active = active;
}

void ZSoundSpline::ActivateFrameUpdate(bool active)
{
    if (active)
    {
        m_level = 0.0f;
        Activate(EventType::FrameUpdate);
    }
    else
        Deactivate(EventType::FrameUpdate, false);
}

#pragma pack(push, 1)
class ZSoundClock : public CBaseEvent<ZGEOM>
{
public:
    ZSoundClock();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    bool GetValues(DBREAD&);

    REFTAB32 m_allowed;
    REFTAB32 m_excluded;
    unsigned int m_primaryOffset;
    unsigned int m_fallbackOffset;
    SREF m_ref;
    float m_initial;
    float m_pause;
    float m_interval;
    float m_delay;
    TIMETYPE m_last;
    int m_count;
    int m_repeat;
    int m_remaining;
    int m_increment;
    int m_started;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_SoundClock_ClassInfo(
    "ZGEOM_SoundClock", sizeof(ZSoundClock), 0, "SoundClock", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundClock>::AllocOne);

ZSoundClock::ZSoundClock()
{
    m_remaining = 0;
    m_ref = 0;
    m_started = 0;
}

void ZSoundClock::Init(ZGEOM*, DBREAD& input)
{
    GetValues(input);
    m_repeat = m_increment ? 1 : m_count;
    m_remaining = m_repeat;
    SetTimerInterval(m_initial);
}

void ZSoundClock::End()
{
}

bool ZSoundClock::GetValues(DBREAD& input)
{
    m_primaryOffset = input;
    m_fallbackOffset = input;
    m_initial = input;
    m_pause = input;
    m_interval = input;
    m_count = input;
    m_increment = input;
    m_delay = 0.0f;
    m_last = TIMETYPE();
    if (input.GetType() == DataTag::GeomRefTab)
    {
        input.GetRefTab(&m_allowed);
        input.GetRefTab(&m_excluded);
    }
    return true;
}

bool ZSoundClock::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    GetValues(*GetInput());
    *game >> m_ref >> m_remaining >> m_repeat;
    return true;
}

bool ZSoundClock::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << m_ref << m_remaining << m_repeat;
    return true;
}

static inline void AddSoundRooms(ZSoundObject* sound, REFTAB* rooms, bool allowed)
{
    if (!rooms)
        return;
    RefRun it;
    rooms->RunInitNxtRef(&it);
    for (REF room = rooms->RunNxtRef(&it); it._RunPtr; room = rooms->RunNxtRef(&it))
    {
        if (allowed)
            sound->AddCanPlayIn(room);
        else
            sound->AddDontPlayIn(room);
    }
}

void ZSoundClock::FrameUpdate()
{
    if (!g_pSysInterface->m_sound)
        return;
    if (g_pSysInterface->m_frameTime.secs - m_last.secs <= TIMETYPE(m_delay).secs)
        return;
    m_last = g_pSysInterface->m_frameTime;

    if (m_increment)
    {
        if (m_remaining == m_repeat)
            SetTimerInterval(m_interval);
        --m_remaining;
        if (m_repeat > m_count)
        {
            m_repeat = 1;
            m_remaining = 0;
        }
        if (!m_remaining)
        {
            ++m_repeat;
            m_remaining = m_repeat;
            m_delay = m_pause;
        }
    }
    else
    {
        if (m_remaining == m_repeat)
            m_delay = m_interval;
        --m_remaining;
        if (!m_remaining)
        {
            m_remaining = m_repeat;
            m_delay = m_pause;
        }
    }

    if (!m_started)
    {
        m_started = 1;
        return;
    }

    float pos[3];
    vcpy(pos, m_geom->m_pBaseGeom->Cen());
    vmtmul(pos, m_geom->m_pBaseGeom->Mat());
    vadd(pos, m_geom->m_pBaseGeom->Pos());
    // Windows resolves the previous value through the geometry table.
    if (m_ref)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_ref);
        if (geom)
            delete geom;
        m_ref = 0;
    }

    SREF ref = 0;
    if (m_primaryOffset)
        ref = AddParentSound(m_geom, pos, m_primaryOffset);
    else if (m_fallbackOffset)
        ref = AddParentSound(m_geom, pos, m_fallbackOffset);
    if (!ref)
        return;
    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
    if (m_allowed.Count())
        AddSoundRooms(sound, &m_allowed, true);
    if (m_excluded.Count())
        AddSoundRooms(sound, &m_excluded, false);
    m_ref = ref;
}

#pragma pack(push, 1)
class ZSoundExtend : public CBaseEvent<ZSNDOBJ>
{
public:
    ZSoundExtend();
    virtual void Init(ZSNDOBJ*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    virtual void SetValues();

    virtual float GetPitchChange(int pitch);

    bool GetValues(DBREAD&);

    float m_gain;
    int m_pan;
    int m_pitch;
    float m_minDistance;
    float m_maxDistance;
    float m_rolloff;
    float m_delay;
    int m_loops;
    bool m_distanceDelay;
    float m_randomVolume;
    int m_randomPitch;
    int m_group;
    int m_autoDelete;
    int m_autoCull;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSNDOBJ_SoundExtend_ClassInfo(
    "ZSNDOBJ_SoundExtend", sizeof(ZSoundExtend), 0, "SoundExtend", "ZSNDOBJ",
    0, EventType::Init | EventType::Init2 | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundExtend>::AllocOne);

ZSoundExtend::ZSoundExtend()
{
    m_gain = 0;
    m_pan = 0;
    m_pitch = 0;
    m_minDistance = 0;
    m_maxDistance = 0;
    m_rolloff = 0;
    m_delay = 0;
    m_loops = 0;
    m_distanceDelay = false;
    m_randomVolume = 0;
    m_randomPitch = 0;
    m_group = SoundGroup::Effects;
}

void ZSoundExtend::Init(ZSNDOBJ*, DBREAD& input)
{
    GetValues(input);
}

bool ZSoundExtend::GetValues(DBREAD& input)
{
    m_gain = input;
    m_pan = input;
    m_pitch = input;
    m_minDistance = input;
    m_maxDistance = input;
    m_rolloff = input;
    ReadOptionalFloat(input, m_delay, 0.0f);
    ReadOptionalLong(input, m_loops, 0);
    if (input.GetType() == DataTag::Long && (int)input)
        m_distanceDelay = true;
    else
        m_distanceDelay = false;
    ReadOptionalFloat(input, m_randomVolume, 0.0f);
    ReadOptionalLong(input, m_randomPitch, 0);
    if (input.GetType() == DataTag::Long)
    {
        switch ((unsigned int)input)
        {
        case 0: m_group = SoundGroup::Effects; break;
        case 1: m_group = SoundGroup::Music; break;
        case 2: m_group = SoundGroup::Speech; break;
        case 3: m_group = SoundGroup::IntroMusic; break;
        }
    }
    ReadOptionalLong(input, m_autoDelete, 1);
    ReadOptionalLong(input, m_autoCull, 1);
    if (!g_pSysInterface->m_engine->IsLoading())
        Deactivate(EventType::FrameUpdate, false);
    SetValues();
    return true;
}

void ZSoundExtend::SetValues()
{
    ZSNDOBJ* geom = m_geom;
    if (!geom)
        return;

    if (m_gain <= 0.0f)
        geom->m_sound->m_volume = VolumeFromGain(m_gain);
    if (m_pan)
        geom->m_sound->m_pan = m_pan;
    if (m_pitch)
        geom->SetPitch(m_pitch);
    if (m_minDistance != 0.0f)
        geom->SetMinDistance(m_minDistance);
    if (m_delay != 0.0f)
        geom->m_sound->m_delay = m_delay * 0.001f;
    if (m_loops)
    {
        geom->m_sound->SetLooping(true);
        if (m_loops >= 2)
        {
            float loops = (float)m_loops;
            geom->m_sound->m_duration *= loops;
            Activate(EventType::FrameUpdate);
        }
        else
            Deactivate(EventType::FrameUpdate, false);
    }
    if (m_distanceDelay)
        geom->m_sound->AddDistDelay(true);
    if (m_randomVolume != 0.0f)
    {
        if (m_randomVolume > 0.0f)
            geom->m_sound->m_level = 1.0f - m_randomVolume *
                g_pSysInterface->FRand(REH2_SOURCE_FILE, 2309);
        else
        {
            float level = 1.0f / SignedPower(10.0f, m_randomVolume * -0.05f);
            geom->m_sound->m_level = 1.0f - level *
                g_pSysInterface->FRand(REH2_SOURCE_FILE, 2311);
        }
    }
    if (m_randomPitch)
        geom->SetPitch(m_pitch + (int)((g_pSysInterface->FRand(
            REH2_SOURCE_FILE, 2313) - 0.5f) * m_randomPitch));
    if (m_group)
        geom->m_sound->m_group = m_group;
    if (!m_autoDelete)
        geom->m_sound->SetAutoDelete(false);
    if (!m_autoCull)
        geom->m_sound->SetAutoCull(false);
}

void ZSoundExtend::FrameUpdate()
{
    if (m_loops < 2)
        return;
    ZSNDOBJ* geom = m_geom;
    if (!geom)
        return;
    ZSoundObject* sound = geom->m_sound;
    float delay = sound->m_delay * 1024.0f;
    float start = (float)sound->m_time.secs;
    if (g_pSysInterface->m_actTime.secs < (int)(start + delay))
        return;

    float dt = g_pSysInterface->m_displayDelta;
    float remaining = sound->m_duration;
    int pitch = sound->m_pitchDelta;
    remaining = (remaining - dt) / GetPitchChange(pitch);
    geom->m_sound->m_pitchDelta = 0;
    geom->m_sound->m_duration = remaining;
    sound = geom->m_sound;
    float elapsed = (g_pSysInterface->m_actTime.secs -
        TIMETYPE(sound->m_time.secs / 1024.0f + sound->m_delay).secs) / 1024.0f;
    if (elapsed >= elapsed + remaining)
    {
        geom->Stop();
        Deactivate(EventType::FrameUpdate, false);
    }
}

float ZSoundExtend::GetPitchChange(int pitch)
{
    return SoundPitchChange(pitch);
}

bool ZSoundExtend::Load(ZLoadGame*)
{
    m_flags &= ~0x40;
    GetValues(*GetInput());
    return true;
}

bool ZSoundExtend::Save(ZSaveGame*)
{
    m_flags &= ~0x40;
    return true;
}

#pragma pack(push, 1)
class ZSoundVolume2D : public CBaseEvent<ZSNDOBJ>
{
public:
    virtual void Init(ZSNDOBJ*, DBREAD&);
    virtual void FrameUpdate();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    float m_range[3];
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSNDOBJ_SoundVolume2D_ClassInfo(
    "ZSNDOBJ_SoundVolume2D", sizeof(ZSoundVolume2D), 0, "SoundVolume2D", "ZSNDOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundVolume2D>::AllocOne);

void ZSoundVolume2D::Init(ZSNDOBJ*, DBREAD& input)
{
    m_range[0] = input;
    m_range[1] = input;
    m_range[2] = input;
}

void ZSoundVolume2D::FrameUpdate()
{
    if (!g_pSysInterface->m_sound)
        return;
    ZGEOM* listener = g_pSysInterface->m_sound->GetListener();
    if (!listener)
        return;

    float point[3] = {0, 0, 0};
    listener->GetRootPoint(point);
    m_geom->GetLocalPoint(point);

    float x = 1.0f;
    float y = 1.0f;
    float z = 1.0f;
    if (m_range[0] != 0.0f)
        x = (m_range[0] - fast_fabs(point[0])) / m_range[0];
    if (m_range[1] != 0.0f)
        y = (m_range[1] - fast_fabs(point[1])) / m_range[1];
    if (m_range[2] != 0.0f)
        z = (m_range[2] - fast_fabs(point[2])) / m_range[2];

    float volume = x;
    if (y < volume)
        volume = y;
    if (z < volume)
        volume = z;
    if (volume < 0.0f)
        volume = 0.0f;
    if (volume > 1.0f)
        volume = 1.0f;
    m_geom->m_sound->m_level = volume;
}

bool ZSoundVolume2D::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    *game >> m_range;
    return true;
}

bool ZSoundVolume2D::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << m_range;
    return true;
}

#pragma pack(push, 1)
class ZSoundAnimation : public CBaseEvent<ZGROUP>
{
public:
    ZSoundAnimation();
    virtual void Init(ZGROUP*, DBREAD&);
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    bool GetValues(DBREAD&);

    ZSNDOBJ* GetSound() const
    {
        return static_cast<ZSNDOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_sound));
    }

    unsigned short m_startMessage;
    REF m_actor;
    char* m_name;
    // PlaySoundSpeech returns an SREF. This event uses geometry lookups.
    SREF m_sound;
    float m_start;
    float m_begin;
    float m_end;
    float m_volume;
    float m_fadeIn;
    float m_fadeOut;
    bool m_enabled;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_SoundAnimation_ClassInfo(
    "ZGROUP_SoundAnimation", sizeof(ZSoundAnimation), 0, "SoundAnimation", "ZGROUP",
    0, EventType::Init | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundAnimation>::AllocOne);

ZSoundAnimation::ZSoundAnimation()
{
    m_startMessage = REH2_REGISTER_MESSAGE("MSG_ANIMSOUNDSTART", 3081);
    m_actor = 0;
    m_name = 0;
    m_sound = 0;
    m_start = 0;
    m_begin = 0;
    m_end = 0;
    m_volume = 0;
    m_fadeIn = 0;
    m_fadeOut = 0;
    m_enabled = false;
}

void ZSoundAnimation::Init(ZGROUP*, DBREAD& input)
{
    GetValues(input);
}

// Packed sound time codes use four values at 25 frames per second.
// DBREAD also converts the Float arrays to unsigned integers.
struct SoundTimeCode
{
    unsigned int hours, minutes, seconds, frames;

    void Read(DBREAD& input)
    {
        hours = input;
        minutes = input;
        seconds = input;
        frames = input;
    }

    float Seconds() const
    {
        return ((hours * 60 + minutes) * 60 + seconds) + frames * 0.04f;
    }
};

bool ZSoundAnimation::GetValues(DBREAD& input)
{
    m_name = input;
    SoundTimeCode begin, end, fadeIn, fadeOut;
    begin.Read(input);
    end.Read(input);
    fadeIn.Read(input);
    fadeOut.Read(input);
    float chance = input;
    m_begin = begin.Seconds();
    m_end = end.Seconds();
    m_fadeIn = fadeIn.Seconds();
    m_fadeOut = fadeOut.Seconds();
    if (g_pSysInterface->FRand(REH2_SOURCE_FILE, 3130) <= chance)
        m_enabled = true;
    return true;
}

bool ZSoundAnimation::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    *game >> m_startMessage;
    *game >> m_actor;
    *game >> m_sound;
    *game >> m_start;
    GetValues(*GetInput());
    return true;
}

bool ZSoundAnimation::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << m_startMessage;
    *game << m_actor;
    *game << m_sound;
    *game << m_start;
    return true;
}

static inline void SetSoundVolume(ZSNDOBJ* geom, float level)
{
    geom->m_sound->m_level = level;
}

void ZSoundAnimation::FrameUpdate()
{
    if (!m_enabled)
    {
        Deactivate(EventType::FrameUpdate, false);
        return;
    }
    if (!m_actor)
        return;

    if (!m_start)
        m_start = g_pSysInterface->m_frameTime.secs / 1024.0f;
    if (g_pSysInterface->m_frameTime.secs < TIMETYPE(m_begin + m_start).secs)
        return;
    ZGEOM* actor = g_pSysInterface->m_engine->GeomRefToPtr(m_actor);
    if (!actor)
    {
        Deactivate(EventType::FrameUpdate, false);
        return;
    }

    if (!m_sound && actor->IsDerivedFrom(ZActor::TypeID))
    {
        m_sound = static_cast<ZActor*>(actor)->PlaySoundSpeech(m_name, SoundEvent::Suppress);
        if (m_sound && m_fadeIn)
        {
            ZSNDOBJ* geom = GetSound();
            if (geom)
                geom->m_sound->m_level = 0.0f;
        }
    }

    if (m_fadeIn &&
        g_pSysInterface->m_frameTime.secs <= TIMETYPE(m_fadeIn + (m_begin + m_start)).secs)
    {
        m_volume += g_pSysInterface->m_frameDelta / m_fadeIn;
        ZSNDOBJ* geom = GetSound();
        if (geom)
            SetSoundVolume(geom, m_volume);
    }

    if (m_end)
    {
        float start = m_start;
        if (m_fadeOut && g_pSysInterface->m_frameTime.secs >= TIMETYPE(m_end + start).secs)
        {
            m_volume -= g_pSysInterface->m_frameDelta / m_fadeOut;
            ZSNDOBJ* geom = GetSound();
            if (geom)
                SetSoundVolume(geom, m_volume);
        }
        start = m_start;
        if (g_pSysInterface->m_frameTime.secs >= TIMETYPE(m_end + (start + m_fadeOut)).secs)
        {
            if (m_sound)
            {
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_sound);
                if (geom)
                    delete geom;
                m_sound = 0;
            }
            Deactivate(EventType::FrameUpdate, false);
        }
    }
    else
        Deactivate(EventType::FrameUpdate, false);
}

int ZSoundAnimation::Command(unsigned short command, void* data)
{
    if (command == m_startMessage)
    {
        m_actor = (REF)data;
        Activate(EventType::FrameUpdate);
    }
    return 0;
}

#pragma pack(push, 1)
class ZSoundSegment : public CBaseEvent<ZSNDOBJ>
{
public:
    ZSoundSegment();
    virtual void Init(ZSNDOBJ*, DBREAD&);
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Stop();
    virtual void ShowText();
    virtual void RemoveText();
    bool GetValues(DBREAD&);

    int m_wave;
    unsigned short m_startMessage;
    unsigned short m_stopMessage;
    bool m_started;
    bool m_active;
    bool m_apply;
    bool m_stopping;
    bool m_capture;
    float m_start;
    float m_begin;
    float m_end;
    float m_volume;
    float m_fadeIn;
    float m_fadeOut;
    float m_chance;
    bool m_subtitles;
    bool m_visible;
    bool m_show;
    unsigned short m_write;
    unsigned short m_clear;
    ZGEOM* m_display;
    ZGEOM* m_camera;
    char m_key[256];
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSNDOBJ_SoundSegment_ClassInfo(
    "ZSNDOBJ_SoundSegment", sizeof(ZSoundSegment), 0, "SoundSegment", "ZSNDOBJ",
    1, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundSegment>::AllocOne);

ZSoundSegment::ZSoundSegment()
{
    m_wave = 0;
    m_startMessage = REH2_REGISTER_MESSAGE("MSG_SOUNDSEGMENTSTART", 3256);
    m_stopMessage = REH2_REGISTER_MESSAGE("MSG_SOUNDSEGMENTSTOP", 3257);
    m_started = true;
    m_active = true;
    m_apply = false;
    m_stopping = false;
    m_capture = true;
    m_start = 0;
    m_begin = 0;
    m_end = 0;
    m_volume = 0;
    m_fadeIn = 0;
    m_fadeOut = 0;
    m_chance = 1.0f;
    m_subtitles = false;
    m_visible = false;
    m_show = false;
    m_display = 0;
    m_camera = 0;
    m_write = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 3275);
    m_clear = REH2_REGISTER_MESSAGE("SubTitlesClear", 3276);
    memset(m_key, 0, sizeof(m_key));
}

void ZSoundSegment::Init(ZSNDOBJ*, DBREAD& input)
{
    GetValues(input);
}

bool ZSoundSegment::GetValues(DBREAD& input)
{
    if (input.GetType() == DataTag::Long)
        m_active = (int)input != 0;
    if (input.GetType() == DataTag::ZMsg)
    {
        unsigned short message = input;
        if (message != m_startMessage &&
            (message == REH2_REGISTER_MESSAGE("Activate", 3303) ||
             message == REH2_REGISTER_MESSAGE("MSG_SOUNDSEGMENTSTOP", 3303)))
            m_startMessage = message;
    }
    if (input.GetType() == DataTag::ZMsg)
    {
        unsigned short message = input;
        if (message != m_stopMessage &&
            (message == REH2_REGISTER_MESSAGE("Activate", 3313) ||
             message == REH2_REGISTER_MESSAGE("MSG_SOUNDSEGMENTSTART", 3313)))
            m_stopMessage = message;
    }

    SoundTimeCode begin, end, fadeIn, fadeOut;
    begin.Read(input);
    end.Read(input);
    fadeIn.Read(input);
    fadeOut.Read(input);
    if (input.GetType() == DataTag::Float)
        m_chance = input;
    if (input.GetType() == DataTag::Long)
        m_subtitles = (int)input != 0;
    if (m_subtitles)
    {
        m_show = true;
        if (g_pSysInterface->m_sound && m_geom)
        {
            int wave = m_geom->m_sound->m_wave;
            const char* name = g_pSysInterface->m_sound->GetName(wave);
            if (name)
            {
                char key[256];
                GetSubtitleKey(name, key);
                strcpy(m_key, key);
            }
        }
    }

    m_begin = begin.Seconds();
    m_end = end.Seconds();
    m_fadeIn = fadeIn.Seconds();
    m_fadeOut = fadeOut.Seconds();
    if (!g_pSysInterface->m_engine->IsLoading())
    {
        if (m_geom)
            m_wave = m_geom->m_sound->m_originalWave;
        if (m_active)
        {
            if (g_pSysInterface->FRand(REH2_SOURCE_FILE, 3382) <= m_chance)
            {
                if (m_geom)
                {
                    float delay = m_begin * 1000.0f;
                    m_geom->m_sound->m_delay = delay * 0.001f;
                }
                m_apply = true;
                if (!m_begin && m_geom)
                    m_geom->m_sound->m_level = 0.0f;
            }
            else
            {
                if (m_geom)
                    delete m_geom;
                return true;
            }
        }
        else
        {
            Stop();
            m_started = false;
            Deactivate(EventType::FrameUpdate, false);
        }
        if (m_fadeIn && m_geom)
            m_geom->m_sound->m_level = 0.0f;
    }
    return true;
}

void ZSoundSegment::Stop()
{
    if (m_geom)
    {
        m_geom->Stop();
        m_geom->m_sound->m_wave = m_wave;
    }
}

void ZSoundSegment::FrameUpdate()
{
    if (!m_active)
        return;
    if (!m_begin && !m_fadeIn && m_geom)
        m_geom->m_sound->m_level = 1.0f;
    if (!m_start)
    {
        m_start = (g_pSysInterface->m_frameTime.secs -
            TIMETYPE(g_pSysInterface->m_frameDelta).secs) / 1024.0f;
        if (m_geom)
            m_volume = GetSoundVolume(m_geom);
    }
    if (g_pSysInterface->m_frameTime.secs < TIMETYPE(m_start + m_begin).secs)
        return;
    if (m_show)
    {
        ShowText();
        m_show = false;
    }
    if (!m_started)
    {
        if (m_geom)
            m_geom->Start();
        m_started = true;
    }
    if (m_apply && m_geom)
    {
        ZSoundExtend* extend = static_cast<ZSoundExtend*>(m_geom->GetEventData("SoundExtend"));
        if (extend)
            extend->SetValues();
        m_apply = false;
    }
    const float& start = m_start;
    if (m_end || m_stopping)
    {
        if (g_pSysInterface->m_frameTime.secs > TIMETYPE(start + m_fadeOut + m_end).secs)
        {
            m_stopping = false;
            Stop();
            m_started = false;
            m_active = false;
            RemoveText();
            Deactivate(EventType::FrameUpdate, false);
            return;
        }
        if (m_fadeOut && g_pSysInterface->m_frameTime.secs >= TIMETYPE(start + m_end).secs)
        {
            if (m_capture)
            {
                if (m_geom)
                    m_volume = GetSoundVolume(m_geom);
                m_capture = false;
            }
            m_volume -= g_pSysInterface->m_frameDelta / m_fadeOut;
            if (m_volume < 0.0f)
                m_volume = 0.0f;
            if (m_geom)
                SetSoundVolume(m_geom, m_volume);
        }
    }
    if (m_fadeIn && g_pSysInterface->m_frameTime.secs <= TIMETYPE(start + m_fadeIn + m_begin).secs && !m_stopping)
    {
        m_volume += g_pSysInterface->m_frameDelta / m_fadeIn;
        if (m_volume > 1.0f)
            m_volume = 1.0f;
        if (m_geom)
            SetSoundVolume(m_geom, m_volume);
    }
}

int ZSoundSegment::Command(unsigned short command, void*)
{
    if (!m_geom)
        return 0;
    if (command == m_startMessage)
    {
        if (!(m_geom->m_sound->m_flags & 8))
        {
            Stop();
            m_started = false;
        }
        if (m_subtitles)
            m_show = true;
        if (!m_started)
        {
            if (g_pSysInterface->FRand(REH2_SOURCE_FILE, 3498) <= m_chance)
            {
                m_active = true;
                m_apply = true;
                m_capture = true;
                m_start = 0;
                m_volume = 0;
                m_stopping = false;
                if (m_fadeIn)
                    m_geom->m_sound->m_level = 0.0f;
                Activate(EventType::FrameUpdate);
            }
        }
        else
        {
            m_start = 0;
            m_stopping = false;
            m_active = true;
            m_capture = true;
            Activate(EventType::FrameUpdate);
        }
    }
    if (command == m_stopMessage)
    {
        m_start = 0;
        m_end = 0;
        m_stopping = true;
        m_capture = true;
    }
    return 0;
}

void ZSoundSegment::ShowText()
{
    m_display = g_pSysInterface->m_engine->GeomRefToPtr(
        CComRead(g_pSysInterface->m_engine->GetSceneCom(), "rOSD"));
    m_camera = g_pSysInterface->m_engine->GeomRefToPtr(
        CComRead(g_pSysInterface->m_engine->GetSceneCom(), "DialogCamera"));
    m_write = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 3534);
    if (g_pSysInterface->m_engine->m_pLocaleResources && m_display)
    {
        Resource result;
        Resource* resource = g_pSysInterface->m_engine->m_pLocaleResources->GetResource(m_key, &result);
        if (resource)
        {
            const char* text = resource->GetText();
            resource->GetMetaInfo();
            m_visible = true;
            m_display->SendCommand(m_display, m_write, const_cast<char*>(text));
        }
    }
}

void ZSoundSegment::RemoveText()
{
    if (!m_visible)
        return;
    m_display = g_pSysInterface->m_engine->GeomRefToPtr(
        CComRead(g_pSysInterface->m_engine->GetSceneCom(), "rOSD"));
    m_clear = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 3555);
    if (m_display)
        m_display->SendCommand(m_display, m_clear, 0);
    m_visible = false;
}

bool ZSoundSegment::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    *game >> m_wave;
    *game >> m_startMessage;
    *game >> m_stopMessage;
    *game >> m_started;
    *game >> m_active;
    *game >> m_apply;
    *game >> m_stopping;
    *game >> m_capture;
    *game >> m_start;
    *game >> m_begin;
    *game >> m_end;
    *game >> m_volume;
    *game >> m_fadeIn;
    *game >> m_fadeOut;
    *game >> m_chance;
    *game >> m_subtitles;
    *game >> m_visible;
    *game >> m_show;
    return true;
}

bool ZSoundSegment::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << m_wave;
    *game << m_startMessage;
    *game << m_stopMessage;
    *game << m_started;
    *game << m_active;
    *game << m_apply;
    *game << m_stopping;
    *game << m_capture;
    *game << m_start;
    *game << m_begin;
    *game << m_end;
    *game << m_volume;
    *game << m_fadeIn;
    *game << m_fadeOut;
    *game << m_chance;
    *game << m_subtitles;
    *game << m_visible;
    *game << m_show;
    return true;
}

#pragma pack(push, 1)
template<class Value> struct SoundSegmentControl
{
    unsigned short startMessage;
    unsigned short stopMessage;
    bool active;
    bool started;
    float start;
    float begin;
    float end;
    float current;
    Value target;
    float rate;
    float chance;
};
#pragma pack(pop)

template<class Event> static inline bool SegmentReady(Event* owner)
{
    if (!owner->m_control.active)
        return false;
    if (!owner->m_control.start)
        owner->m_control.start = g_pSysInterface->m_frameTime.secs / 1024.0f;
    if (g_pSysInterface->m_frameTime.secs <
        TIMETYPE(owner->m_control.begin + owner->m_control.start).secs)
        return false;
    return true;
}

template<class Event> static inline void RestartSegment(Event* owner)
{
    owner->m_control.started = false;
    owner->m_control.start = 0;
    owner->m_control.active = true;
    owner->Activate(EventType::FrameUpdate);
}

template<class Event> static inline int CommandSegment(
    Event* owner, unsigned short command, void* data, int line)
{
    if (command == owner->m_control.startMessage)
    {
        if (g_pSysInterface->FRand(REH2_SOURCE_FILE, line) <= owner->m_control.chance)
        {
            if (data)
            {
                int* values = static_cast<int*>(data);
                owner->m_control.begin = (float)values[0];
                owner->m_control.end = (float)values[1];
                owner->m_control.target = values[2];
                if (owner->m_control.end && owner->m_control.begin < owner->m_control.end)
                    RestartSegment(owner);
            }
            else
                RestartSegment(owner);
        }
    }
    else if (command == owner->m_control.stopMessage)
    {
        owner->m_control.active = false;
        owner->Deactivate(EventType::FrameUpdate, false);
    }
    return 0;
}

template<class Event> static inline void LoadSegment(Event* owner, ZLoadGame* game)
{
    *game >> owner->m_control.startMessage;
    *game >> owner->m_control.stopMessage;
    *game >> owner->m_control.active;
    *game >> owner->m_control.started;
    *game >> owner->m_control.start;
    *game >> owner->m_control.begin;
    *game >> owner->m_control.end;
    *game >> owner->m_control.current;
    *game >> owner->m_control.target;
    *game >> owner->m_control.rate;
    *game >> owner->m_control.chance;
}

template<class Event> static inline bool ReadSegment(Event* owner, DBREAD& input, int line)
{
    if (input.GetType() == DataTag::ZMsg)
        owner->m_control.startMessage = input;
    if (input.GetType() == DataTag::ZMsg)
        owner->m_control.stopMessage = input;
    SoundTimeCode beginTime, endTime;
    beginTime.Read(input);
    endTime.Read(input);
    owner->m_control.target = input;
    if (input.GetType() == DataTag::Float)
        owner->m_control.chance = input;
    float first = beginTime.Seconds();
    float last = endTime.Seconds();
    if (g_pSysInterface->FRand(REH2_SOURCE_FILE, line) <= owner->m_control.chance)
        owner->m_control.active = true;
    else
        owner->m_control.active = false;
    if (owner->m_control.startMessage)
        owner->m_control.active = false;
    if (last && first < last)
    {
        owner->m_control.begin = first;
        owner->m_control.end = last;
    }
    else
        owner->Deactivate(EventType::FrameUpdate, false);
    return true;
}

template<class Event> static inline void SaveSegment(Event* owner, ZSaveGame* game)
{
    *game << owner->m_control.startMessage;
    *game << owner->m_control.stopMessage;
    *game << owner->m_control.active;
    *game << owner->m_control.started;
    *game << owner->m_control.start;
    *game << owner->m_control.begin;
    *game << owner->m_control.end;
    *game << owner->m_control.current;
    *game << owner->m_control.target;
    *game << owner->m_control.rate;
    *game << owner->m_control.chance;
}

#pragma pack(push, 1)
class ZSoundSegmentPitch : public CBaseEvent<ZSNDOBJ>
{
public:
    ZSoundSegmentPitch();
    virtual void Init(ZSNDOBJ*, DBREAD&);
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    bool GetValues(DBREAD&);

    SoundSegmentControl<int> m_control;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSNDOBJ_SoundSegmentPitch_ClassInfo(
    "ZSNDOBJ_SoundSegmentPitch", sizeof(ZSoundSegmentPitch), 0, "SoundSegmentPitch", "ZSNDOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundSegmentPitch>::AllocOne);

ZSoundSegmentPitch::ZSoundSegmentPitch()
{
    m_control.startMessage = 0;
    m_control.stopMessage = 0;
    m_control.active = true;
    m_control.started = false;
    m_control.start = 0;
    m_control.begin = 0;
    m_control.end = 0;
    m_control.current = 0;
    m_control.target = 0;
    m_control.rate = 0;
    m_control.chance = 1.0f;
}

void ZSoundSegmentPitch::Init(ZSNDOBJ*, DBREAD& input)
{
    GetValues(input);
}

bool ZSoundSegmentPitch::GetValues(DBREAD& input)
{
    return ReadSegment(this, input, 3658);
}

void ZSoundSegmentPitch::FrameUpdate()
{
    if (!SegmentReady(this))
        return;
    if (!m_control.started)
    {
        m_control.current = (float)m_geom->GetPitch();
        m_control.started = true;
        m_control.rate = (m_control.target - m_control.current) / (m_control.end - m_control.begin);
    }
    m_control.current += g_pSysInterface->m_frameDelta * m_control.rate;
    if (m_control.rate <= 0.0f)
    {
        if (m_control.current < m_control.target)
        {
            m_control.current = (float)m_control.target;
            Deactivate(EventType::FrameUpdate, false);
        }
    }
    else if (m_control.current > m_control.target)
    {
        m_control.current = (float)m_control.target;
        Deactivate(EventType::FrameUpdate, false);
    }
    if (g_pSysInterface->m_frameTime.secs >= TIMETYPE(m_control.end + m_control.start).secs)
    {
        m_control.current = (float)m_control.target;
        Deactivate(EventType::FrameUpdate, false);
    }
    m_geom->SetPitch((int)m_control.current);
}

int ZSoundSegmentPitch::Command(unsigned short command, void* data)
{
    return CommandSegment(this, command, data, 3719);
}

bool ZSoundSegmentPitch::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    LoadSegment(this, game);
    return true;
}

bool ZSoundSegmentPitch::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    SaveSegment(this, game);
    return true;
}

#pragma pack(push, 1)
class ZSoundSegmentVolume : public CBaseEvent<ZSNDOBJ>
{
public:
    ZSoundSegmentVolume();
    virtual void Init(ZSNDOBJ*, DBREAD&);
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    bool GetValues(DBREAD&);

    SoundSegmentControl<float> m_control;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSNDOBJ_SoundSegmentVolume_ClassInfo(
    "ZSNDOBJ_SoundSegmentVolume", sizeof(ZSoundSegmentVolume), 0, "SoundSegmentVolume", "ZSNDOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundSegmentVolume>::AllocOne);

ZSoundSegmentVolume::ZSoundSegmentVolume()
{
    m_control.startMessage = 0;
    m_control.stopMessage = 0;
    m_control.active = true;
    m_control.started = false;
    m_control.start = 0;
    m_control.begin = 0;
    m_control.end = 0;
    m_control.current = 0;
    m_control.target = 0;
    m_control.rate = 0;
    m_control.chance = 1.0f;
}

void ZSoundSegmentVolume::Init(ZSNDOBJ*, DBREAD& input)
{
    GetValues(input);
}

bool ZSoundSegmentVolume::GetValues(DBREAD& input)
{
    return ReadSegment(this, input, 3835);
}

void ZSoundSegmentVolume::FrameUpdate()
{
    float (__fastcall &logVolume)(float) = SoundLog10;
    if (!SegmentReady(this))
        return;
    if (!m_control.started)
    {
        m_control.current = 20.0f * logVolume(GetSoundVolume(m_geom));
        m_control.started = true;
        m_control.rate = (m_control.target - m_control.current) / (m_control.end - m_control.begin);
    }
    // The volume controller uses the reciprocal of the per-frame step.
    m_control.current += 1.0f / (g_pSysInterface->m_frameDelta * m_control.rate);
    if (m_control.rate >= 0.0f)
    {
        if (m_control.current > m_control.target)
            m_control.current = m_control.target;
    }
    else if (m_control.current < m_control.target)
        m_control.current = m_control.target;
    SetSoundVolume(m_geom, SignedPower(10.0f, m_control.current * 0.05f));
    if (g_pSysInterface->m_frameTime.secs >= TIMETYPE(m_control.end + m_control.start).secs)
        Deactivate(EventType::FrameUpdate, false);
}

int ZSoundSegmentVolume::Command(unsigned short command, void* data)
{
    return CommandSegment(this, command, data, 3886);
}

bool ZSoundSegmentVolume::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    LoadSegment(this, game);
    return true;
}

bool ZSoundSegmentVolume::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    SaveSegment(this, game);
    return true;
}

#pragma pack(push, 1)
class ZCharacterSound : public CBaseEvent<ZIKLNKOBJ>
{
public:
    virtual void Init(ZIKLNKOBJ*, DBREAD&);
    virtual void FrameUpdate();

    int m_kind;
    int m_value;
    float m_delay;
    TIMETYPE m_start;
    float m_minDistance;
    int m_volume;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZIKLNKOBJ_CharacterSound_ClassInfo(
    "ZIKLNKOBJ_CharacterSound", sizeof(ZCharacterSound), 0, "CharacterSound", "ZIKLNKOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZCharacterSound>::AllocOne);

void ZCharacterSound::Init(ZIKLNKOBJ*, DBREAD& input)
{
    m_kind = input;
    m_value = input;
    m_delay = input;
    m_minDistance = input;
    m_volume = input;
    m_start = g_pSysInterface->m_frameTime;
}

void ZCharacterSound::FrameUpdate()
{
    if (!g_pSysInterface->m_sound)
    {
        Remove();
        return;
    }
    if (g_pSysInterface->m_frameTime.secs - m_start.secs < TIMETYPE(m_delay).secs)
        return;

    switch (m_kind)
    {
    case 0:
        {
            // As in ZSoundAnimation, the caller resolves an SREF as geometry.
            SREF ref = m_geom->PlaySoundSpeech(m_value, SoundEvent::Suppress, 0);
            ZSNDOBJ* geom = static_cast<ZSNDOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (geom && g_pSysInterface->m_sound->IsWave(m_value))
            {
                geom->m_sound->m_volume = (float)m_volume;
                geom->SetMinDistance(m_minDistance);
            }
        }
        break;
    case 1:
        m_geom->PlaySoundFootStep(m_value != 0);
        break;
    }
    Remove();
}

#pragma pack(push, 1)
class ZMusicSegment : public CBaseEvent<ZGEOM>
{
public:
    ZMusicSegment();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual int* GetInfo();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    int m_kind;
    int m_valueA;
    unsigned int m_valueB;
    int m_valueC;
    bool m_flag;
    float m_values[3];
    int m_info[8];
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_MusicSegment_ClassInfo(
    "ZGEOM_MusicSegment", sizeof(ZMusicSegment), 0, "MusicSegment", "ZGEOM",
    0, EventType::Init,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZMusicSegment>::AllocOne);

ZMusicSegment::ZMusicSegment()
{
    m_kind = 0;
    m_valueA = 0;
    m_valueB = 0;
    m_valueC = 0;
    m_flag = true;
    m_values[0] = 0;
    m_values[1] = 0;
    m_values[2] = 0;
    memset(m_info, 0, sizeof(m_info));
}

void ZMusicSegment::Init(ZGEOM*, DBREAD& input)
{
    switch ((unsigned int)input)
    {
    case 0: m_kind = 0; break;
    case 1: m_kind = 1; break;
    case 2: m_kind = 2; break;
    }
    m_valueA = input;
    m_valueB = input;
    m_valueC = input;
    m_flag = (int)input != 0;
    if (input.GetType() == DataTag::Float)
    {
        m_values[0] = input;
        m_values[1] = input;
        m_values[2] = input;
    }
}

int* ZMusicSegment::GetInfo()
{
    m_info[0] = m_kind;
    m_info[1] = m_valueA;
    m_info[2] = m_valueB;
    m_info[3] = m_valueC;
    m_info[4] = m_flag;
    m_info[5] = (int)m_values[0];
    m_info[6] = (int)m_values[1];
    m_info[7] = (int)m_values[2];
    return m_info;
}

bool ZMusicSegment::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    *game >> m_kind;
    *game >> m_valueA;
    *game >> m_valueB;
    *game >> m_valueC;
    *game >> m_flag;
    *game >> m_values[0];
    *game >> m_values[1];
    *game >> m_values[2];
    return true;
}

bool ZMusicSegment::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << m_kind;
    *game << m_valueA;
    *game << m_valueB;
    *game << m_valueC;
    *game << m_flag;
    *game << m_values[0];
    *game << m_values[1];
    *game << m_values[2];
    return true;
}

#pragma pack(push, 1)
class ZMusicControl : public CBaseEvent<ZGROUP>
{
public:
    ZMusicControl();
    virtual void Init(ZGROUP*, DBREAD&);
    virtual void FrameUpdate();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void SendMusicInfo(unsigned short);
    virtual unsigned int GetCurrentRoom();
    virtual void SetHistory(unsigned int);
    virtual void CheckInside(unsigned int);
    virtual void SendMessage(unsigned short, void*);
    bool GetValues(DBREAD&);

    unsigned int m_source;
    REFTAB32 m_rooms;
    unsigned int m_receiver;
    REFTAB32 m_segments;
    unsigned short m_enter;
    unsigned short m_leave;
    bool m_useCamera;
    unsigned int m_unknown_01d7;
    unsigned short m_stackSize;
    unsigned short m_location;
    unsigned short m_preAction;
    unsigned short m_action;
    bool m_inside;
    bool m_first;
    int m_counts[3];
    TIMETYPE m_last;
    unsigned int m_previous;
    unsigned int m_current;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_MusicControl_ClassInfo(
    "ZGROUP_MusicControl", sizeof(ZMusicControl), 0, "MusicControl", "ZGROUP",
    0, EventType::Init | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZMusicControl>::AllocOne);

ZMusicControl::ZMusicControl()
{
    m_source = 0;
    m_receiver = 0;
    m_enter = 0;
    m_leave = 0;
    m_useCamera = true;
    m_unknown_01d7 = 0;
    m_first = true;
    m_inside = false;
    m_last = TIMETYPE();
    m_previous = 1;
    m_current = 1;
    memset(m_counts, 0, sizeof(m_counts));
    m_stackSize = REH2_REGISTER_MESSAGE("MusicStackSize", 4549);
    m_location = REH2_REGISTER_MESSAGE("SetMusicLocation", 4550);
    m_preAction = REH2_REGISTER_MESSAGE("SetMusicPreAction", 4551);
    m_action = REH2_REGISTER_MESSAGE("SetMusicAction", 4552);
}

void ZMusicControl::Init(ZGROUP*, DBREAD& input)
{
    GetValues(input);
}

bool ZMusicControl::GetValues(DBREAD& input)
{
    m_source = input;
    input.GetRefTab(&m_rooms);
    m_receiver = input;
    input.GetRefTab(&m_segments);
    m_enter = input;
    m_leave = input;
    m_useCamera = (int)input != 0;
    return true;
}

void ZMusicControl::SendMusicInfo(unsigned short message)
{
    memset(m_counts, 0, sizeof(m_counts));
    REFTAB* segments = &m_segments;
    if (segments)
    {
        RefRun it;
        segments->RunInitNxtRef(&it);
        for (unsigned int ref = segments->RunNxtRef(&it); it._RunPtr; ref = segments->RunNxtRef(&it))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            ZMusicSegment* segment = static_cast<ZMusicSegment*>(geom->GetEventData("MusicSegment"));
            if (segment)
            {
                int* info = segment->GetInfo();
                switch (info[0])
                {
                case 0: ++m_counts[0]; break;
                case 1: ++m_counts[1]; break;
                case 2: ++m_counts[2]; break;
                }
                SendMessage(message, info);
            }
        }
    }
    SendMessage(m_stackSize, m_counts);
}

bool ZMusicControl::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    *game >> m_inside;
    *game >> m_first;
    *game >> m_last;
    *game >> m_previous;
    *game >> m_current;
    *game >> m_stackSize;
    *game >> m_location;
    *game >> m_preAction;
    *game >> m_action;
    GetValues(*GetInput());
    return true;
}

bool ZMusicControl::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << m_inside;
    *game << m_first;
    *game << m_last;
    *game << m_previous;
    *game << m_current;
    *game << m_stackSize;
    *game << m_location;
    *game << m_preAction;
    *game << m_action;
    return true;
}

void ZMusicControl::FrameUpdate()
{
    if (g_pSysInterface->m_frameTime.secs - m_last.secs > 1024)
    {
        m_last = g_pSysInterface->m_frameTime;
        unsigned int room = GetCurrentRoom();
        if (room)
        {
            CheckInside(room);
            m_first = false;
        }
    }
}

void ZMusicControl::SetHistory(unsigned int root)
{
    m_previous = m_current;
    m_current = root;
}

void ZMusicControl::CheckInside(unsigned int room)
{
    REFTAB* rooms = &m_rooms;
    if (rooms)
    {
        RefRun it;
        rooms->RunInitNxtRef(&it);
        for (unsigned int ref = rooms->RunNxtRef(&it); it._RunPtr; ref = rooms->RunNxtRef(&it))
        {
            if (ref == room)
            {
                if (m_first || !m_inside)
                {
                    m_inside = true;
                    if (g_pSysInterface->m_engine->GeomRefToPtr(room) != g_pSysInterface->m_engine->m_pRoot)
                    {
                        if (m_current != 1 || m_previous)
                            SendMusicInfo(m_enter);
                        SetHistory(0);
                    }
                    else
                        SetHistory(1);
                }
                return;
            }
        }
    }
    if (m_inside)
    {
        m_inside = false;
        if (g_pSysInterface->m_engine->GeomRefToPtr(room) != g_pSysInterface->m_engine->m_pRoot)
        {
            if (m_current != 1 || m_previous)
                SendMessage(m_leave, 0);
            SetHistory(0);
        }
        else
            SetHistory(1);
    }
}

unsigned int ZMusicControl::GetCurrentRoom()
{
    ZROOM* room;
    if (!m_useCamera)
        room = g_pSysInterface->m_engine->GeomRefToPtr(m_source)->m_pBaseGeom->GetOwnerRoom();
    else
    {
        unsigned int ref = g_pSysInterface->m_currentRender->GetCamera(0);
        room = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref))->CurrentRoom();
    }
    if (!room)
        room = g_pSysInterface->m_engine->m_pRoot;
    return g_pSysInterface->m_engine->GeomPtrToRef(room);
}

void ZMusicControl::SendMessage(unsigned short message, void* data)
{
    ZGEOM* receiver = g_pSysInterface->m_engine->GeomRefToPtr(m_receiver);
    if (receiver)
        receiver->SendCommand(message, data, 0);
}

#pragma pack(push, 1)
class ZSoundAmbient : public CBaseEvent<ZSNDOBJ>
{
public:
    ZSoundAmbient();
    virtual void Init(ZSNDOBJ*, DBREAD&);
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual bool CanPlayInRoom(ZGEOM*);
    virtual ZGEOM* GetCurrentRoom();
    virtual void ActivateEvents(bool);
    bool GetValues(DBREAD&);

    ZSoundSpline* m_spline;
    ZSoundVolumetricSource* m_source;
    ZSoundRandomVolume* m_random;
    ZSoundExtend* m_extend;
    unsigned short m_valueA;
    unsigned short m_valueB;
    REFTAB32 m_allowed;
    REFTAB32 m_excluded;
    TIMETYPE m_last;
    float m_previous;
    float m_level;
    float m_fadeIn;
    float m_fadeOut;
    bool m_playing;
    bool m_inside;
    bool m_refresh;
    bool m_fading;

    REFTAB* AllowedRooms() { return &m_allowed; }
    REFTAB* ExcludedRooms() { return &m_excluded; }

    void SetVolume(float volume)
    {
        m_geom->m_sound->m_level = volume;
    }

    void ReadInput(DBREAD& input)
    {
        input.GetRefTab(&m_allowed);
        input.GetRefTab(&m_excluded);
        m_fadeIn = input;
        m_fadeOut = input;
        if (m_geom->m_sound->m_type != SoundType::Spatial3D)
            m_geom->m_sound->SetAutoCull(false);
    }

    void FindEvents()
    {
        m_spline = static_cast<ZSoundSpline*>(m_geom->GetEventData("SoundSpline"));
        m_source = static_cast<ZSoundVolumetricSource*>(m_geom->GetEventData("SoundVolumetricSource"));
        m_random = static_cast<ZSoundRandomVolume*>(m_geom->GetEventData("SoundRandomVolume"));
        m_extend = static_cast<ZSoundExtend*>(m_geom->GetEventData("SoundExtend"));
    }
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSNDOBJ_SoundAmbient_ClassInfo(
    "ZSNDOBJ_SoundAmbient", sizeof(ZSoundAmbient), 0, "SoundAmbient", "ZSNDOBJ",
    0, EventType::Init | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundAmbient>::AllocOne);

ZSoundAmbient::ZSoundAmbient()
{
    m_spline = 0;
    m_source = 0;
    m_random = 0;
    m_extend = 0;
}

void ZSoundAmbient::Init(ZSNDOBJ*, DBREAD& input)
{
    GetValues(input);
}

bool ZSoundAmbient::GetValues(DBREAD& input)
{
    ReadInput(input);
    m_previous = 1.0f;
    m_level = 0.0f;
    m_last = TIMETYPE(-0.7f);
    m_fading = false;
    m_playing = true;
    m_refresh = true;
    m_inside = true;
    FindEvents();
    return true;
}

bool ZSoundAmbient::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    *game >> m_valueA;
    *game >> m_valueB;
    *game >> m_last;
    *game >> m_previous;
    *game >> m_level;
    *game >> m_playing;
    *game >> m_inside;
    *game >> m_refresh;
    *game >> m_fading;
    return true;
}

void ZSoundAmbient::Load2()
{
    ReadInput(*GetInput());
    FindEvents();
}

bool ZSoundAmbient::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << m_valueA;
    *game << m_valueB;
    *game << m_last;
    *game << m_previous;
    *game << m_level;
    *game << m_playing;
    *game << m_inside;
    *game << m_refresh;
    *game << m_fading;
    return true;
}

bool ZSoundAmbient::CanPlayInRoom(ZGEOM* room)
{
    return SoundRoomAllowed(this, room, true);
}

void ZSoundAmbient::FrameUpdate()
{
    if (g_pSysInterface->m_frameTime.secs - m_last.secs <= 71)
        return;
    m_last = g_pSysInterface->m_frameTime;
    if (m_geom->m_playing && !m_playing)
    {
        m_playing = true;
        m_refresh = true;
    }

    ZGEOM* room = GetCurrentRoom();
    if (CanPlayInRoom(room))
    {
        if (m_level == 0.0f && !m_playing)
        {
            m_geom->Start();
            if (m_extend)
                m_extend->SetValues();
            m_playing = true;
            m_refresh = true;
        }
        m_level += (1.0f / m_fadeIn) * g_pSysInterface->m_frameDelta;
        if (!m_inside)
        {
            m_inside = true;
            ActivateEvents(true);
        }
    }
    else
    {
        m_level -= (1.0f / m_fadeOut) * g_pSysInterface->m_frameDelta;
        if (m_inside)
        {
            m_inside = false;
            ActivateEvents(false);
        }
    }

    m_fading = true;
    if (m_level > 1.0f)
    {
        m_level = 1.0f;
        m_fading = false;
    }
    else if (m_level <= 0.0f)
    {
        if (m_playing)
        {
            SetVolume(0.0f);
            m_geom->Stop();
            m_playing = false;
            m_refresh = false;
        }
        m_level = 0.0f;
        m_fading = false;
    }

    if (m_fading)
    {
        if (m_refresh || m_geom->m_sound->m_level != m_previous)
        {
            m_refresh = false;
            float level;
            if (m_spline)
            {
                m_spline->ActivateVolume(false);
                level = m_spline->m_level;
            }
            else if (m_source)
            {
                m_source->ActivateVolume(false);
                level = m_source->m_level;
            }
            else if (m_random)
            {
                m_random->ActivateVolume(false);
                level = m_random->m_start;
            }
            else
            {
                m_previous = m_geom->m_sound->m_level * m_level;
                SetVolume(m_previous);
                return;
            }
            SetVolume(level * m_level);
            m_previous = m_level;
        }
        else
        {
            SetVolume(m_level);
            m_previous = m_level;
        }
    }
    else
    {
        if (m_spline)
            m_spline->ActivateVolume(true);
        if (m_source)
            m_source->ActivateVolume(true);
        if (m_random)
            m_random->ActivateVolume(true);
    }
}

int ZSoundAmbient::Command(unsigned short, void*)
{
    return 0;
}

ZGEOM* ZSoundAmbient::GetCurrentRoom()
{
    return CurrentSoundRoom();
}

void ZSoundAmbient::ActivateEvents(bool active)
{
    if (m_spline)
        m_spline->ActivateFrameUpdate(active);
    if (m_source)
        m_source->ActivateFrameUpdate(active);
    if (m_random)
        m_random->ActivateFrameUpdate(active);
}

#pragma pack(push, 1)
class ZSoundVolumeList : public CBaseEvent<ZLIST>
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();

    enum State { Rising, Falling };
    State m_state;
    float m_base;
    float m_valueB;
    float m_start;
    float m_range;
    float m_interval;
    float m_chance;
    float m_minDuration;
    float m_maxDuration;
    int m_ticks;
    int m_step;
    TIMETYPE m_last;
    float m_period;
    float m_duration;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_SoundVolumeList_ClassInfo(
    "ZLIST_SoundVolumeList", sizeof(ZSoundVolumeList), 0, "SoundVolumeList", "ZLIST",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundVolumeList>::AllocOne);

void ZSoundVolumeList::Init(ZLIST*, DBREAD& input)
{
    ReadRandomVolume(this, input);
    m_state = Rising;
    m_base = 1.0f;
    m_start = 1.0f;
    m_valueB = 1.0f;
    m_last = TIMETYPE(m_period);
    m_ticks = 1;
    m_step = 0;
    m_duration = -1.0f;
}

bool ZSoundVolumeList::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    int state;
    *game >> state;
    m_state = (State)state;
    *game >> m_base;
    *game >> m_start;
    LoadSoundVariation(this, game);
    return true;
}

bool ZSoundVolumeList::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << (int)m_state;
    *game << m_base;
    *game << m_start;
    SaveSoundVariation(this, game);
    return true;
}

void ZSoundVolumeList::End()
{
}

void ZSoundVolumeList::FrameUpdate()
{
}

#pragma pack(push, 1)
class ZSoundPitchList : public CBaseEvent<ZLIST>
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();

    enum State { Rising, Falling };
    State m_state;
    int m_pitch;
    int m_valueB;
    int m_target;
    float m_previous;
    float m_current;
    float m_range;
    float m_interval;
    float m_chance;
    float m_minDuration;
    float m_maxDuration;
    int m_ticks;
    int m_step;
    TIMETYPE m_last;
    TIMETYPE m_period;
    float m_duration;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_SoundPitchList_ClassInfo(
    "ZLIST_SoundPitchList", sizeof(ZSoundPitchList), 0, "SoundPitchList", "ZLIST",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSoundPitchList>::AllocOne);

void ZSoundPitchList::Init(ZLIST*, DBREAD& input)
{
    m_pitch = input;
    m_valueB = input;
    m_interval = input;
    m_chance = input;
    m_minDuration = input;
    m_maxDuration = input;
    const float& period = (float)input;
    m_period = TIMETYPE(period);
    m_state = Rising;
    m_target = 0;
    m_current = 0.0f;
    m_previous = 0.0f;
    m_range = (float)m_pitch;
    m_last = m_period;
    m_ticks = 1;
    m_step = 0;
    m_duration = -1.0f;
}

bool ZSoundPitchList::Load(ZLoadGame* game)
{
    m_flags &= ~0x40;
    int state;
    *game >> state;
    m_state = (State)state;
    *game >> m_pitch;
    *game >> m_valueB;
    *game >> m_target;
    *game >> m_current;
    LoadSoundVariation(this, game);
    return true;
}

bool ZSoundPitchList::Save(ZSaveGame* game)
{
    m_flags &= ~0x40;
    *game << (int)m_state;
    *game << m_pitch;
    *game << m_valueB;
    *game << m_target;
    *game << m_current;
    SaveSoundVariation(this, game);
    return true;
}

void ZSoundPitchList::End()
{
}

void ZSoundPitchList::FrameUpdate()
{
    if (!g_pSysInterface->m_sound)
        return;

    float dt = (g_pSysInterface->m_frameTime.secs - m_last.secs) / 1024.0f;
    if (TIMETYPE(dt).secs <= m_period.secs)
        return;
    m_last = g_pSysInterface->m_frameTime;
    if (m_step * dt <= m_duration)
    {
        switch (m_state)
        {
        case Rising:
            m_current += ((m_target - m_current) / m_duration) * (m_ticks * dt);
            break;
        case Falling:
            m_current -= ((m_range - (m_target - m_current)) / m_duration) * (m_ticks * dt);
            break;
        }
        ++m_step;
        REFTAB* list = m_geom->m_refs;
        if (list && list->Count())
        {
            int delta = (int)(m_previous - m_current);
            if (delta)
            {
                RefRun it;
                list->RunInitNxtRef(&it);
                for (unsigned int ref = list->RunNxtRef(&it); it._RunPtr; ref = list->RunNxtRef(&it))
                {
                    ZSNDOBJ* sound = static_cast<ZSNDOBJ*>(
                        g_pSysInterface->m_engine->GeomRefToPtr(ref));
                    if (sound)
                        sound->SetPitch(sound->GetPitch() + delta);
                }
                m_previous = m_current;
            }
        }
    }
    if (BeginSoundVariation(this, dt, 5220, 5223))
    {
        switch (m_state)
        {
        case Rising:
            m_state = Falling;
            break;
        case Falling:
            m_state = Rising;
            break;
        }
    }
    ++m_ticks;
}
