#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\hm2events.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/geomsbase/zroom.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/geomsextend/zactor.h"
#include "engine/geomsextend/helprequest.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/ztreftab.h"
#include "engine/zstdlib/zmath_inline.h"
#include <string.h>
#include "hitman2/characters/zhitman2.h"

#pragma pack(push, 1)
class ZEventRelay : public CBaseEvent<ZGEOM>
{
public:
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Init(ZGEOM*, DBREAD&);
    void RelayMessage(void*);

    unsigned short m_input;
    unsigned short m_output;
    unsigned short m_scriptEvent;
    unsigned int m_target;
    bool m_flag;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_EventRelay_ClassInfo(
    "ZGEOM_EventRelay", sizeof(ZEventRelay), 0, "EventRelay", "ZGEOM",
    0, EventType::Init | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZEventRelay>::AllocOne);

#pragma pack(push, 1)
class ZHelpRequestControl : public CBaseEvent<ZGEOM>
{
public:
    ZHelpRequestControl();
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);

    enum { QueueCapacity = 10, MaxRecipients = 10 };
    struct SHelpRequestInfo
    {
        REF source;
        V3 position;
        int type;
        const char* name;
        REF target;
        REF recipients[MaxRecipients];
        unsigned int count;
        unsigned int current;

        void Resolve(ZGEOM*& sender, ZGEOM*& recipient) const
        {
            sender = g_pSysInterface->m_engine->GeomRefToPtr(source);
            recipient = g_pSysInterface->m_engine->GeomRefToPtr(recipients[current]);
        }
    };

    bool ProcessRequest(REF, float*, int, const char*, REF, float);
    bool IsRequestValid(SHelpRequestInfo*);
    void SendHelpRequest(SHelpRequestInfo*);

    unsigned int m_count;
    unsigned int m_head;
    unsigned int m_tail;
    unsigned short m_request;
    SHelpRequestInfo m_requests[QueueCapacity];
};

class HM2CheckInsideMulti : public CBaseEvent<ZGEOM>
{
public:
    HM2CheckInsideMulti();
    virtual void Init(ZGEOM*, DBREAD&);
    void LoadInit();
    virtual void TimeUpdate();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);

    typedef ZStackArray<64, REF> Inside;

    // The Windows constructor leaves this pointer unchanged.
    REFTAB* m_targets;
    unsigned short m_enter;
    unsigned short m_leave;
    bool m_flag;
    bool m_first;
    Inside m_insideFirst;
    Inside m_insideSecond;
    M33 m_matrix;
    V3 m_position;
    V3 m_size;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_HelpRequestControl_ClassInfo(
    "ZGEOM_HelpRequestControl", sizeof(ZHelpRequestControl), 0, "HelpRequestControl", "ZGEOM",
    0, EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZHelpRequestControl>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_CheckInsideMulti_ClassInfo(
    "ZGEOM_CheckInsideMulti", sizeof(HM2CheckInsideMulti), 0, "CheckInsideMulti", "ZGEOM",
    0, EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<HM2CheckInsideMulti>::AllocOne);

void ZEventRelay::Init(ZGEOM*, DBREAD& input)
{
    m_input = static_cast<unsigned short>(input);
    m_output = static_cast<unsigned short>(input);
    m_target = static_cast<unsigned int>(input);
    m_flag = static_cast<int>(input) != 0;
    m_scriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 122);
}

int ZEventRelay::Command(unsigned short command, void* data)
{
    if (command == m_input)
        RelayMessage(data);
    return 0;
}

void ZEventRelay::RelayMessage(void* data)
{
    m_geom->SendCommand(m_target, m_output, data);
}

bool ZEventRelay::Save(ZSaveGame* save)
{
    ZEventBase::Save(save);
    *save << m_input;
    *save << m_output;
    *save << m_target;
    *save << m_flag;
    return true;
}

bool ZEventRelay::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    *load >> m_input;
    *load >> m_output;
    *load >> m_target;
    *load >> m_flag;
    m_scriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 164);
    return true;
}

ZHelpRequestControl::ZHelpRequestControl()
{
    m_count = 0;
    m_head = 0;
    m_tail = 0;
    memset(m_requests, 0, sizeof(m_requests));
    m_request = REH2_REGISTER_MESSAGE("HelpRequest", 180);
}

void ZHelpRequestControl::FrameUpdate()
{
    if (m_count > 0)
    {
        g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 189);
        SHelpRequestInfo* info = &m_requests[m_head];
        if (IsRequestValid(info))
            SendHelpRequest(info);
        if (++info->current >= info->count)
        {
            --m_count;
            if (++m_head >= QueueCapacity)
                m_head = 0;
        }
        g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 215);
    }
}

int ZHelpRequestControl::Command(unsigned short, void*)
{
    return 0;
}

