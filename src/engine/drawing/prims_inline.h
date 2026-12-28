#ifndef REH2_PRIMS_INLINE_H
#define REH2_PRIMS_INLINE_H

#include "zprimcontrolbase.h"
#include "engine/system/module_debug.h"

// Bounds live on a group head. The draw order plane test accesses
// the header directly. The center and size queries first check its handle.
inline void SPrimStrips::CheckBoundsHeader() const
{
    if (!lTempHeader)
        ModuleDebugBreak();
}

inline SPrimHeaderStrip* SPrimStrips::Bounds(unsigned char* base) const
{
    return reinterpret_cast<SPrimHeaderStrip*>(base + lTempHeader);
}

inline SPrimHeaderStrip* SPrimStrips::Bounds(const ZPrimControlBase* frame) const
{
    return static_cast<SPrimHeaderStrip*>(frame->GetPrimData(lTempHeader));
}

#endif
