#ifndef REH2_ZBASEGEOM_COPY_H
#define REH2_ZBASEGEOM_COPY_H

#include "zbasegeom.h"

inline void ZBaseGeom::CopyGeometry(const ZBaseGeom* source)
{
    SetPrim(source->m_lPrim);
}

#endif
