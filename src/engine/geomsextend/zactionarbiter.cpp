#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\zactionarbiter.cpp"

#include "engine/geomsextend/helprequest.h"
#include "engine/geomsbase/eventtype.h"
#include "engine/geomsextend/zactionarbiter.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/ccom.h"
#include "engine/pathfinder/enemypathfinder_inline.h"
#include "engine/zstdlib/dblk_inline.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/system/sysmemnew.h"
#include "engine/system/debugbreak.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include <string.h>
#include "engine/geomsextend/zlnkobj.h"

extern void (__fastcall* g_pInt3Handler)();
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/geomsextend/zactor.h"

// SLUS global. Windows type and placement are inferred from storage order.
int Link_ZActionArbiter = 0;

__declspec(dllexport) ZGEOMCLASSINFO ZActionArbiter_ClassInfo("ZActionArbiter", sizeof(ZActionArbiter), "ZLIST", ZActionArbiter::TypeID, 0, 0,
    ZGEOMAllocator<ZActionArbiter>::AllocOne);

ZActionArbiter::ZActionArbiter(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLIST(info, name, base), m_actions(16, 5)
{
    m_history = 0;
    m_pathFinder = 0;
    m_broadcastTime = TIMETYPE::FromSeconds(-1.0f);
    m_reportTime = TIMETYPE::FromSeconds(-1.0f);
    m_sound = 0;
    m_message = 0;
    m_warningMessage = REH2_REGISTER_MESSAGE("MSG_DISPWARNING", 35);
    m_infoMessage = REH2_REGISTER_MESSAGE("MSG_DISPINFO", 36);
    m_broadcastName = 0;
    m_helpMessage = REH2_REGISTER_MESSAGE("HelpRequest", 39);
    m_targetMessage = REH2_REGISTER_MESSAGE("ReportNewTarget", 40);
    memset(&m_target, 0, sizeof(m_target));
    m_queueCount = 0;
}

ZActionArbiter::~ZActionArbiter()
{
    ClassEnd();
    if (m_history)
    {
        delete[] m_history;
        m_history = 0;
    }
    if (m_message)
        delete[] m_message;
}

inline bool ZActionArbiter::SameBroadcast(STarget* target) const
{
    return m_broadcastName && !stricmp(m_broadcastName, target->name) &&
        m_broadcastTarget == target->target;
}

inline void ZActionArbiter::BroadcastToOthers(unsigned int source, unsigned short command, void* data)
{
    if (!m_refs)
        return;
    RefRun run;
    REH2_FOR_EACH_REF(m_refs, run, member)
    {
        if (member != source)
        {
            SendCommand(member, command, data);
        }
    }
}

void ZActionArbiter::ClassInit()
{
    ZLIST::ClassInit();
    m_displayWarnings = true;
    m_unknown_01ae = true;
    m_broadcastName = 0;
    m_message = 0;
    m_warningActive = false;
    m_warningTime = TIMETYPE();
    {
        MYSTR empty("");
        m_text = empty;
    }
    EnableClassCall(EventType::FrameUpdate, 0);
}

void ZActionArbiter::ClassInit2()
{
    m_pathFinder = EnemyPathFinder();
}

void ZActionArbiter::ClassEnd()
{
    if (m_message)
    {
        delete[] m_message;
        m_message = 0;
    }
}

void ZActionArbiter::ClassFrameUpdate()
{
    MessageSchedulingControl();
    IsUnderAttack();
    if (m_warningActive && g_pSysInterface->m_frameTime.secs - m_warningTime.secs > 10 * 1024)
    {
        m_warningActive = false;
        // Both platforms call the comparison here and discard its result.
        m_text == "";
    }
    if (m_broadcastTime.secs > 0 && m_broadcastTime.secs < g_pSysInterface->m_frameTime.secs)
    {
        // Both lookups precede the ActorAlive test in both builds.
        int source = m_broadcastSource;
        g_pSysInterface->m_engine->GeomRefToPtr(source);
        if (!ActorAlive(g_pSysInterface->m_engine->GeomRefToPtr(m_broadcastSource)))
            return;
        TargetInfo target;
        target.target = m_broadcastTarget;
        if (m_refs)
        {
            RefRun run;
            REH2_FOR_EACH_REF(m_refs, run, member)
            {
                if (m_broadcastSource != member)
                {
                    target.name = m_broadcastName;
                    SendCommand(member, m_targetMessage, &target);
                }
            }
        }
        m_broadcastTime = TIMETYPE::FromSeconds(-1.0f);
        m_broadcastName = 0;
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_broadcastSource);
        if (!geom)
            return;
        float matrix[9], position[3];
        geom->GetRootTM(matrix, position);
        if (m_sound)
            static_cast<ZGROUP*>(Parent())->AddSound3d(matrix, position, m_sound, 0, 0, 0);
        if (m_message)
        {
            MYSTR text(m_message);
            m_warning.text = text;
        }
        else
        {
            MYSTR text("AllLevels/Info/NearByGuardsAlarmed");
            m_warning.text = text;
        }
        m_warning.id = 999;
        m_warning.position[0] = position[0];
        m_warning.position[1] = position[1];
        m_warning.position[2] = position[2];
        m_reportTime = g_pSysInterface->m_frameTime + 1.0f;
    }
    else if (m_reportTime.secs > 0 && m_reportTime.secs < g_pSysInterface->m_frameTime.secs)
    {
        ReportDisplayWarning(&m_warning);
        m_reportTime = TIMETYPE::FromSeconds(-1.0f);
        if (m_message)
        {
            delete[] m_message;
            m_message = 0;
        }
    }
}

