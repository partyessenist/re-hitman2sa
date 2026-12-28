#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/dynamics/particle.h"
#include "engine/dynamics/ragdollparticle.h"
#include "engine/dynamics/triangle_inline.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/randomvector_inline.h"
#include "engine/zstdlib/collisionmath_inline.h"
#include "engine/system/module_debug.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/consolecommand.h"
#include <math.h>
#include <string.h>

struct SSauColi
{
    float normal[3];
    float fraction;
    float depth;
};

// File and line arguments are present in both Windows and PS2 random calls.
#define REH2_SOURCE_FILE "Z:\\code\\engine\\dynamics\\particle3.cpp"

float ConstrainedParticleSystem::s_fGravity = 1500.0f;
int ConstrainedParticleSystem::s_CmdRefCnt;
CConsoleCommandVar* ConstrainedParticleSystem::s_pGravityCmd;
CConsoleCommandVar* ConstrainedParticleSystem::s_pBonesOnCmd;
float ConstrainedParticleSystem::s_fBonesOn;

int g_lSausageA[15] =
{
    RagdollParticle::RightWaist, RagdollParticle::RightWaist, RagdollParticle::LeftWaist,
    RagdollParticle::RightHip, RagdollParticle::LeftHip, RagdollParticle::RightKnee,
    RagdollParticle::LeftKnee, RagdollParticle::RightWaist, RagdollParticle::LeftWaist,
    RagdollParticle::LeftShoulder, RagdollParticle::RightShoulder, RagdollParticle::RightShoulder,
    RagdollParticle::LeftShoulder, RagdollParticle::RightElbow, RagdollParticle::LeftElbow
};
int g_lSausageB[15] =
{
    RagdollParticle::LeftWaist, RagdollParticle::RightHip, RagdollParticle::LeftHip,
    RagdollParticle::RightKnee, RagdollParticle::LeftKnee, RagdollParticle::RightAnkle,
    RagdollParticle::LeftAnkle, RagdollParticle::RightShoulder, RagdollParticle::LeftShoulder,
    RagdollParticle::Neck, RagdollParticle::Neck, RagdollParticle::RightElbow,
    RagdollParticle::LeftElbow, RagdollParticle::RightWrist, RagdollParticle::LeftWrist
};
float g_lSausageRadius[15] = {15, 15, 15, 10, 10, 10, 10, 10, 10, 10, 10, 7, 7, 6, 6};
// SLUS supplies these names and the access to fBodySoundTimeOut.
// Their positions and unused Windows types remain inferred.
float fLastWaterSoundTime;
float fWaterSoundTimeOut;
float fLastBodySoundTime;
float fBodySoundTimeOut;
bool bTransformsInited;
int LinkParticle;
// PS2 symbols t, alphax and alphay supply one transform and two limits per joint.
float t[8][9];
float alphax[8], alphay[8];
// SLUS also uses this clock in PlayBodySound. Windows retains the initializer.
TIMETYPE fBodySoundInitTime;
SSauColi g_sSauColi;

bool __fastcall Solve3x3System(float* matrix, float* value, float* result)
{
    return Solve3x3SystemInline(matrix, value, result, false);
}

// PS2 passes line 120 for these three calls. Windows passes 862.
void __fastcall RandomUnitVector(float* vector)
{
    RandomUnitVectorInline(vector, REH2_SOURCE_FILE, 862, false);
}

static inline bool ParticleNormal(float* normal, float squared, float& distance)
{
    distance = fast_sqr(squared);
    if (distance > 0.000001f)
        vscalar(normal, 1.0f / distance);
    else
        RandomUnitVector(normal);
    return true;
}

bool __fastcall DistPointLineVar2(const float* point, const float* start, const float* end,
    float& fraction, float& radius, float& distance, float* normal)
{
    ClosestLineNormal(point, start, end, fraction, normal, false);
    float squared = vlen2(normal);
    if (squared > radius * radius)
        return false;
    return ParticleNormal(normal, squared, distance);
}

bool __fastcall DistPointLineVar(const float* point, const float* start, const float* end,
    float& fraction, float& radius, float& distance, float* normal)
{
    float delta[3], direction[3], closest[3];
    vsub(delta, point, start);
    vsub(direction, end, start);
    float length2 = vdot(direction, direction);
    fraction = vdot(delta, direction);
    if (fraction < 0.0f || fraction > length2)
        return false;
    fraction /= length2;
    vaddscalar(closest, start, direction, fraction);
    // This variant reverses the normal relative to DistPointLineVar2.
    vsub(normal, closest, point);
    float squared = vlen2(normal);
    if (squared > radius * radius)
        return false;
    return ParticleNormal(normal, squared, distance);
}

bool __fastcall DistLineLineVar(const float* a, const float* b, const float* c, const float* d,
    float& first, float& second, float& radius, float& distance, float* normal)
{
    float radius2 = radius * radius;
    float offset[3], directionA[3], directionB[3];
    vsub(offset, a, c);
    vsub(directionA, b, a);
    vsub(directionB, c, d);
    float projection = vdot(offset, directionA);
    float crossTerm = vdot(directionA, directionB);
    float length2 = vdot(directionA, directionA);
    float determinant = vdot(directionB, directionB) * length2 - crossTerm * crossTerm;
    if (fast_fabs(determinant) < 0.000001f)
        return false;
    second = (crossTerm * projection - vdot(offset, directionB) * length2) / determinant;
    if (fast_fabs(length2) < 0.000001f)
        return false;
    first = -(second * crossTerm + projection) / length2;
    if (first < 0.0f || first > 1.0f)
        return false;
    if (second < 0.0f)
    {
        second = 0.0f;
        return DistPointLineVar(c, a, b, first, radius, distance, normal);
    }
    if (second > 1.0f)
    {
        second = 1.0f;
        return DistPointLineVar(d, a, b, first, radius, distance, normal);
    }
    float p[3], q[3];
    vaddscalar(p, a, directionA, first);
    vaddscalar(q, c, directionB, -second);
    vsub(normal, p, q);
    float squared = vlen2(normal);
    if (squared > radius2)
        return false;
    return ParticleNormal(normal, squared, distance);
}

static inline void ClipInterval(bool outside, float distance, float slope,
    float& nearTime, float& farTime, float& time)
{
    time = -(distance / slope);
    if (outside)
        nearTime = nearTime > time ? nearTime : time;
    else
        farTime = farTime < time ? farTime : time;
}

static inline void ClipEdgeInterval(bool outsideA, bool outsideB, float distance, const float* projected,
    float& nearTime, float& farTime, float& fraction)
{
    if (outsideA ^ outsideB)
    {
        float slope = projected[1] - projected[0];
        if (fast_fabs(slope) > 0.0001f)
            ClipInterval(outsideA, distance, slope, nearTime, farTime, fraction);
    }
}

static inline bool InTriangle(const float* coords)
{
    return coords[1] >= 0.0f && coords[1] < 1.0f && coords[2] >= 0.0f &&
        coords[1] + coords[2] >= 0.0f && coords[1] + coords[2] < 1.0f;
}

static inline void UpdateCylinderCap(float distance, const float* basis,
    float radius, float fraction, SSauColi* collision, bool& hit, float& closest)
{
    if (distance >= 0.0f && distance <= (fraction ? closest : radius))
    {
        collision->fraction = fraction;
        vscalar(collision->normal, basis, -1.0f);
        collision->depth = radius - distance;
        hit = true;
        closest = distance;
    }
    if (distance < 0.0f && -closest <= distance)
    {
        collision->fraction = fraction;
        collision->depth = radius + distance;
        vcpy(collision->normal, basis);
        closest = -distance;
        hit = true;
    }
}

