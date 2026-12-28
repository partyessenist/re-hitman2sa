#ifndef REH2_NAMEDLIST_INLINE_H
#define REH2_NAMEDLIST_INLINE_H

#include "engine/geomsbase/zlist_inline.h"

static inline void AddToNamedList(ZGEOM* geom, const char* name)
{
    ZLIST* list = FindNamedList(name);
    if (!list)
    {
        list = static_cast<ZLIST*>(g_pSysInterface->m_engine->m_pRoot->CreateGeom(name, "ZLIST", false, true));
        list->ClassInit();
        list->m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
        list->CallEvents(EventType::Init, 0, 0, 0);
    }
    list->AddGeom(geom);
}

#endif
