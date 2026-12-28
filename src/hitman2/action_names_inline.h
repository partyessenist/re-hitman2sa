#ifndef REH2_ACTION_NAMES_INLINE_H
#define REH2_ACTION_NAMES_INLINE_H

#include "engine/system/sysinterface.h"
#include "engine/system/actionmapdefinition.h"
#include "engine/system/cconfiguration.h"
#include "engine/system/inputbinding.h"
#include <string.h>

ZActionMapDefinition** GetHitman2ActionMaps();
ZActionMapDefinition** GetGuiMainActionMaps();
ZActionMapDefinition** GetLevelCtrlActionMaps();
ZActionMapDefinition** GetCameraCtrlActionMaps();
ZActionMapDefinition** GetCutsequenceActionMaps();

// The button menu and level script interface each have a separate copy.
static inline int FindInputNode(const char* name, int& length)
{
    int i = 0;
    if (!length)
        length = strlen(name) + 1;
    for (; g_pSysInterface->m_inputLists[i].pInputList; ++i)
    {
        SInput* list = g_pSysInterface->m_inputLists[i].pInputList;
        for (int j = 0; list[j].pName; ++j)
        {
            if (strlen(list[j].pName) == length && !memicmp(list[j].pName, name, length))
                return BindRawNode(g_pSysInterface->m_inputLists[i].lNodeOffset + j);
        }
    }
    return -1;
}

static inline int ParseInputNames(const char* text, int* nodes,
    int (__fastcall* lookup)(const char*, int))
{
    int count = 0;
    int i = 0;
    const char* names = text;
    for (; i < 4 && *names; ++i)
    {
        const char* end = strchr(names, ',');
        if (!end)
            end = names + strlen(names);
        nodes[i] = lookup(names, end - names);
        if (nodes[i] != -1)
            ++count;
        // The Windows loop keeps the delimiter as the next start position.
        names = end;
    }
    return count;
}

static inline void BindAction(SActionOverride* mapping, SInputActionDefinition* def,
    int (__fastcall* parse)(const char*, int*))
{
    mapping->bUseOriginalActivation = true;
    memset(mapping->dwButtonExcl, -1, sizeof(mapping->dwButtonExcl));
    memset(mapping->dwButtonIncl, -1, sizeof(mapping->dwButtonIncl));
    if (def->pExclusive)
        parse(def->pExclusive, mapping->dwButtonExcl);
    if (def->pInclusive)
        parse(def->pInclusive, mapping->dwButtonIncl);
    mapping->pExclActionsNodes = def->pExclActionsNodes;
    mapping->pInclActionsNodes = def->pInclActionsNodes;
}

// Both searches finish the current map before considering a match final.
struct DefaultActionMaps
{
    enum { Count = 5 };
    ZActionMapDefinition** maps[Count];

    DefaultActionMaps()
    {
        maps[0] = GetHitman2ActionMaps();
        maps[1] = GetGuiMainActionMaps();
        maps[2] = GetLevelCtrlActionMaps();
        maps[3] = GetCameraCtrlActionMaps();
        maps[4] = GetCutsequenceActionMaps();
    }
};

#endif
