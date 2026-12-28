#ifndef REH2_CUTSEQUENCE_H
#define REH2_CUTSEQUENCE_H

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zlist.h"

class CCutSequenceEvent;
class ZIKLNKOBJ;

#pragma pack(push, 1)
// Member names are inferred from the three cut sequence input readers
// and their callers. The Windows flags are bytes, while SLUS uses words.
struct SSequenceData
{
    float start;
    float end;
    bool restore;
};

struct SSequenceInfo
{
    char* name;
    bool hasPosition;
    REF positionRef;
    REF itemTemplateRef;
    char* animation;
    float start;
    float end;
    bool keepTransform;
    bool hasRange;
    bool instantDeath;
    bool hideHandItems;
    bool hasAnimation;
};

class CCutSequenceList : public CBaseEvent<ZLIST>
{
public:
    static LINKREFTAB* m_pQueue;

    CCutSequenceList();
    virtual ~CCutSequenceList();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void RegisterInstance(unsigned int);
    virtual void Load2();
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual void Init2();
    virtual void End();
    virtual void Init(ZLIST*, DBREAD&);
    virtual void AddEvent(CCutSequenceEvent*);
    virtual void LoadInit(DBREAD&);
    virtual void LoadInit2();

    unsigned int GetObjectRef(const char*, REFTAB*, SSequenceInfo*);
    void SetCamera(unsigned int);
    void CorrectLight(ZBaseGeom* geom);
    void ActivateSequenceObjects(ZLIST*);
    void DeactivateSequenceObjects(ZLIST*, bool);
    void CleanUp();
    void DeactivateCamera();
    void PopObject(unsigned int*);
    void RemoveDuplicatedObject(ZBaseGeom*, bool);
    void SetObjectTM(unsigned int, unsigned int);
    void SetObjectTM(unsigned int, float*, float*);
    ZLIST* GetSequence(int);
    SSequenceData* GetSequenceData(ZLIST*);
    SSequenceInfo* GetSequenceInfo(ZLIST*, char*);
    unsigned int* FindPushStateObject(unsigned int);
    unsigned int* FindDuplicateObject(unsigned int);
    ZIKLNKOBJ* GetIKLnkObj(ZGEOM*);
    unsigned int GetRootGeom(unsigned int);

    unsigned int m_instanceIndex;
    bool m_reuseInactive;
    bool m_startRequested;
    unsigned short m_startMsg;
    unsigned short m_endMsg;
    unsigned short m_beginMsg;
    unsigned short m_lastFrame;
    unsigned short m_requestData;
    unsigned short m_requestInfo;
    unsigned short m_frameStart;
    unsigned short m_frameEnd;
    unsigned short m_activate;
    unsigned short m_pause;
    unsigned short m_unpause;
    unsigned short m_setDestPos;
    unsigned short m_enableInfoDisplay;
    unsigned short m_deleteObject;
    unsigned short m_cameraAdd;
    unsigned short m_cameraAddWithPrio;
    unsigned short m_cameraRemove;
    unsigned short m_addForceCamera;
    unsigned short m_removeForceCamera;
    REF m_destGroup;
    REF m_savedLeftItem;
    REF m_savedRightItem;
    REF m_destPos;
    REF m_camera;
    REF m_requester;
    REF m_activeCameraList;
    char* m_activated;
    char* m_deactivated;
    bool m_forceCamera;
    bool m_preventDrop;
    bool m_useDestGroup;
    bool m_autoStart;
    bool m_autoStarted;
    bool m_playerCollisionDisabled;
    bool m_running;
    bool m_cleanupPending;
    bool m_ownsDestGroup;
    bool m_cutSequenceLights;
    float m_lightColorScale;
    unsigned int m_dropState;
    LINKSORTREFTAB m_events;
    REF* m_currentEvent;
    TIMETYPE m_start;
    float m_endFrame;
    float m_unknown_010c;
    int m_nextEventFrame;
    int m_savedEventIndex;
    unsigned int m_sequenceCount;
    REFTAB m_duplicates;
    REFTAB m_pushed;
    ZLIST* m_objects;
};
#pragma pack(pop)

#pragma pack(push, 1)
class CCutSequenceEvent : public CBaseEvent<ZLIST>
{
public:
    virtual void Load2();
    virtual void Init2();
    virtual void Init(ZLIST*, DBREAD&);
    virtual bool Load(ZLoadGame*);
    virtual bool Save(ZSaveGame*);
    virtual int GetFrameNr() const { return m_frame; }
    virtual void SetFrameNr(int frame) { m_frame = frame; }
    virtual void Run(REFTAB*, REFTAB*) = 0;
    virtual ZBaseGeom* GetRootObject(REFTAB* mapping, unsigned int ref);
    virtual ZBaseGeom* GetRootObject(REFTAB* first, REFTAB* second, const char* name);
    virtual void LoadInit(DBREAD&);

    int m_frame;
    ZLIST* m_objects;
};
#pragma pack(pop)

#endif
