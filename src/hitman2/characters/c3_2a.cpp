#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl32a : public CLevelControl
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

REGISTER_LEVEL_CONTROL(32a);

void CLevelControl32a::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_skin = static_cast<REF>(input);
}

void CLevelControl32a::Init2()
{
    InitScene("C3-2a", true);
    SetSkin(GetPlayer(), m_skin);
}

DEFINE_LEVEL_COMMAND(32a)

DEFINE_ENEMY_CHARACTER_TYPE(32a)

void CLevelControl32a::MissionCompleted()
{
    CompleteScene("C3-2a", "C3-2b\\C3-2b__LOAD");
}
