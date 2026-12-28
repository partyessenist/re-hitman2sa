#ifndef REH2_WINDOW_POSITION_INLINE_H
#define REH2_WINDOW_POSITION_INLINE_H

#include "engine/zwindows/zwindow.h"
#include "engine/zstdlib/zmath_inline.h"

static inline void SetMenuPosition(ZWINGROUP* window, float x, float y, float z)
{
    float position[3];
    vset(position, x, y, z);
    window->SetPos(position);
}

#endif
