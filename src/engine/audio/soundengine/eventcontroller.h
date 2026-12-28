#ifndef REH2_SOUND_EVENT_CONTROLLER_H
#define REH2_SOUND_EVENT_CONTROLLER_H

#include "engine/timetype.h"
#include "engine/ref.h"

class ZGEOM;
class ZROOM;
class ZLoadGame;
class ZSaveGame;
class REFTAB;
class LINKREFTAB;

#pragma pack(push, 1)
class CEVENTCONTROLLER
{
public:
    struct Actor
    {
        int type;
        ZGEOM* geom;
        TIMETYPE notified;
    };

    struct Event
    {
        unsigned int type;
        REF source;
        unsigned int data;
        float position[3];
        REF room;
        float distance;
        TIMETYPE time;
    };

    struct Notification
    {
        float position[3];
        unsigned int type;
        float distance;
        REF source;
        unsigned int unknown;
        unsigned int data;
    };

    CEVENTCONTROLLER();
    ~CEVENTCONTROLLER();
    bool Save(ZSaveGame*);
    bool Load(ZLoadGame*);
    Event* AddEvent();
    TIMETYPE GetOldestNotifyTime();
    Actor* FindActor(ZGEOM*);
    void AddActor(ZGEOM*);
    void RemoveActor(ZGEOM*);
    void FrameInit();
    void NotifyReceivers();
    bool NotifyActors(LINKREFTAB*);
    void TraceSound(ZROOM*, REFTAB*, REFTAB*, float*);

    int m_next;
    REFTAB* m_events;
    LINKREFTAB* m_actors;
    unsigned short m_command;
};
#pragma pack(pop)

#endif
