#include "engine/zwindows/zwinpic.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/spritearray.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/dblk.h"

__declspec(dllexport) ZGEOMCLASSINFO ZWINPIC_ClassInfo("ZWINPIC", sizeof(ZWINPIC), "ZWINOBJ", ZWINPIC::TypeID, 0, 0,
    ZGEOMAllocator<ZWINPIC>::AllocOne);

ZWINPIC::ZWINPIC(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWINOBJ(info, name, base)
{
}

void ZWINPIC::CopyDataBlock(DBLK* block)
{
    ZWINOBJ::CopyDataBlock(block);
    unsigned int handle = 0;
    block->Get(&handle, 1);
    // The prim stores two counted arrays, with handles preceding the sprite groups.
    unsigned int* data = static_cast<unsigned int*>(
        g_pSysInterface->m_renderer->m_frame->GetPrimData(handle));
    m_spriteCount = *data++;
    m_sprites = reinterpret_cast<SSpriteArrayElementUV*>(data);
    data = reinterpret_cast<unsigned int*>(m_sprites + m_spriteCount);
    m_shared = true;
    m_arrayCount = *data++;
    m_handles = data;
    m_arrays = reinterpret_cast<SSpriteArray*>(m_handles + m_arrayCount);
    ConvertIndicesToPtrs();
    RecalcMaxMin();
    SetDrawing();
    m_positionChanged = true;
    block->NextBlock();
}

void ZWINPIC::ConvertIndicesToPtrs()
{
    for (unsigned int i = 0; i < m_arrayCount; ++i)
    {
        unsigned int index = reinterpret_cast<unsigned int>(m_arrays[i].pSpritesUV);
        m_arrays[i].pSpritesUV = m_sprites + index;
    }
}

void ZWINPIC::SaveGeometry(ZSaveGame* save)
{
    *save << m_spriteCount;
    *save << m_arrayCount;
    save->AddSafePointer(m_sprites);
    save->AddSafePointer(m_handles);
    save->AddSafePointer(m_arrays);
}

void ZWINPIC::LoadGeometry(ZLoadGame* load)
{
    *load >> m_spriteCount;
    *load >> m_arrayCount;
    m_sprites = static_cast<SSpriteArrayElementUV*>(load->GetSafePointer());
    m_handles = static_cast<unsigned int*>(load->GetSafePointer());
    m_arrays = static_cast<SSpriteArray*>(load->GetSafePointer());
    // Force SetColor to refresh the sprites even when the cached RGB value is unchanged.
    unsigned int color = m_color;
    m_color ^= 1;
    SetColor(color);
    SetDrawMode(m_drawMode, m_alpha);
    m_positionChanged = true;
}
