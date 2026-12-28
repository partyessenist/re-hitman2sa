#ifndef REH2_ENEMYPATHFINDER_INLINE_H
#define REH2_ENEMYPATHFINDER_INLINE_H

#include "engine/enginedata/scenegeom_inline.h"
#include "engine/pathfinder/zpathfinder3.h"

// ZPathfinder3 publishes its geometry reference during construction.
static inline ZPathfinder3* EnemyPathFinder()
{
    return ReadSceneGeom<ZPathfinder3>("rEnemyPathFinder3");
}

#endif
