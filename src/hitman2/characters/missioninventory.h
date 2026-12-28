#ifndef REH2_MISSION_INVENTORY_H
#define REH2_MISSION_INVENTORY_H

#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/reftab_run.h"

// Provisional name for the two pointers delivered with MSG_LOADALLINV.
struct MissionInventory
{
    REFTAB32* weapons;
    REFTAB32* ammo;
};

static inline void HideMissionObjects(REFTAB* objects, RefRun& it)
{
    if (objects)
    {
        REH2_FOR_EACH_REF(objects, it, ref)
            g_pSysInterface->m_engine->GeomRefToPtr(ref)->MakeInactive();
    }
}

#endif
