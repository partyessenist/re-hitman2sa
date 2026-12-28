#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\waypointrouts.cpp"

#include "engine/geomsbase/eventtype.h"
#include "hitman2/characters/waypointrouts.h"

#include "engine/classinfo.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsbase/zroom.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "hitman2/namedlist_inline.h"

float ZWaypointCover::m_fHeightPenalty = 1.0f;
float ZWaypointCover::m_fPenaltyThreshold = 100.0f;

__declspec(dllexport) ZGEOMCLASSINFO ZWaypointCover_ClassInfo("ZWaypointCover", sizeof(ZWaypointCover), "ZSTDOBJ", ZWaypointCover::TypeID, 0, 0,
    ZGEOMAllocator<ZWaypointCover>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZCoverBlock_ClassInfo("ZCoverBlock", sizeof(ZCoverBlock), "ZWaypointCover", ZCoverBlock::TypeID, 0, 0,
    ZGEOMAllocator<ZCoverBlock>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZWaypointHelp_ClassInfo("ZWaypointHelp", sizeof(ZWaypointHelp), "ZSTDOBJ", ZWaypointHelp::TypeID, 0, 0,
    ZGEOMAllocator<ZWaypointHelp>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZWaypointBeacon_ClassInfo("ZWaypointBeacon", sizeof(ZWaypointBeacon), "ZSTDOBJ", ZWaypointBeacon::TypeID, 0, 0,
    ZGEOMAllocator<ZWaypointBeacon>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZWaypointAlarm_ClassInfo("ZWaypointAlarm", sizeof(ZWaypointAlarm), "ZSTDOBJ", ZWaypointAlarm::TypeID, 0, 0,
    ZGEOMAllocator<ZWaypointAlarm>::AllocOne);

// Cover ray results. Side signs follow the third matrix axis.
namespace CoverType
{
    enum { Automatic = 0, LowRay, HighRay, NegativeSide, PositiveSide };
}

static inline bool CoverSideMatches(const ZWaypointCover* cover, float angle)
{
    bool side = true;
    if (cover->m_type == CoverType::NegativeSide && angle < 3.14159265f)
        side = false;
    if (cover->m_type == CoverType::PositiveSide && angle > 3.14159265f)
        side = false;
    return side;
}

static inline void FoldCoverAngle(float& angle)
{
    if (angle > 3.14159265f)
        angle = 6.2831853f - angle;
}

static inline bool AcceptCover(const ZWaypointCover* cover, const float* point, const float* toCover,
                               bool side, float angle, bool check)
{
    bool behind = vdot(point, toCover) < 0.0;
    return side && angle <= cover->m_angle * 0.5f && !cover->m_occupied && (!behind || check);
}

static inline bool CheckLine(COLI& hit)
{
    return g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Background, -1, true, false);
}

static inline void SetCoverRayDirection(COLI& hit, const float* forward)
{
    vcpy(hit.ln, forward);
    vscalar(hit.ln, 200.0f);
}

static inline void SetCoverRayOrigin(COLI& hit, const float* position, float height)
{
    vcpy(hit.lp, position);
    hit.lp[1] += height;
}

static inline void ResetRay(COLI& hit)
{
    hit.t = 1.0f;
    hit.ColiRef = 0;
}

static inline void WaypointLocalPoint(ZGEOM* waypoint, ZGEOM* geom, float* point)
{
    geom->GetRootPoint(point);
    waypoint->GetLocalPoint(point);
}

static inline float CoverAngle(float* dir, const float* point)
{
    vcpy(dir, point);
    vnorm(dir);
    return GetAngle(-dir[2], dir[0]);
}

ZWaypointCover::ZWaypointCover(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_type = CoverType::Automatic;
    m_occupied = false;
    m_angle = REH2_RADIANS(90);
}

ZWaypointCover::~ZWaypointCover() {}

void ZWaypointCover::ClassInit()
{
    AddToNamedList(this, "WaypointCoverList");
}

void ZWaypointCover::ClassInit2()
{
    float side[3];
    // The projected vectors below are branch-local. EE reads a separate,
    // unwritten position at sp+0x90. VC6 reuses the side vector's slot.
    float position[3];
    float forward[3];
    COLI hit;
    float matrix[9];
    hit.m_bBothSides = false;
    GetRootTM(matrix, hit.lp);
    vset(hit.ln, 0.0f, -100.0f, 0.0f);
    if (CheckLine(hit))
    {
        SetRootTM(matrix, hit.cp);
        vscalar(hit.ln, hit.t);
        float projected[3];
        vcpy(projected, hit.lp);
        vaddscalar(projected, hit.ln, hit.t);
    }
    else
    {
        float projected[3];
        vcpy(projected, hit.lp);
        vadd(projected, hit.ln);
    }

    if (m_type == CoverType::Automatic)
    {
        vcpy(side, matrix + 6);
        vscalar(side, 100.0f);
        vcpy(forward, matrix);
        vneg(forward);
        SetCoverRayDirection(hit, forward);
        SetCoverRayOrigin(hit, position, 80.0f);
        ResetRay(hit);
        if (!CheckLine(hit))
            m_type = CoverType::LowRay;

        SetCoverRayOrigin(hit, position, 140.0f);
        ResetRay(hit);
        if (m_type == CoverType::Automatic && !CheckLine(hit))
            m_type = CoverType::HighRay;

        SetCoverRayOrigin(hit, position, 80.0f);
        vadd(hit.lp, side);
        ResetRay(hit);
        if (m_type == CoverType::Automatic && !CheckLine(hit))
            m_type = CoverType::PositiveSide;

        SetCoverRayOrigin(hit, position, 80.0f);
        vneg(side);
        vadd(hit.lp, side);
        ResetRay(hit);
        if (m_type == CoverType::Automatic && !CheckLine(hit))
            m_type = CoverType::NegativeSide;

        if (m_type == CoverType::Automatic)
        {
            ZLIST* list = static_cast<ZLIST*>(g_pSysInterface->m_engine->m_pRoot->FindGeom("WaypointCoverList", 0));
            list->RemoveGeom(this);
        }
    }
}

void ZWaypointCover::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    if (block->GetType() == DataTag::Float)
    {
        float angle;
        block->Get(&angle, 1);
        m_angle = angle * REH2_RADIANS(1);
    }
    int type;
    block->Get(&type, 1);
    m_type = type;
    block->NextBlock();
}

bool ZWaypointCover::Save(ZSaveGame* save)
{
    if (!ZGEOM::Save(save))
        return false;
    *save << m_type;
    *save << m_occupied;
    return true;
}

bool ZWaypointCover::Load(ZLoadGame* load)
{
    if (!ZGEOM::Load(load))
        return false;
    *load >> m_type;
    *load >> m_occupied;
    return true;
}

bool ZWaypointCover::IsCover(ZGEOM* target, ZGEOM* actor, bool check)
{
    if (!target)
        return m_occupied ? false : true;
    float point[3];
    vzero(point);
    target->GetRootPoint(point);
    return IsCover(point, actor, check);
}

bool ZWaypointCover::IsCover(float* target, ZGEOM* actor, bool check)
{
    float point[3], toCover[3], dir[3];
    vcpy(point, target);
    vzero(toCover);
    GetLocalPoint(point);
    vcpy(dir, point);
    vnorm(dir);
    float angle = GetAngle(-dir[2], dir[0]);
    bool side = CoverSideMatches(this, angle);
    FoldCoverAngle(angle);
    if (!check)
    {
        float origin[3] = { 0.0f, 0.0f, 0.0f };
        float position[3] = { 0.0f, 0.0f, 0.0f };
        float cover[3] = { 0.0f, 0.0f, 0.0f };
        actor->GetRootPoint(origin);
        vcpy(position, target);
        GetRootPoint(cover);
        vsub(point, position, origin);
        vsub(toCover, cover, origin);
    }
    if (AcceptCover(this, point, toCover, side, angle, check))
        return true;
    return false;
}

float ZWaypointCover::GetDistance(ZGEOM* geom)
{
    float point[3];
    vzero(point);
    WaypointLocalPoint(this, geom, point);
    if (point[1] > m_fPenaltyThreshold || point[1] < -m_fPenaltyThreshold)
        point[1] *= m_fHeightPenalty;
    return vlen(point);
}

bool ZWaypointCover::IsCoverValid(ZGEOM* geom)
{
    float point[3];
    vzero(point);
    WaypointLocalPoint(this, geom, point);
    float dir[3];
    float angle = CoverAngle(dir, point);
    FoldCoverAngle(angle);
    if (angle <= m_angle * 0.5f)
        return true;
    return false;
}

void ZWaypointCover::SetHeightPenalty(float penalty, float height)
{
    m_fHeightPenalty = penalty;
    m_fPenaltyThreshold = height;
}

ZCoverBlock::ZCoverBlock(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWaypointCover(info, name, base)
{
    m_distance = 0.0f;
}

void ZCoverBlock::ClassInit2()
{
    float matrix[9];
    GetRootTM(matrix, m_position);
    vcpy(m_direction, matrix);
    if (m_type == CoverType::Automatic)
    {
        COLI hit;
        float position[3], axes[9], side[3], forward[3];
        GetRootTM(axes, position);
        vcpy(side, axes + 6);
        vscalar(side, 100.0f);
        vcpy(forward, axes);
        vneg(forward);
        hit.m_bBothSides = false;
        SetCoverRayDirection(hit, forward);
        SetCoverRayOrigin(hit, position, 80.0f);
        if (!CheckLine(hit))
            m_type = CoverType::LowRay;

        SetCoverRayOrigin(hit, position, 140.0f);
        ResetRay(hit);
        if (m_type == CoverType::Automatic && !CheckLine(hit))
            m_type = CoverType::HighRay;
        if (m_type == CoverType::Automatic)
        {
            if (g_pSysInterface->FRand(REH2_SOURCE_FILE, 382) < 0.5f)
                m_type = CoverType::NegativeSide;
            else
                m_type = CoverType::PositiveSide;
        }
    }
}

void ZCoverBlock::CopyDataBlock(DBLK* block)
{
    ZWaypointCover::CopyDataBlock(block);
    if (block->GetType() == DataTag::Float)
        block->Get(&m_distance, 1);
    block->NextBlock();
}

bool ZCoverBlock::Save(ZSaveGame* save)
{
    if (!ZWaypointCover::Save(save))
        return false;
    *save << m_position;
    *save << m_direction;
    return true;
}

bool ZCoverBlock::Load(ZLoadGame* load)
{
    if (!ZWaypointCover::Load(load))
        return false;
    *load >> m_position;
    *load >> m_direction;
    return true;
}

bool ZCoverBlock::IsCover(ZGEOM* target, ZGEOM* actor, bool check)
{
    if (!target)
    {
        if (!m_occupied)
        {
            CreateCover(m_direction);
            return true;
        }
        return false;
    }
    float point[3];
    vzero(point);
    target->GetRootPoint(point);
    return IsCover(point, actor, check);
}

bool ZCoverBlock::IsCover(float* target, ZGEOM* actor, bool check)
{
    float point[3], toCover[3], cover[3];
    vcpy(point, target);
    vzero(toCover);
    {
        GetLocalPoint(point);
        float dir[3];
        vcpy(dir, point);
        vnorm(dir);
        float angle = GetAngle(-dir[2], dir[0]);
        bool side = CoverSideMatches(this, angle);
        FoldCoverAngle(angle);

        float origin[3], position[3];
        vset(origin, 0.0f, 0.0f, 0.0f);
        vset(position, 0.0f, 0.0f, 0.0f);
        vset(cover, 0.0f, 0.0f, 0.0f);
        actor->GetRootPoint(origin);
        vcpy(position, target);
        GetRootPoint(cover);
        vsub(point, position, origin);
        vsub(toCover, cover, origin);
        if (AcceptCover(this, point, toCover, side, angle, check))
        {
            // Both builds write the second vector and pass the first one.
            vsub(toCover, position, cover);
            CreateCover(point);
            return true;
        }
    }
    return false;
}

bool ZCoverBlock::IsCoverValid(ZGEOM* geom)
{
    float point[3];
    vzero(point);
    WaypointLocalPoint(this, geom, point);
    float dir[3];
    float angle = CoverAngle(dir, point);
    FoldCoverAngle(angle);
    if (angle <= REH2_RADIANS(60))
        return true;
    return false;
}

void ZCoverBlock::CreateCover(float* direction)
{
    float up[3] = { 0.0f, 1.0f, 0.0f };
    vneg(direction);
    float matrix[9];
    createmat(matrix, direction, up);
    float position[3], offset[3];
    vcpy(position, m_position);
    vcpy(offset, matrix);
    vscalar(offset, m_distance + 50.0f);
    vadd(position, offset);
    if (m_type == CoverType::PositiveSide && m_distance > 40.0f)
    {
        vcpy(offset, matrix + 6);
        vscalar(offset, m_distance - 40.0f);
        vadd(position, offset);
    }
    else if (m_type == CoverType::NegativeSide && m_distance > 40.0f)
    {
        vneg(offset, matrix + 6);
        vscalar(offset, m_distance - 40.0f);
        vadd(position, offset);
    }
    COLI hit;
    vcpy(hit.lp, position);
    vset(hit.ln, 0.0f, -100.0f, 0.0f);
    if (CheckLine(hit))
        vcpy(position, hit.cp);
    SetRootTM(matrix, position);
}

ZWaypointHelp::ZWaypointHelp(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
}

ZWaypointHelp::~ZWaypointHelp() {}

void ZWaypointHelp::ClassInit()
{
    AddToNamedList(this, "HelppointCoverList");
}

void ZWaypointHelp::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    block->NextBlock();
}

ZWaypointBeacon::ZWaypointBeacon(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
}

ZWaypointBeacon::~ZWaypointBeacon() {}

void ZWaypointBeacon::ClassInit() {}

void ZWaypointBeacon::ClassInit2()
{
    m_scriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 608);
    EnableClassCall(EventType::Command, 0);
}

void ZWaypointBeacon::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    if (block->GetType() == DataTag::ZMsg)
        block->Get(&m_activate, 1);
    if (block->GetType() == DataTag::GeomRef)
        block->Get(&m_target, 1);
    if (block->GetType() == DataTag::ZMsg)
        block->Get(&m_message, 1);
    if (block->GetType() == DataTag::Long)
        block->Get(&m_receiverCount, 1);
    block->NextBlock();
}

