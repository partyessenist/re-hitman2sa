#ifndef REH2_ZLINEOBJ_H
#define REH2_ZLINEOBJ_H

#include "engine/zwindows/zextcharobj.h"

class ZLINEOBJ : public ZExtCharObj
{
public:
    enum { TypeID = 0x200038 };

    ZLINEOBJ(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZLINEOBJ();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual bool SetText(const char*);
    virtual bool Wrap();
    virtual int GetCharWidth(char**);
    virtual int GetStringWidth(const char*, int);
    virtual void SetWidth(int);
    virtual float GetWidth() const { return (float)m_width; }
    virtual void CopyDataBlock(DBLK*);
    virtual void ClassInit();
    virtual void Clear();

    char* m_original;
    int m_width;
};

#endif
