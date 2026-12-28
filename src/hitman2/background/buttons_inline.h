#ifndef REH2_BUTTONS_INLINE_H
#define REH2_BUTTONS_INLINE_H

#include "engine/geomsbase/zgroup.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath_inline.h"

static inline void PlayButtonSound(ZGEOM* const& geom, const unsigned int& wave)
{
    float point[3];
    vcpy(point, geom->m_pBaseGeom->Cen());
    vmtmul(point, geom->m_pBaseGeom->Mat());
    vadd(point, geom->m_pBaseGeom->Pos());
    static_cast<ZGROUP*>(geom->Parent())->AddSound3d(geom->m_pBaseGeom->Mat(), point, wave, 0, 0, 0);
}

#endif
