#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\sniper.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgroup_inline.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/zstdlib/zmath.h"
#include <stdlib.h>
#include <string.h>

#pragma pack(push, 1)
class ZNumberDisplay : public CBaseEvent<ZGROUP>
{
public:
    virtual void Init(ZGROUP*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual bool Load(ZLoadGame*);
    virtual void DisplayNumber(int);
    void ReadInput(DBREAD&);

    unsigned short m_setNumber;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_NumberDisplay_ClassInfo(
    "ZGROUP_NumberDisplay", sizeof(ZNumberDisplay), 0, "NumberDisplay", "ZGROUP",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZNumberDisplay>::AllocOne);

void ZNumberDisplay::ReadInput(DBREAD&)
{
    m_setNumber = REH2_REGISTER_MESSAGE("MSG_SETNUMBER", 34);
}

void ZNumberDisplay::Init(ZGROUP*, DBREAD& input)
{
    ReadInput(input);
    DisplayNumber(0);
}

void ZNumberDisplay::DisplayNumber(int number)
{
    for (ZBaseGeom* geom = m_geom->m_last; ForNotGroupsCheck(geom); geom = geom->GetPrev())
    {
        const char* suffix = strchr(geom->Name(), '_');
        if (suffix)
        {
            int divisor = atol(suffix + 1);
            if (divisor)
                g_pSysInterface->m_renderer->m_frame->SetPrimTextureFrameNr(
                    geom, (number / divisor) % 10 + REH2_MATH_EPSILON);
        }
    }
}

int ZNumberDisplay::Command(unsigned short message, void* data)
{
    if (message == m_setNumber)
        DisplayNumber((int)data);
    return 0;
}

bool ZNumberDisplay::Load(ZLoadGame*)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ReadInput(*GetInput());
    return true;
}
