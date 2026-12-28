#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\projectilehit.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/geomsextend/hitinfo.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath_inline.h"

#pragma pack(push, 1)
class CProjectileHit : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void SendCommand();

    bool m_testVolume;
    unsigned int m_receiver;
    unsigned int m_volume;
    unsigned short m_projectileHit;
    unsigned short m_message;
    // Serialized on both platforms. Neither Init nor Command writes this field.
    bool m_savedFlag;
    // The earlier event dispatch tests ScriptEvent. Retail only reads and saves it.
    bool m_scriptEvent;
};

class CProjectileHitMsgPos : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void SendCommand();

    bool m_testVolume;
    unsigned int m_receiver;
    unsigned int m_volume;
    unsigned int m_position;
    unsigned short m_projectileHit;
    unsigned short m_message;
    // Serialized on both platforms. Neither Init nor Command writes this field.
    bool m_savedFlag;
    // The earlier event dispatch tests ScriptEvent. Retail only reads and saves it.
    bool m_scriptEvent;
};
#pragma pack(pop)

// Shared source for the two event implementations. The position reference in
// CProjectileHitMsgPos shifts all fields following m_volume.
template<class Event>
static inline void ReadProjectileHit(Event* event, DBREAD& input)
{
    event->m_receiver = input;
    event->m_message = input;
    event->m_volume = input;
    event->m_scriptEvent = static_cast<int>(input) != 0;
}

template<class Event>
static inline void RegisterProjectileHit(Event* event, int line)
{
    event->m_projectileHit = REH2_REGISTER_MESSAGE("ProjectileHit", line);
}

template<class Event>
static inline void InitProjectileHit(Event* event, int line)
{
    if (event->m_volume)
        event->m_testVolume = true;
    else
        event->m_testVolume = false;
    RegisterProjectileHit(event, line);
}

template<class Event>
static inline int HandleProjectileHit(Event* event, unsigned short message, void* data)
{
    if (message == event->m_projectileHit && g_pSysInterface->m_engine->GeomRefToPtr(event->m_receiver))
    {
        bool send = true;
        if (event->m_testVolume)
        {
            float point[3];
            vcpy(point, static_cast<SHitInfo*>(data)->collision->cp);
            ZGEOM* volume = g_pSysInterface->m_engine->GeomRefToPtr(event->m_volume);
            volume->GetLocalPoint(point);
            send = volume->CheckPointInside(point, 0.0f) != 0;
        }
        if (send)
            event->SendCommand();
    }
    return 0;
}

template<class Event>
static inline void SaveProjectileHit(Event* event, ZSaveGame* game)
{
    *game << event->m_testVolume;
    *game << event->m_receiver;
    *game << event->m_volume;
    *game << event->m_savedFlag;
    *game << event->m_scriptEvent;
    *game << event->m_message;
}

template<class Event>
static inline void LoadProjectileHit(Event* event, ZLoadGame* game)
{
    *game >> event->m_testVolume;
    *game >> event->m_receiver;
    *game >> event->m_volume;
    *game >> event->m_savedFlag;
    *game >> event->m_scriptEvent;
    *game >> event->m_message;
}

template<class Event>
static inline void SendProjectileHit(Event* event)
{
    event->m_geom->SendCommand(g_pSysInterface->m_engine->GeomRefToPtr(event->m_receiver),
        event->m_message, (void*)g_pSysInterface->m_engine->GeomPtrToRef(event->m_geom));
}

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ProjectileHit_ClassInfo(
    "ZGEOM_ProjectileHit", sizeof(CProjectileHit), 0, "ProjectileHit", "ZGEOM",
    0, EventType::Init | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CProjectileHit>::AllocOne);

void CProjectileHit::Init(ZGEOM*, DBREAD& input)
{
    ReadProjectileHit(this, input);
    InitProjectileHit(this, 45);
}

int CProjectileHit::Command(unsigned short message, void* data)
{
    return HandleProjectileHit(this, message, data);
}

void CProjectileHit::SendCommand()
{
    SendProjectileHit(this);
}

bool CProjectileHit::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    SaveProjectileHit(this, game);
    return true;
}

bool CProjectileHit::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    LoadProjectileHit(this, game);
    RegisterProjectileHit(this, 163);
    return true;
}

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ProjectileHitMsgPos_ClassInfo(
    "ZGEOM_ProjectileHitMsgPos", sizeof(CProjectileHitMsgPos), 0, "ProjectileHitMsgPos", "ZGEOM",
    0, EventType::Init | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CProjectileHitMsgPos>::AllocOne);

void CProjectileHitMsgPos::Init(ZGEOM*, DBREAD& input)
{
    ReadProjectileHit(this, input);
    m_position = input;
    InitProjectileHit(this, 197);
}

int CProjectileHitMsgPos::Command(unsigned short message, void* data)
{
    return HandleProjectileHit(this, message, data);
}

void CProjectileHitMsgPos::SendCommand()
{
    if (m_position)
    {
        struct Message
        {
            unsigned int source;
            unsigned int position;
        } data;
        data.source = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
        data.position = m_position;
        m_geom->SendCommand(g_pSysInterface->m_engine->GeomRefToPtr(m_receiver), m_message, &data);
    }
    else
        SendProjectileHit(this);
}

bool CProjectileHitMsgPos::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    SaveProjectileHit(this, game);
    *game << m_position;
    return true;
}

bool CProjectileHitMsgPos::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    LoadProjectileHit(this, game);
    *game >> m_position;
    RegisterProjectileHit(this, 316);
    return true;
}
