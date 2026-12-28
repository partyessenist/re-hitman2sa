#ifndef REH2_MENU_SCENE_INLINE_H
#define REH2_MENU_SCENE_INLINE_H

#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"

static inline void PopMenuScenes()
{
    for (int count = g_pSysInterface->m_engine->GetSceneDepth(); count > 0; --count)
        g_pSysInterface->m_engine->PopScene();
}

#endif
