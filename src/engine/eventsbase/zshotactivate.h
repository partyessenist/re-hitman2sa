#ifndef REH2_ZSHOTACTIVATE_H
#define REH2_ZSHOTACTIVATE_H

#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"

#ifdef REH2_ENGINEDATABASE_IMPLEMENTATION
__declspec(dllexport) unsigned int g_pNewTopBaseGeoms[8];
__declspec(dllexport) unsigned int g_lNrNewTopBaseGeoms;
__declspec(dllexport) unsigned int g_lNewTopBaseGeomsCount;

__declspec(dllexport) void __fastcall LoadZShotActivateList(ZLoadGame& game)
{
    game.Get(g_pNewTopBaseGeoms, sizeof(g_pNewTopBaseGeoms));
    game >> g_lNrNewTopBaseGeoms;
    game >> g_lNewTopBaseGeomsCount;
}

__declspec(dllexport) void __fastcall SaveZShotActivateList(ZSaveGame& game)
{
    game.Add(g_pNewTopBaseGeoms, sizeof(g_pNewTopBaseGeoms));
    game << g_lNrNewTopBaseGeoms;
    game << g_lNewTopBaseGeomsCount;
}

#else
extern unsigned int g_pNewTopBaseGeoms[8];
extern unsigned int g_lNrNewTopBaseGeoms;
extern unsigned int g_lNewTopBaseGeomsCount;

void __fastcall LoadZShotActivateList(ZLoadGame& game);
void __fastcall SaveZShotActivateList(ZSaveGame& game);
#endif

#endif
