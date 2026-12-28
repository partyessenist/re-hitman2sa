#ifndef REH2_EVENTSBASE_ACTION_H
#define REH2_EVENTSBASE_ACTION_H

#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/ztreftab.h"

class ZLIST;
class CAction;

// Each endpoint is the inclusive last reference in that section.
class ZDistCheck
{
public:
    ZDistCheck();
    int GetSectionNr(int index);
    int Promote(int index);
    int Demote(int index);
    void Update();
    void UpdateSection(int section, float* position);
    void Add(unsigned int ref);
    void Remove(int index);
    int Find(unsigned int ref) const;
    void Save(ZSaveGame* save);
    void Load(ZLoadGame* load);

    unsigned int m_ground;
    unsigned int m_refs[384];
    int m_last[8];
    float m_weight[8];
};

#pragma pack(push, 1)

class CActionController : public CBaseEvent<ZLIST>
{
public:
    static REFTAB32* m_pDeleteActions;

    CActionController();
    static CActionController* __fastcall GetCurrentController(bool create);
    virtual void End();
    virtual void Init(ZLIST* list, DBREAD& input);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Add(CAction* action);
    virtual void Remove(CAction* action);
    virtual void FrameUpdate();

    int m_next;
    ZDistCheck m_dist;
};
#pragma pack(pop)

// Enumerator names and fields beyond the inherited event are provisional.
enum EActionType
{
    ACTION_TYPE_ANY = -1,
    ACTION_TYPE_PICKUP = 0,
    ACTION_TYPE_PUSH_BUTTON = 1,
    ACTION_TYPE_OPEN_DOOR = 2,
    ACTION_TYPE_CLOSE_DOOR = 3,
    ACTION_TYPE_CHANGE_CLOTHES = 4,
    ACTION_TYPE_LINE_OF_SIGHT = 5,
    ACTION_TYPE_MESSAGE = 6,
    ACTION_TYPE_PLACE_ITEM = 7,
    ACTION_TYPE_ALWAYS_IN_RANGE = 8,
    ACTION_TYPE_DRAG_BODY = 9,
    ACTION_TYPE_PICK_LOCK = 10,
    ACTION_TYPE_PEEK_KEYHOLE = 11,
    ACTION_TYPE_DROP_BODY = 12,
    ACTION_TYPE_CLIMB_WINDOW = 13,
    ACTION_TYPE_CLIMB_WALL = 14,
    ACTION_TYPE_PLACE_SLOT = 15,
    ACTION_TYPE_PICKUP_SLOT = 16
};

#pragma pack(push, 1)
class CAction : public CBaseEvent<ZGEOM>
{
public:
    static unsigned short s_msgGetActionList;
    static unsigned short s_msgCharacterEnterRange;
    static unsigned short s_msgCharacterLeaveRange;
    static unsigned short s_msgEnterItemRange;
    static unsigned short s_msgLeaveItemRange;
    static unsigned short s_msgOptionsChanged;
    static unsigned short s_msgRequestGreying;
    static unsigned short s_msgCanOperateObject;
    static unsigned short s_msgEnableAction;
    static unsigned short s_msgDisableAction;
    static unsigned short s_msgGetNearObjects;
    static unsigned short s_msgRemoveNamedAction;
    static unsigned short s_msgRemove;

    enum Flag
    {
        Hidden = 1,
        OutOfRange = 2,
        DisabledByName = 4,
        Unavailable = Hidden | OutOfRange | DisabledByName
    };

    CAction();
    virtual void End();
    virtual int Command(unsigned short command, void* data);
    static CAction* __fastcall AddAction(ZGEOM* geom, const char* name, const char* text, EActionType type,
                                         unsigned short message, unsigned int target, int priority, unsigned int id);
    void LoadInit();
    void ReadOwnerFlags();
    virtual void Init(ZGEOM* geom, DBREAD& input);
    void InitLists();
    virtual void Init2();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Load2();
    void NearestPointInBox(ZGEOM* geom, float (&point)[3]);
    ZStackArray<32, CAction*>* GetActionArray();
    void EnableActions(ZGEOM* geom);
    void DisableActions(ZGEOM* geom);
    virtual void FrameUpdate();
    void UpdateObjectsInRange();
    void EnableActions(const char* name, bool enable);
    virtual bool InRange(ZGEOM* geom);
    virtual CAction* FindAction(const char* name, const char* text, EActionType type, unsigned int id);
    bool SendActionMessage(unsigned int ref);
    virtual void Run(unsigned int ref);
    virtual void RunMultiple(unsigned int ref);
    virtual void RunFinished(ZGEOM*) {}
    virtual void ChangeNames(const char* name);
    virtual void SetType(EActionType type);
    virtual void SetMessage(unsigned short message);
    virtual void SetPriority(int priority);
    virtual void SafeDelete();
    virtual void Initialize(const char* name, const char* text, EActionType type,
                            unsigned short message, unsigned int target, int priority, int range, unsigned int id);
    int GetPriority() const { return m_priority; }
    EActionType GetType() const { return m_type; }
    const char* GetName() const { return m_actionName; }
    void RemoveAction(const char* name);
    void Changed(bool changed);
    void SetNames(const char* name, const char* text);
    void Show();
    void Hide();

    EActionType m_type;
    unsigned short m_message;
    unsigned int m_messageTarget;
    int m_priority;
    int m_messageRange;
    unsigned int m_actionFlags;
    bool m_ownsArray;
    unsigned short m_disableMessage;
    unsigned short m_enableMessage;
    bool m_notify;
    bool m_checkActive;
    bool m_hadShotCollision;
    unsigned int m_unknown_0090;
    ZStackArray<2, unsigned int> m_objects;
    char* m_text;
    char* m_actionName;
    ZStackArray<32, CAction*> m_actions;
    ZStackArray<32, CAction*>* m_array;
    unsigned int m_id;
};
#pragma pack(pop)

#endif
