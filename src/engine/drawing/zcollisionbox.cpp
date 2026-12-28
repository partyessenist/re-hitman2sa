#include <string.h>
#define REH2_GAME_IMPORT_VIEW
#include "zcollisionbox.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/system/module_debug.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/collisionmath_inline.h"
#include "engine/zstdlib/checkcutinside_inline.h"

bool __fastcall CheckCutInside1(const float* triangle, const float* normal, const float* point)
{
    return CheckCutInsideTolerance(triangle, normal, point, 0.0f);
}

ZCollisionBox::ZCollisionBox()
{
    m_bPushBoxEnabled = false;
    m_fFrameTime = TIMETYPE();
    m_fDeltaFrameTime = 0.0f;
    m_pMemBuffer = 0;
    m_lMemBufferSize = 0;
    m_bLocked = false;
}

void ZCollisionBox::SetMemBuffer(char* buffer, unsigned int size)
{
    m_pMemBuffer = buffer;
    m_lMemBufferSize = size;
}

void ZCollisionBox::Lock()
{
    m_bLocked = true;
    m_bPushBoxEnabled = false;
}

void ZCollisionBox::Unlock()
{
    m_bLocked = false;
}

void ZCollisionBox::SetPushBox(const float* matrix, const float* position, const float* size)
{
    m_bPushBoxEnabled = true;
    vcpy(m_vPushBoxDimensions, size);
    GetLocalPoint(m_vPushBoxPosition, position);
    GetLocalVect(m_mPushBoxMatrix + 6, matrix + 6);
    GetLocalVect(m_mPushBoxMatrix + 3, matrix + 3);
    GetLocalVect(m_mPushBoxMatrix, matrix);
}

void ZCollisionBox::GetBox(float* matrix, float* position, float* size)
{
    mcpy(matrix, m_mBoxMatrix);
    vcpy(position, m_vBoxPosition);
    vcpy(size, m_vBoxDimensions);
}

void ZCollisionBox::SetBox(const float* matrix, const float* position, const float* size)
{
    mcpy(m_mBoxMatrix, matrix);
    vcpy(m_vBoxPosition, position);
    vcpy(m_vBoxDimensions, size);
}

void ZCollisionBox::OverrideFrameTime(TIMETYPE time, float delta)
{
    m_fFrameTime = time;
    m_fDeltaFrameTime = delta;
}

TIMETYPE ZCollisionBox::FrameTime() const
{
    if (m_fFrameTime.secs)
        return m_fFrameTime;
    return g_pSysInterface->m_frameTime;
}

float ZCollisionBox::DeltaTime() const
{
    if (m_fDeltaFrameTime != 0.0f)
        return m_fDeltaFrameTime;
    return g_pSysInterface->m_frameDelta;
}

void ZCollisionBox::GetStrips(unsigned int mask)
{
    g_pSysInterface->m_renderer->m_collision->GetStripsInsideBox(
        &m_lNrStrips, m_pMemBuffer, m_lMemBufferSize, m_mBoxMatrix, m_vBoxPosition, m_vBoxDimensions,
        mask, GT_StdObjs);
}

void ZCollisionBox::AddTriangle(const float* a, const float* b, const float* c)
{
    m_lNrStrips = 1;
    ZRawStrip* strip = reinterpret_cast<ZRawStrip*>(m_pMemBuffer);
    memset(strip, 0, sizeof(*strip));
    strip->m_lLength = 3;
    GetLocalPoint(RawStripVertices(strip, 0), a);
    GetLocalPoint(RawStripVertices(strip, 1), b);
    GetLocalPoint(RawStripVertices(strip, 2), c);
}

bool ZCollisionBox::PushSphereOut(float* position, float* size) const
{
    if (!m_bPushBoxEnabled)
        return false;
    GetLocalPoint(position);
    bool result = PushLocalSphereOut(position, size);
    GetRootPoint(position);
    return result;
}

bool ZCollisionBox::PushLocalSphereOut(float* position, float* size) const
{
    if (!m_bPushBoxEnabled)
        return false;
    V3 local, bounds;
    vsub(local, position, m_vPushBoxPosition);
    vmtmul(local, m_mPushBoxMatrix);
    vadd(bounds, size, m_vPushBoxDimensions);
    if (fast_fabs(local[0]) < bounds[0] && fast_fabs(local[1]) < bounds[1] && fast_fabs(local[2]) < bounds[2])
    {
        float dx = bounds[0] - local[0];
        if (local[0] < 0.0f)
            dx = -bounds[0] - local[0];
        float dz = bounds[2] - local[2];
        if (local[2] < 0.0f)
            dz = -bounds[2] - local[2];
        if (fast_fabs(dx) < fast_fabs(dz))
        {
            local[0] += dx < 0.0f ? dx - 0.01f : dx + 0.01f;
        }
        else
        {
            local[2] += dz < 0.0f ? dz - 0.01f : dz + 0.01f;
        }
        vmmul(position, local, m_mPushBoxMatrix);
        vadd(position, m_vPushBoxPosition);
        return true;
    }
    return false;
}

// SLUS retains this local test, but both public queries call the sphere test.
// A common outside plane rejects the triangle. No edge intersection follows.
inline bool ZCollisionBox::CheckBoxCollisionLocal(const float* matrix, const float* position, const float* size) const
{
    V3 axis[3], normal[6], point[6];
    vset(axis[0], size[0], 0.0f, 0.0f);
    vset(axis[1], 0.0f, size[1], 0.0f);
    vset(axis[2], 0.0f, 0.0f, size[2]);
    vmmul(axis[0], matrix);
    vmmul(axis[1], matrix);
    vmmul(axis[2], matrix);
    for (unsigned int k = 0; k != 3; ++k)
    {
        vadd(point[2*k], position, axis[k]);
        vsub(point[2*k+1], position, axis[k]);
        vcpy(normal[2*k], axis[k]);
        vneg(normal[2*k+1], axis[k]);
    }

    ZRawStrip* strip = reinterpret_cast<ZRawStrip*>(m_pMemBuffer);
    for (unsigned int i = 0; i != StripCount(); ++i)
    {
        unsigned int count = strip->m_lLength;
        float* v = RawStripVertices(strip);
        for (unsigned int j = 0; j != count - 2; ++j, v += 3)
        {
            if (SameVector(v, v + 3) || SameVector(v, v + 6) || SameVector(v + 3, v + 6))
                continue;
            unsigned char outside[3];
            for (unsigned int corner = 0; corner != 3; ++corner)
            {
                const float* vertex = v + 3 * corner;
                outside[corner] = 0;
                for (unsigned int face = 0; face != 6; face += 2)
                {
                    V3 delta;
                    vsub(delta, point[face], vertex);
                    if (vdot(normal[face], delta) < 0.0f)
                        outside[corner] |= 1 << face;
                    else
                    {
                        vsub(delta, point[face+1], vertex);
                        if (vdot(normal[face+1], delta) < 0.0f)
                            outside[corner] |= 2 << face;
                    }
                }
            }
            if (!(outside[0] & outside[1] & outside[2]))
                return true;
        }
        strip = NextRawStrip(v, 2);
    }
    return false;
}