bool ZHelpRequestControl::Save(ZSaveGame* game)
{
    return ZEventBase::Save(game);
}

bool ZHelpRequestControl::Load(ZLoadGame* game)
{
    return ZEventBase::Load(game);
}

// SLUS retains the producer. The Windows command handler is empty.
inline bool ZHelpRequestControl::ProcessRequest(REF source, float* position, int type,
                                                const char* name, REF target, float range)
{
    if (m_count >= QueueCapacity)
        return false;

    ZGEOM* sender = g_pSysInterface->m_engine->GeomRefToPtr(source);
    REF player = static_cast<int>(ReadSceneCom("HitmanGround"));
    float matrix[9], center[3], size[3];
    sender->GetRootTM(matrix, center);
    vset(size, range, 200.0f, range);
    ZBaseGeom* nearby[MaxRecipients];
    unsigned int count = g_pSysInterface->m_renderer->m_collision->GetGeomsInBox(
        nearby, nearby + MaxRecipients, GT_StdObjs, matrix, center, size,
        GeomCollision::Shot, false, true, true);
    if (!count)
        return false;

    SHelpRequestInfo& request = m_requests[m_tail];
    request.source = source;
    vcpy(request.position, position);
    request.type = type;
    request.name = name;
    request.target = target;

    unsigned int recipients = 0;
    for (unsigned int i = 0; i < count; ++i)
    {
        REF ref = g_pSysInterface->m_engine->GeomPtrToRef(nearby[i]->m_pExtraGeom);
        if (ref != source && ref != player)
            request.recipients[recipients++] =
                g_pSysInterface->m_engine->GeomPtrToRef(nearby[i]->m_pExtraGeom);
    }
    request.count = recipients;
    request.current = 0;
    ++m_count;
    if (++m_tail >= QueueCapacity)
        m_tail = 0;
    return true;
}

bool ZHelpRequestControl::IsRequestValid(SHelpRequestInfo* info)
{
    float point[3];
    vset(point, 0.0f, 0.0f, 0.0f);
    ZGEOM* source;
    ZGEOM* recipient;
    info->Resolve(source, recipient);
    if (recipient->IsDerivedFrom(ZHITMAN2::TypeID))
        return false;
    if (recipient->IsDerivedFrom(ZActor::TypeID) && !static_cast<ZActor*>(recipient)->GetActorState())
        return false;
    COLI line;
    line.lp[0] = line.lp[1] = line.lp[2] = 0.0f;
    point[0] = point[1] = point[2] = 0.0f;
    HelpRequest::GetEndpoints(line.lp, point, source, recipient);
    vsub(line.ln, point, line.lp);
    return !g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &line, GT_StdObjs, GeomCollision::Sight, -1, true, false);
}

void ZHelpRequestControl::SendHelpRequest(SHelpRequestInfo* info)
{
    HelpRequest request;
    vcpy(request.position, info->position);
    request.type = info->type;
    request.target = info->target;
    request.name = info->name;
    request.source = info->source;
    ZGEOM* source;
    ZGEOM* recipient;
    info->Resolve(source, recipient);
    source->SendCommand(recipient, m_request, &request);
}

HM2CheckInsideMulti::HM2CheckInsideMulti()
{
}

void HM2CheckInsideMulti::Init(ZGEOM*, DBREAD& input)
{
    input.GetRefTab(m_targets);
    m_enter = input;
    m_leave = input;
    m_flag = static_cast<int>(input) != 0;
    m_first = true;
    mcpy(m_matrix, m_geom->m_pBaseGeom->Mat());
    vcpy(m_position, m_geom->m_pBaseGeom->Pos());
    vcpy(m_size, m_geom->m_pBaseGeom->Size());
}

inline void HM2CheckInsideMulti::LoadInit() {}

void HM2CheckInsideMulti::TimeUpdate()
{
    Inside* inside = m_first ? &m_insideFirst : &m_insideSecond;
    inside->Clear();
    ZBaseGeom* groups[64];
    unsigned int count = g_pSysInterface->m_renderer->m_collision->GetGeomsInBox(
        groups, groups + 64, GT_Groups, m_matrix, m_position, m_size, GeomCollision::Shot, false, true, true);
    for (unsigned int i = 0; i != count; ++i)
    {
        ZGEOM* geom = groups[i]->m_pExtraGeom;
        if (geom->IsDerivedFrom(ZActor::TypeID))
        {
            inside->Add(g_pSysInterface->m_engine->GeomPtrToRef(geom));
        }
    }
}

bool HM2CheckInsideMulti::Save(ZSaveGame* game)
{
    return ZEventBase::Save(game);
}

bool HM2CheckInsideMulti::Load(ZLoadGame* game)
{
    return ZEventBase::Load(game);
}
