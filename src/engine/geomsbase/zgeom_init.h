#ifndef REH2_ZGEOM_INIT_H
#define REH2_ZGEOM_INIT_H

#include "eventtype.h"

inline void ZBaseGeom::ClassInit()
{
    if (m_pExtraGeom)
        m_pExtraGeom->ClassInit();
}

inline void ZBaseGeom::ClassInit2()
{
    if (m_pExtraGeom)
        m_pExtraGeom->ClassInit2();
}

// Collect references before the callbacks can change the hierarchy.
// Group duplicates skip initialized members. InitAll still sends their events.
static inline void InitGeomHierarchy(ZGEOM* root, REFTAB32& refs, bool newOnly)
{
    ZBaseGeom* geom = root->m_pBaseGeom;
    while (geom)
    {
        refs.REFTAB::Add(g_pSysInterface->m_engine->GeomPtrToRef(geom));
        root->RecurGetNext(const_cast<const ZBaseGeom**>(&geom));
    }
    RefRun run;
    refs.REFTAB::RunInitNxtRef(&run);
    for (unsigned int ref = refs.REFTAB::RunNxtRef(&run); run._RunPtr; ref = refs.REFTAB::RunNxtRef(&run))
    {
        geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
        if (!geom)
            continue;
        if (geom->Control() & BaseGeomControl::EventsInitialized)
        {
            if (newOnly)
                continue;
        }
        else
            geom->ClassInit();
        if (!g_pSysInterface->m_engine->GeomRefToBasePtr(ref))
            continue;
        geom->CallEvents(EventType::Init, 0, 0, 0);
        if (!g_pSysInterface->m_engine->GeomRefToBasePtr(ref))
            continue;
        geom->CallEvents(EventType::Init2, 0, 0, 0);
        if (!g_pSysInterface->m_engine->GeomRefToBasePtr(ref))
            continue;
        if (newOnly || !(geom->Control() & BaseGeomControl::EventsInitialized))
        {
            geom->SetControl(BaseGeomControl::EventsInitialized, 0);
            geom->ClassInit2();
        }
        // ClassInit2 can destroy this geometry as well.
        g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    }
}

#endif
