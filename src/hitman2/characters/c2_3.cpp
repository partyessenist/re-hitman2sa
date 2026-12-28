#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c2_3.cpp"

#include "missioncontrol.h"
#include "engine/geomsbase/zgeom_inline.h"

#pragma pack(push, 1)
class CLevelControl23 : public CLevelControl
{
public:
    CLevelControl23();
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void CharacterKilled(REF, ECharacterType);
    virtual void CharacterHarmed(REF, ECharacterType);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void MissionCompleted();

    unsigned short m_removeWall;
    unsigned short m_lockInTruck;
    enum ActorSlot { KGBOfficer, SmithUnderwear, SmithUniform };
    REF m_actors[3];
    REF m_opening;
    REF m_wall;
    REF m_truck;
    bool m_locked;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(23);

CLevelControl23::CLevelControl23()
{
    m_removeWall = REH2_REGISTER_MESSAGE("C23_REMOVEWALL", 10);
    m_lockInTruck = REH2_REGISTER_MESSAGE("C23_LOCKHMINTRUCK", 11);
}

void CLevelControl23::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_actors[KGBOfficer] = static_cast<REF>(input);
    m_actors[SmithUnderwear] = static_cast<REF>(input);
    m_actors[SmithUniform] = static_cast<REF>(input);
    m_opening = static_cast<REF>(input);
    m_wall = static_cast<REF>(input);
    m_truck = static_cast<REF>(input);
    m_locked = false;
}

void CLevelControl23::Init2()
{
    InitScene("C2-3", true);
}

int CLevelControl23::Command(unsigned short command, void* data)
{
    if (command == m_removeWall)
    {
        ZGEOM* opening = g_pSysInterface->m_engine->GeomRefToPtr(m_opening);
        if (opening)
        {
            opening->m_pBaseGeom->SetControl(0, GeomCollision::Hero);
            opening->MakeActive();
        }
        ZGEOM* wall = g_pSysInterface->m_engine->GeomRefToPtr(m_wall);
        if (wall)
        {
            wall->m_pBaseGeom->SetControl(0, GeomCollision::Hero);
            wall->MakeInactive();
        }
    }
    if (command == m_lockInTruck)
    {
        ZGEOM* truck = g_pSysInterface->m_engine->GeomRefToPtr(m_truck);
        if (truck)
        {
            if (m_locked)
            {
                m_locked = false;
                truck->m_pBaseGeom->SetControl(0, GeomCollision::Hero);
            }
            else
            {
                m_locked = true;
                truck->m_pBaseGeom->SetControl(GeomCollision::Hero, 0);
            }
        }
    }
    return CLevelControl::Command(command, data);
}

CLevelControl::ECharacterType CLevelControl23::GetCharacterType(REF ref) const
{
    if (ref == m_actors[KGBOfficer])
        return Unscored;
    if (ref == m_actors[SmithUnderwear] || ref == m_actors[SmithUniform])
        return Innocent;
    return Enemy;
}

void CLevelControl23::CharacterKilled(REF ref, ECharacterType type)
{
    CLevelControl::CharacterKilled(ref, type);
}

void CLevelControl23::CharacterHarmed(REF ref, ECharacterType type)
{
    CLevelControl::CharacterHarmed(ref, type);
    m_geom->SendCommand(m_geom, REH2_REGISTER_MESSAGE("ScriptCharacterHarmed", 88), (void*)ref);
}

bool CLevelControl23::Save(ZSaveGame* save)
{
    if (!CLevelControl::Save(save))
        return false;
    *save << m_actors[KGBOfficer];
    *save << m_actors[SmithUnderwear];
    *save << m_actors[SmithUniform];
    *save << m_opening;
    *save << m_wall;
    *save << m_truck;
    *save << m_locked;
    return true;
}

bool CLevelControl23::Load(ZLoadGame* load)
{
    if (!CLevelControl::Load(load))
        return false;
    *load >> m_actors[KGBOfficer];
    *load >> m_actors[SmithUnderwear];
    *load >> m_actors[SmithUniform];
    *load >> m_opening;
    *load >> m_wall;
    *load >> m_truck;
    *load >> m_locked;
    return true;
}

void CLevelControl23::MissionCompleted()
{
    CompleteScene("C2-3", "C2-4\\C2-4_Briefing");
}
