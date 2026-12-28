#ifndef REH2_ZBASEGEOM_INLINE_H
#define REH2_ZBASEGEOM_INLINE_H

#include "zbasegeom.h"
#include "engine/geomsbase/zstdobj.h"

inline unsigned int ZBaseGeom::GetType() const
{
    return m_pExtraGeom ? m_pExtraGeom->m_classInfo->Type() : ZSTDOBJ::TypeID;
}

static inline bool HasEventList(const ZBaseGeom* geom)
{
    return geom->GetGeom() && geom->GetGeom()->m_events &&
        geom->GetGeom()->m_events->m_events;
}

#endif