// Both SLUS entry points call CheckSphereCollisionLocal.
inline bool ZCollisionBox::CheckTransformedSphere(const float* matrix, const float* position, const float* size) const
{
    M33 localMatrix;
    V3 localPosition, localSize;
    mmtmul(localMatrix, matrix, m_mBoxMatrix);
    GetLocalPoint(localPosition, position);
    GetLocalVect(localSize, size);
    return CheckSphereCollisionLocal(localMatrix, localPosition, localSize);
}

bool ZCollisionBox::CheckBoxCollision(const float* matrix, const float* position, const float* size) const
{
    return CheckTransformedSphere(matrix, position, size);
}

bool ZCollisionBox::CheckSphereCollision(const float* matrix, const float* position, const float* size) const
{
    return CheckTransformedSphere(matrix, position, size);
}

bool ZCollisionBox::CalcLineCollision(SExtendedImpactInfo* impact, const float* start, const float* direction, bool bothSides) const
{
    V3 localStart, localDirection;
    vsub(localStart, start, m_vBoxPosition);
    vmtmul(localStart, m_mBoxMatrix);
    vmtmul(localDirection, direction, m_mBoxMatrix);
    bool hit = CalcLineCollisionLocal(impact, localStart, localDirection, bothSides);
    if (hit)
        vaddscalar(impact->vPosition, start, direction, impact->fPercent);
    return hit;
}

int ZCollisionBox::CalcLineSegmentSphereImpactTime(float* time, const float* start, const float* direction,
                                                 const float* center) const
{
    V3 offset;
    vsub(offset, start, center);
    float b = vdot(offset, direction);
    if (b >= 0.0f)
        return 0;
    float distance2 = vlen2(offset);
    float a = vlen2(direction);
    if (a == 0.0f)
        return 0;
    b += b;
    float discriminant = b * b - 4.0f * a * (distance2 - 1.0f);
    if (discriminant < 0.0f)
        return 0;
    if (distance2 < 1.0f)
        return -1;
    float root = fast_sqr(discriminant);
    float hit = root > -b ? (root - b) / (a + a) : (-b - root) / (a + a);
    if (hit > 1.0f || hit < 0.0f)
        return 0;
    if (*time >= hit)
    {
        *time = hit;
        return 1;
    }
    return 0;
}

int ZCollisionBox::CalcLineSegmentMovingSphereImpactTime(float* time, const float* start, const float* edge,
                                                       const float* point, const float* motion) const
{
    V3 axis, closest, contact, projected;
    float length = vnorm(axis, edge);
    vaddscalar(projected, motion, axis, -vdot(axis, motion));
    vsub(closest, point, start);
    vaddscalar(closest, start, axis, vdot(closest, axis));
    float t = *time;
    int result = CalcLineSegmentSphereImpactTime(&t, point, projected, closest);
    vaddscalar(contact, point, motion, t);
    vsub(contact, start);
    float along = vdot(contact, axis);
    if (along <= 0.0f || along >= length)
        return 0;
    if (result < 1)
        return result;
    *time = t;
    return 1;
}

// Both sphere tests reject a short triangle normal. PolySphColl
// checks the squared length instead. The helper name is inferred.
static inline bool MakeTriangleNormal(float* normal, const float* a, const float* b)
{
    vcross(normal, a, b);
    if (vnorm(normal) < REH2_MATH_EPSILON)
        return false;
    return true;
}

// The sign distinguishes an existing overlap from a future contact.
// Corner numbers refer to the unmodified triangle in AddActiveImpact.
namespace ImpactFeature
{
    enum { Edge12 = 1, Edge23 = 2, Edge31 = 4,
           Corner1 = 8, Corner2 = 16, Corner3 = 32, Face = 64 };
}

int ZCollisionBox::CalcTriangleMovingSphereImpactTime(float* time, float* triangle, const float* point,
                                                    const float* motion) const
{
    V3 offset, edge1, edge2, normal;
    vsub(offset, point, triangle);
    vsub(edge1, triangle + 3, triangle);
    vsub(edge2, triangle + 6, triangle);
    if (!MakeTriangleNormal(normal, edge2, edge1))
        return 0;

    int type = 0;
    float speed = vdot(normal, motion);
    float distance = -vdot(offset, normal);
    if (distance * speed > 0.0f)
    {
        float t = (distance > 0.0f ? distance - 1.0f : distance + 1.0f) / speed;
        if (t <= 1.0f)
        {
            vaddscalar(edge1, point, motion, t);
            vsub(edge2, edge1, triangle);
            vaddscalar(edge1, normal, -vdot(edge2, normal));
            if (CheckCutInside1(triangle, normal, edge1))
            {
                if (t < 0.0f)
                    return -ImpactFeature::Face;
                if (*time > t)
                {
                    *time = t;
                    type = ImpactFeature::Face;
                }
            }
        }
    }

    V3 edge;
    vsub(edge, triangle + 3, triangle);
    int result = CalcLineSegmentMovingSphereImpactTime(time, triangle, edge, point, motion);
    if (result < 0)
        return -ImpactFeature::Edge12;
    if (result)
        type = ImpactFeature::Edge12;
    vsub(edge, triangle + 6, triangle + 3);
    result = CalcLineSegmentMovingSphereImpactTime(time, triangle + 3, edge, point, motion);
    if (result < 0)
        return -ImpactFeature::Edge23;
    if (result)
        type = ImpactFeature::Edge23;
    vsub(edge, triangle, triangle + 6);
    result = CalcLineSegmentMovingSphereImpactTime(time, triangle + 6, edge, point, motion);
    if (result < 0)
        return -ImpactFeature::Edge31;
    if (result)
        type = ImpactFeature::Edge31;
    result = CalcLineSegmentSphereImpactTime(time, point, motion, triangle);
    if (result < 0)
        return -ImpactFeature::Corner1;
    if (result)
        type = ImpactFeature::Corner1;
    result = CalcLineSegmentSphereImpactTime(time, point, motion, triangle + 3);
    if (result < 0)
        return -ImpactFeature::Corner2;
    if (result)
        type = ImpactFeature::Corner2;
    result = CalcLineSegmentSphereImpactTime(time, point, motion, triangle + 6);
    if (result < 0)
        return -ImpactFeature::Corner3;
    if (result)
        type = ImpactFeature::Corner3;
    return type;
}

