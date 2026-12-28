#ifndef REH2_SPRITEARRAY_INLINE_H
#define REH2_SPRITEARRAY_INLINE_H

#include "spritearray.h"
#include "engine/zstdlib/zmath_inline.h"

// Both overlay paths use the full texture with four opaque white corners.
inline void InitOverlayCorners(SSpriteArrayElementRaw* sprite)
{
    sprite->uv[0] = 0.0f;
    sprite->uv[1] = 0.0f;
    sprite->uv[2] = 1.0f;
    sprite->uv[3] = 0.0f;
    sprite->uv[4] = 1.0f;
    sprite->uv[5] = 1.0f;
    sprite->uv[6] = 0.0f;
    sprite->uv[7] = 1.0f;
    sprite->lColor[0] = ~0u;
    sprite->lColor[1] = ~0u;
    sprite->lColor[2] = ~0u;
    sprite->lColor[3] = ~0u;
}

// The light overlay reloads its radius for the second axis. Pass a
// simple sprite pointer and a side-effect-free scale expression.
#define REH2_INIT_OVERLAY_SPRITE(sprite, scale) \
    (vset((sprite)->p, 0.0f, 0.0f, 0.0f), \
     (sprite)->fScale[0] = (scale), \
     (sprite)->fScale[1] = (scale), \
     InitOverlayCorners(sprite))

#endif
