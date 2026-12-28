#ifndef REH2_MODULE_DEBUG_H
#define REH2_MODULE_DEBUG_H

#include "debugbreak.h"
#include "engine/target.h"

extern REH2_GAME_IMPORT void (__fastcall* g_pInt3Handler)();

inline void ModuleDebugBreak()
{
    if (g_pInt3Handler)
        g_pInt3Handler();
    else
        ZDebugBreak();
}

#endif
