#ifndef REH2_BASE_EVENT_H
#define REH2_BASE_EVENT_H

#include "engine/classinfo.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysmemnew.h"
#include "engine/system/sysinterface.h"
#include "engine/system/debugbreak.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/timetype.h"
#include "engine/zstdlib/dbread.h"

#include "eventtype.h"

struct CTimeData;

// Additional routine mask bits inferred from initialization, update
// filtering and the shared instance count in ZROUTCLASSINFO.
namespace RoutCase
{
    enum
    {
        UpdateWhenPaused = 0x100,
        InitWhenInactive = 0x200,
        OneInstance = 0x800
    };
}

// Inferred masks for ZEventBase +8. These are independent of the
// event types in m_mask and active update lists in m_active.
namespace EventFlag
{
    enum
    {
        RemoveRequested = 1,
        AddedAtRunTime = 2,      // Set by AddEventRunTime.
        InitCalled = 4,
        Init2Called = 8,
        CreatedAtRunTime = 0x10, // NewEventClass tests the engine mode.
        BaseConRout = 0x20,
        SaveLoadPending = 0x40,
        PostLoadPending = 0x80,
        EndForRemoval = 0x100
    };
}

#pragma pack(push, 1)
class EVENTDAT
{
public:
    EVENTDAT();
    virtual ~EVENTDAT();

    CTimeData* m_timeData;
    DBREAD m_reader;
    DBREAD m_start;
    int m_type;
    void* m_data;
    int m_value;
    unsigned int m_owner;
    unsigned short m_command;
};
#pragma pack(pop)

#pragma pack(push, 1)
// The two PS2 destructor entries occupy one Windows virtual slot.
class ZEventBase
{
public:
    ZEventBase();
    // Inferred helper for both allocation paths. Only operator new checks for failure.
    static void* AllocEventRam(unsigned int size)
    {
        return g_pSysInterface->m_engine->m_pGeomBuffer->AllocEventRam(size);
    }

    static void* operator new(unsigned int size);
    static void operator delete(void* data);
    static void* operator new(unsigned int, void* memory) { return memory; }
    static void operator delete(void* data, void*) { operator delete(data); }
    void OnlyUpdateMe(bool only);
    virtual void ExpandBounds(float*, float*, float*, ZBaseGeom*);
    virtual ~ZEventBase();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual bool SaveBase(ZSaveGame*);
    virtual bool LoadBase(ZLoadGame*);
    virtual void RegisterInstance(unsigned int);
    virtual void Load2();
    virtual void Load3();
    virtual DBREAD* GetInput();
    virtual void TimeUpdate();
    virtual void FrameUpdate();
    virtual void PushPopScene(bool);
    virtual int Command(unsigned short, void*);
    virtual int DoEvent(EVENTDAT*);
    virtual void EditorCommand(unsigned short, void*);
    virtual void Delete(ZGEOM* owner);
    virtual void SetPause(float seconds);
    virtual void UnPause();
    virtual void Remove();
    virtual int Call(unsigned int, void*, int);
    virtual void SetTimerInterval(float interval);
    virtual void Activate(unsigned int mask);
    virtual void Deactivate(unsigned int flags, bool);
    virtual void SetEventControl(unsigned int, unsigned int);

    char* m_name;
    unsigned int m_flags;
    int m_disabled;
    int m_priority;
    float m_interval;
    TIMETYPE m_time;
    TIMETYPE m_pause;
    unsigned int m_mask;
    unsigned int m_active;
    unsigned int m_classCall;
    EVENTDAT m_event;
    unsigned int m_order;
    ZEventBase* m_next;
    ZEventBase* m_prev;
    unsigned int m_allocSize;
    unsigned int m_inputIndex;
    ZGEOM* m_owner;
    unsigned int m_listFlags;
};

// The three abstract slots are filled by CBaseEvent<T> in the PS2 tables.
class ZBaseConRout : public ZEventBase
{
public:
    ZBaseConRout();
    virtual int DoEvent(EVENTDAT*);
    virtual void InitBaseConRout(ZROUTCLASSINFO*, int);
    virtual void Init(DBREAD&) = 0;
    virtual void Init2();
    virtual int UnknownCommand(unsigned short, void*);
    virtual void End();
    virtual bool DetachFromGeom() = 0;
    virtual bool AttachToGeom(ZGEOM*) = 0;