bool __fastcall CollideSolidCappedCylinderAndTriangle(const float* start, const float* end, float radius,
    SSauColi* collision, const SFastBoxColiTri* tri)
{
    // Clip the segment against the two face planes and the three expanded edge planes.
    // The projected pair also occupies adjacent stack words on PS2.
    float projected[2];
    projected[0] = start[0] * tri->m_vTriNorm[0] + start[1] * tri->m_vTriNorm[1] + start[2] * tri->m_vTriNorm[2];
    float b = end[0] * tri->m_vTriNorm[0] + end[1] * tri->m_vTriNorm[1] + end[2] * tri->m_vTriNorm[2];
    projected[1] = b;
    float plane = tri->m_avVerts[0][0] * tri->m_vTriNorm[0]
                + tri->m_avVerts[0][1] * tri->m_vTriNorm[1]
                + tri->m_avVerts[0][2] * tri->m_vTriNorm[2];
    float distance = projected[0] - (plane + radius);
    bool aboveA = distance > 0.0f;
    bool aboveB = projected[1] - (plane + radius) > 0.0f;
    if (aboveA && aboveB)
        return false;
    float lower = projected[0] - (plane - radius);
    bool belowA = lower < 0.0f;
    bool belowB = projected[1] - (plane - radius) < 0.0f;
    if (belowA && belowB)
        return false;
    float fraction;
    float nearTime = 0.0f, farTime = 1.0f;
    float slope = projected[1] - projected[0];
    bool crosses = fast_fabs(slope) > 0.0001f;
    if ((aboveA ^ aboveB) && crosses)
        ClipInterval(aboveA, distance, slope, nearTime, farTime, fraction);
    if ((belowA ^ belowB) && crosses)
        ClipInterval(belowA, lower, slope, nearTime, farTime, fraction);

    {
        // Keep the paired products explicit. VC6 otherwise reassociates the x87 sums.
        float startZ = start[2] * tri->m_avEdgePerps[1][2];
        projected[0] = (float)(start[0] * tri->m_avEdgePerps[1][0] + startZ) + start[1] * tri->m_avEdgePerps[1][1];
        float b = vdot(end, tri->m_avEdgePerps[1]);
        projected[1] = b;
        const float* edgeNormal = tri->m_avEdgePerps[1];
        float limit = vdot(tri->m_avVerts[0], edgeNormal) + radius;
        distance = projected[0] - limit;
        bool outsideA = distance > 0.0f;
        float distanceB = projected[1] - limit;
        bool outsideB = distanceB > 0.0f;
        if (outsideA && outsideB)
            return false;
        ClipEdgeInterval(outsideA, outsideB, distance, projected, nearTime, farTime, fraction);
        if (nearTime > farTime)
            return false;
    }
    {
        float startX = start[0] * tri->m_avEdgePerps[2][0];
        projected[0] = (float)(startX + start[2] * tri->m_avEdgePerps[2][2]) + start[1] * tri->m_avEdgePerps[2][1];
        float b = vdot(end, tri->m_avEdgePerps[2]);
        projected[1] = b;
        float limit = vdot(tri->m_avVerts[0], tri->m_avEdgePerps[2]) + radius;
        distance = projected[0] - limit;
        float distanceB = projected[1] - limit;
        bool outsideA = distance > 0.0f;
        bool outsideB = distanceB > 0.0f;
        if (outsideA && outsideB)
            return false;
        ClipEdgeInterval(outsideA, outsideB, distance, projected, nearTime, farTime, fraction);
        if (nearTime > farTime)
            return false;
    }
    {
        {
            float ny = tri->m_avEdgePerps[0][1];
            float nz = tri->m_avEdgePerps[0][2];
            float a = (float)(ny * start[1] + nz * start[2]) + tri->m_avEdgePerps[0][0] * start[0];
            projected[0] = a;
        }
        {
            float nx = tri->m_avEdgePerps[0][0];
            float ny = tri->m_avEdgePerps[0][1];
            float b = (float)(nx * end[0] + tri->m_avEdgePerps[0][2] * end[2]) + ny * end[1];
            projected[1] = b;
        }
        const float* vertex = tri->m_avVerts[1];
        float x = vertex[0] * tri->m_avEdgePerps[0][0];
        float y = vertex[1] * tri->m_avEdgePerps[0][1];
        float z = vertex[2] * tri->m_avEdgePerps[0][2];
        float limit = x + y + z + radius;
        distance = projected[0] - limit;
        float distanceB = projected[1] - limit;
        bool outsideA = distance > 0.0f;
        bool outsideB = distanceB > 0.0f;
        if (outsideA && outsideB)
            return false;
        ClipEdgeInterval(outsideA, outsideB, distance, projected, nearTime, farTime, fraction);
        if (nearTime > farTime)
            return false;
    }

    // Check an intersection with the triangle before testing the end caps.
    float normal[3];
    float basis[9], offset[3];
    vsub(basis, end, start);
    vsub(basis + 3, tri->m_avVerts[1], tri->m_avVerts[0]);
    vsub(basis + 6, tri->m_avVerts[2], tri->m_avVerts[0]);
    vsub(offset, start, tri->m_avVerts[0]);
    float solution[3];
    if (Solve3x3SystemInline(basis, offset, solution, false))
    {
        fraction = -solution[0];
        if (InTriangle(solution) && fraction >= 0.0f && fraction <= 1.0f)
        {
            float faceNormal[3];
            vcross(faceNormal, basis + 6, basis + 3);
            vnorm(faceNormal);
            collision->fraction = 1.0f;
            if (vdot(faceNormal, offset) > 0.0f)
                vscalar(faceNormal, -1.0f);
            vsub(offset, end, tri->m_avVerts[0]);
            collision->depth = radius + vdot(faceNormal, offset);
            vcpy(collision->normal, faceNormal);
            return true;
        }
    }

    float closest = radius;
    bool hit = false;
    vcross(basis, basis + 6, basis + 3);
    vnorm(basis);
    vsub(offset, start, tri->m_avVerts[0]);
    if (Solve3x3SystemInline(basis, offset, solution, false))
    {
        farTime = solution[0];
        if (InTriangle(solution))
        {
            UpdateCylinderCap(solution[0], basis, radius, 0.0f, collision, hit, closest);
        }
    }
    vsub(offset, end, tri->m_avVerts[0]);
    if (Solve3x3SystemInline(basis, offset, solution, false))
    {
        farTime = solution[0];
        if (InTriangle(solution) && fast_fabs(farTime) <= radius)
        {
            UpdateCylinderCap(solution[0], basis, radius, 1.0f, collision, hit, closest);
        }
    }
    if (hit)
        return true;
    {
        // Keep the shortest separation. A hit on an edge takes priority over a vertex.
        float edgeRadius = radius;
        hit = false;
        {
            float edgeFraction;
            if (DistLineLineVar(tri->m_avVerts[1], tri->m_avVerts[2], start, end,
                edgeFraction, fraction, edgeRadius, farTime, normal))
            {
                edgeRadius = farTime;
                collision->depth = radius - farTime;
                collision->fraction = fraction;
                hit = true;
                vcpy(collision->normal, normal);
            }
            if (DistLineLineVar(tri->m_avVerts[0], tri->m_avVerts[1], start, end,
                edgeFraction, fraction, edgeRadius, farTime, normal))
            {
                edgeRadius = farTime;
                collision->depth = radius - farTime;
                collision->fraction = fraction;
                hit = true;
                vcpy(collision->normal, normal);
            }
            if (DistLineLineVar(tri->m_avVerts[2], tri->m_avVerts[0], start, end,
                edgeFraction, fraction, edgeRadius, farTime, normal))
            {
                collision->fraction = fraction;
                collision->depth = radius - farTime;
                vcpy(collision->normal, normal);
                return true;
            }
            if (hit)
                return true;
        }
        hit = false;
        for (int i = 0; i < 3; ++i)
        {
            if (DistPointLineVar2(tri->m_avVerts[i], start, end, fraction, edgeRadius, farTime, normal))
            {
                edgeRadius = farTime;
                collision->depth = radius - farTime;
                collision->fraction = fraction;
                hit = true;
                vcpy(collision->normal, normal);
            }
        }
        return hit;
    }
}

// SLUS 0x2258c0. The earlier PC calculation at 0x51c390 compares
// against a double literal. The unused arguments have no known names.
inline void __fastcall PullTriangleCyl(float (*vertices)[3], float x, float y, float z,
    float (*)[3], float, float, float* weights, float, float* normal, float depth)
{
    float denominator = x * weights[0] * weights[0] + y * weights[1] * weights[1] + z * weights[2] * weights[2];
    if (fast_fabs(denominator) < 0.001)
        return;

    float correction = depth / denominator;
    vaddscalar(vertices[0], normal, correction * weights[0] * x);
    vaddscalar(vertices[1], normal, correction * weights[1] * y);
    vaddscalar(vertices[2], normal, correction * weights[2] * z);
}

void __fastcall PullTriangleCyl2(const float (*vertices)[3], float x, float y, float z, float* start, float* end,
    float weightA, float weightB, float* velocityA, float* velocityB, SSauColi* collision, bool inWater,
    unsigned int ref)
{
    float denominator = weightA * (1.0f - collision->fraction) * (1.0f - collision->fraction)
                      + weightB * collision->fraction * collision->fraction;
    if (fast_fabs(denominator) < 0.001f)
        return;

    float inverse = 1.0f / denominator;
    float correction = collision->depth * inverse;
    vaddscalar(start, collision->normal, -correction * (1.0f - collision->fraction) * weightA);
    vaddscalar(end, collision->normal, -correction * collision->fraction * weightB);

    float contactVelocity[3];
    vscalar(contactVelocity, velocityA, 1.0f - collision->fraction);
    vaddscalar(contactVelocity, velocityB, collision->fraction);
    vnorm(collision->normal);
    float normalSpeed = vdot(contactVelocity, collision->normal);
    if (normalSpeed > 0.0f)
    {
        // Both platforms compute contact positions here and below without using the result.
        if (normalSpeed > 4.2f)
        {
            float position[3];
            vscalar(position, start, 1.0f - collision->fraction);
            vaddscalar(position, end, collision->fraction);
        }

        float impulse = normalSpeed * inverse;
        vaddscalar(velocityA, collision->normal, -impulse * (1.0f - collision->fraction) * weightA);
        vaddscalar(velocityB, collision->normal, -impulse * collision->fraction * weightB);

        float limit = 2.0f * normalSpeed;
        float tangent[3];
        vaddscalar(tangent, contactVelocity, collision->normal, -normalSpeed);
        float length = vnorm(tangent);
        if (length > 1.0f && length > limit)
        {
            vaddscalar(velocityA, tangent, -limit * (1.0f - collision->fraction) * inverse);
            vaddscalar(velocityB, tangent, -limit * collision->fraction * inverse);
            float position[3];
            vscalar(position, start, 1.0f - collision->fraction);
            vaddscalar(position, end, collision->fraction);
        }
        else
        {
            vaddscalar(velocityA, tangent, -length * (1.0f - collision->fraction) * inverse);
            vaddscalar(velocityB, tangent, -length * collision->fraction * inverse);
        }
    }
}

