#define REH2_GAME_IMPORT_VIEW
#define REH2_SOURCE_FILE "Z:\\code\\engine\\Audio\\soundengine\\eventcontroller.cpp"

#include "engine/system/module_operators.h"
#include "engine/audio/soundengine/eventcontroller.h"
#include "engine/audio/soundevent.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsextend/zactor.h"
#include "engine/audio/soundengine/sound.h"
#include "engine/audio/soundengine/soundgraph.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/sysinterface.h"

CEVENTCONTROLLER::CEVENTCONTROLLER()
{
    m_events = new REFTAB(32, 8);
    m_actors = new LINKREFTAB(32, 2);
    m_command = REH2_REGISTER_MESSAGE("Msg_SoundEvent", 14);
    m_next = 1;
}

CEVENTCONTROLLER::~CEVENTCONTROLLER()
{
    if (m_events)
        delete m_events;
    if (m_actors)
        delete m_actors;
}

bool CEVENTCONTROLLER::Save(ZSaveGame* game)
{
    REFTAB32 refs;
    if (m_actors)
    {
        RefRun it;
        m_actors->RunInitNxtRef(&it);
        Actor* actor;
        while ((actor = reinterpret_cast<Actor*>(m_actors->RunNxtRefPtr(&it))) != 0)
        {
            ZGEOM* geom = actor->geom;
            refs.Add(g_pSysInterface->m_engine->GeomPtrToRef(geom));
        }
    }
    *game << refs;
    return true;
}

bool CEVENTCONTROLLER::Load(ZLoadGame* game)
{
    REFTAB32 refs;
    m_next = 1;
    *game >> refs;
    RefRun it;
    refs.RunInitNxtRef(&it);
    for (unsigned int ref = refs.RunNxtRef(&it); it._RunPtr; ref = refs.RunNxtRef(&it))
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (geom)
            AddActor(geom);
    }
    return true;
}

CEVENTCONTROLLER::Event* CEVENTCONTROLLER::AddEvent()
{
    // Add returns the payload following the reference word. Both form the record.
    Event* event = reinterpret_cast<Event*>(m_events->Add(0) - 1);
    event->time = g_pSysInterface->m_frameTime;
    return event;
}

TIMETYPE CEVENTCONTROLLER::GetOldestNotifyTime()
{
    TIMETYPE oldest = g_pSysInterface->m_frameTime;
    if (m_actors)
    {
        RefRun it;
        m_actors->RunInitNxtRef(&it);
        Actor* actor;
        while ((actor = reinterpret_cast<Actor*>(m_actors->RunNxtRefPtr(&it))) != 0)
        {
            if (actor->notified.secs < oldest.secs)
                oldest = actor->notified;
        }
    }
    return oldest;
}

CEVENTCONTROLLER::Actor* CEVENTCONTROLLER::FindActor(ZGEOM* geom)
{
    if (m_actors)
    {
        RefRun it;
        m_actors->RunInitNxtRef(&it);
        Actor* actor;
        while ((actor = reinterpret_cast<Actor*>(m_actors->RunNxtRefPtr(&it))) != 0)
        {
            if (actor->geom == geom)
                return actor;
        }
    }
    return 0;
}

void CEVENTCONTROLLER::AddActor(ZGEOM* geom)
{
    if (!FindActor(geom))
    {
        Actor* actor = reinterpret_cast<Actor*>(m_actors->Add(0) - 1);
        actor->type = geom->IsDerivedFrom(ZActor::TypeID) ? 1 : 2;
        actor->geom = geom;
        actor->notified = g_pSysInterface->m_frameTime;
    }
}

void CEVENTCONTROLLER::RemoveActor(ZGEOM* geom)
{
    if (m_actors)
    {
        RefRun it;
        m_actors->RunInitNxtRef(&it);
        Actor* actor;
        while ((actor = reinterpret_cast<Actor*>(m_actors->RunNxtRefPtr(&it))) != 0)
        {
            if (actor->geom == geom)
            {
                m_actors->RunDelRef(&it);
                return;
            }
        }
    }
}

void CEVENTCONTROLLER::NotifyReceivers()
{
    NotifyActors(m_actors);
    TIMETYPE oldest = GetOldestNotifyTime();
    if (oldest.secs != g_pSysInterface->m_frameTime.secs && m_events)
    {
        RefRun it;
        m_events->RunInitNxtRef(&it);
        Event* event;
        while ((event = reinterpret_cast<Event*>(m_events->RunNxtRefPtr(&it))) != 0)
        {
            if (event->time.secs < oldest.secs)
                m_events->RunDelRef(&it);
        }
    }
}

