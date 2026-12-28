#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\elevator.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/eventsbase/cuiaction.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "hitman2/background/buttons_inline.h"
#include "hitman2/background/doorstate.h"

#include "engine/geomsbase/zlist.h"
#include "engine/zstdlib/zmath.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/zstdlib/ccom.h"
#include <string.h>

static const char* MSG_GETNAME = "GetName";

#pragma pack(push, 1)
class CElevatorHouse : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    virtual void FrameUpdate();
    virtual void End();
    void NotifyObservers(unsigned short&);
    void OpenDoors();
    void CloseDoors();
    bool DoorsClosed();
    SREF AddSound(unsigned int);
    void OnReqMoveTo(ZGEOM*);
    void OnReqStop(void*);

    float m_speed;
    int m_slowDistance;
    REFTAB32 m_doors;
    REFTAB32 m_buttons;
    unsigned short m_moveTo;
    unsigned short m_stop;
    int m_startWave;
    int m_runWave;
    int m_stopWave;
    REF m_speaker;
    SREF m_sound;
    REFTAB32 m_observers;
    unsigned short m_addObserver;
    unsigned short m_removeObserver;
    unsigned short m_location;
    unsigned short m_moving;
    unsigned short m_canMove;
    unsigned short m_register;
    unsigned short m_activate;
    REF m_target;
    enum { Idle, Moving, WaitingForDoors };
    int m_state;
    float m_destination[3];
    bool m_active;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ElevatorHouse_ClassInfo(
    "ZGEOM_ElevatorHouse", sizeof(CElevatorHouse), 0, "ElevatorHouse", "ZGEOM",
    5, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CElevatorHouse>::AllocOne);

void CElevatorHouse::Init(ZGEOM*, DBREAD& input)
{
    m_state = Idle;
    m_speed = input;
    m_slowDistance = input;
    input.GetRefTab(&m_doors);
    m_doors.Count();
    input.GetRefTab(&m_buttons);
    m_moveTo = input;
    m_stop = input;
    m_runWave = input;
    m_startWave = input;
    m_stopWave = input;
    if (input.GetType() == DataTag::GeomRef)
        m_speaker = input;
    else
        m_speaker = 0;
    m_sound = 0;
    m_target = 0;
    m_addObserver = REH2_REGISTER_MESSAGE("MSG_ADDOBSERVER", 75);
    m_removeObserver = REH2_REGISTER_MESSAGE("MSG_REMOVEOBSERVER", 76);
    m_location = REH2_REGISTER_MESSAGE("MSG_ELEVATOR_LOCATION", 77);
    m_moving = REH2_REGISTER_MESSAGE("MSG_ELEVATOR_MOVING", 78);
    m_canMove = REH2_REGISTER_MESSAGE("MSG_CANMOVE", 79);
    m_activate = REH2_REGISTER_MESSAGE("MSG_ACTIVE", 80);
    m_register = REH2_REGISTER_MESSAGE("RegisterElevator", 82);
    m_active = true;
}

void CElevatorHouse::Init2()
{
    CloseDoors();
    OpenDoors();
    if (m_buttons.Count())
    {
        unsigned int elevator = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
        REFTAB* buttons = &m_buttons;
        if (buttons)
        {
            RefRun it;
            buttons->RunInitNxtRef(&it);
            for (unsigned int ref = buttons->RunNxtRef(&it); it._RunPtr; ref = buttons->RunNxtRef(&it))
                m_geom->SendCommand(ref, m_register, (void*)elevator);
        }
    }
}

void CElevatorHouse::FrameUpdate()
{
    switch (m_state)
    {
    case Idle:
        NotifyObservers(m_location);
        OpenDoors();
        if (m_sound)
        {
            DeleteSoundObject(m_sound);
            m_sound = 0;
        }
        Deactivate(EventType::FrameUpdate, false);
        break;
    case WaitingForDoors:
        if (DoorsClosed())
        {
            m_state = Moving;
            if (m_startWave)
                AddSound(m_startWave);
            if (!m_sound)
            {
                if (m_runWave)
                    m_sound = AddSound(m_runWave);
                else
                    m_sound = 0;
            }
        }
        break;
    case Moving:
    {
        float position[3];
        m_geom->m_pBaseGeom->GetPos(position);
        float distance = m_destination[1] - position[1];
        float step = g_pSysInterface->m_frameDelta * m_speed * 10.0f;
        if (step * 3.0f > fast_fabs(distance))
        {
            step = distance;
            m_state = Idle;
            if (m_stopWave)
                AddSound(m_stopWave);
        }
        else if (m_slowDistance > fast_fabs(distance))
            step *= distance > 0.0f ? 3 : -3;
        else
            step *= distance > 0.0f ? 10 : -10;
        position[1] += step;
        m_geom->SetPos(position);
        break;
    }
    }
}