void ZActionArbiter::MessageSchedulingControl()
{
    if (m_queueCount > 0)
        SendMessageFromQueue(--m_queueCount);
}

bool ZActionArbiter::IsUnderAttack()
{
    if (m_target.ref && m_target.time.secs + 30 * 1024 > g_pSysInterface->m_frameTime.secs)
        return true;
    return false;
}

void ZActionArbiter::BroadcastTargetMsg(STarget* target, const char* message)
{
    if (SameBroadcast(target))
        return;

    if (m_message)
    {
        delete[] m_message;
        m_message = 0;
    }
    m_message = new char[strlen(message) + 1];
    strcpy(m_message, message);
    BroadcastTarget(target);
}

void ZActionArbiter::BroadcastTarget(STarget* target)
{
    if (SameBroadcast(target))
        return;

    m_broadcastTime = g_pSysInterface->m_frameTime + m_broadcastDelay;
    m_broadcastTarget = target->target;
    m_broadcastName = target->name;
    m_broadcastSource = target->source;
}

int ZActionArbiter::QueryAttackTarget(int ref)
{
    if (g_pSysInterface->m_engine->GeomRefToPtr(ref) && IsUnderAttack())
    {
        SendArbiterAttackMessage(ref, ref);
        return 1;
    }
    return 0;
}

void ZActionArbiter::SetArbiterTarget(STarget* target)
{
    g_pSysInterface->m_engine->GeomRefToPtr(target->source);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(target->target);
    m_target.name = target->name;
    m_target.geom = geom;
    m_target.ref = target->target;
    m_target.time = g_pSysInterface->m_frameTime;
    m_target.source = target->source;
}

void ZActionArbiter::AttackingTarget(STarget* target)
{
    ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(target->source);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(target->target);
    if (!geom || !source || !geom->IsDerivedFrom(ZLNKOBJ::TypeID))
        return;
    m_target.name = static_cast<ZLNKOBJ*>(geom)->GetMeshName();
    m_target.geom = geom;
    m_target.ref = target->target;
    m_target.time = g_pSysInterface->m_frameTime;
    unsigned int sourceRef = target->source;
    float origin[3], point[3];
    OriginInRoot(origin, source);
    if (!FindNamedList("TrackLinkObjects"))
        return;
    if (!m_refs)
        return;
    RefRun run;
    REH2_FOR_EACH_REF(m_refs, run, member)
    {
        ZGEOM* other = g_pSysInterface->m_engine->GeomRefToPtr(member);
        if (other && ActorAlive(other) && source != other && m_target.geom != other)
        {
            float delta[3];
            OriginInRoot(point, other);
            vsub(delta, point, origin);
            if (vlen(delta) * 0.01f < m_attackRange && vdist(origin, point) * 0.01f < m_attackRange)
                SendArbiterAttackMessage(sourceRef, member);
        }
    }
}

void ZActionArbiter::SendArbiterAttackMessage(unsigned int source, unsigned int recipient)
{
    QueueHelpStruct(recipient, m_target.ref, source, m_target.name);
    QueueTargetInfo(recipient, m_target.ref, m_target.name);
}

