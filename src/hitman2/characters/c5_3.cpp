#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c5_3.cpp"
#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl53 : public CLevelControl
{
public:
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();
    virtual void TerminateScene();
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(53);

void CLevelControl53::Init2()
{
    InitScene("C5-3", false);
}

int CLevelControl53::Command(unsigned short command, void* data)
{
    return HandleSkinCommand(command, data, REH2_SOURCE_FILE, 18);
}

DEFINE_ENEMY_CHARACTER_TYPE(53)

void CLevelControl53::TerminateScene()
{
    TerminateWithCutscene("C5-3\\C5-3_CUT_Chopper", "C0-2\\C0-2__MAIN");
}

void CLevelControl53::MissionCompleted()
{
    CompleteScene("C5-3", "C0-2\\C0-2__Main");
}