int CElevatorHouse::Command(unsigned short message, void* data)
{
    if (message == m_moveTo)
    {
        if (m_active)
            OnReqMoveTo(g_pSysInterface->m_engine->GeomRefToPtr((unsigned int)data));
    }
    else if (message == m_stop)
        OnReqStop(g_pSysInterface->m_engine->GeomRefToPtr((unsigned int)data));
    else if (message == m_addObserver)
        m_observers.Add((unsigned int)data);
    else if (message == m_removeObserver)
        m_observers.Remove((unsigned int)data);
    else if (message == m_canMove)
    {
        if (data)
            static_cast<CCom*>(data)->SetVal("fcmpersecond", m_speed * 10.0f);
    }
    else if (message == m_activate)
        m_active = data != 0;
    return 0;
}

void CElevatorHouse::End()
{
}

void CElevatorHouse::NotifyObservers(unsigned short& message)
{
    if (m_target)
    {
        REFTAB* observers = &m_observers;
        if (observers)
        {
            RefRun it;
            observers->RunInitNxtRef(&it);
            for (unsigned int ref = observers->RunNxtRef(&it); it._RunPtr; ref = observers->RunNxtRef(&it))
                m_geom->SendCommand(ref, message, (void*)m_target);
        }
    }
}

void CElevatorHouse::OpenDoors()
{
    float position[3];
    m_geom->m_pBaseGeom->GetPos(position);
    m_geom->Parent()->GetRootPoint(position);
    float y = position[1];
    unsigned short unprotect = REH2_REGISTER_MESSAGE("DoorUnProtect", 239);
    unsigned short open = REH2_REGISTER_MESSAGE("DoorOpen", 240);
    REFTAB* doors = &m_doors;
    if (doors)
    {
        RefRun it;
        doors->RunInitNxtRef(&it);
        for (unsigned int ref = doors->RunNxtRef(&it); it._RunPtr; ref = doors->RunNxtRef(&it))
        {
            ZGEOM* door = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (door)
            {
                vcpy(position, door->m_pBaseGeom->Cen());
                float size[3];
                vcpy(size, door->m_pBaseGeom->Size());
                door->GetRootPoint(position);
                if (fast_fabs(y - (position[1] - size[1])) < 40.0f)
                {
                    m_geom->SendCommand(door, unprotect, 0);
                    m_geom->SendCommand(door, open, 0);
                }
            }
        }
    }
}

void CElevatorHouse::CloseDoors()
{
    unsigned short protect = REH2_REGISTER_MESSAGE("DoorProtect", 263);
    unsigned short close = REH2_REGISTER_MESSAGE("DoorClose", 264);
    REFTAB* doors = &m_doors;
    if (doors)
    {
        RefRun it;
        doors->RunInitNxtRef(&it);
        for (unsigned int ref = doors->RunNxtRef(&it); it._RunPtr; ref = doors->RunNxtRef(&it))
        {
            m_geom->SendCommand(ref, protect, 0);
            m_geom->SendCommand(ref, close, 0);
        }
    }
}

bool CElevatorHouse::DoorsClosed()
{
    unsigned short status = REH2_REGISTER_MESSAGE("DoorStatus", 276);
    REFTAB* doors = &m_doors;
    if (doors)
    {
        RefRun it;
        doors->RunInitNxtRef(&it);
        for (unsigned int ref = doors->RunNxtRef(&it); it._RunPtr; ref = doors->RunNxtRef(&it))
        {
            int state;
            m_geom->SendCommand(ref, status, &state);
            if (state != DoorState::Closed)
                return false;
        }
    }
    return true;
}

SREF CElevatorHouse::AddSound(unsigned int wave)
{
    if (g_pSysInterface->m_sound && m_speaker)
    {
        ZGEOM* speaker = g_pSysInterface->m_engine->GeomRefToPtr(m_speaker);
        if (speaker)
            return static_cast<ZGROUP*>(speaker->Parent())->AddSound3d(speaker->m_pBaseGeom->Mat(),
                speaker->m_pBaseGeom->Pos(), wave, 0, 0, 0);
    }
    return 0;
}