inline void ZActionArbiter::Queue(QueuedMessage::Kind kind, REF recipient, REF target, REF source, const char* name)
{
    if (m_queueCount < QueueCapacity)
    {
        m_queue[m_queueCount].kind = kind;
        m_queue[m_queueCount].recipient = recipient;
        m_queue[m_queueCount].target = target;
        m_queue[m_queueCount].name = name;
        m_queue[m_queueCount].source = source;
        ++m_queueCount;
    }
}

void ZActionArbiter::QueueHelpStruct(unsigned int recipient, unsigned int target, unsigned int source, const char* name)
{
    Queue(QueuedMessage::RequestHelp, recipient, target, source, name);
}

void ZActionArbiter::QueueTargetInfo(unsigned int recipient, unsigned int target, const char* name)
{
    Queue(QueuedMessage::ReportTarget, recipient, target, 0, name);
}

void ZActionArbiter::SendMessageFromQueue(int index)
{
    if (m_queue[index].kind == QueuedMessage::ReportTarget)
    {
        TargetInfo info;
        info.target = m_queue[index].target;
        info.name = m_queue[index].name;
        g_pSysInterface->m_engine->GeomRefToPtr(m_queue[index].recipient);
        SendCommand(m_queue[index].recipient, m_targetMessage, &info);
    }
    else if (m_queue[index].kind == QueuedMessage::RequestHelp)
    {
        HelpRequest help;
        help.name = m_queue[m_queueCount].name;
        help.position[0] = help.position[1] = help.position[2] = 0.0f;
        g_pSysInterface->m_engine->GeomRefToPtr(m_queue[m_queueCount].target)->GetRootPoint(help.position);
        help.type = 4;
        help.target = m_queue[m_queueCount].target;
        help.source = m_queue[m_queueCount].source;
        g_pSysInterface->m_engine->GeomRefToPtr(m_queue[index].recipient);
        if (m_queue[index].recipient != m_queue[m_queueCount].source)
            SendCommand(m_queue[index].recipient, m_helpMessage, &help);
    }
}

void ZActionArbiter::ResetSingle(int index)
{
    Action* action = (Action*)m_actions.Find(index);
    if (action)
    {
        action->info.Reset();
    }
    else
    {
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(index);
        // Earlier Windows prints both names at zactionarbiter.cpp line 396.
        // Retail and SLUS keep both temporaries alive through the expression.
        static_cast<char*>(CalcTotalName(true)), static_cast<char*>(geom->CalcTotalName(true));
    }
}

void ZActionArbiter::Reset()
{
    REFTAB* actions = &m_actions;
    if (actions)
    {
        RefRun run;
        REH2_FOR_EACH_REF_PTR(actions, run, entry)
        {
            Action* action = reinterpret_cast<Action*>(entry);
            action->info.Reset();
        }
    }
    m_next = 0;
}

int ZActionArbiter::ApproachCrimeScene(CrimeSceneInfo* info)
{
    int result = 0;
    REFTAB* actions = &m_actions;
    if (actions)
    {
        RefRun run;
        REH2_FOR_EACH_REF_PTR(actions, run, entry)
        {
            Action* action = reinterpret_cast<Action*>(entry);
            float delta[3];
            if (action->info.second == info->second)
            {
                float previous[3];
                vset(delta, info->position[0], info->position[1], info->position[2]);
                vset(previous, action->info.position[0], action->info.position[1], action->info.position[2]);
                vsub(delta, previous);
                // SLUS and earlier Windows call vlen. Retail inlines it and
                // drops the unused length while retaining vsub.
                vlen(delta);
            }
            if (action->ref == info->first)
            {
                action->info.second = info->second;
                vcpy(action->info.position, info->position);
                result = 1;
            }
        }
    }
    return result;
}

bool ZActionArbiter::QueueMessage(SMessageInfo& message)
{
    TIMETYPE now = g_pSysInterface->m_frameTime;
    float position[3];
    vset(position, message.x, message.y, message.z);
    for (int i = 0; i < m_count; ++i)
    {
        if (m_history[i].id == message.id)
        {
            float delta[3];
            vset(delta, m_history[i].x, m_history[i].y, m_history[i].z);
            vsub(delta, position);
            if (vlen(delta) * 0.01f < m_gridSize &&
                now.secs - m_history[i].time.secs < TIMETYPE::FromSeconds(m_interval).secs)
                return false;
        }
    }
    return true;
}

