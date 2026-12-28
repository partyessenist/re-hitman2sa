#ifndef REH2_CHECKVISIBLE_H
#define REH2_CHECKVISIBLE_H

#include "engine/geomsbase/baseevent.h"
#include "eventmessages.h"
#include "engine/geomsbase/zlist.h"
#include "engine/zstdlib/consolecommand.h"

#pragma pack(push, 1)
class CCheckVisible : public CBaseEvent<ZLIST>
{
public:
    static float m_fInvisible;
    static float m_fShowCheck;
    static float m_fShowLight;

    typedef int (CCheckVisible::*Handler)(void*);
    struct Message
    {
        const char* name;
        unsigned short id;
        Handler handler;
    };
    static Message BaseEventMapGlobalCCheckVisible[];
    struct Object
    {
        unsigned int ref;
        unsigned int flags;
    };
    struct Visibility
    {
        unsigned short time : 14;
        unsigned short visible : 1;
        unsigned short active : 1;

        bool IsActive() const { return bool(active); }
        bool IsVisible() const { return bool(visible); }
    };
    enum { Capacity = 200 };
    struct Seer
    {
        unsigned int ref;
        float range;
        float fovCos;
        float lightMultiplier;
        float offset[3];
        unsigned int flags;
        Visibility objects[Capacity];
    };

    CCheckVisible();
    virtual ~CCheckVisible();
    virtual void Init(ZLIST*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();

    virtual int Command(unsigned short command, void* data)
    {
        return DispatchEventMessage(this, command, data);
    }

    virtual int OnSeerAdd(void*);
    virtual int OnSeerDel(void*);
    virtual int OnObjectAdd(void*);
    virtual int OnObjectDel(void*);
    virtual int OnSeerObjectAdd(void*);
    virtual int OnSetVisRange(void*);
    virtual int OnSetVisFov(void*);
    virtual int OnSetVisOffset(void*);
    virtual int OnSetVisLightMultiplier(void*);
    virtual int OnForceVisible(void*);
    virtual int OnGetAllVisible(void*);
    virtual int OnCheckVisibleTo(void*);
    virtual int OnSendVisiblePing(void*);

    unsigned int AddSeer(unsigned int);
    bool GetSeer(unsigned int*, unsigned int) const;
    void DelSeer(unsigned int);
    unsigned int AddObject(unsigned int);
    bool GetObject(unsigned int*, unsigned int) const;
    void DelObject(unsigned int);
    void AddSeerObject(unsigned int, unsigned int);
    void GetSeerPosDir(float*, float*, ZGEOM*, const float*, bool);
    void GetObjectPosSneak(float*, bool*, ZGEOM*, bool);
    void UpdateVisible(unsigned int, unsigned int, bool, bool);

    Message* m_messages;
    int m_messageCount;
    unsigned short m_visible;
    unsigned short m_notVisible;
    Object m_objects[Capacity];
    Seer m_seers[Capacity];
    unsigned int m_nextObject;
    unsigned int m_nextSeer;
    REFTAB m_refs;
    CConsoleCommandVar* m_invisibleCommand;
    CConsoleCommandVar* m_showCommand;
    CConsoleCommandVar* m_lightCommand;
};
#pragma pack(pop)

#endif
