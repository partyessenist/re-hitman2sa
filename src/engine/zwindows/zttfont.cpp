#include "engine/zwindows/zttfont.h"
#include "engine/system/uprintf.h"
#include "engine/zwindows/zwindowspack.h"
#include "engine/zstdlib/dblk.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/zstdlib/rotate.h"
#include <stdlib.h>

__declspec(dllexport) ZGEOMCLASSINFO ZTTFONT_ClassInfo("ZTTFONT", sizeof(ZTTFONT), "ZFONT", 0x20003a, 0, 0,
    ZGEOMAllocator<ZTTFONT>::AllocOne);

ZTTFONT::ZTTFONT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZFONT(info, name, base)
{
}

void ZTTFONT::CopyDataBlock(DBLK* block)
{
    ZFONT::CopyDataBlock(block);
    block->Next();
    unsigned int handle;
    block->Get(&handle, 1);
    SetDataHandle(handle);
    block->NextBlock();
}

// The relative offsets follow a count. Windows always uses the first.
struct SFontVariants
{
    unsigned int count;
    unsigned int offsets[1];

    SFontHeader* First()
    {
        return reinterpret_cast<SFontHeader*>(reinterpret_cast<char*>(this) + offsets[0]);
    }
};

void ZTTFONT::SetDataHandle(unsigned int handle)
{
    m_handle = handle;
    SFontVariants* variants = (SFontVariants*)g_pSysInterface->m_renderer->m_frame->GetPrimData(handle);
    // Windows takes the first offset. PS2 searches the variants for a matching scale.
    m_header = 0;
    m_header = variants->First();
    m_glyphs = (SCharInfo*)(m_header + 1);
    m_pairs = (SKerningPair*)(m_glyphs + m_header->glyphCount);
}

static inline const SCharInfo* FindChar(const ZTTFONT* font, const unsigned int& code)
{
    return static_cast<const SCharInfo*>(bsearch(&code, font->m_glyphs, font->m_header->glyphCount,
        sizeof(SCharInfo), SimpleUInt32Compare));
}

const SCharInfo* ZTTFONT::GetCharInfo(unsigned int code) const
{
    const SCharInfo* glyph = FindChar(this, code);
    if (!glyph)
    {
        REH2_UPRINTF_ONCE("ZTTFONT %s does not contain character %c (%d)",
            (char*)CalcTotalName(true), code, code);
        code = ' ';
        glyph = FindChar(this, code);
        if (!glyph)
            return m_glyphs;
    }
    return glyph;
}

#pragma inline_depth(0)
int ZTTFONT::GetKerning(unsigned int left, unsigned int right)
{
    unsigned int key = RotateLeft(left, 16) ^ right;
    const SKerningPair* pair = (const SKerningPair*)bsearch(&key, m_pairs,
        m_header->pairCount, sizeof(SKerningPair), SimpleUInt32Compare);
    return pair ? pair->amount : 0;
}
#pragma inline_depth()

int ZTTFONT::GetMaxHeight()
{
    return m_header->maxHeight;
}

bool ZTTFONT::ContainsChar(unsigned int code) const
{
    return GetCharInfo(code) ? true : false;
}

void ZTTFONT::ClassInit()
{
    ZWINOBJ::ClassInit();
    Hide(true);
}

void ZTTFONT::Load2()
{
    Hide(true);
}

bool ZTTFONT::Save(ZSaveGame* save)
{
    if (!ZWINOBJ::Save(save))
        return false;
    *save << m_handle;
    return true;
}

bool ZTTFONT::Load(ZLoadGame* load)
{
    if (!ZWINOBJ::Load(load))
        return false;
    unsigned int handle;
    *load >> handle;
    SetDataHandle(handle);
    return true;
}
