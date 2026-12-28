#ifndef REH2_ZLIST_INLINE_H
#define REH2_ZLIST_INLINE_H

#include "engine/geomsbase/zlist.h"
#include "engine/geomsbase/zroom.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"

// Preserve the delayed read of g_szTrackLinkObjects in CLevelControl.
static inline ZLIST* FindNamedList(const char* const& name)
{
    return static_cast<ZLIST*>(g_pSysInterface->m_engine->m_pRoot->FindGeom(name, 0));
}

#endif
