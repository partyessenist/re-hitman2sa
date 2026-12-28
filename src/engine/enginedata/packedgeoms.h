#ifndef REH2_PACKEDGEOMS_H
#define REH2_PACKEDGEOMS_H

#include "engine/zstdlib/zbasegeom.h"
#include "engine/geomsbase/zstdobj.h"

// SLUS unit 1752. Resource lists use offsets 0x20 and 0x24 on both platforms.
struct SPackedGeomsHeader
{
    // Provisional indices from CreateGeoms. The last word gives a size.
    enum
    {
        Tree = 0, Messages = 1, Defines = 2,
        GeomTypes = 4, GroupCounters = 5, LightLists = 6, EventBytes = 7
    };

    unsigned int StartQuad[8];
    unsigned int m_lGeomResourcesHeadersOffset;
    unsigned int m_lGeomResourcesOffset;
    unsigned int m_lRoomEnvironmentListOffset;
    unsigned int m_lDummy[5];
};

struct SPackedGeomsTree
{
    enum { WordIndexMask = 0xffffff, HasChildren = 0x1000000, AscendShift = 25 };

    unsigned int lCompiledGeomOffset;
    unsigned int lLightListID;
};

// FDR 1752 places this enum immediately before SCompiledGeom.
// cAssumedGeomDrawList stores its value in a single byte.
enum EAssumedGeomDrawListType
{
    eGDLT_FastDraw, eGDLT_CustomDraw, eGDLT_DynamicDraw, eGDLT_SIZE
};

struct SCompiledGeom
{
    // Packed control bits are separate from the live geometry flags.
    enum { GeomControl = 0xfffff, NeedsExtraGeom = 0x200000, GroupControl = 0xff000000 };

    unsigned int lOffsetName;
    unsigned int lOffsetMat;
    unsigned int lOffsetPos;
    unsigned int lPrim;
    unsigned int lGeomType;
    unsigned int lEvents;
    unsigned int lGeomAndGroupCon;
    unsigned int lExData;
    unsigned int lDataBlock;
    unsigned int lWorldFileId;
    unsigned int lScripts;
    unsigned char cLightCon;
    unsigned char cAssumedGeomDrawList;
    unsigned char cDummy[2];

    bool CanExtraGeomBeZero()
    {
        return !(lGeomAndGroupCon & NeedsExtraGeom) && lGeomType == ZSTDOBJ::TypeID &&
               !lExData && !lEvents && !lScripts;
    }
};

// Provisional names for the records at SCompiledGeom::lEvents.
// Each list can be shared by multiple geometries. Name offsets
// refer to the geometry pack, separate from lOffsetName in .buf.
struct CompiledEvent
{
    unsigned int nameOffset;
    float priority;
};

// The first word counts the records that follow.
template<class T>
struct PackedGeomArray
{
    unsigned int count;

    static PackedGeomArray* At(void* buffer, unsigned int offset)
    {
        return reinterpret_cast<PackedGeomArray*>(static_cast<char*>(buffer) + offset);
    }

    T* Entries()
    {
        return reinterpret_cast<T*>(this + 1);
    }

    const T* Entries() const
    {
        return reinterpret_cast<const T*>(this + 1);
    }
};

struct SGeomTypeOffsets
{
    ZBaseGeom* GeomTypeBasePtrs[BGLT_SIZE * eGDLT_SIZE];
};

struct SGeomTypeCounters
{
    unsigned int m_lTypeCounters[BGLT_SIZE * eGDLT_SIZE];
};

#endif