// Scale each axis to unit radius. A second inline around vset changes
// VC6 inlining in the scalar normal and cleanup paths.
#define REH2_UNIT_SPHERE_SCALE(scale, size) \
    vset((scale), 1.0f / (size)[0], 1.0f / (size)[1], 1.0f / (size)[2])

// The impact solver takes nine floats. The push-out solver takes three V3 rows.
static inline void ScaleStripTriangle(V3 a, V3 b, V3 c, const float* v, const V3 scale)
{
    vmul(a, v, scale);
    vmul(b, v + 3, scale);
    vmul(c, v + 6, scale);
}

int ZCollisionBox::CalcSphereCollisionImpactTimeLocal(float* time, ZSphereImpact* impact, const float* start,
                                                    float* end, const float* size) const
{
    ZRawStrip* strip = reinterpret_cast<ZRawStrip*>(m_pMemBuffer);
    V3 scale, origin, dest, motion;
    M33 triangle;
    REH2_UNIT_SPHERE_SCALE(scale, size);
    vmul(origin, start, scale);
    vmul(dest, end, scale);
    vsub(motion, dest, origin);

    float nearest = 1.0f;
    int type = 0;
    ZRawStrip* best;
    unsigned int index;
    for (unsigned int i = 0; i != StripCount(); ++i)
    {
        float* v = RawStripVertices(strip);
        unsigned int count = strip->m_lLength;
        for (unsigned int j = 0; j != count - 2; ++j, v += 3)
        {
            ScaleStripTriangle(triangle, triangle + 3, triangle + 6, v, scale);
            int result = CalcTriangleMovingSphereImpactTime(&nearest, triangle, origin, motion);
            if (result)
            {
                if (result < 0)
                {
                    if (impact)
                        AddActiveImpact(impact, strip, -result, j);
                    return result;
                }
                type = result;
                best = strip;
                index = j;
            }
        }
        strip = NextRawStrip(v, 2);
    }
    if (!type)
        return 0;
    if (impact)
        AddActiveImpact(impact, best, type, index);
    nearest -= (1.0f / 32.0f) / vdist(end, start);
    if (nearest < 0.0f)
        nearest = 0.0f;
    *time = nearest;
    return type;
}

// Both impact paths store the primitive handle before the sub-strip word.
static inline void CopyStripHit(STempStripsUniqueId& hit, const ZRawStrip* strip)
{
    hit.lIdHi = strip->m_HitCache.lIdHi;
    hit.lIdLo = strip->m_HitCache.lIdLo;
}

void ZCollisionBox::AddActiveImpact(ZSphereImpact* impact, ZRawStrip* strip, unsigned int type, unsigned int triangle) const
{
    ZActiveImpactPrim* active = impact->m_ActiveImpacts;
    if (impact->m_lNrActiveImpacts != 3)
        active += impact->m_lNrActiveImpacts++;
    memset(active, 0, sizeof(*active));
    active->m_pBaseGeom = strip->m_pBaseGeom;
    active->m_lType = type;
    CopyStripHit(active->m_StripId, strip);
    active->m_lImpactTriangleNr = strip->m_lTriangleStartNr + triangle;
    active->m_bInvalid = false;
    float* v = RawStripVertices(strip, triangle);
    vcpy(active->m_vCorner1, v);
    vcpy(active->m_vCorner2, v + 3);
    vcpy(active->m_vCorner3, v + 6);
    switch (type)
    {
    case ImpactFeature::Corner2:
        vcpy(active->m_vCorner1, active->m_vCorner2);
        break;
    case ImpactFeature::Corner3:
        vcpy(active->m_vCorner1, active->m_vCorner3);
        break;
    case ImpactFeature::Edge23:
        vcpy(active->m_vCorner1, active->m_vCorner2);
        vcpy(active->m_vCorner2, active->m_vCorner3);
        break;
    case ImpactFeature::Edge31:
        vcpy(active->m_vCorner2, active->m_vCorner1);
        vcpy(active->m_vCorner1, active->m_vCorner3);
        break;
    }
}

void ZCollisionBox::CalcImpactNormal(ZActiveImpactPrim* active, const float* point, const float* size) const
{
    V3 scale, direction, normal, slope, offset;
    REH2_UNIT_SPHERE_SCALE(scale, size);
    switch (active->m_lType)
    {
    case ImpactFeature::Face:
        vsub(direction, active->m_vCorner2, active->m_vCorner1);
        vsub(offset, active->m_vCorner3, active->m_vCorner1);
        vcross(normal, offset, direction);
        vmul(slope, normal, scale);
        vnorm(slope, normal);
        vsub(direction, point, active->m_vCorner1);
        if (vdot(normal, direction) < 0.0f)
        {
            vneg(slope);
            vneg(normal);
        }
        break;

    case ImpactFeature::Corner1:
    case ImpactFeature::Corner2:
    case ImpactFeature::Corner3:
        vsub(direction, point, active->m_vCorner1);
        vmul(direction, scale);
        vnorm(direction);
        vneg(slope, direction);
        vmul(direction, size);
        normal[0] = direction[0] * (size[1] * size[1]) * (size[2] * size[2]);
        normal[1] = direction[1] * (size[0] * size[0]) * (size[2] * size[2]);
        normal[2] = direction[2] * (size[0] * size[0]) * (size[1] * size[1]);
        break;

    case ImpactFeature::Edge12:
    case ImpactFeature::Edge23:
    case ImpactFeature::Edge31:
    {
        V3 first, second, axis;
        vmul(first, active->m_vCorner1, scale);
        vmul(second, active->m_vCorner2, scale);
        vmul(offset, point, scale);
        vsub(axis, second, first);
        vnorm(axis);
        vsub(direction, offset, first);
        vaddscalar(direction, first, axis, vdot(axis, direction));
        vsub(direction, offset);
        vnorm(slope, direction);
        vneg(slope);
        vmul(direction, size);
        normal[0] = -direction[0] * (size[1] * size[1]) * (size[2] * size[2]);
        normal[1] = -direction[1] * (size[0] * size[0]) * (size[2] * size[2]);
        normal[2] = -direction[2] * (size[0] * size[0]) * (size[1] * size[1]);
        break;
    }
    }
    vnorm(normal);
    vcpy(active->m_vNormal, normal);
    if (ACOS(slope[1]) > 55.0f * 3.14159265f / 180.0f)
        active->m_bNoEnter = true;
    else
        active->m_bNoEnter = false;
}

