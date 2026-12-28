#ifndef REH2_ZCOLLISIONBASE_INLINE_H
#define REH2_ZCOLLISIONBASE_INLINE_H

#include "zcollisionbase.h"
#include "zprimcontrolbase.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsextend/zlnkobj.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/zstdlib/zbasegeom_inline.h"

static inline bool TestLineBounds(const ZBaseGeom* geom,
    const float* point, const float* direction, float& t)
{
    float offset[3];
    vsub(offset, point, geom->Cen());
    const float* size = geom->Size();
    return LineVS_AABB(-size[0], -size[1], -size[2], size[0], size[1], size[2],
                       offset[0], offset[1], offset[2],
                       direction[0], direction[1], direction[2], &t);
}

// Both CalcColiLort paths permit recursion for any collision bit.
// The requested mask applies at the leaf.
static inline bool IsCollisionChild(const ZBaseGeom* child)
{
    return !(child->Control() & BaseGeomControl::InactiveOrHidden) &&
        (child->Control() & BaseGeomControl::CollisionMask);
}

static inline bool TestLineGeometry(SExtendedImpactInfo* impact, ZBaseGeom* geom,
    float* point, float* direction, unsigned int mask, bool bothSides)
{
    if (geom->IsDerivedFrom(ZLNKOBJ::TypeID))
    {
        unsigned int bone = static_cast<ZLNKOBJ*>(geom->GetGeom())->CheckLineCollision(
            &impact->fPercent, point, direction);
        if (!bone)
            return false;
        impact->m_BoneId = bone;
        vaddscalar(impact->vPosition, point, direction, impact->fPercent);
    }
    else if (!g_pSysInterface->m_renderer->m_collision->CalcLineCollision(
            impact, geom, point, direction, bothSides, mask))
        return false;
    impact->m_HitCache.lIdHi = geom->Prim();
    impact->pBaseGeom = geom;
    return true;
}

#endif
