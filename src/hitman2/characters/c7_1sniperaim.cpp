#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c7_1sniperaim.cpp"

#include "engine/ScriptInterfaces/script_command.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsextend/zlnkobj_inline.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/geomsextend/ziklnkobj.h"
#include "engine/geomsextend/zactor.h"

#pragma pack(push, 1)
class CSniperAim : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    void SendScriptCommand(unsigned short);
    bool InsideRange();
    bool LineOfSight();
    void GetAimPoints(float*, float*, bool);
    void MeanAnglesToTarget();
    float CalcAngleToTargetDifference();

    bool m_enabled;
    REF m_target;
    float m_range;
    unsigned short m_enter;
    unsigned short m_leave;
    unsigned short m_steady;
    unsigned short m_scriptEvent;
    unsigned short m_sniperAimEnabled;
    TIMETYPE m_next;
    bool m_visible;

    // Both targets allow index ten to write the word shared with the index.
    // The nine differences below only read the first ten angle samples.
    struct AngleHistory
    {
        float values[10];
        int index;
    };
    union
    {
        AngleHistory m_history;
        float m_samples[11];
    };
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_SniperAim_ClassInfo(
    "ZGEOM_SniperAim", sizeof(CSniperAim), 0, "SniperAim", "ZGEOM",
    0, EventType::Init | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CSniperAim>::AllocOne);

void CSniperAim::Init(ZGEOM* geom, DBREAD& input)
{
    m_target = static_cast<REF>(input);
    m_enter = static_cast<unsigned short>(input);
    m_leave = static_cast<unsigned short>(input);
    m_steady = static_cast<unsigned short>(input);
    m_range = static_cast<float>(input);
    m_enabled = static_cast<int>(input) != 0;
    m_scriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 41);
    m_sniperAimEnabled = REH2_REGISTER_MESSAGE("SniperAimEnabled", 42);
    m_next = TIMETYPE();
    m_visible = false;
    for (int i = 0; i < 10; ++i)
        m_history.values[i] = 0.0f;
    m_history.index = 0;
}

int CSniperAim::Command(unsigned short command, void* data)
{
    if (command == m_sniperAimEnabled)
        m_enabled = data != 0;
    return 0;
}

void CSniperAim::FrameUpdate()
{
    if (!m_enabled || m_next.secs > g_pSysInterface->m_frameTime.secs)
        return;
    m_next = g_pSysInterface->m_frameTime + 0.1f;
    bool visible;
    if (InsideRange() && LineOfSight())
    {
        visible = true;
        MeanAnglesToTarget();
        if (CalcAngleToTargetDifference() < 0.06)
            SendScriptCommand(m_steady);
    }
    else
        visible = false;
    if (visible && !m_visible)
        SendScriptCommand(m_enter);
    else if (!visible && m_visible)
        SendScriptCommand(m_leave);
    m_visible = visible;
}

void CSniperAim::SendScriptCommand(unsigned short message)
{
    ScriptCommand<1> event;
    event.values[0] = m_target;
    event.name = g_pSysInterface->m_engine->GetZMsgName(message);
    m_geom->SendCommand(m_geom, m_scriptEvent, &event);
}

bool CSniperAim::InsideRange()
{
    V3 from, to;
    OriginInRoot(from, m_geom);
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_target);
    OriginInRoot(to, target);
    vsub(from, to);
    if (vlen(from) < m_range)
        return true;
    return false;
}

static inline void UpdateSniperLine(unsigned int& line, const float* from, const float* to, unsigned int color)
{
    if (!line)
        line = g_pSysInterface->m_engine->m_pRoot->AddLine(from, to, color);
    else
        g_pSysInterface->m_engine->m_pRoot->ModifyLine(line, from, to, color);
}

inline void CSniperAim::GetAimPoints(float* from, float* to, bool sight)
{
    M33 matrix;
    FocusInRoot(from, matrix, m_geom);
    if (sight)
        from[1] += 25.0f;
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_target);
    if (m_geom->m_classInfo->Type() == ZIKLNKOBJ::TypeID || m_geom->IsDerivedFrom(ZActor::TypeID))
    {
        FocusInRoot(to, matrix, target);
        if (sight)
            to[1] += 25.0f;
    }
    else
    {
        OriginInRoot(to, target);
    }
}

bool CSniperAim::LineOfSight()
{
    COLI hit;
    V3 from, to;
    GetAimPoints(from, to, true);
    vcpy(hit.lp, from);
    vsub(hit.ln, to, from);
    hit.m_bBothSides = false;
    bool blocked = g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Sight, -1, true, false);
    if (blocked)
    {
        static unsigned int lLine = 0;
        UpdateSniperLine(lLine, hit.lp, hit.cp, 0xff0000);
        ZBaseGeom* obstacle = g_pSysInterface->m_engine->GeomRefToBasePtr(hit.ColiRef);
        obstacle->CalcTotalName(true);
    }
    else
    {
        static unsigned int lLine = 0;
        UpdateSniperLine(lLine, hit.lp, to, 0xffffff);
    }
    return !blocked;
}

void CSniperAim::MeanAnglesToTarget()
{
    V3 from, to;
    GetAimPoints(from, to, false);
    m_samples[m_history.index] = vangle(from, to) * (180.0f / 3.14159265f);
    ++m_history.index;
    if (m_history.index > 10)
        m_history.index = 0;
}

float CSniperAim::CalcAngleToTargetDifference()
{
    float sum = 0;
    for (int i = 0; i < 9; ++i)
        sum += fast_fabs(m_history.values[i] - m_history.values[i + 1]);
    return sum / 9.0f;
}
