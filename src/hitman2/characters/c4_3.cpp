#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl43 : public CLevelControl
{
public:
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();
    virtual void TerminateScene();
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(43);

void CLevelControl43::Init2()
{
    InitScene("C4-3", false);
}

DEFINE_LEVEL_COMMAND(43)

DEFINE_ENEMY_CHARACTER_TYPE(43)

void CLevelControl43::TerminateScene()
{
    TerminateWithCutscene("C5-1\\C5-1_CUT_ChapterBriefing", "C0-2\\C0-2__MAIN");
}

void CLevelControl43::MissionCompleted()
{
    CompleteScene("C4-3", "C0-2\\C0-2__Main");
}