void __fastcall MakeBaseTransformation(float* matrix, float& x, float& y,
                                       float minX, float maxX, float minY, float maxY)
{
    const float halfDegree = 3.14159265f / 360.0f;
    float angle = (minX + maxX) * halfDegree;
    matrix[0] = fast_sin(angle);
    matrix[2] = fast_cos(angle);
    matrix[1] = RenderTan((minY + maxY) * halfDegree) * matrix[2];
    vnorm(matrix);
    matrix[6] = matrix[2];
    matrix[7] = 0.0f;
    matrix[8] = -matrix[0];
    vnorm(matrix + 6);
    vcross(matrix + 3, matrix, matrix + 6);
    vnorm(matrix + 3);
    x = 1.0f / RenderTan((maxX - minX) * halfDegree);
    y = 1.0f / RenderTan((maxY - minY) * halfDegree);
}

void __fastcall ZeroOutPoints2(float* a, float* b, float massA, float massB, const float* normal)
{
    float offset[3];
    vsub(offset, b, a);
    float distance = vdot(normal, offset);
    if (distance > 0.0f)
        return;
    float correction = massB * distance / (massA + massB);
    vaddscalar(a, normal, correction * 0.75f);
    vaddscalar(b, normal, (correction - distance) * 0.75f);
}

void __fastcall AdjustPlane2(int a, int b, const float* matrix, Particle* particles)
{
    Particle* first = particles + a;
    Particle* second = particles + b;
    ZeroOutPoints2(first->pos, second->pos, first->mass, second->mass, matrix);
}

// Only the two single-axis constraints test the fourth mass before
// applying the reciprocal correction.
static inline bool AdjustConeDivisor(const float& m, float& divisor)
{
    if (m == 0.0f)
        return false;
    divisor -= -1.0f / m;
    return true;
}

// SLUS 0x226670 and 0x226dc0 use the same operations on opposite axes.
// The template is a reconstruction choice. VC6 specializes both bodies
// correctly here, including the different x87 orders in the second solve.
template<int axis>
struct AdjustConeAxis
{
    static __forceinline void Apply(int a, int b, int c, int d, const float* matrix, float x, float y, Particle* particles, int other)
    {
        float offset[3], ab[3], ac[3], twist[3];

        Particle* first = particles + a;
        Particle* second = particles + b;
        Particle* third = particles + c;
        Particle* fourth = particles + d;
        float* posA = first->pos;
        float* posB = second->pos;
        float* posC = third->pos;
        float* posD = fourth->pos;
        {
            float local[3], clamped[3], target[3];
            float delta[3], normal[3];
            float basis[9], point[3], origin[3], weights[3];
            float relative[9], factors[3];
            float vb[3], vc[3], vd[3], velocity[3];
            float wA, wB, wC, wD;
            float length, divisor, amount;

            // va is only needed through the three base-particle updates.
            // Its scope determines VC6's reuse of the two weight slots.
            {
                float va[3];
                vsub(offset, posD, posA);
                vmtmul(local, offset, matrix);
                float slope = local[axis] * (axis ? y : x);
                if (fast_fabs(slope) < local[2] && local[2] > 0.0f)
                    return;
                if (local[2] < 0.0f)
                    return;
                if (local[axis] >= 0.0f)
                {
                    float t = (slope - local[2]) / ((axis ? y : x) * (axis ? y : x) + 1.0f);
                    if (t > 0.0f)
                    {
                        clamped[other] = local[other];
                        clamped[axis] = local[axis] - (axis ? y : x) * t;
                        clamped[2] = local[2] + t;
                    }
                    else
                    {
                        if (local[axis] >= 0.0f)
                        {
                            clamped[axis] = 0.000001f;
                            clamped[other] = local[other];
                        }
                        else
                        {
                            clamped[axis] = -0.000001f;
                            clamped[other] = local[other];
                        }
                        clamped[2] = (axis ? y : x) * 0.000001f;
                    }
                }
                else
                {
                    float t = (-slope - local[2]) / ((axis ? y : x) * (axis ? y : x) + 1.0f);
                    if (t > 0.0f)
                    {
                        clamped[other] = local[other];
                        clamped[axis] = local[axis] + (axis ? y : x) * t;
                        clamped[2] = local[2] + t;
                    }
                    else
                    {
                        if (local[axis] >= 0.0f)
                        {
                            clamped[axis] = 0.000001f;
                            clamped[other] = local[other];
                        }
                        else
                        {
                            clamped[axis] = -0.000001f;
                            clamped[other] = local[other];
                        }
                        clamped[2] = (axis ? y : x) * 0.000001f;
                    }
                }

                vmmul(target, clamped, matrix);
                vadd(target, posA);

                vsub(delta, posD, target);
                if (vlen2(delta) < 1.0e-11f)
                    return;
                length = vnorm(normal, delta);

                vsub(basis, posB, posA);
                vsub(basis + 3, posC, posA);
                vcross(basis + 6, basis, basis + 3);
                vadd(point, basis + 6, posA);
                vsub(origin, target, posA);
                if (!Solve3x3SystemInline(basis, origin, weights, false))
                    return;
                wB = weights[0];
                wC = weights[1];
                wD = weights[2];
                wA = 1.0f - (wB + wC + wD);

                vsub(relative, posA, point);
                vsub(relative + 3, posB, point);
                vsub(relative + 6, posC, point);
                if (!Solve3x3SystemInline(relative, normal, factors, false))
                    return;
                vscalar(relative, factors[0]);
                vscalar(relative + 3, factors[1]);
                vscalar(relative + 6, factors[2]);
                if (first->mass == 0.0f || second->mass == 0.0f || third->mass == 0.0f)
                    return;
                vscalar(va, normal, wA / first->mass);
                vaddscalar(va, relative, weights[2] / first->mass);
                vscalar(vb, normal, weights[0] / second->mass);
                vaddscalar(vb, relative + 3, weights[2] / second->mass);
                vscalar(vc, normal, weights[1] / third->mass);
                vaddscalar(vc, relative + 6, weights[2] / third->mass);

                vsub(ab, vb, va);
                vsub(ac, vc, va);
                vcross(vd, ab, basis + 3);
                vcross(twist, basis, ac);
                vadd(vd, twist);
                vadd(vd, va);

                vscalar(velocity, va, wA);
                vaddscalar(velocity, vb, wB);
                vaddscalar(velocity, vc, wC);
                vaddscalar(velocity, vd, wD);

                divisor = vdot(velocity, normal);
                if (!AdjustConeDivisor(fourth->mass, divisor))
                    return;
                if (fast_fabs(divisor) < 0.000001f)
                    return;

                amount = (length * 0.75f) / divisor;
                vaddscalar(posA, va, amount);
                vaddscalar(posB, vb, amount);
                vaddscalar(posC, vc, amount);
            }
            vaddscalar(posD, normal, -(amount / fourth->mass));
        }
    }
};

void __fastcall AdjustCone6(int a, int b, int c, int d, const float* matrix, float x, float y, Particle* particles)
{
    AdjustConeAxis<1>::Apply(a, b, c, d, matrix, x, y, particles, 0);
}

void __fastcall AdjustCone5(int a, int b, int c, int d, const float* matrix, float x, float y, Particle* particles)
{
    AdjustConeAxis<0>::Apply(a, b, c, d, matrix, x, y, particles, 1);
}

void __fastcall AdjustCone4(int a, int b, int c, int d, const float* matrix, float x, float y, Particle* particles)
{
    Particle* first = particles + a;
    Particle* second = particles + b;
    Particle* third = particles + c;
    Particle* fourth = particles + d;
    float* posA = first->pos;
    float* posB = second->pos;
    float* posC = third->pos;
    float* posD = fourth->pos;
    float offset[3], local[3], target[3];
    float scaled[3], direction[3], radial[3];
    float vd[3], ab[3], ac[3], rot[3];
    float basis[9], weights[3], origin[3];

    // This scope keeps the vector stack slots stable across both solves.
    {
        float arm[3], axis[3];
        float va[3], vb[3], vc[3];
        float relative[9], factors[3];

        vsub(offset, posD, posA);
        vmtmul(local, offset, matrix);
        vset(scaled, local[0] * x, local[1] * y, 0.0f);
        if (scaled[0] * scaled[0] + scaled[1] * scaled[1] <= local[2] * local[2] && local[2] > 0.0f)
            return;
        vnorm(direction, scaled);
        direction[0] /= x;
        direction[1] /= y;
        direction[2] = 1.0f;
        vmmul(radial, direction, matrix);
        vadd(radial, posA);

        vsub(arm, posD, posA);
        vsub(axis, radial, posA);
        float distance2 = vlen2(axis);
        if (distance2 < 1.0e-8f)
            return;
        float t = vdot(arm, axis) / distance2;
        vcpy(target, posA);
        vaddscalar(target, axis, t);

        float delta[3], normal[3];
        vsub(delta, posD, target);
        float length = vnorm(normal, delta);

        float point[3];
        vsub(basis, posB, posA);
        vsub(basis + 3, posC, posA);
        vcross(basis + 6, basis, basis + 3);
        vadd(point, basis + 6, posA);
        vsub(origin, target, posA);
        if (!Solve3x3SystemInline(basis, origin, weights, false))
            return;
        float wB = weights[0], wC = weights[1], wD = weights[2];
        float wA = 1.0f - (wB + wC + wD);

        vsub(relative, posA, point);
        vsub(relative + 3, posB, point);
        vsub(relative + 6, posC, point);
        if (!Solve3x3SystemInline(relative, normal, factors, false))
            return;
        vscalar(relative, factors[0]);
        vscalar(relative + 3, factors[1]);
        vscalar(relative + 6, factors[2]);

        vscalar(va, normal, wA / first->mass);
        vaddscalar(va, relative, weights[2] / first->mass);
        vscalar(vb, normal, weights[0] / second->mass);
        vaddscalar(vb, relative + 3, weights[2] / second->mass);
        vscalar(vc, normal, weights[1] / third->mass);
        vaddscalar(vc, relative + 6, weights[2] / third->mass);

        vsub(ab, vb, va);
        vsub(ac, vc, va);
        vcross(vd, ab, basis + 3);
        vcross(rot, basis, ac);
        vadd(vd, rot);
        vadd(vd, va);

        float velocity[3];
        vscalar(velocity, va, wA);
        vaddscalar(velocity, vb, wB);
        vaddscalar(velocity, vc, wC);
        vaddscalar(velocity, vd, wD);

        float dot = vdot(velocity, normal);
        float divisor = dot - (-1.0f / fourth->mass);
        if (fast_fabs(divisor) < 0.0001220703125f)
            return;

        float amount = (length * 0.75f) / divisor;
        vaddscalar(posA, va, amount);
        vaddscalar(posB, vb, amount);
        vaddscalar(posC, vc, amount);
        vaddscalar(posD, normal, -(amount / fourth->mass));
    }
}

