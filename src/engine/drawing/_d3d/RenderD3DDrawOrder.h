#ifndef REH2_RENDER_D3D_DRAW_ORDER_H
#define REH2_RENDER_D3D_DRAW_ORDER_H

#include "engine/drawing/renderbase.h"
#include "engine/zstdlib/zbasegeom.h"

// The two sorting paths and the one-bucket shadow list prepend entries.
// Keep shadow masks with the caller. A separate inline call here makes
// VC6 stop inlining vlen in AddShadow.
#define REH2_PUSH_BUCKET(group, bucket, entry, submission, record)   \
    do {                                                             \
        (entry)->pNext = (group)->pDrawOrderEntry[bucket];           \
        (group)->pDrawOrderEntry[bucket] = (entry);                  \
        (entry)->m_pPrims = (record);                                \
        (entry)->pData = (submission);                               \
    } while (0)

// A fix can change the dirty bit. Check it after processing detachments.
static inline void CheckDrawLights(ZBaseGeom* geom)
{
    if (geom->m_lPotentialLightListChange)
        geom->FixLightList();
    if (geom->Control() & BaseGeomControl::LightListDirty)
        geom->UpdateLightListForGeom();
}

#endif
