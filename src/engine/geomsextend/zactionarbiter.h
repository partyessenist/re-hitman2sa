#ifndef REH2_ZACTIONARBITER_H
#define REH2_ZACTIONARBITER_H

#include "engine/geomsbase/zlist.h"
#include "engine/timetype.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zstring.h"

class ZPathfinder3;

#pragma pack(push, 1)
class ZActionArbiter : public ZLIST
{
public:
    enum { TypeID = 0x80000c9, QueueCapacity = 64, HistoryCapacity = 10 };

    // The nested type names survive on PS2. Field names are provisional.
    struct STarget
    {
        REF source;
        REF target;
        const char* name;
    };

    struct CrimeSceneInfo
    {
        int first;
        int second;
        V3 position;
    };

    struct TargetInfo
    {
        REF target;
        const char* name;
    };

    struct QueuedMessage
    {
        enum Kind { ReportTarget, RequestHelp } kind;
        REF recipient;
        REF target;
        REF source;
        const char* name;
    };

    struct SActionInfo
    {
        SActionInfo() { Reset(); }
        void Reset()
        {
            first = -1;
            second = -1;
        }

        int first;
        int second;
        V3 position;
    };

    struct Action
    {
        REF ref;
        SActionInfo info;
    };

    struct SMessageInfo
    {
        SMessageInfo() : id(-1) {}
        TIMETYPE time;
        int id;
        float x, y, z;
    };

    struct SMS
    {
        MYSTR text;
        int id;
        V3 position;
    };

    ZActionArbiter(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZActionArbiter();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void ClassFrameUpdate();
    virtual void CopyDataBlock(DBLK*);
    virtual void AddGeom(unsigned int ref);
    virtual void RemoveGeom(unsigned int ref);
    virtual void ClassEnd();
    virtual void ReportDisplayWarning(SMS*);
    virtual int ApproachCrimeScene(CrimeSceneInfo*);
    virtual void Reset();
    virtual void ResetSingle(int index);

    bool QueueMessage(SMessageInfo& message);
    void MessageSchedulingControl();
    void SendMessageFromQueue(int index);
    bool IsUnderAttack();
    bool SameBroadcast(STarget* target) const;
    void BroadcastTargetMsg(STarget* target, const char* message);
    void BroadcastTarget(STarget* target);
    int QueryAttackTarget(int ref);
    void SetArbiterTarget(STarget* target);
    bool ActorAlive(ZGEOM* geom);
    void AttackingTarget(STarget* target);
    void SendArbiterAttackMessage(unsigned int source, unsigned int recipient);
    void Queue(QueuedMessage::Kind kind, REF recipient, REF target, REF source, const char* name);
    void QueueHelpStruct(unsigned int recipient, unsigned int target, unsigned int source, const char* name);
    void QueueTargetInfo(unsigned int recipient, unsigned int target, const char* name);
    void SetGridSize(float size);
    void SetMaxActive(int count);
    unsigned int GetClosestMemberFromDistance(unsigned int source, float* distance);
    void BroadcastMessage(unsigned int source, const char* name);
    void BroadcastMessagePos(unsigned int source, const char* name, float* position);
    void BroadcastMessageRef(unsigned int source, const char* name, unsigned int ref);
    void BroadcastMessage_i(unsigned int source, const char* name, int value);
    void BroadcastMessageClosestN(unsigned int source, const char* name, int count);
    void BroadcastMessageClosestNToRef(unsigned int source, unsigned int ref, const char* name, int count);
    void BroadcastMessageClosestNToRef_i(unsigned int source, unsigned int ref, const char* name, int count, int value);
    void BroadcastToOthers(unsigned int source, unsigned short command, void* data);
    void SetSharedRef(unsigned int ref);
    unsigned int GetSharedRef();

    struct TargetState
    {
        ZGEOM* geom;
        REF ref;
        const char* name;
        TIMETYPE time;
        REF source;
    } m_target;
    SMessageInfo* m_history;
    int m_next;
    int m_count;
    REFTAB m_actions;
    ZPathfinder3* m_pathFinder;
    unsigned short m_warningMessage;
    unsigned short m_infoMessage;
    unsigned short m_targetMessage;
    unsigned short m_helpMessage;
    MYSTR m_text;
    TIMETYPE m_warningTime;
    bool m_warningActive;
    int m_maxActive;
    float m_gridSize;
    float m_interval;
    float m_attackRange;
    unsigned int m_sound;
    TIMETYPE m_broadcastTime;
    float m_broadcastDelay;
    int m_broadcastSource;
    TIMETYPE m_reportTime;
    char* m_message;
    SMS m_warning;
    unsigned int m_broadcastTarget;
    const char* m_broadcastName;
    bool m_displayWarnings;
    bool m_unknown_01ae;
    unsigned int m_sharedRef;
    QueuedMessage m_queue[QueueCapacity];
    int m_queueCount;
};
#pragma pack(pop)

#endif
