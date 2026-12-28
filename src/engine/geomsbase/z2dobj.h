#ifndef REH2_Z2DOBJ_H
#define REH2_Z2DOBJ_H

#include "zstdobj.h"

#pragma pack(push, 1)
class Z2DOBJ : public ZSTDOBJ
{
public:
    enum { TypeID = 0x20000b };

    Z2DOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~Z2DOBJ();
    virtual void CalcCenSize();
    virtual void Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position);
    virtual void OwnerDraw(ZBaseGeom* owner, unsigned int id, ZRender* render, ZCAMERA* camera,
        const float* matrix, const float* position, const void* data);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);

private:
    // Inferred from Draw and OwnerDraw. True uses the identity
    // matrix regardless of the incoming up vector.
    bool m_fixedAxes;
};
#pragma pack(pop)

#endif