void ZCollisionBox::CalcOutFromImpact(float* v, const ZSphereImpact* impact, unsigned int index) const
{
    const ZActiveImpactPrim& hit = impact->m_ActiveImpacts[index];
    float projection = vdot(v, hit.m_vNormal);
    if (projection < 1.0f / 8192.0f)
    {
        vaddscalar(v, hit.m_vNormal, -projection);
        vaddscalar(v, hit.m_vNormal, 1.0f / 4096.0f);
    }
}

void ZCollisionBox::CalcOutFromImpact(float* v, const ZSphereImpact* impact,
                                      unsigned int i, unsigned int j) const
{
    const ZActiveImpactPrim& first = impact->m_ActiveImpacts[i];
    const ZActiveImpactPrim& second = impact->m_ActiveImpacts[j];
    V3 axis;
    vcross(axis, first.m_vNormal, second.m_vNormal);
    vnorm(axis);
    vscalar(v, axis, vdot(v, axis));
    vadd(axis, first.m_vNormal, second.m_vNormal);
    vnorm(axis);
    vaddscalar(v, axis, 1.0f / 4096.0f);
}

bool ZCollisionBox::CheckSpeedAllowed(const float* v, const ZSphereImpact* impact,
                                      unsigned int index) const
{
    if (vdot(v, impact->m_ActiveImpacts[index].m_vNormal) < 1.0f / 8192.0f)
        return false;
    return true;
}

void ZCollisionBox::CalcAllowedOutSpeed(float* v, ZSphereImpact* impact,
                                        unsigned int i, unsigned int j) const
{
    V3 speed;
    vcpy(speed, v);
    CalcOutFromImpact(speed, impact, i);
    if (CheckSpeedAllowed(speed, impact, j))
    {
        impact->m_ActiveImpacts[j].m_bInvalid = true;
        vcpy(v, speed);
        return;
    }
    vcpy(speed, v);
    CalcOutFromImpact(speed, impact, j);
    if (CheckSpeedAllowed(speed, impact, i))
    {
        impact->m_ActiveImpacts[i].m_bInvalid = true;
        vcpy(v, speed);
        return;
    }
    CalcOutFromImpact(v, impact, i, j);
}

void ZCollisionBox::SynchronizeActiveImpacts(ZSphereImpact* impact) const
{
    ZActiveImpactPrim* base = impact->m_ActiveImpacts;
    ZActiveImpactPrim* src = base;
    ZActiveImpactPrim* dst = base;
    unsigned int total = impact->m_lNrActiveImpacts;
    for (unsigned int count = 0; count != total; ++count, ++src)
    {
        ZRawStrip* strip = reinterpret_cast<ZRawStrip*>(m_pMemBuffer);
        for (unsigned int i = 0; i != StripCount(); ++i)
        {
            if (strip->m_pBaseGeom == src->m_pBaseGeom &&
                src->m_StripId.lIdHi == strip->m_HitCache.lIdHi && src->m_StripId.lIdLo == strip->m_HitCache.lIdLo)
            {
                unsigned int type = src->m_lType;
                int triangle = src->m_lImpactTriangleNr - strip->m_lTriangleStartNr;
                if (triangle >= 0 && triangle <= strip->m_lLength - 2)
                {
                    float* v = RawStripVertices(strip, triangle);
                    float dist;
                    if (type == ImpactFeature::Face)
                    {
                        dist = vdist2(src->m_vCorner1, v);
                        dist += vdist2(src->m_vCorner2, v + 3);
                        dist += vdist2(src->m_vCorner3, v + 6);
                    }
                    else if (type == ImpactFeature::Corner1)
                        dist = vdist2(src->m_vCorner1, v);
                    else if (type == ImpactFeature::Corner2)
                        dist = vdist2(src->m_vCorner1, v + 3);
                    else if (type == ImpactFeature::Corner3)
                        dist = vdist2(src->m_vCorner1, v + 6);
                    else if (type == ImpactFeature::Edge12)
                    {
                        dist = vdist2(src->m_vCorner1, v);
                        dist += vdist2(src->m_vCorner2, v + 3);
                    }
                    else if (type == ImpactFeature::Edge23)
                    {
                        dist = vdist2(src->m_vCorner1, v + 3);
                        dist += vdist2(src->m_vCorner2, v + 6);
                    }
                    else
                    {
                        dist = vdist2(src->m_vCorner1, v + 6);
                        dist += vdist2(src->m_vCorner2, v);
                    }
                    if (dist < 1.0f / 8192.0f)
                    {
                        if (dst != src)
                            *dst = *src;
                        ++dst;
                    }
                    break;
                }
            }
            strip = NextRawStrip(strip);
        }
    }
    impact->m_lNrActiveImpacts = dst - base;
}

