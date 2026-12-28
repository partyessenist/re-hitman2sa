#include "engine/zwindows/zlineobj.h"
#include "engine/zwindows/winsys_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/dblk.h"
#include <string.h>

// The registration names ZCHAROBJ even though the destructor chain includes ZExtCharObj.
__declspec(dllexport) ZGEOMCLASSINFO ZLINEOBJ_ClassInfo("ZLINEOBJ", sizeof(ZLINEOBJ), "ZCHAROBJ", ZLINEOBJ::TypeID, 0, 0,
    ZGEOMAllocator<ZLINEOBJ>::AllocOne);

ZLINEOBJ::ZLINEOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZExtCharObj(info, name, base)
{
    m_original = 0;
    m_width = 0;
}

ZLINEOBJ::~ZLINEOBJ()
{
    if (m_original)
        delete[] m_original;
}

bool ZLINEOBJ::Save(ZSaveGame* save)
{
    char* wrapped = m_text;
    m_text = m_original;
    *save << m_width;
    if (!ZCHAROBJ::Save(save))
    {
        m_text = wrapped;
        return false;
    }
    m_text = wrapped;
    if (m_original)
        *save << m_original;
    else
        *save << "";
    return true;
}

bool ZLINEOBJ::Load(ZLoadGame* load)
{
    *load >> m_width;
    bool ok = ZCHAROBJ::Load(load);
    if (ok)
        *load >> &m_original;
    if (!*m_original)
    {
        delete[] m_original;
        m_original = 0;
    }
    return ok;
}

bool ZLINEOBJ::SetText(const char* text)
{
    if (m_original)
        delete[] m_original;
    m_original = new char[strlen(text) + 1];
    strcpy(m_original, text);
    return Wrap();
}

void ZLINEOBJ::SetWidth(int width)
{
    m_width = width;
    if (m_original)
        Wrap();
}

bool ZLINEOBJ::Wrap()
{
    if (!m_width || !m_original)
        return ZCHAROBJ::SetText("");

    char* line = m_original;
    MYSTR output;
    ZWINDOWS* system = SceneWindowSystem();
    float scale = system->m_widthScale;
    int width = (int)(m_width * scale);
    while (line && strlen(line))
    {
        int remaining = width;
        char* cursor = line;
        // The original scan assumes a nonnegative scaled width.
        char* end;
        while (remaining >= 0)
        {
            end = cursor;
            if (!*cursor)
                break;
            if (*cursor == '\n' || *cursor == '\r')
            {
                ++cursor;
                break;
            }
            remaining -= GetCharWidth(&cursor);
        }
        int count = end - line;
        if (count <= 0 && line[count] != '\n' && line[count] != '\r')
            return false;
        if (GetStringWidth(line, count + 1) > width)
        {
            int back = 0;
            while (back <= 25 && back < count && line[count - back] && line[count - back] != '\n' &&
                   line[count - back] != '\t' && line[count - back] != ' ')
                ++back;
            if (back <= 25 && back < count)
                count -= back;
        }
        char* fragment = new char[count + 1];
        memcpy(fragment, line, count);
        fragment[count] = 0;
        output += fragment;
        delete[] fragment;
        if (line[count] == '\n' || line[count] == '\r' || line[count] == '\t' || line[count] == ' ')
        {
            output += "\n";
            if (line[count + 1] == '\n')
                line += count + 2;
            else
                line += count + 1;
        }
        else
            line += count;
    }
    return ZCHAROBJ::SetText(output);
}

int ZLINEOBJ::GetCharWidth(char** cursor)
{
    ZFONT* font = m_font;
    return font->GetCharInfo(GetNextUTC4Char(cursor))->advance;
}

int ZLINEOBJ::GetStringWidth(const char* text, int count)
{
    char* cursor = (char*)text;
    int width = 0;
    while (*cursor && count--)
        width += GetCharWidth(&cursor);
    return width;
}

void ZLINEOBJ::CopyDataBlock(DBLK* block)
{
    ZCHAROBJ::CopyDataBlock(block);
    block->Get(&m_width, 1);
    block->NextBlock();
}

void ZLINEOBJ::ClassInit()
{
    ZCHAROBJ::ClassInit();
}

void ZLINEOBJ::Clear()
{
    ZCHAROBJ::Clear();
    if (m_original)
    {
        delete[] m_original;
        m_original = 0;
    }
}
