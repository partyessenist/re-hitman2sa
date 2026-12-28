#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl32 : public CLevelControl
{
public:
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(32);

void CLevelControl32::Init2()
{
    InitScene("C3-2", false);
}

DEFINE_LEVEL_COMMAND(32)

DEFINE_ENEMY_CHARACTER_TYPE(32)
