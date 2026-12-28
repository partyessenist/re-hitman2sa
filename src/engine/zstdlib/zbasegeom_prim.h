#ifndef REH2_ZBASEGEOM_PRIM_H
#define REH2_ZBASEGEOM_PRIM_H

#include "zbasegeom_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/drawing/renderbase.h"
#include "engine/system/sysinterface.h"

static inline ZSysInterface* geomSystem()
{
    return g_pSysInterface;
}

class ZEngineGeomControl
{
public:
    ZEngineGeomControl();
    virtual void GeomMoved(ZBaseGeom* geometry);
    virtual void UpdateMovedGeoms();
    virtual void Clear();

    virtual void JonsLights();
    virtual void UpdateChangedLights(ZBaseGeom** lights, unsigned int count);

    // Refs become pointers in place during UpdateMovedGeoms.
    enum { Capacity = 50 };
    union
    {
        unsigned int m_refs[Capacity];
        ZBaseGeom* m_moved[Capacity];
    };
    unsigned int m_count;
    // Inferred from AllocSequence and the temporary enable in ZLNKOBJ::ClassInit.
    bool m_moveQueueEnabled;
};

// The EXE uses the pointer to g_pSysInterface in its local import table.
static inline void notifyMoved(ZBaseGeom* geometry)
{
    geomSystem()->m_engine->GetEngineGeomControl()->GeomMoved(geometry);
}

#endif
