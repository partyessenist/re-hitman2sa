#include "engine/zwindows/interface.h"
#include "engine/zstdlib/dblk.h"

ZFONT::ZFONT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWINOBJ(info, name, base)
{
}

void ZFONT::CopyDataBlock(DBLK* block)
{
    ZWINOBJ::CopyDataBlock(block);
    block->NextBlock();
}