Particle::Particle()
{
    RandomComponents(pos, REH2_SOURCE_FILE, 2718);
    vcpy(pos2, pos);
    vcpy(oldPos, pos);
    velocity[0] = velocity[1] = velocity[2] = 0.0f;
    mass = 1.0f;
}

void Particle::SetPos(float* position, bool calculateDelta)
{
    if (calculateDelta)
    {
        // Both platforms compute this difference without using the result.
        float delta[3];
        vsub(delta, position, pos);
    }
    vcpy(pos, position);
}

void Particle::GetPos(float* output)
{
    vcpy(output, pos);
}

void Particle::SetVel(float* value)
{
    vcpy(velocity, value);
}

void Particle::Init(float* position, float* speed, float weight)
{
    vcpy(pos, position);
    vcpy(oldPos, position);
    vcpy(velocity, speed);
    mass = weight;
}

ParticleConstraint::ParticleConstraint()
{
    first = second = -1;
    distance = 0.0f;
}

inline void ParticleConstraint::Init(int a, int b, float length, Particle*)
{
    first = a;
    second = b;
    distance = length;
}

void ParticleConstraint::Init(int a, int b, Particle* particles)
{
    first = a;
    second = b;
    ComputeDistance(particles);
}

static inline float ConstraintDistance(Particle* particles, int first, int second)
{
    float delta[3];
    vsub(delta, particles[first].pos, particles[second].pos);
    return vlen(delta);
}

void ParticleConstraint::ComputeDistance(Particle* particles)
{
    distance = ConstraintDistance(particles, first, second);
}

SpecialConstraint::SpecialConstraint()
{
    first = second = -1;
    distance = 0.0f;
}

void SpecialConstraint::Init(int a, int b, float length)
{
    first = a;
    second = b;
    distance = length;
}

inline void SpecialConstraint::Init(int a, int b, Particle* particles)
{
    first = a;
    second = b;
    ComputeDistance(particles);
}

inline void SpecialConstraint::ComputeDistance(Particle* particles)
{
    distance = ConstraintDistance(particles, first, second);
}

void ConstrainedParticleSystem::SetParticlePos(int index, float* position)
{
    m_particlePtr[index].SetPos(position, true);
}

// The complete streams expand the same four vector writes and reads.
inline bool ConstrainedParticleSystem::SavePositions(ZSaveGame* game)
{
    Particle* particle = m_particlePtr;
    for (int i = 0; i < m_numParticles; ++particle, ++i)
    {
        *game << particle->pos;
        *game << particle->pos2;
        *game << particle->oldPos;
        *game << particle->velocity;
    }
    return true;
}

inline bool ConstrainedParticleSystem::LoadPositions(ZLoadGame* game)
{
    Particle* particle = m_particlePtr;
    for (int i = 0; i < m_numParticles; ++particle, ++i)
    {
        *game >> particle->pos;
        *game >> particle->pos2;
        *game >> particle->oldPos;
        *game >> particle->velocity;
    }
    return true;
}

bool ConstrainedParticleSystem::Save(ZSaveGame* game)
{
    *game << m_numParticles;
    SavePositions(game);
    *game << m_numConstraints;
    ParticleConstraint* constraint = m_constraints;
    int i;
    for (i = 0; i < m_numConstraints; ++constraint, ++i)
    {
        *game << constraint->distance;
        *game << constraint->first;
        *game << constraint->second;
    }
    *game << m_numSpecial;
    SpecialConstraint* special = m_special;
    for (i = 0; i < m_numSpecial; ++special, ++i)
    {
        *game << special->distance;
        *game << special->first;
        *game << special->second;
    }
    return true;
}

bool ConstrainedParticleSystem::Load(ZLoadGame* game)
{
    *game >> m_numParticles;
    LoadPositions(game);
    *game >> m_numConstraints;
    ParticleConstraint* constraint = m_constraints;
    int i;
    for (i = 0; i < m_numConstraints; ++constraint, ++i)
    {
        *game >> constraint->distance;
        *game >> constraint->first;
        *game >> constraint->second;
    }
    *game >> m_numSpecial;
    SpecialConstraint* special = m_special;
    for (i = 0; i < m_numSpecial; ++special, ++i)
    {
        *game >> special->distance;
        *game >> special->first;
        *game >> special->second;
    }
    return true;
}

void ConstrainedParticleSystem::InitOkX()
{
    Particle* particle = m_particlePtr;
    for (int i = 0; i < m_numParticles; ++particle, ++i)
    {
        float* src = particle->pos;
        float* dst = particle->pos2;
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
    }
}

void ConstrainedParticleSystem::SetParticleOldPos(int index, float* pos)
{
    vcpy(m_particlePtr[index].oldPos, pos);
}

void ConstrainedParticleSystem::GetParticlePos(int index, float* position)
{
    m_particlePtr[index].GetPos(position);
}

void ConstrainedParticleSystem::TranslateParticlePosAndOld(int index, float* delta)
{
    vadd(m_particlePtr[index].pos, delta);
    vadd(m_particlePtr[index].oldPos, delta);
}

void ConstrainedParticleSystem::GetParticleValues(int index, float* position, float* velocity, float& mass)
{
    m_particlePtr[index].GetPos(position);
    vcpy(velocity, m_particlePtr[index].velocity);
    mass = m_particlePtr[index].mass;
}

void ConstrainedParticleSystem::SetParticlePos2(int index, float* pos)
{
    vcpy(m_particlePtr[index].pos, pos);
    vcpy(m_particlePtr[index].oldPos, pos);
    vcpy(m_particlePtr[index].pos2, pos);
}

void ConstrainedParticleSystem::GetParticlePos2(int index, float* pos)
{
    vcpy(pos, m_particlePtr[index].pos);
}

void ConstrainedParticleSystem::GetParticleValues(int index, float* position, float* velocity,
    float& mass, float* oldPos)
{
    m_particlePtr[index].GetPos(position);
    vcpy(velocity, m_particlePtr[index].velocity);
    mass = m_particlePtr[index].mass;
    vcpy(oldPos, m_particlePtr[index].oldPos);
}

inline void ConstrainedParticleSystem::SetParticleValues(int index, float* position, float* velocity, float mass)
{
    m_particlePtr[index].SetPos(position, true);
    vcpy(m_particlePtr[index].velocity, velocity);
    m_particlePtr[index].mass = mass;
}

void ConstrainedParticleSystem::SetParticleValues(int index, float* position, float* velocity,
    float mass, float* oldPos)
{
    SetParticleValues(index, position, velocity, mass);
    vcpy(m_particlePtr[index].oldPos, oldPos);
}

void ConstrainedParticleSystem::SetParticleValues(int index, float* position, float* velocity,
    float mass, float* oldPos, float* pos2)
{
    SetParticleValues(index, position, velocity, mass);
    vcpy(m_particlePtr[index].oldPos, oldPos);
    vcpy(m_particlePtr[index].pos2, pos2);
}

void ConstrainedParticleSystem::SetParticleVel(int index, float* velocity)
{
    m_particlePtr[index].SetVel(velocity);
}

void ConstrainedParticleSystem::InitConstraint(int index, int a, int b)
{
    if (index >= 0 && index < m_numConstraints)
        m_constraints[index].Init(a, b, m_particlePtr);
}

// The two SLUS methods are identical. Keep both Windows exports out of
// line and share the calculation without adding a third exported member.
inline void InitSpecialDistance(ConstrainedParticleSystem& system, int index, int a, int b)
{
    if (index >= 0 && index < system.m_numSpecial)
    {
        float length = system.GetDistance(a, b);
        system.m_special[index].Init(a, b, length);
    }
}

void ConstrainedParticleSystem::InitSpecialConstraint(int index, int a, int b)
{
    InitSpecialDistance(*this, index, a, b);
}

void ConstrainedParticleSystem::InitSpecialConstraintLower(int index, int a, int b)
{
    InitSpecialDistance(*this, index, a, b);
}

void ConstrainedParticleSystem::InitParticle(int index, float* position, float* velocity, float mass)
{
    if (index < m_numParticles)
        m_particlePtr[index].Init(position, velocity, mass);
}

