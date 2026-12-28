#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl31 : public CLevelControl
{
public:
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(31);

void CLevelControl31::Init2()
{
    InitScene("C3-1", true);
}

DEFINE_LEVEL_COMMAND(31)

DEFINE_ENEMY_CHARACTER_TYPE(31)

void CLevelControl31::MissionCompleted()
{
    CompleteScene("C3-1", "C3-2a\\C3-2a_Briefing");
}