bool CEVENTCONTROLLER::NotifyActors(LINKREFTAB* actors)
{
    int count = actors->Count();
    if (!count)
        return true;
    TIMETYPE now = g_pSysInterface->m_frameTime;
    if (!static_cast<ZDllSound*>(g_pSysInterface->m_sound)->m_graph)
        return false;
    if (count < m_next)
        m_next = 1;
    Actor* actor = reinterpret_cast<Actor*>(actors->GetRefPtrNr(m_next - 1));
    ++m_next;
    ZGEOM* geom = actor->geom;
    float matrix[9];
    REFTAB32 events;
    REFTAB results(32, 7);
    ZROOM* room;
    if (actor->type == 1)
        room = static_cast<ZROOM*>(g_pSysInterface->m_engine->GeomRefToPtr(
            static_cast<ZActor*>(geom)->GetCurrentRoom()));
    else
        room = geom->m_pBaseGeom->GetOwnerRoom();
    float position[3];
    if (actor->type == 1)
    {
        ZActor* receiver = static_cast<ZActor*>(geom);
        receiver->GetIKBoneMatPos(receiver->HeadBoneIndex(), matrix, position);
    }
    else
        vset(position, 0.0f, 0.0f, 0.0f);
    geom->GetRootPoint(position);
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(geom);
    if (m_events)
    {
        RefRun it;
        m_events->RunInitNxtRef(&it);
        Event* event;
        while ((event = reinterpret_cast<Event*>(m_events->RunNxtRefPtr(&it))) != 0)
        {
            if (event->time.secs <= actor->notified.secs || event->source == ref)
                continue;
            float delta[3];
            vsub(delta, event->position, position);
            event->distance = vlen(delta);
            if (event->type == SoundEvent::Shot)
            {
                if (event->distance < 10000.0f)
                    events.Add(reinterpret_cast<unsigned int>(event));
            }
            else if (event->distance < 1000.0f)
                events.Add(reinterpret_cast<unsigned int>(event));
        }
    }
    actor->notified = now;
    if (events.Count())
    {
        if (room && events.Count())
            TraceSound(room, &events, &results, position);
        if (results.Count())
        {
            if (actor->type == 1)
                static_cast<ZActor*>(geom)->OnSound(&results);
            else
                geom->SendCommand(m_command, &results, 0);
        }
    }
    return true;
}

static inline void CopyNotification(CEVENTCONTROLLER::Notification* found, const CEVENTCONTROLLER::Event* event)
{
    found->type = event->type;
    vcpy(found->position, event->position);
    found->distance = event->distance;
    found->source = event->source;
    found->data = event->data;
    found->unknown = 0;
}

void CEVENTCONTROLLER::TraceSound(ZROOM* room, REFTAB* events, REFTAB* results, float* position)
{
    if (!events)
        return;
    RefRun it;
    events->RunInitNxtRef(&it);
    for (unsigned int ref = events->RunNxtRef(&it); it._RunPtr; ref = events->RunNxtRef(&it))
    {
        // Add returns the payload following the reference word. Both form the record.
        Event* event = reinterpret_cast<Event*>(ref);
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(event->room);
        if (!geom)
        {
            events->RunDelRef(&it);
            continue;
        }
        ZROOM* source = geom->m_pBaseGeom->GetOwnerRoom();
        unsigned int mode = 0;
        switch (event->type)
        {
        case SoundEvent::Shot:
            mode = 3;
            break;
        }
        ZSoundGraph* graph = static_cast<ZDllSound*>(g_pSysInterface->m_sound)->m_graph;
        if (!graph->TestRooms(position, event->position, source->m_soundGraphId, room->m_soundGraphId,
                              mode, event->distance))
            continue;

        Notification* found = 0;
        if (results)
        {
            RefRun match;
            results->RunInitNxtRef(&match);
            while ((found = reinterpret_cast<Notification*>(results->RunNxtRefPtr(&match))) != 0)
            {
                if (event->type == found->type && event->source == found->source)
                {
                    if (found->distance > event->distance)
                        CopyNotification(found, event);
                    break;
                }
            }
        }
        if (!found)
        {
            found = reinterpret_cast<Notification*>(results->Add(0) - 1);
            CopyNotification(found, event);
        }
    }
}

void CEVENTCONTROLLER::FrameInit()
{
}
