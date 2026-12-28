#ifndef REH2_SCENEGEOM_INLINE_H
#define REH2_SCENEGEOM_INLINE_H

#include "engine/enginedata/scenecom_inline.h"

// Keep the geometry type for both GeomPtrToRef overloads and the
// reference to the member when GetSceneCom precedes its load.
// Defer conversion of the MYSTR key in CRegisterSceneValName.
template<class T, class K>
inline void SetSceneGeomRefAs(const K& name, T* const& geom,
    CCOMType type)
{
    g_pSysInterface->m_engine->GetSceneCom()->SetVal(name,
        g_pSysInterface->m_engine->GeomPtrToRef(geom), type);
}

// Decay literals here so VC6 retains them in writable data.
template<class T>
inline void SetSceneGeomRef(const char* name, T* const& geom,
    CCOMType type = CCOM_TYPE_GEOMREF)
{
    SetSceneGeomRefAs(name, geom, type);
}

template<class T>
__forceinline T* ReadSceneGeom(const char* name)
{
    REF ref = ReadSceneCom(name);
    return static_cast<T*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

#endif
