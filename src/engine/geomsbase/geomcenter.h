#ifndef REH2_GEOMCENTER_H
#define REH2_GEOMCENTER_H

#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/zstdlib/extpolymath.h"

// Gate groups fetch m_pBaseGeom again for the translation. The camera
// already has the base geometry pointer.
static inline const ZBaseGeom* BaseGeomOf(const ZGEOM* object)
{
    return object->m_pBaseGeom;
}

static inline const ZBaseGeom* BaseGeomOf(const ZBaseGeom* geom)
{
    return geom;
}

template<class T>
static inline void CenterInParent(float* center, const T* geom)
{
    vmmul(center, BaseGeomOf(geom)->Cen(), BaseGeomOf(geom)->Mat());
    vadd(center, BaseGeomOf(geom)->Pos());
}

// Sequencing these calls here keeps vmmul inline in scalar builds. Pass a
// simple geometry pointer and the already loaded center and half size.
#define REH2_TRANSFORM_PARENT_BOX(geom, center, size) \
    (TransformBox((geom)->Mat(), (size)), \
     vmmul((center), (geom)->Mat()), \
     vadd((center), (geom)->Pos()))

static inline void CenterInRoot(float* center, ZGEOM* geom)
{
    geom->m_pBaseGeom->GetCen(center);
    geom->GetRootPoint(center);
}

// Reload the owner after the virtual transform to root space.
template<class T>
static inline void CenterInLocal(float* center, ZGEOM* geom, T* const& owner)
{
    CenterInRoot(center, geom);
    owner->GetLocalPoint(center);
}

template<class T>
static inline bool CenterInsideBox(T* const& box, ZGEOM* geom)
{
    float center[3];
    CenterInLocal(center, geom, box);
    return box->CheckPointInside(center, -10.0f);
}

// Pass scalar zero to SetCen and use SetSize for its minimum extent clamp.
static inline void SetEmptyBounds(ZGEOM* geom)
{
    geom->m_pBaseGeom->SetCen(0.0f, 0.0f, 0.0f);
    float zero[3] = { 0.0f, 0.0f, 0.0f };
    geom->m_pBaseGeom->SetSize(zero);
    geom->m_pBaseGeom->SetRadius(0.0f);
}

// These callers use the clamped size for radius calculation.
static inline void SetClampedBounds(ZGEOM* geom, const float* size)
{
    geom->m_pBaseGeom->SetSize(size);
    geom->m_pBaseGeom->SetRadius(BoundsRadius(geom->m_pBaseGeom->Size()));
}

// Evaluate a simple geometry pointer again after GetCen. Passing
// it by value loses the second load through m_pBaseGeom. The comma
// expression also keeps VC6's register choices in CRigidBody.
#define REH2_READ_GEOM_BOX(geom, center, size) \
    ((geom)->GetCen(center), (geom)->GetSize(size))

// Project the half axes in the destination frame. Use simple variables.
// A separate function changes scalar inlining in ZCubeGridParticles.
#define REH2_PROJECT_LOCAL_BOX(space, matrix, center, extent) \
    ((space)->GetLocalMatPos((matrix), (center)), TransformBox((matrix), (extent)))

#endif
