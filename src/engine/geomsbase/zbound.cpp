#include "zbound.h"
#include "engine/zstdlib/dblk.h"

__declspec(dllexport) ZGEOMCLASSINFO ZBOUND_ClassInfo("ZBOUND", sizeof(ZBOUND), "ZSTDOBJ", ZBOUND::TypeID, 0, 0,
    ZGEOMAllocator<ZBOUND>::AllocOne);

ZBOUND::ZBOUND(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
}

ZBOUND::~ZBOUND()
{
}

void ZBOUND::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    block->NextBlock();
    m_pBaseGeom->SetControl(0, GeomCollision::Background | GeomCollision::Shot);
}

eGlobalTreeType ZBOUND::GetBoundTreeType()
{
    return GT_None;
}

void ZBOUND::Draw(ZRender*, ZCAMERA*, const float*, const float*)
{
}
