#ifndef REH2_ROOT_COLLISION_H
#define REH2_ROOT_COLLISION_H

#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/ztreegroup.h"

// Shared query in the camera, movement event and actor interface.
// The name is inferred from the root and standard-object tree selection.
inline bool CheckRootLine(COLI& hit)
{
    return g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Background | GeomCollision::Coli3, -1, true, false);
}

#endif
