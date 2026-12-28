#ifndef REH2_ZGEOMFRIEND_H
#define REH2_ZGEOMFRIEND_H

#include "zgeom.h"

// SLUS stores a name pointer and uint32 in this order. The Windows
// declaration follows the const qualification of ZGEOM::m_name.
struct ZGeomFriend
{
    ZGeomFriend(ZGEOM* geom)
        : m_pName(geom->m_name), m_lType(geom->m_classInfo->Type()) {}

    const char* m_pName;
    unsigned int m_lType;
};

#endif
