#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c4_2.cpp"

#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl42 : public CLevelControl
{
public:
    virtual void Load2();
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();

    REF m_hackingDevice;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(42);

void CLevelControl42::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_hackingDevice = static_cast<REF>(input);
}

void CLevelControl42::Init2()
{
    m_nextScene = "C4-3\\C4-3__LOAD";
    InitScene("C4-2", true);
    ZHITMAN2* player = GetPlayer();
    m_geom->SendCommand(player, REH2_REGISTER_MESSAGE("MSG_ADDITEMTOINVENTORY", 23), (void*)m_hackingDevice);
}

DEFINE_LEVEL_COMMAND(42)

DEFINE_ENEMY_CHARACTER_TYPE(42)

void CLevelControl42::MissionCompleted()
{
    CompleteScene("C4-2", "C4-3\\C4-3__MAIN");
}

void CLevelControl42::Load2()
{
    m_nextScene = "C4-3\\C4-3__LOAD";
}