void ZCollisionBox::CleanupActiveImpacts(const float* point, const float* size, ZSphereImpact* impact) const
{
    ZActiveImpactPrim* src = impact->m_ActiveImpacts;
    ZActiveImpactPrim* dst = src;
    unsigned int count = impact->m_lNrActiveImpacts;
    V3 scale, center;
    M33 triangle;
    V3 offset, direction, edge;
    REH2_UNIT_SPHERE_SCALE(scale, size);
    float limit = vlen(scale) + 1.0f;
    vmul(center, point, scale);
    for (unsigned int i = 0; i != count; ++i, ++src)
    {
        unsigned int type = src->m_lType;
        vmul(triangle, src->m_vCorner1, scale);
        bool remove = false;
        switch (type)
        {
        case ImpactFeature::Corner1:
        case ImpactFeature::Corner2:
        case ImpactFeature::Corner3:
            if (vdist(triangle, point) > limit)
                remove = true;
            break;
        case ImpactFeature::Edge12:
        case ImpactFeature::Edge23:
        case ImpactFeature::Edge31:
        {
            vmul(triangle + 3, src->m_vCorner2, scale);
            vsub(direction, triangle + 3, triangle);
            vsub(offset, center, triangle);
            float length = vnorm(direction);
            float along = vdot(direction, offset);
            if (along > 0.0f && along < length)
            {
                vaddscalar(offset, direction, -along);
                if (vlen(offset) > limit)
                    remove = true;
            }
            else
                remove = true;
            break;
        }
        case ImpactFeature::Face:
        {
            vmul(triangle + 3, src->m_vCorner2, scale);
            vmul(triangle + 6, src->m_vCorner3, scale);
            vsub(offset, triangle + 3, triangle);
            vsub(edge, triangle + 6, triangle);
            vcross(direction, offset, edge);
            vnorm(direction);
            vsub(offset, center, triangle);
            float distance = vdot(direction, offset);
            vaddscalar(offset, center, direction, -distance);
            if (fast_fabs(distance) > limit || !CheckCutInside1(triangle, direction, offset))
                remove = true;
            break;
        }
        }
        if (!remove)
            *dst++ = *src;
        else
            --impact->m_lNrActiveImpacts;
    }
}

void ZCollisionBox::CalcSpeedAndActiveImpacts(float* speed, const float* point, const float* size, ZSphereImpact* impact) const
{
    unsigned int count = impact->m_lNrActiveImpacts;
    ZActiveImpactPrim* active = impact->m_ActiveImpacts;
    for (unsigned int i = 0; i != count; ++i, ++active)
        CalcImpactNormal(active, point, size);
    switch (impact->m_lNrActiveImpacts)
    {
    case 0:
        return;
    case 1:
        CalcOutFromImpact(speed, impact, 0);
        return;
    case 2:
        CalcAllowedOutSpeed(speed, impact, 0, 1);
        break;
    case 3:
    {
        V3 candidate;
        vcpy(candidate, speed);
        CalcAllowedOutSpeed(candidate, impact, 0, 1);
        if (CheckSpeedAllowed(candidate, impact, 2))
        {
            impact->m_ActiveImpacts[2].m_bInvalid = true;
            vcpy(speed, candidate);
            break;
        }
        impact->m_ActiveImpacts[0].m_bInvalid = false;
        impact->m_ActiveImpacts[1].m_bInvalid = false;
        vcpy(candidate, speed);
        CalcAllowedOutSpeed(candidate, impact, 0, 2);
        if (CheckSpeedAllowed(candidate, impact, 1))
        {
            impact->m_ActiveImpacts[1].m_bInvalid = true;
            vcpy(speed, candidate);
            break;
        }
        impact->m_ActiveImpacts[0].m_bInvalid = false;
        impact->m_ActiveImpacts[2].m_bInvalid = false;
        vcpy(candidate, speed);
        CalcAllowedOutSpeed(candidate, impact, 1, 2);
        if (CheckSpeedAllowed(candidate, impact, 0))
        {
            impact->m_ActiveImpacts[0].m_bInvalid = true;
            vcpy(speed, candidate);
            break;
        }
        impact->m_ActiveImpacts[1].m_bInvalid = false;
        impact->m_ActiveImpacts[2].m_bInvalid = false;
        vset(speed, 0.0f, 0.0f, 0.0f);
        break;
    }
    case 4:
        ModuleDebugBreak();
        break;
    }
    ZActiveImpactPrim* src = impact->m_ActiveImpacts;
    ZActiveImpactPrim* dst = src;
    for (i = 0; i != count; ++i, ++src)
    {
        if (src->m_bInvalid)
            --impact->m_lNrActiveImpacts;
        else
            *dst++ = *src;
    }
}

// The uncalled SLUS wrapper writes the destination back only on a negative result.
inline float ZCollisionBox::CalcSphereCollisionImpactTime(const float* start, float* end, const float* size) const
{
    float time = 1.0f;
    V3 origin, dest, localSize;
    GetLocalPoint(origin, start);
    GetLocalPoint(dest, end);
    GetLocalVect(localSize, size);
    if (CalcSphereCollisionImpactTimeLocal(&time, 0, origin, dest, localSize) < 0)
    {
        PushSphereOutOfStrips(dest, localSize);
        GetRootPoint(end, dest);
    }
    return time;
}

bool ZCollisionBox::PushSphereOutOfStrips(float* point, const float* size) const
{
    V3 scale, center, triangle[3];
    REH2_UNIT_SPHERE_SCALE(scale, size);
    vmul(center, point, scale);
    ZRawStrip* strip = reinterpret_cast<ZRawStrip*>(m_pMemBuffer);
    ZRawStrip* hit = 0;
    for (unsigned int i = 0; i != StripCount(); ++i)
    {
        unsigned int count = strip->m_lLength;
        float* v = RawStripVertices(strip);
        for (unsigned int j = 0; j != count - 2; ++j, v += 3)
        {
            if (SameVector(v, v + 3) || SameVector(v, v + 6) || SameVector(v + 3, v + 6))
                continue;
            ScaleStripTriangle(triangle[0], triangle[1], triangle[2], v, scale);
            if (PushSphereOutOfTriangle(triangle, center, 1.0f))
                hit = strip;
        }
        strip = NextRawStrip(v, 2);
    }
    if (!hit)
        return false;
    vmul(point, center, size);
    return true;
}

