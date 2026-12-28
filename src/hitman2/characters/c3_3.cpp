#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c3_3.cpp"

#include "missioncontrol.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/dynamics/rigidbody_inline.h"

#pragma pack(push, 1)
class CLevelControl33 : public CLevelControl
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void CharacterKilled(REF, ECharacterType);
    virtual void MissionCompleted();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void EnterWreckInScene();
    void RegisterMessages(int line);

    unsigned short m_eliminated;
    unsigned short m_enterWreck;
    REF m_hayamoto;
    REF m_wreck;
    REF m_skin;
    REFTAB32 m_parts;
    REFTAB32 m_collisionBoxes;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(33);

void CLevelControl33::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_wreck = static_cast<REF>(input);
    input.GetRefTab(&m_parts);
    m_skin = static_cast<REF>(input);
    m_hayamoto = static_cast<REF>(input);
    input.GetRefTab(&m_collisionBoxes);
}

inline void CLevelControl33::RegisterMessages(int line)
{
    m_eliminated = REH2_REGISTER_MESSAGE("HayamotoEliminated", line);
    m_enterWreck = REH2_REGISTER_MESSAGE("EnterWreck", line + 1);
}

void CLevelControl33::Init2()
{
    InitScene("C3-3", false);
    RegisterMessages(48);
    SetSkin(GetPlayer(), m_skin);
}

int CLevelControl33::Command(unsigned short command, void* data)
{
    if (command == m_enterWreck)
        EnterWreckInScene();
    return CLevelControl::Command(command, data);
}

CLevelControl::ECharacterType CLevelControl33::GetCharacterType(REF ref) const
{
    if (ref == m_hayamoto)
        return Unscored;
    ZGEOM* actor = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (actor && (!strcmp("MeiLing", objectName(actor->Parent())) ||
                  !strcmp("Concubine", objectName(actor->Parent()))))
        return Innocent;
    return Enemy;
}

void CLevelControl33::CharacterKilled(REF ref, ECharacterType type)
{
    CLevelControl::CharacterKilled(ref, type);
    if (ref == m_hayamoto)
        SendScriptEvent("HayamotoEliminated");
}

void CLevelControl33::EnterWreckInScene()
{
    V3 offset = { -350.0f, 225.0f, 0.0f };
    M33 rootMatrix;
    V3 rootPos, center;
    ZGEOM* wreck = g_pSysInterface->m_engine->GeomRefToPtr(m_wreck);
    wreck->GetRootTM(rootMatrix, rootPos);
    vcpy(center, wreck->m_pBaseGeom->Cen());
    wreck->GetRootPoint(center);

    M33 matrix;
    V3 position;
    RefRun it;
    REFTAB* parts = &m_parts;
    if (parts)
    {
        REH2_FOR_EACH_REF(parts, it, ref)
        {
            ZGEOM* part = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            part->MakeActive();
            part->m_pBaseGeom->GetMatPos(matrix, position);
            vadd(position, offset);
            mmmul(matrix, rootMatrix);
            wreck->GetRootPoint(position);
            part->SetRootTM(matrix, position);
            ZEventBase* body = part->AddEventRunTime("ZGEOM_QRigidBody", 1);
            if (body)
            {
                REH2_ACTIVATE_RIGID_BODY(body, 159);
            }
        }
    }
    wreck->MakeInactive();
    HideMissionObjects(&m_collisionBoxes, it);
}

void CLevelControl33::MissionCompleted()
{
    CompleteScene("C3-3", "C0-2\\C0-2__Main");
}

bool CLevelControl33::Save(ZSaveGame* save)
{
    if (!CLevelControl::Save(save))
        return false;
    *save << m_wreck;
    *save << m_hayamoto;
    *save << m_parts;
    *save << m_collisionBoxes;
    return true;
}

bool CLevelControl33::Load(ZLoadGame* load)
{
    if (!CLevelControl::Load(load))
        return false;
    *load >> m_wreck;
    *load >> m_hayamoto;
    *load >> m_parts;
    *load >> m_collisionBoxes;
    RegisterMessages(226);
    return true;
}