int ZWaypointBeacon::ClassCommand(unsigned short command, void* data)
{
    if (command == m_activate)
    {
        ActivateBeacon();
        return 0;
    }
    return ZGEOM::ClassCommand(command, data);
}

void ZWaypointBeacon::ActivateBeacon()
{
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_target);
    if (target->IsDerivedFrom(ZLIST::TypeID))
        SendBeaconLocationList();
    else
        SendBeaconLocation(target);
}

void ZWaypointBeacon::SendBeaconLocationList() {}

void ZWaypointBeacon::SendBeaconLocation(ZGEOM*)
{
    struct BeaconLocation
    {
        const char* message;
        unsigned int ref;
    } location;
    location.message = g_pSysInterface->m_engine->GetZMsgName(m_message);
    location.ref = g_pSysInterface->m_engine->GeomPtrToRef(this);
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_target);
    SendCommand(target, m_scriptEvent, &location);
}

bool ZWaypointBeacon::Save(ZSaveGame* save)
{
    if (!ZGEOM::Save(save))
        return false;
    *save << m_activate;
    *save << m_target;
    *save << m_message;
    *save << m_receiverCount;
    return true;
}

bool ZWaypointBeacon::Load(ZLoadGame* load)
{
    if (!ZGEOM::Load(load))
        return false;
    *load >> m_activate;
    *load >> m_target;
    *load >> m_message;
    *load >> m_receiverCount;
    return true;
}