void CElevatorHouse::OnReqMoveTo(ZGEOM* target)
{
    if (m_state != Idle)
        return;
    m_target = g_pSysInterface->m_engine->GeomPtrToRef(target);
    target->m_pBaseGeom->GetPos(m_destination);
    target->Parent()->GetRootPoint(m_destination);
    m_geom->Parent()->GetLocalPoint(m_destination);
    float position[3];
    m_geom->m_pBaseGeom->GetPos(position);
    if (fast_fabs(position[1] - m_destination[1]) < 10.0f)
    {
        NotifyObservers(m_location);
        OpenDoors();
    }
    else
    {
        CloseDoors();
        m_state = WaitingForDoors;
        Activate(EventType::FrameUpdate);
        NotifyObservers(m_moving);
    }
}

void CElevatorHouse::OnReqStop(void*)
{
    m_state = Idle;
}

bool CElevatorHouse::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_speed;
    *game << m_slowDistance;
    *game << m_moveTo;
    *game << m_stop;
    *game << m_startWave;
    *game << m_runWave;
    *game << m_stopWave;
    *game << m_sound;
    *game << m_addObserver;
    *game << m_removeObserver;
    *game << m_location;
    *game << m_moving;
    *game << m_canMove;
    *game << m_register;
    *game << m_target;
    *game << m_state;
    *game << m_destination;
    *game << m_observers;
    *game << m_doors;
    *game << m_buttons;
    *game << m_speaker;
    *game << m_active;
    *game << m_activate;
    return true;
}

bool CElevatorHouse::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_speed;
    *game >> m_slowDistance;
    *game >> m_moveTo;
    *game >> m_stop;
    *game >> m_startWave;
    *game >> m_runWave;
    *game >> m_stopWave;
    *game >> m_sound;
    *game >> m_addObserver;
    *game >> m_removeObserver;
    *game >> m_location;
    *game >> m_moving;
    *game >> m_canMove;
    *game >> m_register;
    *game >> m_target;
    *game >> m_state;
    *game >> m_destination;
    *game >> m_observers;
    *game >> m_doors;
    *game >> m_buttons;
    *game >> m_speaker;
    *game >> m_active;
    *game >> m_activate;
    return true;
}

#pragma pack(push, 1)
class CElevatorButton : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    unsigned short m_push;
    unsigned short m_register;
    unsigned short m_moveTo;
    unsigned int m_wave;
    REF m_target;
    REF m_elevator;
    char* m_action;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ElevatorButton_ClassInfo(
    "ZGEOM_ElevatorButton", sizeof(CElevatorButton), 0, "ElevatorButton", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CElevatorButton>::AllocOne);

void CElevatorButton::Init(ZGEOM*, DBREAD& input)
{
    m_target = input;
    m_elevator = input;
    m_moveTo = input;
    m_wave = input;
    m_push = REH2_REGISTER_MESSAGE("PushButton", 429);
    m_register = REH2_REGISTER_MESSAGE("RegisterElevator", 430);
    m_action = const_cast<char*>(g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
        "AllLevels/Actions", "CallElevator"));
}

void CElevatorButton::Init2()
{
    AddCUIAction(m_geom, m_action, m_action, ACTION_TYPE_MESSAGE, m_push,
        g_pSysInterface->m_engine->GeomPtrToRef(m_geom), 100, 50);
}

int CElevatorButton::Command(unsigned short message, void* data)
{
    if (message == m_push && m_elevator && g_pSysInterface->m_engine->GeomRefToPtr(m_target))
    {
        m_geom->SendCommand(m_elevator, m_moveTo, (void*)m_target);
        if (m_wave && g_pSysInterface->m_sound)
            PlayButtonSound(m_geom, m_wave);
    }
    if (message == m_register)
    {
        m_elevator = (unsigned int)data;
        g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
    }
    return 0;
}

bool CElevatorButton::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_push;
    *game << m_register;
    *game << m_moveTo;
    *game << m_wave;
    *game << m_target;
    *game << m_elevator;
    *game << m_action;
    return true;
}

bool CElevatorButton::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_push;
    *game >> m_register;
    *game >> m_moveTo;
    *game >> m_wave;
    *game >> m_target;
    *game >> m_elevator;
    *game >> &m_action;
    return true;
}