    ZROUTCLASSINFO* m_routInfo;
};

template<class T>
class CBaseEvent : public ZBaseConRout
{
public:
    CBaseEvent() : m_geom(0) {}

    virtual ~CBaseEvent()
    {
        m_geom = 0;
        m_owner = 0;
    }

    virtual void Init(DBREAD& input) { Init(m_geom, input); }

    virtual bool DetachFromGeom()
    {
        if (!m_geom)
            return false;
        m_event.m_owner = 0;
        m_geom = 0;
        m_owner = 0;
        return true;
    }

    virtual bool AttachToGeom(ZGEOM* geom)
    {
        T* owner = reinterpret_cast<T*>(geom);
        if (owner != m_geom)
        {
            if (m_geom)
                DetachFromGeom();
            m_event.m_owner = g_pSysInterface->m_engine->GeomPtrToRef(geom);
            m_geom = owner;
            m_owner = geom;
        }
        return true;
    }

    virtual void Init(T*, DBREAD&) {}

    T* m_geom;
};

#pragma pack(pop)

extern void (__fastcall* g_pInt3Handler)();

inline void* ZEventBase::operator new(unsigned int size)
{
    void* event = AllocEventRam(size);
    if (!event)
    {
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
    return event;
}

inline void ZEventBase::ExpandBounds(float*, float*, float*, ZBaseGeom*) {}

inline bool ZEventBase::Save(ZSaveGame*)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    return true;
}

inline bool ZEventBase::Load(ZLoadGame*)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    return true;
}

inline bool ZEventBase::SaveBase(ZSaveGame* save)
{
    save->Add(&m_disabled, sizeof(m_disabled));
    save->Add(&m_flags, sizeof(m_flags));
    save->Add(&m_priority, sizeof(m_priority));
    save->Add(&m_mask, sizeof(m_mask));
    save->Add(&m_active, sizeof(m_active));
    save->Add(&m_interval, sizeof(m_interval));
    save->Add(&m_time, sizeof(m_time));
    save->Add(&m_pause, sizeof(m_pause));
    save->Add(&m_event.m_owner, sizeof(m_event.m_owner));
    save->Add(&m_event.m_type, sizeof(m_event.m_type));
    save->Add(&m_classCall, sizeof(m_classCall));
    save->Add(&m_inputIndex, sizeof(m_inputIndex));
    return true;
}

inline bool ZEventBase::LoadBase(ZLoadGame* load)
{
    unsigned int mask;
    unsigned int active;
    load->Get(&m_disabled, sizeof(m_disabled));
    load->Get(&m_flags, sizeof(m_flags));
    load->Get(&m_priority, sizeof(m_priority));
    load->Get(&mask, sizeof(mask));
    load->Get(&active, sizeof(active));
    load->Get(&m_interval, sizeof(m_interval));
    load->Get(&m_time, sizeof(m_time));
    load->Get(&m_pause, sizeof(m_pause));
    load->Get(&m_event.m_owner, sizeof(m_event.m_owner));
    load->Get(&m_event.m_type, sizeof(m_event.m_type));
    load->Get(&m_classCall, sizeof(m_classCall));
    load->Get(&m_inputIndex, sizeof(m_inputIndex));

    ZGeomBuffer* buffer = g_pSysInterface->m_engine->m_pGeomBuffer;
    // The serialized input index is one-based. Zero leaves the reader unchanged.
    if (buffer && buffer->m_eventData && m_inputIndex)
    {
        void* data = reinterpret_cast<void*>(buffer->m_eventData->GetRefNr(m_inputIndex - 1));
        m_event.m_start.SetDataBlock(data);
        m_event.m_reader = m_event.m_start;
        if (data)
            g_pSysMem->AddLink(data);
    }
    // Rebuild membership before restoring the saved mask and timer position.
    Activate(active);
    Deactivate(~active, false);
    m_mask = mask;
    if ((mask & 8) && g_pSysInterface->m_engine->m_TimeUpdateList.Count())
    {
        unsigned int ref = ConvPtr(this);
        ZTimeUpdateElement* element = g_pSysInterface->m_engine->m_TimeUpdateList.Find(ref);
        if (element)
            g_pSysInterface->m_engine->m_TimeUpdateList.SetTime(element, m_time);
    }
    return true;
}