void ConstrainedParticleSystem::CleanUp()
{
    Particle* particles = m_particlePtr;
    m_particlePtr = new Particle[m_numParticles];
    memcpy(m_particlePtr, particles, m_numParticles * sizeof(Particle));
    ParticleConstraint* constraints = m_constraints;
    m_constraints = new ParticleConstraint[m_numConstraints];
    memcpy(m_constraints, constraints, m_numConstraints * sizeof(ParticleConstraint));
    SpecialConstraint* special = m_special;
    m_special = new SpecialConstraint[m_numSpecial];
    memcpy(m_special, special, m_numSpecial * sizeof(SpecialConstraint));
    delete[] particles;
    delete[] constraints;
    delete[] special;
}

void ConstrainedParticleSystem::ComputeDistances()
{
    using namespace RagdollParticle;
    ParticleConstraint* constraint = m_constraints;
    for (int i = 0; i < m_numConstraints; ++constraint, ++i)
        constraint->ComputeDistance(m_particlePtr);

    float distance = GetDistance(RightShoulder, RightHip) * 0.95f;
    m_special[0].Init(RightShoulder, RightHip, distance);
    m_special[1].Init(LeftShoulder, LeftHip, distance);
    distance = GetDistance(RightWaist, LeftHip) * 1.5f;
    m_special[2].Init(RightWaist, LeftWrist, distance);
    m_special[3].Init(LeftWaist, RightWrist, distance);
    distance = GetDistance(RightShoulder, LeftWaist);
    m_special[4].Init(RightShoulder, LeftWrist, distance);
    m_special[5].Init(LeftShoulder, RightWrist, distance);
    distance = GetDistance(RightHip, RightAnkle) * 0.1f;
    m_special[6].Init(RightHip, RightAnkle, distance);
    m_special[7].Init(LeftHip, LeftAnkle, distance);
    distance = GetDistance(RightHip, RightKnee);
    m_special[8].Init(RightHip, LeftAnkle, distance);
    m_special[9].Init(LeftHip, RightAnkle, distance);
    distance *= 2.0f;
    m_special[10].Init(RightShoulder, LeftAnkle, distance);
    m_special[11].Init(LeftShoulder, RightAnkle, distance);
    if (g_pSysInterface->FRand(REH2_SOURCE_FILE, 3137) < 0.5f)
        m_special[12].Init(LeftShoulder, LeftAnkle, GetDistance(LeftShoulder, LeftAnkle) * 0.6f);
    else
        m_special[12].Init(RightShoulder, RightAnkle, GetDistance(RightShoulder, RightAnkle) * 0.6f);
    SetNumSpecConstraints(SpecialCount);
}

void ConstrainedParticleSystem::BlowBomb(const float* origin, float power)
{
    if (power < 0.001f)
        return;

    float strength = power * 500.0f;
    Particle* particle = m_particlePtr;
    for (int i = 0; i < m_numParticles; ++particle, ++i)
    {
        float offset[3];
        vsub(offset, particle->pos, origin);
        float distance2 = vlen2(offset);
        if (distance2 < 100.0f)
            distance2 = 100.0f;
        vscalar(offset, strength * (1.0f / distance2));
        vadd(particle->velocity, offset);
        vsub(particle->oldPos, offset);
    }
}

void ConstrainedParticleSystem::BlowDirBomb(const float* origin, float power, const float* direction)
{
    float axis[3];
    vcpy(axis, direction);
    if (power < 0.001f)
        return;

    float length = vlen(axis);
    if (length < 0.000001f)
    {
        BlowBomb(origin, power);
        return;
    }
    vscalar(axis, 1.0f / length);
    float strength = power * 500.0f;

    float total = 0.0f;
    Particle* particle = m_particlePtr;
    for (int i = 0; i < m_numParticles; ++particle, ++i)
        total += 1.0f / (vdist(particle->pos, origin) + 1.0f);

    particle = m_particlePtr;
    for (int j = 0; j < m_numParticles; ++particle, ++j)
        vaddscalar(particle->velocity, axis, strength * ((1.0f / total) / (vdist(particle->pos, origin) + 1.0f)));
}

ConstrainedParticleSystem::ConstrainedParticleSystem(int, int, bool)
{
    m_previousDelta = -1.0f;
    m_zeroOutIterations = 0;
    m_inWater = false;
    m_wasInWater = false;
    m_overlapsBox = false;
    m_overlapRefs = 0;
    m_box = 0;
    m_unknown_0004 = 0;
    m_particlePtr = 0;
    m_constraints = 0;
    m_special = 0;
    m_numParticles = m_numConstraints = m_numSpecial = m_numTension = 0;
    m_ragdoll = false;
    m_disableMove = true;
    m_arrayA = 0;
    m_arrayB = 0;
    m_arrayC = 0;
    CreateConsoleCommand();
}

ConstrainedParticleSystem::ConstrainedParticleSystem(int type, int count)
{
    m_previousDelta = -1.0f;
    m_arrayA = 0;
    m_arrayB = 0;
    m_arrayC = 0;
    m_zeroOutIterations = 0;
    m_inWater = false;
    m_wasInWater = false;
    m_overlapsBox = false;
    m_overlapRefs = 0;
    m_box = 0;
    m_particlePtr = 0;
    m_constraints = 0;
    m_special = 0;
    m_numParticles = m_numConstraints = m_numSpecial = m_numTension = 0;
    if (count)
    {
        m_numParticles = count;
        m_particlePtr = new Particle[m_numParticles];
        m_numConstraints = m_numParticles * 4;
        m_constraints = new ParticleConstraint[m_numConstraints];
        m_numSpecial = 150;
        m_special = new SpecialConstraint[m_numSpecial];
        m_disableMove = false;
        if (type == QBody)
        {
            m_ragdoll = false;
            m_disableMove = true;
        }
        Particle* particle = m_particlePtr;
        for (int i = 0; i < m_numParticles; ++particle, ++i)
            vcpy(particle->pos2, particle->pos);
        CreateConsoleCommand();
    }
}

void ConstrainedParticleSystem::CopyFrom(ConstrainedParticleSystem* other)
{
    m_numParticles = other->m_numParticles;
    m_numConstraints = other->m_numConstraints;
    m_numSpecial = other->m_numSpecial;
    m_numTension = other->m_numTension;

    if (m_numParticles)
    {
        if (m_particlePtr)
            delete[] m_particlePtr;
        m_particlePtr = new Particle[m_numParticles];
        memcpy(m_particlePtr, other->m_particlePtr, m_numParticles * sizeof(Particle));
    }
    else
        m_particlePtr = 0;

    if (m_numConstraints)
    {
        if (m_constraints)
            delete[] m_constraints;
        m_constraints = new ParticleConstraint[m_numConstraints];
        memcpy(m_constraints, other->m_constraints, m_numConstraints * sizeof(ParticleConstraint));
    }
    else
        m_constraints = 0;

    if (m_numSpecial)
    {
        if (m_special)
            delete[] m_special;
        m_special = new SpecialConstraint[m_numSpecial];
        memcpy(m_special, other->m_special, m_numSpecial * sizeof(SpecialConstraint));
    }
    else
        m_special = 0;
}

void ConstrainedParticleSystem::SetNumConstraints(int count)
{
    if (count > m_numConstraints)
        ModuleDebugBreak();
    m_numConstraints = count;
}

void ConstrainedParticleSystem::SetNumSpecConstraints(int count)
{
    if (count > m_numSpecial)
        ModuleDebugBreak();
    m_numSpecial = count;
}

void ConstrainedParticleSystem::SetNumTensionConstraints(int count)
{
    if (count > m_numTension)
        ModuleDebugBreak();
    m_numTension = count;
}

void ConstrainedParticleSystem::SetNumParticles(int count, bool check)
{
    if (count > m_numParticles && check)
        ModuleDebugBreak();
    m_numParticles = count;
}

// Empty on both Windows and SLUS (0x229ad0).
void ConstrainedParticleSystem::FindWaterBox()
{
}