#pragma pack(push, 1)
class CElevatorPanel : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual void Load2();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    struct Choice
    {
        REF target;
        union
        {
            const char* title;
            unsigned int activation;
        };
    };

    struct Entry
    {
        const char* name;
        Choice choice;
    };

    CElevatorPanel();
    virtual void End();
    void InitTargets(ZLIST*);

    unsigned int m_wave;
    ZLIST* m_list;
    LINKSORTREFTAB m_targets;
    REF m_elevator;
    unsigned short m_moveTo;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ElevatorPanel_ClassInfo(
    "ZGEOM_ElevatorPanel", sizeof(CElevatorPanel), 0, "ElevatorPanel", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CElevatorPanel>::AllocOne);

CElevatorPanel::CElevatorPanel() : m_targets(8, 2)
{
}

void CElevatorPanel::Init(ZGEOM*, DBREAD& input)
{
    m_list = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(input));
    m_elevator = input;
    m_moveTo = input;
    m_wave = input;
}

void CElevatorPanel::Init2()
{
    if (m_list)
        InitTargets(m_list);
}

// Both the initial menu and the restored menu number the sorted choices
// from zero. The activation id replaces the title after registration.
static inline unsigned int RegisterPanelAction(int index, int line)
{
    char message[100];
    g_pSysInterface->BeforeFormat()->SPrintF(message, "ElevatorPanelActivate%03d", index);
    return REH2_REGISTER_MESSAGE(message, line);
}

void CElevatorPanel::InitTargets(ZLIST* list)
{
    int index = 0;
    unsigned short getName = REH2_REGISTER_MESSAGE(MSG_GETNAME, 542);
    RefRun source;
    if (list->m_refs)
    {
        float point[3];
        list->m_refs->RunInitNxtRef(&source);
        for (unsigned int ref = list->m_refs->RunNxtRef(&source); source._RunPtr; ref = list->m_refs->RunNxtRef(&source))
        {
            const char* name = 0;
            ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (target)
            {
                m_geom->SendCommand(target, getName, &name);
                if (name)
                {
                    OriginInRoot(point, target);
                    REF* payload = m_targets.AddSort(reinterpret_cast<REF>(name), -point[1], 0);
                    Choice* choice = reinterpret_cast<Choice*>(payload);
                    choice->target = ref;
                    choice->title = name;
                }
            }
        }
    }

    int priority = 100;
    LINKSORTREFTAB* targets = &m_targets;
    if (targets)
    {
        RefRun it;
        targets->RunInitNxtRef(&it);
        while (Entry* entry = reinterpret_cast<Entry*>(targets->RunNxtRefPtr(&it)))
        {
            // The action message replaces the temporary title in the sorted payload.
            const char* name = entry->choice.title;
            entry->choice.activation = RegisterPanelAction(index++, 572);
            AddCUIAction(m_geom, name, name, ACTION_TYPE_MESSAGE, (unsigned short)entry->choice.activation,
                g_pSysInterface->m_engine->GeomPtrToRef(m_geom), priority, 50);
            priority -= 5;
        }
    }
}

int CElevatorPanel::Command(unsigned short message, void*)
{
    LINKSORTREFTAB* targets = &m_targets;
    if (targets)
    {
        RefRun it;
        targets->RunInitNxtRef(&it);
        while (Entry* entry = reinterpret_cast<Entry*>(targets->RunNxtRefPtr(&it)))
        {
            if (message == entry->choice.activation)
            {
                ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(entry->choice.target);
                ZGEOM* elevator = g_pSysInterface->m_engine->GeomRefToPtr(m_elevator);
                if (elevator && target)
                {
                    elevator->SendCommand(m_moveTo, (void*)g_pSysInterface->m_engine->GeomPtrToRef(target), 0);
                    if (m_wave && g_pSysInterface->m_sound)
                        PlayButtonSound(m_geom, m_wave);
                }
                break;
            }
        }
    }
    return 0;
}

void CElevatorPanel::End()
{
}

bool CElevatorPanel::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_wave;
    *game << m_elevator;
    *game << m_moveTo;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_list);
    *game << m_targets.Count();
    LINKSORTREFTAB* targets = &m_targets;
    if (targets)
    {
        RefRun it;
        targets->RunInitNxtRef(&it);
        while (Entry* entry = reinterpret_cast<Entry*>(targets->RunNxtRefPtr(&it)))
            *game << entry->choice.target;
    }
    return true;
}

bool CElevatorPanel::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_wave;
    *game >> m_elevator;
    *game >> m_moveTo;
    unsigned int ref;
    *game >> ref;
    m_list = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    int count;
    *game >> count;
    for (int i = 0; i < count; ++i)
    {
        REF target;
        *game >> target;
        reinterpret_cast<Choice*>(m_targets.Add(0))->target = target;
    }
    return true;
}