bool ZCollisionBox::MovingSphereCollision(ZSphereImpact* impact, const float* start, float* end, const float* size,
                                         float* speed) const
{
    float dt = DeltaTime() * 60.0f;
    V3 origin, dest, velocity, localSize, gravity;
    GetLocalPoint(origin, start);
    GetLocalPoint(dest, end);
    GetLocalVect(velocity, speed);
    GetLocalVect(localSize, size);
    if (!impact->m_bLocal)
        impact->m_lNrActiveImpacts = 0;
    bool hit = false;
    unsigned int attempts = 0;
    PushLocalSphereOut(dest, localSize);
    GetLocalVect(gravity, m_vGravity);
    float remaining = 1.0f;
    do
    {
        CleanupActiveImpacts(origin, localSize, impact);
        float time = 0.0f;
        int result = CalcSphereCollisionImpactTimeLocal(&time, impact, origin, dest, localSize);
        if (!result)
            break;
        if (result >= 0)
        {
            hit = true;
            remaining -= time * remaining;
            vpul(origin, origin, dest, time);
            float interval = remaining * dt;
            CalcSpeedAndActiveImpacts(velocity, origin, localSize, impact);
            vaddscalar(dest, origin, velocity, interval);
            if (attempts++ > 1)
            {
                V3 check;
                vcpy(check, origin);
                if (!PushLocalSphereOut(check, localSize))
                {
                    impact->m_lNrActiveImpacts = 0;
                    vcpy(dest, origin);
                    break;
                }
            }
            PushLocalSphereOut(dest, localSize);
            vsub(velocity, dest, origin);
            if (interval != 0.0f)
                vscalar(velocity, 1.0f / interval);
        }
        if (result < 0)
        {
            do
            {
                float distance = vdist(origin, dest);
                bool pushed = PushLocalSphereOut(dest, localSize);
                pushed |= PushSphereOutOfStrips(dest, localSize);
                if (!pushed)
                    break;
                hit = true;
                CalcSpeedAndActiveImpacts(velocity, origin, localSize, impact);
                if (attempts++ > 2)
                {
                    vcpy(dest, origin);
                    break;
                }
                vsub(velocity, dest, origin);
                if (vlen(velocity) > distance)
                    vsetlen(velocity, distance);
                vscalar(velocity, 1.0f / dt);
                vcpy(origin, dest);
                CleanupActiveImpacts(origin, localSize, impact);
            } while (true);
            break;
        }
    } while (true);
    if (hit)
        impact->m_lNrFramesOffGround = 0;
    impact->m_bLocal = false;
    GetRootPoint(end, dest);
    GetRootVect(speed, velocity);
    if (impact->m_lNrActiveImpacts)
    {
        impact->m_StripId.lIdHi = impact->m_ActiveImpacts[0].m_StripId.lIdHi;
        impact->m_StripId.lIdLo = impact->m_ActiveImpacts[0].m_StripId.lIdLo;
        ZActiveImpactPrim* active = impact->m_ActiveImpacts;
        for (unsigned int i = 0; i != impact->m_lNrActiveImpacts; ++i, ++active)
        {
            GetRootPoint(active->m_vCorner1);
            GetRootPoint(active->m_vCorner2);
            GetRootPoint(active->m_vCorner3);
        }
    }
    return hit;
}

// Shared here by the two speed cutoffs. SLUS expands both loops in each caller.
static __forceinline void LocalizeImpacts(const ZCollisionBox* box, ZSphereImpact* impact)
{
    impact->m_bLocal = true;
    ZActiveImpactPrim* active = impact->m_ActiveImpacts;
    for (unsigned int i = 0; i != impact->m_lNrActiveImpacts; ++i, ++active)
    {
        box->GetLocalPoint(active->m_vCorner1);
        box->GetLocalPoint(active->m_vCorner2);
        box->GetLocalPoint(active->m_vCorner3);
    }
}

static __forceinline void CheckMovement(const ZSphereImpact* impact, bool& allowed)
{
    if (impact->m_lNrActiveImpacts)
    {
        for (unsigned int i = 0; i != impact->m_lNrActiveImpacts; ++i)
        {
            if (!impact->m_ActiveImpacts[i].m_bNoEnter)
            {
                allowed = true;
                break;
            }
        }
    }
    else
        allowed = true;
}

// Only SLUS retains this variant alongside the Hitman-specific cutoff.
inline void ZCollisionBox::SphereCollisionSpeedCutOff(ZSphereImpact* impact, float* speed, float* input,
                                                     const float* point, const float* size) const
{
    V3 origin, localSize;
    GetLocalPoint(origin, point);
    GetLocalVect(localSize, size);
    float dt = DeltaTime() * 60.0f;
    speed[0] *= SignedPower(0.1f, dt);
    speed[1] *= SignedPower(1.0f, dt);
    speed[2] *= SignedPower(0.1f, dt);
    vaddscalar(speed, m_vGravity, dt);
    V3 previous;
    vcpy(previous, speed);
    vadd(speed, input);
    V3 desired = { input[0], 0.0f, input[2] };
    float requested = vnorm(desired);
    float initialY = speed[1];
    bool allowed = false;
    if (impact->m_lNrActiveImpacts)
    {
        LocalizeImpacts(this, impact);
        SynchronizeActiveImpacts(impact);
        CleanupActiveImpacts(origin, localSize, impact);
        if (requested > 0.1f)
        {
            vcpy(speed, previous);
            speed[0] += desired[0] * 8.0f;
            speed[1] += input[1];
            speed[2] += desired[2] * 8.0f;
        }
        initialY = speed[1];
        GetLocalVect(speed);
        CalcSpeedAndActiveImpacts(speed, origin, localSize, impact);
        CheckMovement(impact, allowed);
        GetRootVect(speed);
    }

    float actualY = speed[1];
    V3 horizontal = { speed[0], 0.0f, speed[2] };
    float length = vnorm(horizontal);
    float factor = fast_fabs(vdot(horizontal, desired));
    if (length > 0.1f && requested > 0.1f)
    {
        float scale = requested / length;
        if (scale > 1.0f)
            scale = 1.0f;
        if (factor < 0.2f)
            scale = 0.0f;
        else
            scale *= factor;
        vscalar(speed, scale);
        if (!allowed || initialY == actualY)
        {
            GetLocalVect(speed);
            speed[1] = initialY;
            CalcSpeedAndActiveImpacts(speed, origin, localSize, impact);
            GetRootVect(speed);
        }
    }
    else if (length > 1.0f / 8192.0f)
    {
        vnorm(horizontal, speed);
        if (1.57079633f - ACOS(fast_fabs(horizontal[1])) < 0.78539816f)
            vset(speed, 0.0f, 0.0f, 0.0f);
    }
    impact->m_bGroundContact = allowed;
}

