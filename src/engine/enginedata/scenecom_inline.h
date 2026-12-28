#ifndef REH2_SCENECOM_INLINE_H
#define REH2_SCENECOM_INLINE_H

#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/ccom.h"

// Preserve the CComRead proxy until the caller selects a value type.
__forceinline CComRead ReadSceneCom(const char* name)
{
    return CComRead(g_pSysInterface->m_engine->GetSceneCom(), name);
}

#endif