void ZActionArbiter::ReportDisplayWarning(SMS* sms)
{
    SMessageInfo message;
    message.time = g_pSysInterface->m_frameTime;
    message.id = sms->id;
    message.x = sms->position[0];
    message.y = sms->position[1];
    message.z = sms->position[2];
    if (!QueueMessage(message) || !m_displayWarnings)
        return;
    m_history[m_next] = message;
    if (m_count < HistoryCapacity)
        ++m_count;
    m_next = (m_next + 1) % HistoryCapacity;

    REF ref = ReadSceneCom("HitmanGround");
    ZCTRLIKLNKOBJ* ground = static_cast<ZCTRLIKLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (ground && ground->IsDead())
        return;
    if (!strlen(sms->text) || m_text == sms->text)
        return;
    m_text = sms->text;
    m_warningTime = g_pSysInterface->m_frameTime;
    m_warningActive = true;
    ref = ReadSceneCom("rOSD");
    ZGEOM* osd = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    osd->SendCommand(REH2_REGISTER_MESSAGE("MSG_DISPLAYWARNING", 674),
        static_cast<char*>(sms->text), 0);
}

void ZActionArbiter::CopyDataBlock(DBLK* block)
{
    ZLIST::CopyDataBlock(block);
    m_gridSize = 4.0f;
    m_maxActive = 1;
    m_interval = 8.0f;
    m_next = 0;
    m_count = 0;
    m_attackRange = 10.0f;
    m_broadcastTime = TIMETYPE::FromSeconds(-1.0f);
    m_broadcastDelay = 5.0f;
    m_sound = 0;
    m_reportTime = TIMETYPE::FromSeconds(-1.0f);
    m_broadcastName = 0;
    m_message = 0;
    if (block->GetType() == DataTag::Float)
        block->Get(&m_attackRange, 1);
    if (block->GetType() == DataTag::Float)
        block->Get(&m_broadcastDelay, 1);
    ReadOptionalSoundRef(block, m_sound);
    block->NextBlock();
    if (m_refs)
    {
        RefRun run;
        REH2_FOR_EACH_REF(m_refs, run, member)
        {
            ConstructorCall((SActionInfo*)m_actions.Add(member));
        }
    }
    m_history = new SMessageInfo[HistoryCapacity];
}

bool ZActionArbiter::ActorAlive(ZGEOM* geom)
{
    if (geom && geom->IsDerivedFrom(ZActor::TypeID))
        return static_cast<bool>(static_cast<ZActor*>(geom)->GetActorState());
    return false;
}

void ZActionArbiter::SetGridSize(float size)
{
    m_gridSize = size;
}

void ZActionArbiter::SetMaxActive(int count)
{
    m_maxActive = count;
}

unsigned int ZActionArbiter::GetClosestMemberFromDistance(unsigned int source, float* distance)
{
    unsigned int closest = 0;
    float best = 1.0e38f;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(source);
    if (!geom)
        return 0;
    float origin[3];
    OriginInRoot(origin, geom);
    if (m_refs)
    {
        RefRun run;
        REH2_FOR_EACH_REF(m_refs, run, member)
        {
            if (member != source)
            {
                ZGEOM* other = g_pSysInterface->m_engine->GeomRefToPtr(member);
                float point[3];
                OriginInRoot(point, other);
                float d = vdist(origin, point);
                if (d < best && d > *distance)
                {
                    best = d;
                    closest = member;
                }
            }
        }
        if (closest)
            *distance = best;
    }
    return closest;
}

void ZActionArbiter::BroadcastMessage(unsigned int source, const char* name)
{
    unsigned short command = REH2_REGISTER_MESSAGE(name, 821);
    BroadcastToOthers(source, command, 0);
}

void ZActionArbiter::BroadcastMessagePos(unsigned int source, const char* name, float* position)
{
    unsigned short command = REH2_REGISTER_MESSAGE(name, 844);
    if (!m_refs)
        return;
    RefRun run;
    REH2_FOR_EACH_REF(m_refs, run, member)
    {
        if (member != source)
        {
            float point[3];
            vcpy(point, position);
            SendCommand(member, command, point);
        }
    }
}

void ZActionArbiter::BroadcastMessageRef(unsigned int source, const char* name, unsigned int ref)
{
    unsigned short command = REH2_REGISTER_MESSAGE(name, 867);
    BroadcastToOthers(source, command, (void*)ref);
}

