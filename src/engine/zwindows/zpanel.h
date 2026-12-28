#ifndef REH2_ZPANEL_H
#define REH2_ZPANEL_H

#include "engine/zwindows/interface.h"

class ZPANEL : public ZWINGROUP
{
public:
    enum { TypeID = 0x100037 };

    ZPANEL(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual int ClassCommand(unsigned short, void*);
};

class ZFRAME : public ZWINOBJ
{
public:
    enum { TypeID = 0x200045 };

    ZFRAME(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void ClassInit();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load3();
    virtual void SetSize(int width, int height);

    void CreateGeometry();

    enum { PartCount = 9 };
    REF m_parts[PartCount];
    unsigned int m_tileSize;
    int m_width;
    int m_height;
};

#endif
