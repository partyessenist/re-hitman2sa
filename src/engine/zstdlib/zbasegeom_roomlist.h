#ifndef REH2_ZBASEGEOM_ROOMLIST_H
#define REH2_ZBASEGEOM_ROOMLIST_H

#include "zbasegeom.h"

inline void SBaseGeomRoomList::Init()
{
    m_cNrRooms = 0;
    m_pMainRoom = 0;
}

inline bool SBaseGeomRoomList::Exists(ZROOM* pRoom)
{
    for (unsigned int a = 0; a != m_cNrRooms; ++a)
        if (m_pRooms[a] == pRoom)
            return true;
    return false;
}

#endif
