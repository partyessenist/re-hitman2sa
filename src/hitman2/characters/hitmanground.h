#ifndef REH2_HITMANGROUND_H
#define REH2_HITMANGROUND_H

#include "zhitman2.h"
#include "engine/enginedata/scenegeom_inline.h"

// Inferred from repeated scene lookups. Callers perform any null or type check.
inline ZHITMAN2* GetHitmanGround()
{
    return ReadSceneGeom<ZHITMAN2>("HitmanGround");
}

#endif
