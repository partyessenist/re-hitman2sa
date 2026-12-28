#ifndef REH2_PACKED_GEOM_REF_H
#define REH2_PACKED_GEOM_REF_H

#include "engine/ref.h"

// Packed geometry references store byte offsets into the base geometry buffer.
namespace PackedGeomRef
{
    enum { Flag = 0x40000000, OffsetMask = 0x3fffffff };

    static inline REF FromOffset(unsigned int offset)
    {
        return Flag | offset;
    }
}

#endif
