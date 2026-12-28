#ifndef REH2_ZTEXTUREWINTEL_H
#define REH2_ZTEXTUREWINTEL_H

#include "engine/texbase.h"

// Both Windows backends index 0x40-byte records. The frame list
// follows the shared ZTextureBase fields. Names are provisional.
#pragma pack(push, 1)
struct ZTextureWintel : public ZTextureBase
{
    unsigned int* frames;

    // The bucket paths expand the fixed-point operations differently.
    const float& RawOffset(int axis) const { return m_fOffset[axis]; }
    const float& MoveSpeed(int axis) const { return m_fMoveSpeed[axis]; }
};

class ZTextureManagerWintel
{
public:
    ZTextureManagerWintel();
    virtual ~ZTextureManagerWintel();
    virtual ZTextureWintel* GetRecord(unsigned int index, unsigned int frame) = 0;
};
#pragma pack(pop)

#endif