ZWaypointAlarm::ZWaypointAlarm(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_alarmState = 0;
    m_occupied = false;
    m_alarmType = 0;
}

ZWaypointAlarm::~ZWaypointAlarm() {}

void ZWaypointAlarm::ClassInit()
{
    AddToNamedList(this, "WaypointAlarmList");
}

void ZWaypointAlarm::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    if (block->GetType() == DataTag::Long)
        block->Get(&m_alarmState, 1);
    int type;
    if (block->GetType() == DataTag::Long)
        block->Get(&type, 1);
    m_alarmType = type;
    block->NextBlock();
}

bool ZWaypointAlarm::Save(ZSaveGame* save)
{
    if (!ZGEOM::Save(save))
        return false;
    *save << m_alarmState;
    *save << m_occupied;
    *save << m_alarmType;
    return true;
}

bool ZWaypointAlarm::Load(ZLoadGame* load)
{
    if (!ZGEOM::Load(load))
        return false;
    *load >> m_alarmState;
    *load >> m_occupied;
    int type;
    *load >> type;
    m_alarmType = type;
    return true;
}

float ZWaypointAlarm::GetDistance(ZGEOM* geom)
{
    float point[3];
    vzero(point);
    WaypointLocalPoint(this, geom, point);
    return vlen(point);
}
