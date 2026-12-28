#ifndef REH2_ITEMGROUPS_INLINE_H
#define REH2_ITEMGROUPS_INLINE_H

#include "engine/geomsbase/zgroup.h"
#include "engine/enginedata/scenegeom_inline.h"

// Both scene keys are geometry references. Some cutscenes and briefings
// supply the keys with zero values, so leave fallback policy to the caller.
static inline ZGROUP* WeaponsGroup()
{
    return ReadSceneGeom<ZGROUP>("WeaponsGroup");
}

static inline ZGROUP* ItemsGroup()
{
    return ReadSceneGeom<ZGROUP>("ItemsGroup");
}

#endif