ConstrainedParticleSystem::ConstrainedParticleSystem()
{
    using namespace RagdollParticle;
    m_unknown_0004 = 0;
    m_previousDelta = -1.0f;
    m_arrayA = 0;
    m_arrayB = 0;
    m_arrayC = 0;
    m_zeroOutIterations = 0;
    m_inWater = false;
    m_wasInWater = false;
    m_overlapsBox = false;
    m_overlapRefs = 0;
    FindWaterBox();
    m_box = 0;
    m_particlePtr = 0;
    m_constraints = 0;
    m_special = 0;
    m_disableMove = false;
    m_ragdoll = true;
    m_numParticles = RagdollParticle::Count;
    m_particlePtr = new Particle[m_numParticles];
    m_numConstraints = ConstraintCount;
    m_constraints = new ParticleConstraint[m_numConstraints];
    m_numSpecial = SpecialCount;
    m_special = new SpecialConstraint[m_numSpecial];

    float pos[3], velocity[3];
    vset(velocity, 0.0f, 0.0f, 0.0f);
    if (!bTransformsInited)
    {
        bTransformsInited = true;
        MakeBaseTransformation(t[0], alphax[0], alphay[0], -15.0f, 65.0f, -30.0f, 10.0f);
        MakeBaseTransformation(t[1], alphax[1], alphay[1], -15.0f, 65.0f, -10.0f, 30.0f);
        MakeBaseTransformation(t[2], alphax[2], alphay[2], -165.0f, -5.0f, -20.0f, 2.0f);
        MakeBaseTransformation(t[3], alphax[3], alphay[3], -165.0f, -5.0f, -2.0f, 20.0f);
        MakeBaseTransformation(t[4], alphax[4], alphay[4], -90.0f, 90.0f, -80.0f, 40.0f);
        MakeBaseTransformation(t[6], alphax[6], alphay[6], -90.0f, 90.0f, -40.0f, 80.0f);
        MakeBaseTransformation(t[5], alphax[5], alphay[5], 0.0f, 150.0f, -90.0f, 90.0f);
        MakeBaseTransformation(t[7], alphax[7], alphay[7], 0.0f, 150.0f, -90.0f, 90.0f);
    }

    vset(pos, 0.0f, 260.0f, 0.0f);
    m_particlePtr[Head].Init(pos, velocity, 1.0f);
    vset(pos, 0.0f, 230.0f, 0.0f);
    m_particlePtr[Neck].Init(pos, velocity, 1.0f);
    vset(pos, -50.0f, 210.0f, 0.0f);
    m_particlePtr[RightShoulder].Init(pos, velocity, 2.0f);
    vset(pos, 50.0f, 210.0f, 0.0f);
    m_particlePtr[LeftShoulder].Init(pos, velocity, 2.0f);
    vset(pos, -50.0f, 150.0f, 0.0f);
    m_particlePtr[RightElbow].Init(pos, velocity, 1.0f);
    vset(pos, -20.0f, 150.0f, 0.0f);
    m_particlePtr[RightWaist].Init(pos, velocity, 2.0f);
    vset(pos, 20.0f, 150.0f, 0.0f);
    m_particlePtr[LeftWaist].Init(pos, velocity, 2.0f);
    vset(pos, 50.0f, 150.0f, 0.0f);
    m_particlePtr[LeftElbow].Init(pos, velocity, 1.0f);
    vset(pos, -30.0f, 120.0f, 0.0f);
    m_particlePtr[RightHip].Init(pos, velocity, 2.0f);
    vset(pos, 30.0f, 120.0f, 0.0f);
    m_particlePtr[LeftHip].Init(pos, velocity, 2.0f);
    vset(pos, -50.0f, 90.0f, 0.0f);
    m_particlePtr[RightWrist].Init(pos, velocity, 1.0f);
    vset(pos, 50.0f, 90.0f, 0.0f);
    m_particlePtr[LeftWrist].Init(pos, velocity, 1.0f);
    vset(pos, -30.0f, 60.0f, 0.0f);
    m_particlePtr[RightKnee].Init(pos, velocity, 1.0f);
    vset(pos, 30.0f, 60.0f, 0.0f);
    m_particlePtr[LeftKnee].Init(pos, velocity, 1.0f);
    vset(pos, -30.0f, 0.0f, 0.0f);
    m_particlePtr[RightAnkle].Init(pos, velocity, 1.0f);
    vset(pos, 30.0f, 0.0f, 0.0f);
    m_particlePtr[LeftAnkle].Init(pos, velocity, 1.0f);
    SetNumParticles(RagdollParticle::Count, true);

    m_constraints[0].Init(Head, Neck, m_particlePtr);
    m_constraints[1].Init(Neck, RightShoulder, m_particlePtr);
    m_constraints[2].Init(Neck, LeftShoulder, m_particlePtr);
    m_constraints[3].Init(RightShoulder, RightWaist, m_particlePtr);
    m_constraints[4].Init(LeftShoulder, LeftWaist, m_particlePtr);
    m_constraints[5].Init(Neck, RightWaist, m_particlePtr);
    m_constraints[6].Init(Neck, LeftWaist, m_particlePtr);
    m_constraints[7].Init(RightShoulder, LeftWaist, m_particlePtr);
    m_constraints[8].Init(LeftShoulder, RightWaist, m_particlePtr);
    m_constraints[9].Init(RightWaist, LeftWaist, m_particlePtr);
    m_constraints[10].Init(RightShoulder, RightElbow, m_particlePtr);
    m_constraints[11].Init(LeftShoulder, LeftElbow, m_particlePtr);
    m_constraints[12].Init(RightElbow, RightWrist, m_particlePtr);
    m_constraints[13].Init(LeftElbow, LeftWrist, m_particlePtr);
    m_constraints[14].Init(RightWaist, RightHip, m_particlePtr);
    m_constraints[15].Init(LeftWaist, LeftHip, m_particlePtr);
    m_constraints[16].Init(RightWaist, LeftHip, m_particlePtr);
    m_constraints[17].Init(LeftWaist, RightHip, m_particlePtr);
    m_constraints[18].Init(RightHip, LeftHip, m_particlePtr);
    m_constraints[19].Init(RightHip, RightKnee, m_particlePtr);
    m_constraints[20].Init(LeftHip, LeftKnee, m_particlePtr);
    m_constraints[21].Init(RightKnee, RightAnkle, m_particlePtr);
    m_constraints[22].Init(LeftKnee, LeftAnkle, m_particlePtr);
    m_constraints[23].Init(RightShoulder, LeftShoulder, m_particlePtr);
    SetNumConstraints(ConstraintCount);

    Particle* particle = m_particlePtr;
    for (int i = 0; i < m_numParticles; ++particle, ++i)
        vcpy(particle->pos2, particle->pos);
    CreateConsoleCommand();
}

ConstrainedParticleSystem::~ConstrainedParticleSystem()
{
    DeleteConsoleCommand();
    if (m_arrayA)
        ::operator delete(m_arrayA);
    if (m_arrayB)
        ::operator delete(m_arrayB);
    if (m_arrayC)
        ::operator delete(m_arrayC);
    if (m_particlePtr)
        delete[] m_particlePtr;
    if (m_constraints)
        delete[] m_constraints;
    if (m_special)
        delete[] m_special;
    if (m_box)
        delete m_box;
    m_particlePtr = 0;
    m_constraints = 0;
    m_special = 0;
}

float ConstrainedParticleSystem::GetDistance(int index1, int index2)
{
    float delta[3];
    vsub(delta, m_particlePtr[index1].pos, m_particlePtr[index2].pos);
    return vlen(delta);
}

void ConstrainedParticleSystem::TranslateAllPosAndOld(float* delta)
{
    Particle* particle = m_particlePtr;
    for (int i = 0; i < m_numParticles; ++particle, ++i)
    {
        vadd(particle->pos, delta);
        vadd(particle->oldPos, delta);
    }
}

bool __fastcall IntersectTriangleAndLine3(float* hit, const float* start, const float* direction,
    const float* vertex, const float* matrix, float& time, bool twoSided)
{
    return IntersectDynamicsTriangle<DirectDivision>(hit, start, direction, vertex, matrix, time, twoSided);
}

bool ConstrainedParticleSystem::IntersectTriangleAndSphere(float* position, float* center, float* velocity,
    float* inputVelocity, float* vertex, float* b, float* c, float* normal, float* matrix,
    float& time, float radius, bool twoSided)
{
    float local[3];
    vsub(local, center, vertex);
    float distance = local[0] * matrix[2] + local[1] * matrix[5] + local[2] * matrix[8];
    if (distance < 0.0f || distance > radius)
        return false;
    float u = local[0] * matrix[0] + local[1] * matrix[3] + local[2] * matrix[6];
    if (u < 0.0f || u > 1.0f)
        return false;
    float v = local[0] * matrix[1] + local[1] * matrix[4] + local[2] * matrix[7];
    if (v < 0.0f || u + v > 1.0f)
        return false;
    float push = radius - distance;
    position[0] = center[0] + push * matrix[2];
    position[1] = center[1] + push * matrix[5];
    position[2] = center[2] + push * matrix[8];
    vcpy(velocity, inputVelocity);
    float dot = inputVelocity[0] * matrix[2] + inputVelocity[1] * matrix[5] + inputVelocity[2] * matrix[8];
    if (dot < 0.0f)
    {
        velocity[0] -= dot * matrix[2];
        velocity[1] -= dot * matrix[5];
        velocity[2] -= dot * matrix[8];
        if (vlen2(velocity) < 90.0f)
            vset(velocity, 0.0f, 0.0f, 0.0f);
        else
            vscalar(velocity, 0.5f);
    }
    return true;
}

void ConstrainedParticleSystem::ProjectSphereOutFromPlane(float* position, const float* start, float* velocity,
    float* inputVelocity, float* normal, float distance)
{
    vcpy(velocity, inputVelocity);
    float dot = vdot(inputVelocity, normal);
    if (dot < 0.0f)
    {
        vaddscalar(velocity, normal, -dot);
        if (vlen2(velocity) < 9.0f)
            vset(velocity, 0.0f, 0.0f, 0.0f);
        else
            vscalar(velocity, 0.9f);
    }
    vaddscalar(position, start, normal, distance);
}

