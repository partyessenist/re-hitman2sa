#ifndef REH2_ZIKLNKOBJ_GROUND_H
#define REH2_ZIKLNKOBJ_GROUND_H

#include "ziklnkobj.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/texbase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zmaterialdescriptor.h"
#include "engine/system/sysinterface.h"

// Shared by player collisions and actor ground projection. The name is provisional.
static inline ZMaterialDesc* GroundMaterial(const STempStripsUniqueId* strip)
{
    unsigned int prim = g_pSysInterface->m_renderer->m_collision->GetPrimFromStripUniqueId(strip);
    ZTextureBase* texture = g_pSysInterface->m_renderer->m_frame->GetTextureFromPrim(prim);
    return texture ? g_pSysInterface->m_engine->GetMaterialDesc(texture->GetTextureTypeId()) : 0;
}

inline void ZIKLNKOBJ::SetGroundMaterial(int material)
{
    m_groundMaterial = material;
}

inline void ZIKLNKOBJ::SetExtendedFootstepRange(bool extend)
{
    m_extendedFootstepRange = extend;
}

inline void ZIKLNKOBJ::SetGroundDust(const ZMaterialDesc* material)
{
    REF footDust = material->m_footDust;
    unsigned int rate = material->m_dustRate;
    if (!rate)
        rate = 1;
    m_footDust = footDust;
    m_dustInterval = 1.0f / rate;
}

#endif
