#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\keymove.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/rootcollision.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/extpolymath.h"

// The earlier KeyMove2 export names CKeyMove. Helper and field names are provisional.
#pragma pack(push, 1)
class CKeyMove : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void TimeUpdate();
    virtual void FrameUpdate();
    virtual void End();
    virtual int Command(unsigned short, void*);

    void UpdateMove(float);

    float m_speed;
    int m_upKey;
    int m_downKey;
    int m_leftKey;
    int m_rightKey;
    unsigned short m_projectileHit;
    unsigned short m_enlarge;
    unsigned short m_diminish;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_KeyMove2_ClassInfo(
    "ZGEOM_KeyMove2", sizeof(CKeyMove), 0, "KeyMove2", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::TimeUpdate | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CKeyMove>::AllocOne);

void CKeyMove::Init(ZGEOM*, DBREAD& input)
{
    m_speed = static_cast<float>(input) * 10.0f;
    m_upKey = input;
    m_downKey = input;
    m_leftKey = input;
    m_rightKey = input;
    SetTimerInterval(0.1f);
    m_projectileHit = REH2_REGISTER_MESSAGE("ProjectileHit", 46);
    m_enlarge = REH2_REGISTER_MESSAGE("Enlarge", 47);
    m_diminish = REH2_REGISTER_MESSAGE("Diminish", 48);
}

void CKeyMove::FrameUpdate()
{
}

void CKeyMove::End()
{
}

static unsigned int s_moveLine = 0;

void CKeyMove::UpdateMove(float)
{
    float position[3], matrix[9], next[3], end[3];
    m_geom->GetRootTM(matrix, position);
    vcpy(next, position);

    COLI collision;
    collision.lp[0] = position[0];
    collision.lp[1] = position[1] - 25.0f;
    collision.lp[2] = position[2];
    vsub(collision.ln, next, position);
    vadd(end, collision.lp, collision.ln);
    if (!s_moveLine)
        s_moveLine = g_pSysInterface->m_engine->m_pRoot->AddLine(collision.lp, end, 0xffffff);
    else
        g_pSysInterface->m_engine->m_pRoot->ModifyLine(s_moveLine, collision.lp, end, 0xffffff);
    if (!CheckRootLine(collision))
        m_geom->SetRootTM(matrix, next);
}

void CKeyMove::TimeUpdate()
{
    UpdateMove(0.1f);
}

int CKeyMove::Command(unsigned short command, void*)
{
    if (command == m_projectileHit)
        delete m_geom;
    return 0;
}
