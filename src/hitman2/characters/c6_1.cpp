#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl61 : public CLevelControl
{
public:
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(61);

void CLevelControl61::Init2()
{
    InitScene("C6-1", true);
}

DEFINE_LEVEL_COMMAND(61)

DEFINE_ENEMY_CHARACTER_TYPE(61)

void CLevelControl61::MissionCompleted()
{
    CompleteScene("C6-1", "C6-2\\C6-2_Briefing");
}
