#ifndef REH2_ZTTFONT_H
#define REH2_ZTTFONT_H

#include "engine/zwindows/interface.h"

// Provisional record names. The PS2 selection loop reads the scale at +4.
struct SFontHeader
{
    unsigned int fontSize;
    float scale;
    unsigned int glyphCount;
    int maxHeight;
    unsigned int pairCount, textureCount;
};

struct SKerningPair
{
    unsigned int key;
    int amount;
};

class ZTTFONT : public ZFONT
{
public:
    ZTTFONT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void CopyDataBlock(DBLK*);
    void SetDataHandle(unsigned int handle);
    virtual unsigned int GetNumTextures() { return m_header->textureCount; }
    virtual const SCharInfo* GetCharInfo(unsigned int code) const;
    virtual int GetKerning(unsigned int left, unsigned int right);
    virtual int GetMaxHeight();
    virtual bool ContainsChar(unsigned int code) const;
    virtual void ClassInit();
    virtual void Load2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    unsigned int m_handle;
    SFontHeader* m_header;
    SCharInfo* m_glyphs;
    SKerningPair* m_pairs;
};

#endif
