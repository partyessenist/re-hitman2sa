#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl51 : public CLevelControl
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();

    REF m_skin;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(51);

void CLevelControl51::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_skin = static_cast<REF>(input);
}

void CLevelControl51::Init2()
{
    InitScene("C5-1", true);
    SetSkin(GetPlayer(), m_skin);
}

DEFINE_LEVEL_COMMAND(51)

DEFINE_ENEMY_CHARACTER_TYPE(51)

void CLevelControl51::MissionCompleted()
{
    CompleteScene("C5-1", "C5-2\\C5-2_Briefing");
}
