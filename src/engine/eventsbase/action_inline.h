#ifndef REH2_ACTION_INLINE_H
#define REH2_ACTION_INLINE_H

static inline void ClampActionPoint(float (&point)[3], const float (&size)[3])
{
    if (fast_fabs(point[0]) > size[0])
        point[0] = point[0] < 0.0f ? -size[0] : size[0];
    if (fast_fabs(point[1]) > size[1])
        point[1] = point[1] < 0.0f ? -size[1] : size[1];
    if (fast_fabs(point[2]) > size[2])
        point[2] = point[2] < 0.0f ? -size[2] : size[2];
}

#endif
