#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl22 : public CLevelControl
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(22);

void CLevelControl22::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    ScalePlayerValues(1.25f);
}

void CLevelControl22::Init2()
{
    InitScene("C2-2", true);
}

DEFINE_LEVEL_COMMAND(22)

DEFINE_ENEMY_CHARACTER_TYPE(22)

void CLevelControl22::MissionCompleted()
{
    CompleteScene("C2-2", "C2-3\\C2-3_Briefing");
}
