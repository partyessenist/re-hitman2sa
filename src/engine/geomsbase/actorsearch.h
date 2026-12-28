#ifndef REH2_ACTORSEARCH_H
#define REH2_ACTORSEARCH_H

#include "engine/geomsbase/zlist_inline.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/zstdlib/reftab_run.h"

// Both callers use the original list reference after matching a parent.
// Preserve the script callback's distinct success and failure assignments.
static inline bool FindNamedActor(ZLIST* list, const char* name, REF& result)
{
    if (list && list->m_refs)
    {
        RefRun run;
        REH2_FOR_EACH_REF(list->m_refs, run, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (actorNameMatches(geom, name))
            {
                result = ref;
                return true;
            }
        }
    }
    return false;
}

#endif
