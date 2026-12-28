#ifndef REH2_DIFFICULTY_H
#define REH2_DIFFICULTY_H

#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/ccom.h"

// Inferred from CDifficultyMenu commands and ShowValues resource keys.
namespace Difficulty
{
    enum { Easy = 1, Medium = 2, Hard = 3 };

    inline int Get()
    {
        return CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "lethed");
    }

    // Both callers start at three and keep that value for other commands.
    inline void SetSaveLimit(int& limit)
    {
        switch (Get())
        {
        case Easy:
            limit = 7;
            break;
        case Medium:
            limit = 2;
            break;
        case Hard:
            limit = 0;
            break;
        }
    }
}

#endif