void ZCollisionBox::HitmanSphereCollisionSpeedCutOff(ZSphereImpact* impact, float* speed, float* input,
                                                    const float* point, const float* size) const
{
    float dt = DeltaTime() * 60.0f;
    V3 origin, localSize;
    GetLocalPoint(origin, point);
    GetLocalVect(localSize, size);
    speed[1] *= SignedPower(0.9f, dt);
    float drag = impact->m_bGroundContact ? SignedPower(0.01f, dt) : SignedPower(0.1f, dt);
    speed[0] *= drag;
    speed[2] *= drag;
    vaddscalar(speed, m_vGravity, dt);
    float initialY;
    {
        V3 previous;
        vcpy(previous, speed);
        vadd(speed, input);
        V3 desired = { input[0], 0.0f, input[2] };
        float requested = vnorm(desired);
        initialY = speed[1];
        bool allowed = false;
        if (impact->m_bLocal)
            impact->m_lNrActiveImpacts = 0;
        else if (impact->m_lNrActiveImpacts)
        {
            LocalizeImpacts(this, impact);
            SynchronizeActiveImpacts(impact);
            CleanupActiveImpacts(origin, localSize, impact);
            if (requested > 0.1f)
            {
                speed[1] = previous[1];
                speed[2] = previous[2];
                speed[0] = desired[0] * 10.0f;
                speed[1] += input[1];
                speed[2] = desired[2] * 10.0f;
            }
            initialY = speed[1];
            GetLocalVect(speed);
            CalcSpeedAndActiveImpacts(speed, origin, localSize, impact);
            CheckMovement(impact, allowed);
            if (vlen2(speed) < 1.0f / 1024.0f)
                vset(speed, 0.0f, 0.0f, 0.0f);
            GetRootVect(speed);
        }

        float actualY = speed[1];
        V3 horizontal = { speed[0], 0.0f, speed[2] };
        float length = vnorm(horizontal);
        float factor = fast_fabs(2.0f * vdot(desired, horizontal));
        if (factor > 1.0f)
            factor = 1.0f;
        else if (factor < 0.4f)
            factor = 0.0f;

        if (length > 0.1f && requested > 0.1f)
        {
            float scale = requested / length;
            if (scale > 1.0f)
                scale = 1.0f;
            vscalar(speed, scale * factor);
            if (!allowed || initialY == actualY)
            {
                GetLocalVect(speed);
                speed[1] = initialY;
                CalcSpeedAndActiveImpacts(speed, origin, localSize, impact);
                GetRootVect(speed);
                vset(horizontal, speed[0], 0.0f, speed[2]);
                length = vnorm(horizontal);
                if (length > 0.1f)
                {
                    scale = requested / length;
                    if (scale > 1.0f)
                        scale = 1.0f;
                    if (actualY > -1.0f)
                        scale *= factor;
                    vscalar(speed, scale);
                }
                else if (actualY > -1.0f && factor == 0.0f)
                    speed[2] = speed[0] = 0.0f;
            }
        }
        else if (length > 1.0f / 8192.0f)
        {
            vnorm(horizontal, speed);
            if (1.57079633f - ACOS(fast_fabs(horizontal[1])) < 0.78539816f)
                vset(speed, 0.0f, 0.0f, 0.0f);
        }
        else if (actualY > -1.0f && factor == 0.0f)
            speed[2] = speed[0] = 0.0f;
    }

    impact->m_bGroundContact = true;
    if (fast_fabs(initialY) > 1.0f / 8192.0f && speed[1] / initialY > 1.0f - 1.0f / 8192.0f)
    {
        if (++impact->m_lNrFramesOffGround > 4 && speed[1] < -10.0f)
            impact->m_bGroundContact = false;
    }
    else
        impact->m_lNrFramesOffGround = 0;
}

ZBaseGeom* ZCollisionBox::GetDynamicContactGeom(ZSphereImpact* impact, const ZBaseGeom* current) const
{
    // With no active impacts the incoming contact is returned unchanged.
    ZBaseGeom* geom = const_cast<ZBaseGeom*>(current);
    for (unsigned int i = 0; i != impact->m_lNrActiveImpacts; ++i)
    {
        geom = impact->m_ActiveImpacts[i].m_pBaseGeom;
        if (geom == current)
            return geom;
    }
    return geom;
}

ZBaseGeom* ZCollisionBox::GetStairsBaseGeom(ZSphereImpact*, const float* position, float distance) const
{
    SExtendedImpactInfo hit;
    hit.fPercent = 1.0f;
    V3 direction;
    vset(direction, 0.0f, -distance, 0.0f);
    if (CalcLineCollision(&hit, position, direction, false) && (hit.pBaseGeom->Control() & BaseGeomControl::Stairs))
        return hit.pBaseGeom;
    return 0;
}

bool ZCollisionBox::CalcLineCollisionLocal(SExtendedImpactInfo* impact, const float* start, const float* direction,
                                           bool bothSides) const
{
    float nearest = 1.0f;
    ZRawStrip* best;
    unsigned int triangle = 0;
    float* point = 0;
    {
        V3 origin, ray;
        vcpy(origin, start);
        vcpy(ray, direction);
        impact->fPercent = 1.0f;
        ZRawStrip* strip = reinterpret_cast<ZRawStrip*>(m_pMemBuffer);
        for (unsigned int i = 0; i != StripCount(); ++i)
        {
            unsigned int count = strip->m_lLength;
            float* v = RawStripVertices(strip);
            for (unsigned int j = 0; j != count - 2; v += 3, ++j)
            {
                float t;
                if (j & 1)
                {
                    if (IntersectTriangleAndLine(origin, ray, v + 6, v + 3, v, t, bothSides) && t >= 0.0f && t < nearest)
                    {
                        best = strip;
                        nearest = t;
                        point = v;
                        triangle = j;
                    }
                }
                else
                {
                    if (IntersectTriangleAndLine(origin, ray, v, v + 3, v + 6, t, bothSides) && t >= 0.0f && t < nearest)
                    {
                        best = strip;
                        nearest = t;
                        point = v;
                        triangle = j;
                    }
                }
            }
            strip = NextRawStrip(v, 2);
        }
    }
    if (!point)
        return false;
    CopyStripHit(impact->m_HitCache, best);
    vaddscalar(impact->vPosition, start, direction, nearest);
    impact->fPercent = nearest;
    impact->pBaseGeom = best->m_pBaseGeom;
    impact->lTriangleNr = -1;
    vcpy(impact->vP2, point + 3);
    if (triangle & 1)
    {
        vcpy(impact->vP3, point);
        vcpy(impact->vP1, point + 6);
    }
    else
    {
        vcpy(impact->vP1, point);
        vcpy(impact->vP3, point + 6);
    }
    return true;
}

