#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c8_1.cpp"
#include "missioncontrol.h"
#include "engine/system/progressbar_inline.h"

#pragma pack(push, 1)
class CLevelControl81 : public CLevelControl
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void CharacterKilled(REF, ECharacterType);
    virtual void MissionCompleted();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    REFTAB32 m_weapons;
    REFTAB32 m_ammo;
    REF m_sergei;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(81);

void CLevelControl81::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_sergei = ReadMissionInventory(input, m_weapons, m_ammo);
}

void CLevelControl81::Init2()
{
    InitScene("C8-1", false);
}

DEFINE_LEVEL_COMMAND(81)

void CLevelControl81::FrameUpdate()
{
    if (m_loadInventory)
    {
        LoadInventory(m_weapons, m_ammo, REH2_SOURCE_FILE, 44);
        SetDefaultProgressBarRect();
        m_loadInventory = false;
    }
    CLevelControl::FrameUpdate();
}

DEFINE_ENEMY_CHARACTER_TYPE(81)

void CLevelControl81::CharacterKilled(REF ref, ECharacterType type)
{
    CLevelControl::CharacterKilled(ref, type);
    SendScriptEvent_r("CharacterKilled", ref);
}

void CLevelControl81::MissionCompleted()
{
    if (!m_failed)
        CompleteScene("C8-1", "MainMenu");
}

bool CLevelControl81::Save(ZSaveGame* save)
{
    if (!CLevelControl::Save(save))
        return false;
    *save << m_weapons;
    *save << m_ammo;
    *save << m_loadInventory;
    *save << m_sergei;
    return true;
}

bool CLevelControl81::Load(ZLoadGame* load)
{
    if (!CLevelControl::Load(load))
        return false;
    *load >> m_weapons;
    *load >> m_ammo;
    *load >> m_loadInventory;
    *load >> m_sergei;
    return true;
}