void ConstrainedParticleSystem::FindFaces()
{
    float low[3], high[3];
    vset(low, 10000000.0f, 10000000.0f, 10000000.0f);
    vset(high, -10000000.0f, -10000000.0f, -10000000.0f);
    Particle* particle = m_particlePtr;
    for (int i = 0; i < m_numParticles; ++particle, ++i)
    {
        vmin(low, particle->pos);
        vmax(high, particle->pos);
        vmin(low, particle->pos2);
        vmax(high, particle->pos2);
    }
    low[0] -= 15.0f;
    low[1] -= 15.0f;
    low[2] -= 15.0f;
    high[0] += 15.0f;
    high[1] += 15.0f;
    high[2] += 15.0f;
    float center[3], size[3], matrix[9];
    BoundsMidpoint(center, low, high);
    HalfExtents(size, high, low);
    if (!m_box)
    {
        mreset(matrix);
        m_box = new ZFastBoxColi1(g_pSysInterface->m_engine->m_pRoot, 10.0f, GeomCollision::Hero, false);
        m_box->EnableExtendedMode(true);
        m_box->EnableGates(true);
        m_box->SetBox(center, matrix, size, true);
    }
    else
    {
        mreset(matrix);
        m_box->SetBox(center, matrix, size, false);
    }

    if (m_overlapRefs)
    {
        m_wasInWater = m_inWater;
        m_overlapsBox = false;
        m_inWater = false;
        RefRun run;
        m_overlapRefs->RunInitNxtRef(&run);
        unsigned int ref = m_overlapRefs->RunNxtRef(&run);
        while (run._RunPtr)
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
            float point[3], extent[3], boxMin[3], boxMax[3];
            geom->GetCen(point);
            geom->GetRootPoint(point);
            geom->GetSize(extent);
            REH2_BOUNDS_FROM_CENTER(boxMin, boxMax, point, extent);
            bool overlap[3];
            for (int axis = 0; axis < 3; ++axis)
                overlap[axis] = boxMin[axis] <= high[axis] && boxMax[axis] >= low[axis];
            if (overlap[0] && overlap[1] && overlap[2])
            {
                m_overlapsBox = true;
                break;
            }
            ref = m_overlapRefs->RunNxtRef(&run);
        }
    }
}

void ConstrainedParticleSystem::CollideLineBetweenParticles3()
{
    using namespace RagdollParticle;
    if (!m_box->m_pFaceList)
        return;
    RefRun run;
    m_box->m_pFaceList->RunInitNxtRef(&run);
    SFastBoxColiTri* tri;
    while ((tri = reinterpret_cast<SFastBoxColiTri*>(m_box->m_pFaceList->RunNxtRefPtr(&run))) != 0)
    {
        float position[3], velocity[3], delta[3];
        Particle* particles = m_particlePtr;
        vcpy(position, particles[Neck].pos);
        vsub(delta, position, particles[RightWaist].pos);
        vaddscalar(position, delta, 0.5f);
        vcpy(velocity, particles[Neck].velocity);
        vsub(delta, velocity, particles[RightWaist].velocity);
        vaddscalar(velocity, delta, 0.5f);
        if (CollideSolidCappedCylinderAndTriangle(particles[RightWaist].pos, position, 10.0f, &g_sSauColi, tri))
        {
            PullTriangleCyl2(tri->m_avVerts, 0.0f, 0.0f, 0.0f, particles[RightWaist].pos, position, 1.0f, 1.0f,
                particles[RightWaist].velocity, velocity, &g_sSauColi, m_inWater, tri->m_rGeom);
            vaddscalar(delta, particles[RightWaist].pos, position, 2.0f);
            vscalar(particles[Neck].pos, delta, 1.0f / 3.0f);
            vaddscalar(delta, particles[RightWaist].velocity, velocity, 2.0f);
            vscalar(particles[Neck].velocity, delta, 1.0f / 3.0f);
        }
        for (int i = 0; i < 15; ++i)
        {
            Particle* a = m_particlePtr + g_lSausageA[i];
            Particle* b = m_particlePtr + g_lSausageB[i];
            if (CollideSolidCappedCylinderAndTriangle(a->pos, b->pos, g_lSausageRadius[i], &g_sSauColi, tri))
            {
                PullTriangleCyl2(tri->m_avVerts, 0.0f, 0.0f, 0.0f, a->pos, b->pos, 1.0f, 1.0f,
                    a->velocity, b->velocity, &g_sSauColi, m_inWater, tri->m_rGeom);
            }
        }
    }
}

bool ConstrainedParticleSystem::CheckCollision3()
{
    using namespace RagdollParticle;
    float time;
    float direction[3], point[3], newPos[3], newVel[3];
    SFastBoxColiTri* tri;
    Particle* particle;
    float* start;
    float* position;
    float* velocity;
    bool hit;
    RefRun before, after;

    // VC6 shares the working vectors across both sweeps and keeps separate list iterators.
#define SWEEP_RIGHT_WAIST(run) \
    { \
        particle = &m_particlePtr[RightWaist]; \
        position = particle->pos; \
        velocity = particle->velocity; \
        start = particle->pos2; \
        hit = false; \
        if (m_box->m_pFaceList) \
        { \
            m_box->m_pFaceList->RunInitNxtRef(&run); \
            while ((tri = reinterpret_cast<SFastBoxColiTri*>(m_box->m_pFaceList->RunNxtRefPtr(&run))) != 0) \
            { \
                vsub(direction, position, start); \
                if (IntersectTriangleAndLine3(point, start, direction, tri->m_avVerts[0], tri->m_mTri, time, false) \
                    && time >= 0.0f && time <= 1.0f) \
                { \
                    vcpy(position, point); \
                    ProjectSphereOutFromPlane(newPos, position, newVel, velocity, tri->m_vTriNorm, 15.0f); \
                    vcpy(position, newPos); \
                    vcpy(velocity, newVel); \
                    hit = true; \
                } \
            } \
        } \
        if (hit) \
        { \
            vcpy(particle->pos, position); \
            vcpy(particle->velocity, velocity); \
        } \
    }

    SWEEP_RIGHT_WAIST(before)
    if (m_ragdoll)
        CollideLineBetweenParticles3();
    SWEEP_RIGHT_WAIST(after)
#undef SWEEP_RIGHT_WAIST
    return false;
}

// Keep the retry and vlen in the caller. Moving them to an inline
// changes the x87 sum order in ProjectConstraints2 and ZeroOut.
#define REH2_RETRY_PARTICLE_OFFSET(offset, length, line) \
    while ((length) < 0.000001f) \
    { \
        vset((offset), g_pSysInterface->FRand1(REH2_SOURCE_FILE, (line)), \
            g_pSysInterface->FRand1(REH2_SOURCE_FILE, (line)), g_pSysInterface->FRand1(REH2_SOURCE_FILE, (line))); \
        (length) = vlen(offset); \
    }

inline void AdjustPart4(float* a, float* b, float massA, float massB, float distance)
{
    float offset[3];
    vsub(offset, b, a);
    float length = vlen(offset);
    if (length > distance)
        return;
    REH2_RETRY_PARTICLE_OFFSET(offset, length, 2705);
    float correction = (length - distance) * 0.85f / ((massA + massB) * length);
    vaddscalar(a, offset, correction * massB);
    vaddscalar(b, offset, -(correction * massA));
}

// Four frames use the second axis of frame zero as their common reference.
static inline void ParticleFrame(float frames[][9], int index, const float* end, const float* start)
{
    vsub(frames[index], end, start);
    vnorm(frames[index]);
    vcross(frames[index] + 6, frames[0] + 3, frames[index]);
    vnorm(frames[index] + 6);
    vcross(frames[index] + 3, frames[index], frames[index] + 6);
}

