#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c6_3.cpp"

#include "missioncontrol.h"
#include "hitmanground.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/trigonometry.h"

#pragma pack(push, 1)
class CLevelControl63 : public CLevelControl
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void CharacterKilled(REF, ECharacterType);
    virtual void TerminateScene();
    virtual void MissionCompleted();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void LoadInit();
    void GetOperationAreaPatient();
    bool HitmanHoldingOperationWeapon();
    bool HitmanFacingPatient();
    void HideUnhideAction(bool);
    void MakePoisonActionVisible(bool);

    bool m_inside;
    REF m_area;
    REF m_action;
    REF m_patient;
    bool m_visible;
    bool m_eliminated;
    bool m_dead;
    REF m_seventeen;
    REF m_leader;
    REF m_operationPatients[2];
    unsigned short m_eliminatedMessage;
    unsigned short m_enter;
    unsigned short m_leave;
    unsigned short m_operate;
    unsigned short m_request;
    unsigned short m_receive;
    unsigned short m_show;
    unsigned short m_hide;
    unsigned short m_patientKilled;
    ZHITMAN2* m_hitman;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(63);

void CLevelControl63::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_leader = static_cast<REF>(input);
    m_operationPatients[0] = static_cast<REF>(input);
    m_operationPatients[1] = static_cast<REF>(input);
}

void CLevelControl63::Init2()
{
    InitScene("C6-3", false);
    LoadInit();
    m_inside = false;
    m_visible = false;
    m_eliminated = false;
    m_dead = false;
    m_area = 0;
    m_action = 0;
}

void CLevelControl63::LoadInit()
{
    m_seventeen = FindActor("MrSeventeen");
    m_eliminatedMessage = REH2_REGISTER_MESSAGE("CultLeaderEliminated", 52);
    m_enter = REH2_REGISTER_MESSAGE("OperationAreaEnter", 53);
    m_leave = REH2_REGISTER_MESSAGE("OperationAreaLeave", 54);
    m_operate = REH2_REGISTER_MESSAGE("OperateOnTarget", 55);
    m_show = REH2_REGISTER_MESSAGE("ActionShow", 56);
    m_hide = REH2_REGISTER_MESSAGE("ActionHide", 57);
    m_request = REH2_REGISTER_MESSAGE("RequestPatientRef", 58);
    m_receive = REH2_REGISTER_MESSAGE("RecievePatientRef", 59);
    m_patientKilled = REH2_REGISTER_MESSAGE("PatientKilled", 60);
    m_hitman = GetHitmanGround();
}

int CLevelControl63::Command(unsigned short command, void* data)
{
    if (command == m_enter)
    {
        if (!m_eliminated)
        {
            m_inside = true;
            m_area = reinterpret_cast<REF>(data);
            GetOperationAreaPatient();
        }
        return 0;
    }
    else if (command == m_leave)
    {
        HideUnhideAction(false);
        m_inside = false;
        m_area = 0;
        m_action = 0;
    }
    else if (command == m_receive)
    {
        struct PatientRefs
        {
            REF action;
            REF patient;
        };
        const PatientRefs* refs = static_cast<const PatientRefs*>(data);
        m_action = refs->action;
        m_patient = refs->patient;
        m_dead = false;
    }
    else if (command == m_operate)
        m_hitman->SendCommand(m_operate, (void*)m_action, 0);
    else if (command == m_patientKilled)
    {
        char* event = "PatientKilled";
        m_geom->SendCommand(m_area, m_scriptEvent, &event);
        HideUnhideAction(false);
        m_dead = true;
    }
    else if (command == m_eliminatedMessage)
    {
        m_eliminated = true;
        HideUnhideAction(false);
    }
    else
        return CLevelControl::Command(command, data);
    return 0;
}

void CLevelControl63::FrameUpdate()
{
    if (m_inside && !m_eliminated && !m_dead)
    {
        bool holding = HitmanHoldingOperationWeapon();
        bool facing = HitmanFacingPatient();
        if (holding && facing)
        {
            if (!m_visible)
                HideUnhideAction(true);
        }
        else if (m_visible)
            HideUnhideAction(false);
    }
    CLevelControl::FrameUpdate();
}

CLevelControl::ECharacterType CLevelControl63::GetCharacterType(REF ref) const
{
    return ref == m_leader ? Unscored : Enemy;
}

void CLevelControl63::CharacterKilled(REF ref, ECharacterType type)
{
    CLevelControl::CharacterKilled(ref, type);
    g_pSysInterface->m_engine->GeomRefToPtr(ref)->Parent();
    if (ref == m_leader)
        SendScriptEvent("CultLeaderKilled");
}

void CLevelControl63::GetOperationAreaPatient()
{
    m_geom->SendCommand(m_area, m_request, 0);
}

bool CLevelControl63::HitmanHoldingOperationWeapon()
{
    ZItem* item = m_hitman->GetRHandItem();
    if (!item)
        return false;
    if (!stricmp(objectName(item->GetItemTemplate()), "CloseCombatScalpel"))
        return true;
    return false;
}

bool CLevelControl63::HitmanFacingPatient()
{
    ZGEOM* patient = g_pSysInterface->m_engine->GeomRefToPtr(m_patient);
    if (!patient)
        return false;
    M33 matrix;
    m_hitman->GetGroundBone(matrix);
    V3 position;
    position[0] = position[1] = position[2] = 0.0f;
    patient->GetRootPoint(position);
    m_hitman->GetLocalPoint(position);
    vmtmul(position, matrix);
    float angle = (float)atan2(position[0], -position[2]);
    if (fast_fabs(angle) > REH2_RADIANS(30))
        return false;
    return true;
}

void CLevelControl63::HideUnhideAction(bool show)
{
    if (m_action)
    {
        ZGEOM* action = g_pSysInterface->m_engine->GeomRefToPtr(m_action);
        if (show)
        {
            action->SendCommand(m_show, 0, 0);
            m_visible = true;
        }
        else
        {
            action->SendCommand(m_hide, 0, 0);
            m_visible = false;
        }
    }
}

// SLUS and earlier Windows retain this helper. Retail has no known caller.
inline void CLevelControl63::MakePoisonActionVisible(bool show)
{
    unsigned short message = show ? m_show : m_hide;
    m_geom->SendCommand(m_leader, message, 0);
    m_geom->SendCommand(m_operationPatients[0], message, 0);
    m_geom->SendCommand(m_operationPatients[1], message, 0);
}

void CLevelControl63::TerminateScene()
{
    TerminateWithCutscene("C6-3\\C6-3_CUT_UNFindsNuke", 0);
}

void CLevelControl63::MissionCompleted()
{
    CompleteScene("C6-3", "C7-1\\C7-1_Briefing");
}

bool CLevelControl63::Save(ZSaveGame* save)
{
    if (!CLevelControl::Save(save))
        return false;
    *save << m_inside;
    *save << m_area;
    *save << m_action;
    *save << m_visible;
    *save << m_eliminated;
    *save << m_patient;
    *save << m_dead;
    return true;
}

bool CLevelControl63::Load(ZLoadGame* load)
{
    if (!CLevelControl::Load(load))
        return false;
    *load >> m_inside;
    *load >> m_area;
    *load >> m_action;
    *load >> m_visible;
    *load >> m_eliminated;
    *load >> m_patient;
    *load >> m_dead;
    LoadInit();
    return true;
}
