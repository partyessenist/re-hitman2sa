#ifndef REH2_ZCAMERA_INLINE_H
#define REH2_ZCAMERA_INLINE_H

#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

typedef float ClipPlaneBuffer[12 * 4];

// A named float object changes the separate positive and negative VC6 literals.
#define REH2_CLIP_AXIS_LIMIT (1.0f - REH2_MATH_EPSILON)

static inline void CopyClipPlane(float* dest, const float* source, unsigned int i)
{
    dest[0] = source[i * 4];
    dest[1] = source[i * 4 + 1];
    dest[2] = source[i * 4 + 2];
    dest[3] = source[i * 4 + 3];
}

// The callers adjust the fourth coefficient after reversing the unit normal.
static inline void NormalizeClipPlane(float* dest)
{
    vnorm(dest);
    vneg(dest);
}

static inline unsigned int GetDrawPlanes(CCLIPPLANES& clip, ClipPlaneBuffer& planes)
{
    ClipPlaneBuffer source;
    unsigned int count = clip.GetClipPlanes(source);
    float* dest = planes;
    for (unsigned int i = 0; i != count; ++i, dest += 4)
    {
        CopyClipPlane(dest, source, i);
        NormalizeClipPlane(dest);
        dest[3] = -dest[3];
    }
    return count;
}

#endif
