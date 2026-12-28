#ifndef REH2_ZGROUP_INLINE_H
#define REH2_ZGROUP_INLINE_H

#include "zgeom.h"

static int __fastcall ForGroupsCheck(const ZBaseGeom* geom)
{
    if (geom && (geom->GetType() & GeomType::Group))
        return 1;
    return 0;
}

static int __fastcall ForNotGroupsCheck(const ZBaseGeom* geom)
{
    if (geom && !(geom->GetType() & GeomType::Group))
        return 1;
    return 0;
}

#include "zgroup.h"
#include "engine/zstdlib/zbasegeom_inline.h"

// Removing the first child advances m_first. Also used before
// replacing an item's contents without destroying the group.
static inline void DeleteGroupChildren(ZGROUP* group)
{
    while (group->m_first)
        delete group->m_first;
}

#endif
