#ifndef REH2_GEOMREFS_H
#define REH2_GEOMREFS_H

#include "engine/geomsbase/zgeom.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/reftab_run.h"

// Resolve each live reference before deletion. The owner clears or deletes
// the table separately, and may replace it during a virtual call.
static inline void DeleteReferencedGeoms(REFTAB*& refs)
{
    if (refs)
    {
        RefRun it;
        REH2_FOR_EACH_REF(refs, it, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            delete geom;
        }
    }
}

static inline void DeleteGeomRefTable(REFTAB*& refs)
{
    DeleteReferencedGeoms(refs);
    delete refs;
}

#endif
