#ifndef REH2_COLLISIONMATH_INLINE_H
#define REH2_COLLISIONMATH_INLINE_H

#include "engine/zstdlib/zmath.h"

// ZCollisionBox compares the signed integer representations of non-negative
// floats. Keep the rounded operands distinct from the particle x87 test.
static inline int SignedFloatBits(const float& value)
{
    return *reinterpret_cast<const int*>(&value);
}

static inline bool SmallerPositiveFloat(float value, float limit)
{
    return SignedFloatBits(value) < SignedFloatBits(limit);
}

static __forceinline bool Solve3x3SystemInline(float* matrix, float* value, float* result, bool compareBits)
{
    // Cramer's rule. Each numerator replaces one column with value.
    float det = (matrix[0] * matrix[4] * matrix[8] + matrix[1] * matrix[5] * matrix[6] + matrix[2] * matrix[3] * matrix[7]
                 - matrix[2] * matrix[4] * matrix[6] - matrix[1] * matrix[3] * matrix[8] - matrix[0] * matrix[5] * matrix[7]);
    if ((compareBits && SmallerPositiveFloat(det < 0.0f ? -det : det, 0.000001f)) ||
        (!compareBits && fast_fabs(det) < 0.000001f))
        return false;
    float scale = 1.0f / det;
    result[0] = (value[0] * matrix[4] * matrix[8] + value[1] * matrix[5] * matrix[6] + value[2] * matrix[3] * matrix[7]
                 - value[2] * matrix[4] * matrix[6] - value[1] * matrix[3] * matrix[8] - value[0] * matrix[5] * matrix[7]) * scale;
    result[1] = (matrix[0] * value[1] * matrix[8] + matrix[1] * value[2] * matrix[6] + matrix[2] * value[0] * matrix[7]
                 - matrix[2] * value[1] * matrix[6] - matrix[1] * value[0] * matrix[8] - matrix[0] * value[2] * matrix[7]) * scale;
    result[2] = (matrix[0] * matrix[4] * value[2] + matrix[1] * matrix[5] * value[0] + matrix[2] * matrix[3] * value[1]
                 - matrix[2] * matrix[4] * value[0] - matrix[1] * matrix[3] * value[2] - matrix[0] * matrix[5] * value[1]) * scale;
    return true;
}

static inline float RandomVectorLength(float* vector, char* file, int line)
{
    vset(vector, g_pSysInterface->FRand(file, line) - 0.5f,
                 g_pSysInterface->FRand(file, line) - 0.5f,
                 g_pSysInterface->FRand(file, line) - 0.5f);
    return vlen(vector);
}

// The particle and cloth copies compare the x87 result directly.
// ZCollisionBox compares the signed representations instead.
static inline void RandomUnitVectorInline(float* vector, char* file, int line, bool compareBits)
{
    float epsilon = 0.000001f;
    float length;
    do
    {
        length = RandomVectorLength(vector, file, line);
    } while (compareBits ? SignedFloatBits(length) < SignedFloatBits(epsilon) : length < 0.000001f);
    vscalar(vector, 1.0f / length);
}

// Both DistPointLineVar2 routines clamp the projection to the segment.
// Collision queries additionally identify the closest feature.
static inline unsigned int ClosestLineNormal(const float* point, const float* start, const float* end,
    float& fraction, float* normal, bool compareBits, unsigned int startFlag = 0, unsigned int endFlag = 0,
    unsigned int edgeFlag = 0)
{
    unsigned int result;
    float delta[3], direction[3], closest[3];
    vsub(delta, point, start);
    vsub(direction, end, start);
    float length2 = direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2];
    fraction = delta[0] * direction[0] + delta[1] * direction[1] + delta[2] * direction[2];

    if (compareBits ? SignedFloatBits(fraction) < 0 : fraction < 0.0f)
    {
        fraction = 0.0f;
        vsub(normal, point, start);
        result = startFlag;
    }
    else if (compareBits ? SignedFloatBits(fraction) > SignedFloatBits(length2) : fraction > length2)
    {
        fraction = 1.0f;
        vsub(normal, point, end);
        result = endFlag;
    }
    else
    {
        fraction /= length2;
        vaddscalar(closest, start, direction, fraction);
        vsub(normal, point, closest);
        result = edgeFlag;
    }
    return result;
}

// Both sphere queries apply reciprocal sizes in reverse axis order
// before testing strip triangles with PolySphColl.
static inline void MakeSphereTransform(float* transform, const float* matrix, const float* size)
{
    vscalar(transform + 6, matrix + 6, 1.0f / size[0]);
    vscalar(transform + 3, matrix + 3, 1.0f / size[1]);
    vscalar(transform, matrix, 1.0f / size[2]);
}

#endif
