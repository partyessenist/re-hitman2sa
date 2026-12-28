#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/ccom.h"
#include "engine/geomsbase/geomcenter.h"
#include "hitmanground.h"
#include "fuzzystate.h"

#pragma pack(push, 1)
class CTrespassBox : public CBaseEvent<ZGEOM>
{
public:
    void ReadInput(ZGEOM*, DBREAD&);
    virtual void Init(ZGEOM*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void TimeUpdate();

    bool m_first;
    unsigned char m_inside;
    float m_level;
    float m_limit;
    float m_rate;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_TrespassBox_ClassInfo(
    "ZGEOM_TrespassBox", sizeof(CTrespassBox), 0, "TrespassBox", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::TimeUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CTrespassBox>::AllocOne);

void CTrespassBox::ReadInput(ZGEOM*, DBREAD& input)
{
    m_level = input;
    m_limit = input;
    m_rate = input;
    m_first = true;
    m_inside = 0;
}

void CTrespassBox::Init(ZGEOM* geom, DBREAD&)
{
    ReadInput(geom, *GetInput());
}

bool CTrespassBox::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    game->Add(&m_inside, sizeof(m_inside));
    *game << m_first;
    return true;
}

bool CTrespassBox::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ReadInput(m_geom, *GetInput());
    game->Get(&m_inside, sizeof(m_inside));
    *game >> m_first;
    return true;
}

void CTrespassBox::TimeUpdate()
{
    ZHITMAN2* player = GetHitmanGround();
    if (player)
    {
        if (CenterInsideBox(m_geom, player))
        {
            if (m_first || !m_inside)
            {
                m_inside = 1;
                player->m_fuzzy->AdjustTrespassLevel(m_level, m_limit, m_rate);
            }
        }
        else if (m_inside)
        {
            m_inside = 0;
            player->m_fuzzy->AdjustTrespassLevel(-m_level, -m_limit, -m_rate);
        }
        m_first = false;
    }
}
