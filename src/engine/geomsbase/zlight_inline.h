#ifndef REH2_ZLIGHT_INLINE_H
#define REH2_ZLIGHT_INLINE_H

#include "zlight.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/prims.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"

inline unsigned int ZLIGHT::LightCon() const
{
    return m_lightCon;
}

// The renderer still uses vector pointers for its float triples.
// Re-read the handle and the primitive service after each virtual call.
static inline ZPrimControlBase* Prims()
{
    return g_pSysInterface->m_renderer->m_frame;
}

static inline void ReadLight(const ZLIGHT* light, SPrimLightSpot& data)
{
    Prims()->GetSpotLightData(light->m_pBaseGeom->Prim(), &data);
}

static inline void WriteLight(const ZLIGHT* light, const SPrimLightSpot& data)
{
    Prims()->ModifySpotLight(light->m_pBaseGeom->Prim(), &data);
}

static inline void ReadLight(const ZLIGHT* light, SPrimLightSpotSquare& data)
{
    Prims()->GetSpotLightSquareData(light->m_pBaseGeom->Prim(), &data);
}

static inline void WriteLight(const ZLIGHT* light, const SPrimLightSpotSquare& data)
{
    Prims()->ModifySpotLightSquare(light->m_pBaseGeom->Prim(), &data);
}

static inline void ReadLight(const ZLIGHT* light, SPrimLightOmni& data)
{
    Prims()->GetOmniLightData(light->m_pBaseGeom->Prim(), &data);
}

static inline void WriteLight(const ZLIGHT* light, const SPrimLightOmni& data)
{
    Prims()->ModifyOmniLight(light->m_pBaseGeom->Prim(), &data);
}

static inline void ReadLight(const ZLIGHT* light, SPrimLightDirectional& data)
{
    Prims()->GetDirectionalLightData(light->m_pBaseGeom->Prim(), &data);
}

static inline void WriteLight(const ZLIGHT* light, const SPrimLightDirectional& data)
{
    Prims()->ModifyDirectional(light->m_pBaseGeom->Prim(), &data);
}

template<class T>
static inline void SetLightMultiplier(ZLIGHT* light, T& data, float value)
{
    light->MakeLightUnique();
    ReadLight(light, data);
    data.fMultiplier = value;
    WriteLight(light, data);
    light->SetLightAttributeChanged(true);
}

template<class T>
static inline void SetLightDiffuseColor(ZLIGHT* light, T& data, unsigned int color)
{
    light->MakeLightUnique();
    ReadLight(light, data);
    data.lDiffuseColor = color;
    WriteLight(light, data);
}

#endif