void __fastcall ConstrainedParticleSystem::ZeroOut(int iterations)
{
    using namespace RagdollParticle;
    for (int pass = 0; pass < iterations; ++pass)
    {
        if (m_ragdoll)
        {
            float matrix[9];
            float frames[7][9];
            vadd(frames[0], m_particlePtr[RightHip].pos, m_particlePtr[LeftHip].pos);
            vsub(frames[0], m_particlePtr[RightWaist].pos);
            vsub(frames[0], m_particlePtr[LeftWaist].pos);
            vnorm(frames[0]);
            vsub(frames[0] + 3, m_particlePtr[LeftHip].pos, m_particlePtr[RightHip].pos);
            vnorm(frames[0] + 3);
            vcross(frames[0] + 6, frames[0] + 3, frames[0]);
            vnorm(frames[0] + 6);

            mmmul(matrix, t[0], frames[0]);
            AdjustPlane2(RightHip, RightKnee, matrix, m_particlePtr);
            AdjustCone4(RightHip, RightWaist, LeftHip, RightKnee, matrix, alphax[0], alphay[0], m_particlePtr);
            mmmul(matrix, t[1], frames[0]);
            AdjustPlane2(LeftHip, LeftKnee, matrix, m_particlePtr);
            AdjustCone4(LeftHip, LeftWaist, RightHip, LeftKnee, matrix, alphax[1], alphay[1], m_particlePtr);

            ParticleFrame(frames, 1, m_particlePtr[RightKnee].pos, m_particlePtr[RightHip].pos);
            mmmul(matrix, t[2], frames[1]);
            AdjustCone5(RightKnee, RightHip, LeftHip, RightAnkle, matrix, alphax[2], alphay[2], m_particlePtr);
            AdjustCone6(RightKnee, RightHip, LeftHip, RightAnkle, matrix, alphax[2], alphay[2], m_particlePtr);

            ParticleFrame(frames, 2, m_particlePtr[LeftKnee].pos, m_particlePtr[LeftHip].pos);
            mmmul(matrix, t[3], frames[2]);
            AdjustCone5(LeftKnee, LeftHip, RightHip, LeftAnkle, matrix, alphax[3], alphay[3], m_particlePtr);
            AdjustCone6(LeftKnee, LeftHip, RightHip, LeftAnkle, matrix, alphax[3], alphay[3], m_particlePtr);

            vsub(frames[3], m_particlePtr[LeftShoulder].pos, m_particlePtr[RightShoulder].pos);
            vnorm(frames[3]);
            vadd(frames[3] + 3, m_particlePtr[RightShoulder].pos, m_particlePtr[LeftShoulder].pos);
            vsub(frames[3] + 3, m_particlePtr[RightWaist].pos);
            vsub(frames[3] + 3, m_particlePtr[LeftWaist].pos);
            vnorm(frames[3] + 3);
            vcross(frames[3] + 6, frames[3] + 3, frames[3]);
            vcross(frames[3] + 3, frames[3], frames[3] + 6);
            mmmul(matrix, t[4], frames[3]);
            AdjustPlane2(LeftShoulder, LeftElbow, matrix, m_particlePtr);
            AdjustCone4(LeftShoulder, LeftWaist, Neck, LeftElbow, matrix, alphax[4], alphay[4], m_particlePtr);

            ParticleFrame(frames, 5, m_particlePtr[LeftElbow].pos, m_particlePtr[LeftShoulder].pos);
            mmmul(matrix, t[5], frames[5]);
            AdjustCone6(LeftElbow, LeftShoulder, LeftWaist, LeftWrist, matrix, alphax[5], alphay[5], m_particlePtr);

            vscalar(frames[4], frames[3], -1.0f);
            vscalar(frames[4] + 3, frames[3] + 3, -1.0f);
            vcpy(frames[4] + 6, frames[3] + 6);
            // Both platforms copy this transform before multiplying it.
            mcpy(matrix, t[6]);
            mmmul(matrix, t[6], frames[4]);
            AdjustPlane2(RightShoulder, RightElbow, matrix, m_particlePtr);
            AdjustCone4(RightShoulder, RightWaist, Neck, RightElbow, matrix, alphax[6], alphay[6], m_particlePtr);

            ParticleFrame(frames, 6, m_particlePtr[RightElbow].pos, m_particlePtr[RightShoulder].pos);
            mmmul(matrix, t[7], frames[6]);
            AdjustCone6(RightElbow, RightShoulder, RightWaist, RightWrist, matrix, alphax[7], alphay[7], m_particlePtr);

            float gap[3];
            vsub(gap, m_particlePtr[LeftKnee].pos, m_particlePtr[RightKnee].pos);
            float width = vdot(gap, frames[0] + 3);
            if (width < 10.0f)
            {
                width *= 0.5f;
                vaddscalar(m_particlePtr[RightKnee].pos, frames[0] + 3, (width - 5.0f) * 0.1f);
                vaddscalar(m_particlePtr[LeftKnee].pos, frames[0] + 3, (5.0f - width) * 0.1f);
            }
            vsub(gap, m_particlePtr[LeftAnkle].pos, m_particlePtr[RightAnkle].pos);
            width = vdot(gap, frames[0] + 3);
            if (width < 10.0f)
            {
                width *= 0.5f;
                vaddscalar(m_particlePtr[RightAnkle].pos, frames[0] + 3, (width - 5.0f) * 0.1f);
                vaddscalar(m_particlePtr[LeftAnkle].pos, frames[0] + 3, (5.0f - width) * 0.1f);
            }
        }
        for (int repeat = 0; repeat < 4; ++repeat)
        {
            SpecialConstraint* special = m_special;
            for (int i = 0; i < m_numSpecial; ++i)
            {
                Particle* a = m_particlePtr + special->first;
                Particle* b = m_particlePtr + special->second;
                AdjustPart4(a->pos, b->pos, a->mass, b->mass, special->distance);
                ++special;
            }
            ProjectConstraints2();
        }
    }
}

float fStandardStep = 0.02f;

float ConstrainedParticleSystem::Move(float delta)
{
    if (m_disableMove)
    {
        ModuleDebugBreak();
        return 0.0f;
    }
    const int steps = 3;
    m_previousDelta = delta;
    Particle* particle = m_particlePtr;
    for (int i = 0; i < m_numParticles; ++i)
    {
        vaddscalar(particle->oldPos, particle->pos, particle->velocity,
            (delta / fStandardStep) * (-1.0f / steps));
        ++particle;
    }
    static float fLag = 0.01f;
    float damping = SignedPower(1.0f - fLag, (delta / fStandardStep) * (1.0f / steps));
    float gravity = s_fGravity * delta * delta * (2.0f / (steps * steps));
    for (int step = 0; step < steps; ++step)
    {
        if (m_zeroOutIterations)
        {
            ZeroOut(m_zeroOutIterations);
            m_zeroOutIterations = 0;
        }
        // PS2 keeps two calls with the same count. VC6 still reads the flag.
        else if (m_ragdoll)
            ZeroOut(3);
        else
            ZeroOut(3);
        particle = m_particlePtr;
        for (i = 0; i < m_numParticles; ++i)
        {
            float change[3];
            vsub(change, particle->pos, particle->oldPos);
            vcpy(particle->oldPos, particle->pos);
            if (particle->mass != Particle::FixedMass)
            {
                vaddscalar(particle->pos, change, damping);
                particle->pos[1] -= gravity;
            }
            ++particle;
        }
        particle = m_particlePtr;
        for (i = 0; i < m_numParticles; ++i)
        {
            vsub(particle->velocity, particle->pos, particle->oldPos);
            ++particle;
        }
        FindFaces();
        CheckCollision3();
        particle = m_particlePtr;
        for (i = 0; i < m_numParticles; ++i)
        {
            vsub(particle->oldPos, particle->pos, particle->velocity);
            vcpy(particle->pos2, particle->pos);
            ++particle;
        }
    }
    float total[3];
    vset(total, 0.0f, 0.0f, 0.0f);
    particle = m_particlePtr;
    for (i = 0; i < m_numParticles; ++i)
    {
        vsub(particle->velocity, particle->pos, particle->oldPos);
        vscalar(particle->velocity, steps / (delta / fStandardStep));
        vadd(total, particle->velocity);
        ++particle;
    }
    if (m_particlePtr->pos[1] < -10000.0f)
        return 0.0f;
    return vlen(total) / delta;
}

void ConstrainedParticleSystem::MoveQBody2(float delta)
{
    float ratio = 1.0f;
    if (m_previousDelta > 0.0f)
        ratio = delta / m_previousDelta;
    if (ratio < 0.2f)
        ratio = 0.2f;
    else if (ratio > 5.0f)
        ratio = 5.0f;
    m_previousDelta = delta;
    Particle* particle = m_particlePtr;
    static float fGravity2 = 1500.0f;
    float gravity = fGravity2 * delta * delta;
    float damping = SignedPower(0.99f, delta * 20.0f) * ratio;
    for (int i = 0; i < m_numParticles; ++i)
    {
        float change[3];
        vsub(change, particle->pos, particle->oldPos);
        vcpy(particle->oldPos, particle->pos);
        vaddscalar(particle->pos, change, damping);
        if (particle->mass != Particle::FixedMass)
            particle->pos[1] -= gravity;
        ++particle;
    }
}

// Both SLUS variants move the endpoints before the rigid variant
// also matches their projected speeds along the constraint.
static inline float AdjustParticlePair(float* a, float* b, float massA, float massB, float distance,
                                       const float* offset, float* direction, float length)
{
    vscalar(direction, offset, 1.0f / length);
    float inverse = 1.0f / (massA + massB);
    float correction = inverse * (massB * (length - distance));
    vaddscalar(a, direction, correction);
    vaddscalar(b, a, direction, distance);
    return inverse;
}

inline void AdjustPart2(float* a, float* b, float massA, float massB, float distance)
{
    float offset[3], direction[3];
    vsub(offset, b, a);
    float length = vlen(offset);
    REH2_RETRY_PARTICLE_OFFSET(offset, length, 2187);
    AdjustParticlePair(a, b, massA, massB, distance, offset, direction, length);
}

inline void AdjustPart2rigid(float* a, float* b, float* velocityA, float* velocityB,
                             float massA, float massB, float distance)
{
    float offset[3], direction[3];
    vsub(offset, b, a);
    float length = vlen(offset);
    REH2_RETRY_PARTICLE_OFFSET(offset, length, 2217);
    float inverse = AdjustParticlePair(a, b, massA, massB, distance, offset, direction, length);
    float speedA = vdot(velocityA, direction);
    float speedB = vdot(velocityB, direction);
    float speed = inverse * (massA * speedA + massB * speedB);
    vaddscalar(velocityA, direction, speed - speedA);
    vaddscalar(velocityB, direction, speed - speedB);
}

#undef REH2_RETRY_PARTICLE_OFFSET

inline void ConstrainedParticleSystem::ProjectConstraints2()
{
    ParticleConstraint* constraint = m_constraints;
    for (int i = 0; i < m_numConstraints; ++i)
    {
        Particle* a = m_particlePtr + constraint->first;
        Particle* b = m_particlePtr + constraint->second;
        AdjustPart2(a->pos, b->pos, a->mass, b->mass, constraint->distance);
        ++constraint;
    }
}

void __fastcall ConstrainedParticleSystem::CreateConsoleCommand()
{
    if (!s_CmdRefCnt++)
    {
        s_pBonesOnCmd = new CConsoleCommandVar("d_boneson", 0, &s_fBonesOn);
        g_pSysInterface->RegisterCommand(s_pBonesOnCmd);
        s_pGravityCmd = new CConsoleCommandVar("gravity", 0, &s_fGravity);
        g_pSysInterface->RegisterCommand(s_pGravityCmd);
    }
}

void __fastcall ConstrainedParticleSystem::DeleteConsoleCommand()
{
    if (!--s_CmdRefCnt)
    {
        if (g_pSysInterface)
            g_pSysInterface->UnregisterCommand(s_pBonesOnCmd);
        delete s_pBonesOnCmd;
        s_pBonesOnCmd = 0;
        if (g_pSysInterface)
            g_pSysInterface->UnregisterCommand(s_pGravityCmd);
        delete s_pGravityCmd;
        s_pGravityCmd = 0;
    }
}

#undef REH2_SOURCE_FILE
