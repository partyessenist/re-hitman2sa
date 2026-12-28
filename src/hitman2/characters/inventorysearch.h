#ifndef REH2_INVENTORYSEARCH_H
#define REH2_INVENTORYSEARCH_H

#include "engine/geomsextend/zitem.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zstring.h"
#include <string.h>

namespace InventorySearch
{
// The door needs only membership. Hitman asks for the current reference
// of the resolved object even though the input was already a REF.
template<class Result> struct Match;

template<> struct Match<bool>
{
    static bool Found(ZItem*) { return true; }
};

template<> struct Match<REF>
{
    static REF Found(ZItem* item) { return g_pSysInterface->m_engine->GeomPtrToRef(item); }
};

template<class Result>
inline Result Find(REFTAB* const& items, const char* name, bool byTemplate)
{
    if (items)
    {
        RefRun it;
        REH2_FOR_EACH_REF(items, it, ref)
        {
            ZItem* item = REH2_RESOLVE_ITEM(ref);
            if (item && item->IsDerivedFrom(ZItem::TypeID))
            {
                if (byTemplate)
                {
                    if (!stricmp(objectName(item->GetItemTemplate()), name))
                        return Match<Result>::Found(item);
                }
                else if (!stricmp(objectName(item), name))
                    return Match<Result>::Found(item);
            }
        }
    }
    return 0;
}

static inline bool IsSmg(ZItem* item)
{
    return !striwcmp(objectName(item->GetItemTemplate()), "Smg*");
}
}

#endif
