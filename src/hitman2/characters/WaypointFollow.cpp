#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\WaypointFollow.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zprimitive.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/trigonometry.h"

#pragma pack(push, 1)
class CWaypointFollow : public CBaseEvent<ZGEOM>
{
public:
    CWaypointFollow();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();

    void GetSteerPoint(float*, float);
    void InterpolateSteerPoint(float*, float);
    void DisplayPath();
    void DisplaySteerPoint(float*);
    void CalcPositionInBox(ZGEOM*, float*, float*);
    void GetWaypoint(int, float*);

    // Names are provisional. The three state values are serialized as ints.
    enum State { Following, AtEnd, Stopped };

    float m_position[3];
    float m_matrix[9];
    REFTAB32 m_paths;
    float m_speed;
    float m_steerScale;
    ZLIST* m_path;
    int m_index;
    int m_count;
    int m_pathIndex;
    float m_target[3];
    float m_previous[3];
    float m_direction[3];
    float m_delta[3];
    float m_distance;
    State m_state;
    bool m_first;
    bool m_last;
    bool m_approaching;
    bool m_notify;
    unsigned short m_setPath;
    unsigned short m_startPath;
    unsigned short m_stopPath;
    unsigned short m_setSpeed;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_WaypointFollow_ClassInfo(
    "ZGEOM_WaypointFollow", sizeof(CWaypointFollow), 0, "WaypointFollow", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CWaypointFollow>::AllocOne);

CWaypointFollow::CWaypointFollow()
{
    m_setPath = REH2_REGISTER_MESSAGE("MSG_SETPATH", 26);
    m_startPath = REH2_REGISTER_MESSAGE("MSG_STARTPATH", 27);
    m_stopPath = REH2_REGISTER_MESSAGE("MSG_STOPPATH", 28);
    m_setSpeed = REH2_REGISTER_MESSAGE("MSG_SETSPEED", 29);
}

void CWaypointFollow::Init(ZGEOM*, DBREAD& input)
{
    input.GetRefTab(&m_paths);
    m_speed = input;
    m_steerScale = input;
    m_index = 0;
    m_pathIndex = 0;
    m_first = true;
    m_last = false;
    m_state = Stopped;
}

bool CWaypointFollow::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    int state;
    switch (m_state)
    {
    case Following: state = 0; break;
    case AtEnd: state = 1; break;
    case Stopped: state = 2; break;
    }
    *game << m_position;
    *game << m_matrix;
    *game << m_paths;
    *game << m_speed;
    *game << m_steerScale;
    *game << m_pathIndex;
    *game << m_index;
    *game << m_count;
    *game << m_target;
    *game << m_previous;
    *game << m_direction;
    *game << m_delta;
    *game << m_distance;
    *game << state;
    *game << m_first;
    *game << m_last;
    *game << m_approaching;
    *game << m_notify;
    return true;
}

bool CWaypointFollow::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    int state;
    *game >> m_position;
    *game >> m_matrix;
    *game >> m_paths;
    *game >> m_speed;
    *game >> m_steerScale;
    *game >> m_pathIndex;
    *game >> m_index;
    *game >> m_count;
    *game >> m_target;
    *game >> m_previous;
    *game >> m_direction;
    *game >> m_delta;
    *game >> m_distance;
    *game >> state;
    *game >> m_first;
    *game >> m_last;
    *game >> m_approaching;
    *game >> m_notify;
    m_path = static_cast<ZLIST*>(
        g_pSysInterface->m_engine->GeomRefToPtr(m_paths.GetRefNr(m_pathIndex)));
    switch (state)
    {
    case 0: m_state = Following; break;
    case 1: m_state = AtEnd; break;
    case 2: m_state = Stopped; break;
    }
    return true;
}

void CWaypointFollow::Init2()
{
}

int CWaypointFollow::Command(unsigned short command, void* data)
{
    if (command == m_setPath)
    {
        m_first = true;
        m_notify = true;
        m_index = 0;
        m_last = false;
        m_approaching = false;
        m_pathIndex = reinterpret_cast<int>(data);
        m_path = static_cast<ZLIST*>(
            g_pSysInterface->m_engine->GeomRefToPtr(m_paths.GetRefNr(m_pathIndex)));
        m_count = m_path->m_refs->Count();
        int first = m_path->m_refs->GetRefNr(0);
        GetWaypoint(first, m_target);
        m_geom->GetRootTM(m_matrix, m_position);
        vcpy(m_previous, m_position);
    }
    else if (command == m_startPath)
        m_state = Following;
    else if (command == m_setSpeed)
        m_speed = *static_cast<float*>(data);
    else if (command == m_stopPath)
        m_state = Stopped;
    return 0;
}

