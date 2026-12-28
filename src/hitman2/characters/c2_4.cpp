#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c2_4.cpp"

#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl24 : public CLevelControl
{
public:
    CLevelControl24();
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();
    virtual void TerminateScene();

    unsigned short m_drinkPoisoned;
    unsigned short m_sausagePoisoned;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(24);

CLevelControl24::CLevelControl24()
{
    m_drinkPoisoned = REH2_REGISTER_MESSAGE("DrinkPoisoned", 8);
    m_sausagePoisoned = REH2_REGISTER_MESSAGE("SausagePoisoned", 9);
}

void CLevelControl24::Init2()
{
    InitScene("C2-4", false);
}

int CLevelControl24::Command(unsigned short command, void* data)
{
    if (command == m_drinkPoisoned)
        m_geom->SendCommand(m_geom, REH2_REGISTER_MESSAGE("ChampagnePoisoned", 25), 0);
    return CLevelControl::Command(command, data);
}

DEFINE_ENEMY_CHARACTER_TYPE(24)

void CLevelControl24::TerminateScene()
{
    TerminateWithCutscene("C2-4\\C2-4_CUT_Hitman_CheckSuitcase", "C0-2\\C0-2__MAIN");
}

void CLevelControl24::MissionCompleted()
{
    CompleteScene("C2-4", "C0-2\\C0-2__Main");
}
