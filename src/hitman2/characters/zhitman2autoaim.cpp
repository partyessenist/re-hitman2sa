#include "hitman2/characters/zhitman2autoaim.h"
#include "engine/geomsextend/ziklnkobj.h"

#include "hitman2/characters/tracklnk_hm2.h"
#include "hitman2/characters/zhitman2.h"
#include "engine/drawing/renderbase.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

ZHitman2AutoAim::ZHitman2AutoAim(ZHITMAN2* owner)
{
    m_owner = owner;
    m_actorList = 0;
    m_target = 0;
    m_excluded.Clear();
    vset(m_coord, 0.0f, 0.0f, 0.0f);
}

void ZHitman2AutoAim::Init()
{
    m_actorList = FindNamedList("TrackLinkObjects");
    unsigned int ref = g_pSysInterface->m_currentRender->GetCamera(0);
    m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

bool ZHitman2AutoAim::Save(ZSaveGame* save)
{
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_actorList);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_camera);
    *save << m_excluded.count;
    for (unsigned int i = 0; i < m_excluded.count; ++i)
    {
        ZBaseGeom* base = m_excluded.entries[i];
        *save << g_pSysInterface->m_engine->GeomPtrToRef(base ? base->m_pExtraGeom : 0);
    }
    return true;
}

bool ZHitman2AutoAim::Load(ZLoadGame* load)
{
    unsigned int ref;
    *load >> ref;
    m_actorList = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *load >> ref;
    m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    int count;
    *load >> count;
    while (count > 0)
    {
        unsigned int excluded;
        *load >> excluded;
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(excluded);
        if (geom)
        {
            ZBaseGeom* base = geom->m_pBaseGeom;
            m_excluded.Add(base);
        }
        --count;
    }
    return true;
}

void ZHitman2AutoAim::Update()
{
    if (!m_actorList)
        return;
    m_target = 0;
    ZBaseGeom* visible[128];
    unsigned int count = g_pSysInterface->m_currentRender->m_cache->GetVisibleBoneObjects(visible);
    for (unsigned int i = 0; i != count; ++i)
    {
        ZBaseGeom* base = visible[i];
        ZGEOM* geom = base->m_pExtraGeom;
        if (geom->IsDerivedFrom(ZHITMAN2::TypeID))
            continue;
        if (geom->IsDerivedFrom(ZTRACKLNKHM2::TypeID))
        {
            ZTRACKLNKHM2* actor = static_cast<ZTRACKLNKHM2*>(geom);
            if (!actor->GetActorState() || !actor->GetAutoAimTarget())
                continue;
        }
        float coord[3];
        if (geom->IsDerivedFrom(ZIKLNKOBJ::TypeID) && GetScreenCoord(geom, coord) && IsCoordInBounds(coord))
            CheckSetAsTarget(base, coord);
    }
}

bool ZHitman2AutoAim::GetScreenCoord(ZGEOM* geom, float* coord)
{
    float position[3], center[3], matrix[9];
    geom->GetRootTM(matrix, position);
    vmmul(center, geom->m_pBaseGeom->Cen(), matrix);
    vadd(center, position);
    m_camera->GetLocalPoint(center);
    if (center[2] < 0.0f)
        return false;
    float distance = vlen(center);
    float projected[2];
    // Both builds run the projection but keep the camera-local X and Y.
    m_camera->Proj2D(projected, center);
    center[2] = distance;
    vcpy(coord, center);
    return true;
}

bool ZHitman2AutoAim::IsCoordInBounds(float* coord)
{
    if (coord[0] > 100.0f || coord[0] < -100.0f || coord[1] > 120.0f || coord[1] < -120.0f)
        return false;
    return true;
}

void ZHitman2AutoAim::CheckSetAsTarget(ZBaseGeom* base, float* coord)
{
    for (unsigned int i = 0; i < m_excluded.count; ++i)
        if (base == m_excluded.entries[i])
            return;
    if (m_target && coord[2] > m_coord[2])
        return;
    float position[3];
    vzero(position);
    base->GetRootPoint(position);
    m_owner->GetLocalPoint(position);
    if (position[2] > 0.0f || vlen(position) > 4000.0f)
        return;
    vcpy(m_coord, coord);
    m_target = base;
}

inline bool ZHitman2AutoAim::GetAimCoord(float*)
{
    return false;
}

ZBaseGeom* ZHitman2AutoAim::GetAimTarget()
{
    return m_target;
}

bool ZHitman2AutoAim::IsAimTargetActive()
{
    return m_target != 0 ? true : false;
}

void ZHitman2AutoAim::AddNotTarget(unsigned int ref)
{
    ZBaseGeom* base = g_pSysInterface->m_engine->GeomRefToPtr(ref)->m_pBaseGeom;
    m_excluded.Add(base);
}

void ZHitman2AutoAim::Draw(ZRender*, ZCAMERA*, const float*, const float*)
{
}