void ZActionArbiter::BroadcastMessage_i(unsigned int source, const char* name, int value)
{
    unsigned short command = REH2_REGISTER_MESSAGE(name, 880);
    if (!m_refs)
        return;
    RefRun run;
    REH2_FOR_EACH_REF(m_refs, run, member)
    {
        if (member != source)
        {
            g_pSysInterface->m_engine->GeomRefToPtr(source)->SendCommand(member, command, (void*)value);
        }
    }
}

void ZActionArbiter::BroadcastMessageClosestN(unsigned int source, const char* name, int count)
{
    unsigned short command = REH2_REGISTER_MESSAGE(name, 894);
    float distance = 0.0f;
    while (count > 0)
    {
        unsigned int member = GetClosestMemberFromDistance(source, &distance);
        if (!member)
            break;
        SendCommand(member, command, 0);
        --count;
    }
}

// These two Windows methods retain a frame and call the vector helpers out of line.
#pragma optimize("", off)
void ZActionArbiter::BroadcastMessageClosestNToRef(unsigned int source, unsigned int ref, const char* name, int count)
{
#define MESSAGE_LINE 923
#define MESSAGE_DATA 0
#include "engine/geomsextend/zactionarbiter_closest.inl"
#undef MESSAGE_DATA
#undef MESSAGE_LINE
}

void ZActionArbiter::BroadcastMessageClosestNToRef_i(unsigned int source, unsigned int ref, const char* name, int count, int value)
{
#define MESSAGE_LINE 992
#define MESSAGE_DATA (void*)value
#include "engine/geomsextend/zactionarbiter_closest.inl"
#undef MESSAGE_DATA
#undef MESSAGE_LINE
}
#pragma optimize("", on)

void ZActionArbiter::SetSharedRef(unsigned int ref)
{
    m_sharedRef = ref;
}

unsigned int ZActionArbiter::GetSharedRef()
{
    return m_sharedRef;
}

bool ZActionArbiter::Save(ZSaveGame* save)
{
    if (!ZLIST::Save(save))
        return false;
    *save << m_next << m_count;
    if (m_history)
    {
        for (int i = 0; i < m_count; ++i)
        {
            *save << m_history[i].time << m_history[i].id
                << m_history[i].x << m_history[i].y << m_history[i].z;
        }
    }
    else if (g_pInt3Handler)
        g_pInt3Handler();
    else
        ZDebugBreak();
    *save << m_actions;
    *save << m_maxActive << m_gridSize << m_interval << m_attackRange;
    *save << m_sound << m_broadcastTime << m_broadcastDelay << m_broadcastSource;
    *save << m_reportTime << m_message;
    *save << static_cast<char*>(m_warning.text) << m_warning.id
        << m_warning.position[0] << m_warning.position[1] << m_warning.position[2];
    *save << m_broadcastTarget;
    *save << m_displayWarnings << m_unknown_01ae << m_sharedRef;
    return true;
}

bool ZActionArbiter::Load(ZLoadGame* load)
{
    if (!ZLIST::Load(load))
        return false;
    *load >> m_next >> m_count;
    if (m_history)
    {
        for (int i = 0; i < m_count; ++i)
        {
            *load >> m_history[i].time >> m_history[i].id
                >> m_history[i].x >> m_history[i].y >> m_history[i].z;
        }
    }
    else if (g_pInt3Handler)
        g_pInt3Handler();
    else
        ZDebugBreak();
    *load >> m_actions;
    *load >> m_maxActive >> m_gridSize >> m_interval >> m_attackRange;
    *load >> m_sound >> m_broadcastTime >> m_broadcastDelay >> m_broadcastSource;
    *load >> m_reportTime >> &m_message;
    *load >> static_cast<char*>(m_warning.text) >> m_warning.id
        >> m_warning.position[0] >> m_warning.position[1] >> m_warning.position[2];
    *load >> m_broadcastTarget;
    *load >> m_displayWarnings >> m_unknown_01ae >> m_sharedRef;
    return true;
}

void ZActionArbiter::Load2()
{
    ZGEOM::Load2();
    m_pathFinder = EnemyPathFinder();
}

void ZActionArbiter::AddGeom(unsigned int ref)
{
    ZLIST::AddGeom(ref);
    SActionInfo* info = (SActionInfo*)m_actions.Add(ref);
    info->Reset();
}

void ZActionArbiter::RemoveGeom(unsigned int ref)
{
    ZLIST::RemoveGeom(ref);
    m_actions.Remove(ref);
}
