#ifndef REH2_ZGEOM_INLINE_H
#define REH2_ZGEOM_INLINE_H

#include "zgeom.h"
#include <string.h>

static inline const char* objectName(const ZGEOM* geom)
{
    return geom->m_name ? geom->m_name : "<NONAME>";
}

static inline bool actorNameMatches(ZGEOM* geom, const char* name)
{
    return geom && !stricmp(objectName(geom->Parent()), name);
}

#endif