inline void ZEventBase::RegisterInstance(unsigned int) {}
inline void ZEventBase::Load2() {}
inline void ZEventBase::Load3() {}

inline DBREAD* ZEventBase::GetInput()
{
    return &m_event.m_reader;
}

inline void ZEventBase::TimeUpdate() {}
inline void ZEventBase::FrameUpdate() {}
inline void ZEventBase::PushPopScene(bool) {}
inline int ZEventBase::Command(unsigned short, void*) { return 0; }
inline int ZEventBase::DoEvent(EVENTDAT*) { return 0; }
inline void ZEventBase::EditorCommand(unsigned short, void*) {}

inline void ZEventBase::Delete(ZGEOM* owner)
{
    if (this)
        g_pSysInterface->m_engine->DeleteEvent(owner, this);
}

inline void ZEventBase::SetEventControl(unsigned int flags, unsigned int keep)
{
    m_flags = (m_flags & keep) | flags;
}

inline void ZEventBase::operator delete(void*)
{
    if (g_pInt3Handler)
        g_pInt3Handler();
    else
        ZDebugBreak();
}

inline void ZEventBase::OnlyUpdateMe(bool only)
{
    if (only)
        g_pSysInterface->m_engine->SetOnlyEventUpdate(this);
    else if (g_pSysInterface->m_engine->GetOnlyEventUpdate() == this)
        g_pSysInterface->m_engine->SetOnlyEventUpdate(0);
}

inline ZEventBase::ZEventBase()
{
    m_name = 0;
    m_disabled = 0;
    m_flags = 0;
    m_priority = 0;
    m_mask = 0;
    m_active = 0;
    m_listFlags = 0;
    // The engine staggers newly registered timers over ten phases.
    m_interval = 0.1f;
    m_time = g_pSysInterface->m_frameTime +
                  g_pSysInterface->m_engine->m_fEvenOutTimers * 0.1f;
    g_pSysInterface->m_engine->m_fEvenOutTimers += 0.1f;
    if (1.0f <= g_pSysInterface->m_engine->m_fEvenOutTimers)
        g_pSysInterface->m_engine->m_fEvenOutTimers = 0.0f;
    m_pause = TIMETYPE();
    m_event.m_owner = 0;
    m_event.m_type = 0;
    m_event.m_timeData = 0;
    m_classCall = 0;
    m_next = 0;
    m_prev = 0;
    m_inputIndex = 0;
    m_owner = 0;
    g_pSysInterface->m_engine->NewEventClass(this);
}

inline ZEventBase::~ZEventBase()
{
    g_pSysInterface->m_engine->DeleteEventClass(this);
}

#ifndef REH2_OUT_OF_LINE_BASE_CON_ROUT
inline ZBaseConRout::ZBaseConRout()
{
    m_flags |= EventFlag::BaseConRout;
}
#endif

inline void ZBaseConRout::InitBaseConRout(ZROUTCLASSINFO* info, int priority)
{
    m_mask = info->RoutCases();
    m_priority = priority == -1 ? info->Prio() : priority;
    m_name = const_cast<char*>(info->RoutName());
    m_routInfo = info;
}

inline void ZBaseConRout::Init2() {}
inline int ZBaseConRout::UnknownCommand(unsigned short, void*) { return 0; }
inline void ZBaseConRout::End() {}

inline int ZBaseConRout::DoEvent(EVENTDAT* event)
{
    switch (event->m_type)
    {
    case EventType::Init:
        Init(event->m_reader);
        break;
    case EventType::Init2:
        Init2();
        break;
    case EventType::TimeUpdate:
        TimeUpdate();
        break;
    case EventType::FrameUpdate:
        FrameUpdate();
        break;
    case EventType::Command:
        Command(static_cast<unsigned short>(event->m_value), event->m_data);
        break;
    case EventType::PushPopScene:
        PushPopScene(event->m_data != 0);
        break;
    case EventType::End:
        End();
        break;
    }
    return 0;
}

#endif
