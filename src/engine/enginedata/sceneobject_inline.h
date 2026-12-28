#ifndef REH2_SCENEOBJECT_INLINE_H
#define REH2_SCENEOBJECT_INLINE_H

#include "engine/enginedata/scenecom_inline.h"
#include "engine/system/sysmemnew.h"

// Event objects and heap tables publish an allocation reference, even
// when their owner geometry also has its own entry in the same scene.
inline void SetSceneObjectRef(const char* name, void* object)
{
    g_pSysInterface->m_engine->GetSceneCom()->SetVal(name, ConvPtr(object), CCOM_TYPE_REF);
}

#endif
