#ifndef REH2_ZBOUND_H
#define REH2_ZBOUND_H

#include "zstdobj.h"

class ZBOUND : public ZSTDOBJ
{
public:
    enum { TypeID = 0x20001c };
    ZBOUND(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZBOUND();
    virtual void CopyDataBlock(DBLK* block);
    virtual eGlobalTreeType GetBoundTreeType();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
};

#endif
