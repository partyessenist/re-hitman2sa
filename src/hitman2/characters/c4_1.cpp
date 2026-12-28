#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl41 : public CLevelControl
{
public:
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(41);

void CLevelControl41::Init2()
{
    InitScene("C4-1", true);
}

DEFINE_LEVEL_COMMAND(41)

DEFINE_ENEMY_CHARACTER_TYPE(41)

void CLevelControl41::MissionCompleted()
{
    CompleteScene("C4-1", "C4-2\\C4-2_CUT_MissionBriefing");
}
