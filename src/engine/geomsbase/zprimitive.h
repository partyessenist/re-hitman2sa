#ifndef REH2_ZPRIMITIVE_H
#define REH2_ZPRIMITIVE_H

#include "zstdobj.h"

class ZBoxPrimitive : public ZSTDOBJ
{
public:
    enum { TypeID = 0x2000e1 };
    ZBoxPrimitive(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void CalcCenSize();
    virtual bool CheckPointInside(const float* point, float margin) const;
    virtual bool CheckBoxInside(const float* matrix, const float* center, const float* size);
    virtual void Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position);
    virtual void CopyData(const ZGEOM* source);
    virtual void CopyDataBlock(DBLK* block);

    float m_size[3];
};

#endif
