#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c7_1.cpp"

#include "missioncontrol.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsbase/zgeom_inline.h"

#pragma pack(push, 1)
class CLevelControl71 : public CLevelControl
{
public:
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void OnHitmanPickupItem(ZItem*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void MissionCompleted();

    REF m_seventeen;
    bool m_gotRifle;
    unsigned short m_checkInside;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(71);

void CLevelControl71::Init2()
{
    InitScene("C7-1", true);
    m_seventeen = FindActor("MrSeventeen");
    m_gotRifle = false;
    m_checkInside = REH2_REGISTER_MESSAGE("CheckInsideEnter", 27);
}

int CLevelControl71::Command(unsigned short command, void* data)
{
    if (command == m_checkInside)
        return 0;
    return CLevelControl::Command(command, data);
}

DEFINE_ENEMY_CHARACTER_TYPE(71)

void CLevelControl71::OnHitmanPickupItem(ZItem* item)
{
    if (m_gotRifle || !item)
        return;
    ZItemTemplate* type = item->GetItemTemplate();
    if (type && type->IsDerivedFrom(ZItemTemplateWeapon::TypeID) && !strcmp(objectName(type), "RifleSniperDragunovFakeAmmo"))
    {
        m_gotRifle = true;
        DisplayMissionHint(m_geom, "C7-1/Info/GotRifle", REH2_SOURCE_FILE, 57);
    }
}

bool CLevelControl71::Save(ZSaveGame* save)
{
    return SaveActor(save, m_seventeen);
}

bool CLevelControl71::Load(ZLoadGame* load)
{
    return LoadActor(load, m_seventeen);
}

void CLevelControl71::MissionCompleted()
{
    CompleteScene("C7-1", "C8-1\\C8-1__Load");
}
