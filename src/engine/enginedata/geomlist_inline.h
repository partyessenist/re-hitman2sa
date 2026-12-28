#ifndef REH2_GEOMLIST_INLINE_H
#define REH2_GEOMLIST_INLINE_H

#include "enginedatabase.h"

enum { GeomListTagMask = 7u };

static inline unsigned int GeomListTag(unsigned int entry)
{
    return entry & GeomListTagMask;
}

static inline ZBaseGeom* UntagGeom(unsigned int entry)
{
    return reinterpret_cast<ZBaseGeom*>(entry & ~GeomListTagMask);
}

inline ZBaseGeom* SGeomPairRecursion::ReadGeom() { return UntagGeom(*pCur++); }

inline ZBaseGeom* SGeomPairRecursion::ReadGeom(unsigned int& tagged)
{
    tagged = *pCur++;
    return UntagGeom(tagged);
}

inline void SGeomPairRecursion::ReadRange(ZBaseGeom*& first, ZBaseGeom*& last)
{
    first = ReadGeom();
    last = ReadGeom();
}

#endif
