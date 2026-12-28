#ifndef REH2_WINSYS_INLINE_H
#define REH2_WINSYS_INLINE_H

#include "engine/zwindows/winsys.h"
#include "engine/enginedata/scenegeom_inline.h"

static inline ZWINDOWS* SceneWindowSystem()
{
    return ReadSceneGeom<ZWINDOWS>("rWindows");
}

#endif
