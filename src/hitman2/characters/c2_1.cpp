#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c2_1.cpp"

#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl21 : public CLevelControl
{
public:
    CLevelControl21();
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void CharacterKilled(REF, ECharacterType);
    virtual void MissionCompleted();

    REF m_officers[4];
    REF m_target;
    REF m_sergei;
    bool m_killed;
    unsigned short m_exit;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(21);

CLevelControl21::CLevelControl21()
{
    m_killed = false;
    m_exit = REH2_REGISTER_MESSAGE("ExitBoxEntered", 10);
}

void CLevelControl21::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    ScalePlayerValues(1.5f);
}

void CLevelControl21::Init2()
{
    InitScene("C2-1", false);
    for (int i = 0; i < 4; ++i)
    {
        char name[16];
        strcpy(name, "KGBOfficer_01");
        name[12] = '1' + i;
        m_officers[i] = FindActor(name);
    }
    m_target = m_officers[0];
    m_sergei = FindActor("Sergei");
}

int CLevelControl21::Command(unsigned short command, void* data)
{
    if (command == m_exit && m_killed)
        m_geom->SendCommand(m_geom, REH2_REGISTER_MESSAGE("LeaveTrainStation", 60), 0);
    return CLevelControl::Command(command, data);
}

bool CLevelControl21::Save(ZSaveGame* save)
{
    if (!CLevelControl::Save(save))
        return false;
    *save << m_officers[0] << m_officers[1] << m_officers[2] << m_officers[3];
    *save << m_target;
    *save << m_sergei;
    *save << m_killed;
    return true;
}

bool CLevelControl21::Load(ZLoadGame* load)
{
    if (!CLevelControl::Load(load))
        return false;
    *load >> m_officers[0] >> m_officers[1] >> m_officers[2] >> m_officers[3];
    *load >> m_target;
    *load >> m_sergei;
    *load >> m_killed;
    return true;
}

CLevelControl::ECharacterType CLevelControl21::GetCharacterType(REF ref) const
{
    return ref == m_target ? Unscored : Enemy;
}

void CLevelControl21::CharacterKilled(REF ref, ECharacterType type)
{
    CLevelControl::CharacterKilled(ref, type);
    if (ref == m_target)
    {
        m_killed = true;
        m_geom->SendCommand(REH2_REGISTER_MESSAGE("TargetKilled", 111), 0, 0);
    }
}

void CLevelControl21::MissionCompleted()
{
    CompleteScene("C2-1", "C0-2\\C0-2__Main");
}
