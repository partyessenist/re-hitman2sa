#include "zctrliklnkobj.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/dblk.h"

__declspec(dllexport) ZGEOMCLASSINFO ZCTRLIKLNKOBJ_ClassInfo("ZCTRLIKLNKOBJ", sizeof(ZCTRLIKLNKOBJ), "ZIKLNKOBJ", ZCTRLIKLNKOBJ::TypeID, 0, 0,
    ZGEOMAllocator<ZCTRLIKLNKOBJ>::AllocOne);

ZCTRLIKLNKOBJ::ZCTRLIKLNKOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZIKLNKOBJ(info, name, base)
{
    m_controller = Controller1;
    m_contactGeom = 0;
    m_lightReceived = 1.0f;
}

ZCTRLIKLNKOBJ::~ZCTRLIKLNKOBJ()
{
}

bool ZCTRLIKLNKOBJ::Save(ZSaveGame* game)
{
    if (!ZIKLNKOBJ::Save(game))
        return false;
    game->Add(&m_controller, sizeof(m_controller));
    *game << m_contactGeom;
    *game << m_lightReceived;
    return true;
}

bool ZCTRLIKLNKOBJ::Load(ZLoadGame* game)
{
    if (!ZIKLNKOBJ::Load(game))
        return false;
    game->Get(&m_controller, sizeof(m_controller));
    *game >> m_contactGeom;
    *game >> m_lightReceived;
    return true;
}

void ZCTRLIKLNKOBJ::CopyDataBlock(DBLK* block)
{
    ZIKLNKOBJ::CopyDataBlock(block);
    int unused;
    block->Get(&unused, 1);
    block->NextBlock();
}

void ZCTRLIKLNKOBJ::SetController(CONTROLLER controller)
{
    m_controller = controller;
}

ZCTRLIKLNKOBJ::CONTROLLER ZCTRLIKLNKOBJ::GetController() const
{
    return m_controller;
}

unsigned int ZCTRLIKLNKOBJ::GetContactGeom() const
{
    return m_contactGeom;
}
