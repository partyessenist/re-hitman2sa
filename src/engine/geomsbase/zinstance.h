#ifndef REH2_ZINSTANCE_H
#define REH2_ZINSTANCE_H

#include "zgroup.h"

class ZTemplate : public ZGROUP
{
public:
    enum { TypeID = 0x1000e9 };
    ZTemplate(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZTemplate();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void ClassInit();
    virtual void ClassInit2();
};

class ZInstance : public ZGROUP
{
public:
    enum { TypeID = 0x1000ea };
    ZInstance(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZInstance();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void ClassInit();

    // DBLK geometry reference. The only nonzero example names a ZGROUP.
    REF m_group;
};

#endif
