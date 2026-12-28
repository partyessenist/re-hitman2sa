#ifndef REH2_CHECKTRACK_INLINE_H
#define REH2_CHECKTRACK_INLINE_H

#include "engine/geomsbase/baseevent.h"
#include "engine/enginedata/scenegeom_inline.h"

// CheckInside, CheckSide and CheckItem consume these three flags in order.
// Only the first two have a fourth flag, with different meanings.
static inline void ReadCheckFlags(DBREAD& input, bool& hide, bool& followCamera, bool& targetList)
{
    hide = static_cast<int>(input) != 0;
    followCamera = static_cast<int>(input) != 0;
    targetList = static_cast<int>(input) != 0;
}

static inline bool GetCheckFollowRef(REF camera, const unsigned short& message, REF& follow)
{
    if (!camera)
        return false;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(camera);
    if (!geom)
        return false;
    geom->SendCommand(message, &follow, 0);
    return true;
}

static inline ZGEOM* GetCheckFollowGeom(REF camera, const unsigned short& message)
{
    REF follow;
    if (GetCheckFollowRef(camera, message, follow) && follow)
        return g_pSysInterface->m_engine->GeomRefToPtr(follow);
    return 0;
}

#endif
