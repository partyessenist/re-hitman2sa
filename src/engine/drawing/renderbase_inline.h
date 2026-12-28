#ifndef REH2_RENDERBASE_INLINE_H
#define REH2_RENDERBASE_INLINE_H

#include "renderbase.h"
#include "engine/zstdlib/zbasegeom.h"

inline bool ZRender::BackupBufferExists()
{
    return false;
}

// Notification can assign a draw ID. Read both IDs after that call.
inline void SDrawOrderEntryData::SetDrawIds(const ZBaseGeom* geom)
{
    lDrawId = geom->DrawId();
    uListID = geom->ListId();
}

#endif
