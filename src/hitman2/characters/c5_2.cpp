#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c5_2.cpp"
#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl52 : public CLevelControl
{
public:
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();
    virtual void TerminateScene();
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(52);

void CLevelControl52::Init2()
{
    InitScene("C5-2", true);
}

int CLevelControl52::Command(unsigned short command, void* data)
{
    return HandleSkinCommand(command, data, REH2_SOURCE_FILE, 19);
}

DEFINE_ENEMY_CHARACTER_TYPE(52)

void CLevelControl52::TerminateScene()
{
    TerminateWithCutscene("C5-2\\C5_2_CUT_Chopper", "C5-3\\C5-3_Briefing");
}

void CLevelControl52::MissionCompleted()
{
    CompleteScene("C5-2", "C5-3\\C5-3_Briefing");
}