void CWaypointFollow::FrameUpdate()
{
    switch (m_state)
    {
    case Following:
    {
        float dt = g_pSysInterface->m_frameDelta;
        float steer[3];
        GetSteerPoint(steer, dt * m_speed * 1000.0f);
        vsub(steer, m_position);
        float step = dt * m_speed * 100.0f;
        vsetlen(steer, step);
        vadd(m_position, steer);
        vscalar(steer, m_steerScale);
        float error = step - steer[1];
        if (error * error > 0.05f)
            createmat(m_matrix, steer, 0);
        m_geom->SetRootTM(m_matrix, m_position);
        if (m_approaching && m_notify && m_distance < 400.0f)
        {
            m_geom->SendCommand(m_geom, REH2_REGISTER_MESSAGE("ApproachingPathEnd", 245), 0);
            m_notify = false;
        }
        if (dt * m_speed * 100.0f > m_distance)
            m_state = AtEnd;
        break;
    }
    case AtEnd:
        m_state = Stopped;
        m_geom->SendCommand(m_geom, REH2_REGISTER_MESSAGE("AtPathEnd", 259), 0);
        break;
    }
}

void CWaypointFollow::GetSteerPoint(float* point, float range)
{
    m_geom->GetRootTM(m_matrix, m_position);
    if (m_first)
    {
        vsub(m_delta, m_target, m_position);
        m_distance = vlen(m_delta);
        if (m_distance > range)
        {
            vcpy(point, m_target);
            return;
        }
        m_first = false;
    }
    if (m_last)
    {
        vsub(m_delta, m_target, m_position);
        m_distance = vlen(m_delta);
        vcpy(point, m_target);
        return;
    }
    vsub(m_delta, m_target, m_position);
    m_distance = vlen(m_delta);
    if (m_distance < range)
    {
        if (m_index == m_count - 1)
        {
            vcpy(point, m_target);
            m_last = true;
            return;
        }
        ++m_index;
        if (m_index == m_count - 1)
            m_approaching = true;
        vcpy(m_previous, m_target);
        int next = m_path->m_refs->GetRefNr(m_index);
        GetWaypoint(next, m_target);
        vsub(m_delta, m_target, m_position);
        m_distance = vlen(m_delta);
        if (m_distance < range)
        {
            vcpy(point, m_target);
            return;
        }
        vsub(m_direction, m_target, m_previous);
        vsetlen(m_direction, 1.0f);
    }
    InterpolateSteerPoint(point, range);
}

void CWaypointFollow::InterpolateSteerPoint(float* point, float range)
{
    float closest[3], offset[3];
    vcpy(closest, m_direction);
    vscalar(closest, -vdot(m_direction, m_delta));
    vadd(closest, m_target);
    vcpy(offset, closest);
    vsub(offset, m_position);
    float distance = vlen(offset);
    // Outside the sphere the original function leaves the caller's point unchanged.
    if (distance < range)
    {
        float along = fast_sqr(range * range - distance * distance);
        vcpy(point, m_direction);
        vscalar(point, along);
        vadd(point, closest);
    }
}

// SLUS and the earlier PC image retain both debug drawings. The retail
// image has neither body. Inline keeps the definitions without claiming
// retail storage for their two IDs.
inline void CWaypointFollow::DisplayPath()
{
    static unsigned int lLine = 0;
    if (!lLine)
        lLine = g_pSysInterface->m_engine->m_pRoot->AddLine(
            m_previous, m_target, 0xffff00);
    else
        g_pSysInterface->m_engine->m_pRoot->ModifyLine(
            lLine, m_previous, m_target, 0xffff00);
}

inline void CWaypointFollow::DisplaySteerPoint(float* point)
{
    static unsigned int lBox = 0;
    float size[3] = {5.0f, 5.0f, 5.0f};
    if (!lBox)
        lBox = g_pSysInterface->m_engine->m_pRoot->AddBox(
            m_matrix, point, size, 0xff0000, false);
    else
        g_pSysInterface->m_engine->m_pRoot->ModifyBox(
            lBox, m_matrix, point, size, 0xff0000, false);
}

void CWaypointFollow::CalcPositionInBox(ZGEOM* box, float* matrix, float* point)
{
    float size[3], zAxis[3], yAxis[3], xAxis[3];
    vcpy(size, box->m_pBaseGeom->Size());
    vcpy(zAxis, matrix + 6);
    vcpy(yAxis, matrix + 3);
    vcpy(xAxis, matrix);
    // Both targets apply the extents in x, y, z order to the axes in reverse.
    float forwardOffset = (g_pSysInterface->FRand(REH2_SOURCE_FILE, 415)
        - 0.5f) * size[0] * 2.0f;
    float upOffset = (g_pSysInterface->FRand(REH2_SOURCE_FILE, 416)
        - 0.5f) * size[1] * 2.0f;
    float sideOffset = (g_pSysInterface->FRand(REH2_SOURCE_FILE, 417)
        - 0.5f) * size[2] * 2.0f;
    vaddscalar(point, zAxis, forwardOffset);
    vaddscalar(point, yAxis, upOffset);
    vaddscalar(point, xAxis, sideOffset);
}

void CWaypointFollow::GetWaypoint(int ref, float* point)
{
    ZGEOM* waypoint = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    float matrix[9], position[3];
    waypoint->GetRootTM(matrix, position);
    if (waypoint->IsDerivedFrom(ZBoxPrimitive::TypeID))
        CalcPositionInBox(waypoint, matrix, position);
    vcpy(point, position);
}
