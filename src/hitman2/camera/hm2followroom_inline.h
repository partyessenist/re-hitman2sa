#ifndef REH2_HM2FOLLOWROOM_INLINE_H
#define REH2_HM2FOLLOWROOM_INLINE_H

#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/zbasegeom.h"

static inline void FollowRoom(ZGEOM* follow, ZROOM*& room)
{
    ZGEOM* parent = follow->Parent();
    if (parent->m_pBaseGeom)
    {
        SBaseGeomRoomList* rooms = parent->m_pBaseGeom->GetRoomList();
        if (rooms && rooms->Count())
            room = rooms->GetRoomNr(0);
    }
}

#endif