bool ZCollisionBox::CheckSphereCollisionLocal(const float* matrix, const float* position, const float* size) const
{
    M33 transform;
    MakeSphereTransform(transform, matrix, size);
    ZRawStrip* strip = reinterpret_cast<ZRawStrip*>(m_pMemBuffer);
    for (unsigned int i = 0; i != StripCount(); ++i)
    {
        unsigned int count = strip->m_lLength;
        float* v = RawStripVertices(strip);
        for (unsigned int j = 0; j != count - 2; v += 3, ++j)
            if (PolySphColl(position, transform, v, v + 3, v + 6))
                return true;
        strip = NextRawStrip(v, 2);
    }
    return false;
}

void ZCollisionBox::GetRootPoint(float* point) const
{
    vmmul(point, m_mBoxMatrix);
    vadd(point, m_vBoxPosition);
}

void ZCollisionBox::GetLocalPoint(float* point) const
{
    vsub(point, m_vBoxPosition);
    vmtmul(point, m_mBoxMatrix);
}

void ZCollisionBox::GetRootPoint(float* dest, const float* point) const
{
    vmmul(dest, point, m_mBoxMatrix);
    vadd(dest, m_vBoxPosition);
}

void ZCollisionBox::GetLocalPoint(float* dest, const float* point) const
{
    vsub(dest, point, m_vBoxPosition);
    vmtmul(dest, m_mBoxMatrix);
}

void ZCollisionBox::GetRootVect(float* vector) const
{
    vmmul(vector, m_mBoxMatrix);
}

void ZCollisionBox::GetLocalVect(float* vector) const
{
    vmtmul(vector, m_mBoxMatrix);
}

void ZCollisionBox::GetRootVect(float* dest, const float* vector) const
{
    vmmul(dest, vector, m_mBoxMatrix);
}

void ZCollisionBox::GetLocalVect(float* dest, const float* vector) const
{
    vmtmul(dest, vector, m_mBoxMatrix);
}

bool ZCollisionBox::Solve3x3System(float* matrix, float* value, float* result) const
{
    return Solve3x3SystemInline(matrix, value, result, true);
}

void ZCollisionBox::RandomUnitVector(float* vector) const
{
    RandomUnitVectorInline(vector, "Z:\\code\\engine\\drawing\\zcollisionbox.cpp", 1613, true);
}

unsigned int ZCollisionBox::DistPointLineVar2(const float* point, const float* start, const float* end, float& fraction,
                                           float& radius, float& distance, float* normal, unsigned int startFlag,
                                           unsigned int endFlag, unsigned int edgeFlag) const
{
    unsigned int result = ClosestLineNormal(point, start, end, fraction, normal, true, startFlag, endFlag, edgeFlag);
    float squared = vlen2(normal);
    if (SignedFloatBits(squared) > SignedFloatBits(radius * radius))
        return 0;
    distance = fast_sqr(squared);
    if (SignedFloatBits(distance) > SignedFloatBits(0.000001f))
        vscalar(normal, 1.0f / distance);
    else
        RandomUnitVector(normal);
    return result;
}

static inline void SetTriangleContact(unsigned int feature, unsigned int& result,
    const float& distance, float& nearest, float radius, float& depth, const float* delta, float* normal)
{
    if (feature)
    {
        result = feature;
        nearest = distance;
        depth = radius - distance;
        vneg(normal, delta);
    }
}

unsigned int ZCollisionBox::CollideSphereAndTriangle(V3* triangle, float* point, float radius, float* normal,
                                                   float& depth) const
{
    M33 matrix;
    V3 offset, solution;
    vsub(matrix + 3, triangle[1], triangle[0]);
    vsub(matrix + 6, triangle[2], triangle[0]);
    float nearest = radius;
    bool face = false;
    if (!MakeTriangleNormal(matrix, matrix + 6, matrix + 3))
        return 0;
    vsub(offset, point, triangle[0]);
    float distance;
    if (Solve3x3System(matrix, offset, solution))
    {
        distance = solution[0];
        if (solution[1] >= 0.0f && solution[1] < 1.0f && solution[2] >= 0.0f &&
            solution[1] + solution[2] >= 0.0f && solution[1] + solution[2] < 1.0f)
        {
            if (distance >= 0.0f && distance <= radius)
            {
                vscalar(normal, matrix, -1.0f);
                depth = radius - distance;
                face = true;
                nearest = distance;
            }
            if (distance < 0.0f && -nearest <= distance)
            {
                vcpy(normal, matrix);
                depth = radius + distance;
                face = true;
            }
        }
    }
    if (face)
        return ImpactFeature::Face;

    unsigned int result = 0;
    float fraction;
    V3 delta;
    nearest = radius;
    unsigned int flag = DistPointLineVar2(point, triangle[1], triangle[2], fraction, nearest, distance, delta,
        ImpactFeature::Corner2, ImpactFeature::Corner3, ImpactFeature::Edge23);
    SetTriangleContact(flag, result, distance, nearest, radius, depth, delta, normal);
    flag = DistPointLineVar2(point, triangle[0], triangle[1], fraction, nearest, distance, delta,
        ImpactFeature::Corner1, ImpactFeature::Corner2, ImpactFeature::Edge12);
    SetTriangleContact(flag, result, distance, nearest, radius, depth, delta, normal);
    flag = DistPointLineVar2(point, triangle[2], triangle[0], fraction, nearest, distance, delta,
        ImpactFeature::Corner3, ImpactFeature::Corner1, ImpactFeature::Edge31);
    SetTriangleContact(flag, result, distance, nearest, radius, depth, delta, normal);
    return result;
}

unsigned int ZCollisionBox::PushSphereOutOfTriangle(V3* triangle, float* point, float radius) const
{
    V3 normal;
    float depth;
    unsigned int result = CollideSphereAndTriangle(triangle, point, radius, normal, depth);
    if (!result)
        return 0;

    if (depth > 0.0f)
        depth += 1.0f / 8192.0f;
    else
        depth -= 1.0f / 8192.0f;
    vaddscalar(point, normal, -depth);
    return result;
}

// SLUS retains this uncalled exercise after PushSphereOutOfTriangle.
inline void ZCollisionBox::testo()
{
    V3 triangle[3] = { { 1, -1, 0 }, { 0, 1, 0 }, { -1, -1, 0 } };
    V3 point = { -2, -2, 0 };
    PushSphereOutOfTriangle(triangle, point, 2.0f);
    vset(point, 0.0f, -2.0f, 0.0f);
    PushSphereOutOfTriangle(triangle, point, 1.5f);
}