void CElevatorPanel::Load2()
{
    unsigned short getName = REH2_REGISTER_MESSAGE(MSG_GETNAME, 661);
    int index = 0;
    LINKSORTREFTAB* targets = &m_targets;
    if (targets)
    {
        RefRun it;
        targets->RunInitNxtRef(&it);
        while (Entry* entry = reinterpret_cast<Entry*>(targets->RunNxtRefPtr(&it)))
        {
            const char* name;
            m_geom->SendCommand(entry->choice.target, getName, &name);
            entry->name = name;
            entry->choice.activation = RegisterPanelAction(index++, 672);
        }
    }
}

#pragma pack(push, 1)
class CElevatorTarget : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void End();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    char* m_name;
    unsigned short m_getName;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ElevatorTarget_ClassInfo(
    "ZGEOM_ElevatorTarget", sizeof(CElevatorTarget), 0, "ElevatorTarget", "ZGEOM",
    10, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CElevatorTarget>::AllocOne);

void CElevatorTarget::Init(ZGEOM*, DBREAD& input)
{
    char* name = input;
    m_name = strcpy(new char[strlen(name) + 1], name);
    m_getName = REH2_REGISTER_MESSAGE(MSG_GETNAME, 695);
    m_geom->Hide(true);
}

void CElevatorTarget::End()
{
    if (m_name)
        delete[] m_name;
}

int CElevatorTarget::Command(unsigned short message, void* data)
{
    if (message == m_getName)
        *static_cast<const char**>(data) = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("", m_name);
    return 0;
}

bool CElevatorTarget::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_name;
    *game << m_getName;
    return true;
}

bool CElevatorTarget::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> &m_name;
    *game >> m_getName;
    return true;
}

#pragma pack(push, 1)
class CElevatorIndicator : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void FrameUpdate();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    float GetYPos(unsigned int) const;

    REF m_elevator;
    float m_angle;
    float m_previous;
    float m_maximum;
    float m_minimum;
    float m_initial[9];
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ElevatorIndicator_ClassInfo(
    "ZGEOM_ElevatorIndicator", sizeof(CElevatorIndicator), 0, "ElevatorIndicator", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CElevatorIndicator>::AllocOne);

void CElevatorIndicator::Init(ZGEOM*, DBREAD& input)
{
    m_elevator = input;
    ZLIST* list = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(input));
    m_angle = static_cast<float>(input) * (3.14159265358979323846f / 90.0f);
    m_previous = 0.0f;
    m_maximum = -1.0e10f;
    m_minimum = 1.0e10f;
    if (!list)
    {
        static_cast<char*>(m_geom->CalcTotalName(true));
        Remove();
        return;
    }
    if (list->m_refs)
    {
        RefRun it;
        list->m_refs->RunInitNxtRef(&it);
        for (unsigned int ref = list->m_refs->RunNxtRef(&it); it._RunPtr; ref = list->m_refs->RunNxtRef(&it))
        {
            // VC6 keeps this result on the x87 stack for both comparisons.
            double y = GetYPos(ref);
            m_minimum = y < m_minimum ? y : m_minimum;
            m_maximum = y > m_maximum ? y : m_maximum;
        }
    }
    m_geom->m_pBaseGeom->GetMat(m_initial);
}

void CElevatorIndicator::FrameUpdate()
{
    float y = GetYPos(m_elevator);
    if (y != m_previous)
    {
        m_previous = y;
        float range = m_maximum - m_minimum;
        float rotation[3], matrix[9];
        vset(rotation, 0.0f, 0.0f, m_angle * (range * 0.5f - (y - m_minimum)) / range);
        mcpy(matrix, m_initial);
        mrot(matrix, rotation);
        m_geom->SetMat(matrix);
    }
}

float CElevatorIndicator::GetYPos(unsigned int ref) const
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom)
    {
        float point[3];
        OriginInRoot(point, geom);
        return point[1];
    }
    return -1.0f;
}

bool CElevatorIndicator::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_elevator;
    *game << m_angle;
    *game << m_previous;
    *game << m_maximum;
    *game << m_minimum;
    *game << m_initial;
    return true;
}

bool CElevatorIndicator::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_elevator;
    *game >> m_angle;
    *game >> m_previous;
    *game >> m_maximum;
    *game >> m_minimum;
    *game >> m_initial;
    return true;
}
