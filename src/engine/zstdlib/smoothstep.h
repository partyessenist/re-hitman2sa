#ifndef REH2_SMOOTHSTEP_H
#define REH2_SMOOTHSTEP_H

// Cubic interpolation on the unit interval. Callers supply the bounds.
static inline float SmoothStep(float t)
{
    return t * t * (3.0f - 2.0f * t);
}

#endif
