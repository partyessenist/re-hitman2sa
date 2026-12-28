#ifndef REH2_INTERFACE_TEXT_INLINE_H
#define REH2_INTERFACE_TEXT_INLINE_H

#include "engine/enginedata/resourcecollection.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"

static inline const char* GetInterfaceText(const char* key)
{
    ResourceCollection* resources = g_pSysInterface->m_engine->m_pLocaleResources;
    return resources->GetResourceText("AllLevels/Interface", key);
}

#endif
